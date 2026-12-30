// For tests/threads.sh: thread_local with a constructor, in a function and in a template, and vectors of the VFPU.
#include <pspkernel.h>
#include <stdio.h>
PSP_MODULE_INFO("cxx", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU);

typedef float V4 __attribute__((vector_size(16)));
static volatile int made;
struct Made { int thread; Made() : thread(sceKernelGetThreadId()) { ++made; } };
static thread_local Made object;
static thread_local V4 sum = { 1, 2, 3, 4 };
template <int N> struct Count { static thread_local int n; };
template <int N> thread_local int Count<N>::n = N;
static int next() { static thread_local int n = sceKernelGetThreadId(); return ++n; }

static int failed, passed;
static void check(bool good) { int s = sceKernelCpuSuspendIntr(); if (good) ++passed; else ++failed; sceKernelCpuResumeIntr(s); }

static int thread(SceSize, void * data)
{
    int me = *(int *)data, id = sceKernelGetThreadId();
    float f = me;
    bool good = object.thread == id && Count<5>::n == 5 && Count<6>::n == 6 && next() == id + 1;
    check(good && !((unsigned)&sum & 15));
    for (int i = 1; i <= 20; ++i)
    {
        sum += V4{ f, f, f, f }; Count<5>::n += me;
        sceKernelDelayThread(300 + 100 * me);  // The others run.
        good = good && sum[0] == 1 + f * i && sum[3] == 4 + f * i && Count<5>::n == 5 + me * i && Count<6>::n == 6 && next() == id + 1 + i;
    }
    check(good);
    return 0;
}

int main()
{
    SceUID ids[6];
    for (int i = 0; i < 6; ++i)
    {
        int me = i + 1;
        ids[i] = sceKernelCreateThread("cxx", thread, 0x20, 0x4000, PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU, nullptr);
        sceKernelStartThread(ids[i], sizeof me, &me);
    }
    for (int id : ids) sceKernelWaitThreadEnd(id, nullptr);
    check(made == 6);
    check(object.thread == sceKernelGetThreadId() && made == 7);
    char line[60];
    int n = snprintf(line, sizeof line, "%d passed, %d failed\n", passed, failed);
    sceIoDevctl("kemulator:", 2, line, n, nullptr, 0);
    sceKernelExitGame();
}
