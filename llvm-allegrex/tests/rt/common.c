#include "../test.h"
#include <stdarg.h>

void write_text(char const * text, u32 size);

static u32 state = 0x12345678;
u32 next(void)
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state * 0x9E3779B1u;
}

static char * digits(char * p, u64 v, u32 base, u32 least)
{
    char part[24];
    u32 n = 0;
    do { u32 d = (u32)(v % base); part[n++] = (char)(d < 10 ? '0' + d : 'a' + d - 10); v /= base; } while (v || n < least);
    while (n) *p++ = part[--n];
    return p;
}

static char * copy(char * p, char const * s) { while (*s) *p++ = *s++; return p; }

void text(char const * line)
{
    char out[256], * p = copy(out, line);
    *p++ = '\n';
    write_text(out, (u32)(p - out));
}

static void line(char const * name, u64 value, u32 size)
{
    char out[256], * p = copy(out, name);
    *p++ = ' ';
    p = digits(p, value, 16, size);
    *p++ = '\n';
    write_text(out, (u32)(p - out));
}

void put(char const * name, u32 value)   { line(name, value, 8); }
void put64(char const * name, u64 value) { line(name, value, 16); }
void putfloat(char const * name, float value)
{
    u32 const v = bits(value);
    put(name, (v & 0x7FFFFFFF) > 0x7F800000 ? 0x7FC00000 : v);
}
void putdouble(char const * name, double value)
{
    u64 v;
    __builtin_memcpy(&v, &value, 8);
    put64(name, (v & ~(1ull << 63)) > 0x7FF0000000000000ull ? 0x7FF8000000000000ull : v);
}

void format(char const * f, ...)
{
    char out[512], * p = out;
    va_list list;
    va_start(list, f);
    for (; *f; ++f)
    {
        if (*f != '%') { *p++ = *f; continue; }
        ++f;
        s64 v = 0;
        switch (*f)
        {
        case 'c': *p++ = (char)va_arg(list, int); break;
        case 's': p = copy(p, va_arg(list, char const *)); break;
        case 'x': p = digits(p, va_arg(list, u32), 16, 1); break;
        case 'u': p = digits(p, va_arg(list, u32), 10, 1); break;
        case 'f': v = (s64)(va_arg(list, double) * 1000.0); p = copy(p, "m"); goto number;
        case 'l': f += 2; v = va_arg(list, s64); goto number;
        case 'd': v = va_arg(list, int);
        number:
            if (v < 0) *p++ = '-';
            p = digits(p, v < 0 ? -(u64)v : (u64)v, 10, 1);
            break;
        }
    }
    va_end(list);
    write_text(out, (u32)(p - out));
}
