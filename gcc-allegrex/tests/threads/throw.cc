// For tests/threads.sh: C++ exceptions, static variables of functions and destructors of thread_local, in several threads that are
// made to run at the wrong moments.
#include <pspkernel.h>
#include <stdio.h>
#include <stdlib.h>
PSP_MODULE_INFO("throw", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU);
namespace std { int uncaught_exceptions() noexcept; }

enum { THREADS = 6, TURNS = 10 };
static int failed, passed, ended;
static bool volatile slow_malloc = true;
static void check(bool good) { int s = sceKernelCpuSuspendIntr(); if (good) ++passed; else ++failed; sceKernelCpuResumeIntr(s); }
static void others() { sceKernelDelayThread(300); }

// The first exception sorts the tables, with memory from malloc: the other threads run at that moment.
extern "C" void * __real_malloc(size_t);
extern "C" void * __wrap_malloc(size_t n) { if (slow_malloc) others(); return __real_malloc(n); }

struct Error { int thread, turn; };
struct Count { int & n; int seen; Count(int & n) : n(n) {} ~Count() { n += std::uncaught_exceptions(); } };

static __attribute__((noinline)) void again(int me, int turn)
{
    try { others(); throw Error{ me, turn }; }
    catch (Error & e) { others(); if (e.thread != me || e.turn != turn) check(false); e.turn += 100; others(); throw; }
}

struct Slow { int n; Slow() { static int made; others(); others(); n = ++made; } };
static int once() { static Slow slow; return slow.n; }

struct Last
{
    int thread = sceKernelGetThreadId();
    ~Last()
    {
        ++ended;
        check(thread == sceKernelGetThreadId() && ended == 1);
        char line[60];
        int n = snprintf(line, sizeof line, "%d passed, %d failed\n", passed, failed);
        sceIoDevctl("kemulator:", 2, line, n, nullptr, 0);
        sceKernelExitGame();
    }
};
static thread_local Last last;

static int thread(SceSize, void * data)
{
    int me = *(int *)data;
    check(last.thread == sceKernelGetThreadId());
    try { check(once() == 1); } catch (...) { check(false); }
    for (int i = 0; i < TURNS; ++i)
    {
        int unwinding = 0, inner = 0;
        try
        {
            Count c(unwinding);
            again(me, i);
        }
        catch (Error & e)
        {
            others();
            try { throw me * 1000 + i; } catch (int n) { others(); inner = n; }
            others();
            check(e.thread == me && e.turn == i + 100 && inner == me * 1000 + i && unwinding == 1 && std::uncaught_exceptions() == 0);
        }
    }
    slow_malloc = false;
    return 0;
}

int main()
{
    SceUID ids[THREADS];
    check(last.thread == sceKernelGetThreadId());
    for (int i = 0; i < THREADS; ++i)
    {
        int me = i + 1;
        ids[i] = sceKernelCreateThread("throw", thread, 0x20, 0x8000, PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU, nullptr);
        sceKernelStartThread(ids[i], sizeof me, &me);
    }
    for (int id : ids) { sceKernelWaitThreadEnd(id, nullptr); sceKernelDeleteThread(id); }
    exit(0);  // calls ~Last for this thread only: 1 + 6 * (2 + 10) + 1
}
