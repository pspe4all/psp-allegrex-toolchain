"""Compile and link a program for the PSP with our Clang, newlib and pspsdk.

    python llvm-allegrex/psplink.py [--root FOLDER] file.c ... -o program.elf [-l pspgum -l pspgu] [options of Clang]
"""
import argparse
import os
import pathlib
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
    parser.add_argument("--root", type=pathlib.Path, default=os.environ.get("PSP_LLVM"), required="PSP_LLVM" not in os.environ)
    args, options = parser.parse_known_args()
    tools, psp = args.root / "build/bin", args.root / "libs/install/psp"
    folder = args.output.parent / (args.output.stem + ".objects")
    folder.mkdir(parents=True, exist_ok=True)
    objects = []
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
    call([tools / "ld.lld.exe", "-T", HERE / "pspsdk/psp.ld", "-o", args.output, psp / "sdk/lib/crt0.o", psp / "sdk/lib/crti.o", *objects, *paths,
          "--start-group", *["-l" + x for x in args.libraries + LIBRARIES], "-lcglue", "-lpthread", "-lpthreadglue", "-lc", "-lm",
          "-lclang_rt.builtins", "--end-group"])
    call([args.root / "libs/bin/psp-fixup-imports.exe", args.output])


if __name__ == "__main__":
    main()
