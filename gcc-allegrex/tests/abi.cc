/* The rules of psp-vfpu-abi.md: places of the arguments, stack, registers that a call preserves. */
#include "t.h"
#include "v.h"
#include <stdarg.h>
static int bad;
#define CHECK(x) do { if (!(x)) { bad++; put ("BAD " #x "\n"); } } while (0)
static bool eq (Q a, Q b) { return a[0]==b[0] && a[1]==b[1] && a[2]==b[2] && a[3]==b[3]; }

/* The callee is in assembly: it knows only the rules. */
asm (".text\n.set noreorder\n.globl where\nwhere:\n"
     "sv.q C000, 0($4)\n sv.q C010, 16($4)\n sv.q C020, 32($4)\n sv.q C100, 48($4)\n sv.q C110, 64($4)\n sv.q C120, 80($4)\n sv.q C130, 96($4)\n"
     "sv.q C200, 112($4)\n swc1 $f12, 128($4)\n sw $5, 132($4)\n jr $31\n vmov.q C000, C200\n"
     ".globl spilled\nspilled:\n"
     "lv.s S000, 0($29)\n lv.s S001, 4($29)\n lv.q C010, 16($29)\n sv.s S000, 0($4)\n sv.s S001, 4($4)\n jr $31\n sv.q C010, 16($4)\n.set reorder\n");
struct W { Q q[8]; float f; int i; };
extern "C" Q where (W *, P, Q, M, float, Q, int);
extern "C" void spilled (W *, M, M, M, M, P, Q);

struct SP { P p; }; struct SQ { Q q; int i; };
NI SP sp (SP a, int k) { a.p += (P){(float)k, 1}; return a; }
NI SQ sq (SQ a) { SQ r = a; r.q *= 2.f; r.i++; a.q *= 0.f; return r; }
NI Q va (int n, ...)
{
  va_list l; va_start (l, n); Q r = {};
  while (n--) { int i = va_arg (l, int); Q q = va_arg (l, Q); P p = va_arg (l, P); M m = va_arg (l, M); r += q * (float) i; r[0] += p[1]; r += getc4 (m, 3); }
  va_end (l); return r;
}

/* Functions that need many registers. */
NI M busy (M a, M b, int n)
{
  M c = a, d = b, e = a + b, f = a - b, g = trn (a), h = trn (b);
  asm volatile ("" ::: "S400");
  for (int i = 0; i < n; i++) { c = mmul (c, d); d = mmul (e, d); e = e + f; f = f - g; g = trn (h); h = h + c; }
  return mmul (mmul (c, d), mmul (e, f)) + g + h;
}
/* With -mvfpu-regs=m0-m4, M500 to M700 are not the compiler's: nobody keeps them. */
#ifndef KEPT
#define KEPT 64
#endif
static float keep[64] __attribute__((aligned (16)));
#define COL(o,n) o ".q C" #n
static inline void fill () { for (int i = 0; i < 64; i++) keep[i] = i + 1;
  asm volatile ("lv.q C400,0(%0)\n lv.q C410,16(%0)\n lv.q C420,32(%0)\n lv.q C430,48(%0)\n lv.q C500,64(%0)\n lv.q C510,80(%0)\n lv.q C520,96(%0)\n lv.q C530,112(%0)\n"
   "lv.q C600,128(%0)\n lv.q C610,144(%0)\n lv.q C620,160(%0)\n lv.q C630,176(%0)\n lv.q C700,192(%0)\n lv.q C710,208(%0)\n lv.q C720,224(%0)\n lv.q C730,240(%0)" :: "r" (keep)); }
static float now[64] __attribute__((aligned (16)));
static inline bool kept () {
  asm volatile ("sv.q C400,0(%0)\n sv.q C410,16(%0)\n sv.q C420,32(%0)\n sv.q C430,48(%0)\n sv.q C500,64(%0)\n sv.q C510,80(%0)\n sv.q C520,96(%0)\n sv.q C530,112(%0)\n"
   "sv.q C600,128(%0)\n sv.q C610,144(%0)\n sv.q C620,160(%0)\n sv.q C630,176(%0)\n sv.q C700,192(%0)\n sv.q C710,208(%0)\n sv.q C720,224(%0)\n sv.q C730,240(%0)" :: "r" (now) : "memory");
  for (int i = 0; i < KEPT; i++) if (now[i] != i + 1) return false; return true; }

static void *jb[8];
/* It ruins M400 to M700, then leaves without its epilogue. */
NI void leave (M a) { asm volatile ("vmzero.q M400\n vmzero.q M500\n vmzero.q M600\n vmzero.q M700" ::: "C400","C410","C420","C430","C500","C510","C520","C530","C600","C610","C620","C630","C700","C710","C720","C730"); __builtin_longjmp (jb, 1); }
NI int catches (M a) { if (__builtin_setjmp (jb)) return 1; leave (a); return 0; }

NI bool aligned (Q a) { volatile Q q; q = a; asm volatile ("" :: "r" (&q)); return ((unsigned) &q & 15) == 0; }
/* The operands and the clobbers of inline assembly */
NI Q inl (M m, Q v) { Q r; asm ("vtfm4.q %0, %e1, %2" : "=&C" (r) : "C" (m), "C" (v) : "M100"); return r + v; }

int main ()
{
  W w; M m, id = {1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
  for (int i = 0; i < 16; i++) m[i] = i;
  Q r = where (&w, (P){1,2}, (Q){3,4,5,6}, m, 7.f, (Q){8,9,10,11}, 12);
  CHECK (w.q[0][0] == 1 && w.q[0][1] == 2); CHECK (eq (w.q[1], (Q){3,4,5,6}));
  CHECK (eq (w.q[3], getc4 (m, 0))); CHECK (eq (w.q[4], getc4 (m, 1))); CHECK (eq (w.q[5], getc4 (m, 2))); CHECK (eq (w.q[6], getc4 (m, 3)));
  CHECK (eq (w.q[7], (Q){8,9,10,11})); CHECK (w.f == 7 && w.i == 12); CHECK (eq (r, (Q){8,9,10,11}));
  spilled (&w, m, m, m, m, (P){1,2}, (Q){3,4,5,6});
  CHECK (w.q[0][0] == 1 && w.q[0][1] == 2); CHECK (eq (w.q[1], (Q){3,4,5,6}));
  SP p = {{1,2}}; p = sp (p, 5); CHECK (p.p[0] == 6 && p.p[1] == 3);
  SQ s = {{1,2,3,4}, 5}, t = sq (s); CHECK (eq (t.q, (Q){2,4,6,8}) && t.i == 6 && eq (s.q, (Q){1,2,3,4}));
  CHECK (eq (va (2, 2, (Q){1,1,1,1}, (P){1,2}, m, 3, (Q){1,2,3,4}, (P){3,4}, id), (Q){23,21,25,30}));
  CHECK (aligned ((Q){1,2,3,4}));
  CHECK (eq (inl (m, (Q){1,1,0,0}), (Q){5,7,8,10}));
  M x = busy (id, id, 1); fill (); x = busy (x, id, 2); CHECK (kept ());
  fill (); int c = catches (x); bool k = kept (); CHECK (c == 1); CHECK (k);
  words ("m", &x, 16);
  return bad;
}
