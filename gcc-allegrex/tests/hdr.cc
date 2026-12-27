/* The shared header, against plain C. */
#include "t.h"
#include "psp_vfpu.h"
#ifndef NI
#define NI __attribute__((noipa))
#endif
static int bad;
#define NEAR(x,y) do { if (!(__builtin_fabsf ((x) - (y)) < 2e-5f)) { bad++; put ("BAD " #x "\n"); } } while (0)
typedef vfpu_v2 V2; typedef vfpu_v4 V; typedef vfpu_m4 M;
NI V tp (M m, V v) { return vfpu_transform_point (m, v); } NI M mul (M a, M b) { return vfpu_mul4 (a, b); }
extern "C" int main ()
{
  V a = {1,2,3,4}, b = {5,-6,7,8}; float s = 0, t = 0; for (int i = 0; i < 4; i++) { s += a[i] * b[i]; if (i < 3) t += a[i] * b[i]; }
  NEAR (vfpu_dot4 (a, b), s); NEAR (vfpu_dot3 (a, b), t); NEAR (vfpu_dot2 ((V2){1,2}, (V2){3,4}), 11); NEAR (vfpu_sum4 (b), 14);
  V c = vfpu_cross (a, b); NEAR (c[0], 14 + 18); NEAR (c[1], 15 - 7); NEAR (c[2], -6 - 10);
  /* (1i+2j+3k+4)(5i-6j+7k+8) */
  V q = vfpu_quaternion_mul (a, b); NEAR (q[0], 4*5 + 1*8 + 2*7 + 3*6); NEAR (q[1], 4*-6 - 1*7 + 2*8 + 3*5); NEAR (q[2], 4*7 - 1*6 - 2*5 + 3*8); NEAR (q[3], 4*8 - 5 + 12 - 21);
  NEAR (vfpu_length3 ((V){2,3,6}), 7); V n = vfpu_normalize3 ((V){2,3,6}); NEAR (n[0], 2.f/7); NEAR (n[2], 6.f/7);
  M m, o; for (int i = 0; i < 16; i++) m[i] = i * i % 7, o[i] = i * 5 % 11 - 4;
  M p = mul (m, o), r = vfpu_transpose4 (m), z = vfpu_scale4 (m, 3), id = vfpu_mul4 (vfpu_identity4 (), m);
  for (int k = 0; k < 4; k++) for (int j = 0; j < 4; j++) { float w = 0; for (int i = 0; i < 4; i++) w += m[4 * i + j] * o[4 * k + i]; NEAR (p[4 * k + j], w); NEAR (r[4 * k + j], m[4 * j + k]); NEAR (z[4 * k + j], 3 * m[4 * k + j]); NEAR (id[4 * k + j], m[4 * k + j]); }
  V x = vfpu_transform4 (m, a), y = tp (m, a), u = vfpu_transform3 (m, a);
  for (int j = 0; j < 4; j++) { float w = 0; for (int i = 0; i < 3; i++) w += m[4 * i + j] * a[i]; NEAR (x[j], w + 4 * m[12 + j]); NEAR (y[j], w + m[12 + j]); if (j < 3) NEAR (u[j], w); NEAR (vfpu_row4 (m, 2)[j], m[4 * j + 2]); NEAR (vfpu_column4 (m, 1)[j], m[4 + j]); }
  M k = vfpu_set_row4 (m, a, 1); k = vfpu_set_column4 (k, b, 3); NEAR (k[1], 1); NEAR (k[9], 3); NEAR (k[13], -6); NEAR (k[8], m[8]);
  M f = vfpu_columns4 (a, b, a, b); NEAR (f[5], -6); NEAR (f[11], 4);
  return bad;
}
