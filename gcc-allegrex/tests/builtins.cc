/* The functions __builtin_allegrex_*, against the same calculation in C. The arguments are known to the compiler in one of the two calls. */
#include "t.h"
typedef unsigned u;
#define NI __attribute__ ((noinline, noclone))
#ifndef __mips__
static int c_bitrev (int a) { u r = 0; for (int i = 0; i < 32; i++) r = r << 1 | ((u) a >> i & 1); return r; }
static int c_wsbh (int a) { return ((u) a & 0xff00ff) << 8 | ((u) a >> 8 & 0xff00ff); }
static int c_wsbw (int a) { return __builtin_bswap32 (a); }
static int c_seb (int a) { return (signed char) a; }
static int c_seh (int a) { return (short) a; }
static int c_clz (int a) { return a ? __builtin_clz (a) : 32; }
static int c_clo (int a) { return c_clz (~a); }
static int c_ctz (int a) { return a ? __builtin_ctz (a) : 32; }
static int c_cto (int a) { return c_ctz (~a); }
static int c_max (int a, int b) { return a > b ? a : b; }
static int c_min (int a, int b) { return a < b ? a : b; }
static int c_rotl (int a, int b) { return (u) a << (b & 31) | (u) a >> (-b & 31); }
static int c_rotr (int a, int b) { return c_rotl (a, -b); }
static int c_ceil_w_s (float a) { return (int) __builtin_ceilf (a); }
static int c_floor_w_s (float a) { return (int) __builtin_floorf (a); }
static int c_round_w_s (float a) { return (int) __builtin_rintf (a); }
static int c_trunc_w_s (float a) { return (int) a; }
static float c_sqrt_s (float a) { return __builtin_sqrtf (a); }
#define B(f) c_##f
#else
#define B(f) __builtin_allegrex_##f
#endif
#define INT1(X) X (bitrev) X (wsbh) X (wsbw) X (seb) X (seh) X (clz) X (clo) X (ctz) X (cto)
#define INT2(X) X (max) X (min) X (rotl) X (rotr)
#define REAL(X) X (ceil_w_s) X (floor_w_s) X (round_w_s) X (trunc_w_s)
#define F1(f) NI int i_##f (int a) { return B (f) (a); }
#define F2(f) NI int i_##f (int a, int b) { return B (f) (a, b); }
#define F3(f) NI int i_##f (float a) { return B (f) (a); }
INT1 (F1) INT2 (F2) REAL (F3)
NI float i_sqrt_s (float a) { return B (sqrt_s) (a); }
#define INTS(X) X (0) X (1) X (-1) X (2) X ((int) 0x80000000) X (0x7fffffff) X (0x12345678) X ((int) 0x89abcdef) X (0xff80) X (0x8000) X (37) X (-37) X (31) X (32) X (0x00ff0000)
#define REALS(X) X (0.f) X (.5f) X (1.5f) X (2.5f) X (-.5f) X (-1.5f) X (-2.5f) X (.49f) X (7.f) X (-7.99f) X (8388607.5f) X (123456.7f) X (-1000000.25f)
static const int ints[] = {
#define L(x) x,
INTS (L) };
static const float reals[] = { REALS (L) };
static int out[64];
int main ()
{
  int n;
#define K(f) n = 0; for (int x : ints) out[n++] = i_##f (x); words (#f, out, n); n = 0; { INTS (KC) } words (#f " known", out, n);
#define KC(x) out[n++] = FN (x);
#define FN B (bitrev)
  K (bitrev)
#undef FN
#define FN B (wsbh)
  K (wsbh)
#undef FN
#define FN B (wsbw)
  K (wsbw)
#undef FN
#define FN B (seb)
  K (seb)
#undef FN
#define FN B (seh)
  K (seh)
#undef FN
#define FN B (clz)
  K (clz)
#undef FN
#define FN B (clo)
  K (clo)
#undef FN
#define FN B (ctz)
  K (ctz)
#undef FN
#define FN B (cto)
  K (cto)
#undef FN
#define K2(f) for (int y : ints) { n = 0; for (int x : ints) out[n++] = i_##f (x, y); words (#f, out, n); } \
  n = 0; for (int x : ints) { out[n++] = B (f) (x, 0); out[n++] = B (f) (x, 5); out[n++] = B (f) (x, 31); out[n++] = B (f) (x, -3); } words (#f " known", out, n);
  INT2 (K2)
#define K3(f) n = 0; for (float x : reals) out[n++] = i_##f (x); words (#f, out, n); out[0] = B (f) (2.5f); out[1] = B (f) (-3.7f); words (#f " known", out, 2);
  REAL (K3)
  n = 0; for (float x : reals) if (x >= 0) { float y = i_sqrt_s (x); words ("sqrt_s", &y, 1); }
  return 0;
}
