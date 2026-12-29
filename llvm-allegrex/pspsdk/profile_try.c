// To try the counters of profile.c on a real PSP: each function below waits for one thing, and profile.py must say so.
//
//     python llvm-allegrex/psplink.py llvm-allegrex/pspsdk/profile_try.c -o EBOOT.PBP --profile --title "Profile"
//
// Put EBOOT.PBP and profile_count.prx in ms0:/PSP/GAME/profile/. The program leaves by itself after five seconds.
#include <pspkernel.h>
#include <pspdebug.h>

PSP_MODULE_INFO("profile_try", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define KEPT __attribute__((noinline))

int psp_profile_write(void);  // From profile.c
int psp_profile_has_counters(void);

static int memory[1 << 18];  // 1 MB, much more than the cache of 16 KB
static volatile int sink;
static volatile float number = 3;

KEPT void empty(void) { __asm__ volatile(""); }
KEPT void only_adds(void) { int a = sink; for (int i = 0; i < 100000; ++i) __asm__ volatile("addiu %0, %0, 1" : "+r"(a)); sink = a; }
KEPT void misses_data(void) { int a = 0; for (int i = 0; i < 1 << 18; i += 16) a += memory[i]; sink = a; }  // 16384 misses
KEPT void hits_data(void) { int a = 0; for (int n = 0; n < 16; ++n) for (int i = 0; i < 1024; ++i) a += ((int volatile *)memory)[i]; sink = a; }
KEPT void divides(void) { float a = number; for (int i = 0; i < 10000; ++i) __asm__ volatile("div.s %0, %0, %0" : "+f"(a)); number = a; }
KEPT void divides_vfpu(void) { for (int i = 0; i < 10000; ++i) __asm__ volatile("vdiv.q C000, C010, C000" : : : "memory"); __asm__ volatile("vsync"); }
KEPT void sleeps(void) { sceKernelDelayThread(100000); }

int main(void)
{
    pspDebugScreenInit();
    for (int i = 0; i < 1000; ++i) empty();
    for (int i = 0; i < 10; ++i) { only_adds(); misses_data(); hits_data(); divides(); divides_vfpu(); }
    sleeps();
    int error = psp_profile_write();
    pspDebugScreenPrintf(error ? "profile.out was not written.\n" : "Done. The results are in profile.out, beside EBOOT.PBP.\n");
    pspDebugScreenPrintf(psp_profile_has_counters() ? "The counters of the processor work.\n" : "No counters: only the clock of the system.\n");
    sceKernelDelayThread(5000000);
    sceKernelExitGame();
}
