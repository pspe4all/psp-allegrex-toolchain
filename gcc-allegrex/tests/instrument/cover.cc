// The counters of GCC: known numbers of turns, calls through pointers, values that come back often, VFPU.
#include <pspmoduleinfo.h>
#include <pspthreadman.h>
#include "say.h"
#include <string.h>
#include <psp_instrument.h>
PSP_MODULE_INFO ("cover", 0, 1, 0);
PSP_MAIN_THREAD_ATTR (THREAD_ATTR_USER | THREAD_ATTR_VFPU);
const char *psp_gcov_file = "ms0:/gcov.bin";
typedef float Q __attribute__ ((vector_size (16)));
static volatile int sink;
int one (int x) { return x + 1; }
int two (int x) { return x * 2; }
struct A { virtual int f (int x) { return x; } virtual ~A () {} };
struct B : A { int f (int x) override { return x + 3; } };
__attribute__ ((noinline)) int turns (int n)
{
  int odd = 0;
  for (int i = 0; i < n; i++)
    if (i % 10 == 9)
      odd++;                                    // 100
    else
      sink = i;                                 // 900
  return odd;
}
__attribute__ ((noinline)) int calls (int n)
{
  int s = 0; B b; A a;
  for (int i = 0; i < n; i++)
    {
      int (*f) (int) = i % 50 ? one : two; s += f (i);
      A *p = i % 25 ? &b : &a; s += p->f (i);
    }
  return s;
}
__attribute__ ((noinline)) int values (int n, int d) { int s = 0; for (int i = 0; i < n; i++) { s += i / d + i % (d * 2); char t[64]; memset (t, i, d); s += t[0]; } return s; }
__attribute__ ((noinline)) Q vectors (Q a, Q b, int n) { while (n--) a = a * b + b; return a; }
int never (int x) { return x ^ 5; }             // 0
int main (void)
{
  int a = turns (1000), b = calls (1000), c = values (1000, 16); Q v = vectors ((Q) { 1, 2, 3, 4 }, (Q) { .5f, .5f, .5f, .5f }, 20);
  say ("%d %d %d %.4f %.4f %.4f %.4f\n", a, b, c, (double) v[0], (double) v[1], (double) v[2], (double) v[3]);
  return a == 1000 ? never (b) : 0;
}
