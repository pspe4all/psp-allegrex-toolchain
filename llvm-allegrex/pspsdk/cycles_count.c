// The part of cycles.c that is in the kernel: only there can a program read Count, that counts the cycles of the processor.
//
// Each test reads Count, runs its instructions, and reads it again, without interrupts. It is done 20 times and the shortest
// is kept: the first one fills the caches. What two readings cost with nothing between them is taken away.
#include <pspmoduleinfo.h>
#include "cycles.h"

PSP_MODULE_INFO("cycles_count", 0x1000, 1, 0);

// \r is another register in each copy: the FPU waits before it writes twice in the same one. $a3 is the address of the
// numbers, and the first of the numbers is this address. In a chain each copy waits for the one before it.
#define F ".irp r, 4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19"
#define V ".irp r, 400,410,420,430,500,510,520,530,600,610,620,630,700,710,720,730"
#define TESTS \
    T(nop,          F, "nop", 1) \
    T(addu,         F, "addu $t1, $t2, $t2", 1) \
    T(addu_chain,   F, "addu $t1, $t1, $t2", 1) \
    T(lw,           F, "lw $t1, 0($a3)", 1) \
    T(lw_chain,     F, "lw $a3, 0($a3)", 0) \
    T(lw_addu,      F, "lw $t1, 0($a3); addu $t2, $t1, $t1", 0) \
    T(sw,           F, "sw $t2, 64($a3)", 1) \
    T(mult_mflo,    F, "mult $t2, $t2; mflo $t1", 0) \
    T(madd,         F, "madd $t2, $t2", 0) \
    T(div_mflo,     F, "div $zero, $t2, $t2; mflo $t1", 0) \
    T(add_s,        F, "add.s $f\\r, $f2, $f3", 1) \
    T(add_s_same,   F, "add.s $f1, $f2, $f3", 0) \
    T(add_s_chain,  F, "add.s $f1, $f1, $f3", 0) \
    T(mul_s,        F, "mul.s $f\\r, $f2, $f3", 1) \
    T(mul_s_chain,  F, "mul.s $f1, $f1, $f3", 0) \
    T(mov_s_chain,  F, "mov.s $f1, $f1", 0) \
    T(cvt_s_w,      F, "cvt.s.w $f\\r, $f2", 1) \
    T(trunc_w_s,    F, "trunc.w.s $f\\r, $f2", 1) \
    T(c_lt_s,       F, "c.lt.s $f2, $f3", 1) \
    T(div_s,        F, "div.s $f\\r, $f2, $f3", 13) \
    T(div_s_by_3,   F, "div.s $f\\r, $f2, $f20", 13) \
    T(div_s_nop,    F, "div.s $f\\r, $f2, $f20; nop", 0) \
    T(div_s_chain,  F, "div.s $f1, $f1, $f20", 0) \
    T(sqrt_s,       F, "sqrt.s $f\\r, $f2", 25) \
    T(sqrt_s_of_3,  F, "sqrt.s $f\\r, $f20", 25) \
    T(sqrt_s_chain, F, "sqrt.s $f1, $f1", 0) \
    T(mtc1,         F, "mtc1 $t3, $f\\r", 1) \
    T(mtc1_add_s,   F, "mtc1 $t3, $f1; add.s $f\\r, $f1, $f3", 0) \
    T(lwc1_add_s,   F, "lwc1 $f1, 16($a3); add.s $f\\r, $f1, $f3", 0) \
    T(mfc1,         F, "mfc1 $t1, $f2", 1) \
    T(add_s_mfc1,   F, "add.s $f1, $f2, $f3; mfc1 $t1, $f1", 0) \
    T(lv_q,         V, "lv.q C\\r, 16($a3)", 1) \
    T(lv_s,         V, "lv.s S\\r, 16($a3)", 1) \
    T(lv_q_vadd,    V, "lv.q C000, 16($a3); vadd.q C\\r, C000, C100", 0) \
    T(sv_q,         F, "sv.q C000, 64($a3)", 7) \
    T(sv_s,         F, "sv.s S000, 64($a3)", 7) \
    T(mfv,          F, "mfv $t1, S000", 6) \
    T(mtv,          V, "mtv $t3, S\\r", 1) \
    T(mtv_vadd,     V, "mtv $t3, S000; vadd.s S\\r, S000, S100", 0) \
    T(vadd,         V, "vadd.q C\\r, C100, C200", 1) \
    T(vadd_chain,   F, "vadd.q C000, C000, C100", 5) \
    T(vmul_chain,   F, "vmul.q C000, C000, C100", 5) \
    T(vscl_chain,   F, "vscl.q C000, C000, S100", 5) \
    T(vdot,         V, "vdot.q S\\r, C100, C200", 1) \
    T(vdot_chain,   F, "vdot.q S000, C000, C100", 7) \
    T(vmov_chain,   F, "vmov.q C000, C000", 3) \
    T(vabs_chain,   F, "vabs.q C000, C000", 3) \
    T(vneg_chain,   F, "vneg.q C000, C000", 3) \
    T(vsat0_chain,  F, "vsat0.q C000, C000", 3) \
    T(vmin,         V, "vmin.q C\\r, C100, C200", 1) \
    T(vmin_chain,   F, "vmin.q C000, C000, C100", 3) \
    T(vmax_chain,   F, "vmax.q C000, C000, C100", 3) \
    T(vmin_vmov,    F, "vmin.q C000, C010, C100; vmov.q C010, C000", 6) \
    T(vmov_vadd,    F, "vmov.q C000, C010; vadd.q C010, C000, C100", 8) \
    T(vsge_chain,   F, "vsge.q C000, C000, C100", 3) \
    T(vslt_chain,   F, "vslt.q C000, C000, C100", 3) \
    T(vscmp_chain,  F, "vscmp.q C000, C000, C100", 3) \
    T(vsgn_chain,   F, "vsgn.q C000, C000", 3) \
    T(vocp_chain,   F, "vocp.q C000, C000", 5) \
    T(vfim_vadd,    V, "vfim.s S000, 1; vadd.s S\\r, S000, S100", 0) \
    T(vone_vadd,    V, "vone.s S000; vadd.s S\\r, S000, S100", 0) \
    T(vcrsp,        V, "vcrsp.t C\\r, C100, C200", 3) \
    T(vcrsp_chain,  F, "vcrsp.t C010, C000, C100; vcrsp.t C000, C010, C100", 18) \
    T(vtfm4,        V, "vtfm4.q C\\r, M100, C200", 4) \
    T(vtfm4_chain,  F, "vtfm4.q C010, M100, C000; vtfm4.q C000, M100, C010", 20) \
    T(vtfm3_chain,  F, "vtfm3.t C010, M100, C000; vtfm3.t C000, M100, C010", 18) \
    T(vmmul3,       F, "vmmul.t M400, M100, M200", 9) \
    T(vmmul4,       F, "vmmul.q M400, M100, M200", 16) \
    T(vmscl,        F, "vmscl.q M400, M100, S200", 4) \
    T(vmmov,        F, "vmmov.q M400, M100", 4) \
    T(vrot,         V, "vrot.q C\\r, S100, [c,s,0,0]", 2) \
    T(vdiv_s,       V, "vdiv.s S\\r, S100, S200", 14) \
    T(vdiv_s_chain, F, "vdiv.s S000, S000, S200", 17) \
    T(vdiv_q,       V, "vdiv.q C\\r, C100, C200", 56) \
    T(vrcp_q,       V, "vrcp.q C\\r, C100", 4) \
    T(vrcp_chain,   F, "vrcp.s S000, S000", 7) \
    T(vsqrt_chain,  F, "vsqrt.s S000, S000", 7) \
    T(vsin_chain,   F, "vsin.s S000, S000", 7) \
    T(vnop,         F, "vnop", 1)

static unsigned int numbers[32] __attribute__((aligned(64)));

// The copies after the first n are skipped. The VFPU has finished its work before the first reading.
#define RUN(name, n, list, text) \
    static __attribute__((noinline)) unsigned int name(void) { unsigned int before, after; __asm__ volatile( \
        ".set push\n.set noreorder\n.set noat\nmove $a3, %2\nli $t2, 3\nli $t3, 0x3f800000\n" \
        "mtc1 $t3, $f1\nmtc1 $t3, $f2\nmtc1 $t3, $f3\nli $t1, 0x40400000\nmtc1 $t1, $f20\n" \
        ".irp m, M000, M100, M200, M400\nvmone.q \\m\n.endr\nvsync\nmfv $t1, S000\n" \
        ".rept 80\nnop\n.endr\n.balign 64\n" \
        "mfc0 %0, $9\n.set copies, 0\n" list "\n.if copies < " #n "\n" text "\n.endif\n.set copies, copies + 1\n.endr\nmfc0 %1, $9\n" \
        "vsync\nmfv $t1, S000\nvflush\n.set pop" \
        : "=&r"(before), "=&r"(after) : "r"(numbers) \
        : "a3", "t1", "t2", "t3", "hi", "lo", "memory"); return after - before; }

RUN(empty, 0, F, "")
#define T(name, list, text, sony) RUN(name##_1, 1, list, text) RUN(name##_2, 2, list, text) RUN(name##_8, 8, list, text) RUN(name##_16, 16, list, text)
TESTS
#undef T

static struct { char const * name; unsigned int (* run[4])(void); int sony; } const tests[] = {
#define T(name, list, text, sony) { #name, { name##_1, name##_2, name##_8, name##_16 }, sony },
    TESTS
#undef T
};

static unsigned int measure(unsigned int (* run)(void))
{
    unsigned int best = ~0u;
    for (int i = 0; i < 20; ++i)
    {
        unsigned int cycles = run();
        if (cycles < best) best = cycles;
    }
    return best;
}

static unsigned int count(void)
{
    unsigned int value;
    __asm__ volatile("mfc0 %0, $9" : "=r"(value));
    return value;
}

static void measure_all(struct Cycles * out)
{
    for (int i = 0; i < 32; ++i) numbers[i] = 0x3f800000;
    numbers[0] = (unsigned int)numbers;

    // The clock of the system, in microseconds. If it does not move, the rest is still good.
    unsigned int volatile const * const microseconds = (unsigned int volatile const *)0xbc600000;
    unsigned int const limit = count(), start = *microseconds;
    while (*microseconds - start < 1 && count() - limit < 10000000) {}
    unsigned int const before = count(), first = *microseconds;
    while (*microseconds - first < 10000 && count() - before < 10000000) {}
    out->clock = count() - before;

    out->empty = measure(empty);
    out->count = sizeof tests / sizeof *tests;
    for (int i = 0; i < out->count; ++i)
    {
        char const * name = tests[i].name;
        for (int j = 0; j < 15 && (out->tests[i].name[j] = name[j]); ++j) {}
        for (int j = 0; j < 4; ++j) out->tests[i].cycles[j] = measure(tests[i].run[j]) - out->empty;
        out->tests[i].sony = tests[i].sony;
    }
}

int module_start(unsigned int size, void * arguments)
{
    if (size != sizeof(struct Cycles *)) return 1;
    unsigned int fpu[32], interrupts, status;
    // No interrupts, and the FPU and the VFPU for us, whatever the thread. The registers of the FPU are perhaps of another one.
    __asm__ volatile("mfic %0, $0\nmtic $zero, $0\nmfc0 %1, $12\nli $t0, 0x60000000\nor $t0, $t0, %1\nmtc0 $t0, $12\n"
                     ".rept 8\nnop\n.endr" : "=&r"(interrupts), "=&r"(status) : : "t0", "memory");
#define ALL ".irp r, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31\n"
    __asm__ volatile(ALL "swc1 $f\\r, \\r * 4(%0)\n.endr" : : "r"(fpu) : "memory");
    measure_all(*(struct Cycles **)arguments);
    __asm__ volatile(ALL "lwc1 $f\\r, \\r * 4(%0)\n.endr" : : "r"(fpu) : "memory");
    __asm__ volatile("mtc0 %1, $12\n.rept 8\nnop\n.endr\nmtic %0, $0" : : "r"(interrupts), "r"(status) : "memory");
    return 0;
}
