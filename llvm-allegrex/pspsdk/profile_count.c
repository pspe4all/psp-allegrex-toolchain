/* Opens the counters of the processor to the programs, for profile.c: only the kernel can do that. It is done with a custom
   firmware, until the PSP starts again. The kernel does the same when a development tool asks it for its profiler. */
#include <pspmoduleinfo.h>

PSP_MODULE_INFO("profile_count", 0x1000, 1, 0);

int module_start(unsigned int size, void * arguments)
{
    if (size != sizeof(int *)) return 1;
    int volatile * works = *(int volatile **)arguments;
    unsigned int volatile * counters = (unsigned int volatile *)0xbc400000, * access = (unsigned int volatile *)0xbc000030;
    counters[0] = 0;
    for (int i = 1; i < 20; ++i) counters[i] = 0;
    counters[0] = 1;
    __asm__ volatile("sync");
    for (int i = 0; i < 100; ++i) __asm__ volatile("nop");
    counters[0] = 0;
    __asm__ volatile("sync");
    if (!counters[2]) return 0;  /* They do not move: an emulator, perhaps */
    *access |= 0x300;
    __asm__ volatile("sync");
    *works = 1;
    return 0;
}
