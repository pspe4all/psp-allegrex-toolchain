/* common.c: messages and files of libpspinstr.a.
 *
 * Copyright (c) 2026, the authors of pspe4all.
 *
 * Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
 * following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following
 *    disclaimer in the documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
 * INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <stdarg.h>
#include <string.h>
#include "internal.h"

int psp_instrument_errors;

__attribute__((weak)) void psp_instrument_message(const char *text) { sceIoWrite(2, text, strlen(text)); }
__attribute__((weak)) void psp_instrument_stop(void) { sceKernelExitGame(); for (;;) sceKernelSleepThread(); }

/* A pointer below 256 is the letter of a format: x or d, for the number that follows. */
void psp_say(const char *text, ...)
{
    char line[320]; int n = 0; va_list a; va_start(a, text);
    for (const char *t = text; t; t = va_arg(a, const char *)) {
        char digits[12]; const char *s = t;
        if ((unsigned)t < 256) {
            unsigned v = va_arg(a, unsigned), base = (unsigned)t == 'x' ? 16 : 10; int i = 11, minus = base == 10 && (int)v < 0;
            if (minus) v = -v;
            digits[i] = 0;
            do digits[--i] = "0123456789abcdef"[v % base]; while (v /= base);
            if (minus) digits[--i] = '-';
            s = digits + i;
        }
        while (*s && n < (int)sizeof line - 1) line[n++] = *s++;
    }
    va_end(a); line[n] = 0; psp_instrument_message(line);
}

int psp_out_open(PspOut *o, const char *file)
{
    o->fd = sceIoOpen(file, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777); o->length = o->error = 0;
    return o->fd < 0 ? o->fd : 0;
}
static void flush(PspOut *o)
{
    if (o->length && !o->error) { int r = sceIoWrite(o->fd, o->data, o->length); if (r != o->length) o->error = r < 0 ? r : -1; }
    o->length = 0;
}
void psp_out(PspOut *o, const void *data, unsigned size)
{
    const char *p = data;
    while (size) {
        unsigned n = sizeof o->data - o->length; if (n > size) n = size;
        memcpy(o->data + o->length, p, n); o->length += n; p += n; size -= n;
        if (o->length == sizeof o->data) flush(o);
    }
}
int psp_out_close(PspOut *o) { flush(o); int r = sceIoClose(o->fd); return o->error ? o->error : r < 0 ? r : 0; }
