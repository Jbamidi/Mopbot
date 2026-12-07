#include <stddef.h>
void *memset(void *p,int value,size_t n) {
 volatile unsigned char *d=p; for(size_t i=0;i<n;++i) d[i]=(unsigned char)value; return p;
}
void *memcpy(void *d,const void *s,size_t n) {
 volatile unsigned char *to=d; const unsigned char *from=s;
 for(size_t i=0;i<n;++i) to[i]=from[i];
 return d;
}
