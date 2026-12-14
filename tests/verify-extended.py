"""Decode only the new compiler's instruction words with GNU XTheadVector."""
import re,subprocess as sp,sys,json,struct
from pathlib import Path
obj,policy=sys.argv[1:]
expected=json.loads(Path('expected.json').read_text())
def run(tool,*args,**kw):
 return sp.check_output(['riscv64-linux-gnu-'+tool,*args],text=True,**kw)
names={}
words=[]
for line in run('objdump','-d',obj).splitlines():
 if m:=re.match(r'^[a-f0-9]+ <([^>]+)>:',line):
  if not m[1].startswith('.'):fn=m[1]
 if not (m:=re.match(r'\s*[a-f0-9]+:\s+([a-f0-9]{8})\s',line)):continue
 w=int(m[1],16)
 if (w&127)==87 or (w&127 in (7,39) and w>>12&7 in (0,5,6,7)):
  names[len(words)]=fn
  words.append(w)
ref=Path(obj+'.raw')
data=b''.join(struct.pack('<I',w) for w in words)
ref.write_bytes(data)
def assemble(code):run('as','-march=rv64gc_xtheadvector','-o',str(ref)+'.o','-',input=code+'\n')
assemble('.incbin "'+str(ref)+'"')
decoded={}
asm=[]
for line in run('objdump','-D','-j','.text',str(ref)+'.o').splitlines():
 m=re.match(r'^\s*([a-f0-9]+):\s+([a-f0-9]{8})\s+(.*)',line)
 if not m:continue
 fn=names[int(m[1],16)//4]
 ins=m[3].split('#')[0].strip()
 assert ins.startswith('th.v') and 'dot' not in ins,(fn,ins)
 asm.append(ins)
 decoded.setdefault(fn,[]).append(ins.split()[0][3:])
assert len(asm)==len(words)
assemble('\n'.join(asm))
run('objcopy','-O','binary','-j','.text',str(ref)+'.o',str(ref)+'.bin')
assert Path(str(ref)+'.bin').read_bytes()==data
Path(obj+'.instructions').write_text(json.dumps(decoded,indent=2))
assert policy in ('auto','force')
if re.fullmatch(r'e[1248]\.o',obj):
 m=int(obj[1])
 groups=[1<<((w>>20)&3) for w in words if w&0xff0fffff==0x7057]
 assert max(groups)==m,(obj,groups)
for fn,ops in expected.items():
 if policy=='auto' and fn in ('xdivu64','xremu64','xdiv64','xrem64') and fn not in decoded:continue
 for op in ops:
  assert set(op.split('|')).intersection(decoded.get(fn,[])),('MISSING',fn,op,decoded.get(fn))
print(obj,len(decoded),'functions',len(asm),'GNU verified words')
