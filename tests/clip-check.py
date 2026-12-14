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
    assert asm.count('th.vxsat') == asm.count('th.vxrm') == (2 if share else 2 * count), asm
    assert asm.count('th.vnclip.vi') == count, asm
    if share:
        assert asm.index('csrrwi') < asm.index('.LBB', asm.index('csrrwi')) < asm.index('th.vnclip.vi')
        assert asm.rindex('th.vnclip.vi') < asm.index('csrw\tth.vxrm')
        continue
    assert len(re.findall(r'csrrwi[^\n]+\s+th\.vnclip\.vi[^\n]+\s+csrw\s+th.vxrm,', asm)) == count, asm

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
