# LLVM, Clang and lld 23.1.8 for the Allegrex and the VFPU

| | |
|---|---|
| `fetch.py` | Gets the sources of our branch |
| `build.ps1` | Builds Clang, lld and the tools |
| `pspsdk.py`, `psplink.py` | newlib, pspsdk and pthread-embedded with Clang; compile and link a program with them |
| `pspsdk/cycles.c`, `cycles_count.c` | Count the cycles of the instructions on a real PSP |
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
- The code is scheduled with the cycles of each instruction, some of them measured on a real PSP.
- C++ exceptions work in our emulator, in a PRX too, with the libunwind and libc++abi that `tests/exceptions.py` builds,
  without threads. They are not part of the installed libraries yet, and we have not tried them on a real PSP.
- In a program that uses `-mvfpu`, compile all the C++ that an exception goes through with it.
- Compile that code with this LLVM, from `d426134b5c`: before, a PRX found no unwind tables.
- Automatic vectorisation is off: it lost time. To try it: `-mllvm -mips-vfpu-vectorize`.
- Clang's `matrix_type` does not become `vmmul`: call `vfpu_mul4`.

## With newlib and pspsdk

```powershell
python llvm-allegrex/pspsdk.py --fetch --newlib
python llvm-allegrex/psplink.py file.c -o program.elf -l pspgum -l pspgu
python llvm-allegrex/psplink.py file.c -o EBOOT.PBP -l pspgum -l pspgu --title "My program"
```

The first command gets the sources of pspdev (73 MB) and builds newlib 4.6, pthread-embedded and pspsdk, with
`pspsdk/pspgum_vfpu.patch` and `pspsdk/psp-prxgen.patch`. It needs WSL for newlib, with `make`, `python3` and a C compiler there, and a GCC for Windows
in the `PATH` for four tools of pspsdk. The name of the output chooses what `psplink.py` makes:

| Output | |
|---|---|
| `.elf` | A program at a fixed address, for an emulator |
| `.prx` | The same, which the PSP can load anywhere. With `--module`, a module that has its own `module_start` |
| `.PBP` | For the menu of the PSP: copy it to `PSP/GAME/a-name/EBOOT.PBP`. It is not signed, so it needs a custom firmware |

`psplink.py` has nothing to do with PSPLINK, the debugger of pspdev for a console.

## Count cycles on a PSP

`cycles.c` runs 79 sequences of instructions and writes `cycles.txt`. It reads `Count`, the cycle counter of the
processor, which only the kernel can do: a small module does it, with the interrupts off for about 20 milliseconds.
Put both files in the same folder of `PSP/GAME`:

```powershell
python llvm-allegrex/psplink.py llvm-allegrex/pspsdk/cycles_count.c -o cycles_count.prx --module
python llvm-allegrex/psplink.py llvm-allegrex/pspsdk/cycles.c -o EBOOT.PBP -l psppower --title "Cycles"
```

What we learnt from it, where it differs from the figures that were known:

| Instruction | Before the next one | Result |
|---|---|---|
| `vmin`, `vmax`, `vsge`, `vslt`, `vscmp`, `vsgn` | 1 | 5 |
| `add.s`, `mul.s`, `mov.s` | 1 | 5 |
| `div.s` | 30 | 31 |
| `sqrt.s` | 29 | 30 |

The clock came out at 360 MHz where 333 were asked, and we do not know why yet: results from other models are welcome.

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
python llvm-allegrex/tests/exceptions.py --emu EMULATOR
```

The last one throws C++ exceptions, with vectors in the VFPU, at a fixed address and in a PRX.
