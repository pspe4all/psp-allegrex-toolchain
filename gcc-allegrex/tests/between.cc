// Sums and products between two instructions of the VFPU, and choices without a branch.  The numbers are small: the FPU and the VFPU agree.
#include "t.h"
#include "v.h"
typedef unsigned u;
static volatile u bits[] = { 0, 0x80000000, 0x3f800000, 0xc0000000, 0x40400000, 0x7f800000, 0xff800000, 0x7fc00000 };
static float get (int i) { union { u u; float f; } x = { bits[i] }; return x.f; }
#define ONE (Q){1}
NI float opaque (float x) { return x + 1; }
NI Q between (Q a, Q b) { return a * (dotq (a, b) * 2 + 1); }
NI Q argument (Q a, float t, float u) { float s = dotq (a, a); return a * (s * t - u) + (Q){t, s + u, s, 3 - s}; }
NI float leaves (Q a, float t) { return dotq (a, a) * t - 5; }
NI Q both (Q a, float *p) { float s = dotq (a, a) + p[0]; p[1] = s; p[2] = s * s; return a * (s - 1); }
NI Q ints (Q a, int n) { float s = dotq (a, a) * (float) n; return a * s + (float) (int) s; }
NI Q changes (Q a, float t, int n) { float s = t; if (n & 1) s = dotq (a, a) * t; if (n & 2) s = 1 - s; return a * s; }
NI Q loop_sum (Q a, Q b, int n) { float s = 0, k = 1; for (int i = 0; i < n; i++) { s += dotq (a, b) * k; k = 3 - k; a += b; } return a * s; }
NI float loop_out (Q a, Q b, int n) { float s = 0; for (int i = 0; i < n; i++) { s = s + dott (a, b); b = -b; a += ONE; } return s; }
NI Q call (Q a) { float s = dotq (a, a) + 2; float t = opaque (s); return a * (s * t); }
NI Q sign (Q a, Q b) { float c = dotq (a, b), s = 1 - c; if (c < 0) { c = -c; b = -b; } return a * s + b * (c < 3 ? c * 2 : 1 - c); }
NI Q select_zero (Q a) { float x = dott (a, ONE); return a + (x == 0 ? 0 : fadq ((Q){x, 1, 2, 3})); }
NI Q select_not (Q a) { float x = dott (a, ONE); return (Q){x != 0 ? hdpq (a, a) : 0, x, 1, 2}; }
NI Q select_two (Q a, Q b) { float x = dott (a, ONE), y = dott (b, ONE); return (Q){x < y ? x : y, x > y ? x : y, x <= y ? 1.0f : y, x >= y ? x : 7.0f}; }
NI Q select_quad (Q a, Q b) { float x = dott (a, ONE), y = dott (b, ONE); return x < y ? a : b; }
NI Q select_quads (Q a, Q b) { float x = dott (a, ONE); Q r = b; if (x < 0) { r = -b; a = b; } return r * 2 + a; }
NI Q select_argument (Q a, float t, float u) { float x = dott (a, ONE); return a * (x > 0 ? t : u); }
NI float select_fpu (Q a, float t, float u) { float x = dott (a, ONE); return (x > 0 ? t : u) / 2; }
NI int select_int (Q a, int t, int u) { float x = dott (a, ONE); return x > 0 ? t : u; }
NI Q clamp (Q a, float lo, float hi) { float x = dott (a, ONE); x = x < lo ? lo : x > hi ? hi : x; return a * x; }
// the masks need the same register as the comparisons of numbers
NI Q masks (Q a, Q b, Q c)
{
  float x = dotq (a, ONE), y = dotq (b, ONE), z = dotq (c, ONE);
  QI m = a < b, n = b < c, o = c > a; Q r = m ? a : c, s = n ? b : a, t = o ? c : b;
  float p = x < y ? x + 1 : y - 1, q = y < z ? y * 2 : z, w = z < x ? 1 : fadq (r);
  Q v = m ? s : t; return v * p + (n ? t : r) * q + (o ? s : r) * w;
}
#define Z(...) { Q r = __VA_ARGS__; words (#__VA_ARGS__, &r, 4); }
#define F(...) { float r = __VA_ARGS__; words (#__VA_ARGS__, &r, 1); }
#define W(...) { int r = __VA_ARGS__; words (#__VA_ARGS__, &r, 1); }
int main ()
{
  for (int i = 0; i < 8; i++)
    for (int j = 0; j < 8; j++)
      {
	Q a = { get (i), 1, -2, 3 }, b = { get (j), 2, 1, -1 }, c = { 1, get (3), 2, get (4) }; int k = i * 8 + j; words ("ij", &k, 1);
	float t = 3, u = -2;
	if (i < 5 && j < 5)
	  {
	    float p[3] = { get (j) };
	    Z (between (a, b)) Z (argument (a, get (j), u)) F (leaves (a, get (j))) Z (both (a, p)) words ("p", p, 3); Z (ints (a, j))
	    for (int n = 0; n < 4; n++) { Z (changes (a, get (j), n)) Z (loop_sum (a, b, n)) F (loop_out (a, b, n)) }
	    Z (call (a)) Z (sign (a, b)) Z (sign (b, -a)) Z (masks (a, b, c)) Z (masks (c, a, b))
	    Z (select_quads (a, b)) Z (select_argument (a, t, u))
	  }
	if (i != 7) Z (select_zero (a))		// what a NaN becomes is not the same for all
	if (i < 5) { Z (select_not (a)) Z (clamp (a, -1, 2)) }
	if (i != 7 && j != 7) { Z (select_two (a, b)) }
	Z (select_quad ((Q){get (i), 1}, (Q){get (j), 2})) F (select_fpu (a, t, u)) W (select_int (a, 5, 6))
      }
  return 0;
}
