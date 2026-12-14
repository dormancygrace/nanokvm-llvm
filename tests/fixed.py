"""Build calls to the RNU fixed-point interface at m1 and m2."""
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
# e8,m2 clip reads an m4 source. The products use e16/e32/e64,m2.
for i, cfg in enumerate((1, 5, 9, 13), 8):
    v = '<vscale x 16 x i8>'
    w = '<vscale x 32 x i8>' if i == 8 else v
    src = 'nxv32i8' if i == 8 else 'nxv16i8'
    op = 'vnclip.vi.nxv16i8.nxv32i8' if i == 8 else 'vsmul.vv.nxv16i8'
    rhs = 'i64 3' if i == 8 else f'{v} %b'
    ir.append(f"""define void @fixed{i}(ptr %p, ptr %q, ptr %out) {{
  %a = call {w} @llvm.xtheadvector.vle.v.{src}(ptr %p, i64 {6 if i == 8 else cfg})
  %b = call {v} @llvm.xtheadvector.vle.v.nxv16i8(ptr %q, i64 {cfg})
  %r = call {v} @llvm.xtheadvector.{op}({w} %a, {rhs}, i64 {cfg})
  call void @llvm.xtheadvector.vse.v.nxv16i8({v} %r, ptr %out, i64 {cfg})
  ret void
}}""")
Path('fixed.ll').write_text('\n'.join(ir) + '\n')
