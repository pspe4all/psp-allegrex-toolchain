/* coverage.c: the counters of --coverage and -fprofile-generate, written as one stream for psp-gcov-tool.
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

#include <gcov.h>
#include <stdlib.h>
#include "internal.h"

/* The beginning of struct gcov_info of libgcov.h, which GCC does not install. */
struct head { unsigned version; struct head *next; };
static struct head *files;
static int written;
const char *psp_gcov_file __attribute__((weak)) = "gcov.bin";

/* These two take the place of those of libgcov.a, which do nothing without a C library. */
void __gcov_init(struct gcov_info *info)
{
    struct head *h = (struct head *)info;
    if (!h->version) return;
    h->next = files; files = h;
}
void __gcov_exit(void) { if (!written && files) psp_gcov_dump(psp_gcov_file); }

/* GCC names it in the counters; psp-gcov-tool does the merging, on the PC. */
void __gcov_merge_time_profile(long long *counters, unsigned n) { (void)counters; (void)n; }

static void out(const void *data, unsigned size, void *o) { psp_out(o, data, size); }
static void name(const char *file, void *o) { __gcov_filename_to_gcfn(file, out, o); }
static void *alloc(unsigned size, void *o) { (void)o; return malloc(size); }

int psp_gcov_dump(const char *file)
{
    static PspOut o; int r = psp_out_open(&o, file);
    written = 1;
    if (r < 0) { psp_say("gcov: cannot write ", file, ", error 0x", 'x', r, "\n", NULL); return r; }
    for (struct head *h = files; h; h = h->next) __gcov_info_to_gcda((struct gcov_info *)h, name, out, alloc, &o);
    return psp_out_close(&o);
}
