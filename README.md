# NanoKVM LLVM

An experimental LLVM 23.1.7 toolchain for the single-core T-Head C906 in the SG2002.
The repository carries an ordered patch series and a Linux x86-64 build recipe.
It rebuilds LLVM's RISC-V target, intrinsic tables, target parser and tool drivers
against the matching upstream release archives. Keep the two upstream versions
in sync. A system LLVM installation is insufficient for this build.

## Build

Tested host configuration: Ubuntu 26.04, Bash, Python 3, Ninja, GNU patch,
tar, xz, zstd, curl, binutils, libxml2.so.16, zlib and zstd development files.
Use absolute paths without spaces. Choose an empty build directory.

```sh
bash build/fetch "$PWD/downloads"
JOBS=8 bash build/build "$PWD/downloads/LLVM-23.1.7-Linux-X64" \
  "$PWD/downloads/llvm-project-23.1.7.src.tar.xz" "$PWD/out"
bash build/check "$PWD/out/tool"
bash build/package "$PWD/out" "$PWD/out/nanokvm-llvm.tar.zst"
```

The download script checks both SHA-256 digests. The package includes Clang,
LLD, llc, llvm-mc, llvm-objdump, llvm-mca, llvm-exegesis and Clang resource
headers. Linux applications still need a RISC-V sysroot and C library.
Use the original distribution for llvm-profdata and other unmodified utilities.

## Code generation

Use `-mtune=thead-c906` for the scheduling model. Enable `xtheadvector`
only on objects that can execute draft RVV 0.7.1 instructions. The C906 has
128-bit vector registers. The ELF spelling xtheadvector1p0 refers to the
T-Head extension version. Combining it with standard V or Zve is rejected.

```sh
out/tool/bin/clang --target=riscv64-linux-gnu -march=rv64gc_xtheadbb_xtheadvector \
  -mtune=thead-c906 -mabi=lp64d -O3 -ffreestanding -fno-builtin \
  -fno-unroll-loops -fno-vectorize -fno-slp-vectorize \
  -mllvm -riscv-c906-group-blocks=5 -mllvm -riscv-c906-mix \
  -mllvm -riscv-c906-reuse-vl -DNAME=mixed -S examples/chacha.c -o out/mixed.s
```

The custom pass recognizes a narrow class of independent fixed-round integer
states. Four blocks run in e32,m1 lanes and the fifth uses scalar registers.
A final group of four skips the fifth block's memory accesses. Shorter tails
use scalar code. Direct strided I/O requires disjoint, naturally aligned
16-word records and the matching add/XOR epilogue. The example is a compiler
input only. It accepts whole blocks, wraps a 32-bit counter and provides no
authentication or nonce management.

| Patch | Purpose |
| --- | --- |
| llvm-c906 | Processor model and scheduling costs |
| llvm-xtheadvector | Native instructions, register allocation, spills and lowering |
| carry | Vector accumulators and rotate lowering |
| sched | LMUL selection, VL reuse and scalar scheduling |
| stride | Strided vector load and store intrinsics and pseudos |
| five | Optional grouped loops, instruction balance and epilogue generation |
| xtv-correctness | Repeated XOR and sum seeds, register overlap diagnostics and vendor CSR names |
| xtv-masks | Mask-undisturbed integer operations and last-active-lane lowering |

The grouped pass is disabled by default. Set `-mllvm -riscv-c906-group-blocks=4`
for a vector-only control. Use `-mllvm -riscv-c906-strip-io=0` to disable
the I/O optimizations. See [build/check](build/check) for ThinLTO linker
flags and general-purpose loop examples. Keep vector instructions out of
unprotected kernel code. Kernel vector objects require separate LP64 builds
and kernel-managed vector context.

### Masked operations and the last active lane

For a fixed-width integer select such as `d[i] = a[i] < b[i] ? a[i] + b[i] : a[i]`,
the C906 pass can tie the old destination to the result of a masked
operation. This preserves inactive lanes with RVV 0.7.1 semantics and avoids
a separate merge. It handles add, subtract, multiply, bitwise AND/OR/XOR
and shifts. A conditional operand can fold when its inactive value is
neutral for that operation and operand order. Conditional memory accesses
stay subject to the normal LLVM legality checks.

With last-lane lowering enabled, the pass can compute the last
matching index per full group in vectorized loops like this one. It carries
the last successful result forward across empty groups.

```c
long last(const unsigned *a, unsigned long n) {
  long result = -1;
  for (unsigned long i = 0; i < n; ++i)
    if (a[i])
      result = i;
  return result;
}
```

The loop matcher requires a closed, increasing 32- or 64-bit index recurrence
and a separate mask recording whether any lane matched. The pass also handles
`llvm.experimental.vector.extract.last.active` for fixed vectors. Both paths
currently match equality or inequality against zero on a naturally aligned
integer load. They preserve the caller's fallback on an empty mask.
A match in lane zero is a valid result. The vectorizer handles scalar tails.
Unsupported shapes keep generic lowering.

| Clang option | Last-lane implementation |
| --- | --- |
| `-mllvm -riscv-c906-vlast=reduce` | Zero the destination, issue masked `th.vid.v` and reduce with unsigned maximum |
| `-mllvm -riscv-c906-vlast=prefix` | Find the first exclusive prefix equal to the population count, using VL when no such prefix exists |
| `-mllvm -riscv-c906-vlast=off` (default) | Keep generic last-lane lowering |

These are instruction sequences. RVV 0.7.1 has no dedicated `vlast.m`.
For a directly loaded integer data vector the pass slides the selected
element to lane zero before extraction because
[RVV 0.7.1 scalar extraction](https://github.com/riscvarchive/riscv-v-spec/blob/0.7.1/v-spec.adoc#L3433-L3452)
ignores LMUL. The algorithms follow Think In Geek's
[discussion of prefix counts](https://thinkingeek.com/2026/05/28/compute-vlast-part-1/),
[proof](https://thinkingeek.com/2026/05/30/compute-vlast-part-2/) and
[mask-undisturbed reduction](https://thinkingeek.com/2026/06/06/compute-vlast-part-3/).
On NanoKVM PCIe both methods were slower than generic lowering with two
64-bit lanes. With four 32-bit lanes and 4,096 inputs, `reduce` took
5.37 ns/element versus 8.81 for `off` with one match per 127 elements,
and 7.92 versus 9.76 with 50% matches. When every element matched, `reduce`
took 8.03 versus 7.53 for `off`. This dependence on mask density is why
the default remains `off`. Both methods improved throughput at 16 lanes
in these tests. For a hot loop, try `#pragma clang loop vectorize_width(16)`
immediately before the loop with each method and measure the result on
representative inputs. The last-lane flag does not control masked arithmetic.

## Validation

The code generation check verifies scalar fallback, vector instruction counts,
reductions and ThinLTO. For execution tests install RISC-V GNU cross GCC and
binutils, Meson, GLib development files, pkg-config and a native C compiler.
The emulator recipe builds a pinned XUANTIE-RV QEMU with the c906fdv model.

```sh
bash tests/emulator "$PWD/out/emulator"
bash tests/run "$PWD/out/tool" "$PWD/out/emulator/qemu/out/qemu-riscv64" "$PWD/out/tests"
```

The suite compares results against scalar GCC, exercises register pressure,
and checks instruction encodings. Emulator timings do not predict C906
performance. Use hardware to qualify instruction choices and thresholds.

## License

LLVM patches and accompanying code use Apache-2.0 WITH LLVM-exception.
See [LICENSE.TXT](LICENSE.TXT) for LLVM terms and third-party notices.
