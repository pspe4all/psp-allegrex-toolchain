/* Structures and vectors of 8 bytes between two objects, which may come from two compilers and
   have different options: HALF=1 calls HALF=2. */
#include <stdarg.h>
#include "t.h"
typedef float V2 __attribute__((vector_size(8))); typedef int I2 __attribute__((vector_size(8))); typedef short H4 __attribute__((vector_size(8)));
struct A { V2 v; }; struct B { A a; }; struct C { V2 v[1]; }; union D { V2 v; float f[2]; }; union E { V2 v; long long l; }; struct F { I2 v; };
struct G { H4 v; }; struct H { float f[2]; } __attribute__((aligned(8))); struct I { double d; }; struct J { float a, b; }; struct K { float f; };
struct L { float v __attribute__((vector_size(16))); };
struct M { _Complex float c; } __attribute__((aligned(8))); struct N { _Complex float c; }; struct Q { N n; };
#ifndef NO_INTS
#define INTS(X) X(H4)
#else
#define INTS(X)
#endif
#ifdef RAW /* these depend on -mvfpu */
#define ALL(X) X(A) X(B) X(C) X(D) X(E) X(F) X(G) X(H) X(I) X(J) X(K) X(L) X(M) X(N) X(Q) INTS(X) X(V2) X(I2)
#else
#define ALL(X) X(A) X(B) X(C) X(D) X(E) X(F) X(G) X(H) X(I) X(J) X(K) X(L) X(M) X(N) X(Q) INTS(X)
#endif
template <class T> static T make (int k) { T t; int w[4] = { 0x3f800000 + k, 0x40000000 + 3 * k, 0x40400000 + 5 * k, 7 * k }; __builtin_memcpy (&t, w, sizeof t); return t; }
template <class T> static int same (T a, T b) { return __builtin_memcmp (&a, &b, sizeof a) == 0; }
#define P(X) extern "C" int take##X (int, X, float, X, int, X, X); extern "C" X give##X (int); extern "C" int var##X (int, ...);
ALL (P)
#if HALF == 2
#define X2(X) int take##X (int a, X b, float c, X d, int e, X f, X g) { int r = a == 5 && c == 2.5f && e == 9 && same (b, make<X> (1)) && same (d, make<X> (2)) && same (f, make<X> (3)) && same (g, make<X> (4)); \
    g = f = d = b = make<X> (9); asm volatile ("" :: "m" (b), "m" (d), "m" (f), "m" (g)); return r; } \
  X give##X (int k) { return make<X> (k); } \
  int var##X (int n, ...) { va_list l; va_start (l, n); int r = 1; for (int i = 0; i < n; i++) { X x = va_arg (l, X); r &= same (x, make<X> (i)); r &= va_arg (l, int) == i; } va_end (l); return r; }
ALL (X2)
#else
#define X1(X) { X p = make<X> (1), q = make<X> (2), r = make<X> (3), s = make<X> (4); asm volatile ("" : "+m" (p), "+m" (q), "+m" (r), "+m" (s)); \
    for (int i = 0; i < 2; i++) if (!take##X (5, p, 2.5f, q, 9, r, s)) put ("BAD take " #X "\n"); \
    if (!same (give##X (6), make<X> (6))) put ("BAD give " #X "\n"); \
    if (!var##X (4, make<X> (0), 0, make<X> (1), 1, make<X> (2), 2, make<X> (3), 3)) put ("BAD var " #X "\n"); }
extern "C" int main () { ALL (X1) return 0; }
#endif
