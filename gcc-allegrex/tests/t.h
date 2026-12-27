#ifdef __cplusplus
extern "C" {
#else
int main (void);
#endif
void flush (void); void put (const char *); void hex (unsigned); void words (const char *, const void *, int);
void sceKernelExitGame (void); void abort (void);
#ifdef __cplusplus
}
#endif
