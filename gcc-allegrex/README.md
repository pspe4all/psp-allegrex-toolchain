# GCC 16.2 for the Allegrex and the VFPU

| | |
|---|---|
| `build.sh` | Builds binutils, GCC, libgcc and libsupc++, in a folder outside of the repository |
| `newlib.sh` | Builds the C library, newlib, with this compiler |
| `threads.sh` | For programs with several threads: `__thread` variables and C++ exceptions. Run it after each build of GCC |
| [`instrument.sh`](instrument/README.md) | To measure a program, find its errors, and optimise it from a real run |
| `tests/` | Test programs |

## Build

On Linux or WSL. You need a C++ compiler, `make`, `git`, `patch`, `flex`, `bison`, `m4`, `python3` and about 6 GB.
`PSP_GCC` is the folder of the sources and the builds.

1. Get the five archives. `build.sh` checks them against `archives.sha512`.

```sh
export PSP_GCC=$HOME/psp-gcc
mkdir -p $PSP_GCC/dl && cd $PSP_GCC/dl
curl -LO https://ftp.gnu.org/gnu/gcc/gcc-16.2.0/gcc-16.2.0.tar.xz
curl -LO https://ftp.gnu.org/gnu/binutils/binutils-2.44.tar.xz
for f in gmp-6.3.0.tar.bz2 mpfr-4.2.2.tar.bz2 mpc-1.3.1.tar.gz; do curl -LO https://gcc.gnu.org/pub/gcc/infrastructure/$f; done
```

2. Back in this repository, build. The script gets our changes from the forks, at the commits written in it.

```sh
bash gcc-allegrex/build.sh
```

The result is in `$PSP_GCC/install`; put `$PSP_GCC/install/bin` in your `PATH`. `JOBS` sets the number of tasks (8).

For the C library, take the branch `allegrex-v4.6.0` of [pspdev/newlib](https://github.com/pspdev/newlib):

```sh
bash gcc-allegrex/newlib.sh NEWLIB_SOURCES
```

It goes to `$PSP_GCC/newlib/psp`, where GCC does not look by itself. Instead of `-ffreestanding`, give it:

```sh
psp-gcc -march=allegrex -mabi=eabi -msingle-float -G0 -O2 -isystem $PSP_GCC/newlib/psp/include -c file.c
```

To link a whole program you also need pspsdk and pthread-embedded, that these scripts do not build:
[`tests/libc.sh`](tests/libc.sh) shows the commands.

### Several threads

`build.sh` makes the libraries of GCC before those of the PSP, so without threads: `__thread` variables are shared by all the
threads, and two threads cannot safely throw C++ exceptions together. Once you have a C library and pspsdk, run:

```sh
bash gcc-allegrex/threads.sh NEWLIB PSPSDK
```

NEWLIB and PSPSDK are folders with `include` and `lib`. The script changes `libgcc.a` and `libsupc++.a` in
`$PSP_GCC/install`; it needs `$PSP_GCC/src` and `$PSP_GCC/build` too, so keep them. Run it again after each build of GCC.

- After it, a program that uses `__thread` or C++ exceptions needs pspsdk and a C library.
- Only the thread that calls `exit` has the destructors of its `thread_local` objects run.
- Checked in our emulator only, not on a PSP yet.

## Options

| Option | |
|---|---|
| `-mvfpu` | Vectors and matrices in the VFPU. Off by default |
| `-mvfpu-scalar` | Ordinary `float` too |
| `-mvfpu-preserved` | Keep values in `M400` to `M700` across a call: only if the whole program follows [the convention](../docs/psp-vfpu-abi.md) |
| `-mvfpu-regs=m0-m5` | Leave the other matrices to code written by hand. The last one goes from `m4` to `m7` |
| `-Wa,-mno-fix-allegrex` | The assembler leaves the code as it is, even where the hardware is known to fail |

## State

- Scalars, pairs, quads and 4x4 matrices work. Triplets and 3x3 matrices only through the functions of
  `psp_vfpu.h`, 2x2 matrices only through the functions `__builtin_vfpu_..._p`.
- Automatic vectorisation: with `-O3 -ffast-math` only, because the VFPU changes very small numbers.
- The code is scheduled with [the cycles measured on a real PSP](../llvm-allegrex/README.md#cycles).
- C++ works, exceptions included. Only the part of libstdc++ that needs no system is built.
- By default the assembler avoids known hardware faults: it replaces a vector `vdiv` by several `vdiv.s`, adds `vnop`
  after `sv.q ..., wb`, and refuses `lvl.q` and `lvr.q`, which damage the FPU.

## Test

```sh
bash gcc-allegrex/tests/build.sh       # the programs, the generated code, the layout of structures
bash gcc-allegrex/tests/errata.sh      # the assembler, line by line
```

These two need no emulator. The next one runs the programs that `build.sh` made, and compares what they print with the
same program on the PC. It needs our emulator, which is not public yet:

```sh
python3 gcc-allegrex/tests/run.py EMULATOR $PSP_GCC/out
```

Other programs, that the same `run.py` runs next:

```sh
# the tests of LLVM, compiled by GCC
bash gcc-allegrex/tests/common.sh llvm-allegrex/tests
# 20 programs cut in two, from number 1: the halves of Clang, on Windows with Git Bash, then those of GCC, on Linux or WSL
bash gcc-allegrex/tests/mix-llvm.sh CLANG $PSP_GCC/out 1 20
bash gcc-allegrex/tests/mix.sh 1 20
```

The C library has its own pair. PSPSDK is the folder with the `include` and `lib` of pspsdk and pthread-embedded, already
built, and `psp-fixup-imports` must be in the `PATH`, or named by `FIXUP`. The pspsdk that
`llvm-allegrex/pspsdk.py` builds is for Clang only: GCC has its own `__dso_handle`, and the link fails.

```sh
bash gcc-allegrex/tests/libc.sh $PSP_GCC/newlib/psp PSPSDK try -O2
python3 gcc-allegrex/tests/libc.py EMULATOR $PSP_GCC/out-libc/libc.want $PSP_GCC/out-libc/try.elf
```

Several threads, after `threads.sh`, with the same libraries. `PTHREAD` is the folder of the headers of pthread-embedded, if they
are not among those of NEWLIB:

```sh
bash gcc-allegrex/tests/threads.sh NEWLIB PSPSDK EMULATOR
```
