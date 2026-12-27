// The cycles of the instructions, measured on a real PSP with its custom firmware: cycles_count.c does it, in the kernel.
//
//     python llvm-allegrex/psplink.py llvm-allegrex/pspsdk/cycles_count.c -o cycles_count.prx --module
//     python llvm-allegrex/psplink.py llvm-allegrex/pspsdk/cycles.c -o EBOOT.PBP -l psppower --title "Cycles"
//
// Both files go in the same folder. The results go to the screen and in cycles.txt, beside them. In an emulator they mean nothing.
#include <pspctrl.h>
#include <pspdebug.h>
#include <pspkernel.h>
#include <psppower.h>
#include <stdio.h>
#include <string.h>
#include "cycles.h"

PSP_MODULE_INFO("cycles", 0, 2, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

static struct Cycles results __attribute__((aligned(64)));

static char const * beside(char const * program, char const * name)
{
    static char path[256];
    char const * slash = strrchr(program, '/');
    snprintf(path, sizeof path, "%.*s%s", slash ? (int)(slash + 1 - program) : 0, program, name);
    return path;
}

static int count_cycles(char const * path)
{
    int status = 0, module = sceKernelLoadModule(path, 0, NULL);
    if (module < 0) return module;
    struct Cycles * out = &results;
    int error = sceKernelStartModule(module, sizeof out, &out, &status, NULL);
    return error < 0 ? error : 0;
}

int main(int argc, char ** argv)
{
    char const * program = argc > 0 ? argv[0] : "";
    pspDebugScreenInit();
    scePowerSetClockFrequency(333, 333, 166);
    int error = count_cycles(beside(program, "cycles_count.prx"));
    if (error || !results.count)
        pspDebugScreenPrintf("cycles_count.prx did not start: %08x\nIt must be beside EBOOT.PBP, and needs a custom firmware.\n", error);
    else
    {
        FILE * file = fopen(beside(program, "cycles.txt"), "w");
        if (file) fprintf(file, "version 2, Count at %.1f MHz (asked %.1f), firmware %08x, empty %u\n"
                                "name x1 x2 x8 x16 each sony\n",
                          results.clock / 10000.0, scePowerGetCpuClockFrequencyFloat(), sceKernelDevkitVersion(), results.empty);
        pspDebugScreenPrintf("Count at %.1f MHz. Cycles: one, each of many, Sony      (X to leave)\n", results.clock / 10000.0);
        int const rows = 32;
        for (int i = 0; i < results.count; ++i)
        {
            int const * c = results.tests[i].cycles;
            int sony = results.tests[i].sony;
            float each = (c[3] - c[2]) / 8.0f;
            if (file) fprintf(file, "%s %d %d %d %d %.2f %d\n", results.tests[i].name, c[0], c[1], c[2], c[3], each, sony);
            if (i >= 2 * rows) continue; // Only in the file
            pspDebugScreenSetXY(i / rows * 34, 1 + i % rows);
            pspDebugScreenSetTextColor(sony && (each - sony > 0.3f || sony - each > 0.3f) ? 0xff4060ff : 0xffffffff);
            pspDebugScreenPrintf("%-13s%4d%7.2f%4d", results.tests[i].name, c[0], each, sony);
        }
        pspDebugScreenSetTextColor(0xffffffff);
        pspDebugScreenSetXY(0, 33);
        pspDebugScreenPrintf(file ? "All is in cycles.txt" : "cycles.txt could not be written");
        if (file) fclose(file);
    }
    SceCtrlData keys;
    do sceCtrlReadBufferPositive(&keys, 1); while (!(keys.Buttons & PSP_CTRL_CROSS));
    sceKernelExitGame();
    return 0;
}
