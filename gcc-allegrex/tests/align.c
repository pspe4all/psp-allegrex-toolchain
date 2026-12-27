#ifdef __cplusplus
#define _Alignof alignof
#endif
typedef float V2 __attribute__((vector_size(8))); typedef float V4 __attribute__((vector_size(16))); typedef float V8 __attribute__((vector_size(32))); typedef float V16 __attribute__((vector_size(64)));
struct A{char c;V2 v;}; struct B{char c;V4 v;}; struct C{char c;V8 v;}; struct D{char c;V16 v;}; struct E{char c; char d __attribute__((aligned));};
struct B b[2]; V4 gv;
int al[] = {sizeof(struct A),sizeof(struct B),sizeof(struct C),sizeof(struct D),__alignof__(V4),_Alignof(V4),__alignof__(struct B),sizeof(struct E),__BIGGEST_ALIGNMENT__,sizeof b,__alignof__(b[0].v), __alignof__(gv)};
