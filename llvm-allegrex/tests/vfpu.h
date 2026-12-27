// The vectors of the tests: the builtins of the VFPU on the PSP, the same in C on the PC.
// Clang and GCC can both compile this.
#pragma once
#include "test.h"

typedef float v2  __attribute__((vector_size(8)));
typedef float v4  __attribute__((vector_size(16)));
typedef float m4  __attribute__((vector_size(64))); // 4 columns
typedef s32   v2i __attribute__((vector_size(8)));
typedef s32   v4i __attribute__((vector_size(16)));

#define FOR(i, n) for (s32 i = 0; i < n; ++i)

#ifdef __vfpu_enabled__
#define DOT2(a, b)      __builtin_vfpu_vdot_p(a, b)
#define DOT3(a, b)      __builtin_vfpu_vdot_t(a, b)
#define DOT4(a, b)      __builtin_vfpu_vdot_q(a, b)
#define HDP4(a, b)      __builtin_vfpu_vhdp_q(a, b)
#define SUM4(a)         __builtin_vfpu_vfad_q(a)
#define SCALE2(a, s)    __builtin_vfpu_vscl_p(a, s)
#define SCALE4(a, s)    __builtin_vfpu_vscl_q(a, s)
#define MIN4(a, b)      __builtin_vfpu_vmin_q(a, b)
#define MAX4(a, b)      __builtin_vfpu_vmax_q(a, b)
#define CROSS(a, b)     __builtin_vfpu_vcrsp_t(a, b)
#define QMUL(a, b)      __builtin_vfpu_vqmul_q(a, b)
#define MUL(a, b)       __builtin_vfpu_vmmul_q(a, b, 0)
#define MUL_T(a, b)     __builtin_vfpu_vmmul_q(a, b, 1)
#define MUL_BT(a, b)    __builtin_vfpu_vmmul_q(a, b, 2)
#define MUL3(a, b)      __builtin_vfpu_vmmul_t(a, b, 0)
#define TRANSFORM(m, v) __builtin_vfpu_vtfm4_q(m, v, 0)
#define TRANSFORM_T(m, v) __builtin_vfpu_vtfm4_q(m, v, 1)
#define TRANSFORM3(m, v) __builtin_vfpu_vtfm3_t(m, v, 0)
#define TRANSPOSE(m)    __builtin_vfpu_vmtrn_q(m)
#define MSCALE(m, s)    __builtin_vfpu_vmscl_q(m, s)
#define TO_INT(a)       __builtin_vfpu_vf2iz_q(a, 0)
#define TO_FLOAT(a)     __builtin_vfpu_vi2f_q(a, 0)
#else
static inline float DOT2(v2 a, v2 b) { return a[0] * b[0] + a[1] * b[1]; }
static inline float DOT3(v4 a, v4 b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static inline float DOT4(v4 a, v4 b) { return DOT3(a, b) + a[3] * b[3]; }
static inline float HDP4(v4 a, v4 b) { return DOT3(a, b) + b[3]; }
static inline float SUM4(v4 a) { return a[0] + a[1] + a[2] + a[3]; }
static inline v2 SCALE2(v2 a, float s) { v2 r = { a[0] * s, a[1] * s }; return r; }
static inline v4 SCALE4(v4 a, float s) { v4 r = { a[0] * s, a[1] * s, a[2] * s, a[3] * s }; return r; }
static inline v4 MIN4(v4 a, v4 b) { v4 r; FOR(i, 4) r[i] = a[i] < b[i] ? a[i] : b[i]; return r; }
static inline v4 MAX4(v4 a, v4 b) { v4 r; FOR(i, 4) r[i] = a[i] < b[i] ? b[i] : a[i]; return r; }
static inline v4 CROSS(v4 a, v4 b)
{
    v4 r = { a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0], 0 };
    return r;
}
static inline v4 QMUL(v4 a, v4 b)
{
    v4 r = { a[0] * b[3] + a[1] * b[2] - a[2] * b[1] + a[3] * b[0], -a[0] * b[2] + a[1] * b[3] + a[2] * b[0] + a[3] * b[1],
             a[0] * b[1] - a[1] * b[0] + a[2] * b[3] + a[3] * b[2], -a[0] * b[0] - a[1] * b[1] - a[2] * b[2] + a[3] * b[3] };
    return r;
}
static inline m4 TRANSPOSE(m4 m) { m4 r; FOR(c, 4) FOR(l, 4) r[c * 4 + l] = m[l * 4 + c]; return r; }
static inline m4 MUL(m4 a, m4 b)
{
    m4 r;
    FOR(c, 4) FOR(l, 4) { float s = 0; FOR(k, 4) s += a[k * 4 + l] * b[c * 4 + k]; r[c * 4 + l] = s; }
    return r;
}
static inline m4 MUL_T(m4 a, m4 b)  { return MUL(TRANSPOSE(a), b); }
static inline m4 MUL_BT(m4 a, m4 b) { return MUL(a, TRANSPOSE(b)); }
static inline m4 MUL3(m4 a, m4 b)
{
    m4 r = { 0 };
    FOR(c, 3) FOR(l, 3) { float s = 0; FOR(k, 3) s += a[k * 4 + l] * b[c * 4 + k]; r[c * 4 + l] = s; }
    return r;
}
static inline v4 TRANSFORM(m4 m, v4 v)   { v4 r; FOR(l, 4) { float s = 0; FOR(k, 4) s += m[k * 4 + l] * v[k]; r[l] = s; } return r; }
static inline v4 TRANSFORM_T(m4 m, v4 v) { return TRANSFORM(TRANSPOSE(m), v); }
static inline v4 TRANSFORM3(m4 m, v4 v)  { v4 r = { 0 }; FOR(l, 3) { float s = 0; FOR(k, 3) s += m[k * 4 + l] * v[k]; r[l] = s; } return r; }
static inline m4 MSCALE(m4 m, float s)   { FOR(i, 16) m[i] *= s; return m; }
static inline v4i TO_INT(v4 a)   { v4i r; FOR(i, 4) r[i] = (s32)a[i]; return r; }
static inline v4  TO_FLOAT(v4i a) { v4 r; FOR(i, 4) r[i] = (float)a[i]; return r; }
#endif

// An integer from -8 to 7. The sums and the products of a few of them are exact, in any order.
static inline float small(void) { return (float)((s32)(next() >> 13 & 15) - 8); }
static inline v2 small2(void) { v2 r; FOR(i, 2) r[i] = small(); return r; }
static inline v4 small4(void) { v4 r; FOR(i, 4) r[i] = small(); return r; }
static inline m4 smallm(void) { m4 r; FOR(i, 16) r[i] = small(); return r; }
static inline float reduce(float a) { return (float)(((s32)a & 15) - 8); }
static inline v2 reduce2(v2 a) { FOR(i, 2) a[i] = reduce(a[i]); return a; }
static inline v4 reduce4(v4 a) { FOR(i, 4) a[i] = reduce(a[i]); return a; }
static inline m4 reducem(m4 a) { FOR(i, 16) a[i] = reduce(a[i]); return a; }

// 0 and -0 are the same here: the order of a sum can change that.
static inline u32 mixf(u32 h, float f) { return mix(h, bits(f + 0.0f)); }
static inline u32 mix2(u32 h, v2 a) { FOR(i, 2) h = mixf(h, a[i]); return h; }
static inline u32 mix3(u32 h, v4 a) { FOR(i, 3) h = mixf(h, a[i]); return h; }
static inline u32 mix4(u32 h, v4 a) { FOR(i, 4) h = mixf(h, a[i]); return h; }
static inline u32 mixm(u32 h, m4 a) { FOR(i, 16) h = mixf(h, a[i]); return h; }
