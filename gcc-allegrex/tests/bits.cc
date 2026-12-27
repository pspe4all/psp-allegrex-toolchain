/* Fields inserted with masks (ins), and products and quotients by constants, against the same calculations with masks and
   numbers that the compiler cannot see. */
#include "t.h"
typedef unsigned u;
static int bad;
static void check (u x, u y, int form)
{
  if (x == y) return;
  if (bad++ < 5) { put ("BAD "); put (form < 10 ? "ins\n" : "div\n"); }
}
static volatile u all = ~0u;
static u values[] = {0, ~0u, 0x12345678, 0x89abcdef, 0x80000001, 0x5a5aa5a5};

#define F template<int P, int L> __attribute__((noinline)) u
#define M ((L == 32 ? ~0u : (1u << (L & 31)) - 1) << P)
F f0 (u a, u b) { return (a & ~M) | ((b << P) & M); }
F f1 (u a, u b) { return ((b & (M >> P)) << P) | (a & ~M); }
F f2 (u a, u b) { return (a & ~M) | (b & M); }
F f3 (u a, u b) { return (a & (M >> P)) | (b & ~(M >> P)); }
F f4 (u a, u b) { u r = (a & ~M) | ((a << P) & M); return r + b; }
F f5 (u a, u b, u *q) { *q = (a & ~M) | ((b << P) & M); return a ^ b; }
u g0 (u a, unsigned char b) { return (a & ~0xffu) | b; }
u g1 (u a, u b) { return (a & 0xffff) | b << 16; }
u g2 (u a, u b) { return (a & 0xff) | b << 8; }
u g3 (u a, u b) { return (a & ~0xffffu) | (unsigned short) b; }

template<int P, int L> void one ()
{
  u m = all; m = (L == 32 ? m : m >> (32 - L)) << P; u low = m >> P;
  for (u a : values) for (u b : values)
    {
      u q;
      check (f0<P, L> (a, b), (a & ~m) | ((b << P) & m), 0);
      check (f1<P, L> (a, b), (a & ~m) | ((b << P) & m), 1);
      check (f2<P, L> (a, b), (a & ~m) | (b & m), 2);
      check (f3<P, L> (a, b), (a & low) | (b & ~low), 3);
      check (f4<P, L> (a, b), ((a & ~m) | ((a << P) & m)) + b, 4);
      check (f5<P, L> (a, b, &q), a ^ b, 5); check (q, (a & ~m) | ((b << P) & m), 5);
    }
}
template<int P, int L> struct loop { static void run () { one<P, L> (); if constexpr (P + L < 32) loop<P, L + 1>::run (); else if constexpr (P < 31) loop<P + 1, 1>::run (); } };

template<int D> __attribute__((noinline)) int quo (int a) { return a / D; }
template<int D> __attribute__((noinline)) int rem (int a) { return a % D; }
template<int D> __attribute__((noinline)) u quou (u a) { return a / (u) D; }
template<int D> __attribute__((noinline)) int mul (int a) { return (int) ((u) a * (u) D); }
template<int D> struct number { static constexpr int value = D; };
template<int... D> void divs ()
{
  auto f = [] (auto d) {
    constexpr int N = decltype (d)::value; volatile int v = N; int n = v;
    for (u a : values) for (int k = -2; k < 3; k++)
      {
	int x = a + k; if (x == (int) 0x80000000) continue;
	int q, r; u qu, h;
	asm volatile ("div $0,%2,%3; mflo %0; mfhi %1" : "=r" (q), "=r" (r) : "r" (x), "r" (n) : "hi", "lo");
	asm volatile ("divu $0,%2,%3; mflo %0; mfhi %1" : "=r" (qu), "=r" (h) : "r" (x), "r" (n) : "hi", "lo");
	check (quo<N> (x), q, 10); check (rem<N> (x), r, 10); check (quou<N> (x), qu, 10);
	asm volatile ("mult %1,%2; mflo %0" : "=r" (h) : "r" (x), "r" (n) : "hi", "lo"); check (mul<N> (x), h, 10);
      }
  };
  (f (number<D> ()), ...);
}
extern "C" int main ()
{
  loop<0, 1>::run ();
  for (u a : values) for (u b : values)
    {
      u m = all;
      check (g0 (a, b), (a & (m << 8)) | (b & (m >> 24)), 6); check (g1 (a, b), (a & (m >> 16)) | b << 16, 7);
      check (g2 (a, b), (a & (m >> 24)) | b << 8, 8); check (g3 (a, b), (a & (m << 16)) | (b & (m >> 16)), 9);
    }
  divs<3, 5, 7, 10, 12, 100, 125, 641, 1000, 1000003, 0x7fffffff, -3, -7, -10, -1000> ();
  return bad;
}
