#include "../test.h"

int  sceIoDevctl(char const * device, int command, void * in, int in_size, void * out, int out_size);
void sceKernelExitGame(void);

void write_text(char const * text, u32 size) { sceIoDevctl("kemulator:", 2, (void *)text, (int)size, 0, 0); }

extern void (* const __init_array_start[])(void), (* const __init_array_end[])(void);

void start(void)
{
    for (void (* const * f)(void) = __init_array_start; f != __init_array_end; ++f) (*f)();
    test();
    text("end");
    for (;;) sceKernelExitGame();
}

// What the compiler calls by itself
void * memcpy(void * to, void const * from, __SIZE_TYPE__ n)
{
    char * t = to;
    char const * f = from;
    while (n--) { *t++ = *f++; __asm__ volatile(""); }
    return to;
}
void * memmove(void * to, void const * from, __SIZE_TYPE__ n)
{
    char * t = to;
    char const * f = from;
    if (t <= f) return memcpy(to, from, n);
    while (n--) { t[n] = f[n]; __asm__ volatile(""); }
    return to;
}
void * memset(void * to, int c, __SIZE_TYPE__ n)
{
    char * t = to;
    while (n--) { *t++ = (char)c; __asm__ volatile(""); }
    return to;
}
int memcmp(void const * a, void const * b, __SIZE_TYPE__ n)
{
    u8 const * x = a, * y = b;
    for (; n--; ++x, ++y) { if (*x != *y) return *x - *y; __asm__ volatile(""); }
    return 0;
}
void __cxa_pure_virtual(void) { text("pure virtual"); sceKernelExitGame(); }
int  __cxa_atexit(void (* f)(void *), void * p, void * d) { (void)f; (void)p; (void)d; return 0; }
void * __dso_handle;
void _ZdlPvj(void * p, u32 size) { (void)p; (void)size; } // operator delete: nothing is ever new
