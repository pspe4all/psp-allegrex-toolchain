#include <stdio.h>
extern "C" void words (const char *n, const void *p, int c) { printf ("%s ", n); for (int i = 0; i < c; i++) printf ("%08x ", ((const unsigned *) p)[i]); printf ("\n"); }
