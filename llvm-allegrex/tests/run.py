"""Build the test programs for the PSP, run them in the emulator, and compare what they print with the same on the PC.

Usage:
    python llvm-allegrex/tests/run.py [name ...] [--random N] [--seed S] [--opt -O0,-O2] [--flags=...]

    name      only these tests (ints, floats, calls, cpp...); by default all
    --random  N more programs made at random, and as many with vectors with --flags=-mvfpu
    --root    the folder of the sources and the builds, or the variable PSP_LLVM
    --llvm    the folder of our clang and ld.lld: ROOT/build/bin
    --src     the sources of LLVM, ROOT/src: compiler-rt gives the double and the 64-bit divisions
    --host    the compiler of the PC
    --emu     the emulator; the interpreter runs the programs, or its dynarec with --mode none
    --flags   options for the programs of the PSP, such as -mvfpu
"""
import argparse
import concurrent.futures
import difflib
import os
import pathlib
import random
import subprocess
import sys
import time

import generate
import generate_builtins
import generate_vfpu

HERE = pathlib.Path(__file__).resolve().parent
PSP = ["--target=mipsallegrexel-sony-psp", "-G0", "-ffreestanding", "-fno-pic", "-fno-strict-aliasing", "-fno-math-errno", "-w"]
CPP = ["-fno-exceptions", "-fno-rtti", "-fno-threadsafe-statics", "-fno-use-cxa-atexit", "-std=c++17"]
BUILTINS = """adddf3 subdf3 muldf3 divdf3 negdf2 comparedf2 extendsfdf2 truncdfsf2 fixdfsi fixdfdi fixunsdfsi fixunsdfdi
floatsidf floatdidf floatunsidf floatundidf floatdisf floatundisf fixsfdi fixunssfsi fixunssfdi divdi3 moddi3 udivdi3
umoddi3 udivmoddi4 divmoddi4 muldi3 ashldi3 ashrdi3 lshrdi3 clzsi2 clzdi2 ctzsi2 ctzdi2 popcountsi2 popcountdi2 bswapsi2
bswapdi2 cmpdi2 ucmpdi2 mulsc3 fp_mode""".split()


def call(command, **more):
    for _ in range(3):
        p = subprocess.run([str(x) for x in command], capture_output=True, **{"timeout": 120, **more})
        # Windows sometimes refuses to open a header for a moment when many compilers start together.
        if not p.returncode or b"permission denied" not in p.stderr:
            break
        time.sleep(1)
    if p.returncode:
        raise RuntimeError(" ".join(str(x) for x in command)[:300] + f"\nexit {p.returncode}\n" + p.stderr.decode("latin-1")[:3000])
    return p.stdout


def newer(output, *inputs):
    return output.exists() and all(output.stat().st_mtime > pathlib.Path(x).stat().st_mtime for x in inputs)


def support(args, out):
    """The objects that all the programs share."""
    clang = args.llvm / "clang.exe"
    jobs = []
    for name in BUILTINS:
        source = args.src / "compiler-rt/lib/builtins" / (name + ".c")
        jobs.append((source, out / (name + ".o"), ["-O2"]))
    for name in ("common.c", "psp.c", "start.S"):
        jobs.append((HERE / "rt" / name, out / (name + ".o"), ["-O1", "-fno-builtin"]))

    def build(job):
        source, target, options = job
        if not newer(target, source, clang):
            call([clang, *PSP, *options, "-c", source, "-o", target])
        return target
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        objects = list(pool.map(build, jobs))
    call([args.host, "-O1", "-w", "-c", HERE / "rt/common.c", "-o", out / "host_common.o"])
    call([args.host, "-O1", "-w", "-c", HERE / "rt/host.c", "-o", out / "host_main.o"])
    return objects


def expected(args, source, out):
    exe = out / (source.stem + ".host.exe")
    options = CPP if source.suffix == ".cpp" else []
    # Clang 21 for x86 stops on some vectors of 64 bytes when it optimises.
    level = "-O0" if source.stem.startswith("vfpu") else "-O1"
    call([args.host, level, "-ffp-contract=off", "-fno-strict-aliasing", "-w", *options, "-I", HERE, "-c", source, "-o", exe.with_suffix(".o")])
    call([args.host, exe.with_suffix(".o"), out / "host_common.o", out / "host_main.o", "-o", exe])
    return call([exe], timeout=60)


def one(args, source, opt, objects, right, out):
    name = f"{source.stem}{opt}"
    options = CPP if source.suffix == ".cpp" else []
    try:
        call([args.llvm / "clang.exe", *PSP, "-ffp-contract=off", opt, *args.flags, *options, "-I", HERE, "-c", source, "-o", out / (name + ".o")])
        elf = out / (name + ".elf")
        call([args.llvm / "ld.lld.exe", "-T", HERE / "rt/psp.ld", "--gc-sections", "-u", "_start", out / (name + ".o"), *objects, "-o", elf])
        output = call([args.emu, f"--use-interpreter={args.mode}", f"--test-prx={elf}", f"--ms0={out / 'ms0'}"],
                      cwd=args.emu.parent, stdin=subprocess.DEVNULL, timeout=60)
    except (RuntimeError, subprocess.TimeoutExpired) as e:
        return name, str(e)
    if output == right:
        return name, ""
    diff = difflib.unified_diff(right.decode("latin-1").split("\n"), output.decode("latin-1").split("\n"), "PC", "PSP", lineterm="", n=0)
    return name, "\n".join(list(diff)[:12])


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("names", nargs="*")
    parser.add_argument("--random", type=int, default=0)
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--opt", default="-O0,-O1,-O2,-Os")
    parser.add_argument("--flags", type=str.split, default=[])
    parser.add_argument("--mode", choices=("slow", "fast", "none"), default="slow")
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("--root", type=pathlib.Path, default=os.environ.get("PSP_LLVM"), required="PSP_LLVM" not in os.environ)
    parser.add_argument("--llvm", type=pathlib.Path)
    parser.add_argument("--src", type=pathlib.Path)
    parser.add_argument("--out", type=pathlib.Path)
    parser.add_argument("--host", default="clang")
    parser.add_argument("--emu", type=pathlib.Path, required=True)
    args = parser.parse_args()
    args.llvm = args.llvm or args.root / "build/bin"
    args.src = args.src or args.root / "src"

    out = args.out or args.root / "tests"
    (out / "ms0").mkdir(parents=True, exist_ok=True)
    objects = support(args, out)
    vfpu = "-mvfpu" in args.flags
    sources = [p for p in sorted([*HERE.glob("*.c"), *HERE.glob("*.cpp")])
               if p.stem in args.names or (not args.names and (vfpu or not p.stem.startswith("vfpu")))]
    if vfpu and (not args.names or "vfpu_builtins" in args.names):
        source = out / "vfpu_builtins.c"
        source.write_text(generate_builtins.program((args.src / "clang/include/clang/Basic/BuiltinsMipsVFPU.def").read_text()), newline="\n")
        sources.append(source)
    for i in range(args.random):
        source = out / f"random{args.seed + i}.c"
        source.write_text(generate.program(random.Random(args.seed + i)), newline="\n")
        sources.append(source)
        if vfpu:
            source = out / f"vfpu_random{args.seed + i}.c"
            source.write_text(generate_vfpu.program(random.Random(args.seed + i)), newline="\n")
            sources.append(source)

    failed = total = 0
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        rights = list(pool.map(lambda s: expected(args, s, out), sources))
        jobs = [pool.submit(one, args, s, opt, objects, right, out) for s, right in zip(sources, rights) for opt in args.opt.split(",")]
        for job in jobs:
            name, problem = job.result()
            total += 1
            if problem:
                failed += 1
                print(f"FAILED {name}\n{problem}")
    print(f"{total - failed} of {total} passed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
