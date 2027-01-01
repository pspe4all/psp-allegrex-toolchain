# GCC and LLVM for the PSP: Allegrex and VFPU

Build scripts, header, tests and calling convention for two compilers that make programs for the PSP
and **allocate the registers of the VFPU themselves**: scalars, vectors and matrices.

The compilers are in three other repositories. Our work is not on their default branch:

| Tool | Version | Branch |
|---|---|---|
| GCC (C, C++) | 16.2.0 | [pspe4all/gcc, `allegrex-v16.2.0`](https://github.com/pspe4all/gcc/tree/allegrex-v16.2.0) |
| binutils (assembler, linker) | 2.44 | [pspe4all/binutils-gdb, `allegrex-v2.44`](https://github.com/pspe4all/binutils-gdb/tree/allegrex-v2.44) |
| LLVM, Clang, lld | 23.1.8 | [pspe4all/llvm-project, `allegrex-v23.1.8`](https://github.com/pspe4all/llvm-project/tree/allegrex-v23.1.8) |

The same work on the LLVM 24 in development is in
[`allegrex-llvm24`](https://github.com/pspe4all/llvm-project/tree/allegrex-llvm24). The scripts here take 23.1.8.

GCC and binutils build on the work of [pspdev](https://github.com/pspdev), by David Guillen Fandos, Marcus R. Brown,
Francisco Javier Trujillo Mata and others.

> **Status, December 2026: tested in our emulator, hardly at all on a real PSP.** Three programs made by Clang have run
> to their end on a console: they [measured the cycles of the instructions](llvm-allegrex/README.md#cycles). An error
> that the emulator and the compilers share would not show elsewhere. If you try them on a console, please tell us.

## An example

```c
#include "psp_vfpu.h"

vfpu_v4 f(vfpu_m4 m, vfpu_v4 v, vfpu_v4 t) { return vfpu_transform4(m, v) - t; }
```

Both compilers make three instructions of it, return included:

```asm
vtfm4.q C120, E000, C100
jr      $ra
vsub.q  C000, C120, C110
```

## What is here

| | |
|---|---|
| [`psp-include/psp_vfpu.h`](psp-include/psp_vfpu.h) | Types and functions for C and C++, the same file for both compilers |
| [`docs/psp-vfpu-abi.md`](docs/psp-vfpu-abi.md) | The calling convention that both follow |
| [`gcc-allegrex/`](gcc-allegrex/README.md) | Build GCC and binutils on Linux or WSL, and test them |
| [`llvm-allegrex/`](llvm-allegrex/README.md) | Build LLVM on Windows, and test it; newlib and pspsdk with Clang |

## Compile a file

```sh
psp-gcc -march=allegrex -mabi=eabi -msingle-float -G0 -O2 -mvfpu -ffreestanding -I psp-include -c file.c
clang --target=mipsallegrexel-sony-psp -G0 -O2 -mvfpu -ffreestanding -I psp-include -c file.c
```

`-ffreestanding` is for programs without a C library. The pages of the two compilers say how to add newlib.

- **ABI**: 32-bit EABI with single floats, as pspdev; not o32. Objects of both compilers can call each other.
- **`-mvfpu`** is off by default: without it, the compiler makes no VFPU instruction.
- **Floats** stay in the FPU, unless you give `-mvfpu-scalar`.

## Know before you use it

- **Rebuild your libraries.** Code compiled with `-mvfpu` wants a stack aligned on 16 bytes; those built by pspdev
  only promise 8. A library that calls you back, such as `qsort`, can crash your program.
- **`int32_t` is an `int`** in both compilers, and no longer a `long`. Rebuild also the C++ libraries that use it if they
  were built before, or by the GCC of pspdev: the names of their functions change.
- **Do not use the original `pspgum_vfpu` with `-mvfpu`.** It keeps its matrix in the VFPU between two calls, where
  compiled code now writes. [A patch](llvm-allegrex/pspsdk/pspgum_vfpu.patch) corrects it.
- **Old inline assembly** does not say which VFPU registers it changes. Correct it, or compile it without `-mvfpu`.
- **Global constructors in C++**: GCC puts them in `.ctors`, Clang in `.init_array`. In a program linked by
  `psp-gcc`, those of an object made by Clang do not run.
- **No complete C++ library** yet: neither `<vector>` nor `<string>`.
- **The tests that run programs need our emulator**, which is not public yet. The compilers build without it.

## Licence

The files of this repository are under the [BSD 2-Clause licence](LICENSE), so that what goes into your programs, such
as `psp_vfpu.h`, stays free of conditions on your own code. `pspgum_vfpu.patch` and `psp-prxgen.patch` change
files of [pspsdk](https://github.com/pspdev/pspsdk) and follow [its licence](llvm-allegrex/pspsdk/LICENSE.pspsdk);
`libunwind.patch` follows that of LLVM. GCC, binutils and LLVM keep theirs.

PSP is a trademark of Sony Interactive Entertainment, which has nothing to do with this project.
