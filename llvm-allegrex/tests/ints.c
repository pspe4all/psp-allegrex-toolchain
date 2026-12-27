// The integers: what the Allegrex does in its own way
#include "test.h"

#define ROUNDS 200

NOINLINE s32 mul_add(s64 * sum, s32 a, s32 b) { *sum += (s64)a * b; return (s32)(*sum >> 32); }
NOINLINE u64 mul_sub(u64 sum, u32 a, u32 b) { return sum - (u64)a * b; }
NOINLINE s64 dot(s32 const * a, s32 const * b, u32 n) { s64 s = 0; while (n--) s += (s64)*a++ * *b++; return s; }
NOINLINE u32 rotate(u32 v, u32 n) { return v << (n & 31) | v >> (-n & 31); }
NOINLINE u32 rotate7(u32 v) { return v >> 7 | v << 25; }
NOINLINE u32 swap(u32 v) { return __builtin_bswap32(v); }
NOINLINE u16 swap16(u16 v) { return __builtin_bswap16(v); }
NOINLINE u64 swap64(u64 v) { return __builtin_bswap64(v); }
#if __has_builtin(__builtin_bitreverse32)
NOINLINE u32 reverse(u32 v) { return __builtin_bitreverse32(v); }
#else
NOINLINE u32 reverse(u32 v) { u32 r = 0; for (int i = 0; i < 32; ++i) r = r << 1 | (v >> i & 1); return r; }
#endif
NOINLINE s32 smax(s32 a, s32 b) { return a > b ? a : b; }
NOINLINE s32 smin(s32 a, s32 b) { return a < b ? a : b; }
NOINLINE u32 umax(u32 a, u32 b) { return a > b ? a : b; }
NOINLINE s32 clamp(s32 v) { return smin(smax(v, -32768), 32767); }
NOINLINE s32 zeros(u32 v) { return v ? __builtin_clz(v) : 32; }
NOINLINE s32 ones(u32 v) { return ~v ? __builtin_clz(~v) : 32; }
NOINLINE s32 trailing(u32 v) { return v ? __builtin_ctz(v) : 32; }
NOINLINE s32 zeros64(u64 v) { return v ? __builtin_clzll(v) : 64; }
NOINLINE s32 bits_set(u32 v) { return __builtin_popcount(v); }
NOINLINE u32 field(u32 v) { return v >> 5 & 0x7FF; }
NOINLINE u32 insert(u32 v, u32 f) { return (v & ~0x0003FF00u) | (f << 8 & 0x0003FF00u); }
NOINLINE s32 byte(s32 v) { return (s8)v; }
NOINLINE s32 half(s32 v) { return (s16)(v >> 3); }
NOINLINE s32 choose(s32 c, s32 a, s32 b) { return c ? a : b; }
NOINLINE s32 choose_less(s32 a, s32 b, s32 x, s32 y) { return a < b ? x : y; }
NOINLINE u64 choose64(u32 c, u64 a, u64 b) { return c == 7 ? a : b; }
NOINLINE u64 shift_left(u64 v, u32 n) { return v << (n & 63); }
NOINLINE u64 shift_right(u64 v, u32 n) { return v >> (n & 63); }
NOINLINE s64 shift_signed(s64 v, u32 n) { return v >> (n & 63); }
NOINLINE s32 divide(s32 a, s32 b) { return a / b; }
NOINLINE s32 rest(s32 a, s32 b) { return a % b; }
NOINLINE u32 divide_by_10(u32 a) { return a / 10; }
NOINLINE s32 rest_of_1000(s32 a) { return a % 1000; }

struct Fields { u32 a : 3, b : 11, c : 1, d : 17; s32 e : 5, f : 27; };
NOINLINE u32 fields(struct Fields * f, u32 v) { f->b = v; f->e = (s32)v; f->d += v; return f->b + (u32)f->e + f->a + (u32)f->f + f->c; }

NOINLINE s32 jumps(u32 v)
{
    switch (v % 13)
    {
    case 0: return 11; case 1: return -5; case 2: return (s32)v; case 3: return (s32)(v >> 4);
    case 4: return 7; case 5: return (s32)(v ^ 0x55); case 6: return 99; case 7: return 1000; case 9: return (s32)~v;
    }
    return 0;
}

struct __attribute__((packed)) Loose { u8 a; u32 b; u16 c; u64 d; };
NOINLINE u64 loose(struct Loose * p, u32 v) { p->b ^= v; p->c += (u16)v; p->d -= v; return p->b + p->c + p->d; }

// Sums and differences of products, some of them used twice
NOINLINE s64 products(s32 a, s32 b, s32 c, s32 d) { return (s64)a * b + (s64)c * d; }
NOINLINE s64 determinant(s32 a, s32 b, s32 c, s32 d) { return (s64)a * d - (s64)b * c; }
NOINLINE u64 unsigned_determinant(u32 a, u32 b, u32 c, u32 d) { return (u64)a * d - (u64)b * c; }
NOINLINE s64 shared(s32 a, s32 b, s32 c, s32 d, s64 * out) { s64 m = (s64)a * b, n = (s64)c * d; *out = m + n; return (m - n) ^ m; }
NOINLINE s32 high(s32 a, s32 b, s32 c, s32 d) { return (s32)(((s64)a * b + (s64)c * d + ((s64)a * d)) >> 32); }

// Fields of bits that are cleared
#define CLEAR(size, at) h = mix(h, v & ~((size) << (at)))
NOINLINE u32 clears(u32 v)
{
    u32 h = 0;
    CLEAR(1u, 0); CLEAR(1u, 15); CLEAR(1u, 16); CLEAR(1u, 30); CLEAR(1u, 31); CLEAR(7u, 0); CLEAR(0xFFu, 8); CLEAR(0xFFu, 16);
    CLEAR(0xFFu, 24); CLEAR(0xFFFFu, 0); CLEAR(0xFFFFu, 8); CLEAR(0xFFFFu, 15); CLEAR(0x7FFFu, 0); CLEAR(0x1FFFFu, 0); CLEAR(0x1FFFFu, 14);
    return h;
}
NOINLINE u32 clear_last(u32 v) { return (v + 7) & ~7u; }
NOINLINE u32 clear_and_keep(u32 v) { u32 w = v & ~0xFFF0u; return (v ^ w) * w; }

// Fields of bits that are put in a number. OVER may meet bits that are not 0.
#define PUT(size, at) h = mix(h, (a & ~((size) << (at))) | (b & (size)) << (at)); h = mix(h, ((b >> 7 & (size)) << (at)) | (a & ~((size) << (at))))
#define KEEP(size, at) h = mix(h, (a & ~((size) << (at))) | (b & (size) << (at)))
#define OVER(size, at) h = mix(h, a | (b & (size)) << (at)); h = mix(h, (a & ~((size) << (at) & 0x5A5A5A5Au)) | (b & (size)) << (at))
NOINLINE u32 puts_(u32 a, u32 b)
{
    u32 h = 0;
    PUT(1u, 0); PUT(1u, 31); PUT(0xFFu, 4); PUT(0xFFu, 0); PUT(0xFFu, 24); PUT(0xFFFFu, 16); PUT(0xFFFFu, 0); PUT(0x1FFFFu, 9); PUT(0x7FFFFFFFu, 1);
    KEEP(1u, 0); KEEP(1u, 31); KEEP(0xFFu, 4); KEEP(0xFFu, 16); KEEP(0xFFu, 24); KEEP(0xFFFFu, 0); KEEP(0xFFFFu, 16);
    OVER(1u, 31); OVER(0xFFu, 4); OVER(0xFFFFu, 16); OVER(0xFFFFu, 0);
    return h;
}
NOINLINE u32 color8888(u32 r, u32 g, u32 b, u32 a) { return (r & 0xFF) | (g & 0xFF) << 8 | (b & 0xFF) << 16 | a << 24; }
NOINLINE u32 color565(u32 c) { return (c >> 3 & 31) | (c >> 10 & 63) << 5 | (c >> 19 & 31) << 11; }
NOINLINE u32 color5650(u32 c) { return (c & 31) << 3 | (c >> 5 & 63) << 10 | (c >> 11 & 31) << 19 | 0xFF000000u; }
NOINLINE u32 color4444(u32 c) { return (c >> 4 & 0xF) | (c >> 8 & 0xF0) | (c >> 12 & 0xF00) | (c >> 16 & 0xF000); }
NOINLINE u32 red_blue(u32 c) { return (c & 0xFF00FF00u) | (c >> 16 & 0xFF) | (c & 0xFF) << 16; }
NOINLINE u32 halves(u32 a, u32 b) { return mix(mix(mix(a << 16 | (b & 0xFFFF), a << 16 | b >> 16), (b & 0xFFFF0000u) | a >> 16), a >> 1 | b << 31); }

// Sums of products that a loop carries: hi and lo can keep some of them.
NOINLINE s64 sum_from(s32 const * p, s32 const * q, s32 n, s64 s) { for (s32 i = 0; i < n; ++i) s -= (s64)p[i] * q[i]; return s; }
NOINLINE u64 sum_mixed(u32 const * p, u32 const * q, s32 n) { u64 s = 0x8000; for (s32 i = 0; i + 1 < n; i += 2) s = s + (u64)p[i] * q[i] - (u64)p[i + 1] * q[i + 1]; return s; }
NOINLINE s64 sum_every(s32 const * p, s32 const * q, s32 n, s64 * r) { s64 s = 0; for (s32 i = 0; i < n; ++i) { s += (s64)p[i] * q[i]; r[i] = s; } return s; }
NOINLINE s64 sum_two(s32 const * p, s32 const * q, s32 n) { s64 s = 0, t = 1; for (s32 i = 0; i < n; ++i) { s += (s64)p[i] * q[i]; t -= (s64)p[i] * p[i]; } return s ^ t; }
NOINLINE s64 sum_divide(s32 const * p, s32 const * q, s32 n) { s64 s = 0; for (s32 i = 0; i < n; ++i) s += (s64)(p[i] / 3) * (q[i] % (i + 1)); return s; }
NOINLINE s64 sum_call(s32 const * p, s32 n) { s64 s = 0; for (s32 i = 0; i < n; ++i) s += (s64)p[i] * (s32)(products(i, n, 3, p[i]) >> 1); return s; }
NOINLINE s64 sum_exits(s32 const * p, s32 const * q, s32 n) { s64 s = 0; for (s32 i = 0; i < n; ++i) { if ((p[i] & 15) == 3) return s * 3; if ((q[i] & 15) == 3) break; s += (s64)p[i] * q[i]; } return s; }
NOINLINE s64 sum_if(s32 const * p, s32 const * q, s32 n) { s64 s = 5; for (s32 i = 0; i < n; ++i) if (p[i] > q[i]) s += (s64)p[i] * q[i]; return s; }
NOINLINE void sum_matrix(s64 * r, s32 const * a, s32 const * b) { for (s32 i = 0; i < 2; ++i) for (s32 j = 0; j < 2; ++j) { s64 s = i * j; for (s32 k = 0; k < 8; ++k) s += (s64)a[i * 8 + k] * b[k * 2 + j]; r[i * 2 + j] = s; } }
NOINLINE u32 sums(s32 const * a, s32 const * b, s32 n)
{
    s64 r[16] = { 0 }, m[4];
    sum_matrix(m, a, b);
    s64 const s[] = { sum_from(a, b, n, a[0]), (s64)sum_mixed((u32 const *)a, (u32 const *)b, n), sum_every(a, b, n, r), sum_two(a, b, n), sum_divide(a, b, n),
                      sum_call(a, n), sum_exits(a, b, n), sum_if(a, b, n), r[n / 2], r[0], m[0], m[1], m[2], m[3] };
    u32 h = 0;
    for (u32 i = 0; i < 14; ++i) h = mix(mix(h, (u32)s[i]), (u32)(s[i] >> 32));
    return h;
}

void test(void)
{
    u32 h[16] = { 0 };
    s64 sum = 0;
    u64 wide = 0;
    struct Fields f = { 5, 0, 1, 0, 0, -77 };
    struct Loose l = { 1, 2, 3, 4 };
    s32 a[16], b[16];
    for (u32 i = 0; i < ROUNDS; ++i)
    {
        u32 const x = next() >> (next() & 31), y = next() >> (next() & 31), z = next();
        u64 const w = (u64)next() << 32 | next();
        h[0] = mix(h[0], (u32)mul_add(&sum, (s32)x, (s32)z));
        wide = mul_sub(wide, y, z);
        h[1] = mix(mix(h[1], rotate(z, y)), rotate7(z));
        h[2] = mix(mix(mix(mix(h[2], swap(x)), swap16((u16)x)), reverse(z)), (u32)(swap64(w) >> 16));
        h[3] = mix(mix(mix(mix(h[3], (u32)smax((s32)x, (s32)z)), (u32)smin((s32)x, (s32)z)), umax(x, z)), (u32)clamp((s32)z >> 14));
        h[4] = mix(mix(mix(mix(mix(h[4], (u32)zeros(x)), (u32)ones(~y)), (u32)trailing(x)), (u32)zeros64(w >> (y & 63))), (u32)bits_set(z));
        h[5] = mix(mix(mix(mix(h[5], field(z)), insert(z, x)), (u32)byte((s32)z)), (u32)half((s32)z));
        h[6] = mix(mix(mix(h[6], (u32)choose(x & 1, (s32)y, (s32)z)), (u32)choose_less((s32)z, (s32)y, 5, (s32)x)), (u32)choose64(x & 7, w, y));
        h[7] = mix(mix(mix(h[7], (u32)(shift_left(w, x) >> 32)), (u32)shift_right(w, y)), (u32)shift_signed((s64)w, z));
        if (y) h[8] = mix(mix(h[8], (u32)divide((s32)z, (s32)y | 2)), (u32)rest((s32)z, (s32)y | 2));
        h[8] = mix(mix(h[8], divide_by_10(z)), (u32)rest_of_1000((s32)z));
        if (w >> 40) h[9] = mix(mix(h[9], (u32)(w / (y | 1))), (u32)((s64)w % (s64)((u64)z << 7 | 1)));
        h[10] = mix(mix(h[10], fields(&f, z)), (u32)jumps(z));
        h[11] = mix(h[11], (u32)loose(&l, z));
        s64 both, xors = shared((s32)z, (s32)x, (s32)y, (s32)w, &both);
        h[12] = mix(mix(mix(mix(h[12], (u32)both), (u32)(both >> 32)), (u32)xors), (u32)(xors >> 32));
        s64 const p[] = { products((s32)z, (s32)x, (s32)y, (s32)w), determinant((s32)z, (s32)x, (s32)y, (s32)w), (s64)unsigned_determinant(z >> 1, x, y >> 1, (u32)w), high((s32)z >> 2, (s32)x >> 2, (s32)y >> 2, (s32)w >> 2) };
        for (u32 j = 0; j < 4; ++j) h[12] = mix(mix(h[12], (u32)p[j]), (u32)(p[j] >> 32));
        h[13] = mix(mix(mix(h[13], clears(z)), clear_last(z)), clear_and_keep(z));
        h[14] = mix(mix(mix(h[14], puts_(z, (u32)w)), color8888(z, x, y, (u32)w)), color565(z));
        h[14] = mix(mix(mix(mix(h[14], color5650(z)), color4444(z)), red_blue(z)), halves(z, (u32)w));
        a[i & 15] = (s32)z; b[i & 15] = (s32)x;
        if (i > 15) h[15] = mix(h[15], sums(a, b, (s32)(i & 15)));
    }
    put64("dot", (u64)dot(a, b, 16));
    put64("madd", (u64)sum);
    put64("msub", wide);
    char const * const names[] = { "mult", "rotate", "swap", "minmax", "count", "bitfield", "select", "shift64", "div", "div64", "struct", "packed", "products", "clear", "insert", "sums" };
    for (u32 i = 0; i < 16; ++i) put(names[i], h[i]);
}
