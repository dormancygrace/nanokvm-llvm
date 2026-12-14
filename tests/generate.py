"""Generate ordinary C and a separate scalar oracle. No vector types or pragmas."""
from pathlib import Path
import sys
d=Path(sys.argv[1])
d.mkdir(exist_ok=True)
decl=[]; kernels=[]; oracle=[]; tests=[]
ops={'add':'x+y','sub':'x-y','xor':'x^y','or':'x|y','and':'x&y','mul':'(unsigned)x*y',
     'shl':'(unsigned)x<<3','shr':'x>>2','sar':'x>>3','mask':'x^k','mix':'(x^y)+17',
     'umin':'x<y?x:y','umax':'x>y?x:y','smin':'x<y?x:y','smax':'x>y?x:y'}
for bits,t in [(8,'char'),(16,'short'),(32,'int')]:
 for op,e in ops.items():
  name=op+str(bits)
  T=('signed ' if op in ['sar','smin','smax'] else 'unsigned ')+t
  args=f'{T} *dst,const {T} *a,const {T} *b,unsigned n,{T} k'
  decl.append(f'extern void {name}({args});')
  body=f'''({args}) {{
    for(unsigned i=0; i<n; ++i) {{
      {T} x=a[i], y=b[i];
      dst[i]=({T})({e});
    }}
}}'''
  kernels.append(f'__attribute__((noinline)) void {name}'+body)
  oracle.append(f'static __attribute__((noinline)) void ref_{name}'+body)
  tests.append(f'''{{
  static {T} dst[280], ref[280], b[280];
  for(unsigned i=0;i<280;i++) {{ dst[i]=ref[i]=({T})next(); b[i]=({T})next(); }}
  for(unsigned n=0;n<=257;n++) {{
    for(unsigned j=0;j<5;j++) {{
      unsigned aoff=3+(n%4), off=j==0?aoff:j==1?aoff+1:j==2?aoff-1:5;
      {T} k=({T})next();
      {name}(dst+off,j>=3?b+aoff:dst+aoff,j==4?dst+off+3:b+2,n,k);
      ref_{name}(ref+off,j>=3?b+aoff:ref+aoff,j==4?ref+off+3:b+2,n,k);
      for(unsigned i=0;i<280;i++)if(dst[i]!=ref[i])return {len(tests)+1};
    }}
  }}
}}''')
(d/'loops.c').write_text('\n'.join(kernels))
(d/'oracle.c').write_text('\n'.join(decl+oracle)+'''
static unsigned seed=0xc906;
static unsigned next(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
int main(void){
'''+'\n'.join(tests)+'\nreturn 0; }\n')
print(len(tests),'functions,',len(tests)*258*5,'cases')
