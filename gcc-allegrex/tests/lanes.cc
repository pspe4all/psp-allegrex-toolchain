// Comparisons that may move to the VFPU, and signs, with special values.
#include "t.h"
#include "v.h"
typedef unsigned u;
static volatile u bits[] = { 0, 0x80000000, 0x3f800000, 0xbf800000, 0x7f800000, 0xff800000, 0x7fc00000, 0x7f7fffff, 0x00800000, 0x40490fdb, 1, 0x807fffff };
static int hits; NI void hit (int n) { hits = hits * 31 + n; }
static float get (int i) { union { u u; float f; } x = { bits[i] }; return x.f; }
#define ALL(A,B) if (A == B) hit (1); if (A != B) hit (2); if (A < B) hit (3); if (A <= B) hit (4); if (A > B) hit (5); if (A >= B) hit (6); \
  if (!(A < B)) hit (7); if (!(A <= B)) hit (8); if (!(A > B)) hit (9); if (!(A >= B)) hit (10); if (__builtin_isunordered (A, B)) hit (11); if (__builtin_islessgreater (A, B)) hit (12);
NI void computed0 (Q a) { float x = dott (a, (Q){1}); ALL (x, 0) }
NI void computed1 (Q a) { float x = -dott (a, (Q){1}); ALL (x, 1) }
NI void computed2 (Q a, Q b) { float x = dott (a, (Q){1}), y = dott (b, (Q){1}); ALL (x, y) }
NI void zero_first (Q a) { float x = dott (a, (Q){1}); ALL (0, x) }
NI void loaded0 (Q *a) { float x = (*a)[0]; ALL (x, 0) }           // the VFPU would take a denormal for zero
NI void loaded2 (Q *a, Q *b) { float x = -(*a)[0], y = (*b)[1]; ALL (x, y) }
NI void merged (Q a, Q *b, int n) { float x = dott (a, (Q){1}); if (n) x = (*b)[0]; if (x == 0) hit (1); if (x > 0) hit (2); }
NI float chosen (Q a, float y) { float x = dott (a, (Q){1}); return x == 0 ? 0 : y / x; }
NI Q signs (Q a) { return (Q){-a[1], __builtin_fabsf (a[0]), -__builtin_fabsf (a[3]), a[2]}; }
NI Q loop (Q a, int n) { Q r = a; float y = a[0]; for (int i = 0; i < n; i++) { r = (Q){-y, r[0], -r[1], r[2]}; y = r[3]; } return r; }
#define C(...) { hits = 0; __VA_ARGS__; words (#__VA_ARGS__, &hits, 1); }
int main ()
{
  for (int i = 0; i < 12; i++)
    {
      Q a = { get (i) }, r; int k = i; words ("i", &k, 1);
      if (i < 10) { C (computed0 (a)) C (computed1 (a)) C (zero_first (a)) }
      C (loaded0 (&a))
      for (int j = 0; j < 12; j++)
	{
	  Q b = { get (j), get (j) };
	  if (i < 10 && j < 10) C (computed2 (a, b))
	  C (loaded2 (&a, &b))
	  if (i < 10) { C (merged (a, &b, 0)) C (merged (a, &b, 1)) }
	  r = (Q){ get (i), get (j), get ((i + 5) % 12), get ((j + 7) % 12) }; r = signs (r); words ("signs", &r, 4);
	  r = (Q){ get (i), get (j), 1, 2 }; r = loop (r, i + j & 7); words ("loop", &r, 4);
	}
    }
  float f = chosen ((Q){0,1,2}, 3); words ("chosen", &f, 1); f = chosen ((Q){4,1,2}, 3); words ("chosen", &f, 1);
  return 0;
}
