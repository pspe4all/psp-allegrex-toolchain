# LLVM, Clang and lld 23.1.8 for the Allegrex and the VFPU

| | |
|---|---|
| `fetch.py` | Gets the sources of our branch |
| `build.ps1` | Builds Clang, lld and the tools |
| `pspsdk.py`, `psplink.py` | newlib, pspsdk and pthread-embedded with Clang; compile and link a program with them |
| `cycles.py` | Computes the cycles that each function of a listing takes |
| `profile.py` | Shows where a program spends its time, measured on the PSP |
| `cyclemap.py`, `pspsdk/cyclemap*.c` | Measure the pitch and the latency of the instructions on a real PSP |
| `pspsdk/cycles.c`, `cycles_count.c` | The first, simpler measure |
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
- The code is scheduled with the cycles of the instructions, measured on a real PSP except for those listed [below](#cycles).
- Once the registers are chosen, the order still respects them: one instruction in each cycle, and the results of the VFPU in
  order. `vcmp` and `bvt` always stay side by side, and the processor waits for 7 cycles between them: separating them was tried
  and gained nothing, as what is compared is nearly always the last result.
- The pointers of a loop advance while a result of the FPU or the VFPU is awaited. `-funroll-loops` often fills the waits much
  better, for more code: it is off by default.
- An `if` or a loop on one bit of what `__builtin_vfpu_vcmp_q` gives (16: any number, 32: all of them) becomes `vcmp.q`, then
  `bvt` or `bvf`, without an integer register. When that bit chooses between two vectors, `vcmovt` does it without a branch,
  unless one of them needs several divisions or a square root, which a branch can skip. With two bits, or a result used
  elsewhere, `mfvc` stays. A choice made by two numbers follows the same rule, except when one is zero or almost: such a test
  avoids a division by zero, and the quotient is nearly always needed.
- `__thread` works, through a call to `__emutls_get_address`. Ours (`pspsdk/emutls.c`) also tells apart the threads made by
  `sceKernelCreateThread`, which `pthread_getspecific` does not. A thread that ends and starts again may find its old values.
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

## Cycles

`cycles.py` computes the cycles of each function of a listing. It supposes that everything is in the caches already, and takes the
longest path, without the loops:

```sh
psp-objdump -d -M gpr-names=32 file.o > file.dis
python llvm-allegrex/cycles.py file.dis
```

Its rules come from about 12 300 short sequences run on a PSP-2001 (firmware 6.61, 333 MHz), between two readings of the hardware
counters. It gives the exact count for 11 916 of the 11 926 sequences that it knows; the others are branches, cache misses and a few
special instructions. The rules were adjusted on these same sequences. The 79 of `cycles.c`, made before, are the only independent
check: 78 are exact.

| Instruction | Before the next one | Result |
|---|---|---|
| `lw`, `lwc1`, `mtc1`, `mfc1` | 1 | 3 |
| `add.s`, `mul.s`, `mov.s` | 1 | 5 |
| `c.lt.s`, then `bc1t` | 1 | 1 |
| `div.s`, `sqrt.s` | 30, 29 | 31, 30 |
| `mult`, then `mflo` | 1 | 3 to 6, by the size of `rt` |
| `madd`, `msub` | 4 to 6, by the size of `rt` | 3 to 6 |
| `div` | 1 | 18 for a small dividend, 34 otherwise; one more for `mfhi` |
| `sv.s`, `sv.q` | 7: 5 for the processor, 2 more for the memory | |
| `mfv` | 6 | 3 after these 6 |
| `vmov`, `lv`, `mtv` | 1 | 3 |
| `vadd`, `vmul`, `vscl`, `vmin`, `vfim`, `viim` | 1 | 5 |
| `vdot`, `vrcp.s`, `vsin.s` | 1 | 7 |
| `vrcp.q`, `vtfm4.q` | 4 | 7 for the last number, 10 for the first |
| `vmscl.q` | 4 | 5 to 8 |
| `vrndi.s`, `vrndi.q` | 3, 12 | 5, 14 |
| `vdiv.s`, `vdiv.q` | 14, 56 | 17, 59 |
| `vmmul.q` | 16 | 7 to 22 |
| `vsync`, `vflush` | 4, 5 | |
| a branch and the instruction after it | 4 taken, 2 not taken | |

What the PSP taught us:

- A long instruction of the VFPU is a series of parts, and **the last number of its result comes first**.
- An instruction of the VFPU never writes before the one that precedes it: a `vmov` after a `vdot` waits, even if they share
  nothing. Only `vcmp` escapes this.
- Three parts may wait before the VFPU. At the fourth, the processor waits too.
- Two writes to the same register of the FPU are at least 5 cycles apart, even after `mtc1`. So Clang counts 4 cycles for `mtc1`
  and `lwc1`, not 3: the next instruction often writes the same register, and 3 made our test programs 3 % slower by `cycles.py`.
- An integer product depends on its second operand, `rt`: 3 cycles if it fits in one byte, 4 in two, 5 in three, 6 beyond. So Clang
  puts the smaller number in `rt`. A division depends on the dividend only: it is small from 0 to 7fffh for `div` (a negative one
  always takes 34 cycles), and up to ffffh for `divu`. These rules give the exact count for the 8 151 sequences measured for them.
- `neg.s` and `abs.s` do not change the sign of a NaN. Clang uses both, for `-x` and for `fabsf`.
- A miss in the data cache costs 54 cycles when they follow each other, and from 58 to 78 for the first.

One cycle is not explained, in `sv` right after `lv` and in repeated `vadd.q`, `sv.q`. Not measured: other clocks, a branch on `vcmp`,
and `svl.q`, `svr.q`, `mfvc`, `mtvc`. For some instructions we measured only a sister, such as `addu` for `subu`.

[PPSSPP](https://www.ppsspp.org/docs/psp-hardware/cpu/timing/) has published its own measures, made with the same counters. They
differ on two points: there, the width of an instruction of the VFPU changes nothing, and `mtc1` gives its result after 4 cycles.

### Measure on your PSP

`cyclemap.py` writes the sequences and the program that runs them. Copy the folder to `PSP/GAME`; the PSP needs a custom firmware.
Then read the file that it wrote, `cyclemap.out`, beside `cyclemap.json`:

```powershell
python llvm-allegrex/cyclemap.py make cyclemap
python llvm-allegrex/cyclemap.py read cyclemap.out
```

`cycles.c` runs 79 sequences only, and writes `cycles.txt`. Put both files in the same folder of `PSP/GAME`:

```powershell
python llvm-allegrex/psplink.py llvm-allegrex/pspsdk/cycles_count.c -o cycles_count.prx --module
python llvm-allegrex/psplink.py llvm-allegrex/pspsdk/cycles.c -o EBOOT.PBP -l psppower --title "Cycles"
```

## Where a program spends its time

`--profile` makes a program measure each of its functions. It writes `profile.out` in its folder when it ends, and `profile.py`
makes a table of it: the calls, the time in the function alone, and with those that it calls. `--callers NAME` shows who calls it.

```powershell
python llvm-allegrex/psplink.py file.c -o EBOOT.PBP --profile
python llvm-allegrex/profile.py EBOOT.objects/EBOOT.elf profile.out
```

With `profile_count.prx` beside `EBOOT.PBP` and a custom firmware, the table has the counters of the processor: cycles, waits for the
memory, the FPU and the VFPU, and cache misses. Without it, the time comes from the clock of the system, to the microsecond.

- It ran on a real PSP with `pspsdk/profile_try.c`. A measured call costs 118 cycles, which the table takes away.
- The time goes on in a function that waits, or that another thread interrupts.
- newlib and the system are not measured apart: they count in the function that calls them.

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
python llvm-allegrex/tests/tls.py --emu EMULATOR
python llvm-allegrex/tests/profile.py --emu EMULATOR
python llvm-allegrex/cyclemap.py check --emu EMULATOR
```

`exceptions.py` throws C++ exceptions, with vectors in the VFPU, at a fixed address and in a PRX. `tls.py` checks `__thread`, and
`profile.py` checks `--profile`. `cyclemap.py check` works without `--emu` too: a model of the PSP takes its place.
