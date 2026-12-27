#include "v.h"
Q add (Q a, Q b) { return a + b; }
Q madd (Q a, Q b, Q c) { return a * b + c; }
float dot (Q a, Q b) { return dotq (a, b); }
Q dup (float s) { return (Q){s,s,s,s}; }
Q scale (Q a, float s) { return a * s; }
M mul (M a, M b) { return mmul (a, b); }
M mul_t (M a, M b) { return mmul (trn (a), b); }
Q xf (M m, Q v) { return tfm4 (m, v); }
Q xf_t (M m, Q v) { return tfm4 (trn (m), v); }
void array (Q *out, const Q *in, const M *m, int n) { M k = *m; for (int i = 0; i < n; i++) out[i] = tfm4 (k, in[i]); }
Q max4 (Q a, Q b) { return a > b ? a : b; }
Q sel (Q a, Q b, Q c, Q d) { return a < b ? c : d; }
Q swz (Q a) { return __builtin_shuffle (a, (QI){3,2,1,0}); }
Q two (Q a, Q b) { return __builtin_shuffle (a, b, (QI){0,5,2,7}); }
Q cst (Q a) { return a * (Q){1,2,3,0.5f}; }
Q lit (Q a) { return a * (Q){1.1f,2,3,0.5f}; }
M idt (void) { return (M){1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1}; }
float lane (Q a) { return a[2]; }
Q ins (Q a, float b) { a[1] = b; return a; }
P pair (P a, P b) { return a * b - a; }
void loadp (P *o, P *a, P *b) { *o = *a + *b; }
Q neg (Q a, Q b) { return a - -b; }
struct S { int x; Q q; float f; };
float field (S *s) { s->q += s->q; return s->f; }
extern "C" void ext (); 
Q across (Q a) { ext (); return a + a; }
float plain (float a, float b) { return a * b + a; }
M rowcol (M m) { return setr4 (m, getc4 (m, 1), 2); }
#ifdef __vfpu_enabled__
Q rot (float a) { return __builtin_vfpu_vrot_q (a, 6); }
#endif
void vec (float *__restrict a, float *__restrict b, int n) { for (int i = 0; i < n; i++) a[i] = a[i] * b[i] + 1; }
bool any (P a) { return a[0] < a[1]; }
