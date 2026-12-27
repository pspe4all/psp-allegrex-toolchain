// The FPU, and double by software
#include "test.h"

#pragma STDC FP_CONTRACT OFF

NOINLINE float poly(float a, float b, float c, float x) { return (a * x + b) * x - c; }
NOINLINE float quotient(float a, float b) { return a / b; }
NOINLINE float root(float a) { return __builtin_sqrtf(a); }
NOINLINE float magnitude(float a) { return __builtin_fabsf(a); }
NOINLINE float negative(float a) { return -a; }
NOINLINE s32 compare(float a, float b) { return (a < b) | (a <= b) << 1 | (a > b) << 2 | (a >= b) << 3 | (a == b) << 4 | (a != b) << 5 | __builtin_isunordered(a, b) << 6; }
NOINLINE s32 branch(float a, float b) { if (a < b) return 3; if (a > b) return 7; if (a == b) return 11; return 13; }
NOINLINE float larger(float a, float b) { return a > b ? a : b; }
NOINLINE float choose(s32 c, float a, float b) { return c ? a : b; }
NOINLINE s32 choose_int(float a, float b, s32 x, s32 y) { return a < b ? x : y; }
NOINLINE s32 to_int(float a) { return (s32)a; }
NOINLINE float from_int(s32 a) { return (float)a; }
NOINLINE u32 to_unsigned(float a) { return (u32)a; }
NOINLINE float from_unsigned(u32 a) { return (float)a; }
NOINLINE double mean(double a, double b) { return (a + b) * 0.5; }
NOINLINE double ratio(float a, double b) { return a / b; }
NOINLINE float narrow(double a) { return (float)a; }
NOINLINE s64 to_long(double a) { return (s64)a; }
NOINLINE double from_long(s64 a) { return (double)a; }
NOINLINE s32 compare_double(double a, double b) { return (a < b) | (a >= b) << 1 | (a == b) << 2; }

void test(void)
{
    u32 h[8] = { 0 };
    double d = 1.0;
    for (u32 i = 0; i < 300; ++i)
    {
        float const a = random_float(), b = random_float(), c = random_float(), x = random_float();
        h[0] = mix(h[0], bits(poly(a, b, c, x)));
        h[1] = mix(mix(h[1], bits(quotient(a, b))), bits(root(magnitude(c))));
        h[2] = mix(mix(h[2], bits(negative(a))), bits(larger(a, b)));
        h[3] = mix(mix(mix(h[3], (u32)compare(a, b)), (u32)branch(b, c)), (u32)compare(a, a));
        h[4] = mix(mix(mix(h[4], bits(choose((s32)i & 2, a, b))), (u32)choose_int(a, b, 4, (s32)i)), (u32)branch(a, a));
        u32 const y = next(), z = next(); // the order of arguments is not the same everywhere
        h[5] = mix(mix(mix(mix(h[5], (u32)to_int(a * 1000.0f)), bits(from_int((s32)y))), to_unsigned(magnitude(b) * 65536.0f)), bits(from_unsigned(z)));
        d = mean(d, (double)a) + ratio(b, d + 100.0);
        h[6] = mix(mix(h[6], bits(narrow(d))), (u32)to_long(d * 1e6));
        h[7] = mix(mix(h[7], (u32)compare_double(d, a)), bits(narrow(from_long((s64)((u64)next() << 32 | next())))));
    }
    put("nan", (u32)compare(number(0x7FC00000), 1.0f));
    put("nan branch", (u32)branch(1.0f, number(0x7FC00000)));
    char const * const names[] = { "poly", "div sqrt", "neg max", "compare", "select", "convert", "double", "double2" };
    for (u32 i = 0; i < 8; ++i) put(names[i], h[i]);
    putdouble("last", d);
    putfloat("inf", quotient(1.0f, 0.0f));
}
