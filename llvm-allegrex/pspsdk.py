"""Build newlib, and the libraries of pspsdk and pthread-embedded with our Clang.

    python llvm-allegrex/pspsdk.py [--root FOLDER] [--jobs 12] [--fetch] [--newlib] [--test] [part ...]

    --fetch   get the sources from GitHub: 73 MB
    --newlib  build newlib first, in WSL: its makefiles need a Unix
    --test    then run pspsdk/hello.c in the emulator, with both libraries of matrices, at a fixed address and as a PRX
              in an EBOOT.PBP, and both ways to run
    part      only these folders of pspsdk/src, pthread or builtins

The makefiles of pspsdk need automake. This reads the Makefile.am files instead: they all have the same form, a source
that gives one object for each function, chosen by -DF_name.
"""
import argparse
import concurrent.futures
import difflib
import os
import pathlib
import re
import shutil
import subprocess
import sys

HERE = pathlib.Path(__file__).resolve().parent
FLAGS = ["--target=mipsallegrexel-sony-psp", "-G0", "-fno-pic", "-O2", "-std=gnu17", "-D_PSP_FW_VERSION=600"]

SOURCES = {"newlib": ("allegrex-v4.6.0", "2a0f1a4496dca7369475764b7955b30ada3df773"), "pspsdk": ("master", "3534a9b29b160016cb6ac70f6e31a275ef0860a0"), "pthread-embedded": ("platform_agnostic", "47a5f4d2504810f5f61750e06abcc0e5c28b7962")}
PTHREAD_HEADERS = {"platform/psp/pte_types.h": "pte_types.h", "pthread_public.h": "pthread.h", "sched.h": "sched.h", "semaphore.h": "semaphore.h",
                   "sys/_pthreadtypes.h": "sys/_pthreadtypes.h", "sys/sched.h": "sys/sched.h", "pte_generic_osal.h": "sys/pte_generic_osal.h",
                   "bits/posix_opt.h": "bits/posix_opt.h"}


def variables(text):
    """The variables of a makefile, and the source of each list of objects."""
    text = re.sub(r"\\\r?\n", " ", text)
    values, rules = {}, []
    for line in text.splitlines():
        m = re.match(r"(\w+)\s*(\+?)=\s*(.*)", line)
        if m:
            values[m[1]] = values.get(m[1], "") + " " + m[3] if m[2] else m[3]
        m = re.match(r"(\$\(\w+\)|[\w. ]+\.o)\s*:\s*(\S+\.[cS])\s*$", line)
        if m:
            rules.append((m[1], m[2]))
    return values, rules


def expand(text, values):
    while re.search(r"\$\(\w+\)", text):
        text = re.sub(r"\$\((\w+)\)", lambda m: values.get(m[1], ""), text)
    return text.split()


def fetch(libs):
    libs.mkdir(parents=True, exist_ok=True)
    for name, (branch, commit) in SOURCES.items():
        if not (libs / name).exists():
            git = ["git", "-C", str(libs / name)]
            subprocess.run(["git", "init", "-q", str(libs / name)], check=True)
            for option in ("core.autocrlf", "core.symlinks"):
                subprocess.run([*git, "config", option, "false"], check=True)
            subprocess.run([*git, "fetch", "-q", "--depth", "1", f"https://github.com/pspdev/{name}.git", commit], check=True)
            subprocess.run([*git, "checkout", "-q", "FETCH_HEAD"], check=True)
            print(f"{name}: {branch}, {commit[:9]}")


def patch(libs):
    """Our corrections of pspsdk. Done once: a patch that can be taken away is there already."""
    for file in sorted((HERE / "pspsdk").glob("*.patch")):
        text = file.read_bytes().replace(b"\r\n", b"\n")
        git = ["git", "-C", str(libs / "pspsdk"), "apply"]
        if subprocess.run([*git, "--check", "--reverse"], input=text, capture_output=True).returncode:
            subprocess.run(git, input=text, check=True)
            print(f"{file.name}: applied")


def host_tools(libs):
    """What finishes a program after the link, a PRX and an EBOOT.PBP. They want a GCC for Windows, for getopt.h."""
    (libs / "bin").mkdir(parents=True, exist_ok=True)
    (libs / "build-tools").mkdir(exist_ok=True)
    (libs / "build-tools/config.h").write_text("")
    tools = libs / "pspsdk/tools"
    for name, more in {"psp-fixup-imports": ["sha1.c"], "psp-prxgen": [], "mksfoex": [], "pack-pbp": []}.items():
        target = libs / "bin" / (name + ".exe")
        if not target.exists() or target.stat().st_mtime < (tools / (name + ".c")).stat().st_mtime:  # One of our patches
            subprocess.run(["gcc", "-static", "-O1", "-w", "-include", "stdint.h", "-I", str(libs / "build-tools"), "-o", str(target),
                            *[str(tools / x) for x in [name + ".c", *more]]], check=True)


def test(args):
    """What hello.c prints, with both libraries of matrices."""
    out, bad = args.root / "libs/test", 0
    (out / "ms0").mkdir(parents=True, exist_ok=True)
    expected = (HERE / "pspsdk/hello.txt").read_text().split("\n")
    for library in ("pspgum", "pspgum_vfpu"):
        for kind in ("elf", "pbp"):
            program = out / f"{library}.{kind}"
            subprocess.run([sys.executable, str(HERE / "psplink.py"), "--root", str(args.root), str(HERE / "pspsdk/hello.c"), "-o", str(program),
                            "-l", library, "-l", "pspgu"], check=True)
            for mode in ("slow", "none"):
                p = subprocess.run([str(args.emu), "--use-interpreter=" + mode, f"--test-prx={program}", f"--ms0={out / 'ms0'}"], cwd=args.emu.parent,
                                   stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, timeout=60)
                difference = list(difflib.unified_diff(expected, p.stdout.split("\n"), "expected", "printed", lineterm="", n=0))
                print(f"hello, {library}, {kind}, --use-interpreter={mode}: {'different' if difference else 'right'}")
                print("\n".join(difference[:20]), end="\n" if difference else "")
                bad += bool(difference)
    return bad


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("parts", nargs="*")
    parser.add_argument("--root", type=pathlib.Path, default=os.environ.get("PSP_LLVM"), required="PSP_LLVM" not in os.environ)
    parser.add_argument("--jobs", type=int, default=12)
    parser.add_argument("--fetch", action="store_true")
    parser.add_argument("--newlib", action="store_true")
    parser.add_argument("--test", action="store_true")
    parser.add_argument("--emu", type=pathlib.Path, help="the emulator, for --test")
    args = parser.parse_args()
    if args.test and not args.emu:
        parser.error("--test needs --emu")
    if args.fetch:
        fetch(args.root / "libs")
    if args.newlib:
        unix = lambda p: "/mnt/" + p.resolve().as_posix().replace(":", "", 1)[0].lower() + p.resolve().as_posix()[2:]
        subprocess.run(["wsl", "bash", unix(HERE / "pspsdk/newlib.sh"), unix(args.root), str(args.jobs)], check=True)
    tools, libs = args.root / "build/bin", args.root / "libs"
    patch(libs)
    source, out, sdk = libs / "pspsdk/src", libs / "build-pspsdk", libs / "install/psp/sdk"
    (sdk / "lib").mkdir(parents=True, exist_ok=True)
    (sdk / "include").mkdir(parents=True, exist_ok=True)
    system = ["-isystem", libs / "install/psp/include"]

    pte = libs / "pthread-embedded"
    for name, folder in PTHREAD_HEADERS.items():
        target = libs / "install/psp/include" / folder
        target.parent.mkdir(parents=True, exist_ok=True)
        if not target.exists() or target.read_bytes() != (pte / name).read_bytes():
            shutil.copy2(pte / name, target)

    # The functions of one library of the firmware must follow each other in the program. GNU ld gets that from the order of the objects in the archives.
    # Here each library has its sections, that the script of the linker sorts: any order will do.
    imports = out / "import/pspimport.s"
    imports.parent.mkdir(parents=True, exist_ok=True)
    text = (source / "base/pspimport.s").read_text(encoding="utf-8")
    text = text.replace(".section .sceStub.text,", ".section .sceStub.text.\\module,").replace(".section .rodata.sceNid,", ".section .rodata.sceNid.\\module,")
    if not imports.exists() or imports.read_text(encoding="utf-8") != text:
        imports.write_text(text, encoding="utf-8")

    jobs, archives = {}, {}  # object -> command; library -> objects
    for makefile in sorted(source.glob("*/Makefile.am")):
        part = makefile.parent
        if part.name == "samples":
            continue
        values, rules = variables(makefile.read_text(encoding="utf-8"))
        for name, text in list(values.items()):
            if name.endswith("_HEADERS"):
                for header in expand(text, values):
                    folder = sdk / "include" / (pathlib.Path(header).parent if "nobase" in name or "/" in header else "")
                    folder.mkdir(parents=True, exist_ok=True)
                    shutil.copy2(part / header, folder)
        if args.parts and part.name not in args.parts:
            continue
        include = ["-I" + x[2:].replace("@", "/") for x in expand(values.get("CPPFLAGS", "").replace("$(top_srcdir)/src", source.as_posix()), values)
                   if x.startswith("-I")]
        made = {o: (s, True) for names, s in rules for o in expand(names, values)}
        wanted = {}
        for library in expand(values.get("lib_LIBRARIES", ""), values):
            key = library.replace(".", "_")
            wanted[library] = [(pathlib.Path(s).stem + ".o", s) for s in expand(values.get(key + "_SOURCES", ""), values) if s.endswith((".c", ".S"))]
            wanted[library] += [(o, None) for o in expand(values.get(key + "_LIBADD", ""), values)]
        if part.name == "startup":
            wanted[None] = [(x + ".o", x + ".c") for x in ("crt0", "crt0_prx", "prxexports")]
        for library, objects in wanted.items():
            for o, s in objects:
                define = []
                if s is None:
                    if o not in made:
                        sys.exit(f"{makefile}: no rule for {o}")
                    s, define = made[o][0], ["-DF_" + o[:-2]]
                target = out / part.name / o
                jobs[target] = [tools / "clang.exe", *FLAGS, "-I", imports.parent, *include, "-I", part, *system, *define, "-c", part / s, "-o", target]
                archives.setdefault(library, [])
                if target not in archives[library]:
                    archives[library].append(target)

    if not args.parts or "builtins" in args.parts:  # what GCC has in libgcc
        sys.path.insert(0, str(HERE / "tests"))
        from run import BUILTINS
        for name in BUILTINS:
            target = out / "builtins" / (name + ".o")
            jobs[target] = [tools / "clang.exe", *FLAGS, "-c", args.root / "src/compiler-rt/lib/builtins" / (name + ".c"), "-o", target]
            archives.setdefault("libclang_rt.builtins.a", []).append(target)
        target = out / "builtins/emutls.o"  # ours: that of LLVM needs what our threads do not have
        jobs[target] = [tools / "clang.exe", *FLAGS, "-I", sdk / "include", *system, "-c", HERE / "pspsdk/emutls.c", "-o", target]
        archives["libclang_rt.builtins.a"].append(target)
        target = out / "startup/crti.o"
        jobs[target] = [tools / "clang.exe", *FLAGS, "-c", HERE / "pspsdk/crti.c", "-o", target]
        archives.setdefault(None, []).append(target)

    if not args.parts or "pthread" in args.parts:
        for s in sorted(pte.glob("*.c")):
            target = out / "pthread" / (s.stem + ".o")
            jobs[target] = [tools / "clang.exe", *FLAGS, "-fno-strict-aliasing", "-I", pte, "-I", pte / "platform/psp", "-I", pte / "platform/helper",
                            "-I", sdk / "include", *system, "-c", s, "-o", target]
            archives.setdefault("libpthread.a", []).append(target)

    for folder in {o.parent for o in jobs}:
        folder.mkdir(parents=True, exist_ok=True)

    # What did not change since the last time stays.
    newest = max(x.stat().st_mtime for x in [tools / "clang.exe", pathlib.Path(__file__), *source.rglob("*.h"), imports,
                                             *pte.rglob("*.h"), libs / "install/psp/lib/libc.a"])
    total = len(jobs)
    jobs = {o: c for o, c in jobs.items()
            if not o.exists() or o.stat().st_mtime < max(newest, pathlib.Path(c[-3]).stat().st_mtime)}

    def compile(job):
        p = subprocess.run([str(x) for x in job[1]], capture_output=True, text=True, errors="replace")
        return job[0], p.returncode, p.stderr
    failed = {}
    seen = {}
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        for target, code, text in pool.map(compile, jobs.items()):
            for message in re.findall(r"[^\n]*(?:error|warning): [^\n]*", text):
                seen.setdefault(re.sub(r"^.*?pspsdk.src.", "", message), []).append(target.name)
            if code:
                failed[target] = text
    for message, names in seen.items():
        print(f"{message}  [{len(names)}: {names[0]}]")
    for library, objects in archives.items():
        objects = [o for o in objects if o not in failed]
        if library is None:  # what starts a program is not in a library
            for o in objects:
                shutil.copy2(o, sdk / "lib")
            continue
        target = sdk / "lib" / library
        target.unlink(missing_ok=True)
        listing = out / (library + ".txt")
        listing.write_text("\n".join(o.as_posix() for o in objects))
        subprocess.run([str(tools / "llvm-ar.exe"), "rcs", str(target), "@" + str(listing)], check=True)
    print(f"{total - len(failed)} of {total} objects ({len(jobs)} compiled now), {len([a for a in archives if a])} libraries")
    host_tools(libs)
    if failed:
        return 1
    return 1 if args.test and test(args) else 0


if __name__ == "__main__":
    sys.exit(main())
