// The destructors of thread_local objects, in place of the file of GCC, which has one list for all the threads. Nothing tells us
// that a thread ends, and its objects are freed later: so only the thread that calls exit has its destructors called.
#include <stdlib.h>

namespace
{
    struct End { End * next; void (*destructor)(void *); void * object; };
    thread_local End * ends;
    int volatile known;

    void run()
    {
        while (End * e = ends)
        {
            ends = e->next;
            e->destructor(e->object);
            free(e);
        }
    }
}

extern "C" int __cxa_thread_atexit(void (*destructor)(void *), void * object, void *)
{
    if (!__atomic_exchange_n(&known, 1, __ATOMIC_ACQ_REL)) atexit(run);
    End * e = static_cast<End *>(malloc(sizeof(End)));
    if (!e) return -1;
    *e = { ends, destructor, object };
    ends = e;
    return 0;
}
