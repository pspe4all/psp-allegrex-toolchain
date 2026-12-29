// What cyclemap.c asks of cyclemap_count.c, in the kernel.
enum { CYCLEMAP_COUNTERS = 9 };  // Count, then those of the processor: COUNTERS in cyclemap.py

struct Sequence { unsigned int place, cold; };

struct Work
{
    struct Sequence const * sequences;
    char const * code;
    unsigned int count;
    int hardware;        // 1 to use the counters of the processor. Then: 1 if they moved
    unsigned int (* out)[CYCLEMAP_COUNTERS];
    float * data;        // 4 KB, at a multiple of 64
};
