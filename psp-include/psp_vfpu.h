/* psp_vfpu.h: the vector unit of the PSP (VFPU) from C and C++, for GCC and Clang with -mvfpu.
 *
 * The compiler chooses the registers. The types take the usual operators, which work on each number:
 *
 *     vfpu_v4 r = vfpu_transform4(matrix, a * 2.0f + b);
 *
 * A matrix is made of columns: m[c * 4 + r]. A vfpu_v3 is a vfpu_v4 whose last number does not count, and a vfpu_m3 is
 * a vfpu_m4 whose last column and last row do not count.
 *
 * The angles are in quarters of a turn. The file is the same for both compilers.
 *
 * Every instruction is also there as __builtin_vfpu_<instruction>_<s, p, t or q>.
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
#ifndef PSP_VFPU_H
#define PSP_VFPU_H

#ifndef __vfpu_enabled__
#error "psp_vfpu.h needs the option -mvfpu"
#endif

typedef float vfpu_v2 __attribute__((vector_size(8)));
typedef float vfpu_v4 __attribute__((vector_size(16)));
typedef vfpu_v4 vfpu_v3;
typedef float vfpu_m4 __attribute__((vector_size(64), aligned(16)));
typedef vfpu_m4 vfpu_m3;
typedef int vfpu_v2i __attribute__((vector_size(8)));
typedef int vfpu_v4i __attribute__((vector_size(16)));

#define VFPU_INLINE static __inline__ __attribute__((__always_inline__, __unused__))

VFPU_INLINE vfpu_v2 vfpu_set2(float x, float y) { vfpu_v2 r = { x, y }; return r; }
VFPU_INLINE vfpu_v3 vfpu_set3(float x, float y, float z) { vfpu_v3 r = { x, y, z, 0.0f }; return r; }
VFPU_INLINE vfpu_v4 vfpu_set4(float x, float y, float z, float w) { vfpu_v4 r = { x, y, z, w }; return r; }

/* From and to memory aligned on 4 bytes only */
VFPU_INLINE vfpu_v2 vfpu_load2(float const * p) { vfpu_v2 r = { p[0], p[1] }; return r; }
VFPU_INLINE vfpu_v3 vfpu_load3(float const * p) { vfpu_v3 r = { p[0], p[1], p[2], 0.0f }; return r; }
VFPU_INLINE vfpu_v4 vfpu_load4(float const * p) { vfpu_v4 r = { p[0], p[1], p[2], p[3] }; return r; }
VFPU_INLINE void vfpu_store2(float * p, vfpu_v2 a) { p[0] = a[0]; p[1] = a[1]; }
VFPU_INLINE void vfpu_store3(float * p, vfpu_v3 a) { p[0] = a[0]; p[1] = a[1]; p[2] = a[2]; }
VFPU_INLINE void vfpu_store4(float * p, vfpu_v4 a) { p[0] = a[0]; p[1] = a[1]; p[2] = a[2]; p[3] = a[3]; }

VFPU_INLINE float vfpu_dot2(vfpu_v2 a, vfpu_v2 b) { return __builtin_vfpu_vdot_p(a, b); }
VFPU_INLINE float vfpu_dot3(vfpu_v3 a, vfpu_v3 b) { return __builtin_vfpu_vdot_t(a, b); }
VFPU_INLINE float vfpu_dot4(vfpu_v4 a, vfpu_v4 b) { return __builtin_vfpu_vdot_q(a, b); }
VFPU_INLINE float vfpu_sum4(vfpu_v4 a) { return __builtin_vfpu_vfad_q(a); }
VFPU_INLINE vfpu_v3 vfpu_cross(vfpu_v3 a, vfpu_v3 b) { return __builtin_vfpu_vcrsp_t(a, b); }
VFPU_INLINE vfpu_v4 vfpu_min4(vfpu_v4 a, vfpu_v4 b) { return __builtin_vfpu_vmin_q(a, b); }
VFPU_INLINE vfpu_v4 vfpu_max4(vfpu_v4 a, vfpu_v4 b) { return __builtin_vfpu_vmax_q(a, b); }
VFPU_INLINE vfpu_v4 vfpu_quaternion_mul(vfpu_v4 a, vfpu_v4 b) { return __builtin_vfpu_vqmul_q(a, b); }

VFPU_INLINE vfpu_v3 vfpu_min3(vfpu_v3 a, vfpu_v3 b) { return __builtin_vfpu_vmin_t(a, b); }
VFPU_INLINE vfpu_v3 vfpu_max3(vfpu_v3 a, vfpu_v3 b) { return __builtin_vfpu_vmax_t(a, b); }

/* The functions below are not exact: about 22 bits are right. An angle is in quarters of a turn. */
VFPU_INLINE float vfpu_rcp(float a) { return __builtin_vfpu_vrcp_s(a); }
VFPU_INLINE float vfpu_rsqrt(float a) { return __builtin_vfpu_vrsq_s(a); }
VFPU_INLINE float vfpu_sqrt(float a) { return __builtin_vfpu_vsqrt_s(a); }
VFPU_INLINE float vfpu_sin(float quarters) { return __builtin_vfpu_vsin_s(quarters); }
VFPU_INLINE float vfpu_cos(float quarters) { return __builtin_vfpu_vcos_s(quarters); }
VFPU_INLINE float vfpu_exp2(float a) { return __builtin_vfpu_vexp2_s(a); }
VFPU_INLINE float vfpu_log2(float a) { return __builtin_vfpu_vlog2_s(a); }
VFPU_INLINE float vfpu_length3(vfpu_v3 a) { return vfpu_sqrt(vfpu_dot3(a, a)); }
VFPU_INLINE float vfpu_length4(vfpu_v4 a) { return vfpu_sqrt(vfpu_dot4(a, a)); }
VFPU_INLINE vfpu_v3 vfpu_normalize3(vfpu_v3 a) { return __builtin_vfpu_vscl_t(a, vfpu_rsqrt(vfpu_dot3(a, a))); }
VFPU_INLINE vfpu_v4 vfpu_normalize4(vfpu_v4 a) { return __builtin_vfpu_vscl_q(a, vfpu_rsqrt(vfpu_dot4(a, a))); }

VFPU_INLINE vfpu_m4 vfpu_identity4(void)
{
    vfpu_m4 r = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };
    return r;
}
/* i must be a constant, from 0 to 3. */
#ifdef __clang__
#define VFPU_WIDE(v)                 __builtin_shufflevector(v, v, 0, 1, 2, 3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1)
VFPU_INLINE vfpu_m4 vfpu_columns4(vfpu_v4 a, vfpu_v4 b, vfpu_v4 c, vfpu_v4 d)
{
    vfpu_m4 r = { a[0], a[1], a[2], a[3], b[0], b[1], b[2], b[3], c[0], c[1], c[2], c[3], d[0], d[1], d[2], d[3] };
    return r;
}
VFPU_INLINE vfpu_m4 vfpu_set_column4(vfpu_m4 m, vfpu_v4 v, int i)
{
    vfpu_m4 w = VFPU_WIDE(v);
    return i == 0 ? __builtin_shufflevector(m, w, 16, 17, 18, 19, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15)
         : i == 1 ? __builtin_shufflevector(m, w, 0, 1, 2, 3, 16, 17, 18, 19, 8, 9, 10, 11, 12, 13, 14, 15)
         : i == 2 ? __builtin_shufflevector(m, w, 0, 1, 2, 3, 4, 5, 6, 7, 16, 17, 18, 19, 12, 13, 14, 15)
                  : __builtin_shufflevector(m, w, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 16, 17, 18, 19);
}
VFPU_INLINE vfpu_m4 vfpu_set_row4(vfpu_m4 m, vfpu_v4 v, int i)
{
    vfpu_m4 w = VFPU_WIDE(v);
    return i == 0 ? __builtin_shufflevector(m, w, 16, 1, 2, 3, 17, 5, 6, 7, 18, 9, 10, 11, 19, 13, 14, 15)
         : i == 1 ? __builtin_shufflevector(m, w, 0, 16, 2, 3, 4, 17, 6, 7, 8, 18, 10, 11, 12, 19, 14, 15)
         : i == 2 ? __builtin_shufflevector(m, w, 0, 1, 16, 3, 4, 5, 17, 7, 8, 9, 18, 11, 12, 13, 19, 15)
                  : __builtin_shufflevector(m, w, 0, 1, 2, 16, 4, 5, 6, 17, 8, 9, 10, 18, 12, 13, 14, 19);
}
#undef VFPU_WIDE
#define vfpu_column4(m, i) vfpu_set4((m)[(i) * 4], (m)[(i) * 4 + 1], (m)[(i) * 4 + 2], (m)[(i) * 4 + 3])
#define vfpu_row4(m, i)    vfpu_set4((m)[(i)], (m)[(i) + 4], (m)[(i) + 8], (m)[(i) + 12])
#else
#define vfpu_columns4(a, b, c, d)    __builtin_vfpu_mset_q(a, b, c, d)
#define vfpu_column4(m, i)           __builtin_vfpu_mgetc_q(m, i)
#define vfpu_row4(m, i)              __builtin_vfpu_mgetr_q(m, i)
#define vfpu_set_column4(m, v, i)    __builtin_vfpu_msetc_q(m, v, i)
#define vfpu_set_row4(m, v, i)       __builtin_vfpu_msetr_q(m, v, i)
#endif

VFPU_INLINE vfpu_m4 vfpu_mul4(vfpu_m4 a, vfpu_m4 b) { return __builtin_vfpu_vmmul_q(a, b, 0); }
VFPU_INLINE vfpu_m3 vfpu_mul3(vfpu_m3 a, vfpu_m3 b) { return __builtin_vfpu_vmmul_t(a, b, 0); }
VFPU_INLINE vfpu_m4 vfpu_transpose4(vfpu_m4 a) { return __builtin_vfpu_vmtrn_q(a); }
VFPU_INLINE vfpu_m3 vfpu_transpose3(vfpu_m3 a) { return __builtin_vfpu_vmtrn_t(a); }
VFPU_INLINE vfpu_m4 vfpu_scale4(vfpu_m4 a, float s) { return __builtin_vfpu_vmscl_q(a, s); }
/* The matrix by the vector */
VFPU_INLINE vfpu_v4 vfpu_transform4(vfpu_m4 m, vfpu_v4 v) { return __builtin_vfpu_vtfm4_q(m, v, 0); }
VFPU_INLINE vfpu_v3 vfpu_transform3(vfpu_m3 m, vfpu_v3 v) { return __builtin_vfpu_vtfm3_t(m, v, 0); }
/* As if the last number of the vector were 1 */
VFPU_INLINE vfpu_v4 vfpu_transform_point(vfpu_m4 m, vfpu_v3 v) { return __builtin_vfpu_vhtfm4_q(m, v, 0); }

/* Four colours of 32 bits to four of 16 bits, two in each number, in their order. Red is in the low bits. The bits that
 * do not fit are dropped. */
VFPU_INLINE vfpu_v2i vfpu_8888_to_5650(vfpu_v4i colors) { return __builtin_vfpu_vt5650_q(colors); }
VFPU_INLINE vfpu_v2i vfpu_8888_to_5551(vfpu_v4i colors) { return __builtin_vfpu_vt5551_q(colors); }
VFPU_INLINE vfpu_v2i vfpu_8888_to_4444(vfpu_v4i colors) { return __builtin_vfpu_vt4444_q(colors); }
/* A colour of 32 bits to red, green, blue and alpha from 0 to 1, and back. What is below 0 or above 1 is clamped. */
VFPU_INLINE vfpu_v4 vfpu_unpack_8888(unsigned color) { return __builtin_vfpu_vi2f_q(__builtin_vfpu_vuc2i_s((int)color), 31); }
VFPU_INLINE unsigned vfpu_pack_8888(vfpu_v4 rgba) { return (unsigned)__builtin_vfpu_vi2uc_q(__builtin_vfpu_vf2iz_q(rgba, 31)); }

#undef VFPU_INLINE
#endif
