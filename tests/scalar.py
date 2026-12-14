"""Check immediate boundaries and operand order before scalar legalization."""
import subprocess
import sys

llc = [sys.argv[1], '-mtriple=riscv64-linux-gnu', '-mattr=+xtheadvector,+m,+a,+f,+d,+c',
       '-mtune=thead-c906', '-verify-machineinstrs', '-o', '-']
for bits, op, k, reverse, want in [
    (32, 'add', 15, False, 'vadd.vi'), (32, 'add', 16, False, 'vadd.vx'),
    (32, 'add', -16, False, 'vadd.vi'), (32, 'add', -17, False, 'vadd.vx'),
    (8, 'and', 240, False, 'vand.vi'), (32, 'and', 3, True, 'vand.vi'),
    (64, 'shl', 31, False, 'vsll.vi'), (64, 'shl', 32, False, 'vsll.vx'),
    (32, 'sub', 3, True, 'vsub.vv'), (32, 'shl', 3, True, 'vsll.vv'),
]:
    ty = f'<{128 // bits} x i{bits}>'
    a, b = '%x', f'splat (i{bits} {k})'
    if reverse:
        a, b = b, a
    ir = f"""define void @f(ptr %p, ptr %q) {{
  %x = load {ty}, ptr %p, align 16
  %y = {op} {ty} {a}, {b}
  store {ty} %y, ptr %q, align 16
  ret void
}}"""
    asm = subprocess.check_output(llc, input=ir, text=True)
    matches = [line for line in asm.splitlines() if 'th.' + want in line]
    assert len(matches) == 1, (ir, asm)
    if want.endswith('.vi'):
        assert matches[0].endswith(', ' + str(-16 if k == 240 else k)), matches
print('Scalar forms and immediate boundaries PASS')
