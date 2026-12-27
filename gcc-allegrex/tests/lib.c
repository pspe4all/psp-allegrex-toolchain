#include "t.h"
int sceIoDevctl (const char *, unsigned, const void *, int, void *, int);
static char out[4096]; static int len;
void flush (void) { if (len) sceIoDevctl ("emulator:", 2, out, len, 0, 0); len = 0; }
void put (const char *s) { while (*s) { if (len == sizeof out) flush (); out[len++] = *s++; } }
void hex (unsigned x) { char b[10]; for (int i = 0; i < 8; i++) b[i] = "0123456789abcdef"[x >> (28 - 4 * i) & 15]; b[8] = ' '; b[9] = 0; put (b); }
void words (const char *n, const void *p, int c) { put (n); put (" "); for (int i = 0; i < c; i++) hex (((const unsigned *) p)[i]); put ("\n"); }
void *memcpy (void *d, const void *s, unsigned n) { char *a = d; const char *b = s; while (n--) *a++ = *b++; return d; }
void *memset (void *d, int c, unsigned n) { char *a = d; while (n--) *a++ = c; return d; }
void *memmove (void *d, const void *s, unsigned n) { char *a = d; const char *b = s; if (a < b) while (n--) *a++ = *b++; else while (n--) a[n] = b[n]; return d; }
int memcmp (const void *d, const void *s, unsigned n) { const unsigned char *a = d, *b = s; for (; n--; a++, b++) if (*a != *b) return *a - *b; return 0; }
unsigned strlen (const char *s) { unsigned n = 0; while (s[n]) n++; return n; }
void abort (void) { put ("abort\n"); flush (); sceKernelExitGame (); for (;;); }
void __run (void) { int r = main (); put (r ? "BAD\n" : "END\n"); flush (); }
