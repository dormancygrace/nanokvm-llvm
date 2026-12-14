"""Exercise the real IR -> DAG -> MC path independently of vectorizer heuristics."""
import re, subprocess as sp, sys
from pathlib import Path
ops=re.findall(r'^XTV(?:_MU)?\((\w+), (\w+), (\w+)\)', Path(__file__).with_name('RISCVXTV.def').read_text(), re.M)
assert len(ops)==135
mask='<vscale x 8 x i1>'
def group(m):return f'<vscale x {8*m} x i8>'
def suffix(m):return f'nxv{8*m}i8'
count=0
with open('matrix.ll','w') as out:
 for name,op,k in ops:
  for cfg in range(16):
   sew,m=8<<(cfg>>2),1<<(cfg&3)
   if k in 'WFTNnr' and (sew==64 or m==8): continue
   if sew==8 and k!='P' and op.startswith(('vf','vmf')): continue
   if sew<32 and op in ('vlw_v','vlwu_v','vlxwu_v','vsw_v'):continue
   if sew<16 and op in ('vlh_v','vlhu_v','vlxhu_v','vsh_v'):continue
   ty=group(m)
   ret={'S':'void','E':'i64','C':mask,'Y':mask,'K':mask,'P':'i64','W':group(2*m),'F':group(2*m),'T':group(2*m)}.get(k,ty)
   suf=(suffix(2*m)+'.' if k in 'WFT' else '')+suffix(m)
   a=ty+' %a'
   b=ty+' %b'
   args={'g':['ptr %p',a],'L':['ptr %p'],'S':[a,'ptr %p'],'E':[a],'U':[a],'I':[a,'i64 7'],'Z':[],'X':['i64 7'],'G':[a,b,mask+' %mask'],'A':[a,b,a]}.get(k,[a,b])
   pred=mask+' %mask'
   args={'P':[pred],'J':[pred],'K':[pred,pred],'D':[a,pred],'M':[a,a,b,pred],'Y':[a,'i64 1'],'H':[a,'i64 1'],'Q':[a,'i64 3']}.get(k,args)
   suf='' if k in 'PK' else '.'+suf
   if k in 'Nnr':
    suf+='.'+suffix(2*m)
    args=[group(2*m)+' %wide',{'N':'i64 3','n':'i64 13','r':a}[k]]
   if k in 'FT':args=[group(2*m)+' %old',a if k=='F' else 'i64 13',b]
   if op in ('vlse_v','vsse_v'):args.append('i64 64')
   call=f'call {ret} @llvm.xtheadvector.{op.replace("_",".")}{suf}('+', '.join(args+[f'i64 {cfg}'])+')'
   print(f'define void @{op}_{cfg}(ptr %p,ptr %q) {{',file=out)
   if k not in ('Z','L','X'):
    print(f'%a = call {ty} @llvm.xtheadvector.vle.v.{suffix(m)}(ptr %p,i64 {cfg})',file=out)
    print(f'%b = call {ty} @llvm.xtheadvector.vle.v.{suffix(m)}(ptr %q,i64 {cfg})',file=out)
   if k in 'Nnr':
    print(f'%wide = call {group(2*m)} @llvm.xtheadvector.vle.v.{suffix(2*m)}(ptr %p,i64 {cfg+5})',file=out)
   if k in 'FT':
    print(f'%old = call {ret} @llvm.xtheadvector.vle.v.{suffix(2*m)}(ptr %p,i64 {cfg+5})',file=out)
   if k in 'GPJDMK':print(f'%mask = call {mask} @llvm.xtheadvector.vmseq.vv.{suffix(m)}({a},{b},i64 {cfg})',file=out)
   print(call if k=='S' else '%result = '+call,file=out)
   print('ret void\n}',file=out)
   count+=1
bin=Path(sys.argv[1])
base=[bin/'llc','-mtriple=riscv64-linux-gnu','-mattr=+xtheadvector,+m,+a,+f,+d,+c,+zfh','-mtune=thead-c906','-verify-machineinstrs','matrix.ll']
sp.run(base+['-filetype=obj','-o','matrix.o'],check=True)
asm=sp.check_output([bin/'llvm-objdump','-d','-M','no-aliases','matrix.o'],text=True)
assert '<unknown>' not in asm
groups=re.split(r'^[0-9a-f]+ <(\w+)_\d+>:\n',asm,flags=re.M)
assert (len(groups)-1)//2==count,(len(groups),count)
for op,body in zip(groups[1::2],groups[2::2]):
 assert 'th.'+op.replace('vmu_', 'v').replace('_','.')+'\t' in body,(op,body)
print(len(ops),'native intrinsic families,',count,'SEW/LMUL codegen cases PASS')
