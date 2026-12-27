"""libc.py EMULATOR WANTED PROGRAM... : compares what the programs made from libc.c print with WANTED, the output of the same program on the PC.

The mathematical functions may differ from those of the PC: this gives the greatest distance for each, in units of the last place.
"""
import collections, pathlib, re, subprocess, sys

LIMIT = 4  # beyond, a function is reported


def order(text):
    """A number for each value, so that neighbours follow each other."""
    x, n = int(text, 16), len(text) * 4
    return x if x < 1 << (n - 1) else (1 << (n - 1)) - x


def main(emulator, wanted, *programs):
    wanted, bad = open(wanted).read().split("\n"), 0
    ms0 = pathlib.Path(programs[0]).resolve().parent / "ms0"
    ms0.mkdir(exist_ok=True)
    for program in programs:
        for mode in ("slow", "none"):
            p = subprocess.run([emulator, "--use-interpreter=" + mode, "--test-prx=" + program, "--ms0=" + str(ms0)], cwd=pathlib.Path(emulator).parent,
                               stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, errors="replace", timeout=300)
            lines, wrong, far = p.stdout.split("\n"), [], collections.Counter()
            for i, want in enumerate(wanted):
                line = lines[i] if i < len(lines) else "(missing)"
                if line == want:
                    continue
                a, b = line.split(), want.split()
                if re.match("(double|float) ", want) and a[:-1] == b[:-1]:
                    far[" ".join(b[:2])] = max(far[" ".join(b[:2])], abs(order(a[-1]) - order(b[-1])))
                else:
                    wrong.append((line, want))
            over = {f: n for f, n in far.items() if n > LIMIT}
            print(f"{pathlib.Path(program).name}, --use-interpreter={mode}: {len(wanted)} lines, {len(wrong)} wrong, {len(far)} functions with other last bits, {over or 'none'} beyond {LIMIT}")
            for line, want in wrong[:8]:
                print("  printed ", line[:200], "\n  expected", want[:200])
            bad += bool(wrong) + bool(over)
    return bad


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:]) != 0)
