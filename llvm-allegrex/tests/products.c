// Products by constants, in 32 and 64 bits, against the same by a number that the compiler does not know; and by small numbers
#include "test.h"

#define PRODUCTS(NAME, C) \
    NOINLINE u32 low##NAME(u32 x) { return x * (u32)(C); } \
    NOINLINE u32 less##NAME(u32 x, u32 y) { return y - x * (u32)(C); } \
    NOINLINE s64 wide##NAME(s32 x) { return (s64)x * (C); } \
    NOINLINE u64 wide_unsigned##NAME(u32 x) { return (u64)x * (u32)(C); } \
    NOINLINE s64 whole##NAME(s64 x) { return x * (C); } \
    NOINLINE s64 sum##NAME(s64 s, s32 x) { return s + (s64)x * (C); }
#define CHECK(NAME, C) n = C; w = ((u64)x << 32 | y) ^ x; \
    bad += low##NAME(x) != x * (u32)n; bad += less##NAME(x, y) != y - x * (u32)n; \
    bad += wide##NAME((s32)x) != (s64)(s32)x * n; bad += wide_unsigned##NAME(x) != (u64)x * (u32)n; \
    bad += whole##NAME((s64)w) != (s64)(w * (u64)(s64)n); bad += sum##NAME((s64)w, (s32)x) != (s64)(w + (u64)((s64)(s32)x * n)); \
    h = mix(mix(h, low##NAME(x)), (u32)(wide##NAME((s32)x) >> 32))

PRODUCTS(_3, 3)
PRODUCTS(_5, 5)
PRODUCTS(_7, 7)
PRODUCTS(_10, 10)
PRODUCTS(_15, 15)
PRODUCTS(_23, 23)
PRODUCTS(_45, 45)
PRODUCTS(_100, 100)
PRODUCTS(_255, 255)
PRODUCTS(_257, 257)
PRODUCTS(_641, 641)
PRODUCTS(_1000, 1000)
PRODUCTS(_4095, 4095)
PRODUCTS(_10007, 10007)
PRODUCTS(_32767, 32767)
PRODUCTS(_32768, 32768)
PRODUCTS(_40000, 40000)
PRODUCTS(_65521, 65521)
PRODUCTS(_65535, 65535)
PRODUCTS(_65537, 65537)
PRODUCTS(_1000003, 1000003)
PRODUCTS(_16777215, 16777215)
PRODUCTS(_16777217, 16777217)
PRODUCTS(_2147483647, 2147483647)
PRODUCTS(_minus_1, -1)
PRODUCTS(_minus_3, -3)
PRODUCTS(_minus_10, -10)
PRODUCTS(_minus_15, -15)
PRODUCTS(_minus_100, -100)
PRODUCTS(_minus_65521, -65521)
PRODUCTS(_lowest, (-2147483647 - 1))

// The small number is on one side, then on the other
NOINLINE s32 byte_first(u8 const * p, s32 x) { return *p * x; }
NOINLINE s32 half_second(s32 x, s16 const * p) { return x * *p; }
NOINLINE s64 byte_wide(s8 const * p, s32 x) { return (s64)*p * x; }
NOINLINE u64 half_sum(u64 s, u32 x, u16 const * p) { return s + (u64)x * *p; }
NOINLINE s64 half_less(s64 s, s16 const * p, s32 x) { return s - (s64)*p * x; }
NOINLINE u32 tenth(u8 const * p) { return *p * 1000u / 10; }
NOINLINE u32 quotient(u32 x) { return x / 10 + x % 1000; }

static u32 const values[] = { 0, 1, 2, 127, 128, 255, 256, 999, 32767, 32768, 65535, 65536, 0x12345, 0xffffff, 0x1000000, 0x7fffffff, 0x80000000, 0x80000001, 0xffff0000, 0xffffff00, 0xffffffff };

void test(void)
{
    u32 h = 0, bad = 0;
    for (u32 i = 0; i < sizeof values / sizeof *values; ++i)
        for (u32 j = 0; j < 3; ++j)
        {
            s32 volatile n; u64 w; u32 const x = values[i], y = values[(i * 5 + j * 7) % (sizeof values / sizeof *values)];
            CHECK(_3, 3);
            CHECK(_5, 5);
            CHECK(_7, 7);
            CHECK(_10, 10);
            CHECK(_15, 15);
            CHECK(_23, 23);
            CHECK(_45, 45);
            CHECK(_100, 100);
            CHECK(_255, 255);
            CHECK(_257, 257);
            CHECK(_641, 641);
            CHECK(_1000, 1000);
            CHECK(_4095, 4095);
            CHECK(_10007, 10007);
            CHECK(_32767, 32767);
            CHECK(_32768, 32768);
            CHECK(_40000, 40000);
            CHECK(_65521, 65521);
            CHECK(_65535, 65535);
            CHECK(_65537, 65537);
            CHECK(_1000003, 1000003);
            CHECK(_16777215, 16777215);
            CHECK(_16777217, 16777217);
            CHECK(_2147483647, 2147483647);
            CHECK(_minus_1, -1);
            CHECK(_minus_3, -3);
            CHECK(_minus_10, -10);
            CHECK(_minus_15, -15);
            CHECK(_minus_100, -100);
            CHECK(_minus_65521, -65521);
            CHECK(_lowest, (-2147483647 - 1));
            u8 const b = (u8)y; u16 const k = (u16)y; s16 const s = (s16)y; s8 const c = (s8)y;
            n = b; bad += byte_first(&b, (s32)x) != (s32)((u32)n * x);
            n = s; bad += half_second((s32)x, &s) != (s32)(x * (u32)n); bad += half_less((s64)w, &s, (s32)x) != (s64)(w - (u64)((s64)n * (s32)x));
            n = c; bad += byte_wide(&c, (s32)x) != (s64)n * (s32)x;
            n = k; bad += half_sum(w, x, &k) != w + (u64)x * (u32)n;
            n = 10; bad += tenth(&b) != b * 1000u / (u32)n;
            bad += quotient(x) != x / (u32)n + x % (u32)(n * 100);
        }
    put("products", h);
    put("wrong", bad);
}
