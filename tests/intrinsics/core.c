// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <riscv_vector.h>

static uint32_t in[68], out[68];

__attribute__((noinline))
static vuint32m2_t add(vuint32m2_t a, uint32_t b, size_t n) {
  return __riscv_vadd(a, b, n);
}

#ifdef __cplusplus
extern "C"
#endif
int main(void) {
  volatile size_t zero = 0;
#ifdef __clang__
  if (__riscv_vsetvl_e8m1(0) != 0)
    return 4;
#endif
  if (__riscv_vsetvlmax_e32m2() != 8 || __riscv_vsetvl_e8m1(zero) != 0)
    return 1;
  for (size_t n = 0; n <= 65; ++n) {
    for (size_t i = 0; i < 68; ++i) {
      in[i] = i * 77;
      out[i] = 0xfeed;
    }
    size_t off = 0;
    do {
      size_t vl = __riscv_vsetvl_e32m2(n - off);
      if (vl > n - off || vl > 8 || (!vl && off < n))
        return 2;
      vuint32m2_t a = __riscv_vle32_v_u32m2(in + off, vl);
      __riscv_vse32(out + off, add(a, 19, vl), vl);
      off += vl;
    } while (off < n);
    for (size_t i = 0; i < 68; ++i)
      if (out[i] != (i < n ? in[i] + 19 : 0xfeed))
        return 3;
  }
  return 0;
}
