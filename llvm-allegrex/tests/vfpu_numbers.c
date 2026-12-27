// Single numbers that stay in the VFPU: comparisons, choices, branches, loops; and vectors made of constants and of other places
#include "vfpu.h"

typedef union { float f; u32 u; } Bits;
static u32 const special[] = { 0, 0x80000000, 0x3F800000, 0xBF800000, 0x40490FDB, 0x7F800000, 0xFF800000, 0x7FC00000 };
static v4 cell;

// Every condition, true or false for what is not a number
#define CONDITIONS(X) X(0, a == b) X(1, a != b) X(2, a < b) X(3, a <= b) X(4, a > b) X(5, a >= b) X(6, !(a < b)) X(7, !(a <= b)) \
    X(8, !(a > b)) X(9, !(a >= b)) X(10, __builtin_isunordered(a, b)) X(11, !__builtin_isunordered(a, b)) \
    X(12, __builtin_islessgreater(a, b)) X(13, !__builtin_islessgreater(a, b))
#define A v[0]
#define B v[1]
#define FLAG(n, c)   NOINLINE s32 flag##n(v4 v) { float a = A, b = B; return c; }
#define ZERO(n, c)   NOINLINE s32 zero##n(v4 v) { float a = A, b = 0; return c; }
#define ONE(n, c)    NOINLINE s32 one##n(v4 v) { float a = 1, b = B; return c; }
#define JUMP(n, c)   NOINLINE void jump##n(v4 v, v4 w) { float a = A, b = B; if (c) cell = w; }
#define NUMBER(n, c) NOINLINE float number##n(v4 v) { float a = A, b = B; return c ? v[2] : v[3]; }
#define VECTOR(n, c) NOINLINE v4 vector##n(v4 v, v4 w) { float a = A, b = B; return c ? v : w; }
#define INTEGER(n, c) NOINLINE s32 integer##n(v4 v, s32 x, s32 y) { float a = A, b = B; return c ? x : y; }
#define FPU(n, c)    NOINLINE v2 fpu##n(float a, float b, v2 x, v2 y) { return c ? x : y; }
CONDITIONS(FLAG) CONDITIONS(ZERO) CONDITIONS(ONE) CONDITIONS(JUMP) CONDITIONS(NUMBER) CONDITIONS(VECTOR) CONDITIONS(INTEGER) CONDITIONS(FPU)

// The numbers here are small integers.
NOINLINE v4 phi(v4 a, v4 b, s32 c) { float s; if (c > 2) s = DOT4(a, b); else if (c) s = -a[1]; else s = 0; return a * s + s; }
NOINLINE v4 mixed(v4 a, float x, s32 c) { float s = x; if (c) s = DOT4(a, a) - x; cell[c & 3] = s; return SCALE4(a, s); }
NOINLINE float largest(v4 const * p, s32 n) { float m = p[0][0]; FOR(i, n) { float const d = DOT4(p[i], p[i]); if (d > m) m = d; } return m; }
NOINLINE v4 sum(v4 const * p, float const * q, s32 n) { float s = 0; FOR(i, n) s = s + p[i][2] - q[i]; return p[0] * s; }
NOINLINE v4 swapped(v4 a, v4 b, s32 n) { float s = a[0], t = b[1]; FOR(i, n) { float const u = s; s = t; t = u < 0 ? -u : u; } v4 r = { s, t, t, s }; return r; }
NOINLINE float both(v4 a, float x) { float s = a[0] < x ? a[1] : x; return s * x + a[2]; }
NOINLINE float absolute(v4 a, v4 b) { float const d = DOT4(a, b); return SUM4(a * __builtin_fabsf(d)) + (d < 0 ? -d : d); }
NOINLINE v4 later(v4 a, v4 b, s32 n) { float const d = DOT4(a, b); FOR(i, n) cell += a; return d < 2 ? a * d : b * a[3]; }

NOINLINE m4 columns(v4 a, v4 b) { m4 r = { a[0], a[1], a[2], a[3], b[0], b[1], b[2], b[3], 0, 0, 1, 0, 0, 0, 0, 1 }; return r; }
NOINLINE m4 columns_odd(v4 a, v4 b) { m4 r = { 5, -1, 7, 100, b[0], b[1], b[2], b[3], a[0], a[1], a[2], a[3], 0, 1, 0, 0 }; return r; }
NOINLINE m4 rows(v4 a, v4 b) { m4 r = { a[0], 1, b[0], 0, a[1], 0, b[1], 2, a[2], 0, b[2], 0, a[3], 0, b[3], -1 }; return r; }
NOINLINE m4 translation(v4 a) { m4 r = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, a[0], a[1], a[2], 1 }; return r; }
NOINLINE m4 projection(v4 a) { m4 r = { a[0], 0, 0, 0, 0, a[1], 0, 0, 0, 0, a[2], -1, 0, 0, a[3], 0 }; return r; }
NOINLINE m4 replaced(m4 m) { m[3] = m[7] = m[11] = 0; m[15] = 1; m[12] = m[13] = m[14] = 0; return m; }
NOINLINE v4 zeros(v4 a) { v4 r = { 0, a[3], 0, 0 }, s = { 1, 1, a[0], 1 }, t = { a[1], 0, 3, a[2] }; return r + s * t; }

#define PLACES(X) X(0, a[3], a[2], -a[1], a[0]) X(1, -a[2], a[3], a[0], -a[1]) X(2, 1, -a[0], a[0], 0) X(3, a[0], a[1], -a[2], 0.5f) \
    X(4, a[1], __builtin_fabsf(a[0]), -__builtin_fabsf(a[2]), a[3]) X(5, -a[3], -a[3], -a[3], a[3]) X(6, a[0], a[1], a[2], 1) \
    X(7, __builtin_fabsf(-a[1]), -3, a[2], -a[3]) X(8, a[0], 7, -a[1], a[2]) X(9, a[1], a[0], b[1], -b[0])
#define PLACE(n, ...) NOINLINE v4 place##n(v4 a, v4 b) { v4 r = { __VA_ARGS__ }; return r; } \
    NOINLINE v4 placed##n(v4 a, v4 b) { v4 r = { __VA_ARGS__ }; return r * b - r; }
PLACES(PLACE)
NOINLINE v2 pair(v4 a, v2 b) { v2 r = { -b[1], b[0] }, s = { a[3], -a[2] }; return r + s; }

NOINLINE v4 scaled(v4 a, v4 b) { v4 n = { -a[0], -a[1], -a[2], a[3] }; return n * DOT4(a, b) + b[2] * -a; }

void test(void)
{
    u32 h[10] = { 0 };
    FOR(i, 8) FOR(j, 8)
    {
        Bits x, y;
        x.u = special[i]; y.u = special[j];
        v4 const v = { x.f, y.f, 3, 4 }, w = { 5, 6, 7, 8 };
        v2 const p = { 1, 2 }, q = { 3, 4 };
#define CHECK(n, c) h[0] = mix(mix(mix(h[0], flag##n(v)), zero##n(v)), one##n(v)); cell = w * 2; jump##n(v, w); h[1] = mix4(h[1], cell); \
        h[1] = mixf(h[1], number##n(v)); h[2] = mix(mixf(mixf(h[2], vector##n(v, w)[2]), vector##n(v, w)[3]), integer##n(v, 5, 9)); \
        h[2] = mix2(h[2], fpu##n(x.f, y.f, p, q));
        CONDITIONS(CHECK)
    }
    FOR(i, 100)
    {
        v4 table[8];
        float numbers[8];
        FOR(k, 8) { table[k] = small4(); numbers[k] = small(); }
        v4 const a = small4(), b = small4();
        float const x = small();
        cell = b;
        h[3] = mix4(mix4(h[3], phi(a, b, i & 3)), mixed(a, x, i & 3));
        h[4] = mix4(mixf(h[4], largest(table, i & 7)), sum(table, numbers, i & 7));
        h[4] = mixf(mixf(mix4(h[4], swapped(a, b, i & 7)), both(a, x)), absolute(a, b));
        h[4] = mix4(h[4], later(a, b, i & 7));
        h[4] = mix4(h[4], cell);
        h[5] = mixm(mixm(mixm(h[5], columns(a, b)), columns_odd(a, b)), rows(a, b));
        h[6] = mixm(mixm(mixm(mix4(h[6], zeros(a)), translation(a)), projection(b)), replaced(smallm()));
#define MOVE(n, ...) h[7] = mix4(mix4(h[7], place##n(a, b)), placed##n(a, b));
        PLACES(MOVE)
        h[8] = mix4(mix2(h[8], pair(a, small2())), scaled(a, b));
    }
    char const * const names[] = { "flags", "branches", "choices", "phi", "loops", "columns", "constants", "places", "scales" };
    FOR(i, 9) put(names[i], h[i]);
}
