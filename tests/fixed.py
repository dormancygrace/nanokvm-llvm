"""Build calls to the RNU fixed-point interface using full e8,m1 groups."""
from pathlib import Path

vec, wide = '<vscale x 8 x i8>', '<vscale x 16 x i8>'
ops = [f'{op}.v{form}' for op in ('vnclip', 'vnclipu') for form in 'ixv']
ops += ['vsmul.vv', 'vsmul.vx']
ir = []
for i, op in enumerate(ops):
    clip = op.startswith('vnclip')
    ty = wide if clip else vec
    suffix = '.nxv8i8' + ('.nxv16i8' if clip else '')
    load = 'nxv16i8' if clip else 'nxv8i8'
    arg = f'{vec} %b' if op.endswith('vv') else ('i64 3' if clip else 'i64 -128')
    ir.append(f'''define void @fixed{i}(ptr %p, ptr %q, ptr %out) {{
  %a = call {ty} @llvm.xtheadvector.vle.v.{load}(ptr %p, i64 {5 if clip else 0})
  %b = call {vec} @llvm.xtheadvector.vle.v.nxv8i8(ptr %q, i64 0)
  %r = call {vec} @llvm.xtheadvector.{op}{suffix}({ty} %a, {arg}, i64 0)
  call void @llvm.xtheadvector.vse.v.nxv8i8({vec} %r, ptr %out, i64 0)
  ret void
}}''')
Path('fixed.ll').write_text('\n'.join(ir) + '\n')
