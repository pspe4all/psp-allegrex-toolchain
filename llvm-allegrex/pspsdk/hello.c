// The C library and pspsdk as a program uses them. What it prints is compared with hello.txt.
#include <errno.h>
#include <fcntl.h>
#include <locale.h>
#include <math.h>
#include <pthread.h>
#include <pspkernel.h>
#include <pspgu.h>
#include <pspgum.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

PSP_MODULE_INFO("pspsdk_hello", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

static void say(char const * format, ...)
{
    char text[512];
    va_list list;
    va_start(list, format);
    int n = vsnprintf(text, sizeof text, format, list);
    va_end(list);
    sceIoDevctl("kemulator:", 2, text, n, 0, 0);
}

__attribute__((constructor)) static void before(void) { say("constructor\n"); }
__attribute__((destructor))  static void after(void)  { say("destructor\n"); }
static void at_exit(void) { say("atexit\n"); }

static int compare(void const * a, void const * b) { return *(int const *)a - *(int const *)b; }

static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static int counter;
static void * thread(void * p)
{
    for (int i = 0; i < 1000; ++i) { pthread_mutex_lock(&mutex); ++counter; pthread_mutex_unlock(&mutex); }
    return (void *)((long)p * 2);
}

// The ABI lets any function lose M000 to M300: here is one that does.
static void spoil(void)
{
    __asm__ volatile(".irp m, M000, M100, M200, M300\nvmone.q \\m\n.endr");
}

static void matrix(char const * name)
{
    spoil();
    ScePspFMatrix4 m;
    float * f = (float *)&m;
    sceGumStoreMatrix(&m);
    for (int i = 0; i < 16; ++i) if (fabsf(f[i]) < 0.00005f) f[i] = 0.f; // the two libraries do not round alike: no "-0.0000"
    say("%s\n", name);
    for (int i = 0; i < 16; i += 4) say("  %8.4f %8.4f %8.4f %8.4f\n", f[i], f[i + 1], f[i + 2], f[i + 3]);
}

int main(int argc, char * argv[])
{
    (void)argv;
    atexit(at_exit);
    say("main %d\n", argc > 0);
    say("%d %u %x %lld %llu %c %s|%-6d|%06d|%+d\n", -5, 4000000000u, 0xbeef, -1234567890123LL, 18446744073709551615ULL, 'z', "text", 42, 42, 42);
    say("%f %.3f %e %g %a\n", 3.141592653589793, -2.5, 6.02e23, 1e-5, 1.0);
    say("%.15g %.15g %.15g %.15g\n", sin(1.0), exp(1.0), pow(2.0, 0.5), log(10.0));
    say("%.6g %.6g %.6g\n", (double)sinf(1.f), (double)sqrtf(2.f), (double)atan2f(1.f, 2.f));

    int values[] = { 5, -3, 9, 0, 7, -8 };
    qsort(values, 6, sizeof values[0], compare);
    say("%d %d %d %d %d %d\n", values[0], values[1], values[2], values[3], values[4], values[5]);
    say("%ld %.4f %d\n", strtol("-0x7f", 0, 16), strtod("1.25e2", 0), atoi("77"));
    int a = 0, b = 0; float f = 0; char word[16] = "";
    int n = sscanf("12 0x1f 2.5 word", "%d %i %f %15s", &a, &b, &f, word);
    say("%d: %d %d %.2f %s\n", n, a, b, (double)f, word);

    char * blocks[64];
    int good = 1;
    for (int i = 0; i < 64; ++i) { blocks[i] = malloc(i * 100 + 1); good &= blocks[i] && !((unsigned long)blocks[i] & 7); memset(blocks[i], i, i * 100 + 1); }
    for (int i = 0; i < 64; ++i) { good &= blocks[i][i * 100] == i; free(blocks[i]); }
    say("malloc %d\n", good);

    FILE * file = fopen("ms0:/pspsdk_hello.tmp", "wb");
    say("fopen %d\n", file != 0);
    if (file) {
        fprintf(file, "line %d\nsecond\n", 1);
        fclose(file);
        char line[32];
        file = fopen("ms0:/pspsdk_hello.tmp", "rb");
        while (fgets(line, sizeof line, file)) say("read %s", line);
        fseek(file, 0, SEEK_END);
        say("size %ld\n", ftell(file));
        fclose(file);
        say("unlink %d\n", unlink("ms0:/pspsdk_hello.tmp"));
    }
    errno = 0;
    file = fopen("ms0:/missing", "rb");
    say("missing %d %d %s\n", file != 0, errno == ENOENT, strerror(ENOENT));

    struct tm t = { .tm_year = 126, .tm_mon = 11, .tm_mday = 27, .tm_hour = 12 };
    char date[40];
    mktime(&t);
    strftime(date, sizeof date, "%Y-%m-%d %A", &t);
    say("%s\n", date);

    pthread_t threads[3];
    long sum = 0;
    for (long i = 0; i < 3; ++i) pthread_create(&threads[i], 0, thread, (void *)(i + 1));
    for (int i = 0; i < 3; ++i) { void * r; pthread_join(threads[i], &r); sum += (long)r; }
    say("threads %d %ld\n", counter, sum);

    ScePspFVector3 move = { 1.f, 2.f, 3.f }, scale = { 2.f, 3.f, 4.f }, eye = { 5.f, 6.f, 7.f }, up = { 0.f, 1.f, 0.f };
    ScePspFQuaternion turn = { 0.5f, 0.5f, 0.5f, 0.5f };
    ScePspFMatrix4 view = { { 0.f, 1.f, 0.f, 0.f }, { -1.f, 0.f, 0.f, 0.f }, { 0.f, 0.f, 1.f, 0.f }, { 1.f, 2.f, 3.f, 1.f } };
    spoil(); sceGumMatrixMode(GU_PROJECTION);
    spoil(); sceGumLoadIdentity();
    spoil(); sceGumPerspective(75.f, 16.f / 9.f, 0.5f, 1000.f);
    matrix("perspective");
    spoil(); sceGumMatrixMode(GU_MODEL);
    spoil(); sceGumLoadIdentity();
    spoil(); sceGumTranslate(&move);
    spoil(); sceGumRotateX(0.5f);
    spoil(); sceGumRotateY(1.0f);
    spoil(); sceGumPushMatrix();
    spoil(); sceGumRotateZ(1.5f);
    spoil(); sceGumScale(&scale);
    matrix("model");
    spoil(); sceGumFullInverse();
    matrix("inverse of a scale");
    spoil(); sceGumPopMatrix();
    matrix("popped");
    spoil(); sceGumFullInverse();
    matrix("inverse");
    spoil(); sceGumRotate(&turn);
    matrix("turned");
    spoil(); sceGumLoadMatrix(&view);
    spoil(); sceGumMultMatrix(&view);
    spoil(); sceGumFastInverse();
    matrix("squared");
    spoil(); sceGumLoadIdentity();
    spoil(); sceGumLookAt(&eye, &move, &up);
    matrix("look at");
    spoil(); sceGumMatrixMode(GU_PROJECTION);
    matrix("perspective again");
    spoil(); sceGumLoadIdentity();
    spoil(); sceGumOrtho(0.f, 480.f, 272.f, 0.f, -1.f, 1.f);
    matrix("ortho");
    return 0;
}
