void vol(volatile unsigned *d, const volatile unsigned *s, unsigned n) {
  for (unsigned i=0; i<n; ++i) d[i]=s[i]+1;
}
void atomic(unsigned *d, const unsigned *s, unsigned n) {
  for (unsigned i=0; i<n; ++i) __atomic_store_n(d+i,__atomic_load_n(s+i,0)+3,0);
}

void volatile64(volatile unsigned long *d,const unsigned long *s,unsigned n) {
 for(unsigned i=0;i<n;++i)d[i]=s[i]+2;
}
typedef unsigned v4 __attribute__((vector_size(16),aligned(1)));
void unaligned(v4 *d,const v4 *a,const v4 *b){ *d=*a+*b; }
