// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <riscv_thead.h>
#ifdef __cplusplus
extern "C"
#endif
    int main(void) {
  _Float16 a = __riscv_th_fcvt_h_w(2), b = __riscv_th_fcvt_h_wu(3);
  _Float16 c = __riscv_th_fcvt_h_l(-4), d = __riscv_th_fcvt_h_lu(9);
  _Float16 x;
  __riscv_th_fsh(c, &x);
  if (__riscv_th_fmv_x_h(__riscv_th_flh(&x)) != (int16_t)0xc400 ||
      __riscv_th_fclass_h(__riscv_th_fmv_h_x(0x7e00)) != 512)
    return 1;
  if (__riscv_th_fcvt_w_h(c) != -4 || __riscv_th_fcvt_wu_h(b) != 3 ||
      __riscv_th_fcvt_l_h(c) != -4 || __riscv_th_fcvt_lu_h(d) != 9)
    return 2;
  if (__riscv_th_fcvt_s_h(__riscv_th_fcvt_h_s(1.25f)) != 1.25f ||
      __riscv_th_fcvt_d_h(__riscv_th_fcvt_h_d(2.5)) != 2.5)
    return 3;
  if (!__riscv_th_feq_h(__riscv_th_fsqrt_h(d), b) || !__riscv_th_flt_h(a, b) ||
      !__riscv_th_fle_h(a, a) || __riscv_th_fmax_h(a, b) != 3 ||
      __riscv_th_fmin_h(a, b) != 2)
    return 4;
  if (__riscv_th_fsgnj_h(a, c) != -2 || __riscv_th_fsgnjn_h(a, c) != 2 ||
      __riscv_th_fsgnjx_h(c, c) != 4)
    return 5;
  if (__riscv_th_fadd_h(a, b) != 5 || __riscv_th_fsub_h(a, b) != -1 ||
      __riscv_th_fmul_h(a, b) != 6 || __riscv_th_fdiv_h(d, b) != 3)
    return 6;
  if (__riscv_th_fmadd_h(a, b, c) != 2 || __riscv_th_fmsub_h(a, b, c) != 10 ||
      __riscv_th_fnmadd_h(a, b, c) != -2 || __riscv_th_fnmsub_h(a, b, c) != -10)
    return 7;
  unsigned long saved;
  __asm__ volatile("fsrmi %0, 2" : "=r"(saved));
  int down = __riscv_th_fcvt_w_h((_Float16)-1.25);
  __asm__ volatile("fsrm %0" ::"r"(saved));
  return down != -2 ? 8 : 0;
}
