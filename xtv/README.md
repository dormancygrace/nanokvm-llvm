# C906 intrinsics

Include `<riscv_vector.h>` with `-march=rv64gc_xtheadvector -mtune=thead-c906`.
The installed resource directory keeps the SDK header for other architectures.
Use the matching compiler, resource directory and linker together. Recipe indices
in LLVM bitcode are internal to the toolchain. Recompile bitcode after updates.

The generator consumes signatures checked against NanoKVM GCC 16.2.
Each `types` line defines a local set of colon-separated substitutions for A,
B and subsequent letters. Each operation lists the set, explicit name,
overloaded name (or a dash), result and arguments. For example `i16m2` is
`vint16m2_t`, `u64` is the RV64 size type and `ci16*` is a const pointer.
The declarations share a selector with their overloads. Clang resolves the
C/C++ call and lowers it directly to a side-effecting LLVM intrinsic. The
backend models full physical vector registers even when VL is small.

Only direct calls are supported. Use the intrinsic header from this build.
The core group covers VL, integer unit/strided memory and basic ALU operations.

The integer and mask group includes widening, narrowing, reductions, multiply
accumulates, fixed-point rounding and predicate operations. Rounding arguments
must be compile-time constants. Saturating operations preserve the caller's
VXRM and VXSAT. Like NanoKVM GCC on C906, the policy suffixes select the
old destination and predicate. Hardware clears the tail on ordinary ALU
operations even with a tied destination. Do not depend on RVV 1.0 undisturbed
tail semantics on this target.

Tuple and memory forms include constant field access, segment, strided,
equal-SEW index, fault-only-first and T-Head narrow memory operations. The
C906 indexed instruction reads indices at the data SEW. Mixed index widths
use a separate lane-by-lane implementation. In a GCC 16.2 probe, a byte gather with
32-bit indices [0, 3, 2, 1] read byte 0 instead of byte 3 in lane 1.

FP16, FP32 and FP64 use scalar FPR operands and the same full vector
register carriers. A half operand is NaN-boxed without scalar Zfh.
Explicit rounding and RTZ save and restore FRM. Floating-point exception
flags remain observable.

## Compatibility forms

The generated interface covers 35,802 explicit names, 34,548 overloads and
`__riscv_vlenb()` from the integral LMUL GCC inventory. Of the explicit
forms, 33,470 use direct register recipes. The remaining 2,332 use inline
helpers. Mixed-width indexed operations preserve byte offsets and ordered
stores with a bounded stack buffer. Wide m1 scalar forms extend the scalar
exactly. Round-to-odd uses RTZ and sets the low bit on inexact non-NaN lanes.
These helpers prioritize correct results and can cost more than a native
equal-SEW operation.

To compile all spellings with the machine verifier from a checkout:

```sh
python3 tests/intrinsics/matrix.py out/matrix
for f in out/matrix/*.c; do
  for lang in c c++; do
    out/tool/bin/clang --target=riscv64-linux-gnu -march=rv64gc_xtheadvector \
      -mtune=thead-c906 -ffreestanding -mllvm -verify-machineinstrs \
      -O2 -x "$lang" -c "$f" -o "$f.$lang.o"
  done
done
```

## Dynamic VL reuse

An unchanged VL result or AVL register can carry over to the next intrinsic
with identical SEW and LMUL, also into a block whose predecessors all end
with that setup, such as a loop. Scalar instructions can intervene. Mask
setup, fault-only-first, a change of the AVL register, calls, inline
assembly, CSR accesses and other vector instructions, including register
copies and spills, require a fresh setup. Compare with
`-mllvm -riscv-c906-reuse-vl=false`.

## Register reuse

Element-wise operations whose sources and result share SEW and LMUL may
write a source register: integer and floating-point arithmetic, logic,
shifts, minimum and maximum, moves and unit-stride or strided loads.
Widening, narrowing, compares, reductions, slides, gathers and masked or
tied forms keep a separate destination. An accumulator such as
`t = __riscv_vfmax_vv_f32m4(t, x, vl)` stays in one register group, so its
loop needs neither a copy nor a VL setup.

SG2002, NanoKVM-OS OCR helper `argmax` (e32, m4, reduce 64 vectors, then
scan the winning block), static benchmark binary, time per call, two
alternating runs of each build at the same uptime:

| Classes | Before | After | Inline assembly |
| ---: | ---: | ---: | ---: |
| 97 | 218 ns | 181 ns | 163 ns |
| 6625 | 7.34–7.83 µs | 4.06–4.09 µs | 3.97–4.04 µs |

The inner loop went from a load, the maximum, an e8 register copy and two
VL setups to a load and the maximum.

PCIe r5, NanoKVM-OS 5c7ecf6d, C++23 `base64::detail::encode_groups`,
-O2, 786,432 input bytes per sample. The harness alternated three builds
in one process and verified every output against scalar Base64. Values are
median process CPU nanoseconds per input byte over 30 measurements after
three warmups. The Clang loop went from 17 VL setups to one.

| Input bytes | GCC 16.2 | Clang before | Clang after |
| ---: | ---: | ---: | ---: |
| 96 | 2.589 | 2.533 | 2.547 |
| 768 | 2.603 | 2.412 | 2.365 |
| 6144 | 2.562 | 2.422 | 2.382 |
| 49152 | 2.651 | 2.473 | 2.429 |

The smallest input showed no consistent improvement. The measurements cover
the vector encoding loop, excluding string allocation and padding.
