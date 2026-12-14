"""Verify every vector sequence, independent of LLVM's vectorization remarks."""
import re,struct,sys,subprocess as sp
from pathlib import Path
p=Path(sys.argv[1])
names={'add':'add','sub':'sub','xor':'xor','or':'or','and':'and','mul':'mul',
       'shl':'sll','shr':'srl','sar':'sra','mask':'xor','mix':'xor add',
       'umin':'minu','umax':'maxu','smin':'min','smax':'max'}
seen=set()
buf=bytearray()
asm=[]
sequence=None
for line in sp.check_output(['riscv64-linux-gnu-objdump','-d',p],text=True).splitlines():
 label=re.match(r'^\w+ <(\w+)>:',line)
 if label:
  assert not sequence
  func=label[1]
 instr=re.match(r'^\s*[0-9a-f]+:\s+([0-9a-f]{8})\s',line)
 if not instr:continue
 x=int(instr[1],16)
 op=x&127
 if op not in (0x57,7,39):continue
 assert op==0x57 or ((x>>12)&7)==7,(line,func)
 buf.extend(struct.pack('<I',x))
 vd,x1,v2=(x>>7)&31,(x>>15)&31,(x>>20)&31
 if x in (0x7057,0x407057,0x807057):
  assert not sequence
  if func=='nk_xor_vector':func='xor8'
  kind,bits=re.fullmatch(r'([a-z]+)(8|16|32)',func).groups()
  assert func not in seen
  seen.add(func)
  expected=names[kind].split()
  sequence=True
  asm.append(f'th.vsetvli zero,zero,e{bits},m1')
 elif op==7:
  assert sequence
  asm.append(f'th.vle.v v{vd},(x{x1})')
 elif op==39:
  assert sequence and not expected
  asm.append(f'th.vse.v v{vd},(x{x1})')
  sequence=False
 elif x>>26==23:
  assert sequence
  asm.append(f'th.vmv.v.x v{vd},x{x1}')
 else:
  assert sequence
  name=expected.pop(0)
  form={0:'vv',2:'vv',3:'vi',4:'vx',6:'vx'}[(x>>12)&7]
  if kind in ('shl','shr','sar'):assert form=='vi'
  elif kind=='mask' or (kind=='mix' and name=='add'):assert form=='vx'
  else:assert form=='vv'
  rhs={'vv':f'v{x1}','vi':str(x1),'vx':f'x{x1}'}[form]
  asm.append(f'th.v{name}.{form} v{vd},v{v2},{rhs}')
assert not sequence
if sys.argv[2]=='kernel':assert seen=={'xor8'}
else:assert seen=={name+str(width) for name in names for width in (8,16,32)},seen
ref=Path(str(p)+'.ref')
sp.run(['riscv64-linux-gnu-as','-march=rv64gc_xtheadvector','-o',ref,'-'],input='\n'.join(asm)+'\n',text=True,check=True)
binary=Path(str(ref)+'.bin')
sp.run(['riscv64-linux-gnu-objcopy','-O','binary','-j','.text',ref,binary],check=True)
assert binary.read_bytes()==buf,p
print(p,len(seen),'vector functions,',len(asm),'XTheadVector instructions identical to GNU as')
