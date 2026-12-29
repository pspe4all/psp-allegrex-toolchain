// Functions whose times are known, for -finstrument-functions and for -pg; eight integers and floats must come through.
#include <pspmoduleinfo.h>
#include <pspthreadman.h>
#include "say.h"
#include <setjmp.h>
#include <psp_instrument.h>
#ifdef PG
#include <pspprof.h>
#endif
PSP_MODULE_INFO ("times", 0, 1, 0);
PSP_MAIN_THREAD_ATTR (THREAD_ATTR_USER | THREAD_ATTR_VFPU);
extern "C" const char *psp_times_file; const char *psp_times_file = "ms0:/times.txt";
typedef float Q __attribute__ ((vector_size (16)));
#define N __attribute__ ((noinline, noipa))
static jmp_buf jump;
N void wait (int us) { sceKernelDelayThread (us); }
N void small () { wait (2000); }
N void large () { for (int i = 0; i < 3; i++) small (); wait (20000); }
N int again (int n) { return n ? again (n - 1) + 1 : (wait (5000), 0); }
N int busy (int n) { volatile int s = 0; for (int i = 0; i < n; i++) s += i; return s; }
N void leaves () { longjmp (jump, 1); }
N int args (int a, int b, int c, int d, int e, int f, int g, int h) { return a + 2 * b + 3 * c + 4 * d + 5 * e + 6 * f + 7 * g + 8 * h; }
N float fargs (float a, float b, float c, float d, float e, float f, float g, float h) { return a + 2 * b + 3 * c + 4 * d + 5 * e + 6 * f + 7 * g + 8 * h; }
N Q vargs (Q a, Q b, Q c) { return a * b - c; }
int thread (SceSize, void *) { small (); return sceKernelExitDeleteThread (0); }
int main (void)
{
  large (); int r = again (4); if (!setjmp (jump)) leaves ();
  int t = sceKernelCreateThread ("t", thread, 32, 0x4000, THREAD_ATTR_USER | THREAD_ATTR_VFPU, 0); sceKernelStartThread (t, 0, 0); sceKernelWaitThreadEnd (t, 0);
  busy (3000000);
  Q v = vargs ((Q) { 1, 2, 3, 4 }, (Q) { 5, 6, 7, 8 }, (Q) { 1, 1, 1, 1 });
  say ("%d %d %.1f %.1f %.1f\n", r, args (1, 2, 3, 4, 5, 6, 7, 8), (double) fargs (1, 2, 3, 4, 5, 6, 7, 8), (double) v[0], (double) v[3]);
#ifdef PG
  gprof_stop ("ms0:/gmon.out", 1);
#endif
}
