// Matrices that are read and changed by their columns, transposed or not, also over themselves in memory
#include "vfpu.h"

#define COLUMN(m, c) __builtin_shufflevector(m, m, c * 4, c * 4 + 1, c * 4 + 2, c * 4 + 3)
#define ROW(m, r)    __builtin_shufflevector(m, m, r, r + 4, r + 8, r + 12)
#define FROM4(a, b, c, d) __builtin_shufflevector(__builtin_shufflevector(a, b, 0, 1, 2, 3, 4, 5, 6, 7), \
    __builtin_shufflevector(c, d, 0, 1, 2, 3, 4, 5, 6, 7), 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15)

NOINLINE void replace(m4 * r, m4 const * a, v4 * v) { m4 m = *a; v4 const old = COLUMN(m, 3); *r = FROM4(COLUMN(m, 0), COLUMN(m, 1), COLUMN(m, 2), old + *v); *v = old; }
NOINLINE void second(m4 * r, m4 const * a, v4 * v) { m4 m = *a; v4 const old = COLUMN(m, 1); *r = FROM4(COLUMN(m, 0), *v, COLUMN(m, 2), COLUMN(m, 3)); *v = old * COLUMN(m, 2); }
NOINLINE void swap(m4 * r, m4 const * a) { m4 m = *a; *r = FROM4(COLUMN(m, 2), COLUMN(m, 1), COLUMN(m, 0), COLUMN(m, 3)); }
NOINLINE void turn(m4 * r, m4 const * a, v4 v) { m4 m = *a; *r = FROM4(COLUMN(m, 1), COLUMN(m, 2), COLUMN(m, 3), v); }
NOINLINE void constant(m4 * r, m4 const * a) { m4 m = *a; v4 const k = { 1, 2, 0, -1 }; *r = FROM4(COLUMN(m, 0), k, COLUMN(m, 2), COLUMN(m, 0)); }
NOINLINE float two_numbers(m4 * r, m4 const * a, v4 v) { m4 m = *a; float const x = m[5] + m[14]; *r = FROM4(v, COLUMN(m, 1), COLUMN(m, 2), v); return x; }
NOINLINE void by_rows(m4 * r, m4 const * a, v4 v) { m4 t = TRANSPOSE(*a); *r = FROM4(COLUMN(t, 0), COLUMN(t, 1), COLUMN(t, 2), v); }
NOINLINE void inverse(m4 * r, m4 const * a)
{
    m4 m = *a; v4 const move = COLUMN(m, 3), last = { 0, 0, 0, move[3] };
    m = TRANSPOSE(FROM4(COLUMN(m, 0), COLUMN(m, 1), COLUMN(m, 2), last));
    v4 t = -(COLUMN(m, 0) * move[0] + COLUMN(m, 1) * move[1] + COLUMN(m, 2) * move[2]);
    t[3] = move[3];
    *r = FROM4(COLUMN(m, 0), COLUMN(m, 1), COLUMN(m, 2), t);
}
NOINLINE v4 transformed(m4 const * a, v4 v) { m4 m = *a; m4 t = TRANSPOSE(m); return TRANSFORM(t, v) - TRANSFORM(m, v) * 3 + TRANSFORM_T(t, v); }
NOINLINE m4 left(m4 a, m4 b) { return MUL(TRANSPOSE(a), b); }
NOINLINE m4 right(m4 a, m4 b) { return MUL(a, TRANSPOSE(b)); }
NOINLINE m4 all(m4 a, m4 b) { return MUL_T(TRANSPOSE(a), TRANSPOSE(b)) - MUL_BT(TRANSPOSE(a), TRANSPOSE(b)); }
NOINLINE m4 loop(m4 const * p, v4 v, s32 n) { m4 m = p[0]; FOR(i, n) m = FROM4(COLUMN(m, 3), COLUMN(m, 0) + v, COLUMN(p[i], 1), COLUMN(m, 2)); return m; }
NOINLINE m4 maybe(m4 const * a, v4 v, s32 c) { m4 m = *a; if (c) m = FROM4(COLUMN(m, 0), COLUMN(m, 1), v, ROW(m, 2)); return m; }

void test(void)
{
    u32 h[6] = { 0 };
    FOR(i, 100)
    {
        m4 t[4];                                           // The result is in turn elsewhere and in the same place.
        FOR(k, 4) t[k] = smallm();
        m4 * const r = t + (i & 1);
        v4 v = small4();
        replace(r, t, &v);  h[0] = mix4(mixm(h[0], *r), v);
        second(r, t, &v);   h[0] = mix4(mixm(h[0], *r), v);
        second(r, t, (v4 *)t + 1); h[0] = mixm(mixm(h[0], *r), t[0]);
        FOR(k, 4) t[k] = smallm();
        swap(r, t);         h[1] = mixm(h[1], *r);
        turn(r, t, v);      h[1] = mixm(h[1], *r);
        constant(r, t);     h[1] = mixm(h[1], *r);
        h[1] = mixf(h[1], two_numbers(r, t, v)); h[1] = mixm(h[1], *r);
        FOR(k, 4) t[k] = smallm();
        v = small4();
        by_rows(r, t, v);   h[2] = mixm(h[2], *r);
        FOR(k, 4) t[k] = smallm();
        inverse(r, t);      h[3] = mixm(h[3], *r);
        FOR(k, 4) t[k] = smallm();
        h[4] = mix4(h[4], transformed(t, v));
        h[4] = mixm(mixm(mixm(h[4], left(t[0], t[1])), right(t[0], t[1])), all(t[0], t[1]));
        h[5] = mixm(mixm(h[5], loop(t, v, i & 3)), maybe(t, v, i & 1));
    }
    char const * const names[] = { "replaced", "moved", "rows", "inverse", "transposed", "loops" };
    FOR(i, 6) put(names[i], h[i]);
}
