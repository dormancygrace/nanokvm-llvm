// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <riscv_thead.h>
#include <riscv_th_vector.h>
#include <riscv_vector.h>

static _Float16 values[8];
#ifdef __cplusplus
extern "C"
#endif
int main(void) {
  _Float16 h = __riscv_th_fadd_h(1, 2);
  vfloat16m1_t x = __riscv_vfmv_v_f_f16m1(h, 8);
  __riscv_vse16(values, x, 8);
  return __riscv_th_fcvt_w_h(__riscv_th_flh(values + 7)) != 3;
}
