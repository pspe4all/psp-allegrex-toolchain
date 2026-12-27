// What must survive a call: M400 to M700, also when setjmp returns twice, and assembly with registers of the VFPU
#include "vfpu.h"

typedef u32 Jump[24];

#ifdef __vfpu_enabled__
__attribute__((returns_twice)) s32 jump_set(Jump j); // Only the registers of the processor and of the FPU, in start.S
__attribute__((noreturn)) void jump_to(Jump j, s32 value);

// Writes all the registers that a function may change, and checks later those that it may not.
NOINLINE void trash(void)
{
    __asm__ volatile("vmone.q M000\n\tvmone.q M100\n\tvmone.q M200\n\tvmone.q M300" ::: "M000", "M100", "M200", "M300");
}
NOINLINE void trash_all(void)
{
    __asm__ volatile("vmone.q M400\n\tvmone.q M500\n\tvmone.q M600\n\tvmone.q M700" ::: "M400", "M500", "M600", "M700");
    trash();
}
NOINLINE void trash_some(void) { __asm__ volatile("vone.q C420\n\tvone.s S733\n\tvone.p R601" ::: "C420", "S733", "S601", "S611"); trash(); }
static inline v4 assembly(v4 a, v4 b)
{
    v4 r;
    __asm__("vadd.q %0, %1, %2\n\tvadd.q %0, %0, %1" : "=&C"(r) : "C"(a), "C"(b));
    return r;
}
static inline float assembly1(float a, m4 m)
{
    float r;
    __asm__("vfad.q %0, %2\n\tvadd.s %0, %0, %1" : "=&C"(r) : "C"(a), "C"((v4){ m[0], m[1], m[2], m[3] }));
    return r;
}
static inline v2 fixed(v2 a)
{
    register v2 x __asm__("C200") = a;
    __asm__("vadd.p C200, C200, C200" : "+C"(x));
    return x;
}
// The assembler makes several instructions of these, because of the errata of the VFPU.
static inline v4 divided(v4 a, v4 b)
{
    v4 r;
    __asm__("vdiv.q %0, %1, %2" : "=&C"(r) : "C"(a), "C"(b));
    return r;
}
NOINLINE void moved(float * to, float const * from)
{
    v4 x;
    __asm__ volatile("ulv.q %0, 0(%1)\n\tusv.q %0, 4(%2)" : "=&C"(x) : "r"(from), "r"(to) : "memory");
}
#else
NOINLINE void trash(void) { __asm__ volatile(""); }
NOINLINE void trash_all(void) { __asm__ volatile(""); }
NOINLINE void trash_some(void) { __asm__ volatile(""); }
static inline v4 assembly(v4 a, v4 b) { return a + b + a; }
static inline float assembly1(float a, m4 m) { return a + m[0] + m[1] + m[2] + m[3]; }
static inline v2 fixed(v2 a) { return a + a; }
static inline v4 divided(v4 a, v4 b) { return a / b; }
NOINLINE void moved(float * to, float const * from) { FOR(i, 4) to[i + 1] = from[i]; }
#endif

NOINLINE u32 kept(m4 a, m4 b, v4 c, v2 d, v4 e, float f)
{
    trash_all();
    m4 const p = MUL(a, b);
    trash_some();
    v4 const q = c * f + e;
    trash();
    trash_all();
    u32 h = mixm(mix4(mix2(mixf(0, f), d), q), p);
    trash_all();
    return mix4(mixm(h, a - b), c - e);
}

#ifdef __vfpu_enabled__
static Jump place;
NOINLINE void deep(s32 n, v4 x)
{
    // This function writes to preserved registers, that jump_to does not restore.
    v4 a = x, b = x + x;
    trash_all();
    if (n == 0) jump_to(place, 5);
    deep(n - 1, a + b);
    trash();
    static v4 volatile last;
    last = a - b;
}
#endif

NOINLINE u32 twice(v4 a, m4 m)
{
#ifdef __vfpu_enabled__
    v4 const sum = a + a;
    s32 const got = jump_set(place);
    if (got == 0) deep(3, a);
    return mixm(mix4(mix4((u32)got, sum), a), m);
#else
    return mixm(mix4(mix4(5, a + a), a), m);
#endif
}

// The caller has values in preserved registers while a function under it jumps.
NOINLINE u32 around(v4 a, v4 b, v4 c, m4 m)
{
    v4 const d = a * b, e = b - c;
    m4 const t = TRANSPOSE(m);
    u32 const h = twice(a, m);
    return mixm(mix4(mix4(mix4(h, d), e), c), t);
}

void test(void)
{
    u32 h[4] = { 0 };
    FOR(i, 20)
    {
        m4 const a = smallm(), b = smallm();
        v4 const c = small4(), d = small4(), e = small4();
        v2 const f = small2();
        float const x = small();
        h[0] = mix(h[0], kept(a, b, c, f, d, x));
        h[1] = mix(h[1], around(c, d, e, a));
        h[2] = mix2(mixf(mix4(h[2], assembly(c, d)), assembly1(x, a)), fixed(f));
    }
    FOR(i, 4)
    {
        float from[8], to[9] = { 0 };
        FOR(j, 8) from[j] = small();
        moved(to + i, from + i);
        FOR(j, 9) h[3] = mixf(h[3], to[j]);
        h[3] = mix4(h[3], divided(small4(), (v4){ 2.0f, 4.0f, 0.5f, i + 1.0f }));
    }
    put("errata", h[3]);
    put("kept", h[0]);
    put("setjmp", h[1]);
    put("assembly", h[2]);
}
