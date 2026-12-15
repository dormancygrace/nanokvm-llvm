"""Unforced C906 clip width, tail and CSR lifetime checks."""
from pathlib import Path
import re
import subprocess as sp
import sys

llc, cc = sys.argv[1], sys.argv[2:]
src = Path(__file__).with_name('auto-fixed.c')


def compile_c(*args):
    return sp.run([*cc, '-O3', '-S', str(src), '-o', '-', *args],
                  text=True, capture_output=True, check=True)


ir = compile_c('-emit-llvm').stdout
attr, body = re.search(r'^define [^\n]*@clip\([^\n]+ (#\d+) \{(.*?)^}', ir, re.M | re.S).groups()
assert re.search(rf'^attributes {attr} = .*"c906-clip-tail"', ir, re.M)
assert 'store <16 x i8>' in body and 'store <4 x i8>' in body
asm = compile_c().stdout.split('\nclip:')[1].split('.Lfunc_end')[0]
assert asm.count('th.vxsat') == asm.count('th.vxrm') == 2
assert asm.count('csrrwi') == asm.count('th.vnclip.vi') == 1
# Identify the backedge using the label itself, independent of block numbers.
assert re.search(r'csrrwi\s+\w+, th.vxrm, 0\s+(\.LBB\w+):.*?th\.vnclip\.vi.*?'
                 r'\bbne\s+[^\n]+, \1\n.*?csrw\s+th.vxrm,', asm, re.S), asm

# LoopVectorize consumes the hints, so inspect its input including metadata.
multi = compile_c('-DTWO_LOOPS', '-emit-llvm', '-mllvm', '-print-before=loop-vectorize',
                  '-mllvm', '-print-module-scope')
assert 'c906-clip-tail' not in multi.stdout
dump = multi.stderr
loops = re.findall(r'!llvm.loop (!\d+)', dump)
assert len(set(loops)) == 2, dump
for key, value in [('vectorize.width', 16), ('interleave.count', 1)]:
    tag = re.search(rf'^(!\d+) = !\{{!"llvm.loop.{key}", i32 {value}\}}', dump, re.M)[1]
    for loop in loops:
        assert re.search(rf'^{loop} = distinct .*{tag}\b', dump, re.M)

# A call prevents hoisting. Two operations with identical rounding can
# share state outside the loop, unless a barrier separates them.
v, w = '<vscale x 8 x i8>', '<vscale x 16 x i8>'
op = f'call {v} @llvm.xtheadvector.vnclip.vi.nxv8i8.nxv16i8({w} %x, i64 3, i64 0)'
for extra, count, share in [('call void @barrier()', 1, False),
                            ('%other = ' + op, 2, True),
                            ('%other = ' + op.replace('i64 3', 'i64 0'), 2, False),
                            ('call void @barrier()\n  %other = ' + op, 2, False)]:
    ir = f"""declare void @barrier()
define void @loop(ptr %a, i64 %n) {{
entry:
  br label %body
body:
  %i = phi i64 [0, %entry], [%inc, %body]
  %x = call {w} @llvm.xtheadvector.vle.v.nxv16i8(ptr %a, i64 5)
  %r = {op}
  {extra}
  %inc = add i64 %i, 1
  %done = icmp eq i64 %inc, %n
  br i1 %done, label %exit, label %body
exit:
  ret void
}}"""
    asm = sp.check_output([llc, '-mtriple=riscv64', '-mattr=+xtheadvector,+m,+a,+f,+d,+c',
                           '-mtune=thead-c906', '-verify-machineinstrs', '-o', '-'],
                          input=ir, text=True)
    assert asm.count('th.vxsat') == (2 if share else 2 * count), asm
    mixed = 'i64 0, i64 0' in extra
    assert asm.count('th.vxrm') == (2 if share or mixed else 2 * count), asm
    assert asm.count('th.vnclip.vi') == count, asm
    if share:
        assert asm.index('csrrwi') < asm.index('.LBB', asm.index('csrrwi')) < asm.index('th.vnclip.vi')
        assert asm.rindex('th.vnclip.vi') < asm.index('csrw\tth.vxrm')
        continue
    if mixed:
        continue
    assert len(re.findall(r'csrrwi[^\n]+\s+th\.vnclip\.vi[^\n]+\s+csrw\s+th.vxrm,', asm)) == count, asm


# A stable e8 loop shares just the sticky state. Reuse controls whether
# its only vsetvli is in the preheader or inside the backedge.
for flags in [(), ('-mllvm', '-riscv-c906-reuse-vl=false')]:
    body = compile_c(*flags).stdout.split('\npair:')[1].split('.Lfunc_end')[0]
    # Check the full loop and the dynamic tail independently. Each
    # partial operation owns a local save/restore of the sticky bit.
    assert 'th.vxrm' not in body, body
    split = re.search(r'th\.vsetvli\s+zero, [ast]\d+, e8, m1', body)
    assert split, body
    body, tail = body[:split.start()], body[split.start():]
    assert tail.count('th.vsetvli') == 1 and tail.count('th.vxsat') == 4, tail
    assert re.findall(r'csrr\s+t0, th\.vxsat\s+th\.(vs\w+)\.vv[^\n]+'
                      r'\s+csrw\s+th\.vxsat, t0', tail) == ['vsadd', 'vssub'], tail
    assert body.count('th.vxsat') == 2 and 'th.vxrm' not in body, body
    assert body.count('th.vsetvli') == 1, body
    loop = re.search(r'^(\.LBB\w+):[^\n]*\n((?:(?!\.LBB).)*?th\.vsadd\.vv.*?'
                     r'th\.vssub\.vv.*?\bbne\s+[^\n]+, \1\n)', body, re.M | re.S)
    assert loop and ('th.vsetvli' in loop[2]) == bool(flags), body
    assert body.index('th.vxsat') < loop.start() < loop.end() < body.rindex('th.vxsat')

# Pin a killed input to each CSR scratch. Both saves happen before the op.
for reg in ['x5', 'x6']:
    for name, ty, mode in [('vsmul.vx', v, 0),
                                 ('vnclip.vx', w, 5)]:
        suffix = '.nxv8i8' + ('.nxv16i8' if ty == w else '')
        load = 'nxv8i8' if ty == v else 'nxv16i8'
        ir = f"""define void @pin(ptr %p, ptr %d) {{
  %v = call {ty} @llvm.xtheadvector.vle.v.{load}(ptr %p, i64 {mode})
  %k = call i64 asm sideeffect "li $0, 3", "={{{reg}}}"()
  %r = call {v} @llvm.xtheadvector.{name}{suffix}({ty} %v, i64 %k, i64 0)
  call void @llvm.xtheadvector.vse.v.nxv8i8({v} %r, ptr %d, i64 0)
  ret void
}}"""
        asm = sp.check_output([llc, '-mtriple=riscv64', '-mattr=+xtheadvector,+m,+a,+f,+d,+c',
                               '-mtune=thead-c906', '-verify-machineinstrs', '-o', '-'],
                              input=ir, text=True)
        scalar = re.search(r'th\.' + re.escape(name) + r'\s+v\d+, v\d+, (\w+)', asm)
        assert scalar and scalar[1] not in ('t0', 't1'), asm

# A wrapping 2E bias cannot be replaced by a rounded clip.
wrap = [*cc, '-O3', '-S', '-fwrapv', '-mllvm', '-force-vector-width=8',
        str(src.with_name('fixed-wide.c')), '-o', '-']
ir = sp.check_output([*wrap, '-emit-llvm'], text=True)
asm = sp.check_output(wrap, text=True)
for name, bits in [('clip16', 32), ('clip32', 64)]:
    body = ir.split('@' + name + '(')[1].split('}')[0]
    assert f'add <8 x i{bits}>' in body, body
    body = asm.split('\n' + name + ':')[1].split('.Lfunc_end')[0]
    assert 'th.vnclip' not in body, body
print('Default clip width, short tail, loop hints and CSR scope PASS')
