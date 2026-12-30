/* The little that libsupc++ and the unwinder ask of a C library. */
typedef __SIZE_TYPE__ size_t;
extern char __eh_frame[]; void __register_frame_info (const void *, void *); void __deregister_frame_info (const void *);
static long object[12]; static char heap[262144] __attribute__((aligned (16))); static size_t top;
void eh_init (void) { __register_frame_info (__eh_frame, object); }
void *malloc (size_t n) { void *p = heap + top; top += (n + 15) & -16; return top <= sizeof heap ? p : 0; }
void free (void *p) { (void) p; }
void *calloc (size_t a, size_t b) { return malloc (a * b); }
void put (const char *);
int strcmp (const char *a, const char *b) { while (*a && *a == *b) a++, b++; return (unsigned char) *a - (unsigned char) *b; }
char *getenv (const char *s) { (void) s; return 0; }
char *secure_getenv (const char *s) { (void) s; return 0; }
unsigned long strtoul (const char *s, char **e, int b) { (void) s; (void) e; (void) b; return 0; }
/* What threads.sh asks of the system, for these programs of one thread. */
int sceKernelGetThreadId (void) { return 1; }
int sceKernelCreateSema (const char *n, unsigned a, int f, int m, void *o) { (void) n; (void) a; (void) f; (void) m; (void) o; return 1; }
int sceKernelDeleteSema (int s) { (void) s; return 0; }
int sceKernelWaitSema (int s, int c, unsigned *t) { (void) s; (void) c; (void) t; return 0; }
int sceKernelSignalSema (int s, int c) { (void) s; (void) c; return 0; }
int sceKernelDelayThread (unsigned t) { (void) t; return 0; }
unsigned sceKernelCpuSuspendIntr (void) { return 1; }
void sceKernelCpuResumeIntr (unsigned s) { (void) s; }
int sceKernelReferThreadStatus (int t, void *i) { (void) t; (void) i; return -1; }
void *memalign (size_t a, size_t n) { char *p = malloc (n + a); return p ? (void *) (((size_t) p + a - 1) & -a) : 0; }
void *realloc (void *p, size_t n) { size_t i; char *q = malloc (n); for (i = 0; p && q && i < n; i++) q[i] = ((char *) p)[i]; return q; }
