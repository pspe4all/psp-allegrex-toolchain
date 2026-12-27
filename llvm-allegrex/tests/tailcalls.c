// Calls at the end of a function, which become jumps, and the instructions moved into the slots of jumps
#include "test.h"
#include <stdarg.h>

typedef struct { s32 v[6]; } Six;
typedef s32 (*Eight)(s32, s32, s32, s32, s32, s32, s32, s32);

static s32 state;

NOINLINE s32 step(s32 a) { state = (s32)mix((u32)state, (u32)a); return state; }
NOINLINE s32 ten(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f, s32 g, s32 h, s32 i, s32 j)
{
    return a + b * 3 + c * 5 + d * 7 + e * 11 + f * 13 + g * 17 + h * 19 + i * 23 + j * 29;
}
// The arguments of the stack change places
NOINLINE s32 reversed(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f, s32 g, s32 h, s32 i, s32 j) { return ten(j, i, h, g, f, e, d, c, b, a); }
NOINLINE s32 exchanged(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f, s32 g, s32 h, s32 i, s32 j) { step(i); return ten(a, b, c, d, e, f, g, h, j, i); }
NOINLINE s32 shorter(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f, s32 g, s32 h, s32 i, s32 j) { return step(a + i * j); }
NOINLINE s32 longer(s32 a, s32 b) { return ten(b, a, a, b, a, b, b, a, a - b, b - a); }

// The address of the function stays across calls while all the registers of arguments are taken
NOINLINE s32 eight(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f, s32 g, s32 h) { return ten(a, b, c, d, e, f, g, h, a, h); }
NOINLINE s32 through(Eight p, s32 a, s32 b, s32 c, s32 d, s32 e, s32 f, s32 g)
{
    s32 x = step(a), y = step(b);
    return p(x, y, c, d, e, f, g, x ^ y);
}

// The caller gives the address of the structure back; the called function does not
NOINLINE void fill(Six * p, s32 a) { for (int i = 0; i < 6; ++i) p->v[i] = step(a + i); }
NOINLINE Six  six(s32 a) { Six r; fill(&r, a); return r; }
NOINLINE Six  again(s32 a) { return six(a + 1); }
NOINLINE s32  sum(Six const * p) { s32 r = 0; for (int i = 0; i < 6; ++i) r = r * 7 + p->v[i]; return r; }
NOINLINE s32  local(s32 a) { Six s = six(a); return sum(&s); } // s must still be there
NOINLINE s32  given(Six s) { return sum(&s); }

NOINLINE s32 listed(s32 n, va_list l) { s32 r = 0; while (n--) r = r * 5 + va_arg(l, s32); return r; }
NOINLINE s32 variadic(s32 n, ...) { va_list l; va_start(l, n); s32 r = listed(n, l); va_end(l); return r; }

// The same with a called function that writes on the stack, where the arguments would be if their frame was given back too soon
NOINLINE s32 busy(s32 n, va_list l)
{
    s32 volatile t[32];
    for (int i = 0; i < 32; ++i) t[i] = -1;
    s32 r = listed(n, l);
    for (int i = 0; i < 32; ++i) r += t[i];
    return r;
}
NOINLINE s32 variadic_busy(s32 n, ...) { va_list l; va_start(l, n); s32 r = busy(n, l); va_end(l); return r; }
NOINLINE s32 given_busy(Six s) { s32 volatile t[16]; for (int i = 0; i < 16; ++i) t[i] = i; s.v[2] += t[3]; return sum(&s) + t[5]; }
NOINLINE s32 copied(Six const * p) { return given_busy(*p); } // The called function copies what it changes

NOINLINE s32 odd(s32 n, s32 r);
NOINLINE s32 even(s32 n, s32 r) { return n ? odd(n - 1, r * 3 + n) : r; }
NOINLINE s32 odd(s32 n, s32 r) { return n ? even(n - 1, r ^ n) : step(r); }

NOINLINE float  halved(float a) { return a * 0.5f; }
NOINLINE float  floating(float a, s32 b) { return halved(a + (float)b); }
NOINLINE s64    wide(s32 a, s64 b) { return b * a; }
NOINLINE s64    widened(s64 a, s32 b) { return wide(b, a); }
NOINLINE s8     narrow(s32 a) { return (s8)step(a); }
NOINLINE s32    extended(s32 a) { return narrow(a); }
NOINLINE void   nothing(s32 a) { step(a); }
NOINLINE s32    chosen(s32 a, s32 b)
{
    if (a < b) return step(a);
    if (a == b) return longer(a, b);
    nothing(b);
    switch (a & 7)
    {
    case 0: return step(b + 1);
    case 1: return reversed(a, b, 1, 2, 3, 4, 5, 6, 7, 8);
    case 2: return even(a & 15, b);
    case 5: return extended(b);
    default: return a;
    }
}
// Loads, stores and calls near jumps
NOINLINE s32 walk(s32 * p, s32 volatile * q, s32 n)
{
    s32 r = 0;
    for (s32 i = 0; i < n; ++i)
    {
        s32 x = p[i];
        *q = x;
        if (x & 1) { p[i] = r; step(*q); }
        else if (x & 2) { r += p[(i + 1) % n]; *q = r; }
        r ^= *q + p[i];
        if (r == 77) break;
    }
    return step(r);
}

void test(void)
{
    s32 table[16];
    s32 volatile cell = 0;
    for (int n = 0; n < 40; ++n)
    {
        s32 a = (s32)next(), b = (s32)next() % 100, c = (s32)(next() % 100);
        put("reversed", (u32)reversed(a, b, 3, 4, c, 6, 7, 8, a ^ b, 10));
        put("exchanged", (u32)exchanged(a, b, 3, 4, c, 6, 7, 8, a ^ b, 10));
        put("shorter", (u32)shorter(a, b, 3, 4, c, 6, 7, 8, b, c));
        put("longer", (u32)longer(b, c));
        put("through", (u32)through(eight, a, b, c, 4, 5, 6, 7));
        Six s = again(a);
        put("again", (u32)sum(&s));
        put("local", (u32)local(b));
        put("given", (u32)given(s));
        put("variadic", (u32)variadic(11, a, b, c, 1, 2, 3, 4, 5, 6, 7, 8));
        put("variadic_busy", (u32)variadic_busy(11, a, b, c, 1, 2, 3, 4, 5, 6, 7, 8));
        put("copied", (u32)copied(&s));
        put("again", (u32)sum(&s));
        put("even", (u32)even(500 + b, a));
        putfloat("floating", floating((float)b, c));
        put64("widened", (u64)widened(a, b));
        put("extended", (u32)extended(a));
        put("chosen", (u32)chosen(b, c));
        put("chosen", (u32)chosen(c, c));
        for (int i = 0; i < 16; ++i) table[i] = (s32)next();
        put("walk", (u32)walk(table, &cell, 16));
        put("table", (u32)table[n & 15]);
    }
    put("state", (u32)state);
}
