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
