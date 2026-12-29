// Branches on one result of vcmp: that of a number, any of them, or all of them; true and false, forward, and at the end of a loop
#include "vfpu.h"

#ifdef __vfpu_enabled__
#define COMPARE(c, s, n, a, b) __builtin_vfpu_vcmp_##s(c, a, b)
#else
static u32 compare(u32 c, u32 n, float const * a, float const * b)
{
    u32 bits = 0;
    FOR(i, n)
    {
        float const x = a[i], y = b[i], big = __builtin_inff();
        u32 const nan = x != x, inf = x == big || x == -big;
        u32 const v[8] = { 0, x == y, x < y, x <= y, x == 0, nan, inf, nan || inf };
        bits |= (c == 6 ? x >= y : c == 7 ? x > y : v[(c & 3) + (c >> 3) * 4] ^ (c >> 2 & 1)) << i;
    }
    return bits | (bits != 0) << 4 | (bits == (1u << n) - 1) << 5;
}
#define COMPARE(c, s, n, a, b) compare(c, n, (float const *)&(a), (float const *)&(b))
#endif

static u32 hash;
NOINLINE void yes(u32 v) { hash = mix(hash, v + 1); }
NOINLINE void no(u32 v)  { hash = mix(hash, v + 1000); }

#define CONDITIONS(X, ...) X(0, __VA_ARGS__) X(1, __VA_ARGS__) X(2, __VA_ARGS__) X(3, __VA_ARGS__) X(4, __VA_ARGS__) X(5, __VA_ARGS__) \
    X(6, __VA_ARGS__) X(7, __VA_ARGS__) X(8, __VA_ARGS__) X(9, __VA_ARGS__) X(10, __VA_ARGS__) X(11, __VA_ARGS__) X(12, __VA_ARGS__) \
    X(13, __VA_ARGS__) X(14, __VA_ARGS__) X(15, __VA_ARGS__)
#define JUMP(c, s, n, T, bit) \
    NOINLINE void true_##s##_##c##_##bit(T a, T b)  { if (COMPARE(c, s, n, a, b) & 1 << bit) yes(c); else no(c); } \
    NOINLINE void false_##s##_##c##_##bit(T a, T b) { if (!(COMPARE(c, s, n, a, b) >> bit & 1)) yes(c); }
#define CALL(c, s, n, T, bit) true_##s##_##c##_##bit(a.s, b.s); false_##s##_##c##_##bit(a.s, b.s);
#define PLACES(X) CONDITIONS(X, p, 2, v2, 0) CONDITIONS(X, p, 2, v2, 1) CONDITIONS(X, p, 2, v2, 4) CONDITIONS(X, p, 2, v2, 5) \
    CONDITIONS(X, t, 3, v4, 2) CONDITIONS(X, t, 3, v4, 4) CONDITIONS(X, t, 3, v4, 5) \
    CONDITIONS(X, q, 4, v4, 0) CONDITIONS(X, q, 4, v4, 3) CONDITIONS(X, q, 4, v4, 4) CONDITIONS(X, q, 4, v4, 5)
PLACES(JUMP)

// The first vector with a number less than its neighbour, and how many before one is wholly less; the result used twice; two results
NOINLINE s32 find_any(v4 const * p, v4 b, s32 n) { FOR(i, n) if (COMPARE(2, q, 4, p[i], b) & 16) return i; return -1; }
NOINLINE s32 find_all(v4 const * p, v4 b, s32 n) { s32 i = 0; while (i < n && !(COMPARE(2, q, 4, p[i], b) & 32)) ++i; return i; }
NOINLINE u32 twice(v4 a, v4 b) { u32 const c = COMPARE(3, q, 4, a, b) & 63; if (c & 16) yes(c); return c; }
NOINLINE u32 three(v4 a, v4 b) { u32 const c = COMPARE(3, q, 4, a, b); if (c & 32) return 2; if (c & 16) return 1; return 0; }

void test(void)
{
    static u32 const special[] = { 0, 0x80000000, 0x3F800000, 0xBF800000, 0x40490FDB, 0x7F800000, 0xFF800000, 0x7FC00000 };
    typedef union { v4 q, t; v2 p; float f[4]; } Any;
    static v4 many[16];
    FOR(round, 200)
    {
        Any a, b;
        FOR(i, 4) { u32 const r = next(); a.f[i] = number(special[r >> 8 & 7]); b.f[i] = r >> 16 & 3 ? number(special[r >> 20 & 7]) : a.f[i]; }
        hash = 0;
        PLACES(CALL)
        u32 const both = twice(a.q, b.q); // which changes the hash too
        hash = mix(hash, both);
        hash = mix(hash, three(a.q, b.q));
        FOR(i, 16) FOR(k, 4) many[i][k] = (float)(next() >> 20 & 15);
        v4 const limit = { 4, 5, 6, 7 }, low = { 1, 1, 0, 1 };
        hash = mix(hash, find_any(many, low, 16));
        hash = mix(hash, find_all(many, limit, 16));
        put("branches", hash);
    }
}
