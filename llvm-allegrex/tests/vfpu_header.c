// The common header, psp_vfpu.h: on the PC, the same in C.
#include "vfpu.h"

#ifdef __vfpu_enabled__
#include "../../psp-include/psp_vfpu.h"
#else
typedef v2 vfpu_v2;
typedef v4 vfpu_v3, vfpu_v4;
typedef m4 vfpu_m3, vfpu_m4;
static v4 set(float x, float y, float z, float w) { v4 r = { x, y, z, w }; return r; }
#define vfpu_set4 set
#define vfpu_load2(p) ((v2){ (p)[0], (p)[1] })
#define vfpu_load3(p) set((p)[0], (p)[1], (p)[2], 0)
#define vfpu_load4(p) set((p)[0], (p)[1], (p)[2], (p)[3])
static void vfpu_store2(float * p, v2 a) { FOR(i, 2) p[i] = a[i]; }
static void vfpu_store3(float * p, v4 a) { FOR(i, 3) p[i] = a[i]; }
static void vfpu_store4(float * p, v4 a) { FOR(i, 4) p[i] = a[i]; }
#define vfpu_dot2       DOT2
#define vfpu_dot3       DOT3
#define vfpu_dot4       DOT4
#define vfpu_sum4       SUM4
#define vfpu_cross      CROSS
#define vfpu_min4       MIN4
#define vfpu_max4       MAX4
#define vfpu_quaternion_mul QMUL
#define vfpu_mul4       MUL
#define vfpu_mul3       MUL3
#define vfpu_transpose4 TRANSPOSE
#define vfpu_transpose3 TRANSPOSE
#define vfpu_scale4     MSCALE
#define vfpu_transform4 TRANSFORM
#define vfpu_transform3 TRANSFORM3
static m4 vfpu_identity4(void) { m4 r; FOR(i, 16) r[i] = i % 5 == 0; return r; }
static m4 vfpu_columns4(v4 a, v4 b, v4 c, v4 d) { m4 r; FOR(i, 4) { r[i] = a[i]; r[4 + i] = b[i]; r[8 + i] = c[i]; r[12 + i] = d[i]; } return r; }
#define vfpu_column4(m, i) set((m)[(i) * 4], (m)[(i) * 4 + 1], (m)[(i) * 4 + 2], (m)[(i) * 4 + 3])
#define vfpu_row4(m, i)    set((m)[(i)], (m)[(i) + 4], (m)[(i) + 8], (m)[(i) + 12])
static v4 vfpu_min3(v4 a, v4 b) { v4 r = MIN4(a, b); r[3] = 0; return r; }
static v4 vfpu_max3(v4 a, v4 b) { v4 r = MAX4(a, b); r[3] = 0; return r; }
static m4 vfpu_set_column4(m4 m, v4 v, int i) { FOR(j, 4) m[i * 4 + j] = v[j]; return m; }
static m4 vfpu_set_row4(m4 m, v4 v, int i) { FOR(j, 4) m[i + j * 4] = v[j]; return m; }
typedef s32 vfpu_v2i __attribute__((vector_size(8)));
typedef s32 vfpu_v4i __attribute__((vector_size(16)));
static u32 to16(u32 c, int r, int g, int b, int a)
{
    u32 const red = (c & 255) >> (8 - r), green = (c >> 8 & 255) >> (8 - g), blue = (c >> 16 & 255) >> (8 - b), alpha = (c >> 24) >> (8 - a);
    return red | green << r | blue << (r + g) | alpha << (r + g + b);
}
static vfpu_v2i four(vfpu_v4i c, int r, int g, int b, int a)
{
    vfpu_v2i d;
    FOR(i, 2) d[i] = (s32)(to16((u32)c[2 * i], r, g, b, a) | to16((u32)c[2 * i + 1], r, g, b, a) << 16);
    return d;
}
#define vfpu_8888_to_5650(c) four(c, 5, 6, 5, 0)
#define vfpu_8888_to_5551(c) four(c, 5, 5, 5, 1)
#define vfpu_8888_to_4444(c) four(c, 4, 4, 4, 4)
static v4 vfpu_unpack_8888(u32 c) { v4 r; FOR(i, 4) r[i] = (float)(s32)((c >> (8 * i) & 255) * 0x01010101u >> 1) / 2147483648.0f; return r; }
static u32 vfpu_pack_8888(v4 c) { u32 r = 0; FOR(i, 4) r |= (c[i] <= 0 ? 0 : c[i] >= 1 ? 255 : (u32)(c[i] * 256.0f)) << (8 * i); return r; }
static v4 vfpu_transform_point(m4 m, v4 v) { v[3] = 1; return TRANSFORM(m, v); }
#endif

static float numbers[64];

NOINLINE void vectors(float const * p, float * out)
{
    vfpu_v4 a = vfpu_load4(p), b = vfpu_load4(p + 5);
    vfpu_v3 c = vfpu_load3(p + 9), d = vfpu_load3(p + 13);
    vfpu_v2 e = vfpu_load2(p + 17);
    vfpu_store4(out, vfpu_min4(a, b) - vfpu_max4(a, b) * 2.0f);
    vfpu_store3(out + 4, vfpu_cross(c, d));
    vfpu_store2(out + 7, e + e);
    vfpu_store4(out + 9, vfpu_quaternion_mul(a, b));
    out[13] = vfpu_dot2(e, e);
    out[14] = vfpu_dot3(c, d);
    out[15] = vfpu_dot4(a, b);
    out[16] = vfpu_sum4(a);
}

NOINLINE void more(float const * p, float * out)
{
    vfpu_m4 m = vfpu_columns4(vfpu_load4(p), vfpu_load4(p + 4), vfpu_load4(p + 8), vfpu_load4(p + 12));
    vfpu_v3 a = vfpu_load3(p + 16), b = vfpu_load3(p + 19);
    vfpu_store4(out, vfpu_transform_point(m, a));
    m = vfpu_set_row4(vfpu_set_column4(m, vfpu_load4(p + 22), 2), vfpu_load4(p + 26), 1);
    vfpu_store4(out + 4, vfpu_column4(m, 2));
    vfpu_store4(out + 8, vfpu_row4(m, 1));
    vfpu_store4(out + 12, vfpu_column4(m, 3));
    vfpu_store3(out + 16, vfpu_min3(a, b));
    vfpu_store3(out + 19, vfpu_max3(a, b));
}

NOINLINE void matrices(float const * p, float * out)
{
    vfpu_m4 m = vfpu_columns4(vfpu_load4(p), vfpu_load4(p + 4), vfpu_load4(p + 8), vfpu_load4(p + 12));
    vfpu_m4 n = vfpu_transpose4(m) + vfpu_identity4();
    vfpu_m4 r = vfpu_mul4(m, vfpu_scale4(n, 2.0f));
    vfpu_store4(out, vfpu_column4(r, 1));
    vfpu_store4(out + 4, vfpu_row4(r, 2));
    vfpu_store4(out + 8, vfpu_transform4(r, vfpu_load4(p + 16)));
    vfpu_store3(out + 12, vfpu_transform3(vfpu_mul3(m, vfpu_transpose3(n)), vfpu_load3(p + 3)));
}

static u32 pixels[16] __attribute__((aligned(16)));

NOINLINE void convert(u32 const * p, u32 * out)
{
    vfpu_v4i const c = *(vfpu_v4i const *)p;
    vfpu_v2i const r[] = { vfpu_8888_to_5650(c), vfpu_8888_to_5551(c), vfpu_8888_to_4444(c) };
    FOR(i, 6) out[i] = (u32)r[i / 2][i % 2];
}
NOINLINE u32 blend(u32 a, u32 b, float t) { vfpu_v4 x = vfpu_unpack_8888(a); return vfpu_pack_8888(x + (vfpu_unpack_8888(b) - x) * t); }

static void colors(void)
{
    // Every value of a byte comes back as it was.
    FOR(i, 256)
    {
        vfpu_v4 const c = vfpu_unpack_8888((u32)i * 0x01010101u ^ 0x00FF5AA5u);
        FOR(j, 4) putfloat("unpack", c[j]);
        u32 const back = vfpu_pack_8888(c);
        put("pack", back);
        if (back != ((u32)i * 0x01010101u ^ 0x00FF5AA5u)) text("not the same colour");
    }
    float const limits[] = { -1.0f, 0.0f, 0.5f, 1.0f, 2.0f, 1e20f, -1e20f, 0.25f };
    put("clamp", vfpu_pack_8888(vfpu_load4(limits)));
    put("clamp", vfpu_pack_8888(vfpu_load4(limits + 4)));
    FOR(j, 100)
    {
        u32 out[6];
        FOR(i, 16) pixels[i] = next();
        convert(pixels + j % 4 * 4, out);
        FOR(i, 6) put("convert", out[i]);
        put("blend", blend(pixels[0], pixels[1], 0.5f));
    }
}

void test(void)
{
    colors();
    FOR(j, 20)
    {
        float out[22];
        FOR(i, 64) numbers[i] = small();
        vectors(numbers + j % 4, out);
        FOR(i, 17) putfloat("vectors", out[i]);
        matrices(numbers + j % 4, out);
        FOR(i, 15) putfloat("matrices", out[i]);
        more(numbers + j % 4, out);
        FOR(i, 22) putfloat("more", out[i]);
    }

#ifdef __vfpu_enabled__
    // Those are not exact.
    vfpu_v3 unit = vfpu_normalize3(vfpu_set3(3.0f, 4.0f, 12.0f));
    float const length = vfpu_dot3(unit, unit), root = vfpu_sqrt(vfpu_rcp(vfpu_exp2(vfpu_log2(0.25f)))), half = vfpu_sin(1.0f / 3.0f);
    float const long3 = vfpu_length3(vfpu_set3(3.0f, 4.0f, 12.0f)), long4 = vfpu_length4(vfpu_set4(1.0f, 1.0f, 1.0f, 1.0f));
    if (long3 < 12.999f || long3 > 13.001f || long4 < 1.9999f || long4 > 2.0001f) text("not close");
    if (length < 0.9999f || length > 1.0001f || root < 1.9999f || root > 2.0001f || half < 0.4999f || half > 0.5001f) text("not close");
#endif
}
