/* A C++ exception that goes through a function which used M400 to M700. */
#include "t.h"
#include "v.h"
static float buf[16] __attribute__((aligned(16)));
NI void inner (M a, int n)
{
  asm volatile ("vmzero.q M400\n vmzero.q M700" ::: "C400","C410","C420","C430","C700","C710","C720","C730");
  if (n) throw n;
}
NI int middle (M a) { try { inner (a, 3); } catch (int i) { return i; } return 0; }
extern "C" void eh_init ();
int main ()
{
  eh_init ();
  for (int i = 0; i < 16; i++) buf[i] = i + 1;
  asm volatile ("lv.q C400,0(%0)\n lv.q C410,16(%0)\n lv.q C720,32(%0)\n lv.q C730,48(%0)" :: "r" (buf));
  int r = middle ((M){1,2,3});
  asm volatile ("sv.q C400,0(%0)\n sv.q C410,16(%0)\n sv.q C720,32(%0)\n sv.q C730,48(%0)" :: "r" (buf) : "memory");
  int bad = r != 3;
  for (int i = 0; i < 16; i++) bad += buf[i] != i + 1;
  return bad;
}
