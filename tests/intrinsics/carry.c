// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <riscv_vector.h>
static uint16_t src[16], dst[16];
static uint8_t r[16];
#ifdef __cplusplus
extern "C"
#endif
int main(void) {
  uint8_t *p = (uint8_t *)src, *q = (uint8_t *)dst;
  for (int i = 0; i < 16; ++i)
    p[i] = 240 + i;
  vuint16m2_t z = __riscv_th_vlbu_v_u16m2(src, 16);
  if (__riscv_th_vext_x_v_u16m2_u16(z, 5) != 245)
    return 1;
  __riscv_th_vsb_v_u16m2(dst, __riscv_vadd_vx_u16m2(z, 256, 16), 16);
  for (int i = 0; i < 16; ++i)
    if (p[i] != q[i])
      return 2;
  vuint8m1_t a = __riscv_vle8_v_u8m1(p, 16);
  vbool8_t mask = __riscv_vmsgtu_vx_u8m1_b8(a, 245, 16);
  __riscv_vse8(r, __riscv_vadc_vxm_u8m1(a, 3, mask, 16), 16);
  for (int i = 0; i < 16; ++i)
    if (r[i] != (uint8_t)(p[i] + 3 + (i > 5)))
      return 3;
  vuint8m1_t b = __riscv_vmv_v_x_u8m1(3, 16);
  vbool8_t carry = __riscv_vmadc_vvm_u8m1_b8(a, b, mask, 16);
  if (__riscv_vcpop_m_b8(carry, 16) != 4)
    return 4;
  carry = __riscv_vmadc_vv_u8m1_b8(a, b, 16);
  if (__riscv_vcpop_m_b8(carry, 16) != 3)
    return 5;
  return 0;
}
