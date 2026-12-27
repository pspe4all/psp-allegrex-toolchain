// Matrices of 4x4 and 3x3
#include "vfpu.h"

static m4 table[4];

NOINLINE m4 product(m4 a, m4 b) { return MUL(a, b); }
NOINLINE m4 product_t(m4 a, m4 b) { return MUL_T(a, b); }
NOINLINE m4 product_bt(m4 a, m4 b) { return MUL_BT(a, b); }
NOINLINE u32 product3(u32 h, m4 a, m4 b) { m4 const r = MUL3(a, b); FOR(c, 3) FOR(l, 3) h = mixf(h, r[c * 4 + l]); return h; }
NOINLINE v4 transform(m4 m, v4 v) { return TRANSFORM(m, v); }
NOINLINE v4 transform_t(m4 m, v4 v) { return TRANSFORM_T(m, v); }
NOINLINE v4 transform3(m4 m, v4 v) { return TRANSFORM3(m, v); }
NOINLINE m4 sum(m4 a, m4 b) { return a + b * 2.0f - b / 4.0f; }
NOINLINE m4 scaled(m4 a, float s) { return MSCALE(a, s); }
NOINLINE m4 identity(void) { m4 r = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 }; return r; }
NOINLINE v4 row(m4 m) { v4 r = { m[2], m[6], m[10], m[14] }; return r; }
NOINLINE v4 column(m4 m) { v4 r = { m[4], m[5], m[6], m[7] }; return r; }
NOINLINE m4 from_columns(v4 a, v4 b, v4 c, v4 d) { m4 r = { a[0], a[1], a[2], a[3], b[0], b[1], b[2], b[3], c[0], c[1], c[2], c[3], d[0], d[1], d[2], d[3] }; return r; }
NOINLINE m4 from_rows(v4 a, v4 b, v4 c, v4 d) { m4 r = { a[0], b[0], c[0], d[0], a[1], b[1], c[1], d[1], a[2], b[2], c[2], d[2], a[3], b[3], c[3], d[3] }; return r; }
NOINLINE m4 choose(s32 c, m4 a, m4 b) { return c ? a : b; }
NOINLINE float element(m4 m, s32 i) { m[i & 15] += 3; return m[5] * m[i * 7 & 15]; }
NOINLINE m4 power(m4 m, s32 n) { m4 r = identity(); while (n--) r = reducem(MUL(r, m)); return r; }
NOINLINE m4 chain(m4 const * p) { return MUL(reducem(MUL(p[0], p[1])), reducem(MUL(p[2], p[3]))); }

// 11 matrices for 8 places
NOINLINE m4 pressure(m4 const * p, s32 n)
{
    m4 m[11];
    FOR(i, 11) m[i] = p[i & 3];
    FOR(k, n) FOR(i, 10) m[i] = reducem(MUL(m[i + 1], m[0]));
    m4 r = m[10];
    FOR(i, 10) r += m[i];
    return r;
}

NOINLINE m4 recursive(s32 n, m4 a, m4 b)
{
    if (n == 0) return a;
    m4 const x = recursive(n - 1, b, reducem(MUL(a, b)));
    return reducem(x + a - TRANSPOSE(recursive(n - 1, x, b)));
}

void test(void)
{
    u32 h[8] = { 0 };
    FOR(i, 40)
    {
        m4 const a = smallm(), b = smallm();
        v4 const v = small4(), w = small4(), x = small4(), y = small4();
        table[i & 3] = a;
        h[0] = mixm(mixm(mixm(h[0], product(a, b)), product_t(a, b)), product_bt(a, b));
        h[1] = mix3(mix4(mix4(h[1], transform(a, v)), transform_t(a, v)), transform3(a, v));
        h[1] = product3(h[1], a, b);
        h[2] = mixm(mixm(mixm(h[2], sum(a, b)), scaled(a, v[1])), identity());
        h[3] = mixm(mixm(mix4(mix4(h[3], row(a)), column(b)), from_columns(v, w, x, y)), from_rows(v, w, x, y));
        h[4] = mixf(mixm(h[4], choose(i & 1, a, b)), element(a, i));
        h[5] = mixm(mixm(h[5], power(a, 3)), chain(table));
        h[6] = mixm(h[6], pressure(table, i & 3));
        h[7] = mixm(h[7], recursive(3, a, b));
    }
    char const * const names[] = { "product", "transform", "arithmetic", "parts", "select", "chain", "pressure", "recursive" };
    FOR(i, 8) put(names[i], h[i]);
}
