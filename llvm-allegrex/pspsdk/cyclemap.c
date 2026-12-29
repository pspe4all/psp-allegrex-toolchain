// Runs the sequences of cyclemap.bin on a real PSP, at two clocks, and writes what its counters say in cyclemap.out.
// cyclemap.py makes the first file and reads the second. It takes some seconds, and needs a custom firmware.
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <psppower.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>
#include "cyclemap.h"

PSP_MODULE_INFO("cyclemap", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);
PSP_HEAP_SIZE_KB(12 * 1024);

#define print pspDebugScreenPrintf

static char const * beside(char const * program, char const * name)
{
    static char path[256];
    char const * slash = strrchr(program, '/');
    snprintf(path, sizeof path, "%.*s%s", slash ? (int)(slash + 1 - program) : 0, program, name);
    return path;
}

static int measure(char const * path, struct Work * work)
{
    int status = 0, module = sceKernelLoadModule(path, 0, NULL);
    if (module < 0) return module;
    int error = sceKernelStartModule(module, sizeof work, &work, &status, NULL);
    if (error < 0) return error;
    sceKernelStopModule(module, 0, NULL, &status, NULL);
    sceKernelUnloadModule(module);
    return 0;
}

static int all(char const * program)
{
    FILE * file = fopen(beside(program, "cyclemap.bin"), "rb");
    struct { char magic[8]; unsigned int count, size, crc; } head;
    if (!file || fread(&head, sizeof head, 1, file) != 1 || memcmp(head.magic, "CYCLEMAP", 8)) return print("cyclemap.bin is not beside EBOOT.PBP.\n"), 1;
    struct Sequence * sequences = malloc(head.count * sizeof *sequences);
    char * code = memalign(64, head.size);
    unsigned int (* out)[CYCLEMAP_COUNTERS] = calloc(2 * head.count, sizeof *out);
    float * data = memalign(64, 4096);
    if (!sequences || !code || !out || !data) return print("Not enough memory.\n"), 1;
    memset(data, 0, 4096);
    if (fread(sequences, sizeof *sequences, head.count, file) != head.count || fread(code, 1, head.size, file) != head.size) return print("cyclemap.bin is not whole.\n"), 1;
    fclose(file);
    sceKernelDcacheWritebackAll();
    sceKernelIcacheInvalidateAll();

    struct { char magic[8]; unsigned int count, crc, passes, hardware, firmware, clocks[2]; } result =
        { "CYCLEOUT", head.count, head.crc, 2, sceIoDevctl("kemulator:", 3, NULL, 0, NULL, 0) != 0, sceKernelDevkitVersion(), { 333, 222 } };
    SceCtrlData pad = { 0 };
    sceCtrlPeekBufferPositive(&pad, 1);
    if (pad.Buttons & PSP_CTRL_LTRIGGER) result.hardware = 0;  // If the counters of the processor stop the PSP
    for (int pass = 0; pass < 2; ++pass)
    {
        scePowerSetClockFrequency(result.clocks[pass], result.clocks[pass], result.clocks[pass] / 2);
        result.clocks[pass] = scePowerGetCpuClockFrequencyInt();
        print("%u sequences at %u MHz...\n", head.count, result.clocks[pass]);
        struct Work work = { sequences, code, head.count, result.hardware, out + pass * head.count, data };
        int error = measure(beside(program, "cyclemap_count.prx"), &work);
        if (error)
        {
            print("cyclemap_count.prx did not start: %08x\n", error);
            if (!pass) return print("It must be beside EBOOT.PBP, and needs a custom firmware.\n"), 1;
            result.passes = 1;
            break;
        }
        result.hardware = *(int volatile *)&work.hardware;
    }
    file = fopen(beside(program, "cyclemap.out"), "wb");
    if (!file || fwrite(&result, sizeof result, 1, file) != 1 || fwrite(out, sizeof *out, result.passes * head.count, file) != result.passes * head.count || fclose(file)) return print("cyclemap.out was not written.\n"), 1;
    print(result.hardware ? "The counters of the processor work.\n" : "Only Count was used: the counters of the processor do not work here.\n");
    print("Done. The results are in cyclemap.out, beside EBOOT.PBP.\n");
    return 0;
}

int main(int argc, char ** argv)
{
    pspDebugScreenInit();
    int cpu = scePowerGetCpuClockFrequencyInt(), bus = scePowerGetBusClockFrequencyInt();
    all(argc > 0 ? argv[0] : "");
    scePowerSetClockFrequency(cpu, cpu, bus);
    print("\nX to leave\n");
    if (sceIoDevctl("kemulator:", 3, NULL, 0, NULL, 0) != 0)
        for (SceCtrlData pad = { 0 }; !(pad.Buttons & PSP_CTRL_CROSS); ) sceCtrlReadBufferPositive(&pad, 1);
    sceKernelExitGame();
}
