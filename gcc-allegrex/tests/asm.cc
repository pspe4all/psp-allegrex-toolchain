/* The macros of the assembler, run: every lane of rows and columns. */
#include "t.h"
static int bad;
static float a[20] __attribute__((aligned(16))), o[8] __attribute__((aligned(16)));
#define NEAR(x,y) do { if (!(__builtin_fabsf ((x) - (y)) < 1e-5f)) { bad++; put ("BAD " #x "\n"); } } while (0)
int main ()
{
  for (int i = 0; i < 20; i++) a[i] = i + 1;
  asm volatile (".set push\n.set reorder\nulv.q C100,4(%0)\nsv.q C100,0(%1)\n.set pop" :: "r" (a), "r" (o) : "memory", "C100"); for (int i = 0; i < 4; i++) NEAR (o[i], i + 2);
  asm volatile (".set push\n.set reorder\nulv.q R201,12(%0)\nsv.q R201,0(%1)\n.set pop" :: "r" (a), "r" (o) : "memory", "C200", "C210", "C220", "C230"); for (int i = 0; i < 4; i++) NEAR (o[i], i + 4);
  asm volatile (".set push\n.set reorder\nlv.q C100,0(%0)\nlv.q R200,16(%0)\nvdiv.q R303,C100,R200\nsv.q R303,0(%1)\nvdiv.t C300,C101,R210\nsv.q C300,16(%1)\n.set pop" :: "r" (a), "r" (o) : "memory", "C100", "C110", "C120", "C130", "C200", "C210", "C220", "C230", "C300", "C310", "C320", "C330");
  for (int i = 0; i < 4; i++) NEAR (o[i], (i + 1) / (i + 5.f)); for (int i = 0; i < 3; i++) NEAR (o[4 + i], (i + 2) / (i + 6.f));
  asm volatile (".set push\n.set reorder\nlv.q C100,0(%0)\nusv.q C100,4(%1)\n.set pop" :: "r" (a), "r" (o) : "memory", "C100"); for (int i = 0; i < 4; i++) NEAR (o[i + 1], i + 1);
  asm volatile (".set push\n.set reorder\nlv.q C100,0(%0)\nsv.q C100,16(%1),wb\nvflush\nlv.q C110,0(%0)\nvadd.q C100,C100,C110\nsv.q C100,0(%1),wb\nlv.q C120,16(%1)\nvflush\nvsync\n.set pop" :: "r" (a), "r" (o) : "memory", "C100", "C110", "C120"); for (int i = 0; i < 4; i++) { NEAR (o[i], 2 * i + 2); NEAR (o[i + 4], i + 1); }
  return bad;
}
