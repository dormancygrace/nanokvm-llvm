"""Check field order with reversal, rotation and an independent first field."""
from pathlib import Path

ir, decl, tests = ['declare void @clobber()'], [], []
for cfg in range(16):
    m, size = 1 << (cfg & 3), 1 << (cfg >> 2)
    field = f'<vscale x {8*m} x i8>'
    for nf in range(2, 8 // m + 1):
        for mode in ('reverse', 'rotate'):
            name = f'{mode}_{nf}_{cfg}'
            ty = '{' + ', '.join([field] * nf) + '}'
            order = reversed(range(nf)) if mode == 'reverse' else [*range(1, nf), 0]
            args = ', '.join(f'{field} %v{i}' for i in order)
            suffix = f'e.v.nxv{8*m}i8'
            ir.append(f'define void @{name}(ptr %p, ptr %q, ptr %first) {{')
            ir.append(f'  %t = call {ty} @llvm.xtheadvector.vlseg{nf}{suffix}(ptr %p, i64 {cfg})')
            if nf == 2 and mode == 'rotate':
                ir.append('  call void @clobber()')
            for i in range(nf):
                ir.append(f'  %v{i} = extractvalue {ty} %t, {i}')
            ir.append(f'  call void @llvm.xtheadvector.vse.v.nxv{8*m}i8({field} %v0, ptr %first, i64 {cfg})')
            ir.append(f'  call void @llvm.xtheadvector.vsseg{nf}{suffix}({args}, ptr %q, i64 {cfg})')
            ir.append('  ret void\n}')
            decl.append(f'extern void {name}(char *, char *, char *);')
            rotate = int(mode == 'rotate')
            tests.append(f'  if (check({name}, {nf}, {size}, {16*m*nf}, {rotate})) return {len(tests)+1};')
assert len(tests) == 88
Path('segments.ll').write_text('\n'.join(ir) + '\n')
Path('segments.c').write_text('\n'.join(decl) + """
void clobber(void) { __asm__ volatile("" ::: "memory"); }
static char first[64] __attribute__((aligned(128)));
static char src[256] __attribute__((aligned(128))), dst[256] __attribute__((aligned(128)));
static int check(void (*fn)(char *, char *, char *), int fields, int size, int bytes, int rotate) {
  for (int i = 0; i < 256; ++i) {
    src[i] = i * 197 + 13;
    dst[i] = 42;
  }
  fn(src + 64, dst + 64, first);
  for (int i = 0; i < bytes / fields; ++i)
    if (first[i] != src[64 + (i / size) * fields * size + i % size]) return 2;
  for (int i = -64; i < 192; ++i) {
    int f = (i / size) % fields;
    int source = rotate ? (f + 1) % fields : fields - 1 - f;
    if (dst[64+i] != (i < 0 || i >= bytes ? 42 : src[64+i+(source-f)*size]))
      return 1;
  }
  return 0;
}
int main(void) {
""" + '\n'.join(tests) + '\n  return 0;\n}\n')
