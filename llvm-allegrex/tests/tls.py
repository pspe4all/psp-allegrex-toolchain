"""Check the variables of each thread (__thread) in the emulator, with tests/threads/tls.c: threads of the system and of pthread.

    python llvm-allegrex/tests/tls.py --emu EMULATOR [--root FOLDER]
"""
import argparse
import concurrent.futures
import os
import pathlib
import re
import subprocess
import sys
import tempfile

HERE = pathlib.Path(__file__).resolve().parent


def check(program, option, mode, root, emulator):
    subprocess.run([sys.executable, HERE.parent / "psplink.py", HERE / "threads/tls.c", "-o", program, "--root", root, option], check=True)
    run = subprocess.run([emulator, f"--use-interpreter={mode}", f"--test-prx={program}", f"--ms0={program.parent}"], stdin=subprocess.DEVNULL,
                         capture_output=True, text=True, errors="replace", timeout=60)
    said = run.stdout + run.stderr
    end = re.search(r"(\d+) passed, 0 failed.*", said)
    return bool(end) and int(end[1]) == 328, end[0] if end else said[-1000:]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--emu", type=pathlib.Path, required=True)
    parser.add_argument("--root", type=pathlib.Path, default=os.environ.get("PSP_LLVM"), required="PSP_LLVM" not in os.environ)
    args = parser.parse_args()
    failed = 0
    with tempfile.TemporaryDirectory() as temporary, concurrent.futures.ThreadPoolExecutor(4) as pool:
        jobs = {}
        for kind, option in ((".elf", "-O2"), (".prx", "-O2"), (".prx", "-O0")):
            for mode in ("slow", "none"):
                folder = pathlib.Path(temporary) / f"{len(jobs)}"
                folder.mkdir()
                jobs[f"{kind} {option} {mode}"] = pool.submit(check, folder / f"program{kind}", option, mode, args.root.resolve(), args.emu.resolve())
        for name, job in jobs.items():
            good, said = job.result()
            failed += not good
            print("ok  " if good else "FAIL", name, said, sep="  ")
    raise SystemExit(bool(failed))


if __name__ == "__main__":
    main()
