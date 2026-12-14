"""Infer fixed fields from independent GNU assembler probes. No binutils headers."""
import subprocess as sp,re,struct,sys
from pathlib import Path
def batch(lines):
 p=sp.run(['riscv64-linux-gnu-as','-march=rv64gc_xtheadvector','-o','probe.o','-'],input='\n'.join(lines)+'\n',text=True,capture_output=True)
 bad={int(n)-1 for n in re.findall(r'(?:input\}|-):(\d+): (?:Error|Warning):',p.stderr)}
 if p.returncode and not bad:sys.exit(p.stderr[:500])
 return bad
def encode(lines):
 assert not batch(lines)
 sp.run(['riscv64-linux-gnu-objcopy','-O','binary','-j','.text','probe.o','probe.bin'],check=True)
 data=Path('probe.bin').read_bytes()
 assert len(data)==4*len(lines),(len(data),len(lines))
 return [v for v, in struct.iter_unpack('<I',data)]
def render(n,form,args,mask=False):
 def arg(t,v):
  if t=='a':return f'(x{v})'
  if t=='i':return str(v)
  if t=='m':return 'v0'
  return t+str(v)
 return n+' '+','.join(arg(t,v) for t,v in zip(form,args))+(',v0.t' if mask else '')
names=[s for s in Path('insts').read_text().split() if not re.search(r'^th\.(vamo|vmaqa|vsetvli|vmsgeu?\.vx)',s) and not re.search(r'seg[3-8]',s)]
samples={}
for n in names:
 for f in 'v vv vvv vvx vxv vvf vfv vvi vvim vvvm vvxm vvfm xv xvx fv vf vx vi va vax vav xxx'.split():
  samples[render(n,f,[8,10,12,0])]=n,f
bad=batch(samples)
forms={}
for i,(line,(n,f)) in enumerate(samples.items()):
 if i not in bad:
  if n in forms: print('duplicate',n,f,forms[n])
  forms[n]=f
print('unmatched',sorted(set(names)-forms.keys()))
masks=batch([render(n,f,[8,10,11,0],True) for n,f in forms.items()])
codes=[]
probes=[]
for i,(n,f) in enumerate(forms.items()):
 for vals in [[0]*4,[1,2,3,0],[6,7,8,0]]:
  probes.append(render(n,f,vals))
 if i not in masks:probes.append(render(n,f,[1,2,3,0],True))
bad=batch(probes)
print('odd',len(bad),[probes[i] for i in sorted(bad)][:10])
if bad:sys.exit(1)
it=iter(encode(probes))
for i,(n,f) in enumerate(forms.items()):
 zero,a,b=next(it),next(it),next(it)
 base=zero
 fmt=''
 for offset in (7,15,20):
  v0=(zero>>offset)&31;v1=(a>>offset)&31;v2=(b>>offset)&31
  if v0==v1==v2:fmt+='-';continue
  assert v0 in (0,31) and v2-v1==5,(n,v0,v1,v2)
  idx=v1+(v0==31)
  assert 1<=idx<=len(f)
  fmt+=str(idx)
  base&=~(31<<offset)
  if v0==31:f=f.replace('i','p')
 if 'i' in f and batch([render(n,f,[-1]*0+[8,-1 if f[1]=='i' else 16,-1,0])]):f=f.replace('i','u')
 if i not in masks:
  v=next(it)
  assert a^v==1<<25 and a>v,(n,a,v)
  f+='?'
 if 'seg2' in n:base &= ~(7<<29)
 codes.append(f'{{"{n}", "{f}", "{fmt}", 0x{base:08X}}},')
Path('ops.inc').write_text('\n'.join(codes)+'\n')
print(len(codes))
