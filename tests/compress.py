"""Check packed prefixes in lane order. The inactive tail may be unspecified."""
from pathlib import Path

ir, calls, decl = [], [], []
for cfg in range(16):
    e, m = 8 << (cfg >> 2), 1 << (cfg & 3)
    n = 128 * m // e
    ty, mask = f'<{n} x i{e}>', f'<{n} x i1>'
    name = f'pack_{cfg}'
    pred = 'eq' if cfg & 1 else 'ne'
    fill = 'undef' if cfg < 4 else 'poison'
    use = f'%inv = xor {ty} %v, splat (i{e} -1)' if cfg < 4 else ''
    result = '%inv' if cfg < 4 else '%v'
    ir.append(f'''define void @{name}(ptr %p, ptr %q, ptr %out) {{
  %a = load {ty}, ptr %p, align 16
  %b = load {ty}, ptr %q, align 16
  %mask = icmp {pred} {ty} %b, zeroinitializer
  %v = call {ty} @llvm.experimental.vector.compress.v{n}i{e}({ty} %a, {mask} %mask, {ty} {fill})
  {use}
  store {ty} {result}, ptr %out, align 16
  ret void
}}''')
    decl.append(f'extern void {name}(char *, char *, char *);')
    calls.append(f'  if (check({name}, {e//8}, {n}, {cfg&1})) return {cfg+1};')
Path('compress.ll').write_text('\n'.join(ir) + '\n')
Path('compress.c').write_text('\n'.join(decl) + """
static char a[128] __attribute__((aligned(16))), b[128] __attribute__((aligned(16))), out[144] __attribute__((aligned(16)));
static int check(void (*fn)(char *, char *, char *), int size, int n, int inv) {
  for (int k = 0; k < 17; ++k) {
    for (int i = 0; i < 128; ++i) {
      a[i] = 171 * i + 37;
      b[i] = (i / size * 13 % 16) < k;
    }
    for (int i = 0; i < 144; ++i) out[i] = 42;
    fn(a, b, out);
    int j = 0;
    for (int i = 0; i < n * size; ++i)
      if (b[i] != inv && (size == 1 ? (char)~a[i] : a[i]) != out[j++]) return 1;
    for (int i = n * size; i < 144; ++i)
      if (out[i] != 42) return 1;
  }
  return 0;
}
int main(void) {
""" + '\n'.join(calls) + '\n  return 0;\n}\n')
