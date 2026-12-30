/* The locks of the PSP for the files of GCC that threads.sh compiles again: the search of the tables of exceptions, the memory of
   exceptions, and the static variables of functions. It stands in for the file of the same name that GCC chose without threads. */
#ifndef PSP_GTHR_DEFAULT_H
#define PSP_GTHR_DEFAULT_H

#define __GTHREADS 1
#define __GTHREAD_HAS_COND 1

#ifdef __cplusplus
extern "C" {
#endif

/* Those of pspsdk, whose headers do not go with these files. */
extern int sceKernelCreateSema(char const * name, unsigned attributes, int first, int most, void * options);
extern int sceKernelDeleteSema(int sema);
extern int sceKernelWaitSema(int sema, int count, unsigned * timeout);
extern int sceKernelPollSema(int sema, int count);
extern int sceKernelSignalSema(int sema, int count);
extern int sceKernelGetThreadId(void);
extern int sceKernelDelayThread(unsigned microseconds);
extern unsigned sceKernelCpuSuspendIntr(void);
extern void sceKernelCpuResumeIntr(unsigned state);

typedef struct { int volatile sema; } __gthread_mutex_t;  /* The semaphore is made by the first who locks. */
typedef struct { __gthread_mutex_t mutex; int volatile owner; int depth; } __gthread_recursive_mutex_t;
typedef struct { int volatile done; __gthread_mutex_t mutex; } __gthread_once_t;
typedef int __gthread_cond_t;
typedef int __gthread_key_t;

#define __GTHREAD_MUTEX_INIT { 0 }
#define __GTHREAD_RECURSIVE_MUTEX_INIT { { 0 }, 0, 0 }
#define __GTHREAD_ONCE_INIT { 0, { 0 } }
#define __GTHREAD_COND_INIT 0

static inline int __gthread_active_p(void) { return 1; }

static inline int __gthread_sema(__gthread_mutex_t * m)
{
  if (!m->sema)
    {
      int mine = sceKernelCreateSema("gcc", 0, 1, 1, 0);
      if (mine <= 0) return mine;
      unsigned state = sceKernelCpuSuspendIntr();
      int late = m->sema != 0;
      if (!late) m->sema = mine;
      sceKernelCpuResumeIntr(state);
      if (late) sceKernelDeleteSema(mine);
    }
  return m->sema;
}
static inline int __gthread_mutex_lock(__gthread_mutex_t * m) { return sceKernelWaitSema(__gthread_sema(m), 1, 0) < 0; }
static inline int __gthread_mutex_trylock(__gthread_mutex_t * m) { return sceKernelPollSema(__gthread_sema(m), 1) < 0; }
static inline int __gthread_mutex_unlock(__gthread_mutex_t * m) { return sceKernelSignalSema(m->sema, 1) < 0; }
static inline int __gthread_mutex_destroy(__gthread_mutex_t * m)
{
  int sema = m->sema;
  m->sema = 0;
  return sema && sceKernelDeleteSema(sema) < 0;
}

static inline int __gthread_recursive_mutex_lock(__gthread_recursive_mutex_t * m)
{
  int me = sceKernelGetThreadId();
  if (m->owner != me)  /* Only this thread writes its own number there. */
    {
      if (__gthread_mutex_lock(&m->mutex)) return 1;
      m->owner = me;
    }
  ++m->depth;
  return 0;
}
static inline int __gthread_recursive_mutex_unlock(__gthread_recursive_mutex_t * m)
{
  if (--m->depth) return 0;
  m->owner = 0;
  return __gthread_mutex_unlock(&m->mutex);
}
static inline int __gthread_recursive_mutex_destroy(__gthread_recursive_mutex_t * m) { return __gthread_mutex_destroy(&m->mutex); }

static inline int __gthread_once(__gthread_once_t * once, void (*function)(void))
{
  if (once->done) return 0;
  if (__gthread_mutex_lock(&once->mutex)) return 1;
  if (!once->done) { function(); once->done = 1; }
  return __gthread_mutex_unlock(&once->mutex);
}

/* Who waits looks again after a while: this happens only when two threads come to the same static variable together. */
static inline int __gthread_cond_broadcast(__gthread_cond_t * c) { (void)c; return 0; }
static inline int __gthread_cond_wait(__gthread_cond_t * c, __gthread_mutex_t * m)
{
  (void)c;
  __gthread_mutex_unlock(m);
  sceKernelDelayThread(200);
  return __gthread_mutex_lock(m);
}
static inline int __gthread_cond_wait_recursive(__gthread_cond_t * c, __gthread_recursive_mutex_t * m)
{
  (void)c;
  __gthread_recursive_mutex_unlock(m);
  sceKernelDelayThread(200);
  return __gthread_recursive_mutex_lock(m);
}
static inline int __gthread_cond_destroy(__gthread_cond_t * c) { (void)c; return 0; }

#ifdef __cplusplus
}
#endif
#endif
