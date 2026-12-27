// Vectors that are rows of matrices, and the constraints Yc and Yr of the inline assembly
#include "vfpu.h"

#ifdef __vfpu_enabled__
#include "../../psp-include/psp_vfpu.h"
#else
static m4 vfpu_columns4(v4 a, v4 b, v4 c, v4 d) { m4 r; FOR(i, 4) { r[i] = a[i]; r[4 + i] = b[i]; r[8 + i] = c[i]; r[12 + i] = d[i]; } return r; }
static m4 vfpu_set_column4(m4 m, v4 v, int i) { FOR(j, 4) m[i * 4 + j] = v[j]; return m; }
static m4 vfpu_set_row4(m4 m, v4 v, int i) { FOR(j, 4) m[i + j * 4] = v[j]; return m; }
#define vfpu_column4(m, i) ((v4){ (m)[(i) * 4], (m)[(i) * 4 + 1], (m)[(i) * 4 + 2], (m)[(i) * 4 + 3] })
#define vfpu_row4(m, i)    ((v4){ (m)[(i)], (m)[(i) + 4], (m)[(i) + 8], (m)[(i) + 12] })
#endif

static v4 table[4], result[4];

NOINLINE m4 rows(v4 a, v4 b, v4 c, v4 d)
{
    m4 m = { 0 };
    m = vfpu_set_row4(m, a + b, 0);
    m = vfpu_set_row4(m, b - c, 1);
    m = vfpu_set_row4(m, c + d, 2);
    return vfpu_set_row4(m, d - a, 3);
}
NOINLINE m4 one_row(m4 m, v4 v) { return vfpu_set_row4(m, v + v, 2); }
NOINLINE m4 both(m4 m, v4 v) { return vfpu_set_column4(vfpu_set_row4(m, v + v, 2), v - vfpu_row4(m, 1), 1); }
NOINLINE m4 exchange(m4 m) { return vfpu_set_row4(vfpu_set_row4(m, vfpu_row4(m, 3), 0), vfpu_row4(m, 0), 3); }
NOINLINE m4 crossed(m4 m, m4 n) { return vfpu_set_row4(m, vfpu_column4(n, 1), 3); }
NOINLINE void transpose(v4 const * p, v4 * q)
{
    m4 const m = vfpu_columns4(p[0], p[1], p[2], p[3]);
    q[0] = vfpu_row4(m, 0);
    q[1] = vfpu_row4(m, 1);
    q[2] = vfpu_row4(m, 2);
    q[3] = vfpu_row4(m, 3);
}
NOINLINE v4 across(v4 a, v4 b, v4 c, v4 d) { v4 r = { d[2], b[2], a[2], c[2] }; return r + a; }
NOINLINE v4 across3(v4 a, v4 b, v4 c) { v4 r = { a[1], b[1], c[1], 0 }; return r * b; }
NOINLINE v4 twice(v4 a, v4 b, v4 c) { v4 r = { a[1], b[1], a[1], c[1] }; return r; }
NOINLINE v4 later(s32 n, v4 a, v4 b, v4 c, v4 d)
{
    v4 r = a;
    while (n--) { v4 const t = { a[0], b[0], c[0], d[0] }; r = reduce4(r + t); a = b; }
    return r;
}
// GCC does not have Yc and Yr.
NOINLINE v4 in_row(v4 a, v4 b)
{
#if defined(__vfpu_enabled__) && defined(__clang__)
    v4 r, c;
    __asm__("vadd.q %0, %1, %2" : "=Yr"(r) : "Yr"(a), "Yc"(b));
    __asm__("vsub.q %0, %1, %2" : "=Yc"(c) : "Yr"(r), "C"(a));
    return c * r;
#else
    return b * (a + b);
#endif
}

void test(void)
{
    u32 h[5] = { 0 };
    FOR(i, 40)
    {
        m4 const m = smallm(), n = smallm();
        v4 const a = small4(), b = small4(), c = small4(), d = small4();
        h[0] = mixm(mixm(mixm(h[0], rows(a, b, c, d)), one_row(m, a)), both(m, b));
        h[1] = mixm(mixm(h[1], exchange(m)), crossed(m, n));
        FOR(j, 4) table[j] = small4();
        transpose(table, result);
        FOR(j, 4) h[2] = mix4(h[2], result[j]);
        h[3] = mix4(mix4(mix4(mix4(h[3], across(a, b, c, d)), across3(a, b, c)), twice(a, b, c)), later(i & 3, a, b, c, d));
        h[4] = mix4(h[4], in_row(a, b));
    }
    char const * const names[] = { "set", "move", "transpose", "across", "asm" };
    FOR(i, 5) put(names[i], h[i]);
}
