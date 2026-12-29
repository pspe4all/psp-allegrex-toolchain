/* The time that each function takes, on the PSP: "psplink.py --profile" adds this file to a program, and profile.py shows
   the result on the PC.

   Clang calls __cyg_profile_func_enter and __cyg_profile_func_exit in each function. The results are kept for each pair of a
   caller and a function, and written to profile.out in the folder of the program when it ends, or to ms0:/ if that fails.
   psp_profile_write() writes them earlier.

   With profile_count.prx beside the program and a custom firmware, the counters of the processor give the cycles, the stalls
   and the cache misses; they are stopped while the measure works. Without it, the clock of the system gives microseconds.
   Both go on in a function that waits, or that another thread interrupts. */
#include <pspkernel.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>

#define QUIET __attribute__((no_instrument_function))

enum { THREADS = 16, DEPTH = 256, PAIRS = 4096, COUNTERS = 8 };  /* What does not fit is counted in "lost". */

/* Where they are in the block of the processor: cycles, stalls (internal, memory, FPU, VFPU, sleep), misses (I, D). */
static u8 const places[COUNTERS] = { 2, 3, 4, 5, 6, 7, 13, 14 };
#ifdef PROFILE_FAKE  /* For tests/profile.py: ordinary memory, that the program changes */
extern u32 volatile PROFILE_FAKE[];
static u32 volatile * const block = PROFILE_FAKE;
#else
static u32 volatile * const block = (u32 volatile *)0x5c400000;  /* The address of 0xbc400000 for a program */
#endif

/* Read by profile.py, as the header. below: how many calls were made under this one, at any depth */
typedef struct { void * caller, * function; u32 calls, unused; u64 total, below, self[COUNTERS]; } Pair;
typedef struct { Pair * pair; void * function; u32 stack, below; u64 start; } Frame;
typedef struct { u32 low, high; int depth, skipped; u64 time; u32 last[COUNTERS]; Frame frames[DEPTH]; } Thread;

static Thread threads[THREADS];
static Pair pairs[PAIRS];
static int thread_count, pair_count, off, counters;
static u32 lost;
static struct
{
    char magic[8];
    u32 cycles, anchor, pairs, lost, tries, unused;
    u64 inside[COUNTERS], around[COUNTERS];  /* What "tries" calls of an empty function cost, to it and to its caller */
} header = { .magic = "PSPPROF" };

QUIET static void read_counters(u32 * now)
{
    if (counters) for (int i = 0; i < COUNTERS; ++i) now[i] = block[places[i]];
    else now[0] = sceKernelGetSystemTimeLow();
}

/* The thread is known by its stack: to ask the system for its number at each call would take longer than most functions. */
QUIET static Thread * current(u32 stack)
{
    for (int i = 0; i < thread_count; ++i) if (stack - threads[i].low < threads[i].high - threads[i].low) return &threads[i];
    SceKernelThreadInfo info;
    memset(&info, 0, sizeof info);
    info.size = sizeof info;
    if (sceKernelReferThreadStatus(sceKernelGetThreadId(), &info) < 0) return 0;  /* In an interrupt */
    u32 low = (u32)info.stack, high = low + info.stackSize;
    if (stack - low >= high - low) return 0;
    int state = sceKernelCpuSuspendIntr();
    Thread * t = 0;
    /* The stacks of dead threads that this one covers, in part or in full, are free. */
    for (int i = 0; i < thread_count; ++i)
        if (threads[i].low < high && low < threads[i].high) { threads[i].low = threads[i].high = 0; t = &threads[i]; }
    if (!t && thread_count < THREADS) t = &threads[thread_count++];
    if (t) { t->depth = t->skipped = 0; t->time = 0; t->high = high; t->low = low; }
    sceKernelCpuResumeIntr(state);
    return t;
}

QUIET static Pair * find(void * caller, void * function)
{
    u32 i = ((u32)function >> 2) * 0x9E3779B1u ^ ((u32)caller >> 2) * 0x85EBCA6Bu;
    int state = sceKernelCpuSuspendIntr();
    Pair * p;
    for (i ^= i >> 15; ; ++i)
    {
        p = &pairs[i % PAIRS];
        if (p->function == function && p->caller == caller) break;
        if (p->function) continue;
        if (pair_count >= PAIRS * 3 / 4) { p = 0; break; }
        ++pair_count;
        p->caller = caller;
        p->function = function;
        break;
    }
    if (p) ++p->calls; else ++lost;
    sceKernelCpuResumeIntr(state);
    return p;
}

/* What passed since the last event of this thread is for the function where it was. */
QUIET static void pass(Thread * t, u32 const * now)
{
    if (!t->depth) return;
    Pair * p = t->frames[t->depth - 1].pair;
    t->time += now[0] - t->last[0];
    int state = sceKernelCpuSuspendIntr();
    for (int i = 0; p && i < (counters ? COUNTERS : 1); ++i) p->self[i] += now[i] - t->last[i];
    sceKernelCpuResumeIntr(state);
}

QUIET static void leave(Thread * t)
{
    Frame * f = &t->frames[--t->depth];
    if (t->depth) f[-1].below += f->below + 1;
    int i = t->depth;
    while (i && t->frames[i - 1].function != f->function) --i;
    if (i || !f->pair) return;  /* In a recursion, only the first call counts for the total. */
    int state = sceKernelCpuSuspendIntr();
    f->pair->total += t->time - f->start;
    f->pair->below += f->below;
    sceKernelCpuResumeIntr(state);
}

QUIET static void event(void * function, u32 stack, int enter)
{
    u32 now[COUNTERS];
    if (off) return;
    if (counters) { block[0] = 0; __asm__ volatile("sync"); }
    read_counters(now);
    Thread * t = current(stack);
    if (t)
    {
        pass(t, now);
        /* longjmp, an exception or the end of a thread leave functions that never said so: their stack is under this one. */
        while (t->depth && t->frames[t->depth - 1].stack < stack) { t->skipped = 0; leave(t); }
        if (enter && t->depth == DEPTH) { ++t->skipped; ++lost; }
        else if (enter)
        {
            Frame * f = &t->frames[t->depth];
            *f = (Frame){ find(t->depth ? f[-1].function : 0, function), function, stack, 0, t->time };
            ++t->depth;
        }
        else if (t->skipped) --t->skipped;
        else if (t->depth && t->frames[t->depth - 1].function == function) leave(t);
        if (counters) memcpy(t->last, now, sizeof now); else read_counters(t->last);
    }
    if (counters) block[0] = 1;
}

/* The stack of the function itself: the frame of the hook is just under it, whether it enters or leaves. */
QUIET void __cyg_profile_func_enter(void * function, void * from) { (void)from; event(function, (u32)__builtin_frame_address(0), 1); }
QUIET void __cyg_profile_func_exit(void * function, void * from) { (void)from; event(function, (u32)__builtin_frame_address(0), 0); }

QUIET static void inside(void) {}
QUIET static void around(void) {}

QUIET static void open_counters(void)
{
#ifdef PROFILE_FAKE
    counters = 1;
    return;
#endif
    if (sceIoDevctl("kemulator:", 3, 0, 0, 0, 0) == 0) return;  /* An emulator says so: it has no such counters */
    char path[256];
    int works = 0, status = 0;
    int * argument = &works;
    if (!getcwd(path, sizeof path - 20)) return;
    if (path[strlen(path) - 1] != '/') strcat(path, "/");
    strcat(path, "profile_count.prx");
    int module = sceKernelLoadModule(path, 0, 0);
    if (module < 0 || sceKernelStartModule(module, sizeof argument, &argument, &status, 0) < 0) return;
    counters = *(int volatile *)&works;
}

QUIET __attribute__((constructor(101))) static void start(void)
{
    enum { TRIES = 1000 };
    open_counters();
    __cyg_profile_func_enter((void *)around, 0);
    for (int i = 0; i < TRIES; ++i) { __cyg_profile_func_enter((void *)inside, 0); __cyg_profile_func_exit((void *)inside, 0); }
    __cyg_profile_func_exit((void *)around, 0);
    if (counters) block[0] = 0;
    header.tries = TRIES;
    memcpy(header.inside, find((void *)around, (void *)inside)->self, sizeof header.inside);
    memcpy(header.around, find(0, (void *)around)->self, sizeof header.around);
    memset(pairs, 0, sizeof pairs);
    memset(threads, 0, sizeof threads);
    thread_count = pair_count = 0;
    lost = 0;
    if (counters) block[0] = 1;
}

QUIET int psp_profile_write(void)
{
    if (off) return 0;
    off = 1;
    /* The functions that still run, as main does after exit(): their time until now. */
    u32 now[COUNTERS];
    if (counters) { block[0] = 0; __asm__ volatile("sync"); }
    read_counters(now);
    for (int i = 0; i < thread_count; ++i) { pass(&threads[i], now); while (threads[i].depth) leave(&threads[i]); }
    header.cycles = counters;
    header.anchor = (u32)psp_profile_write;
    header.pairs = pair_count;
    header.lost = lost;
    int file = open("profile.out", O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (file < 0) file = open("ms0:/profile.out", O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (file < 0) return -1;
    int bad = write(file, &header, sizeof header) != sizeof header;
    for (int i = 0; i < PAIRS; ++i) if (pairs[i].function) bad |= write(file, &pairs[i], sizeof(Pair)) != sizeof(Pair);
    return close(file) | -bad;
}

QUIET int psp_profile_has_counters(void) { return counters; }

/* The two ways to end a program. The linker gives us the second one, with --wrap. */
QUIET __attribute__((destructor(101))) static void at_end(void) { psp_profile_write(); }

void __real_sceKernelExitGame(void);
QUIET void __wrap_sceKernelExitGame(void) { psp_profile_write(); __real_sceKernelExitGame(); }
