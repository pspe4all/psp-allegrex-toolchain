/* address.c: finds the accesses to wrong addresses, for the options of address.opt.
 *
 * Copyright (c) 2026, the authors of pspe4all.
 *
 * Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
 * following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following
 *    disclaimer in the documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
 * INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <string.h>
#include "internal.h"

/* One byte of shadow tells about 8 bytes of memory: 0, all may be used; 1 to 7, only the first ones; above 127, none.
   The shadow of the 24 MB of a program takes 3 MB at a fixed place, below the stack of the main thread, since GCC writes
   itself the bytes about the stack. SHADOW is also in address.opt. */
enum { LOW = 0x08800000, HIGH = 0x0a000000, SHADOW = 0x08700000, FIRST = SHADOW + (LOW >> 3), SIZE = (HIGH - LOW) >> 3 };
enum { STACK_LEFT = 0xf1, STACK_MIDDLE = 0xf2, STACK_RIGHT = 0xf3, STACK_SCOPE = 0xf8, GLOBAL = 0xf9, HEAP = 0xfa, HEAP_END = 0xfb, ALLOCA = 0xca, ALLOCA_END = 0xcb, FREED = 0xfd };
enum { MAGIC = 0x61736e21, REPORTS = 50, KEPT = 256 * 1024, WAITING = 1024 };

void *__real_malloc(size_t); void __real_free(void *); void *__real_memalign(size_t, size_t); size_t __real_malloc_usable_size(void *);
void *__real_memcpy(void *, const void *, size_t); void *__real_memmove(void *, const void *, size_t); void *__real_memset(void *, int, size_t);
char *__real_strcpy(char *, const char *); char *__real_strcat(char *, const char *); char *__real_strncpy(char *, const char *, size_t); size_t __real_strlen(const char *);

static int state;                               /* 1: the shadow is there, -1: no room for it */
static unsigned told[REPORTS], reports;

static unsigned char *shadow(unsigned a) { return (unsigned char *)(SHADOW + (a >> 3)); }
static unsigned plain(unsigned a) { return a & 0x1fffffff; }    /* without the bits of the cache */

static __attribute__((constructor(101))) void start(void)
{
    if (state) return;
    SceUID id = sceKernelAllocPartitionMemory(2, "address", PSP_SMEM_Addr, SIZE, (void *)FIRST);
    if (id < 0 || (unsigned)sceKernelGetBlockHeadAddr(id) != FIRST) {
        state = -1; psp_say("address: no room for the 3 MB at 0x", 'x', FIRST, ", nothing is checked; PSP_HEAP_SIZE_KB may be too large\n", NULL); return;
    }
    __real_memset((void *)FIRST, 0, SIZE); state = 1;
}
static void mark(unsigned a, unsigned size, int value)
{
    a = plain(a); if (state != 1 || a < LOW || a + size > HIGH) return;
    __real_memset(shadow(a), value, size >> 3);
}
/* Up to size may be used, then nothing up to all, a multiple of 8. */
static void allow(unsigned a, unsigned size, unsigned all, int after)
{
    a = plain(a); if (state != 1 || a < LOW || a + all > HIGH) return;
    mark(a, size & ~7u, 0); if (size & 7) *shadow(a + (size & ~7u)) = size & 7;
    unsigned used = (size + 7) & ~7u; if (all > used) mark(a + used, all - used, after);
}

static const char *kind(unsigned a)
{
    int s = *shadow(a); if (s < 8 && a + 8 < HIGH) s = shadow(a)[1];
    switch (s) {
    case STACK_LEFT: case STACK_MIDDLE: case STACK_RIGHT: case ALLOCA: case ALLOCA_END: return "outside a variable of the stack";
    case STACK_SCOPE: return "in a variable of the stack that no longer exists";
    case GLOBAL: return "outside a global variable";
    case HEAP: case HEAP_END: return "outside a block of malloc";
    case FREED: return "in a block already freed";
    }
    return "at a forbidden place";
}
static void report(unsigned a, unsigned size, const char *what, unsigned pc)
{
    int old = sceKernelCpuSuspendIntr(); unsigned i = 0;
    while (i < reports && told[i] != pc) i++;
    int new = i == reports && reports < REPORTS; if (new) told[reports++] = pc;
    sceKernelCpuResumeIntr(old);
    if (!new) return;
    psp_instrument_errors++;
    psp_say("address: ", what, " of ", 'd', size, " bytes at 0x", 'x', a, ", ", a < LOW || a >= HIGH ? "not in the memory" : kind(plain(a)), ", from 0x", 'x', pc, "\n", NULL);
}
/* The first forbidden byte, or 0. */
static unsigned wrong(unsigned a, unsigned size)
{
    unsigned end = a + size;
    for (; a < end; a = (a | 7) + 1) {
        int s = *(signed char *)shadow(a); if (!s) continue;
        unsigned last = (a | 7) < end ? a | 7 : end - 1;
        if (s < 0 || (int)(last & 7) >= s) return s > 0 && (int)(a & 7) < s ? (a & ~7u) + s : a;
    }
    return 0;
}
static inline __attribute__((always_inline)) void check(unsigned address, unsigned size, const char *what, unsigned pc)
{
    if (state != 1 || !size) return;
    unsigned a = plain(address);
    if (a < LOW || a + size > HIGH) {           /* the video memory, the scratchpad and the registers of the kernel are right */
        if (address < 0x10000) report(address, size, what, pc);
        return;
    }
    if (size <= 8 && !*shadow(a) && !*shadow(a + size - 1)) return;
    unsigned bad = wrong(a, size); if (bad) report(bad, size, what, pc);
}
#define PC (unsigned)__builtin_return_address(0)
#define ACCESS(n) \
    void __asan_load##n##_noabort(unsigned a) { check(a, n, "read", PC); } \
    void __asan_store##n##_noabort(unsigned a) { check(a, n, "write", PC); }
ACCESS(1) ACCESS(2) ACCESS(4) ACCESS(8) ACCESS(16)
void __asan_loadN_noabort(unsigned a, unsigned size) { check(a, size, "read", PC); }
void __asan_storeN_noabort(unsigned a, unsigned size) { check(a, size, "write", PC); }

/* ---- the stack ---- */
void __asan_poison_stack_memory(unsigned a, unsigned size) { mark(a, (size + 7) & ~7u, STACK_SCOPE); }
void __asan_unpoison_stack_memory(unsigned a, unsigned size) { allow(a, size, size, 0); }
void __asan_alloca_poison(unsigned a, unsigned size)
{
    unsigned end = (a + size + 31) & ~31u;
    mark(a - 32, 32, ALLOCA); allow(a, size, end - a, ALLOCA_END); mark(end, 32, ALLOCA_END);
}
void __asan_allocas_unpoison(unsigned top, unsigned bottom) { if (top && top < bottom) mark(top, bottom - top, 0); }
void __asan_handle_no_return(void)
{
    SceKernelThreadInfo info; info.size = sizeof info; unsigned sp = (unsigned)__builtin_frame_address(0) & ~7u;
    if (sceKernelReferThreadStatus(sceKernelGetThreadId(), &info) < 0) return;
    unsigned end = (unsigned)info.stack + info.stackSize; if (sp < end) mark(sp, (end - sp) & ~7u, 0);
}

/* ---- the global variables ---- */
struct global { unsigned address, size, all; const char *name, *module; unsigned dynamic; void *place; unsigned odr; };
void __asan_register_globals(struct global *g, unsigned n) { start(); for (; n--; g++) allow(g->address, g->size, g->all, GLOBAL); }
void __asan_unregister_globals(struct global *g, unsigned n) { for (; n--; g++) mark(g->address, g->all, 0); }
void __asan_before_dynamic_init(const char *module) { (void)module; }
void __asan_after_dynamic_init(void) {}
void __asan_init(void) { start(); }
void __asan_version_mismatch_check_v8(void) {}

/* ---- the heap ----  16 bytes or more before each block, with this just before it, and 16 or more after. */
struct block { void *start; unsigned size, all, magic; };
static void *waiting[WAITING]; static unsigned first, count, bytes;     /* blocks freed, kept some time to find their use */

static struct block *ours(void *p)
{
    unsigned a = plain((unsigned)p); if (state != 1 || a < LOW + 16 || a >= HIGH || a & 15) return 0;
    int s = shadow(a)[-1]; struct block *b = (struct block *)p - 1;
    return s == HEAP && b->magic == MAGIC ? b : 0;
}
static void *new(size_t size, size_t align)
{
    start(); if (align < 16) align = 16;
    if (size > HIGH - LOW) return 0;
    unsigned all = (size + 15 + 16) & ~15u; char *start = align == 16 ? __real_malloc(all + 32) : __real_memalign(align, all + align);
    if (!start) return 0;
    char *p = align == 16 ? (char *)(((unsigned)start + 31) & ~15u) : start + align; struct block *b = (struct block *)p - 1;
    b->start = start; b->size = size; b->all = all; b->magic = MAGIC;
    mark((unsigned)p - 16, 16, HEAP); allow((unsigned)p, size, all, HEAP_END); return p;
}
static void release(void *p) { struct block *b = (struct block *)p - 1; b->magic = 0; mark((unsigned)b, 16 + b->all, 0); __real_free(b->start); }

void *__wrap_malloc(size_t size) { return new(size, 16); }
void *__wrap_memalign(size_t align, size_t size) { return new(size, align); }
void *__wrap_calloc(size_t n, size_t size)
{
    size_t all; if (__builtin_mul_overflow(n, size, &all)) return 0;
    void *p = new(all, 16); return p ? __real_memset(p, 0, all) : 0;
}
static void drop(void *p, unsigned pc)
{
    if (!p) return;
    struct block *b = ours(p);
    if (!b) {                                   /* made by the C library itself, or wrong */
        if (state == 1 && plain((unsigned)p) >= LOW && plain((unsigned)p) < HIGH && *shadow(plain((unsigned)p)) > 127) { report((unsigned)p, 0, "free", pc); return; }
        __real_free(p); return;
    }
    if (*shadow(plain((unsigned)p)) == FREED) { report((unsigned)p, b->size, "free", pc); return; }
    mark((unsigned)p, b->all, FREED);
    void *old[8]; int n = 0, k = sceKernelCpuSuspendIntr();
    if (count < WAITING) { waiting[(first + count++) % WAITING] = p; bytes += b->all; p = 0; }
    while (count && n < 8 && (bytes > KEPT || count > WAITING - 8)) { old[n] = waiting[first]; bytes -= ((struct block *)old[n] - 1)->all; n++; first = (first + 1) % WAITING; count--; }
    sceKernelCpuResumeIntr(k);
    while (n) release(old[--n]);
    if (p) release(p);
}
void __wrap_free(void *p) { drop(p, PC); }
size_t __wrap_malloc_usable_size(void *p) { struct block *b = p ? ours(p) : 0; return b ? b->size : p ? __real_malloc_usable_size(p) : 0; }
void *__wrap_realloc(void *p, size_t size)
{
    if (!p) return new(size, 16);
    if (!size) { drop(p, PC); return 0; }
    unsigned old = __wrap_malloc_usable_size(p);
    if (ours(p) && *shadow(plain((unsigned)p)) == FREED) { report((unsigned)p, old, "realloc", PC); return 0; }
    void *q = new(size, 16); if (!q) return 0;
    __real_memcpy(q, p, old < size ? old : size); drop(p, PC); return q;
}

/* ---- the functions of the C library that a program gives its own addresses to ---- */
void *__wrap_memcpy(void *d, const void *s, size_t n) { check((unsigned)s, n, "read by memcpy", PC); check((unsigned)d, n, "write by memcpy", PC); return __real_memcpy(d, s, n); }
void *__wrap_memmove(void *d, const void *s, size_t n) { check((unsigned)s, n, "read by memmove", PC); check((unsigned)d, n, "write by memmove", PC); return __real_memmove(d, s, n); }
void *__wrap_memset(void *d, int c, size_t n) { check((unsigned)d, n, "write by memset", PC); return __real_memset(d, c, n); }
size_t __wrap_strlen(const char *s) { size_t n = __real_strlen(s); check((unsigned)s, n + 1, "read by strlen", PC); return n; }
char *__wrap_strcpy(char *d, const char *s) { size_t n = __real_strlen(s) + 1; check((unsigned)s, n, "read by strcpy", PC); check((unsigned)d, n, "write by strcpy", PC); return __real_strcpy(d, s); }
char *__wrap_strcat(char *d, const char *s) { size_t n = __real_strlen(s) + 1; check((unsigned)s, n, "read by strcat", PC); check((unsigned)d + __real_strlen(d), n, "write by strcat", PC); return __real_strcat(d, s); }
char *__wrap_strncpy(char *d, const char *s, size_t n) { check((unsigned)d, n, "write by strncpy", PC); return __real_strncpy(d, s, n); }
