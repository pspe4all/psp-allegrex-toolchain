/* What random programs on whole numbers do not see: special values, approximations, errata, alignment. */
#include "t.h"
#include "v.h"
static int bad;
#define CHECK(x) do { if (!(x)) { bad++; put ("BAD " #x "\n"); } } while (0)
#define NEAR(x,y) CHECK (__builtin_fabsf ((x) - (y)) < 1e-5f)
static volatile float zero = 0;
NI Q cmp (Q a, Q b, int k) { Q t = {1,1,1,1}, f = {}; switch (k) { case 0: return a < b ? t : f; case 1: return a <= b ? t : f; case 2: return a > b ? t : f; case 3: return a >= b ? t : f; case 4: return a == b ? t : f; case 5: return a != b ? t : f;
  case 6: return ~(a < b) ? t : f; case 7: return ~(a >= b) ? t : f; default: return ~(a == b) ? t : f; } }
NI bool lt (float a, float b) { return a < b; }  NI bool nlt (float a, float b) { return !(a < b); }
NI bool eq (float a, float b) { return a == b; } NI bool ne (float a, float b) { return a != b; }
NI bool un (float a, float b) { return __builtin_isunordered (a, b); } NI bool ueq (float a, float b) { return !__builtin_islessgreater (a, b); }
NI Q neg (Q a) { return -a; } NI Q dv (Q a, Q b) { return a / b; } NI P dvp (P a, P b) { return a / b; }
NI Q half (Q a) { return a * (Q){0.5f,-0.25f,3,1.f/3} + (Q){.1f,.2f,.3f,.4f}; }
NI Q un1 (const float *p) { typedef float U __attribute__((vector_size(16), aligned(4))); return *(const U *) p; }
NI void un2 (char *p, Q q) { typedef float U __attribute__((vector_size(16), aligned(1))); *(U *) p = q; }
NI QI ints (QI a, QI b) { return (a + b) * 3 ^ (a >> 2); }
NI int big (int n) { volatile char x[n]; x[0] = 1; Q q = {1,2,3,4}; asm volatile ("" : "+C" (q)); volatile Q m; m = q; return ((unsigned) &m & 15) + (int) m[2]; }
static M gm __attribute__ ((used)); struct A { char c; M m; };
int main ()
{
  float nan = zero / zero, inf = 1 / zero;
  Q a = {1, nan, 2, inf}, b = {1, 1, 3, inf}; static const unsigned char want[9][4] = {{0,0,1,0},{1,0,1,1},{0,0,0,0},{1,0,0,1},{1,0,0,1},{0,1,1,0},{1,1,0,1},{0,1,1,0},{0,1,1,0}};
  for (int k = 0; k < 9; k++) { Q r = cmp (a, b, k); for (int i = 0; i < 4; i++) if (r[i] != want[k][i]) { bad++; put ("BAD cmp "); hex (k); hex (i); put ("\n"); } }
  CHECK (!lt (nan, 1) && nlt (nan, 1) && lt (1, 2) && !eq (nan, nan) && ne (nan, nan) && un (nan, 1) && !un (1, 2) && ueq (nan, 1) && ueq (2, 2) && !ueq (1, 2));
  Q n = neg ((Q){0, -1, inf, 5}); union { float f; unsigned u; } z; z.f = n[0]; CHECK (z.u == 0x80000000u); CHECK (n[1] == 1 && n[2] == -inf && n[3] == -5);
  Q d = dv ((Q){1,2,3,4}, (Q){2,4,8,3}); CHECK (d[0] == .5f && d[1] == .5f && d[2] == .375f); NEAR (d[3], 4.f/3); P e = dvp ((P){1,-9}, (P){4,3}); CHECK (e[0] == .25f && e[1] == -3);
  Q h = half ((Q){1,2,3,3}); NEAR (h[0], .6f); NEAR (h[1], -.3f); NEAR (h[2], 9.3f); NEAR (h[3], 1.4f);
  static float f[12] = {0,1,2,3,4,5,6,7}; Q u = un1 (f + 1); CHECK (u[0] == 1 && u[3] == 4); un2 ((char *) f + 21, (Q){1,2,3,4}); float g; __builtin_memcpy (&g, (char *) f + 29, 4); CHECK (g == 3);
  QI i = ints ((QI){1,-2,3,4}, (QI){5,6,-70000000,8}); CHECK (i[0] == 18 && i[1] == (12 ^ -1) && i[2] == (-209999991 ^ 0) && i[3] == (36 ^ 1));
  CHECK (big (100) == 3 && big (7) == 3); CHECK (((unsigned) &gm & 15) == 0 && __alignof__ (M) == 16 && __alignof__ (A) == 16 && sizeof (A) == 80);
#ifdef __vfpu_enabled__
  NEAR (__builtin_vfpu_vsin_s (1), 1); NEAR (__builtin_vfpu_vcos_q ((Q){0,1,2,.5f})[2], -1); NEAR (__builtin_vfpu_vsqrt_p ((P){4,9})[1], 3); NEAR (__builtin_vfpu_vrsq_s (4), .5f); NEAR (__builtin_vfpu_vrcp_s (8), .125f);
  NEAR (__builtin_vfpu_vexp2_s (3), 8); NEAR (__builtin_vfpu_vlog2_s (8), 3); NEAR (__builtin_vfpu_vasin_s (1), 1); NEAR (__builtin_vfpu_vsat0_s (3), 1); NEAR (__builtin_vfpu_vsat1_s (-3), -1); NEAR (__builtin_vfpu_vsgn_s (-3), -1); NEAR (__builtin_vfpu_vocp_s (.25f), .75f);
  NEAR (__builtin_vfpu_vnsin_s (1), -1); NEAR (__builtin_vfpu_vnrcp_s (2), -.5f); NEAR (__builtin_vfpu_vrexp2_s (1), .5f); NEAR (__builtin_vfpu_vavg_q ((Q){1,2,3,4}), 2.5f);
  Q r = __builtin_vfpu_vrot_q (1.f / 3, 6); NEAR (r[2], .8660254f); NEAR (r[1], .5f); CHECK (r[0] == 0 && r[3] == 0); P q = __builtin_vfpu_vrot_p (1.f / 3, 16 + 4); NEAR (q[0], .8660254f); NEAR (q[1], -.5f);
  M m = {1,2,3,0,4,5,6,0,7,8,10,0,0,0,0,1}; Q w = __builtin_vfpu_vtfm3_t (m, (Q){1,1,1,9}, 0); CHECK (w[0] == 12 && w[1] == 15 && w[2] == 19); M mm = __builtin_vfpu_vmmul_t (m, m, 0); CHECK (mm[0] == 1 + 8 + 21 && mm[9] == 14 + 40 + 80);
#endif
  return bad;
}
