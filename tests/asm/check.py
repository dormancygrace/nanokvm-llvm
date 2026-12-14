"""Check register fields, masks, alias expansions and immediate boundaries."""
from pathlib import Path
import subprocess as sp,sys,re
d=Path(__file__).resolve().parent
clang=[sys.argv[1],'--target=riscv64-linux-gnu','-march=rv64gc','-mabi=lp64d','-c']
xt=['-march=rv64gc_xtheadvector']
gnu=['riscv64-linux-gnu-as','-march=rv64gc_xtheadvector']
lines=[]
ops={}
for l in (d/'ops.inc').read_text().splitlines():
 n,f=re.findall('"([^"]+)"',l)[:2]
 for j in (range(2,9) if 'seg2' in n else [2]):ops[n.replace('seg2','seg'+str(j))]=f
ops.update({'th.vmsge.vx':'vvx?','th.vmsgeu.vx':'vvx?'})
for n,f in ops.items():
 for masked in range(2 if f.endswith('?') else 1):
  for v in ([8,16,24,0],[3,13,9,0],[4,0,31,0]):
   def token(t,j):
    x=v[j]
    if t=='a':return f'(x{x})'
    if t=='i':return str({8:-16,3:15,4:-2}[v[0]])
    if t=='u':return str({8:31,3:0,4:17}[v[0]])
    if t=='p':return str({8:-15,3:16,4:-2}[v[0]])
    if t=='m':return 'v0'
    return t+str(x)
   lines.append(n+' '+','.join(token(t,i) for i,t in enumerate(f.rstrip('?')))+(',v0.t' if masked else ''))
for e in [8,16,32,64]:
 for m in [1,2,4,8]:
  for r in ['a1,a2','zero,zero']:
   lines.append(f'th.vsetvli {r},e{e},m{m},d1')
lines+=['th.vle.v v4,(s7)','th.vfmacc.vf v8,fa3,v22','th.vsetvli t0,a0,e16']
Path('positive.s').write_text('\n'.join(lines)+'\n')
def binfile(cmd,path):
 sp.run(cmd+['positive.s','-o',path+'.o'],check=True)
 sp.run(['riscv64-linux-gnu-objcopy','-O','binary','-j','.text',path+'.o',path+'.bin'],check=True)
 return Path(path+'.bin').read_bytes()
a=binfile(gnu,'gnu')
b=binfile(clang+xt,'llvm')
if a!=b:
 pos=next(j for j in range(min(len(a),len(b))) if a[j]!=b[j])//4
 print(pos,lines[max(0,pos-12):pos+2],a[4*pos:4*pos+4].hex(),b[4*pos:4*pos+4].hex())
 raise AssertionError('encoding mismatch')
print(len(ops)+1,'mnemonics and aliases,',len(lines),'lines,',len(a)//4,'instructions identical to GNU as')
bad=['th.vdot.vv v8,v16,v24','th.vdotu.vv v8,v16,v24','th.vfdot.vv v8,v16,v24','th.vmaqa.vv v8,v16,v24',
 'th.vsetvli zero,zero,e32,m1,d2','th.vsetvli zero,zero,e128,m1','th.vsetvli zero,zero,e8,m3','th.vadd.vv v4,a1,v3',
 'th.vadd.vv v1,v3,v4,v1.t','th.vadd.vi v8,v16,16','th.vadd.vi v8,v16,-17','th.vsll.vi v8,v16,-1','th.vle.v v1,(fa0)',
 'th.vmsge.vx v0,v8,a0,v0.t','th.vlseg8e.v v31,(a0)','th.vsetvli zero,zero,e8,m1,d4','th.vadd.vv v0,v1,v2,foo']
bad += [
 'th.vnsrl.vv v8,v8,v16',
 'th.vnsrl.vv v9,v8,v16',
 'th.vfncvt.f.f.v v8,v8',
 'th.vmadc.vvm v8,v8,v16,v0',
 'th.vmsbc.vxm v8,v8,a0,v0',
 'th.vmadc.vvm v16,v8,v16,v0',
 'th.vnclip.vi v8,v8,2',
 'th.vncvt.x.x.v v9,v8',
]
Path('negative.s').write_text('\n'.join(bad)+'\n')
p=sp.run(clang+xt+['negative.s','-o','bad.o'],text=True,capture_output=True)
assert p.returncode and set(map(int,re.findall('negative.s:([0-9]+):[0-9]+: error:',p.stderr)))==set(range(1,len(bad)+1)),p.stderr
for flags in [[],xt+['-march=rv64gcv_xtheadvector'],xt+['-march=rv64gc_zve32x_xtheadvector']]:
 p=sp.run(clang+flags+['-x','assembler','-','-o','bad.o'],text=True,input='th.vadd.vv v8,v16,v24\n',capture_output=True)
 assert p.returncode and 'error:' in p.stderr
print(len(bad)+3,'negative assembly tests PASS')

# Verify the vendor CSR spellings, gating and the underlying 12-bit numbers.
csrs = {'vstart':8,'vxsat':9,'vxrm':10,'vl':0xc20,'vtype':0xc21,'vlenb':0xc22}
source = ''.join(f'csrr a0,th.{reg}\n' for reg in csrs)
for flags in [[],xt]:
 p=sp.run(clang+flags+['-x','assembler','-','-o','csr.o'],text=True,input=source,capture_output=True)
 if not flags:
  assert p.returncode and p.stderr.count('error:')==len(csrs),p.stderr
  continue
 assert not p.returncode,p.stderr
 sp.run(['riscv64-linux-gnu-objcopy','-O','binary','-j','.text','csr.o','csr.bin'],check=True)
 assert Path('csr.bin').read_bytes()==b''.join(((n<<20)|0x2573).to_bytes(4,'little') for n in csrs.values())
 dump=sp.check_output([Path(sys.argv[1]).with_name('llvm-objdump'),'-d','csr.o'],text=True)
 assert re.findall(r'csrr\s+a0, th\.(\w+)',dump)==list(csrs),dump
print('Six XTheadVector CSR aliases PASS')
