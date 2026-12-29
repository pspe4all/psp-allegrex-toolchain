// The emulator does not show the standard output: this does.
#include <stdarg.h>
#include <stdio.h>
#include <pspiofilemgr.h>
static void say (const char *format, ...)
{
  char t[400]; va_list a; va_start (a, format); int n = vsnprintf (t, sizeof t, format, a); va_end (a);
  sceIoDevctl ("emulator:", 2, t, n, 0, 0);
}
