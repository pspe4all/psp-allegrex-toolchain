// The bytes and the halves compared with two bounds, for all their values near the bounds
#include "test.h"

#define RANGE(T, NAME, LOW, COUNT) \
    NOINLINE s32 NAME##_in(T const * p) { return (T)(*p - LOW) < COUNT ? 3 : 7; } \
    NOINLINE s32 NAME##_out(T const * p) { return (T)(*p - LOW) > COUNT ? 3 : 7; } \
    NOINLINE s32 NAME##_later(T const * p, s32 n) { T const c = *p; if (n > 3) return c < LOW ? n : (T)(c + LOW) <= COUNT; return (s8)c; }
#define CHECK(T, NAME) v = (T)i; h = mix(mix(mix(mix(h, (u32)NAME##_in(&v)), (u32)NAME##_out(&v)), (u32)NAME##_later(&v, 2)), (u32)NAME##_later(&v, 9))

RANGE(u8, letter, 65, 26)
RANGE(u8, first, 1, 1)
RANGE(u8, end, 65, 191)
RANGE(u8, before_end, 65, 190)
RANGE(u8, past_end, 65, 192)
RANGE(u8, last, 255, 1)
RANGE(u8, wide, 200, 250)
RANGE(u16, half, 1000, 64536)
RANGE(u16, half_before, 1000, 64535)
RANGE(u16, half_past, 1000, 64537)
RANGE(u16, half_small, 1000, 50)
NOINLINE s32 masked(u32 v) { u32 const c = v & 127; return ((c - 65) & 255) < 26 ? 1 : ((c - 97) & 127) < 31 ? 2 : ((c - 97) & 127) < 32 ? 4 : 5; }
NOINLINE s32 loose_bits(u32 v) { return ((v - 65) & 255) < 26; }
NOINLINE s32 signed_byte(s8 const * p) { return (u8)(*p - 65) < 26 ? 1 : (s8)(*p - 100) < 20; }

void test(void)
{
    u32 h = 0;
    for (u32 i = 0; i < 256; ++i)
    {
        u8 v;
        CHECK(u8, letter); CHECK(u8, first); CHECK(u8, end); CHECK(u8, before_end); CHECK(u8, past_end); CHECK(u8, last); CHECK(u8, wide);
        h = mix(mix(mix(h, (u32)masked(i)), (u32)loose_bits(i * 0x01000101)), (u32)signed_byte((s8 const *)&v));
        if (i % 64 == 63) put("bytes", h);
    }
    for (u32 i = 0; i < 65536; i += i > 900 && i < 1100 || i > 65400 ? 1 : 37)
    {
        u16 v;
        CHECK(u16, half); CHECK(u16, half_before); CHECK(u16, half_past); CHECK(u16, half_small);
    }
    put("halves", h);
}
