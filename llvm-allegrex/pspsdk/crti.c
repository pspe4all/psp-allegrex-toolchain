// What GCC takes from its crti.o and crtbegin.o: the constructors before main, and the destructors after it.
typedef void (* Function)(void);
extern Function const __preinit_array_start[], __preinit_array_end[], __init_array_start[], __init_array_end[], __fini_array_start[], __fini_array_end[];

void * __dso_handle;

void _init(void)
{
    for (Function const * f = __preinit_array_start; f != __preinit_array_end; ++f) (*f)();
    for (Function const * f = __init_array_start; f != __init_array_end; ++f) (*f)();
}

void _fini(void)
{
    for (Function const * f = __fini_array_end; f != __fini_array_start;) (*--f)();
}
