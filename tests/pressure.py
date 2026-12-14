print('target triple = "riscv64-unknown-linux-gnu"')
for k in range(4):
 m=1<<k
 ty=f'<vscale x {8*m} x i8>'
 suf=f'nxv{8*m}i8'
 load='@llvm.xtheadvector.vle.v.'+suf
 store='@llvm.xtheadvector.vse.v.'+suf
 print(f'declare {ty} {load}(ptr,i64 immarg)\ndeclare void {store}({ty},ptr,i64 immarg)')
 print(f'define void @test{m}(ptr %base,ptr %out) {{')
 for i in range(36//m+1):
  print(f'%p{i} = getelementptr i8, ptr %base, i64 {i*16*m}\n%v{i} = call {ty} {load}(ptr %p{i}, i64 {k})')
 for i in range(36//m+1):
  print(f'%o{i} = getelementptr i8, ptr %out, i64 {i*16*m}\ncall void {store}({ty} %v{i}, ptr %o{i}, i64 {k})')
 print('ret void\n}')
