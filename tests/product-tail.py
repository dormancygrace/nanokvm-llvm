"""Check the AVL of each product and the state across full-vector spills."""
from pathlib import Path
import re
import subprocess as sp
import sys

llc, cc = sys.argv[1], sys.argv[2:]
src = Path(__file__).with_suffix('.c')


def compile_c(*args):
    return sp.check_output([*cc, *args, '-S', src, '-o', '-'], text=True)


dynamic = r'th\.vsetvli\s+zero, (?!zero)\w+, '
for opt in ['-O2', '-O3']:
    asm = compile_c(opt)
    for name, bits in [('q7', 8), ('q15', 16), ('q31', 32)]:
        for suffix, op in [('', 'vv'), ('x', 'vx')]:
            body = asm.split('\n' + name + suffix + ':')[1].split('.Lfunc_end')[0]
            for setup in [r'th\.vsetvli\s+zero, zero, ', dynamic]:
                assert re.search(setup + rf'e{bits}, m1(?:(?!vsetvli).)*th\.vsmul\.{op}',
                                 body, re.S), body
    for name in ['alias', 'inplace', 'wide']:
        body = asm.split('\n' + name + ':')[1].split('.Lfunc_end')[0]
        assert not re.search(dynamic, body), body
for flags in [('-Os',), ('-O3', '-mllvm', '-riscv-c906-dynamic-vl=false'),
              ('-O3', '-fno-vectorize')]:
    assert not re.search(dynamic, compile_c(*flags)), flags

v = '<vscale x 8 x i8>'
for n in [1, 34]:
    ir = ['define void @transition(ptr %p, ptr %d, i64 %n) {']
    ir += [f'%v{i} = call {v} @llvm.xtheadvector.vle.avl(ptr %p, i64 %n, i64 0)'
           for i in range(n)]
    ir += [f'%max = call {v} @llvm.xtheadvector.vle.v.nxv8i8(ptr %p, i64 0)']
    ir += [f'call void @llvm.xtheadvector.vse.avl({v} %v{i}, ptr %d, i64 %n, i64 0)'
           for i in range(n)]
    asm = sp.check_output([llc, '-mtriple=riscv64', '-mattr=+xtheadvector,+m,+a,+f,+d,+c',
                           '-mtune=thead-c906', '-verify-machineinstrs', '-o', '-'],
                          input='\n'.join(ir + ['ret void', '}']), text=True)
    if n == 1:
        assert re.findall(r'th\.vsetvli\s+zero, (\w+), e8, m1', asm) == ['a2', 'zero', 'a2'], asm
    else:
        assert 'Spill' in asm and 'Reload' in asm, asm
        for block in asm.split('th.vsetvli')[1:]:
            for line in block.splitlines()[1:]:
                if 'Spill' in line or 'Reload' in line:
                    assert 'zero, zero, e8, m1' in block.splitlines()[0], block
                elif 'th.vse.v' in line:
                    assert 'zero, a2, e8, m1' in block.splitlines()[0], block
