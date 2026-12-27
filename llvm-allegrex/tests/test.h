// What the tests use. Each one runs on the PC and on the PSP and must print the same lines.
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned char      u8;
typedef signed char        s8;
typedef unsigned short     u16;
typedef short              s16;
typedef unsigned           u32;
typedef int                s32;
typedef unsigned long long u64;
typedef long long          s64;

#define NOINLINE __attribute__((noinline))

void put(char const * name, u32 value);
void put64(char const * name, u64 value);
void putfloat(char const * name, float value); // its bits; any NaN is the same
void putdouble(char const * name, double value);
void format(char const * text, ...);           // %d %u %x %s %c %f (a double) %lld, without anything else
void text(char const * line);

u32  next(void); // random, the same everywhere
void test(void);

#ifdef __cplusplus
}
#endif

static inline u32   bits(float f)   { u32 v; __builtin_memcpy(&v, &f, 4); return v; }
static inline float number(u32 v)   { float f; __builtin_memcpy(&f, &v, 4); return f; }
static inline u32   mix(u32 h, u32 v) { return (h ^ v) * 0x01000193u + (h >> 15); }
// Not too large nor too small: no denormal comes from a few operations
static inline float random_float(void) { u32 r = next(); return number((r & 0x807FFFFF) | (117 + (r >> 23) % 20) << 23); }
