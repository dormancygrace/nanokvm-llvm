// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <riscv_vector.h>

static int16_t a[16], b[16], out[16];
#ifdef __cplusplus
extern "C"
#endif
    int main(void) {
  for (int i = 0; i < 16; ++i) {
    a[i] = i - 6;
    b[i] = 200 + i;
  }
  for (size_t n = 1; n <= 16; ++n) {
    vint16m2_t x = __riscv_vle16_v_i16m2(a, n);
    vint16m2_t y = __riscv_vle16_v_i16m2(b, n);
    vbool8_t m = __riscv_vmsge_vx_i16m2_b8(x, 0, n);
    if (__riscv_vcpop_m_b8(m, n) != (n > 6 ? n - 6 : 0))
      return 1;
    vint16m2_t z = __riscv_vmacc_vx_i16m2_mu(m, y, 7, x, n);
    __riscv_vse16(out, z, n);
    for (size_t i = 0; i < n; ++i)
      if (out[i] != b[i] + (i >= 6 ? 7 * a[i] : 0))
        return 2;
    vint32m4_t w = __riscv_vwmul_vx_i32m4(x, 10000, n);
    __asm__ volatile("csrwi 10, 3\n\tcsrwi 9, 0" ::: "memory");
    z = __riscv_vnclip_wx_i16m2(w, 1, __RISCV_VXRM_RNU, n);
    __riscv_vse16(out, z, n);
#ifdef __clang__
    unsigned long rm, sat;
    __asm__ volatile("csrr %0, 10\n\tcsrr %1, 9"
                     : "=r"(rm), "=r"(sat)::"memory");
    if (rm != 3 || sat)
      return 3;
#endif
    for (size_t i = 0; i < n; ++i) {
      int v = a[i] * 5000;
      if (out[i] != (v > 32767 ? 32767 : v))
        return 4;
    }
  }
  return 0;
}
