/* The variables that each thread has for itself (__thread, _Thread_local): Clang and GCC call __emutls_get_address to find them,
   since the Allegrex has no register for that.

   The files of LLVM and of GCC for this rest on pthread_getspecific, where the pspsdk gives the same place to all the threads
   that sceKernelCreateThread made. Here each thread is known by its number, whoever made it.

   The variables of a dead thread are freed when another thread asks for its first one. A thread that ends, then is started
   again with sceKernelStartThread, may find the values it had. */
#include <pspkernel.h>
#include <malloc.h>
#include <stdlib.h>
#include <string.h>

/* What the compiler makes for each variable. first: its first value, or null for zeros */
typedef struct { u32 size, align, index; void const * first; } Variable;
typedef struct Block { struct Block * next; SceUID thread; u32 count; void ** objects; } Block;  /* The variables of a thread */

enum { LISTS = 32, CHECKED = 16 };
static Block * lists[LISTS];
static u32 variables;

static Block ** list(SceUID thread) { return &lists[((u32)thread >> 1 ^ (u32)thread >> 7) % LISTS]; }

/* Its block, taken out of the list if "take". */
static Block * find(SceUID thread, int take)
{
    int state = sceKernelCpuSuspendIntr();
    Block ** p = list(thread), * b;
    while ((b = *p) && b->thread != thread) p = &b->next;
    if (b && take) *p = b->next;
    sceKernelCpuResumeIntr(state);
    return b;
}

static void free_dead_threads(void)
{
    for (int i = 0; i < LISTS; ++i)
    {
        SceUID threads[CHECKED];  /* More than that in a list wait for the next time. */
        int count = 0, state = sceKernelCpuSuspendIntr();
        for (Block * b = lists[i]; b && count < CHECKED; b = b->next) threads[count++] = b->thread;
        sceKernelCpuResumeIntr(state);
        while (count--)
        {
            SceKernelThreadInfo info;
            memset(&info, 0, sizeof info);
            info.size = sizeof info;
            if (sceKernelReferThreadStatus(threads[count], &info) >= 0 && !(info.status & (PSP_THREAD_STOPPED | PSP_THREAD_KILLED))) continue;
            Block * b = find(threads[count], 1);
            if (!b) continue;
            for (u32 j = 0; j < b->count; ++j) free(b->objects[j]);
            free(b->objects);
            free(b);
        }
    }
}

static void * must(void * memory)
{
    if (!memory) abort();
    return memory;
}

void * __emutls_get_address(Variable * v)
{
    if (!*(u32 volatile *)&v->index)
    {
        int state = sceKernelCpuSuspendIntr();
        if (!v->index) v->index = ++variables;
        sceKernelCpuResumeIntr(state);
    }
    SceUID thread = sceKernelGetThreadId();
    Block * b = find(thread, 0);
    if (!b)
    {
        free_dead_threads();
        b = must(calloc(1, sizeof *b));
        b->thread = thread;
        int state = sceKernelCpuSuspendIntr();
        b->next = *list(thread);
        *list(thread) = b;
        sceKernelCpuResumeIntr(state);
    }
    /* Only this thread changes its block, as long as it lives. */
    if (v->index > b->count)
    {
        u32 count = (v->index + 7) & ~7u;
        b->objects = must(realloc(b->objects, count * sizeof(void *)));
        memset(b->objects + b->count, 0, (count - b->count) * sizeof(void *));
        b->count = count;
    }
    void ** object = &b->objects[v->index - 1];
    if (!*object)
    {
        *object = must(memalign(v->align < 8 ? 8 : v->align, v->size ? v->size : 1));
        if (v->first) memcpy(*object, v->first, v->size); else memset(*object, 0, v->size);
    }
    return *object;
}
