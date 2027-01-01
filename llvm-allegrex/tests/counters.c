// The loops that have a pointer and a counter, and more than one way out
#include "test.h"

#define ROUNDS 300
#define SIZE 24

NOINLINE void sort(s32 * v, s32 n) { for (s32 i = 1; i < n; ++i) { s32 const k = v[i]; s32 j; for (j = i; j > 0 && v[j - 1] > k; --j) v[j] = v[j - 1]; v[j] = k; } }
NOINLINE void sort_from(s32 * v, s32 n) { for (s32 i = 1; i < n; ++i) { s32 const k = v[i]; s32 j; for (j = i - 1; j >= 0 && v[j] > k; --j) v[j + 1] = v[j]; v[j + 1] = k; } }
NOINLINE void insert(s32 * v, s32 i, s32 k) { s32 j; for (j = i; j > 0 && v[j - 1] > k; --j) v[j] = v[j - 1]; v[j] = k; }
NOINLINE s32 find(s32 const * v, s32 n, s32 k) { s32 i; for (i = 0; i < n; ++i) if (v[i] == k) break; return i; }
NOINLINE s32 const * place(s32 const * v, s32 n, s32 k) { s32 i; for (i = 0; i < n; ++i) if (v[i] == k) break; return &v[i]; }
NOINLINE s32 const * place_from(s32 const * v, s32 i, s32 n, s32 k) { for (; i < n; ++i) if (v[i] == k) break; return &v[i]; }
NOINLINE s32 const * after(s32 const * v, s32 n, s32 k) { s32 i; for (i = 0; i < n; ++i) if (v[i] == k) return &v[i + 1]; return v; }
NOINLINE s32 has(s16 const * v, s32 n, s32 k) { for (s32 i = 0; i < n; ++i) if (v[i] == k) return 1; return 0; }
NOINLINE s32 has_last(s8 const * v, s32 n, s32 k) { for (s32 i = n; i-- > 0;) if (v[i] == k) return 1; return 0; }
NOINLINE s32 has_volatile(s32 const volatile * v, s32 n, s32 k) { for (s32 i = 0; i < n; ++i) if (v[i] == k) return 1; return 0; }
NOINLINE s32 has_every(s32 const * v, u32 n, u32 step, s32 k) { for (u32 i = 0; i < n; i += step) if (v[i] == k) return 1; return 0; }
NOINLINE s32 has_third(s32 const * v, s32 n, s32 k) { for (s32 i = 0; i < n; i += 3) if (v[i] == k) return 1; return 0; }
NOINLINE s32 same(u8 const * a, u8 const * b, s32 n) { for (s32 i = 0; i < n; ++i) if (a[i] != b[i]) return 0; return 1; }
NOINLINE s32 order(u8 const * a, u8 const * b, u32 n) { for (; n; --n, ++a, ++b) if (*a != *b) return *a - *b; return 0; }
NOINLINE void clear_last(s32 * v, s32 n) { s32 i; for (i = n - 1; i >= 0; --i) if (v[i] > 0) break; if (i >= 0) v[i] = 0; }
NOINLINE u32 copy_until(u8 * to, u8 const * from, u32 n, u8 stop) { u32 i; for (i = 0; i < n; ++i) { if (from[i] == stop) break; to[i] = from[i]; } to[i] = 0; return to[0]; }
NOINLINE s32 two(s32 const * a, s32 const * b, s32 n) { for (s32 i = 0; i < n; ++i) { if (a[i] > 5) return 1; if (b[n - 1 - i] < -5) return 2; } return 3; }
NOINLINE s32 field_of(struct { s32 key; s16 a, b; } const * v, s32 n, s32 k) { s32 i; for (i = 0; i < n; ++i) if (v[i].key == k) break; return i == n ? -1 : v[i].a * 3 + v[i].b; }
NOINLINE s32 rows(s32 const (*m)[4], s32 k) { s32 h = 0; for (s32 i = 0; i < 6; ++i) { s32 j; for (j = 0; j < 4; ++j) if (m[i][j] == k) break; h = h * 5 + j; } return h; }

void test(void)
{
    u32 h[6] = { 0 };
    for (u32 r = 0; r < ROUNDS; ++r)
    {
        s32 v[SIZE + 1], w[SIZE + 1];
        u32 const mask = r & 1 ? 15 : 0xFFFF;
        s32 const n = (s32)(next() % SIZE), k = (s32)(next() & mask) - 8;
        for (s32 i = 0; i <= SIZE; ++i) { v[i] = (s32)(next() & mask) - 8; w[i] = v[i]; }
        h[0] = mix(mix(mix(h[0], (u32)find(v, n, k)), (u32)(place(v, n, k) - v)), (u32)(place_from(v, n / 2, n, k) - v));
        h[0] = mix(h[0], (u32)(after(v, n, k) - v));
        h[1] = mix(mix(mix(h[1], (u32)has((s16 const *)v, n * 2, k)), (u32)has_last((s8 const *)v, n * 4, k)), (u32)has_volatile(v, n, k));
        h[1] = mix(mix(mix(h[1], (u32)has_every(v, (u32)n, r % 3 + 1, k)), (u32)has_third(v, n, k)), (u32)two(v, w, n));
        h[2] = mix(mix(h[2], (u32)field_of((void const *)v, n / 2, k)), (u32)rows((s32 const (*)[4])v, k));
        sort(v, n);
        insert(v, n, k);
        sort_from(w, n + 1);
        h[3] = mix(mix(h[3], (u32)same((u8 const *)v, (u8 const *)w, n * 4)), (u32)order((u8 const *)v, (u8 const *)w, (u32)n * 4));
        clear_last(v, n);
        for (s32 i = 0; i <= SIZE; ++i) h[4] = mix(mix(h[4], (u32)v[i]), (u32)w[i]);
        h[5] = mix(h[5], copy_until((u8 *)v, (u8 const *)w, (u32)n * 4, (u8)k));
        for (s32 i = 0; i <= SIZE; ++i) h[5] = mix(h[5], (u32)v[i]);
    }
    char const * const names[] = { "find", "has", "struct", "same", "sort", "copy" };
    for (u32 i = 0; i < 6; ++i) put(names[i], h[i]);
}
