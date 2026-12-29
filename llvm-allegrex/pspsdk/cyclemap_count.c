// The part of cyclemap.c that is in the kernel: it runs each sequence with the counters of the processor around it.
//
// A sequence is run eight times without interrupts, and the shortest is kept: the first one fills the caches.
#include <pspmoduleinfo.h>
#include "cyclemap.h"

PSP_MODULE_INFO("cyclemap_count", 0x1000, 1, 0);

// run(code, counters, data, count): $a3 is the data, $t2 is 3, $t3 and the numbers of the FPU and the VFPU are 1.0, $f20 is 3.0.
// The sequence starts at a line of the cache, and may change every register but $s0 to $s7, $sp and $ra.
void run(void const * code, unsigned int volatile * counters, float * data, unsigned int * count);
__asm__(".text\n.set push\n.set noreorder\n.set noat\n.balign 64\n.globl run\nrun:\n"
        "addiu $sp, $sp, -32\nsw $ra, 0($sp)\nsw $s0, 4($sp)\nsw $s1, 8($sp)\nsw $s2, 12($sp)\nsw $s3, 16($sp)\nsw $s4, 20($sp)\nsw $s5, 24($sp)\n"
        "move $s0, $a0\nmove $s1, $a1\nmove $s2, $a3\nmove $a3, $a2\nli $s3, 1\nli $t2, 3\nli $t3, 0x3f800000\nli $t1, 0x40400000\n"
        "mtc1 $t3, $f1\nmtc1 $t3, $f2\nmtc1 $t3, $f3\nmtc1 $t1, $f20\nc.lt.s $f2, $f3\nmult $t2, $t2\n"
        ".irp c, 000,010,020,030,100,110,120,130,200,210,220,230,300,310,320,330,400,410,420,430,500,510,520,530,600,610,620,630,700,710,720,730\n"
        "vone.q C\\c\n.endr\nvcmp.q NE, C000, C100\nvsync\nmfv $t0, S000\nmflo $t0\n.rept 40\nnop\n.endr\n.balign 64\n"
        "mfc0 $s4, $9\nsw $s3, 0($s1)\nsync\njalr $s0\nnop\nsync\nsw $zero, 0($s1)\nsync\nmfc0 $s5, $9\n"
        "vsync\nmfv $t0, S000\nmflo $t0\nsubu $s5, $s5, $s4\nsw $s5, 0($s2)\n"
        "lw $ra, 0($sp)\nlw $s0, 4($sp)\nlw $s1, 8($sp)\nlw $s2, 12($sp)\nlw $s3, 16($sp)\nlw $s4, 20($sp)\nlw $s5, 24($sp)\njr $ra\naddiu $sp, $sp, 32\n.set pop");

static unsigned int volatile * const block = (unsigned int volatile *)0xbc400000;
static int const places[CYCLEMAP_COUNTERS] = { 0, 1, 2, 3, 4, 5, 6, 13, 14 };
static unsigned int large[8192] __attribute__((aligned(64)));  // Twice the cache of data
static unsigned int volatile unused;

static void measure(struct Work * w, int i)
{
    unsigned int volatile * counters = w->hardware ? block : &unused;
    unsigned int best[CYCLEMAP_COUNTERS], now[CYCLEMAP_COUNTERS] = { 0 }, before[CYCLEMAP_COUNTERS], sum = 0;
    for (int n = 0; n < 8; ++n)
    {
        for (int j = 0; j < 64; ++j) w->data[j] = 1.0f;
        if (w->sequences[i].cold) for (int j = 0; j < 8192; j += 16) sum += ((unsigned int volatile *)large)[j];
        if (w->hardware) for (int j = 1; j < CYCLEMAP_COUNTERS; ++j) { block[places[j]] = 0; before[j] = block[places[j]]; }  // Perhaps they cannot be written
        __asm__ volatile("sync");
        run(w->code + w->sequences[i].place, counters, w->data, &now[0]);
        if (w->hardware) for (int j = 1; j < CYCLEMAP_COUNTERS; ++j) now[j] = block[places[j]] - before[j];
        int const clock = w->hardware ? 2 : 0;
        if (!n || now[clock] < best[clock]) for (int j = 0; j < CYCLEMAP_COUNTERS; ++j) best[j] = now[j];
    }
    unused = sum;
    for (int j = 0; j < CYCLEMAP_COUNTERS; ++j) w->out[i][j] = best[j];
}

int module_start(unsigned int size, void * arguments)
{
    if (size != sizeof(struct Work *)) return 1;
    struct Work * w = *(struct Work **)arguments;
#define ALL ".irp r, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31\n"
    int moved = 0;
    for (unsigned int i = 0; i < w->count; ++i)
    {
        // The FPU and the VFPU for us, whatever the thread. The registers of the FPU are perhaps of another one.
        unsigned int fpu[32], interrupts, status, enabled = 0;
        __asm__ volatile("mfic %0, $0\nmtic $zero, $0\nmfc0 %1, $12\nli $t0, 0x60000000\nor $t0, $t0, %1\nmtc0 $t0, $12\n"
                         ".rept 8\nnop\n.endr" : "=&r"(interrupts), "=&r"(status) : : "t0", "memory");
        __asm__ volatile(ALL "swc1 $f\\r, \\r * 4(%0)\n.endr" : : "r"(fpu) : "memory");
        if (w->hardware) { enabled = block[0]; block[0] = 0; }
        measure(w, i);
        if (w->hardware) { moved |= w->out[i][2]; block[0] = enabled; }
        __asm__ volatile(ALL "lwc1 $f\\r, \\r * 4(%0)\n.endr" : : "r"(fpu) : "memory");
        __asm__ volatile("mtc0 %1, $12\n.rept 8\nnop\n.endr\nmtic %0, $0" : : "r"(interrupts), "r"(status) : "memory");
        if (w->hardware && !moved) { w->hardware = 0; i = ~0u; }  // Again, with Count only
    }
    return 0;
}
