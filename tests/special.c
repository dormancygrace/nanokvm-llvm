typedef unsigned u;
typedef unsigned long ul;
#define LOOP(name,D,S,T,expr) void name(D *restrict d,const S *restrict a,const T *restrict b,u n){for(u i=0;i<n;i++) d[i]=expr;}
LOOP(xhalf,_Float16,_Float16,_Float16,a[i]+b[i])
LOOP(xhalfprod,_Float16,_Float16,_Float16,a[i]*b[i])
LOOP(xwide,ul,u,u,(ul)a[i]*b[i])
LOOP(xwides,long,int,int,(long)a[i]*b[i])
LOOP(xwidemix,long,int,u,(long)a[i]*b[i])
LOOP(xwsub,long,int,int,(long)a[i]-b[i])
float xfdot(const float *a,const float*b,u n){float s=0;for(u i=0;i<n;i++)s+=a[i]*b[i];return s;}
typedef unsigned V __attribute__((vector_size(16)));
void xrev(V*d,const V*a){*d=__builtin_shufflevector(*a,*a,3,2,1,0);}
