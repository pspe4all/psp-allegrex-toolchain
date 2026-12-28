"""Build libc++abi and libunwind without threads, and run tests/eh/exceptions.cpp at a fixed address and as a PRX.

    python llvm-allegrex/tests/exceptions.py --emu EMULATOR [--root FOLDER] [--opt -O0,-O2]

pspsdk.py comes first: it builds newlib and the tools. The sources of LLVM are left as they are: libunwind is copied, then
tests/eh/libunwind.patch teaches it the EABI.
"""
import argparse
import concurrent.futures
import os
import pathlib
import re
import shutil
import subprocess
import sys

HERE = pathlib.Path(__file__).resolve().parent
FLAGS = ["--target=mipsallegrexel-sony-psp", "-G0", "-fno-pic", "-O2", "-w"]
ABI = """abort_message cxa_aux_runtime cxa_default_handlers cxa_exception cxa_exception_storage cxa_guard cxa_handlers cxa_personality
cxa_virtual fallback_malloc private_typeinfo stdlib_exception stdlib_new_delete stdlib_stdexcept stdlib_typeinfo""".split()
UNWIND = ["libunwind.cpp", "UnwindLevel1.c", "UnwindLevel1-gcc-ext.c", "UnwindRegistersSave.S", "UnwindRegistersRestore.S"]
SITE = {"_LIBCPP_LIBC_NEWLIB": "1", "_LIBCPP_ABI_VERSION": "1", "_LIBCPP_ABI_NAMESPACE": "__1", "_LIBCPP_HARDENING_MODE_DEFAULT": "2",
        "_LIBCPP_ASSERTION_SEMANTIC_DEFAULT": "2", "_LIBCPP_PSTL_BACKEND_SERIAL": ""}
RIGHT = ["int 42003", "base 7150", "again 43", "vectors 840014", "destroyed 16"]


def headers(libcxx, out):
    """What CMake would write: nothing that the PSP lacks is on."""
    out.mkdir()
    lines = []
    for line in (libcxx / "include/__config_site.in").read_text().splitlines():
        m = re.match(r"#cmakedefine(01)? (\w+)", line)
        if m:
            line = f"#define {m[2]} {SITE.get(m[2], '0')}" if m[1] or m[2] in SITE else ""
        lines.append("" if line.startswith("@") else line)
    (out / "__config_site").write_text("\n".join(lines) + "\n")
    shutil.copy(libcxx / "vendor/llvm/default_assertion_handler.in", out / "__assertion_handler")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--root", type=pathlib.Path, default=os.environ.get("PSP_LLVM"), required="PSP_LLVM" not in os.environ)
    parser.add_argument("--emu", type=pathlib.Path, required=True)
    parser.add_argument("--opt", default="-O0,-O1,-O2,-Os")
    parser.add_argument("--jobs", type=int, default=6)
    args = parser.parse_args()
    src, psp, out, clang = args.root / "src", args.root / "libs/install/psp", args.root / "libs/test/eh", args.root / "build/bin/clang.exe"
    shutil.rmtree(out, ignore_errors=True)
    (out / "ms0").mkdir(parents=True)
    headers(src / "libcxx", out / "config")
    shutil.copytree(src / "libunwind", out / "libunwind")
    patch = (HERE / "eh/libunwind.patch").read_bytes().replace(b"\r\n", b"\n")
    # The folder is in no repository, or in one that has nothing to do with it: Git must not look for it.
    subprocess.run(["git", "apply", "-p2", "--directory=libunwind"], input=patch, cwd=out, check=True,
                   env={**os.environ, "GIT_CEILING_DIRECTORIES": str(out.parent)})
    unwind = out / "libunwind"
    include = ["-I", unwind / "include", "-isystem", psp / "include"]
    abi = ["-std=c++23", "-nostdinc++", "-I", out / "config", "-isystem", src / "libcxx/include", "-isystem", src / "libcxxabi/include",
           "-I", src / "libcxxabi/src", "-I", src / "libcxx/src", "-D_GNU_SOURCE", "-D_LIBCXXABI_BUILDING_LIBRARY", "-D_LIBCPP_BUILDING_LIBRARY",
           "-DLIBCXX_BUILDING_LIBCXXABI", "-D_LIBCXXABI_HAS_NO_THREADS", "-DLIBCXXABI_NON_DEMANGLING_TERMINATE"]
    low = ["-funwind-tables", "-D_LIBUNWIND_IS_BAREMETAL", "-D_LIBUNWIND_HAS_NO_THREADS", "-D_LIBUNWIND_IS_NATIVE_ONLY", "-DNDEBUG"]
    jobs = [([*abi, *include, "-c", src / "libcxxabi/src" / (x + ".cpp")], out / (x + ".o")) for x in ABI]
    for x in UNWIND:
        more = ["-std=c++17", "-nostdinc++", "-fno-exceptions", "-fno-rtti"] if x.endswith(".cpp") else []
        jobs.append(([*low, *more, *include, "-c", unwind / "src" / x], out / (x + ".o")))

    def build(job):
        subprocess.run([str(x) for x in [clang, *FLAGS, *job[0], "-o", job[1]]], check=True)
        return job[1]
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        objects = list(pool.map(build, jobs))

    bad = 0
    for opt in args.opt.split(","):
        for kind in ("elf", "prx"):
            program = out / f"exceptions{opt}.{kind}"
            subprocess.run([str(x) for x in [sys.executable, HERE.parent / "psplink.py", "--root", args.root, HERE / "eh/exceptions.cpp", *objects, "-o", program,
                                             opt, "-mvfpu"]], check=True)
            for mode in ("slow", "none"):
                p = subprocess.run([str(args.emu), "--use-interpreter=" + mode, f"--test-prx={program}", f"--ms0={out / 'ms0'}"], cwd=args.emu.parent,
                                   stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, timeout=60)
                right = p.stdout.split("\n")[:len(RIGHT)] == RIGHT
                print(f"exceptions {opt}, {kind}, --use-interpreter={mode}: {'right' if right else 'wrong: ' + repr(p.stdout[:300])}")
                bad += not right
    return bool(bad)


if __name__ == "__main__":
    sys.exit(main())
