/* The code of these functions must not grow: "// N" gives the most instructions that each may have, jr included. */
#include "psp_vfpu.h"
typedef unsigned u; typedef vfpu_v4 Q; typedef vfpu_m4 M; typedef vfpu_v4i QI;
#define SH __builtin_shuffle
extern "C" {
u rgb (u r, u g, u b) { return (r & 255) | (g & 255) << 8 | (b & 255) << 16; } // 4
u rgba (u r, u g, u b, u a) { return (r & 255) | (g & 255) << 8 | (b & 255) << 16 | a << 24; } // 5
u to565 (u c) { return (c >> 3 & 31) | (c >> 10 & 63) << 5 | (c >> 19 & 31) << 11; } // 6
u to8888 (u c) { return (c & 31) << 3 | (c >> 5 & 31) << 11 | (c >> 10 & 31) << 19 | 0xff000000; } // 7
u swap_red_blue (u c) { return (c & 0xff00ff00) | (c >> 16 & 255) | (c & 255) << 16; } // 5
u bytes (const unsigned char *p) { return p[2] | p[0] << 8 | p[1] << 16 | 255u << 24; } // 8
M rows (Q a, Q b, Q c, Q d) { M m = {}; m = vfpu_set_row4 (m, a + b, 0); m = vfpu_set_row4 (m, b - c, 1); m = vfpu_set_row4 (m, c + d, 2); return vfpu_set_row4 (m, d - a, 3); } // 6
M one_row (M m, Q v) { return vfpu_set_row4 (m, v + v, 2); } // 2
M load_rows (const Q *p) { M m = {}; m = vfpu_set_row4 (m, p[0], 0); m = vfpu_set_row4 (m, p[1], 1); m = vfpu_set_row4 (m, p[2], 2); return vfpu_set_row4 (m, p[3], 3); } // 5
Q read_rows (M m, Q v) { return vfpu_row4 (m, 1) * v + vfpu_row4 (m, 2); } // 3
void columns (const Q *p, Q *q) { M m = vfpu_columns4 (p[0], p[1], p[2], p[3]); q[0] = vfpu_row4 (m, 0); q[1] = vfpu_row4 (m, 1); q[2] = vfpu_row4 (m, 2); q[3] = vfpu_row4 (m, 3); } // 9
void lanes (Q *p) { Q a = p[0], b = p[1], c = p[2], d = p[3]; p[0] = (Q) { a[0], b[0], c[0], d[0] }; p[1] = (Q) { a[1], b[1], c[1], d[1] }; p[2] = (Q) { a[2], b[2], c[2], d[2] }; p[3] = (Q) { a[3], b[3], c[3], d[3] }; } // 9
void shuffles (Q *p) { QI l = { 0, 4, 1, 5 }, h = { 2, 6, 3, 7 }; Q a = SH (p[0], p[2], l), b = SH (p[1], p[3], l), c = SH (p[0], p[2], h), d = SH (p[1], p[3], h); p[0] = SH (a, b, l); p[1] = SH (a, b, h); p[2] = SH (c, d, l); p[3] = SH (c, d, h); } // 9
Q xyz (const Q *p, Q s) { Q a = p[0], b = p[1], c = p[2], d = p[3]; Q x = { a[0], b[0], c[0], d[0] }, y = { a[1], b[1], c[1], d[1] }, z = { a[2], b[2], c[2], d[2] }; return x * s[0] + y * s[1] + z * s[2]; } // 16
Q across (Q a, Q b, Q c, Q d) { Q r = { d[2], b[2], a[2], c[2] }; return r + a; } // 4
Q conjugate (Q q) { return vfpu_set4 (-q[0], -q[1], -q[2], q[3]); } // 4
Q signed_lanes (Q q) { return vfpu_set4 (q[3], q[2], -q[1], -q[0]); } // 4
Q constants (Q q) { return vfpu_set4 (q[1], 0, -q[2], 1); } // 4
Q one_lane (Q a, Q b) { a[3] = b[3]; return a; } // 2
Q one_lane_shuffle (Q a, Q b) { return SH (a, b, (QI) { 0, 1, 2, 7 }); } // 2
float dot3 (const float *p, Q b) { return vfpu_dot3 (vfpu_load3 (p), b); } // 7
void minus (float *r, Q a) { *r = -vfpu_dot4 (a, a); } // 4
int is_zero (Q a, int x) { return vfpu_dot3 (a, a) == 0 ? x : 7; } // 8
Q between (Q a, Q b) { return a * (vfpu_dot4 (a, b) * 2 - 1); } // 6
Q unit_or_zero (Q a) { float d = vfpu_dot4 (a, a); return a * (d == 0 ? 0 : vfpu_rsqrt (d)); } // 8
M new_column (M m, Q a, Q b) { return vfpu_set_column4 (m, a + b, 3); } // 2
struct Node { Node *next; int key; }; void fill (Node *, int);
int walk (int key, int n) { Node e[8]; fill (e, n); Node *p; for (p = e; p; p = p->next) if (p->key == key) break; return p ? 1 : 2; } // 22
u sum_bits (const float *p, const float *e) { float s = 0; do s += *p++; while (p != e); union { float f; u i; } x; x.f = s; return x.i; } // 7
}
