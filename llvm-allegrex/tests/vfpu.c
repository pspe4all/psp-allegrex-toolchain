// Vectors: arithmetic, moves, comparisons, arguments, values kept across calls
#include "vfpu.h"

typedef struct { float pad; float v[4]; } Loose;
static v4 table[8];
static float loose[40];

NOINLINE v4 arithmetic(v4 a, v4 b, v4 c) { return (a + b) * c - b * a; }
NOINLINE v4 quotient(v4 a, v4 b) { return a / b; }
NOINLINE v2 pairs(v2 a, v2 b, float s) { return a * s - SCALE2(b, s) + b / a; }
NOINLINE v4 negative(v4 a, v4 b) { return -a * b + (-b); }
NOINLINE v4 constant(v4 a) { v4 const c = { 1, 0.5f, 0, -2 }, d = { 1.5f, 2.25f, -3.125f, 100 }; return a * c + d; }
NOINLINE v4 swap(v4 a) { v4 r = { a[3], a[2], a[1], a[0] }; return r; }
NOINLINE v4 blend(v4 a, v4 b) { v4 r = { a[0], b[2], a[2], b[0] }; return r; }
NOINLINE v4 halves(v2 a, v2 b) { v4 r = { b[0], b[1], a[0], a[1] }; return r; }
NOINLINE v4 splat(float a, v4 b) { v4 r = { a, a, a, a }; return r + b; }
NOINLINE v4 swizzled(v4 a, v4 b) { v4 x = { a[1], a[1], a[0], -a[3] }, y = { b[2], 1, b[0], 0 }; return x * y + x; }
NOINLINE v4 insert(v4 a, float x, s32 i) { a[1] = x; a[i & 3] += 1; return a; }
NOINLINE float extract(v4 a, s32 i) { return a[2] * a[i & 3]; }
NOINLINE float dots(v4 a, v4 b, v2 c, v2 d) { return DOT4(a, b) + DOT3(a, b) * DOT2(c, d) - HDP4(a, b) + SUM4(b); }
// A prefix for a pair must do nothing to a third and a fourth number, which vdot.p would add.
NOINLINE float dot_splat(v4 a, v2 b) { v2 x = { a[1], a[1] }, y = { -b[1], b[0] }; return DOT2(x, x) + DOT2(x, y); }
NOINLINE v4 choose(s32 c, v4 a, v4 b) { return c ? a : b; }
NOINLINE v2 choose2(float x, float y, v2 a, v2 b) { return x < y ? a : b; }
NOINLINE v4i less(v4 a, v4 b) { return a < b; }
NOINLINE v4i different(v4 a, v4 b) { return a != b; }
NOINLINE v4 pick(v4 a, v4 b, v4 x, v4 y) { v4i m = a >= b; return (v4)(((v4i)x & m) | ((v4i)y & ~m)); }
NOINLINE v2 pick2(v2 a, v2 b, v2 x, v2 y) { v2i m = a < b; return (v2)(((v2i)x & m) | ((v2i)y & ~m)); }
NOINLINE v2i equal2(v2 a, v2 b) { return a == b; }
NOINLINE v4 bounds(v4 a, v4 low, v4 high) { return MIN4(MAX4(a, low), high); }
NOINLINE v4 crosses(v4 a, v4 b) { return CROSS(a, b); }
NOINLINE v4 quaternion(v4 a, v4 b) { return QMUL(a, b); }
NOINLINE v4i integers(v4 a) { return TO_INT(a * 0.5f); }
NOINLINE v4 floats(v4i a) { return TO_FLOAT(a); }
NOINLINE v4i integer_sum(v4i a, v4i b) { return (a + b) ^ (a << 3); }
NOINLINE v4 load(v4 const * p, s32 i) { return p[i] + p[i + 1]; }
NOINLINE void store(v4 * p, s32 i, v4 a) { p[i] = a; p[i + 2] = -a; }
NOINLINE v4 load_loose(Loose const * p) { v4 r; __builtin_memcpy(&r, p->v, 16); return r; }
NOINLINE void store_loose(float * p, v4 a, v2 b) { __builtin_memcpy(p + 1, &a, 16); __builtin_memcpy(p + 5, &b, 8); }

// 17 columns: the last one is on the stack, as is what follows it.
NOINLINE u32 many(v4 a, float x, v2 b, m4 m, s32 n, v4 c, v2 d, v4 e, v4 f, v4 g, v2 h, v4 i, v4 j, v2 k, double y, v4 l)
{
    u32 r = mix4(mix2(mix4((u32)n, a), b), c);
    r = mix4(mix4(mix4(mix2(mixm(r, m), d), e), f), g);
    r = mix4(mix2(mix4(mix4(mix2(r, h), i), j), k), l);
    return mixf(mixf(r, x), (float)y);
}

// Clang 21 for Windows does not read a pair well after "...": there, it is in a vector of 4.
#ifdef __vfpu_enabled__
#define PAIR(a) a
typedef v2 Pair;
#else
#define PAIR(a) ((v4){ a[0], a[1], 0, 0 })
typedef v4 Pair;
#endif

NOINLINE v4 variable(s32 n, ...)
{
    __builtin_va_list list;
    __builtin_va_start(list, n);
    v4 sum = { 0 };
    FOR(i, n)
    {
        s32 const k = __builtin_va_arg(list, s32);
        v4 const v = __builtin_va_arg(list, v4);
        Pair const w = __builtin_va_arg(list, Pair);
        sum = sum + v * (float)k;
        sum[0] += w[0] - w[1];
    }
    __builtin_va_end(list);
    return sum;
}

// Many vectors that live across calls
NOINLINE v4 recursive(s32 n, v4 a, v4 b, v4 c)
{
    if (n == 0) return a - c;
    v4 const x = recursive(n - 1, reduce4(b + c), a, reduce4(a * b));
    v4 const y = recursive(n - 1, c, reduce4(x - b), a);
    return reduce4(x * a + y * b + c);
}

// More vectors than the 32 columns
NOINLINE v4 pressure(v4 const * p, s32 n)
{
    v4 v[40];
    FOR(i, 40) v[i] = p[i & 7] + (float)i;
    FOR(k, n)
    {
        v4 const first = v[0];
        FOR(i, 39) v[i] = v[i + 1] - first;
        v[39] = first;
        FOR(i, 40) v[i] = reduce4(v[i]);
    }
    v4 sum = { 0 };
    FOR(i, 40) sum += v[i] * (float)(i & 3);
    return sum;
}

void test(void)
{
    u32 h[12] = { 0 };
    FOR(i, 8) table[i] = small4();
    FOR(i, 100)
    {
        v4 const a = small4(), b = small4(), c = small4(), d = small4();
        v2 const e = small2(), f = small2();
        float const x = small(), y = small();
        v4 const one = { 9, 9, 9, 9 };
        v2 const one2 = { 9, 9 };
        h[0] = mix4(mix4(mix2(h[0], pairs(e + one2, f, x)), quotient(a, b + one)), arithmetic(a, b, c));
        h[1] = mix4(mix4(h[1], negative(a, b)), constant(c));
        h[2] = mix4(mix4(mix4(mix4(h[2], swap(a)), blend(a, b)), halves(e, f)), splat(x, c));
        h[3] = mixf(mix4(mix4(h[3], insert(a, x, i)), swizzled(c, d)), extract(b, i));
        h[4] = mixf(mixf(h[4], dots(a, b, e, f)), dot_splat(a, e));
        h[5] = mix2(mix4(h[5], choose(i & 1, a, b)), choose2(x, y, e, f));
        v4i const l = less(a, b), m = different(a, b), n = integers(a), o = integer_sum(n, l);
        FOR(k, 4) h[6] = mix(mix(mix(mix(h[6], (u32)l[k]), (u32)m[k]), (u32)n[k]), (u32)o[k]);
        h[6] = mix4(mix4(mix4(h[6], pick(a, b, c, d)), bounds(a, b, c)), floats(o));
        v2i const p = equal2(e, f);
        h[6] = mix(mix(mix2(h[6], pick2(e, f, one2, e)), (u32)p[0]), (u32)p[1]);
        h[7] = mix4(mix3(h[7], crosses(a, b)), quaternion(a, b));
        store(table, i % 6, a);
        store_loose(loose + i % 30, b, e);
        h[8] = mix4(mix4(h[8], load(table, i % 7)), load_loose((Loose const *)(loose + i % 30)));
        h[9] = mix(h[9], many(a, x, e, smallm(), i, b, f, c, d, a + b, e - f, c - d, a - b, f - e, y, a - d));
        h[10] = mix4(h[10], variable(3, 2, a, PAIR(e), -1, b, PAIR(f), 5, c, PAIR(e)));
        h[11] = mix4(h[11], pressure(table, i & 7));
        if (i % 10 == 0) h[11] = mix4(h[11], recursive(4, a, b, c));
    }
    char const * const names[] = { "arithmetic", "constants", "shuffles", "elements", "dots", "select", "compare", "cross", "memory", "arguments", "variable", "pressure" };
    FOR(i, 12) put(names[i], h[i]);
}
