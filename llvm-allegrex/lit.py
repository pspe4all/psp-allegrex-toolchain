"""Run the MIPS tests of LLVM, Clang and lld, and compare the failures with those of the LLVM we started from.

    python llvm-allegrex/lit.py [--root FOLDER] [--jobs 18] [--save] [part ...]

    --save  these failures become the reference: only with the unmodified sources
    part    only the tests whose path contains it
"""
import argparse
import concurrent.futures
import os
import pathlib
import re
import subprocess
import sys


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("parts", nargs="*")
    parser.add_argument("--root", type=pathlib.Path, default=os.environ.get("PSP_LLVM"), required="PSP_LLVM" not in os.environ)
    parser.add_argument("--jobs", type=int, default=18, help="over the three projects, which run together")
    parser.add_argument("--save", action="store_true")
    args = parser.parse_args()

    build, src = args.root / "build", args.root / "src"
    groups = {
        "llvm": [p for p in sorted((src / "llvm/test").rglob("Mips")) if p.is_dir() and "exegesis" not in str(p) and "Verifier" not in str(p)],
        "clang": [p for p in sorted((src / "clang/test").rglob("*")) if p.is_file() and p.suffix in (".c", ".cpp", ".m", ".s", ".S", ".cl")
                  and (re.search("mips|allegrex", p.name, re.I) or "Mips" in p.parts)],
        "lld": [p for p in sorted((src / "lld/test").rglob("*mips*")) if p.is_file() and "Inputs" not in p.parts],
    }
    if args.parts: # the files, to choose among them
        groups["llvm"] = [f for p in groups["llvm"] for f in p.rglob("*.*") if f.suffix in (".ll", ".s", ".mir", ".txt", ".test")]

    def run(name):
        where = build / "test" if name == "llvm" else build / "tools" / name / "test"
        tests = [str(where / p.relative_to(src / name / "test")) for p in groups[name]
                 if not args.parts or any(x in p.as_posix() for x in args.parts)]
        if not tests:
            return set(), f"{name}: nothing"
        listing = args.root / f"lit-{name}.txt"
        listing.write_text("\n".join(tests))
        p = subprocess.run([sys.executable, build / "bin/llvm-lit.py", "-s", "-v", "-j", str(args.jobs * 2 // 3 if name == "llvm" else max(1, args.jobs // 6)), "@" + str(listing)],
                           capture_output=True, text=True, errors="replace")
        out = p.stdout + p.stderr
        (args.root / f"lit-{name}.log").write_text(out, encoding="utf-8")
        found = set(re.findall(r"^\s+(\w+ :: \S+)$", out, re.M))
        numbers = re.findall(r"^\s*(Failed|Passed|Unsupported|Unresolved|Expectedly Failed)\s*:\s*(\d+)", out, re.M)
        line = f"{name}: " + (", ".join(f"{k} {v}" for k, v in numbers) or f"exit {p.returncode}")
        if p.returncode and not found:
            line += "\n" + out[-2000:]
        return found, line

    failures = set()
    with concurrent.futures.ThreadPoolExecutor(3) as pool:
        for found, line in pool.map(run, groups):
            print(line, flush=True)
            failures |= found
    reference = args.root / "lit-reference.txt"
    if args.save:
        reference.write_text("\n".join(sorted(failures)))
        print(len(failures), "failures saved")
        return 0
    known = set(reference.read_text().split("\n")) if reference.exists() else set()
    new = sorted(failures - known)
    print(f"{len(failures)} failures, {len(new)} new")
    print("\n".join(new))
    return 1 if new else 0


if __name__ == "__main__":
    sys.exit(main())
