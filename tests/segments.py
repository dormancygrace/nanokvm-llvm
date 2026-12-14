"""Check every legal tuple by reversing its fields, including byte guards."""
from pathlib import Path

ir, decl, tests = [], [], []
for cfg in range(16):
    m, size = 1 << (cfg & 3), 1 << (cfg >> 2)
    field = f'<vscale x {8*m} x i8>'
    for nf in range(2, 8 // m + 1):
        name = f'reverse_{nf}_{cfg}'
        ty = '{' + ', '.join([field] * nf) + '}'
        args = ', '.join(f'{field} %v{i}' for i in reversed(range(nf)))
        suffix = f'e.v.nxv{8*m}i8'
        ir.append(f'define void @{name}(ptr %p, ptr %q) {{')
        ir.append(f'  %t = call {ty} @llvm.xtheadvector.vlseg{nf}{suffix}(ptr %p, i64 {cfg})')
        for i in range(nf):
            ir.append(f'  %v{i} = extractvalue {ty} %t, {i}')
        ir.append(f'  call void @llvm.xtheadvector.vsseg{nf}{suffix}({args}, ptr %q, i64 {cfg})')
        ir.append('  ret void\n}')
        decl.append(f'extern void {name}(char *, char *);')
        tests.append(f'  if (check({name}, {nf}, {size}, {16*m*nf})) return {len(tests)+1};')
assert len(tests) == 44
Path('segments.ll').write_text('\n'.join(ir) + '\n')
Path('segments.c').write_text('\n'.join(decl) + """
static char src[256] __attribute__((aligned(128))), dst[256] __attribute__((aligned(128)));
static int check(void (*fn)(char *, char *), int fields, int size, int bytes) {
  for (int i = 0; i < 256; ++i) {
    src[i] = i * 197 + 13;
    dst[i] = 42;
  }
  fn(src + 64, dst + 64);
  for (int i = -64; i < 192; ++i) {
    int f = (i / size) % fields;
    if (dst[64+i] != (i < 0 || i >= bytes ? 42 : src[64+i+(fields-1-2*f)*size]))
      return 1;
  }
  return 0;
}
int main(void) {
""" + '\n'.join(tests) + '\n  return 0;\n}\n')
