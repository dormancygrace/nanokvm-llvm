// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <riscv_vector.h>
static float a[4] = {1.25f, -1.75f, 3.5f, 6.0f};
static double d[2] = {3.0, -4.25}, e[2];
static int32_t out[4];
static uint16_t bits[4];
#ifdef __cplusplus
extern "C"
#endif
    int main(void) {
  __asm__ volatile("csrwi 2, 3" ::: "memory");
  vfloat32m1_t x = __riscv_vle32_v_f32m1(a, 4);
  vint32m1_t z = __riscv_vfcvt_x_f_v_i32m1_rm(x, __RISCV_FRM_RDN, 4);
  __riscv_vse32(out, z, 4);
  if (out[0] != 1 || out[1] != -2 || out[2] != 3 || out[3] != 6)
    return 1;
  z = __riscv_vfcvt_rtz_x_f_v_i32m1(x, 4);
  __riscv_vse32(out, z, 4);
  if (out[1] != -1)
    return 2;
  unsigned long rm;
  __asm__ volatile("csrr %0, 2" : "=r"(rm)::"memory");
  if (rm != 3)
    return 3;
  vfloat64m1_t y = __riscv_vle64_v_f64m1(d, 2);
  __riscv_vse64(e, __riscv_vfmul_vf_f64m1(y, 2.0, 2), 2);
  if (e[0] != 6.0 || e[1] != -8.5)
    return 4;
  vfloat32m2_t w = __riscv_vle32_v_f32m2(a, 4);
  vfloat16m1_t h = __riscv_vfncvt_f_f_w_f16m1_rm(w, __RISCV_FRM_RNE, 4);
  h = __riscv_vfadd_vf_f16m1(h, (_Float16)0.5, 4);
  __riscv_vse16(bits, __riscv_vreinterpret_v_f16m1_u16m1(h), 4);
  if (bits[0] != 0x3f00 || bits[1] != 0xbd00 || bits[2] != 0x4400 ||
      bits[3] != 0x4680)
    return 5;
  return 0;
}
