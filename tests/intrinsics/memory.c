// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <riscv_vector.h>

static uint16_t a[48], b[48], index16[16], result[16];
#ifdef __cplusplus
extern "C"
#endif
int main(void) {
  for (int i = 0; i < 48; ++i)
    a[i] = 31 + i * 3;
  for (int i = 0; i < 16; ++i)
    index16[i] = 2 * (15 - i);
  for (size_t n = 1; n <= 16; ++n) {
    vuint16m2x3_t t = __riscv_vlseg3e16_v_u16m2x3(a, n);
    vuint16m2_t z = __riscv_vget_v_u16m2x3_u16m2(t, 2);
    t = __riscv_vset_v_u16m2_u16m2x3(t, 0, z);
    __riscv_vsseg3e16_v_u16m2x3(b, t, n);
    for (size_t i = 0; i < n * 3; ++i)
      if (b[i] != a[i + (i % 3 ? 0 : 2)])
        return 1;
    vuint16m2_t idx = __riscv_vle16_v_u16m2(index16, n);
    z = __riscv_vloxei16_v_u16m2(a, idx, n);
    __riscv_vse16(result, z, n);
    for (size_t i = 0; i < n; ++i)
      if (result[i] != a[15 - i])
        return 2;
    size_t actual = 99;
    z = __riscv_vle16ff_v_u16m2(a, &actual, n);
    __riscv_vse16(result, z, n);
    if (actual != n || result[n - 1] != a[n - 1])
      return 3;
  }
  return 0;
}
