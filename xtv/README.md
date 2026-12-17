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
This first group covers VL, integer unit/strided memory and basic ALU operations.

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
are deliberately unavailable. In a GCC 16.2 probe, a byte gather with
32-bit indices [0, 3, 2, 1] read byte 0 instead of byte 3 in lane 1.

FP16, FP32 and FP64 use scalar FPR operands and the same full vector
register carriers. A half operand is NaN-boxed without scalar Zfh.
Explicit rounding and RTZ save and restore FRM. Floating-point exception
flags remain observable.
