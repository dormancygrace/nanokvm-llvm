void add32(unsigned *restrict out,const unsigned *a,const unsigned *b,unsigned long n) {
 for (unsigned long i=0;i<n;i++) out[i]=a[i]+b[i];
}
void xor8(unsigned char *restrict out,const unsigned char *a,unsigned long n,unsigned char mask) {
 for (unsigned long i=0;i<n;i++) out[i]=a[i]^mask;
}
void mix16(unsigned short *restrict out,const unsigned short *a,const unsigned short *b,unsigned long n) {
 for (unsigned long i=0;i<n;i++) out[i]=(a[i]^b[i])+17;
}
