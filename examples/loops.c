typedef unsigned long W;
typedef unsigned int U;
typedef unsigned short H;
typedef unsigned char C;
#define CAT0(a,b) a##b
#define CAT(a,b) CAT0(a,b)
#define FN(x) CAT(x,SUF)
#define F(name,T,init,op,expr) W FN(name)(const T *p,W n,W k){T a=init;for(W i=0;i<n;i++)a op (expr);return a;}
F(sum,W,0,+=,p[i]) F(band,W,~0UL,&=,p[i]) F(bor,W,0,|=,p[i]) F(bxor,W,0,^=,p[i])
F(delta,W,0,|=,p[i]^k)
W FN(csum)(const H *p,W n,W k){U a=0;for(W i=0;i<n;i++)a+=p[i];return a;}
W FN(mask)(const W*p,W n,W k){W v=0;for(W i=0;i<n;i++)v|=p[i]^p[i+n];return v;}
W FN(copy)(const C*restrict p,W n,W d){C*restrict a=(C*)d;for(W i=0;i<n;i++)a[i]=p[i];return 0;}
W FN(stream)(const W*restrict p,W n,W d){W*restrict a=(W*)d;for(W i=0;i<n;i++)a[i]=p[i]^p[i+n];return 0;}
W FN(two)(const W*p,W n,W k){W a=0,b=0;for(W i=0;i<n;i++){a+=p[i];b+=p[i+n];}return a^b;}
