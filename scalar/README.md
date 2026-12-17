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

## Memory operands

The C906 model includes XTheadFMemIdx, scalar Zfh and the counter extensions.
OS policy determines counter access. Enabling the model does not enable
draft vectors implicitly.

* Indexed loads take `(base, index, shift)`. Stores prepend the value.
  UR uses the low 32 bits of the index. Shift ranges from 0 to 3.
* IA and IB operations take a pointer to a pointer, a signed displacement
  from -16 to 15 and a shift. IA updates after access, IB before access.
* Pair loads take `(base, pair_index)` and return `__riscv_th_pair_t` with
  two XLEN fields. LWD sign-extends, LWUD zero-extends. Pair indices range
  from 0 to 3. Stores prepend both values.

Memory operations are volatile with a compiler memory clobber. They do not
replace atomic operations. Supply properly aligned, valid addresses.

Scalar FP16 follows the standard Zfh mnemonics with dots replaced by
underscores. For example `__riscv_th_fmadd_h(a, b, c)` computes a fused
half-precision multiply-add. The operations use the current FRM where
rounding applies, accrue floating exceptions and require Zfh. The two
double conversions also require D.

## Scope and privilege

The inventory in `tests/scalar/c906.txt` follows chapter 15 of the
[June 2024 OpenC906 manual](https://github.com/XUANTIE-RV/openc906/tree/main/doc).
It covers 19 integer and conditional operations, 57 memory forms, 34 half
operations, two synchronization instructions and 16 cache operations. The
test disassembles every form without aliases at both optimization levels
in both languages. The base RV64GC instruction set is outside this list.

Use `__riscv_th_sync()` and `__riscv_th_sync_i()` for synchronization.
Cache operations use the instruction name with underscores and accept a
`uintptr_t` operand for an address or encoded set/way when required. They
have compiler memory clobbers. Check the execution mode and platform policy
before use. The test suite only compiles and disassembles cache operations.
It never executes them.

## Standard CSR and counter forms

The header also covers the six Zicsr instructions, a read-only CSR accessor,
`fence.i`, `rdcycle`, `rdtime`, `rdinstret` and `rdhpmcounter(n)` for n=3..31.
Use the same `__riscv_th_` prefix. CSR numbers and immediate arguments must be
constants. Read/modify/write calls return the old value. CSR instructions
do not grant access to privileged registers. A counter may trap if firmware
or Linux has not enabled user access. Runtime tests operate on FFLAGS and
restore its original value. Counter tests check object operands only.

Scalar and vector operations can share a translation unit. Include
`<riscv_thead.h>` for scalars and `<riscv_vector.h>` for vectors.
`<riscv_th_vector.h>` explicitly requires RV64 XTheadVector and includes
the same vector declarations. To use both scalar and vector FP16, select
`-march=rv64gc_zfh_xtheadvector -mtune=thead-c906` and include any other
required vendor extensions in the architecture string.
