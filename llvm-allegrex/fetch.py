"""Get the sources of our LLVM for the PSP, from the branch of our fork on GitHub.

    python llvm-allegrex/fetch.py [--root FOLDER]

FOLDER holds the sources and the builds, outside of this repository; the variable PSP_LLVM gives it too.
The sources go to FOLDER/src, which must not exist: a Git repository without the history, and only with the folders that the
build reads. build.ps1 comes next. To follow LLVM, make a new branch from its next release and rebase ours on it.
"""
import argparse
import os
import pathlib
import subprocess
import sys

URL = "https://github.com/pspe4all/llvm-project.git"
BRANCH = "allegrex-v23.1.8"
COMMIT = "3e22502cd473c82d29f58b105d8936dcd68c6ea3"  # The one that our tests have checked
PARTS = ["llvm", "clang", "lld", "cmake", "third-party", "libunwind", "libcxx", "libcxxabi", "libc", "runtimes", "compiler-rt"]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--root", type=pathlib.Path, default=os.environ.get("PSP_LLVM"), required="PSP_LLVM" not in os.environ)
    args = parser.parse_args()
    source = args.root / "src"
    if source.exists():
        sys.exit(f"{source} is there already")
    args.root.mkdir(parents=True, exist_ok=True)

    def git(*command):
        subprocess.run(["git", "-C", str(source), *command], check=True)

    subprocess.run(["git", "clone", "--depth", "1", "--filter=blob:none", "--no-checkout", "--branch", BRANCH,
                    "--config", "core.autocrlf=false", "--config", "core.longpaths=true", URL, str(source)], check=True)
    git("sparse-checkout", "set", *PARTS)
    git("fetch", "--depth", "1", "--filter=blob:none", "origin", COMMIT)  # The branch may have gone further.
    git("checkout", "-B", BRANCH, COMMIT)


if __name__ == "__main__":
    main()
