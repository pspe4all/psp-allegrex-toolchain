"""Compile and link a program for the PSP with our Clang, newlib and pspsdk.

    python llvm-allegrex/psplink.py [--root FOLDER] file.c ... -o program.elf [-l pspgum -l pspgu] [options of Clang]

    -o program.elf  at a fixed address, for the emulator
    -o program.prx  the same, that the PSP can load anywhere
    -o EBOOT.PBP    what the PSP shows in its menu, with a PRX inside: put it in ms0:/PSP/GAME/name/
    --module        with a .prx: no main, but its own module_start, as in a module of the kernel; it imports nothing
    --profile       the program measures the time that each of its functions takes: profile.py shows what it writes in
                    profile.out. Put profile_count.prx, made beside a .prx or an .pbp, in the same folder of the PSP
    --title text    the name in the menu; --icon file.png is its picture, of 144 by 80
"""
import argparse
import os
import pathlib
import shutil
import subprocess
import sys

HERE = pathlib.Path(__file__).resolve().parent
FLAGS = ["--target=mipsallegrexel-sony-psp", "-G0", "-fno-pic", "-O2", "-D_PSP_FW_VERSION=600"]
LIBRARIES = ["pspvfpu", "pspsdk", "pspdebug", "pspdisplay", "pspge", "pspctrl", "pspnet", "pspnet_apctl", "pspnet_inet", "pspnet_resolver", "psputility", "psprtc", "pspuser",
             "pspmodinfo"]


def call(command):
    p = subprocess.run([str(x) for x in command], capture_output=True, text=True, errors="replace")
    if p.returncode or p.stderr:
        print(p.stderr[-6000:], file=sys.stderr)
    if p.returncode:
        raise SystemExit(1)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("sources", nargs="+", type=pathlib.Path)
    parser.add_argument("-o", dest="output", type=pathlib.Path, required=True)
    parser.add_argument("-l", dest="libraries", action="append", default=[])
    parser.add_argument("--title")
    parser.add_argument("--module", action="store_true")
    parser.add_argument("--profile", action="store_true")
    parser.add_argument("--icon", type=pathlib.Path)
    parser.add_argument("--root", type=pathlib.Path, default=os.environ.get("PSP_LLVM"), required="PSP_LLVM" not in os.environ)
    args, options = parser.parse_known_args()
    kind = args.output.suffix.lower()
    if kind not in (".elf", ".prx", ".pbp"):
        parser.error("the output is an .elf, a .prx or a .pbp")
    if args.module and kind != ".prx":
        parser.error("a module is a .prx")
    if args.module and args.profile:
        parser.error("only a program can be measured")
    tools, psp, host = args.root / "build/bin", args.root / "libs/install/psp", args.root / "libs/bin"
    folder = args.output.parent / (args.output.stem + ".objects")
    folder.mkdir(parents=True, exist_ok=True)
    objects, wraps = [], []
    if args.profile:
        options.append("-finstrument-functions-after-inlining")
        args.sources.append(HERE / "pspsdk/profile.c")
        wraps = ["--wrap=sceKernelExitGame"]
        if kind != ".elf":
            call([sys.executable, __file__, HERE / "pspsdk/profile_count.c", "-o", folder / "profile_count.prx", "--module", "--root", args.root])
            shutil.copy(folder / "profile_count.prx", args.output.parent)
    for s in args.sources:
        if s.suffix == ".o":  # already compiled, by GCC perhaps
            objects.append(s)
            continue
        o = folder / (s.stem + ".o")
        objects.append(o)
        if s.suffix == ".raw":  # a picture of the samples: its name, then _start and _size
            text = folder / (s.stem + ".s")
            text.write_text(f'.section .data\n.globl {s.stem}_start, {s.stem}_size\n.align 4\n{s.stem}_start: .incbin "{s.resolve().as_posix()}"\n'
                            f'.align 2\n{s.stem}_size: .word {s.stat().st_size}\n')
            s = text
        call([tools / "clang.exe", *FLAGS, *options, "-isystem", psp / "include", "-isystem", psp / "sdk/include", "-c", s, "-o", o])
    paths = ["-L", psp / "lib", "-L", psp / "sdk/lib"]
    if kind == ".elf":
        elf, start = args.output, [psp / "sdk/lib/crt0.o"]
    else:  # at 0, with its relocations
        elf = folder / (args.output.stem + ".elf")
        start = ["--defsym=__base=0", "--emit-relocs", "--entry=module_start", psp / "sdk/lib/prxexports.o"]
        if not args.module:
            start.append(psp / "sdk/lib/crt0_prx.o")
    call([tools / "ld.lld.exe", "-T", HERE / "pspsdk/psp.ld", "--eh-frame-hdr", *wraps, "-o", elf, *start, psp / "sdk/lib/crti.o", *objects, *paths,
          "--start-group", *["-l" + x for x in args.libraries + LIBRARIES], "-lcglue", "-lpthread", "-lpthreadglue", "-lc", "-lm",
          "-lclang_rt.builtins", "--end-group"])
    if not args.module:  # which may import nothing: this tool refuses that
        call([host / "psp-fixup-imports.exe", elf])
    if kind == ".elf":
        return
    prx = args.output if kind == ".prx" else folder / (args.output.stem + ".prx")
    call([host / "psp-prxgen.exe", elf, prx])
    if kind == ".pbp":
        sfo = folder / "PARAM.SFO"
        call([host / "mksfoex.exe", "-d", "MEMSIZE=2", args.title or args.sources[0].stem, sfo])  # MEMSIZE: all the memory of the PSP-2000 and later
        call([host / "pack-pbp.exe", args.output, sfo, args.icon or "NULL", "NULL", "NULL", "NULL", "NULL", prx, "NULL"])


if __name__ == "__main__":
    main()
