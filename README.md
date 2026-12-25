# NanoKVM LLVM

An experimental LLVM 23.1.8 toolchain for SG2002 (T-Head C906) and AX630C (Cortex-A53).
The repository carries an ordered patch series and a Linux x86-64 build recipe.
It rebuilds LLVM's RISC-V target, selected AArch64 objects, intrinsic tables, target parser and tool drivers
against the matching upstream release archives. Keep the two upstream versions
in sync. A system LLVM installation is insufficient for this build.

## Build

Tested host configuration: Ubuntu 26.04, Bash, Python 3, Ninja, GNU patch,
tar, xz, zstd, curl, binutils, libxml2.so.16, zlib and zstd development files.
Use absolute paths without spaces. Choose an empty build directory.

```sh
bash build/fetch "$PWD/downloads"
JOBS=8 bash build/build "$PWD/downloads/LLVM-23.1.8-Linux-X64" \
  "$PWD/downloads/llvm-project-23.1.8.src.tar.xz" "$PWD/out"
bash build/check "$PWD/out/tool"
bash build/package "$PWD/out" "$PWD/out/nanokvm-llvm.tar.zst"
```

The download script checks both SHA-256 digests. `build/check TOOL c906` or
`build/check TOOL ax630c` checks the code for one processor only. The package includes Clang,
LLD, llc, llvm-mc, llvm-objdump, llvm-mca, llvm-exegesis, llvm-ar, llvm-ranlib,
llvm-nm, llvm-objcopy, llvm-strip, llvm-readobj, llvm-readelf, llvm-size and
Clang resource headers. Linux applications still need a RISC-V sysroot and C library.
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
| xthead-zero-bytes | Select th.tstnbz for RV64 byte tests and exact masks |
| carry | Vector accumulators and rotate lowering |
| sched | LMUL selection, VL reuse and scalar scheduling |
| stride | Strided vector load and store intrinsics and pseudos |
| five | Optional grouped loops, instruction balance and epilogue generation |
| xtv-correctness | Repeated XOR and sum seeds, register overlap diagnostics and vendor CSR names |
| xtv-masks | Mask-undisturbed integer operations and last-active-lane lowering |
| xtv-last-cost | C906 loop width selection and signed last-index reductions |
| xtv-mask-carry | C906 mask copies, vector configuration reuse and scan threshold |
| xtv-scalar | Integer vector-scalar and immediate operands, SEW-aware multiply latency |
| xtv-wide-mac | Widening multiply-add on loaded accumulators at destination LMUL ≥ 2 |
| xtv-narrow | Narrowing shifts inside integer vector expressions |
| xtv-index-load | Indexed loads for small lookup tables |
| xtv-funnel-shift | Fixed-vector rotates and funnel shifts as XTheadVector shifts |

Widening MAC needs a destination group of at least m2. The default
128-bit vector width (m1) is too small. Use
`-mllvm -riscv-c906-lmul=2` or `-mllvm -riscv-c906-auto-lmul`. The loop
vectorizer must still pick a wide enough group.

Auto LMUL estimates local integer pressure in units of the narrowest load or store, includes
single-block recurrences and live-outs, accounts for widening,
counts physical vector groups and reserves space for masks and temporary
values. For simple widening arithmetic the pressure heuristic stops at m2
so LLVM can still maximize bandwidth. Selects and calls that may expand
per lane, including integer absolute value, keep the lower limit of m1.
Annotations, integer min/max and saturating add/subtract retain the
widening policy. For simple byte and halfword add, subtract, AND, OR
and XOR loops with a noalias destination, the m4 body can use one
bounded remainder. The compiler chooses m1 when the remainder fits
one register and m4 otherwise. Each branch uses an explicit active
length. Disable with `-mllvm -riscv-c906-dynamic-vl=false`.
An explicit LMUL cap still applies. Supply the option to the linker as
well for ThinLTO.

The grouped pass is disabled by default. Set `-mllvm -riscv-c906-group-blocks=4`
for a vector-only control. Use `-mllvm -riscv-c906-strip-io=0` to disable
the I/O optimizations. See [build/check](build/check) for ThinLTO linker
flags and general-purpose loop examples. Keep vector instructions out of
unprotected kernel code. Kernel vector objects require separate LP64 builds
and kernel-managed vector context.

### Indexed table loads

Default tuning recognizes a loaded unsigned byte index and an argument
or global base. These limit the lookup span to 256 entries, at most 1 KiB.
The index and output must advance together by one element. For a byte-to-byte
lookup, the backend zero-extends the index to e16 and uses a narrowing
byte store. This keeps offsets 128 through 255 positive. For ThinLTO pass the disable flag at link time too
(`-Wl,-mllvm,-riscv-c906-index-loads=false`).
Use `-mllvm -riscv-c906-index-loads=false` to disable the optimization or
`true` for the wider experimental policy on known resident tables. A full
gather from a scalar base and a loaded vector of offsets can use
`th.vlxbu.v`, `th.vlxhu.v` or `th.vlxwu.v`. The SG2002 sign-extends
byte offsets. A lookup may feed a single store through a zero extension and one
add, subtract, multiply, AND, OR or XOR with a constant or scalar argument
on the right. Byte outputs keep the low eight bits after e16 arithmetic.
Reductions, division and dynamic masks keep generic pricing and lowering. The unsigned suffix describes the loaded element. An
unconstrained unsigned 32-bit index needs more than 32 signed bits.
Partial masks and unsupported address expressions go through the LLVM
scalarizer. The pinned emulator differs on negative sub-XLEN indices.

With explicit selection on PCIe at VF 8 a byte table with 8-bit
indices took 2.43 cycles per lookup versus 3.45 in the control. With
16-bit indices spanning 64 KiB it took 28.04 versus 21.77 cycles.

For scaled halfword and word lookups, the scheduler can place an
independent pointer update between the index shift and the indexed load.
Explicit `-mllvm -riscv-c906-mix=false` disables this rule. The wider
experimental scalar/vector scheduling pass still requires explicit opt-in.

### Scalar zero-byte tests

On RV64 with `XTheadBb`, the compiler can select `th.tstnbz` for a zero-byte
test such as the following.

```c
int has_zero(unsigned long x) {
  return ((x - 0x0101010101010101UL) & ~x & 0x8080808080808080UL) != 0;
}
```

Subtraction may propagate a borrow from a zero byte into the next byte.
Only the boolean test is interchangeable with a test of the instruction
result. The original subtraction mask remains observable if returned.
For exact masks, the instruction produces `0xff` in every zero byte and
zero elsewhere. [The tests](tests/zero-bytes.c) show the supported
low-seven-bit addition and unrolled per-byte forms.

Use `-mcpu=thead-c906` or include `xtheadbb` in an explicit `-march`.
Tuning with `-mtune=thead-c906` alone leaves the ISA unchanged.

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

At `-O2` and `-O3`, the C906 policy recognizes isolated last-index scans
with a zero-based unit-step induction. It requests VF 16 and interleave
count one for a naturally aligned, contiguous 32-bit integer load compared
with zero (`==` or `!=`). The count can be a function argument, a load
after inlining or a constant of at least 64. LLVM still checks legality
and generates the scalar remainder. Explicit width and interleave hints
take precedence. Auto also handles eligible VF 4 and VF 8 reductions.

For the canonical runtime scan the zero-trip guard remains in place.
Lengths 1 through 3 use individual loads. For lengths 4 through 31 the
short path examines complete groups of four from the end, stopping on a
match and checking any remaining leading elements separately. It never
reads beyond the input. Starting at 32 elements, full vector groups stream
forward, retaining the mask, count and base of the last nonempty group.
A mask copy uses `th.vmand.mm` in the scan mode. The unmasked `th.viota.m`
can read that register directly, with a disjoint destination group. Empty
scans skip the prefix calculation entirely.

When both loop paths preserve the same mode, the compiler can move
`th.vsetvli` to the jump into the scan and reuse that mode for the copy
and prefix. Use `-mllvm -riscv-c906-reuse-vl=false` to disable reuse or
`-mllvm -riscv-c906-reuse-vl` to enable it beyond these mask operations.

At VF 16 the native sequence uses `e32,m4` even with a 64-bit result.
Only the local position is narrow. The lowering checks induction order
for both unsigned maximum with a separate match mask and signed maximum
with a minimum-value sentinel. It preserves the fallback on empty scans
and distinguishes a match at index zero. Use
`-Rpass=riscv-c906-vlast` to confirm short-path specialization and
`-Rpass-missed=riscv-c906-vlast` to diagnose missed selected reductions.

The automatic width policy keeps recognized scans scalar for comparisons
with an invariant key, simple bit tests, computed bounds, other input widths,
size optimization or an explicit LMUL cap below four. For functions with
a selected scan, the optional auto-LMUL policy skips vector epilogues to
avoid resuming the reduction at an unsupported offset. Explicit methods
also support `llvm.experimental.vector.extract.last.active` for fixed vectors.

| Clang option | Last-lane implementation |
| --- | --- |
| `-mllvm -riscv-c906-vlast=auto` (default) | Select the 16-lane prefix sequence for eligible scans |
| `-mllvm -riscv-c906-vlast=off` | Keep recognized scans scalar and disable native last-lane lowering |
| `-mllvm -riscv-c906-vlast=reduce` | Zero the destination, issue masked `th.vid.v` and reduce with unsigned maximum |
| `-mllvm -riscv-c906-vlast=prefix` | Find the first exclusive prefix equal to the population count, using VL when no such prefix exists |

These are instruction sequences. RVV 0.7.1 has no dedicated `vlast.m`.
For a directly loaded integer data vector the pass slides the selected
element to lane zero before extraction because
[RVV 0.7.1 scalar extraction](https://github.com/riscvarchive/riscv-v-spec/blob/0.7.1/v-spec.adoc#L3433-L3452)
ignores LMUL. The algorithms follow Think In Geek's
[discussion of prefix counts](https://thinkingeek.com/2026/05/28/compute-vlast-part-1/),
[proof](https://thinkingeek.com/2026/05/30/compute-vlast-part-2/) and
[mask-undisturbed reduction](https://thinkingeek.com/2026/06/06/compute-vlast-part-3/).

For size-sensitive code or workloads dominated by very small arrays,
compare `off` against `auto` on the device. Dispatch and tracking the
last nonempty group both have a fixed cost. The explicit `reduce` and `prefix` modes leave
width selection to LLVM or the caller. The last-lane option does not
control masked arithmetic.

## Validation

The build runs a host-side TTI check linked against the patched target.
It queries the m1 packed load and store costs and the VF 4 and 8 extension
costs on scalar IR. The test executable stays outside the release archive.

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

The native IR interface includes full-group unit-stride `vlseg2e.v` through
`vlseg8e.v` and the corresponding stores. See `tests/segments.py` for tuple
signatures and legal groups (NF × LMUL ≤ 8). The C906 pass also
recognizes complete integer field splits, joins and permutations in
fixed-width shuffle networks. Loads and stores stay in their original
positions and retain their access widths. Use a pointer-sized induction
variable to avoid wrapped field offsets that can prevent LLVM from
forming a complete interleaved group.

The default selects e8 and e16, and e32 up to four fields. Eight-field
permutations stay on the original path. Use `-mllvm -riscv-c906-segments=true`
to try all legal shapes, or `false` to disable the automatic selection.
The default retains normal shuffle costs because the vectorizer cost hook
cannot inspect field consumers. Forcing segment selection also enables
measured costs by width and field count. That can make arithmetic consumers
such as RGB to gray more expensive. The weighted byte path separately recognizes
the high byte of a 16-bit sum of unsigned byte products over two to four
consecutive fields. For example, `(77*r + 150*g + 29*b) >> 8` on packed RGB
can use a 16-pixel segment load, widening multiply-accumulate and a
narrowing shift. It validates all lanes independently of the width hint.
For two fields with a unit coefficient the compiler leaves width selection
to LLVM because the packed expression can lose a multiply.
The scheduling reference for explicit
tuple pseudos remains a hot byte stream.

For a truncated product shifted right by exactly one input width, the C906
pass selects `vmulh`, `vmulhu` or `vmulhsu` from the extensions of the factors.
The mixed scalar form requires an unsigned scalar. The reverse case stays
on the ordinary path.

Floating extrema reductions require reassociation, no NaNs and no signed
zeros on both the loop step and reduction. Supported loops carry vector
min/max values and reduce once at the exit. Strict FP code stays on the
existing path.

`llvm.experimental.vector.compress` can use `th.vcompress.vm` for same-width
integer equality masks and a poison or undef passthrough. Only the packed prefix is
defined. An explicit fill value stays on the generic path. The measured
cost grows from 3 to 136 cycles between m1 and m8.

### Saturating arithmetic

The C906 pass recognizes signed fractional products and signed or unsigned
saturating narrowing in vectorized C loops. For example, a Q15 product
can be written with a wide intermediate and an explicit upper clamp.

```c
void q15(short *restrict d, const short *a, const short *b, unsigned n) {
  for (unsigned i = 0; i < n; ++i) {
    int x = (a[i] * b[i] + 16384) >> 15;
    d[i] = x > 32767 ? 32767 : x;
  }
}
```

`vsmul` and `vnclip[u]` use RNU (nearest, ties toward positive infinity).
The matcher requires the corresponding rounding bias and saturation
bounds. A dynamic shift can use `(x + (1 << k)) >> (k + 1)` when the shift
range is provable and the addition cannot wrap. Ordinary non-rounding
truncation keeps its original lowering. A zero shift needs no rounding
mode change. Unsigned saturation without a shift keeps the existing
default vector width because widening it penalizes short inputs.

For a single eligible loop, the `c906-clip-tail` function attribute selects
LMUL 2 and enables epilogue vectorization. LLVM chooses the epilogue
width. In the signed byte clip test, the four-lane epilogue uses
generic lowering because its source occupies only 64 bits. The attribute
applies to all cost queries in that function, including straight-line SLP.
It persists in emitted IR and LTO bitcode and takes precedence over
later LMUL options. With several loops, only eligible loops get width
and interleave hints.

The backend preserves `vxrm` and sticky `vxsat`. In simple single-block
loops with matching rounding requirements, a dedicated entry and exit,
and free scratch registers, save and restore surround the loop. A group
of two or more operations can also move an unchanged full VL to the
preheader. Calls and unknown CSR effects prevent sharing. This also applies
to saturating additions and subtractions. Small inputs can still be
slower when setup or a scalar tail dominates.

For a signed Q7, Q15 or Q31 product, the vectorizer can replace a
bounded scalar remainder of at least three elements with one m1 group.
It proves the range on both entries and requires contiguous accesses
and a noalias output. The main loop retains its full VL. Smaller tails
use scalar code. This adds a branch and a second path, so size-optimized
functions skip it. Disable it with `-mllvm -riscv-c906-dynamic-vl=false`.

### Optional C906 vector half arithmetic

Use `-march=rv64gc_xtheadvector -mtune=thead-c906 -mllvm -riscv-c906-vector-half`
for direct load / operation / store loops. Add
`-Xclang -ffloat16-excess-precision=none -ffp-contract=off` to request
half-precision operations in C. This opt-in covers addition, subtraction,
multiplication, division, negation, absolute value and sign copying.
It also handles direct casts between FP16 and FP32, signed i16 or
unsigned i16. The narrow group for an FP32 conversion can use m1, m2
or m4. On PCIe the measured conversion issue intervals are 4, 8 and
16 cycles respectively. Float-to-integer conversions temporarily select
round-toward-zero and restore FRM. Comparisons, min/max and strict FP
functions keep the original path. This option does not advertise Zfh.
For LTO and ThinLTO also pass `-Wl,-mllvm,-riscv-c906-vector-half` at
link time. With LLVM 23.1.7 avoid combining `-ffp-model=strict` and
`-Xclang -ffloat16-excess-precision=none` on scalar targets without Zfh.
Upstream RISC-V legalization rejects constrained half arithmetic in this
configuration even with the vector option disabled.

For simple noalias loops the vectorizer's bounded scalar remainder can
use e16,m1 for up to seven active elements. FP32 loads and stores use
e32,m2 with the same active length. Arithmetic, signs and conversions
share the full loop's rounding rules. Other shapes, including wider
remainders, may still call `__extendhfsf2` and `__truncsfhf2`. Use
libraries built for the board. Some cross libgcc builds require standard V.
For freestanding LP64D code, extract `compiler-rt/lib/builtins` from the
matching LLVM source archive and run

```sh
bash build/half-runtime "$tool" "$src/compiler-rt/lib/builtins" "$out"
```

Link `$out/extendhfsf2.o` and `$out/truncsfhf2.o` with the application.
The compiler-rt build needs `COMPILER_RT_HAS_FLOAT16` so half arguments
follow the floating-point ABI. The limited helpers in `tests/half-runtime.c`
are only for the self-contained finite test matrix.

### Byte difference reductions

For a 32- or 64-bit sum of absolute differences between two unsigned byte streams,
the backend recognizes both an absolute value and the equivalent
unsigned comparison with reversed subtractions. It zero-extends both
loads into lanes of the accumulator width, subtracts the unsigned minimum from the maximum,
and reduces the vector accumulator once at loop exit for a zero seed.
Auto LMUL uses eight elements per full e64,m4 group. A proven remainder
of up to seven byte pairs uses one e64,m4 group with a register AVL.
The partial result is added to the full 64-bit sum. A single byte pair
on the short-input path can use scalar code. Explicit LMUL and disabled
dynamic VL retain scalar cleanup.

### Variable-length integer remainders

For simple byte, halfword and word add, subtract, AND, OR and XOR loops,
a full m1 loop can finish with a single bounded group. The compiler
requires a noalias destination, forward streams and a proven bound on
every incoming remainder. Explicit LMUL settings retain the original
cleanup. Use `-mllvm -riscv-c906-dynamic-vl=false` as a control.

### Scalarized integer maps

For two contiguous loads the backend can compute an 8- or 16-bit
sum, difference, product, AND, OR or XOR in wider lanes up to i32.
A mask or shift pair restores narrow arithmetic before extension.
Bitwise operations can extend both inputs directly.

Other narrow calculations followed by an extension, a per-element
absolute value or byte swap can lose the whole vector store. Rotates and
funnel shifts of fixed vectors, such as those Clang emits for
`vector_size` code, lower to shifts and OR: an immediate amount uses
`.vi` forms, a variable one masks it and splits the complementary shift.
The loop cost model still prices a rotate as scalar unless
`-mllvm -riscv-c906-rotate` is given. For simple unhinted
maps the C906 cost model charges for lane transfers and the loop policy
limits independent scalar work to four copies by default or sixteen with
auto LMUL. Both loop vectorization and interleaving must be enabled in the
current pipeline. Clang skips the hints with `-fno-vectorize` or
`-fno-unroll-loops`. ThinLTO has its own link-time pipeline options.
Later SLP packing remains possible. This policy leaves explicit
widths, reductions and native load extensions alone.

Short integer transforms can expand into many scalar instructions when
LLVM unrolls the vectorized loop. The C906 cost policy targets the
shapes of libjpeg-turbo's `jpeg_fdct_islow` and `quantize`. It keeps
eight-trip in-place integer butterflies and 64-trip sign-dependent
quantizers scalar during loop vectorization. Quantizers must use a
narrow store and either reciprocal shifts or signed divides. Both
`v < 0` and `v >= 0` are recognized. Explicit
vectorization hints and LMUL choices take precedence.

### Partial pixel groups

Unsigned weighted sums of two, three or four interleaved bytes can
finish with a partial segment load and a byte store. A single active
length covers the loads, widening products, sum and narrowing shift.
The matcher requires all fields of the same pixel and a separate
noalias output. It also recognizes adjacent byte pairs packed by SLP.
Coefficients can be byte constants, implicit unit weights or shifts by
zero through seven. A constant bias such as 128 is added modulo 65536
before taking the high byte. Two-field sums with shifts or bias do
not force a vector width because the packed pair can change shape.
Use `-mllvm -riscv-c906-dynamic-vl=false` to disable dynamic tails.

Signed and unsigned saturating add and subtract can use the bounded
m1 tail at e8, e16 and e32. A second operation may reuse either input.
The expansion preserves the caller's sticky saturation state.

Byte lookups can also finish up to 15 elements in one e16,m2 group.
Both the index and the table byte are zero-extended. The final byte
store preserves wrapping arithmetic with one scalar right operand.

With auto LMUL, a byte dot product can finish a partial group of
32 elements at e32,m4 or m8. Byte sums of absolute differences use
a width of 16 with an m1 or m4 remainder. Both paths require a proven
bound on every incoming remainder and two contiguous byte streams.
Explicit LMUL and disabled dynamic VL suppress the adaptive cleanup.

For a zero-seeded reduction with a separate empty-input check, the
short-input edge handles one SAD element or up to two dot product
elements directly. This trades code size for fewer instructions on
tiny inputs. It adds no test along the full-group path.

Auto LMUL also selects m4 when byte SAD and the sum of squares of
either input share a loop. Both sums must start at zero and use the
same width. The recognizer checks the complete loop body and rejects
a third stream, additional accumulators and unrelated calculations.
Each partial sum stays in vector registers until the loop exit.
The combined SAD and sum-of-squares loop keeps scalar cleanup for
partial groups. The dynamic SAD tail requires a single accumulator.
Auto LMUL can also keep a standalone zero-seeded byte sum of squares
in a vector accumulator at the width chosen by the loop vectorizer.

For auto LMUL, the same bounded-tail proof can select m4 when a
smaller group cannot cover every incoming length. The maximum
remainder is 63, 31 or 15 lanes for saturating e8, e16 or e32
arithmetic, and 31 byte lookups with e16 offsets. A simple byte
lookup can skip the extra vector epilogue for at most 32 iterations
per vector step with direct, distinct index and noalias output arguments.
The table itself may be global.

### Packed integer streams

On C906 a misaligned vector element access can fault. For a complete
integer register group, an e8 load or store transfers exactly the same
bytes in lane order. The backend uses that mode when the declared
alignment is insufficient, with the original element width for arithmetic.
This does not change the alignment required by other memory operations.

For a pair of packed halfword loads followed by wrapping add, subtract,
multiply, AND, OR or XOR and a 32-bit result, the backend computes the
low 16 bits first. A widening add with zero then preserves the requested
signed or unsigned interpretation. The default width is eight lanes and
auto LMUL uses sixteen. Existing loop hints take precedence.

For a bounded tail of packed 16- or 32-bit add, subtract or bitwise
maps, loads and stores use the remaining byte count. Arithmetic still
uses the element count. The proof requires direct input arguments and
a distinct noalias output. Saturating and floating-point operations
keep their alignment requirements.

Packed AND, OR and XOR of complete integer groups can stay at e8
throughout. The same holds for bounded tails, including 64-bit elements.
This does not apply to arithmetic with carries or to scalar broadcasts.

The cost model recognizes full-group packed transfers for simple
unit-stride, single-use integer binary maps with direct arguments and a
noalias destination. For throughput it adds one cycle per potentially
misaligned m1 transfer and counts entry to and exit from arithmetic
mode separately. These are estimates for SG2002. A strided or indirect
access does not get this packed transfer cost.

`-mllvm -riscv-c906-align-maps` opts into a second full-group loop for
packed integer add and subtract. The pass checks all three addresses at
run time and requires at least 64 bytes of complete groups (512 with
auto LMUL). The packed path and its tail remain available. This is
limited to one simple loop per function, direct arguments, a noalias
output, a zero-based induction and a group-aligned trip count (including size_t). Explicit
LMUL and size optimization disable it. The extra code and branches can
hurt short inputs, so this option is off by default.

`-mllvm -riscv-c906-peel-logic` independently opts into byte peeling
for packed AND, OR and XOR. It requires dynamic VL and the same direct
loop shape. All three pointers must have the same nonzero residue modulo
eight. At 512 bytes of complete groups (2048 with auto LMUL) the fast
path handles one to seven bytes scalarly, runs an aligned e8 loop and
finishes the group range with an exact byte AVL. The ordinary remainder
is shared. Different residues and shorter arrays retain the packed loop.
This option increases code size and is off by default.

See [C906 C and C++ intrinsics](xtv/README.md) for the experimental GCC-compatible API.

See [C906 scalar intrinsics](scalar/README.md) for the processor-specific C and C++ header.

## NanoKVM Pro

Use `clang --target=aarch64-alpine-linux-musl -mcpu=ax630c -O3` with an
appropriate sysroot. This selects Armv8.0-A, FP, NEON and CRC32 and tunes
for the two Cortex-A53 r0p4 cores on the Pro. The board lacks AES, PMULL
and SHA instructions. An explicit `-march` can override the ISA selection.
Use `-mtune=ax630c` alone only when selecting the ISA separately.

The costs in the model were measured on the chip: how often each kind of
instruction can issue, alone and beside another one, and how long each kind
of reader waits for each kind of result. The NEON unit is two halves of 64
bits, so two operations with 64-bit results issue together. A load of 128
bits takes two cycles. The adders and the logic read their operands a cycle
later than the shifts and the permutations.

The model leaves two things out. A 64-bit operation cannot issue beside a
128-bit one, and a multiply-accumulate gets its accumulator early from the
instruction directly before it. LLVM's scheduler made slower code when told
the first, and has no rule for the second.

The vectorizer favors eight lanes for an
unmasked load of even bytes from a two-way interleave. Short loops can
regress. Stock Cortex-A53 scheduling remains available for comparison.
