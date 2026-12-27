/* Many calls to the C library, with arguments at random. The same program for the PC gives the results to expect: libc.py compares them. */
#include <ctype.h>
#include <inttypes.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef __PSP__
#include <pspkernel.h>
PSP_MODULE_INFO("libc_test", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);
#define WRITE(text, n) sceIoDevctl("kemulator:", 2, text, n, 0, 0)
#else
#define WRITE(text, n) fwrite(text, 1, n, stdout)
#endif

static void say(char const * format, ...)
{
    char text[1024];
    va_list list;
    va_start(list, format);
    int n = vsnprintf(text, sizeof text, format, list);
    va_end(list);
    WRITE(text, n);
}

static uint32_t seed = 12345;
static uint32_t rnd(void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }
static uint64_t rnd64(void) { uint64_t a = rnd(); return a << 32 | rnd(); }
/* The order of the arguments of a call is not known: one draw at most in each. */
static uint64_t shifted(void) { uint64_t x = rnd64(); return x >> rnd() % 64; }
static double real(int limit) /* below 2^limit, above 2^-limit */
{
    union { uint64_t i; double d; } u = { rnd64() & 0x800fffffffffffffULL };
    u.i |= (uint64_t)(1023 - limit + (int)(rnd() % (2 * limit))) << 52;
    return u.d;
}
static uint64_t bits(double x) { union { double d; uint64_t i; } u = { x }; return x != x ? 1 : u.i; }
static uint32_t bitsf(float x) { union { float d; uint32_t i; } u = { x }; return x != x ? 1 : u.i; }
static uint32_t hash(void const * p, size_t n) { uint32_t h = 2166136261u; for (size_t i = 0; i < n; ++i) h = (h ^ ((unsigned char const *)p)[i]) * 16777619u; return h; }
static int sign(int x) { return (x > 0) - (x < 0); }
static int by_int(void const * a, void const * b) { int x = *(int const *)a, y = *(int const *)b; return (x > y) - (x < y); }

static unsigned char a[4200], b[4200];

static void memory(void)
{
    static int const sizes[] = { 0, 1, 2, 3, 4, 5, 7, 8, 9, 15, 16, 17, 31, 32, 33, 63, 64, 65, 100, 255, 256, 1000, 4000 };
    for (unsigned s = 0; s < sizeof sizes / sizeof *sizes; ++s)
        for (int k = 0; k < 12; ++k) {
            int n = sizes[s], x = rnd() % 16, y = rnd() % 16;
            for (unsigned i = 0; i < sizeof a; ++i) { a[i] = rnd() % 255 + 1; b[i] = rnd(); }
            memcpy(b + x, a + y, n);
            uint32_t h1 = hash(b, sizeof b);
            memmove(a + x, a + y, n);
            uint32_t h2 = hash(a, sizeof a);
            int c = a[n / 2 + 20];
            void * found = memchr(a, c, n);
            int where = found ? (int)((unsigned char *)found - a) : -1;
            memset(b + y, x, n);
            uint32_t h3 = hash(b, sizeof b);
            memcpy(b + x, a + y, n + 1);
            int same = memcmp(b + x, a + y, n);
            if (n) { int i = x + rnd() % n; b[i] ^= 1 + rnd() % 200; }
            int order = sign(memcmp(b + x, a + y, n));
            say("memory %d %08x %08x %08x %d %d %d\n", n, h1, h2, h3, where, same, order);
        }
}

static void strings(void)
{
    for (int k = 0; k < 300; ++k) {
        char * s = (char *)a + rnd() % 8, * t = (char *)b + rnd() % 8;
        int n = rnd() % 70, m = rnd() % 5;
        for (int i = 0; i < n; ++i) s[i] = "abcAB, ."[rnd() % 8];
        s[n] = 0;
        strcpy(t, s);
        int same = strcmp(s, t);
        if (n) { int i = rnd() % n; t[i] = "abcAB"[rnd() % 5]; }
        char part[8], out[200], cut[200], * save;
        for (int i = 0; i < m; ++i) part[i] = "abcAB, ."[rnd() % 8];
        part[m] = 0;
        char * p = strstr(s, part), * q = strchr(s, 'c'), * r = strrchr(s, 'c');
        say("string %d %d %d %d %d %d %d", (int)strlen(s), same, sign(strcmp(s, t)), sign(strncmp(s, t, 5)), p ? (int)(p - s) : -1, q ? (int)(q - s) : -1, r ? (int)(r - s) : -1);
        say(" %d %d", (int)strspn(s, "abc"), (int)strcspn(s, ", "));
        memset(out, 'x', sizeof out);
        strncpy(out, s, 40);
        say(" %08x", hash(out, 60));
        strcpy(out, s); strcat(out, part); strncat(out, t, 6);
        say(" %08x %d", hash(out, strlen(out) + 1), sign(strcoll(s, t)));
        strcpy(cut, s);
        for (char * w = strtok_r(cut, ", .", &save); w; w = strtok_r(0, ", .", &save)) say(" %s", w);
        say("\n");
    }
    for (int i = 0; i < 128; ++i) say("ctype %d %d%d%d%d%d%d%d%d %d %d\n", i, !!isalpha(i), !!isdigit(i), !!isspace(i), !!isupper(i), !!islower(i), !!ispunct(i), !!isxdigit(i), !!isprint(i), toupper(i), tolower(i));
}

static void numbers(void)
{
    static char const * const forms[] = { "%d", "%8d", "%-8d|", "%08d", "%+d", "%x", "%#X", "%o", "%u", "%.5d", "% d" };
    static char const * const reals[] = { "%f", "%.0f", "%.3f", "%e", "%.10e", "%g", "%.17g", "%12.4f", "%-12.2e|", "%+.1f", "%#g", "%a" };
    for (int k = 0; k < 330; ++k) { char f[40]; snprintf(f, sizeof f, "int %s\n", forms[k % 11]); uint32_t x = rnd(); say(f, x >> rnd() % 32); }
    for (int k = 0; k < 200; ++k) { uint64_t x = shifted(), y = rnd64(), z = rnd64(); say("long %" PRId64 " %" PRIx64 " %" PRIu64 "\n", x, y, z); }
    for (int k = 0; k < 600; ++k) { char f[40]; snprintf(f, sizeof f, "real %s\n", reals[k % 12]); say(f, real(k < 300 ? 20 : k < 500 ? 150 : 1000)); }
    say("real %f %f %g %e %.0f %.0f %.0f\n", INFINITY, -INFINITY, 0.0, -0.0, 0.5, 1.5, 2.5);
    for (int k = 0; k < 400; ++k) {
        char text[80], * end;
        double x = real(k < 200 ? 30 : 900);
        snprintf(text, sizeof text, k & 1 ? "%.17g rest" : "%.6e", x);
        double y = strtod(text, &end);
        say("strtod %016" PRIx64 " %d %d %08x\n", bits(y), k & 1 ? y == x : 0, (int)(end - text), bitsf(strtof(text, 0)));
    }
    for (int k = 0; k < 200; ++k) {
        char text[40], * end;
        int base = 2 + rnd() % 35, n = 1 + rnd() % 12;
        for (int i = 0; i < n; ++i) text[i] = "0123456789abcdefghijklmnopqrstuvwxyz-+ "[rnd() % (i ? 36 : 39)];
        text[n] = 0;
        long long x = strtoll(text, &end, base);
        say("strtoll %lld %d", x, (int)(end - text));
        x = strtoull(text, &end, 0);
        say(" %lld %d %d\n", x, (int)(end - text), n < 9 ? atoi(text) : 0);
    }
    for (int k = 0; k < 100; ++k) {
        char text[100], word[20] = "";
        int i = 0, x = 0; float f = 0; long long l = 0;
        uint32_t p = rnd(), q = rnd(), r = rnd() % 1000;
        float g = real(15);
        snprintf(text, sizeof text, "%d,%x w%u %f %lld", (int)p, q, r, (double)g, (long long)rnd64());
        int n = sscanf(text, "%d,%x %19s %f %lld", &i, &x, word, &f, &l);
        say("sscanf %d %d %x %s %08x %lld\n", n, i, x, word, bitsf(f), l);
    }
}

static void others(void)
{
    static int v[1000];
    for (int k = 0; k < 20; ++k) {
        int n = 1 + rnd() % 999;
        for (int i = 0; i < n; ++i) v[i] = rnd() % (k & 1 ? 50 : 0x7fffffff);
        int key = v[n / 3];
        qsort(v, n, sizeof *v, by_int);
        int * p = bsearch(&key, v, n, sizeof *v, by_int);
        say("qsort %08x %d\n", hash(v, n * sizeof *v), p && *p == key);
    }
    for (int k = 0; k < 100; ++k) {
        time_t t = rnd() & 0x7fffffff;
        struct tm m;
        char text[100];
        gmtime_r(&t, &m);
        strftime(text, sizeof text, "%Y-%m-%d %H:%M:%S %a %B %j %U %p", &m);
        say("time %s %d\n", text, mktime(&m) == t);
    }
    for (int k = 0; k < 100; ++k) {
        long long x = shifted() >> 1, y = shifted() >> 1 | 1;
        lldiv_t d = lldiv(x, y);
        div_t e = div((int)x, (int)y | 1);
        say("div %lld %lld %d %d %lld\n", d.quot, d.rem, e.quot, e.rem, llabs(x));
    }
    int good = 1;
    static unsigned char * block[200];
    static int size[200];
    for (int k = 0; k < 5000; ++k) {
        int i = rnd() % 200, n = rnd() % 3000;
        for (int j = 0; j < size[i]; j += 97) good &= block[i][j] == (unsigned char)(i + j);
        if (rnd() % 3) { block[i] = realloc(block[i], n + 1); for (int j = 0; j < size[i] && j < n; j += 97) good &= block[i][j] == (unsigned char)(i + j); }
        else { free(block[i]); block[i] = calloc(n + 1, 1); for (int j = 0; j < n; ++j) good &= !block[i][j]; }
        size[i] = n;
        good &= !((uintptr_t)block[i] & 7);
        for (int j = 0; j < n; j += 97) block[i][j] = i + j;
    }
    say("malloc %d\n", good);
}

/* These may differ in the last bits. */
static void maths(void)
{
#define NAME_F(name) name##f
#define F1(f, limit) for (int k = 0; k < 40; ++k) { double x = real(limit); say("double " #f " %016" PRIx64 " %016" PRIx64 "\n", bits(x), bits(f(x))); float y = (float)x; say("float " #f " %08x %08x\n", bitsf(y), bitsf(NAME_F(f)(y))); }
#define F2(f, limit) for (int k = 0; k < 40; ++k) { double x = real(limit), y = real(limit); say("double " #f " %016" PRIx64 " %016" PRIx64 "\n", bits(x), bits(f(x, y))); float z = (float)x, w = (float)y; say("float " #f " %08x %08x\n", bitsf(z), bitsf(NAME_F(f)(z, w))); }
    F1(sin, 8) F1(cos, 8) F1(tan, 4) F1(asin, 1) F1(acos, 1) F1(atan, 10) F1(sinh, 4) F1(cosh, 4) F1(tanh, 4) F1(exp, 6) F1(exp2, 6) F1(expm1, 5)
    F1(log, 60) F1(log2, 60) F1(log10, 60) F1(log1p, 20) F1(sqrt, 100) F1(cbrt, 100) F1(asinh, 20) F1(acosh, 20) F1(atanh, 1) F1(erf, 2) F1(tgamma, 3)
    F1(floor, 40) F1(ceil, 40) F1(round, 40) F1(trunc, 40) F1(rint, 40) F1(fabs, 100)
    F2(pow, 3) F2(atan2, 20) F2(fmod, 20) F2(hypot, 50) F2(remainder, 20) F2(fmax, 9) F2(fmin, 9) F2(fdim, 9) F2(copysign, 9) F2(nextafter, 9)
}

int main(void)
{
    setenv("TZ", "UTC0", 1); tzset();
    memory();
    strings();
    numbers();
    others();
    maths();
    say("END\n");
    return 0;
}
