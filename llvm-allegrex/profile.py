"""Show what "psplink.py --profile" measured: the time that each function takes.

    python llvm-allegrex/profile.py program.elf [profile.out] [--root FOLDER] [--sort self|total|calls] [--top 40]
                                          [--callers name]

    program.elf  the program at its fixed address, or for a PRX or an EBOOT.PBP, the .elf in the folder NAME.objects
    profile.out  what the program wrote in its folder on the PSP
    --callers    who calls this function, and what it calls

self is the time in the function without those that it calls, total with them: in thousands of cycles when the program had the
counters of the processor, else in milliseconds. The cost of the measure is taken away; a "~" marks the functions so short that
this cost is most of what was measured: trust their number of calls only.

With the counters, the next columns say which part of self the processor waited: for itself, for the memory, the FPU, the VFPU,
and in the idle thread. Then the misses in the caches of instructions and data, for each call.
"""
import argparse
import collections
import os
import pathlib
import struct
import subprocess
import sys


COUNTERS = 8
HEADER, PAIR = struct.Struct("<8s6I16Q"), struct.Struct("<4I2Q8Q")
Pair = collections.namedtuple("Pair", "caller function calls total below self")
Function = collections.namedtuple("Function", "calls self total measured")  # self: of each counter


def read(file):
    data = file.read_bytes()
    if len(data) < HEADER.size or data[:8] != b"PSPPROF\0":
        sys.exit(f"{file} was not written by profile.c")
    _, cycles, anchor, count, lost, tries, _, *costs = HEADER.unpack_from(data)
    if len(data) != HEADER.size + count * PAIR.size:
        sys.exit(f"{file} is not whole")
    costs = [c / tries for c in costs]
    pairs = []
    for caller, function, calls, _, total, below, *own in PAIR.iter_unpack(data[HEADER.size:]):
        pairs.append(Pair(caller, function, calls, total, below, own))
    return cycles, anchor, lost, costs[:COUNTERS], costs[COUNTERS:], pairs


def names(elf, nm):
    text = subprocess.run([str(nm), "--demangle", "--defined-only", str(elf)], capture_output=True, text=True, check=True).stdout
    table = {}
    for line in text.splitlines():
        address, kind, name = line.split(" ", 2)
        if kind in "tTwW":
            table.setdefault(int(address, 16), name)
    return table


def summary(file, elf, nm):
    """The functions by name, the calls and the total of each pair of names, and the rest of the file."""
    cycles, anchor, lost, inside, around, pairs = read(file)
    table = names(elf, nm)
    here = next(a for a, n in table.items() if n == "psp_profile_write")

    def name(address):
        return table.get(address - anchor + here, hex(address)) if address else "(start of a thread)"
    made = collections.Counter()  # calls that each function made
    for p in pairs:
        made[p.caller] += p.calls
    each = inside[0] + around[0]
    calls, total, own, edges = collections.Counter(), collections.Counter(), {}, {}
    for p in pairs:
        calls[p.function] += p.calls
        time = max(0.0, p.total - p.below * each - (p.calls * inside[0] if p.total else 0))
        total[p.function] += time
        own[p.function] = [a + b for a, b in zip(own.get(p.function, [0] * COUNTERS), p.self)]
        edges[name(p.caller), name(p.function)] = p.calls, time
    functions = {}
    for f, measured in own.items():
        real = [max(0.0, m - calls[f] * i - made[f] * a) for m, i, a in zip(measured, inside, around)]
        functions[name(f)] = Function(calls[f], real, total[f], measured[0])
    return functions, edges, cycles, lost, each


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("elf", type=pathlib.Path)
    parser.add_argument("out", nargs="?", type=pathlib.Path, default=pathlib.Path("profile.out"))
    parser.add_argument("--root", type=pathlib.Path, default=os.environ.get("PSP_LLVM"), required="PSP_LLVM" not in os.environ)
    parser.add_argument("--sort", choices=("self", "total", "calls"), default="self")
    parser.add_argument("--top", type=int, default=40)
    parser.add_argument("--callers")
    args = parser.parse_args()
    functions, edges, cycles, lost, cost = summary(args.out, args.elf, args.root / "build/bin/llvm-nm.exe")
    unit = "kcycles" if cycles else "ms"
    if args.callers:
        for (a, b), (calls, total) in sorted(edges.items(), key=lambda x: -x[1][1]):
            if args.callers in (a, b):
                print(f"{total / 1000:12.3f} {unit} {calls:10} calls  {a} -> {b}")
        return
    everything = sum(f.self[0] for f in functions.values()) or 1
    more = f"{'itself':>7}{'memory':>7}{'FPU':>5}{'VFPU':>5}{'idle':>5} {'I miss':>7}{'D miss':>7}" if cycles else ""
    print(f"{'self ' + unit:>13} {'%':>5} {'total ' + unit:>13} {'calls':>9} {'self/call':>10}  {more} function")
    key = {"calls": lambda f: f.calls, "self": lambda f: f.self[0], "total": lambda f: f.total}[args.sort]
    for n, f in sorted(functions.items(), key=lambda x: -key(x[1]))[:args.top]:
        mark = "~" if f.self[0] < f.measured / 2 else " "
        if cycles:
            waits = [f"{100 * w / (f.self[0] or 1):.0f}%" for w in f.self[1:6]]
            more = "{:>7}{:>7}{:>5}{:>5}{:>5} ".format(*waits) + "".join(f"{m / f.calls:7.1f}" for m in f.self[6:])
        print(f"{f.self[0] / 1000:13.3f} {100 * f.self[0] / everything:5.1f} {f.total / 1000:13.3f} {f.calls:9} {f.self[0] / f.calls:10.1f}{mark} {more} {n}")
    print(f"\n{len(functions)} functions. self/call is in {'cycles' if cycles else 'microseconds'}; "
          f"the measure added {cost:.2f} to each call, now taken away.")
    if lost:
        print(f"{lost} calls were lost: more than 256 functions deep, or more than 3072 pairs of a caller and a function.")


if __name__ == "__main__":
    main()
