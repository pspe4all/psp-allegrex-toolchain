"""Check "psplink.py --profile" and profile.py in the emulator: the number of calls exactly, the times roughly.

    python llvm-allegrex/tests/profile.py --emu EMULATOR [--root FOLDER]
"""
import argparse
import concurrent.futures
import importlib.util
import os
import pathlib
import subprocess
import sys
import tempfile

HERE = pathlib.Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("psp_profile", HERE.parent / "profile.py")  # "profile" is also in Python
profile = importlib.util.module_from_spec(spec)
spec.loader.exec_module(profile)

CALLS = {"main": 1, "parent": 3, "leaf": 3 * 1000 + 10 + 20 * 100, "fibonacci": 1973, "between": 10, "jumps": 10, "lands": 10, "other": 20,
         "waits": 3 + 10 + 20}


def check(folder, kind, options, mode, root, emulator):
    program = folder / f"program{kind}"
    subprocess.run([sys.executable, HERE.parent / "psplink.py", HERE / "profile/calls.c", "-o", program, "--profile", "--root", root, *options], check=True)
    run = subprocess.run([emulator, f"--use-interpreter={mode}", f"--test-prx={program}", f"--ms0={folder}"], stdin=subprocess.DEVNULL,
                         capture_output=True, text=True, timeout=60)
    found = list(folder.glob("**/profile.out"))
    if not found:
        return [f"no profile.out: {run.returncode} {run.stdout[-500:]} {run.stderr[-500:]}"]
    elf = program if kind == ".elf" else folder / "program.objects/program.elf"
    functions, edges, cycles, lost, _ = profile.summary(found[0], elf, root / "build/bin/llvm-nm.exe")
    bad = [f"{n}: {functions[n].calls if n in functions else 0} calls, not {c}" for n, c in CALLS.items() if n not in functions or functions[n].calls != c]
    if bad:
        return bad
    if not 0 < lost == 301 - functions["deep"].calls < 60:
        bad.append(f"deep: {functions['deep'].calls} calls and {lost} lost")
    if edges["parent", "leaf"][0] != 3000 or edges["fibonacci", "fibonacci"][0] != 1972 or edges["(start of a thread)", "other"][0] != 20:
        bad.append("the callers")
    fake = any("FAKE" in o for o in options)
    if fake != bool(cycles):
        bad.append("not the counters expected")
    if fake:  # waits: 180 ms at 1000 cycles, 400 of them for the memory, and a miss
        expected = [180000, 0, 72000, 0, 0, 0, 0, 180]
        if functions["waits"].self != expected or [functions[n].total for n in ("parent", "lands", "other")] != [60000, 20000, 100000]:
            bad.append(f"counters: {functions['waits']} {functions['parent']}")
    else:  # 60, 20 and 100 ms of waits; the emulator is not exact
        for n, ms in {"parent": 60, "lands": 20, "other": 100, "waits": 180}.items():
            if not 0.9 * ms < functions[n].total / 1000 < 1.5 * ms:
                bad.append(f"{n}: {functions[n].total / 1000:.1f} ms, not {ms}")
        if functions["parent"].self[0] > 20000:
            bad.append(f"parent alone: {functions['parent'].self[0] / 1000:.1f} ms")
    return bad


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--emu", type=pathlib.Path, required=True)
    parser.add_argument("--root", type=pathlib.Path, default=os.environ.get("PSP_LLVM"), required="PSP_LLVM" not in os.environ)
    args = parser.parse_args()
    failed = 0
    with tempfile.TemporaryDirectory() as temporary, concurrent.futures.ThreadPoolExecutor(4) as pool:
        jobs = {}
        for kind, options in ((".elf", ["-O2"]), (".prx", ["-O2"]), (".prx", ["-O0", "-DEXIT_GAME"]), (".elf", ["-O2", "-DPROFILE_FAKE=fake_counters"])):
            for mode in ("slow", "none"):
                folder = pathlib.Path(temporary) / f"{len(jobs)}"
                folder.mkdir()
                jobs[f"{kind} {' '.join(options)} {mode}"] = pool.submit(check, folder, kind, options, mode, args.root.resolve(), args.emu.resolve())
        for name, job in jobs.items():
            bad = job.result()
            failed += bool(bad)
            print("FAIL" if bad else "ok  ", name, *bad, sep="  ")
    raise SystemExit(bool(failed))


if __name__ == "__main__":
    main()
