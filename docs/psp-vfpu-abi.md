# The VFPU in PSP programs: rules for GCC and LLVM

> Draft of December 2026. Both compilers follow it, except for the warning of section 6. Remarks are welcome.
>
> **[Sony]**: as Sony's own `psp-gcc` 2.x. **[pspdev]**: as the free toolchain. **[new]**: decided here.

The aim: an object made by one compiler can call an object made by the other. The principle: do as Sony's compiler, and
add rules only where it has none.

## 1. The base, without the VFPU

32-bit EABI, single floats [Sony, pspdev].

| | Rule |
|---|---|
| Integers and pointers | `$a0` to `$a3`, then `$t0` to `$t3`; result in `$v0` |
| `int32_t`, `uint32_t` | `int` and `unsigned int`, not `long`. The names of the C++ functions depend on it |
| `int_fast8_t`, `int_fast16_t` | `int`, on 4 bytes; `unsigned int` for `uint_fast8_t` and `uint_fast16_t` |
| `float` | `$f12` to `$f19`; result in `$f0`. Uses no integer register |
| `long long`, `double` | A pair of integer registers, the first one even; result in `$v0-$v1` |
| Structures | Up to 4 bytes: by value. Beyond: by address. Two exceptions below |
| `_Complex float` | By address; result in `$f0` (real part) and `$f1`. The same for a structure that holds nothing else |
| Vectors of `float` | By address; result in `$v0-$v1` for 8 bytes, in memory beyond |
| Vectors of integers | 8 bytes: as a `long long`. Beyond: as those of `float` |
| Structures as results | Up to 8 bytes: `$v0-$v1`. Beyond: in memory |
| Preserved by a call | `$s0` to `$s7`, `$fp`, `$ra`, `$f20` to `$f31` |

Details, read in the code that GCC 16.2 makes:

- A structure of a single `float` goes as a `float`. A structure of 8 bytes aligned on 8, such as one with a single
  `double` or `long long`, goes as a `long long`. This is also true when it holds a vector, **with or without `-mvfpu`**
  [new]: the original GCC changed its rule with the option.
- A structure of a single `float` given as a variable argument goes in integer registers. The original GCC put it in the
  FPU, where `va_arg` does not look.
- When an argument goes by address, the caller gives the original and **the function called makes a copy** if it changes
  it. For variable arguments, the caller copies.
- **Trap:** official GCC has a fault here, corrected in our fork: the function called can overwrite the caller's vector.

## 2. The registers of the VFPU

- `M000` to `M300`: lost across a call [Sony].
- `M400` to `M700`: **the function called must preserve them** [Sony].
- **A function compiled with `-mvfpu` that calls `setjmp`, or that catches an exception, saves `M400` to `M700` on entry
  and restores them before it returns** [new]. Otherwise the functions that the exception skips may have changed them,
  and its caller would see that.
- Each compiler decides whether it relies on `M400`-`M700` across a call [new]. GCC takes all 128 registers as lost,
  except with `-mvfpu-preserved`. LLVM relies on them, except in the functions of the previous rule.

**What remains open:** a function compiled **without** `-mvfpu` that catches an exception, or assembly that does not follow
these rules, can still damage `M400`-`M700`. Only a caller that relies on them suffers. Then compile everything with
`-mvfpu`, or do not rely on them.

On entry to a function and on return:

- no prefix is pending;
- the comparison bits (`CC`) are lost;
- the state of the random generator belongs to the whole thread.

## 3. The types

| Type | Content | Memory |
|---|---|---|
| `vfpu_v2` | 2 numbers | 8 bytes, aligned on 8 |
| `vfpu_v3` | 3 numbers, in the same type as `vfpu_v4`; the last one is undefined | 16 bytes, aligned on 16 |
| `vfpu_v4` | 4 numbers | 16 bytes, aligned on 16 |
| `vfpu_m4` | 4 columns, `C000` first | 64 bytes, **aligned on 16** |
| `vfpu_m3` | 3x3: top left corner of a 4x4; the rest is undefined | As the 4x4 |
| 2x2 matrices | A `vfpu_v4`, column after column | As `vfpu_v4` |

- They are `vector_size` types. So `vfpu_v3` and `vfpu_v4` are the same type in C++: a function cannot be overloaded on
  the two.
- The natural alignment of `vector_size(64)` would be 64. Both compilers must bring it to 16 **in the type itself**, not
  only in the header.
- A vector is aligned on its size, 16 at most, **with or without `-mvfpu`**: the layout of a structure does not depend on
  the option. An `__attribute__((aligned))` without a number is still 8, as for pspdev.
- `a * b` multiplies element by element, even for two matrices. **This differs from Sony's compiler**, where it was the
  product of matrices. The header has a function for the product.
- A packed form, such as a 3x3 of 36 bytes, is an ordinary structure: load it column by column with `vfpu_load3`.

## 4. Arguments and results

With `-mvfpu`, for vectors of 8, 16 and 64 bytes made of `float` or of 32-bit integers:

1. A vector takes the next column: `C000`, `C010`... `C330`, sixteen in all [Sony]. A pair also takes a whole column, and
   fills only its start [new].
2. A matrix takes the next whole matrix, `M000` to `M300` [Sony]. The columns skipped stay unused, even by a later
   argument.
3. As soon as an argument does not fit, it and all the VFPU arguments after it go on the stack [new]. A pair is aligned
   on 8 there, the others on 16.
4. The result is in `C000` or `M000` [Sony].
5. A `float` stays in the FPU, even with `-mvfpu` [new].
6. A structure that holds a vector follows the rule of structures.
7. **Variable arguments (`...`)**: all vectors, pairs included, go by address, and the caller makes a copy [new].

All other vectors follow the ordinary EABI.

## 5. The stack

- Aligned on 16 at each call [Sony]. pspdev promises only 8 by default.
- A function may align its own stack again; that is its own business.
- Without this, a library aligned on 8 that calls back a VFPU function (`qsort`, for example) can crash the program. It
  must be compiled again.

## 6. Option, names, header

- Option `-mvfpu`, **off by default**. Macro `__vfpu_enabled__` [Sony].
- Header [`psp_vfpu.h`](../psp-include/psp_vfpu.h), the same file for both compilers. Without `-mvfpu` it stops with an
  error.
- Without `-mvfpu`, passing a `vector_size` to a function stays allowed, with a warning (not there yet in GCC): programs
  without the VFPU do it already.
- Built-in functions: `__builtin_vfpu_<instruction>_<s|p|t|q>`, the same 192 in both compilers. The list, with the types,
  is in [builtins.txt](../gcc-allegrex/tests/builtins.txt).
  - `vmmul` takes a third argument, a constant: 0, 1 to transpose the first matrix, 2 for the second, 3 for both. `vtfm`
    and `vhtfm` too: 0, or 1 to transpose the matrix.
  - `vmmul(a, b, 0)` is a x b, and `vtfm(m, v, 0)` is m x v, for matrices stored by columns.
  - A 2x2 matrix is a vector of 4. A 3x3 is the corner of a 4x4.
  - `vcmp` gives the 6 bits of `VFPU_CC`.
  - GCC has five more, for the columns and rows of a matrix: `mset_q`, `mgetc_q`, `mgetr_q`, `msetc_q`, `msetr_q`. Do not
    use them directly: the header offers the same to both.
- Inline assembly constraint: `C` [Sony]. `Yc` (a column) and `Yr` (a row) exist in Clang only; GCC reserves both names
  for the same use.
- In the list of clobbered registers: `S000` to `S733`, or a whole column or matrix. LLVM also takes rows, such as `R601`;
  GCC does not, name each `S` there.

**Trap:** existing inline assembly does not declare the VFPU registers that it changes, because no free compiler knew
them. `pspgum_vfpu.c` is an example. Such code must be corrected, or compiled without `-mvfpu`.

## 7. ELF files

- Machine: `0x00A20000`, the value of pspdev, so as to link with its libraries. Official binutils writes `0x00840000`.
  Read both, write the first.
- The rest as pspdev: 32-bit EABI and MIPS II.
- Nothing in the file says whether it was compiled with `-mvfpu`. A mark would be useful; left for later.

## 8. Threads

A thread that runs VFPU code must be created with the VFPU attribute. An interrupt handler must not use the VFPU. No
compiler can check this.

## 9. Known incompatibilities with pspdev

- `pspgum_vfpu` keeps its current matrix in the VFPU between two calls, and expects that nobody else touches it. It
  cannot live with code compiled with `-mvfpu`, unless it has [our patch](../llvm-allegrex/pspsdk/pspgum_vfpu.patch).
- Libraries aligned on 8: see section 5.

## 10. Common tests

`gcc-allegrex/tests/mix.py` cuts a random program in two halves, one for GCC and one for LLVM, that call each other both
ways. Each type goes as an argument and as a result, with calls that overflow onto the stack. In December 2026, 440
programs out of 440 gave the right result in our emulator, interpreter and dynamic recompiler.

`struct.cc` does the same with 18 types, structures and small vectors, as ordinary and variable arguments and as results,
with and without `-mvfpu` on each side.

Still to be tried between the two: large vectors as variable arguments, and `setjmp` or an exception that crosses both
halves.
