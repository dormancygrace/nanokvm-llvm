typedef unsigned U;
typedef unsigned long W;
#define R(x,k) (((x) << (k)) | ((x) >> (32-(k))))
#define Q(a,b,c,d) do { a+=b; d^=a; d=R(d,16); c+=d; b^=c; b=R(b,12); a+=b; d^=a; d=R(d,8); c+=d; b^=c; b=R(b,7); } while(0)
#define ALL(M) M(0) M(1) M(2) M(3) M(4) M(5) M(6) M(7) M(8) M(9) M(10) M(11) M(12) M(13) M(14) M(15)
#ifndef COUNT
#define COUNT n
#endif
#ifndef ROUNDS
#define ROUNDS 10
#endif
void NAME(const U *restrict s, const U *restrict in,U *restrict out,W n) {
 for(W i=0;i<COUNT;i++){
#define INIT(j) U z##j=s[j]+((j)==12?(U)i:0),x##j=z##j;
  ALL(INIT)
  for(U r=0;r<ROUNDS;r++){
   Q(x0,x4,x8,x12);Q(x1,x5,x9,x13);Q(x2,x6,x10,x14);Q(x3,x7,x11,x15);
   Q(x0,x5,x10,x15);Q(x1,x6,x11,x12);Q(x2,x7,x8,x13);Q(x3,x4,x9,x14);
  }
#define FIN(j) out[16*i+j]=in[16*i+j]^(x##j+z##j);
  ALL(FIN)
 }
}
