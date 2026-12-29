// What tests/tls.py runs: the variables of each thread, in threads of the system and of pthread, at the same time.
#include <pspkernel.h>
#include <malloc.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>

PSP_MODULE_INFO("tls", 0, 1, 0);

typedef struct { char text[20]; long long number; } Big;

__thread int three = 3;
static _Thread_local int zero;
static __thread _Alignas(64) char aligned[100];
static __thread Big big = { "first", 1LL << 40 };
static __thread int * own = NULL;

static int failed, passed;
static void * places[8];

static void say(char const * text) { sceIoDevctl("kemulator:", 2, (void *)text, strlen(text), NULL, 0); }

static void check(int good, char const * what)
{
    int state = sceKernelCpuSuspendIntr();
    if (good) ++passed; else ++failed;
    sceKernelCpuResumeIntr(state);
    if (!good) { char text[100]; snprintf(text, sizeof text, "[FAIL] %s\n", what); say(text); }
}

static void use(int me)
{
    check(three == 3 && zero == 0 && !own, "first values");
    check(!strcmp(big.text, "first") && big.number == 1LL << 40 && !((unsigned)aligned & 63) && !aligned[0] && !aligned[99], "large and aligned");
    places[me] = own = &three;
    for (int i = 0; i < 20; ++i)
    {
        three += me; --zero; aligned[99] = me; big.number += me;
        sceKernelDelayThread(500 + 100 * me);  // The others run.
        if (own != &three || three != 3 + me * (i + 1) || zero != -i - 1 || aligned[99] != me || big.number != (1LL << 40) + me * (i + 1))
        {
            check(0, "changed by another thread");
            return;
        }
    }
    check(1, "");
}

static int system_thread(SceSize size, void * data) { use(*(int *)data); return 0; }
static void * posix_thread(void * data) { use((int)data); return NULL; }
static int short_thread(SceSize size, void * data) { ++three; check(three == 4 && !aligned[5], "a short thread"); aligned[5] = 1; return 0; }

int main(void)
{
    SceUID ids[4];
    pthread_t posix[3];
    for (int i = 0; i < 4; ++i)
    {
        int me = i + 1;
        ids[i] = sceKernelCreateThread("system", system_thread, 0x20, 0x4000, 0, NULL);
        sceKernelStartThread(ids[i], sizeof me, &me);
    }
    for (int i = 0; i < 3; ++i) check(!pthread_create(&posix[i], NULL, posix_thread, (void *)(i + 5)), "pthread_create");
    use(0);
    for (int i = 0; i < 4; ++i) { sceKernelWaitThreadEnd(ids[i], NULL); sceKernelDeleteThread(ids[i]); }
    for (int i = 0; i < 3; ++i) pthread_join(posix[i], NULL);
    for (int i = 0; i < 8; ++i) for (int j = 0; j < i; ++j) if (places[i] == places[j]) check(0, "the same place");

    int before = 0;
    for (int i = 0; i < 300; ++i)
    {
        ids[0] = sceKernelCreateThread("short", short_thread, 0x20, 0x2000, 0, NULL);
        sceKernelStartThread(ids[0], 0, NULL);
        sceKernelWaitThreadEnd(ids[0], NULL);
        sceKernelDeleteThread(ids[0]);
        if (i == 10) before = mallinfo().uordblks;
    }
    int more = mallinfo().uordblks - before;
    check(more < 1000, "the memory of dead threads");
    char text[100];
    snprintf(text, sizeof text, "%d passed, %d failed, %d bytes more\n", passed, failed, more);
    say(text);
    sceKernelExitGame();
}
