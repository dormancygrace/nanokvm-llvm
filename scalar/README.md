# C906 scalar intrinsics

Include `<riscv_thead.h>` and use `--target=riscv64-linux-gnu -mcpu=thead-c906`.
An explicit `-march` must include the desired extensions. Each intrinsic
follows the corresponding instruction's operand order after omitting a
write-only destination. Names use the `__riscv_th_` prefix. For example,
`__riscv_th_extu(word, 15, 8)` extracts bits 15 through 8 and
`__riscv_th_mula(acc, x, y)` returns acc + x * y modulo 2^64.

These are typed C and C++ header intrinsics backed by Clang's integrated
assembler. They force the requested instruction at -O0 and -O2. Immediate
forms use expression macros with compile-time range checks. Other pure
forms are inline functions. Use ordinary C expressions when constant
folding, instruction selection and target scheduling are preferable.
