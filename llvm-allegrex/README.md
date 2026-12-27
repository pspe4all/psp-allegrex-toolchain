# LLVM, Clang and lld 23.1.8 for the Allegrex and the VFPU

| | |
|---|---|
| `fetch.py` | Gets the sources of our branch |
| `build.ps1` | Builds Clang, lld and the tools |
| `pspsdk.py`, `psplink.py` | newlib, pspsdk and pthread-embedded with Clang; compile and link a program with them |
| `lit.py` | The MIPS tests of LLVM, Clang and lld |
| `tests/` | Programs that run in the emulator |

## Build

**These scripts are for Windows**, with Visual Studio 2022 and its C++ tools, CMake, Ninja, Git and Python 3.
`PSP_LLVM` is the folder of the sources and the builds, outside of the repository.

```powershell
$env:PSP_LLVM = 'D:\psp-llvm'
python llvm-allegrex/fetch.py
llvm-allegrex\build.ps1 -Jobs 8
```

The programs are in `build\bin`. Compiling takes up to 1 GB of memory for each job.

On Linux or macOS, the options of CMake in `build.ps1` should do, without the two that choose `cl`. We have not tried it.

## Options

| Option | |
|---|---|
| `-mvfpu` | Vectors and matrices in the VFPU. Off by default |
| `-mvfpu-scalar`, or `-mvfpu-float` | Ordinary `float` too |
| `-Xclang -target-feature -Xclang +vfpu-raw` | The assembler leaves the code as it is, even where the hardware is known to fail |

In inline assembly, `C` asks for a VFPU register, `Yc` for a column and `Yr` for a row. The last two exist in Clang only.

## State

- Scalars, vectors of 2, 3 and 4, matrices, rows and columns work, and so does the assembler.
- Clang keeps values in `M400` to `M700` across calls, as [the convention](../docs/psp-vfpu-abi.md) allows.
- C++ exceptions: not tried, there is no libunwind nor libc++abi for the PSP yet.
- Automatic vectorisation is off: it lost time. To try it: `-mllvm -mips-vfpu-vectorize`.
- Clang's `matrix_type` does not become `vmmul`: call `vfpu_mul4`.

## With newlib and pspsdk

```powershell
python llvm-allegrex/pspsdk.py --fetch --newlib
python llvm-allegrex/psplink.py file.c -o program.elf -l pspgum -l pspgu
```

The first command gets the sources of pspdev (73 MB) and builds newlib 4.6, pthread-embedded and pspsdk, with
`pspsdk/pspgum_vfpu.patch`. It needs WSL for newlib, with `make`, `python3` and a C compiler there, and a GCC for Windows
in the `PATH` for one tool of pspsdk. The second links a
program at a fixed address: neither PRX nor `EBOOT.PBP` yet.
`psplink.py` has nothing to do with PSPLINK, the debugger of pspdev for a console.

## Test

```powershell
python llvm-allegrex/lit.py
```

Build the tools that these tests want first, with `llvm-allegrex\build.ps1 -Targets llvm-test-depends,clang-test-depends,lld-test-depends`.
The script lists the tests that fail, and compares them with those of an earlier run made with `--save`, if there is one.

The next one compiles the same programs for the PC and the PSP, and compares what they print. It needs a Clang for the PC
(`--host`) and our emulator, which is not public yet:

```powershell
python llvm-allegrex/tests/run.py --emu EMULATOR --random 20 --flags=-mvfpu
```
