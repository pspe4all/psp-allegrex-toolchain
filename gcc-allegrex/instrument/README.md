# Measure and check a program with GCC

`instrument.sh` builds what GCC lacks for this: a complete `libgcov`, and `libpspinstr.a`, under the BSD licence. It needs newlib and
pspsdk, already built, as [`tests/libc.sh`](../README.md#test) does.

```sh
bash gcc-allegrex/instrument.sh $PSP_GCC/newlib/psp PSPSDK
```

Then link the program with `-lpspinstr`: it takes only what it uses. A program can change the settings, declared in
[`psp_instrument.h`](psp_instrument.h).

> **Checked in our emulator only, not on a real PSP.**

## Optimise from a real run

1. Compile and link with `-O2 -fprofile-generate`.
2. Run the program and use it as usual. When it ends, it writes `gcov.bin` in its folder. If it never ends, it must call
   `psp_gcov_dump("ms0:/gcov.bin")`.
3. On the PC, `psp-gcov-tool merge-stream gcov.bin` puts the results beside the `.o` files.
4. Compile again with `-O2 -fprofile-use`, the same other options and the same names of `.o` files.

GCC then places the branches better, chooses which functions to inline, and turns the most frequent calls through a pointer into
direct calls.

## See which lines ran

Compile and link with `--coverage -O0`, do the same up to step 3, then run `psp-gcov file.o`. Each line of the `.gcov` file has the
number of times that it ran.

## Measure the time

| | `-finstrument-functions` | `-pg` |
|---|---|---|
| What is measured | The start and the end of each call, in microseconds | The number of calls, and 1000 times per second the last function **called** |
| Other options | None | `-fno-optimize-sibling-calls`, or pspsdk confuses some functions |
| File written | `times.txt`, or `psp_times_dump()` | `gmon.out`, or `gprof_stop()` of pspsdk |
| Read it on the PC | `python3 gcc-allegrex/instrument/report.py prog.elf times times.txt` | `psp-gprof -b prog.elf gmon.out` |

- The first one slows small functions down a lot. Leave some out with `-finstrument-functions-exclude-function-list=` or
  `-finstrument-functions-exclude-file-list=`.
- The time is that of the clock: it includes the waits and the other threads.
- A function left by `longjmp` may be counted until the end of the one that called it.
- `libpspinstr.a` has its own `_mcount`: that of pspsdk loses some of the eight integer and eight `float` arguments.

## Find errors

| Errors | Options |
|---|---|
| Integer overflow, division by zero, index out of an array, address not aligned... | `-fsanitize=undefined` |
| Number too large for an integer | Add `-fsanitize=float-cast-overflow` |
| Addresses: outside a block, an array or a variable, block already freed, null pointer | `@gcc-allegrex/instrument/address.opt` |
| Stack overwritten | `-fstack-protector-strong`, or `-fstack-protector-all` |

Give the options to compile **and** to link. Messages look like these:

```
game.c:46:16: the sum does not fit in its type
address: write of 4 bytes at 0x883a438, outside a block of malloc, from 0x8804860
```

With `-g1`, `python3 gcc-allegrex/instrument/report.py prog.elf where log.txt` adds the function and the line beside the addresses.

- The messages go to the standard error output. The program can show them itself: it defines `psp_instrument_message()`.
- The program goes on after an error, unless the stack is overwritten.
- The search for wrong addresses takes 3 MB at a fixed place (0x09800000) and slows the program down a lot. It supposes the ordinary
  24 MB. If the heap of pspsdk is already there, a message says so and nothing is checked: make `PSP_HEAP_SIZE_KB` smaller.
- It does not see what is done in libraries that you did not compile again, except in `memcpy`, `memmove`, `memset` and the main
  string functions, nor in inline assembly.

## Test

The tests run programs in our emulator, which is not public yet. It is a program for Windows, started from WSL, so FOLDER must be on
a disk of Windows:

```sh
FIXUP=.../psp-fixup-imports bash gcc-allegrex/tests/instrument.sh $PSP_GCC/newlib/psp PSPSDK EMULATOR FOLDER
```

The times of `gprof` are not checked: in the emulator, its timer only runs while the program waits.
