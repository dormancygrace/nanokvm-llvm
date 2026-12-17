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
