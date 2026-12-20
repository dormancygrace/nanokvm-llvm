from pathlib import Path
import os,subprocess as sp
L,S,X,B=[Path(os.environ[n]) for n in ['L','S','X','B']]
T=S/'llvm/tools';O=B/'obj'
utilities=['llvm-objdump','llvm-ar','llvm-nm','llvm-objcopy','llvm-readobj','llvm-size']
for tool in ['clang','lld',*(name.replace('-','_') for name in utilities)]:
 p=O/(tool+'-main.cpp')
 s=(S/'llvm/cmake/modules/llvm-driver-template.cpp.in').read_text().replace('@TOOL_NAME@',tool).replace('@INITLLVM_ARGS@','')
 if not p.exists() or p.read_text()!=s:p.write_text(s)
for name in utilities:
 for td in sorted((T/name).glob('*Opts.td')):
  if td.name == 'CommonOpts.td':continue
  # nm, readobj and size each include a different file called Opts.inc.
  sp.run(['llvm-tblgen','--write-if-changed','-I',S/'llvm/include','-I',td.parent,'-gen-opt-parser-defs',td,'-o',td.with_suffix('.inc')],check=True)
cflags=sp.check_output(['llvm-config','--cxxflags'],text=True).strip()
out=['''rule compile
  command = clang++ -I'''+str(T/'llvm-mca')+''' -Iinc -I'''+str(L)+' -I'+str(L/'GISel')+' '+cflags+''' -DNDEBUG -Werror -O1 -fvisibility=hidden -ffunction-sections -fdata-sections -MMD -MF $out.d $target_include -c $in -o $out
  depfile = $out.d
  deps = gcc
rule link
  command = clang++ -fuse-ld=lld -Wl,--fatal-warnings -Wl,--gc-sections -Wl,--as-needed -Wl,-O1 -L'''+str(X/'lib')+''' -o $out $in $extra -pthread -ldl -lm -lz -lzstd -l:libxml2.so.16 '''+str(X)+'''/lib/libLLVM*.a '''+str(X)+'''/lib/libPolly*.a
  pool = link_pool
pool link_pool
  depth = 2''']
def group(paths, include=None):
 names=[]
 for p in paths:
  name='obj/'+('Clang' if 'clang/lib/' in str(p) else '')+p.stem+'.o'
  out.append(f'build {name}: compile {p}')
  if include:
   out.append(f'  target_include = -I{include}')
  names.append(name)
 return ' '.join(names)
common=group([S/'llvm/lib/IR/Intrinsics.cpp',S/'llvm/lib/TargetParser/RISCVISAInfo.cpp',S/'llvm/lib/TargetParser/RISCVTargetParser.cpp',*sorted(L.rglob('*.cpp'))])
arm=S/'llvm/lib/Target/AArch64'
common+=' '+group([S/'llvm/lib/TargetParser/AArch64TargetParser.cpp',
                   arm/'MCTargetDesc/AArch64MCTargetDesc.cpp',
                   arm/'AArch64Subtarget.cpp',arm/'AArch64TargetTransformInfo.cpp'],arm)
frontend=[S/'clang/lib'/f for f in ('Sema/SemaRISCV.cpp','CodeGen/CodeGenTypes.cpp','CodeGen/CGExpr.cpp','Basic/Targets/RISCV.cpp')]
for tool,files,extra in [('llvm-mca',sorted((T/'llvm-mca').rglob('*.cpp')),''),('llvm-exegesis',[T/'llvm-exegesis/llvm-exegesis.cpp',*sorted((T/'llvm-exegesis/lib/RISCV').glob('*.cpp'))],''),('llvm-mc',list((T/'llvm-mc').glob('*.cpp')),''),('llc',list((T/'llc').glob('*.cpp')),''),('clang',[O/'clang-main.cpp',*frontend,*(S/'clang/tools/driver').glob('*.cpp')],'libclang*.a'),('ld.lld',[O/'lld-main.cpp',S/'lld/tools/lld/lld.cpp'],'liblld*.a')]:
 objs=group(files)
 out.append(f'build tool/bin/{tool}: link {objs} {common}\n  extra = '+(str(X/'lib'/extra) if extra else ''))

for name in utilities:
 driver=O/(name.replace('-','_')+'-main.cpp')
 objs=group([driver,*sorted((T/name).glob('*.cpp'))])
 out.append(f'build tool/bin/{name}: link {objs} {common}')

# The cost check needs the patched target objects, not the SDK's stock TTI.
probe=group([Path(__file__).resolve().parents[1]/'tests/packed-cost.cpp'])
out.append(f'build packed-cost: link {probe} {common}\n')
Path('build.ninja').write_text('\n'.join(out)+'\n')
