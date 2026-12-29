// One error in each function: -DCASE chooses it, 0 makes none.  The comment is what the message must contain.
#include <pspmoduleinfo.h>
#include <pspthreadman.h>
#include "say.h"
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <limits.h>
#include <psp_instrument.h>
PSP_MODULE_INFO ("errors", 0, 1, 0);
PSP_MAIN_THREAD_ATTR (THREAD_ATTR_USER | THREAD_ATTR_VFPU);
typedef float Q __attribute__ ((vector_size (16)));
#ifdef __clang__
#define N __attribute__ ((noinline, optnone))
#else
#define N __attribute__ ((noinline, noipa))
#endif
int global[10], after[10]; volatile int zero, big = INT_MAX, ten = 10; Q quads[3];
void psp_instrument_message (const char *s) { say ("%s", s); }
N int look (int *p, int i) { return p[i]; }
N void set (int *p, int i) { p[i] = 7; }
N void setb (char *p, int i) { p[i] = 7; }
N Q lookq (Q *p, int i) { return p[i] + p[0]; }
N int *gone () { int t[4] = { 1, 2, 3, 4 }; int *volatile p = t; return p; }
N void fill (char *p, int n) { for (int i = 0; i < n; i++) p[i] = i; }
N void smash (int n) { char t[16]; fill (t, n); }
N int ok ()
{
  int *p = (int *) malloc (40), s = 0; for (int i = 0; i < 10; i++) set (p, i); for (int i = 0; i < 10; i++) s += look (p, i) + look (global, i);
  p = (int *) realloc (p, 400); s += look (p, 9); set (p, 99); free (p); int t[7]; for (int i = 0; i < 7; i++) set (t, i); s += look (t, 6);
  char *q = strdup ("abc"); s += strlen (q); free (q); char b[13]; memcpy (b, "0123456789ab", 13); fill (b, 13); int *n = new int[5]; set (n, 4); delete[] n;
  void *m = memalign (64, 100); s += (unsigned) m & 63; free (m); quads[2] = (Q) { 1, 2, 3, 4 }; s += lookq (quads, 2)[3];
  char *a = (char *) __builtin_alloca (ten); fill (a, ten); FILE *f = fopen ("ms0:/x", "w"); fputs ("hello", f); fclose (f); return s;
}
int main (void)
{
  int r = ok ();
  switch (CASE)
    {
    case 1: r = look (global, ten); break;                                      // read of 4 bytes, outside a global variable
    case 2: { int *p = (int *) malloc (40); set (p, 10); free (p); break; }     // write of 4 bytes, outside a block of malloc
    case 3: { int *p = (int *) malloc (40); free (p); r = look (p, 1); break; } // read of 4 bytes, in a block already freed
    case 4: { int t[10]; set (t, 3); r = look (t, ten); break; }                // read of 4 bytes, outside a variable of the stack
    case 5: { int *p; { int t[4]; set (t, 1); p = t; } r = look (p, 1); break; } // read of 4 bytes, no longer exists
    case 6: { char *p = (char *) malloc (13); setb (p, 13); free (p); break; }  // write of 1 bytes, outside a block of malloc
    case 7: { void *volatile p = malloc (8); free (p); free (p); break; }       // free of, already freed
    case 8: { char b[8]; strcpy (b, zero ? "" : "too long here"); r = b[1]; break; } // write by strcpy, outside a variable of the stack
    case 9: r = lookq (quads, 3)[0]; break;                                     // read of 16 bytes, outside a global variable
    case 10: r = look ((int *) zero, 1); break;                                 // read of 4 bytes, not in the memory
    case 20: r = big + ten; break;                                              // the sum does not fit
    case 21: r = ten / zero; break;                                             // division by zero
    case 22: r = global[ten]; break;                                            // index out of the array
    case 23: r = 1 << (ten * 4); break;                                         // shift by a wrong number
    case 24: { int *p = (int *) ((char *) global + 1 + zero); int &q = *p; r = (int) &q & 1; break; } // not aligned
    case 25: { float f = big; r = (int) (f * 4); break; }                       // does not fit in the integer
    case 30: smash (60); break;                                                 // wrote beyond its variables
    }
  say ("end %d\n", r != 12345);
}
