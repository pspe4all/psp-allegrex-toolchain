/* A callee must not write to the vectors that it receives by reference. */
#include "t.h"
typedef float Q4 __attribute__((vector_size(16)));
static volatile int opaque;
static Q4 g[4];
__attribute__((noipa)) void use (Q4 *p) { g[0] += *p; }
__attribute__((noipa)) Q4 f (Q4 a, Q4 b, int n)
{ for (int i = 0; i < n; i++) { if (i & 1) a = a + b; else a = a - b * 3; if (opaque) use (&g[1]); } return a; }
__attribute__((noipa)) _Complex double h (_Complex double a, _Complex double b, int n)
{ for (int i = 0; i < n; i++) if (i & 1) a = a + b; else a = a - b; return a; }
int main ()
{
  static const Q4 k = { 1, 2, 3, 4 }; static _Complex double c = 1.0 + 2.0i; int bad = 0;
  for (int i = 0; i < 3; i++) { Q4 r = f (k, (Q4){1,1,1,1}, 3); if (r[0] != -4 || r[3] != -1) bad++; if (k[0] != 1 || k[3] != 4) bad++; }
  for (int i = 0; i < 3; i++) { _Complex double r = h (c, 1.0, 3); if (__real__ r != 0 || __real__ c != 1) bad++; }
  if (bad) put ("BAD\n"); return bad;
}
