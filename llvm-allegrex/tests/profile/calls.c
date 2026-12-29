// What tests/profile.py runs, compiled with "psplink.py --profile": it knows how many calls each function gets.
#include <pspkernel.h>
#include <setjmp.h>
#include <stdio.h>

PSP_MODULE_INFO("profile", 0, 1, 0);

#define KEPT __attribute__((noinline))

static volatile int sink;
static jmp_buf place;

#ifdef PROFILE_FAKE
unsigned volatile PROFILE_FAKE[20];  // As the counters of the processor, that profile.c stops while it works
__attribute__((no_instrument_function)) static void spend(int place, int n) { if (PROFILE_FAKE[0]) PROFILE_FAKE[place] += n; }
KEPT void waits(int ms) { spend(2, ms * 1000); spend(4, ms * 400); spend(14, ms); }
#else
KEPT void waits(int ms) { unsigned start = sceKernelGetSystemTimeLow(); while (sceKernelGetSystemTimeLow() - start < ms * 1000u) {} }
#endif
KEPT void leaf(void) { ++sink; }
KEPT void parent(void) { waits(20); for (int i = 0; i < 1000; ++i) leaf(); }
__attribute__((optnone)) KEPT int fibonacci(int n) { return n < 2 ? n : fibonacci(n - 1) + fibonacci(n - 2); }
KEPT void deep(int n) { if (n) deep(n - 1); ++sink; }
KEPT void jumps(void) { waits(2); longjmp(place, 1); }
KEPT void between(void) { jumps(); ++sink; }
KEPT void lands(void) { if (!setjmp(place)) between(); leaf(); }
KEPT int other(SceSize size, void * data) { for (int i = 0; i < 100; ++i) leaf(); waits(5); return 0; }

int main(void)
{
    for (int i = 0; i < 3; ++i) parent();
    printf("%d\n", fibonacci(15));
    deep(300);  // More than the 256 that profile.c follows
    for (int i = 0; i < 10; ++i) lands();
    for (int i = 0; i < 20; ++i)  // more threads than profile.c follows at once
    {
        int id = sceKernelCreateThread("other", other, 0x11, 0x2000, 0, NULL);
        sceKernelStartThread(id, 0, NULL);
        sceKernelWaitThreadEnd(id, NULL);
        sceKernelDeleteThread(id);
    }
#ifdef EXIT_GAME
    sceKernelExitGame();
#endif
}
