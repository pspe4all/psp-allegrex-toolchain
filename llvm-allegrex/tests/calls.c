// How arguments and results pass
#include "test.h"
#include <stdarg.h>

typedef struct { float x; } One;
typedef struct { One o; } Nested;
typedef struct { double d; } Double;
typedef struct { s64 a; } Long;
typedef struct { s32 a, b; } Pair;
typedef struct { s16 a; } Small;
typedef struct { u8 a, b, c; } Three;
typedef struct { float x, y, z, w; } Vector;
typedef struct { s32 v[9]; } Large;
typedef union { s64 a; float f; } Union;
typedef _Complex float Complex;

NOINLINE u32 many(s32 a, float b, s32 c, float d, s64 e, float f, s32 g, double h, s32 i, s64 j, float k, s32 l, s32 m, s64 n)
{
    u32 r = mix(mix((u32)a, bits(b)), (u32)c);
    r = mix(mix(mix(r, bits(d)), (u32)e), (u32)(e >> 32));
    r = mix(mix(mix(r, bits(f)), (u32)g), (u32)(s32)(h * 256.0));
    r = mix(mix(mix(r, (u32)i), (u32)j), (u32)(j >> 32));
    r = mix(mix(mix(r, bits(k)), (u32)l), (u32)m);
    return mix(mix(r, (u32)n), (u32)(n >> 32));
}
NOINLINE float floats(float a, float b, float c, float d, float e, float f, float g, float h, float i, float j)
{
    return a - b * 2 + c * 3 - d * 4 + e * 5 - f * 6 + g * 7 - h * 8 + i * 9 - j * 10;
}
NOINLINE s32 chars(s8 a, u8 b, s16 c, u16 d, _Bool e, s8 f, u8 g, s16 h, s8 i, u16 j) { return a + b * 3 + c * 5 + d * 7 + e * 11 + f * 13 + g * 17 + h * 19 + i * 23 + j * 29; }

NOINLINE One    one(One a, s32 b) { a.x += (float)b; return a; }
NOINLINE Nested nested(Nested a, float b) { a.o.x *= b; return a; }
NOINLINE Double twice(s32 n, Double a) { a.d *= n; return a; }
NOINLINE Long   plus(s32 n, Long a, s32 m) { a.a += n * (s64)m; return a; }
NOINLINE Pair   swap(s32 n, Pair a) { Pair r = { a.b + n, a.a - n }; a.a = 0; return r; }
NOINLINE Small  small(Small a, Small b) { a.a = (s16)(a.a - b.a); return a; }
NOINLINE Three  three(Three a) { Three r = { a.c, a.a, a.b }; return r; }
NOINLINE Vector scale(Vector a, float s) { a.x *= s; a.y *= s; a.z *= s; a.w *= s; return a; }
NOINLINE Large  add(Large a, Large const * b, Large c) { for (int i = 0; i < 9; ++i) a.v[i] += b->v[i] * c.v[8 - i]; c.v[0] = 0; return a; }
NOINLINE Union  both(s32 n, Union a) { a.a ^= n; return a; }
NOINLINE Complex turn(Complex a, float b) { return a * b + 1.0f; }

NOINLINE u32 list(u32 count, char const * kinds, ...)
{
    va_list l, l2;
    va_start(l, kinds);
    va_copy(l2, l);
    u32 r = count;
    while (count--)
        switch (*kinds++)
        {
        case 'i': r = mix(r, va_arg(l, u32)); break;
        case 'l': { u64 v = va_arg(l, u64); r = mix(mix(r, (u32)v), (u32)(v >> 32)); break; }
        case 'd': r = mix(r, bits((float)va_arg(l, double))); break;
        case 'p': { Pair v = va_arg(l, Pair); r = mix(mix(r, (u32)v.a), (u32)v.b); break; }
        case 'o': { One v = va_arg(l, One); r = mix(r, bits(v.x)); break; }
        case 'D': { Double v = va_arg(l, Double); r = mix(r, bits((float)v.d)); break; }
        case 'v': { Vector v = va_arg(l, Vector); r = mix(mix(r, bits(v.x)), bits(v.w)); break; }
        case 's': { Small v = va_arg(l, Small); r = mix(r, (u32)v.a); break; }
        }
    va_end(l);
    r = mix(r, va_arg(l2, u32));
    va_end(l2);
    return r;
}

NOINLINE u32 deep(u32 n, u32 a, u32 b) { u32 v[8]; for (u32 i = 0; i < 8; ++i) v[i] = a * i + b; return n ? deep(n - 1, v[n & 7], a) + v[3] : a ^ b; }
NOINLINE s32 apply(s32 (* f)(s32, s32), s32 a, s32 b) { return f(a, b) + f(b, a); }
static s32 minus(s32 a, s32 b) { return a - 2 * b; }
// The stack of a function whose size is not known
NOINLINE u32 variable(u32 n) { u32 v[n]; for (u32 i = 0; i < n; ++i) v[i] = i * i; u32 r = 0; for (u32 i = 0; i < n; ++i) r = mix(r, v[n - 1 - i]); return r + (((__UINTPTR_TYPE__)v & 3) != 0); }

void test(void)
{
    put("many", many(1, 2.5f, -3, 4.5f, 0x123456789ABCDEFll, -6.5f, 7, 8.25, 9, -10, 11.5f, 12, 13, 0x7766554433221100ll));
    putfloat("floats", floats(1.5f, 2, 3, 4, 5, 6, 7, 8, 9, 10));
    put("chars", (u32)chars(-1, 200, -300, 60000, 1, -100, 250, -30000, 127, 65535));
    putfloat("one", one((One){ 1.25f }, 3).x);
    putfloat("nested", nested((Nested){ { 1.25f } }, -4).o.x);
    putdouble("double", twice(3, (Double){ 1.5 }).d);
    put64("long", (u64)plus(3, (Long){ 1ll << 40 }, -7).a);
    Pair p = { 100, 200 }, q = swap(7, p);
    put("pair", mix(mix(mix((u32)p.a, (u32)p.b), (u32)q.a), (u32)q.b));
    put("small", (u32)small((Small){ -5 }, (Small){ 32767 }).a);
    Three t = three((Three){ 1, 2, 3 });
    put("three", (u32)(t.a << 16 | t.b << 8 | t.c));
    Vector v = { 1, 2, 3, 4 }, w = scale(v, 2.5f);
    putfloat("vector", v.x + w.x * 3 + w.y * 5 + w.z * 7 + w.w * 11 + v.w);
    Large a, b;
    for (int i = 0; i < 9; ++i) { a.v[i] = i * 3 + 1; b.v[i] = 50 - i; }
    Large c = add(a, &b, a);
    u32 h = 0;
    for (int i = 0; i < 9; ++i) h = mix(mix(mix(h, (u32)a.v[i]), (u32)b.v[i]), (u32)c.v[i]);
    put("large", h);
    put64("union", (u64)both(0x55, (Union){ .a = 0x1122334455667788ll }).a);
    Complex z = turn(__builtin_complex(1.5f, -2.0f), 3);
    putfloat("complex", __real__ z * 16 + __imag__ z);
    put("list", list(12, "iilidpoDvsil", 1, 2, 3ull << 33, 4, 5.5, p, (One){ 6.5f }, (Double){ 7.5 }, v, (Small){ -8 }, 9, 10ull << 40));
    format("%d %u %x %s %c %lld %f %d\n", -5, 7, 0xABC, "string", '!', -123456789012345ll, 2.5, 42);
    put("deep", deep(20, 3, 5));
    put("apply", (u32)apply(minus, 30, 4));
    put("variable", variable(17));
}
