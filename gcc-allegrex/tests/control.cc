/* What common.sh leaves out: random numbers, control registers, and the ranges of the constants. */
#include "t.h"
#include "psp_vfpu.h"
static int bad;
#define CHECK(x) do { if (!(x)) { bad++; put ("BAD " #x "\n"); } } while (0)
extern "C" int main ()
{
  float a[2]; int k[2];
  for (int i = 0; i < 2; i++) {
    __builtin_vfpu_vrnds_s (1234); vfpu_v4 v = __builtin_vfpu_vrndf1_q (), w = __builtin_vfpu_vrndf2_t (); vfpu_v2 p = __builtin_vfpu_vrndf1_p ();
    for (int j = 0; j < 4; j++) { CHECK (v[j] >= 1 && v[j] < 2); if (j < 3) CHECK (w[j] >= 2 && w[j] < 4); }
    CHECK (v[0] != v[1] || v[1] != v[2]); CHECK (p[0] >= 1 && p[1] < 2);
    a[i] = v[0] + v[3] + w[2] + p[1]; float f = __builtin_vfpu_vrndi_s (); __builtin_memcpy (&k[i], &f, 4);
  }
  CHECK (a[0] == a[1]); CHECK (k[0] == k[1]);
  /* two calls are two numbers */
  float x = __builtin_vfpu_vrndf1_s (), y = __builtin_vfpu_vrndf1_s (); CHECK (x != y);
  __builtin_vfpu_mtvc (0x2a, 3); CHECK ((__builtin_vfpu_mfvc (3) & 63) == 0x2a);
  CHECK ((__builtin_vfpu_vcmp_q (2, (vfpu_v4){1,5,1,5}, (vfpu_v4){3,3,3,3}) & 63) == (1 + 4 + 16));
  return bad;
}
