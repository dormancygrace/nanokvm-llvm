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
        group = 4 if name == 'wide' else 1
        assert re.search(rf'th\.vsetvli\s+zero, zero, e16, m{group}'
                         r'(?:(?!vsetvli).)*th\.vsmul\.vv', body, re.S), body
        assert not re.search(dynamic, body), body
for flags in [('-Os',), ('-O3', '-mllvm', '-riscv-c906-dynamic-vl=false'),
              ('-O3', '-fno-vectorize')]:
    assert not re.search(dynamic, compile_c(*flags)), flags

# Model the block call and remainder directly. Disable LV so it cannot
# add its own metadata or change the bypass. Vary just one gate at a time.
tag = ', !llvm.loop !0'
for attr, mark in [('', tag), ('optsize', tag), ('', '')]:
    ir = f"""target triple = "riscv64-unknown-linux-gnu"
declare void @blocks(ptr, ptr, ptr, i64)
define void @test(ptr noalias %d, ptr %a, ptr %b, i64 %n) {attr}
    "target-features"="+m,+a,+f,+d,+c,+xtheadvector" "tune-cpu"="thead-c906" {{
entry:
  %empty = icmp eq i64 %n, 0
  br i1 %empty, label %exit, label %gate
gate:
  %short = icmp ult i64 %n, 8
  br i1 %short, label %pre, label %main
main:
  %end = and i64 %n, -8
  call void @blocks(ptr %d, ptr %a, ptr %b, i64 %end)
  %done = icmp eq i64 %end, %n
  br i1 %done, label %exit, label %pre
pre:
  %start = phi i64 [0, %gate], [%end, %main]
  br label %loop
loop:
  %i = phi i64 [%start, %pre], [%next, %loop]
  %p = getelementptr i16, ptr %a, i64 %i
  %q = getelementptr i16, ptr %b, i64 %i
  %r = getelementptr i16, ptr %d, i64 %i
  %x = load i16, ptr %p, align 2
  %y = load i16, ptr %q, align 2
  %xx = sext i16 %x to i32
  %yy = sext i16 %y to i32
  %mul = mul nsw i32 %xx, %yy
  %add = add nsw i32 %mul, 16384
  %scaled = ashr i32 %add, 15
  %sat = call i32 @llvm.smin.i32(i32 %scaled, i32 32767)
  %out = trunc i32 %sat to i16
  store i16 %out, ptr %r, align 2
  %next = add nuw i64 %i, 1
  %stop = icmp eq i64 %next, %n
  br i1 %stop, label %exit, label %loop{mark}
exit:
  ret void
}}
!0 = distinct !{{!0, !1}}
!1 = !{{!"llvm.loop.isvectorized", i32 1}}
"""
    asm = sp.check_output([*cc, '-O2', '-fno-vectorize', '-fno-unroll-loops',
                           '-S', '-x', 'ir', '-', '-o', '-'], input=ir, text=True)
    assert 'blocks' in asm
    assert bool(re.search(dynamic, asm)) == (not attr and bool(mark)), asm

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
