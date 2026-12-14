typedef unsigned u;
typedef unsigned long ul;
typedef unsigned short H;
void xhalf(H*,H*,H*,u);
void xhalfprod(H*,H*,H*,u);
void xwide(ul*,u*,u*,u);
void xwides(long*,int*,int*,u);
void xwidemix(long*,int*,u*,u);
void xwsub(long*,int*,int*,u);
float xfdot(float*,float*,u);
void xrev(u*,u*);
static H a[260],b[260],c[260];
static u x[260] __attribute__((aligned(16))),y[260] __attribute__((aligned(16)));
static ul z[260];
static int i[260],j[260];static long k[260];
static float p[260],q[260];
int main(void){
 for(u h=0;h<260;h++){
 a[h]=(h&1)?0x3c00:0xbc00;b[h]=0x4000;
 x[h]=123456789u*h+1;y[h]=0x90000000u+312349*h;
 i[h]=(int)x[h];j[h]=(int)y[h];
 p[h]=((int)h%13-6)*0.125f;q[h]=(h%17)*0.25f;
 }
 for(u n=0;n<=257;n++){
 xhalf(c,a,b,n);for(u h=0;h<n;h++)if(c[h]!=((h&1)?0x4200:0x3c00))return 1;
 xhalfprod(c,a,b,n);for(u h=0;h<n;h++)if(c[h]!=((h&1)?0x4000:0xc000))return 2;
 xwide(z,x,y,n);for(u h=0;h<n;h++)if(z[h]!=(ul)x[h]*y[h])return 3;
 xwides(k,i,j,n);for(u h=0;h<n;h++)if(k[h]!=(long)i[h]*j[h])return 4;
 xwidemix(k,i,y,n);for(u h=0;h<n;h++)if(k[h]!=(long)i[h]*y[h])return 5;
 xwsub(k,i,j,n);for(u h=0;h<n;h++)if(k[h]!=(long)i[h]-j[h])return 6;
 float v=0;for(u h=0;h<n;h++)v+=p[h]*q[h];if(v!=xfdot(p,q,n))return 7;
 }
 xrev(y,x);for(u h=0;h<4;h++)if(y[h]!=x[3-h])return 8;
 return 0;
}
