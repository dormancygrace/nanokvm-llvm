// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <riscv_vector.h>

static uint8_t table[512], output[16];
static uint32_t offsets[4] = {0, 300, 2, 1};
static uint16_t halves[4];
static float src[4] = {1.0f, 1.0001f, -1.0001f, 0.00000001f};

#ifdef __cplusplus
extern "C"
#endif
    int main(void) {
  for (int i = 0; i < 512; ++i)
    table[i] = (i * 11 + 7) & 255;
  vuint32m4_t idx = __riscv_vle32_v_u32m4(offsets, 4);
  vuint8m1_t a = __riscv_vloxei32_v_u8m1(table, idx, 4);
  __riscv_vse8(output, a, 4);
  for (int i = 0; i < 4; ++i)
    if (output[i] != table[offsets[i]])
      return 1;
  vbool8_t m = __riscv_vmsgtu_vx_u32m4_b8(idx, 1, 4);
  vuint8m1x2_t old = __riscv_vcreate_v_u8m1x2(a, a);
  vuint8m1x2_t pair = __riscv_vloxseg2ei32_v_u8m1x2_mu(m, old, table, idx, 4);
  __riscv_vsseg2e8_v_u8m1x2(output, pair, 4);
  for (int i = 0; i < 4; ++i)
    if (output[2 * i + 1] != table[offsets[i] + (offsets[i] > 1)])
      return 2;
  __riscv_vsoxei32_v_u8m1_m(m, table, idx, __riscv_vmv_v_x_u8m1(77, 4), 4);
  if (table[0] != 7 || table[300] != 77 || table[2] != 77 || table[1] != 18)
    return 3;
  vfloat32m2_t w = __riscv_vle32_v_f32m2(src, 4);
  vfloat16m1_t h = __riscv_vfncvt_rod_f_f_w_f16m1(w, 4);
  __riscv_vse16(halves, __riscv_vreinterpret_v_f16m1_u16m1(h), 4);
  if (halves[0] != 0x3c00 || halves[1] != 0x3c01 || halves[2] != 0xbc01 ||
      halves[3] != 1)
    return 4;
  vint16m1_t s = __riscv_vmv_v_x_i16m1(700, 4);
  s = __riscv_vwadd_wx_i16m1(s, -100, 4);
  if (__riscv_vmv_x_s_i16m1_i16(s) != 600)
    return 5;
  return 0;
}
