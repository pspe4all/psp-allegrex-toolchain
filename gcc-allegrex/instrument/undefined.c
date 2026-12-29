/* undefined.c: the messages of -fsanitize=undefined.
 *
 * Copyright (c) 2026, the authors of pspe4all.
 *
 * Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
 * following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following
 *    disclaimer in the documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
 * INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "internal.h"

/* What GCC gives first for each error: a place in the source. The rest depends on the error. */
struct place { const char *file; unsigned line, column; };

static void tell(struct place *p, const char *what)
{
    int state = sceKernelCpuSuspendIntr(); unsigned column = p->column;
    p->column = ~0u;                                    /* each place speaks once, as in libubsan */
    sceKernelCpuResumeIntr(state);
    if (column == ~0u) return;
    psp_instrument_errors++;
    if (p->file) psp_say(p->file, ":", 'd', p->line, ":", 'd', column, ": ", what, "\n", NULL);
    else psp_say("0x", 'x', (unsigned)__builtin_return_address(0), ": ", what, "\n", NULL);
}

#define ERROR(name, what) \
    void __ubsan_handle_##name(struct place *p) { tell(p, what); } \
    void __ubsan_handle_##name##_abort(struct place *p) { tell(p, what); for (;;) psp_instrument_stop(); }
ERROR(add_overflow, "the sum does not fit in its type")
ERROR(sub_overflow, "the difference does not fit in its type")
ERROR(mul_overflow, "the product does not fit in its type")
ERROR(negate_overflow, "the opposite does not fit in its type")
ERROR(divrem_overflow, "division by zero, or its result does not fit")
ERROR(shift_out_of_bounds, "shift by a wrong number of bits, or of a wrong value")
ERROR(out_of_bounds, "index out of the array")
ERROR(vla_bound_not_positive, "size of an array not above zero")
ERROR(load_invalid_value, "value that a bool or an enum cannot have")
ERROR(float_cast_overflow, "the number does not fit in the integer")
ERROR(invalid_builtin, "zero given to __builtin_clz or __builtin_ctz")
ERROR(nonnull_arg, "null pointer given where it must not be")
ERROR(nonnull_return_v1, "null pointer returned where it must not be")
ERROR(nullability_arg, "null pointer given where it must not be")
ERROR(nullability_return_v1, "null pointer returned where it must not be")
ERROR(pointer_overflow, "the address goes out of the memory")
ERROR(dynamic_type_cache_miss, "object of another type")
ERROR(alignment_assumption, "address not aligned as promised")          /* Clang only */

void __ubsan_handle_builtin_unreachable(struct place *p) { tell(p, "place that cannot be reached"); for (;;) psp_instrument_stop(); }
void __ubsan_handle_missing_return(struct place *p) { tell(p, "end of a function without return"); for (;;) psp_instrument_stop(); }

struct type { struct place place; void *type; unsigned char align, kind; };
static const char *address(struct type *t, unsigned a)
{
    return !a ? "null pointer" : a & ((1u << t->align) - 1) ? "address not aligned for its type" : "not enough room for this type";
}
void __ubsan_handle_type_mismatch_v1(struct type *t, unsigned a) { tell(&t->place, address(t, a)); }
void __ubsan_handle_type_mismatch_v1_abort(struct type *t, unsigned a) { tell(&t->place, address(t, a)); for (;;) psp_instrument_stop(); }
