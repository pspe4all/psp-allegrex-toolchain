// C++ exceptions: through frames with destructors, caught by the base class, and thrown again.
#include <pspkernel.h>
#include <stdarg.h>
#include <stdio.h>

PSP_MODULE_INFO("exceptions", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

static void say(char const * format, ...)  // On the output of the emulator
{
    char text[256];
    va_list list;
    va_start(list, format);
    int n = vsnprintf(text, sizeof text, format, list);
    va_end(list);
    sceIoDevctl("kemulator:", 2, text, n, 0, 0);
}

struct Base { virtual ~Base() {} int value = 1; };
struct Derived : Base { Derived() { value = 7; } };

static int destroyed;
struct Count { int n; ~Count() { destroyed += n; } };

__attribute__((noinline)) static int fail(int n, float x)
{
    Count count{n};
    if (n) return fail(n - 1, x * 2) + int(x);
    if (x > 100) throw Derived();
    throw 42;
}

__attribute__((noinline)) static int caught(float x)
{
    float kept = x * 3;  // In a register that calls preserve
    try { return fail(3, x); }
    catch (Base const & b) { return b.value * 1000 + int(kept); }
    catch (int i) { return i * 1000 + int(kept); }
}

__attribute__((noinline)) static int again()
{
    try { try { fail(2, 1); } catch (...) { throw; } }
    catch (int i) { return i + 1; }
    return 0;
}

typedef float vec4 __attribute__((vector_size(16)));
static volatile float seed = 2;

__attribute__((noinline)) static float use(float x)  // Its vector is lost when the exception goes through.
{
    vec4 v = {x, x + 1, x + 2, x + 3};
    v *= v;
    float y = float(fail(1, x));
    v += y;
    return v[0] + v[3];
}

__attribute__((noinline)) static int catcher(float x)
{
    vec4 v = {x, x * 2, x * 3, x * 4};
    try { return int(use(x)); }
    catch (int i) { v *= float(i); return int(v[0] + v[1] + v[2] + v[3]); }
}

__attribute__((noinline)) static int vectors()  // Its own vectors live through the exception that catcher() takes.
{
    float x = seed;
    vec4 a = {x, x + 1, x + 2, x + 3}, b = a * x, c = b + a, d = c * b;
    int n = catcher(x);
    a = a + b * c - d;
    return n * 1000 + int(a[0] + a[1] + a[2] + a[3]);
}

int main()
{
    say("int %d\n", caught(1));
    say("base %d\n", caught(50));
    say("again %d\n", again());
    say("vectors %d\n", vectors());
    say("destroyed %d\n", destroyed);
    return 0;
}
