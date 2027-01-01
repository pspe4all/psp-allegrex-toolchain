/* Numbers whose bits are read as integers, and integers read as numbers, in loops with many values alive; then addresses of the stack
   that a loop follows. The results must be those of the PC. */
#include "t.h"
typedef unsigned u;
#define NOINLINE __attribute__ ((noinline, noclone))
static inline u bits (float f) { union { float f; u i; } x; x.f = f; return x.i; }
static inline float number (u i) { union { float f; u i; } x; x.i = i; return x.f; }
static float a[64]; static u b[64];

NOINLINE u sums (const float *p, int n) { float x = 0, y = 1, z = -1; for (int i = 0; i < n; i += 3) { x += p[i]; y += p[i + 1] * 0.5f; z -= p[i + 2]; } return bits (x) ^ bits (y) * 3 ^ bits (z) * 5; }
NOINLINE float signs (const float *p, int n) { float s = 0; for (int i = 0; i < n; ++i) s += number (bits (p[i]) ^ (u) i << 31); return s; }
NOINLINE float halves (const u *p, int n) { float s = 0; for (int i = 0; i < n; ++i) s += number ((p[i] & 0x7fffff) | 0x3f800000) - 1; return s; }
NOINLINE u both (float *p, u *q, int n) { float s = 0; u h = 0; for (int i = 0; i < n; ++i) { s += p[i]; h = h * 31 + bits (s); q[i] = bits (s); p[i] = s > 4 ? number (bits (s) & 0xffff0000) : s; } return h ^ bits (s); }
NOINLINE float convert (const int *p, int n) { float s = 0; for (int i = 0; i < n; ++i) { int k = p[i] % 1000; s += (float) k; k = (int) s; s = number (bits (s) & ~1u) + (float) (k & 3); } return s; }
/* more numbers than registers */
NOINLINE u crowd (const float *p, int n)
{
  float s[40]; u h = 0; for (int i = 0; i < 40; ++i) s[i] = p[i];
  float c0 = s[0], c1 = s[1], c2 = s[2], c3 = s[3], c4 = s[4], c5 = s[5], c6 = s[6], c7 = s[7], c8 = s[8], c9 = s[9], d0 = s[10], d1 = s[11], d2 = s[12], d3 = s[13], d4 = s[14], d5 = s[15], d6 = s[16], d7 = s[17], d8 = s[18],
    d9 = s[19], e0 = s[20], e1 = s[21], e2 = s[22], e3 = s[23], e4 = s[24], e5 = s[25], e6 = s[26], e7 = s[27], e8 = s[28], e9 = s[29], f0 = s[30], f1 = s[31], f2 = s[32], f3 = s[33], f4 = s[34], f5 = s[35];
  for (int i = 0; i < n; ++i)
    { c0 += d0; c1 += d1; c2 += d2; c3 += d3; c4 += d4; c5 += d5; c6 += d6; c7 += d7; c8 += d8; c9 += d9; d0 -= e0; d1 -= e1; d2 -= e2; d3 -= e3; d4 -= e4; d5 -= e5; d6 -= e6; d7 -= e7; d8 -= e8; d9 -= e9;
      e0 += f0; e1 += f1; e2 += f2; e3 += f3; e4 += f4; e5 += f5; h += bits (c0) ^ bits (d5); }
  const float *k[] = { &c0, &c1, &c2, &c3, &c4, &c5, &c6, &c7, &c8, &c9, &d0, &d1, &d2, &d3, &d4, &d5, &d6, &d7, &d8, &d9, &e0, &e1, &e2, &e3, &e4, &e5, &e6, &e7, &e8, &e9 };
  for (unsigned i = 0; i < sizeof k / sizeof *k; ++i) h = h * 31 + bits (*k[i]);
  return h;
}
/* an address of the stack that walks */
struct Node { Node *next; int key, value; };
NOINLINE int find (const unsigned char *d, int key, int n)
{
  Node e[32]; for (int i = 0; i < n; ++i) { e[i].next = i == n - 1 ? 0 : &e[i + 1]; e[i].key = d[i]; e[i].value = i * 3; }
  int h = 0; for (int k = 0; k < 8; ++k) { Node *p; for (p = e; p; p = p->next) if (p->key == key + k) break; h = h * 5 + (p ? p->value : -1); }
  return h;
}
NOINLINE int turn (const int *d, int n) { int v[16], *p = v, *q; for (int i = 0; i < 16; ++i) *p++ = d[i]; for (q = v, --p; q < p; ++q, --p) { int t = *q; *q = *p; *p = t; } u h = 0; for (q = v; q < v + n; ++q) h = h * 7 + *q; return h; }
#define W(n, x) { u r = (u) (x); words (n, &r, 1); }
int main ()
{
  u s = 1; static unsigned char d[64];
  for (int k = 0; k < 20; ++k)
    {
      for (int i = 0; i < 64; ++i) { s = s * 1664525 + 1013904223; b[i] = s ^ s >> 13; a[i] = (float) ((int) (s >> 18) - 8192) / 1024.0f; d[i] = (unsigned char) (b[i] >> 9 & 31); }
      W ("sums", sums (a, 63)) W ("signs", bits (signs (a, 64))) W ("halves", bits (halves (b, 64))) W ("convert", bits (convert ((const int *) b, 64)))
      W ("crowd", crowd (a, 9)) W ("find", find (d, k & 15, 20 + k % 12)) W ("turn", turn ((const int *) b, 16)) W ("both", both (a, b, 64))
      words ("b", b, 64); words ("a", a, 64);
    }
  return 0;
}
