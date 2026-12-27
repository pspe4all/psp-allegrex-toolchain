/* Types and functions of the tests; on a host, the functions of the VFPU are in plain C. */
typedef float P __attribute__((vector_size(8)));
typedef float Q __attribute__((vector_size(16)));
typedef float M __attribute__((vector_size(64)));
typedef int PI __attribute__((vector_size(8)));
typedef int QI __attribute__((vector_size(16)));
#define NI __attribute__((noinline,noclone,noipa))
#ifdef __vfpu_enabled__
#define dotq __builtin_vfpu_vdot_q
#define dott __builtin_vfpu_vdot_t
#define dotp __builtin_vfpu_vdot_p
#define hdpq __builtin_vfpu_vhdp_q
#define fadq __builtin_vfpu_vfad_q
#define fadp __builtin_vfpu_vfad_p
static inline M mmul (M a, M b) { return __builtin_vfpu_vmmul_q (a, b, 0); }
static inline Q tfm4 (M a, Q b) { return __builtin_vfpu_vtfm4_q (a, b, 0); }
static inline Q htfm4 (M a, Q b) { return __builtin_vfpu_vhtfm4_q (a, b, 0); }
#define mscl __builtin_vfpu_vmscl_q
#define getc4(...) __builtin_vfpu_mgetc_q (__VA_ARGS__)
#define getr4(...) __builtin_vfpu_mgetr_q (__VA_ARGS__)
#define setc4(...) __builtin_vfpu_msetc_q (__VA_ARGS__)
#define setr4(...) __builtin_vfpu_msetr_q (__VA_ARGS__)
#define mset4 __builtin_vfpu_mset_q
static inline Q crs (Q a, Q b) { Q r = __builtin_vfpu_vcrsp_t (a, b); r[3] = 0; return r; }
static inline Q qmul (Q a, Q b) { return __builtin_vfpu_vqmul_q (a, b); }
#else
static inline float dotq (Q a, Q b) { return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]+a[3]*b[3]; }
static inline float dott (Q a, Q b) { return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]; }
static inline float dotp (P a, P b) { return a[0]*b[0]+a[1]*b[1]; }
static inline float hdpq (Q a, Q b) { return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]+b[3]; }
static inline float fadq (Q a) { return a[0]+a[1]+a[2]+a[3]; }
static inline float fadp (P a) { return a[0]+a[1]; }
static inline M mmul (M a, M b) { M r; for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) { float s = 0; for (int k = 0; k < 4; k++) s += a[4*k+i]*b[4*j+k]; r[4*j+i] = s; } return r; }
static inline Q tfm4 (M a, Q v) { Q r; for (int i = 0; i < 4; i++) r[i] = a[i]*v[0]+a[4+i]*v[1]+a[8+i]*v[2]+a[12+i]*v[3]; return r; }
static inline Q htfm4 (M a, Q v) { Q r; for (int i = 0; i < 4; i++) r[i] = a[i]*v[0]+a[4+i]*v[1]+a[8+i]*v[2]+a[12+i]; return r; }
static inline M mscl (M a, float s) { return a * s; }
static inline Q getc4 (M m, int c) { Q r = { m[4*c], m[4*c+1], m[4*c+2], m[4*c+3] }; return r; }
static inline Q getr4 (M m, int c) { Q r = { m[c], m[c+4], m[c+8], m[c+12] }; return r; }
static inline M setc4 (M m, Q v, int c) { for (int i = 0; i < 4; i++) m[4*c+i] = v[i]; return m; }
static inline M setr4 (M m, Q v, int c) { for (int i = 0; i < 4; i++) m[4*i+c] = v[i]; return m; }
static inline M mset4 (Q a, Q b, Q c, Q d) { M m; for (int i = 0; i < 4; i++) m[i] = a[i], m[4+i] = b[i], m[8+i] = c[i], m[12+i] = d[i]; return m; }
static inline Q crs (Q a, Q b) { Q r = { a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0], 0 }; return r; }
static inline Q qmul (Q a, Q b) { Q r = { a[0]*b[3]+a[1]*b[2]-a[2]*b[1]+a[3]*b[0], -a[0]*b[2]+a[1]*b[3]+a[2]*b[0]+a[3]*b[1], a[0]*b[1]-a[1]*b[0]+a[2]*b[3]+a[3]*b[2], -a[0]*b[0]-a[1]*b[1]-a[2]*b[2]+a[3]*b[3] }; return r; }
#endif
static inline M trn (M m) { return __builtin_shuffle (m, (__typeof__ (m < m)) { 0,4,8,12,1,5,9,13,2,6,10,14,3,7,11,15 }); }
/* Small whole numbers again, so that every sum of products is exact. */
static inline Q smq (Q a) { Q l = { -99,-99,-99,-99 }, h = { 99,99,99,99 }; a = a < l ? l : a; a = a > h ? h : a; return __builtin_convertvector (__builtin_convertvector (a, QI), Q); }
static inline P smp (P a) { P l = { -99,-99 }, h = { 99,99 }; a = a < l ? l : a; a = a > h ? h : a; return __builtin_convertvector (__builtin_convertvector (a, PI), P); }
static inline float sms (float a) { a = a < -99 ? -99 : a > 99 ? 99 : a; return (float) (int) a; }
static inline M smm (M m) { return mset4 (smq (getc4 (m,0)), smq (getc4 (m,1)), smq (getc4 (m,2)), smq (getc4 (m,3))); }
