/* psp_instrument.h: what libpspinstr.a gives to a program that GCC instruments. See README.md.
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

#ifndef PSP_INSTRUMENT_H
#define PSP_INSTRUMENT_H
#ifdef __cplusplus
extern "C" {
#endif

/* --coverage, -fprofile-generate: write the counters into a file, for psp-gcov-tool merge-stream. It is done at the end
   of the program, into psp_gcov_file; a program that never ends calls it itself. Returns 0, or an error of sceIo. */
int psp_gcov_dump(const char *file);
extern const char *psp_gcov_file;       /* "gcov.bin", in the folder of the program */

/* -finstrument-functions: write the time spent in each function, for report.py. Same rule. */
int psp_times_dump(const char *file);
void psp_times_reset(void);
extern const char *psp_times_file;      /* "times.txt" */

/* Where the messages about errors go: the standard error output, unless the program has its own function. */
void psp_instrument_message(const char *text);
/* What to do after an error that cannot be ignored: leave the program, unless it has its own function. */
void psp_instrument_stop(void);

/* How many errors were found so far. */
extern int psp_instrument_errors;

#ifdef __cplusplus
}
#endif
#endif
