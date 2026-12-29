/* times.c: the time spent in each function, for -finstrument-functions.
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

#include <string.h>
#include "internal.h"

enum { FUNCTIONS = 4096, THREADS = 32, DEPTH = 256 };       /* powers of 2 for the first one */
typedef struct { void *address; unsigned calls, active; unsigned long long total, self; } Function;
typedef struct { Function *function; unsigned start, inside, stack; } Call;
typedef struct { SceUID id; int depth; Call call[DEPTH]; } Thread;
static Function functions[FUNCTIONS];
static Thread threads[THREADS];
static int used, lost, stopped;
const char *psp_times_file __attribute__((weak)) = "times.txt";

static Function *find(void *address)
{
    unsigned i = ((unsigned)address >> 2) * 2654435761u >> 20;
    for (;; i = (i + 1) & (FUNCTIONS - 1)) {
        if (functions[i].address == address) return functions + i;
        if (!functions[i].address) break;
    }
    if (used >= FUNCTIONS - 1) return 0;
    used++; functions[i].address = address; return functions + i;
}
static Thread *current(void)
{
    SceUID id = sceKernelGetThreadId();
    for (int i = 0; i < THREADS; i++) {
        if (threads[i].id == id) return threads + i;
        if (!threads[i].id) { threads[i].id = id; return threads + i; }
    }
    return 0;
}

static void leave(Thread *t, unsigned now)
{
    if (--t->depth >= DEPTH) return;
    Call *c = t->call + t->depth; unsigned time = now - c->start;
    if (c->function) {
        c->function->self += time > c->inside ? time - c->inside : 0;
        if (!--c->function->active) c->function->total += time;      /* a function that calls itself counts once */
    }
    if (t->depth) t->call[t->depth - 1].inside += time;
}
void __cyg_profile_func_enter(void *function, void *caller)
{
    (void)caller; if (stopped) return;
    int state = sceKernelCpuSuspendIntr(); unsigned stack = (unsigned)__builtin_frame_address(0);
    Thread *t = current(); Function *f = t ? find(function) : 0;
    /* A function that still runs is higher in the stack: the others were left by longjmp, or by a thread that ended. One
       left by longjmp may be missed, if the next function takes more stack; it then lasts until the end of its caller. */
    if (t) while (t->depth > 0 && t->depth <= DEPTH && t->call[t->depth - 1].stack <= stack) leave(t, sceKernelGetSystemTimeLow());
    if (!f) lost++;
    if (t) {
        if (t->depth < DEPTH) { Call *c = t->call + t->depth; c->function = f; c->inside = 0; c->stack = stack; if (f) f->calls++, f->active++; }
        else lost++;
        if (t->depth++ < DEPTH) t->call[t->depth - 1].start = sceKernelGetSystemTimeLow();
    }
    sceKernelCpuResumeIntr(state);
}
void __cyg_profile_func_exit(void *function, void *caller)
{
    (void)caller; if (stopped) return;
    int state = sceKernelCpuSuspendIntr();
    unsigned now = sceKernelGetSystemTimeLow(); Thread *t = current();
    if (t && t->depth > 0) {
        int d = t->depth;                                            /* longjmp skips the end of some functions */
        if (d <= DEPTH) while (d && !(t->call[d - 1].function && t->call[d - 1].function->address == function)) d--;
        if (d) { while (t->depth > d) leave(t, now); leave(t, now); }
    }
    sceKernelCpuResumeIntr(state);
}

void psp_times_reset(void)
{
    int state = sceKernelCpuSuspendIntr(); unsigned now = sceKernelGetSystemTimeLow();
    for (int i = 0; i < FUNCTIONS; i++) functions[i].calls = 0, functions[i].total = functions[i].self = 0;
    for (int i = 0; i < THREADS; i++) for (int j = 0; j < threads[i].depth && j < DEPTH; j++) threads[i].call[j].start = now, threads[i].call[j].inside = 0;
    lost = 0; sceKernelCpuResumeIntr(state);
}
static void number(PspOut *o, unsigned long long v)
{
    char b[24]; int i = sizeof b; b[--i] = ' ';
    do b[--i] = '0' + v % 10; while (v /= 10);
    psp_out(o, b + i, sizeof b - i);
}
int psp_times_dump(const char *file)
{
    static PspOut o; int r; stopped = 1;
    if ((r = psp_out_open(&o, file)) < 0) { stopped = 0; psp_say("times: cannot write ", file, ", error 0x", 'x', r, "\n", NULL); return r; }
    /* The first line tells report.py where the program was loaded. */
    number(&o, (unsigned)psp_times_dump); number(&o, lost); psp_out(&o, "\n", 1);
    for (int i = 0; i < FUNCTIONS; i++) if (functions[i].calls) {
        number(&o, (unsigned)functions[i].address); number(&o, functions[i].calls); number(&o, functions[i].total); number(&o, functions[i].self);
        psp_out(&o, "\n", 1);
    }
    r = psp_out_close(&o); stopped = 0; return r;
}
static __attribute__((destructor)) void end(void) { if (used) psp_times_dump(psp_times_file); }
