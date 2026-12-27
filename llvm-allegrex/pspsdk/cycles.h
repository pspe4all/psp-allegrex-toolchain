// What cycles_count.c, in the kernel, gives to cycles.c.
struct Cycles
{
    unsigned int clock; // cycles in 10 ms
    unsigned int empty; // between two readings with nothing between them, already taken away below
    int count;
    struct
    {
        char name[16];
        int cycles[4]; // of the sequence written 1, 2, 8 and 16 times
        int sony;      // for each one, 0 when the manuals do not say
    } tests[96];
};
