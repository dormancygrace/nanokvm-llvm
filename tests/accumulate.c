// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Accumulators written with the intrinsics keep one register: the result of
// an element-wise operation may reuse its source group.
#ifndef ORACLE
#include <riscv_vector.h>
void fmax_rows(float *d, const float *p, int rows) {
  size_t vl = __riscv_vsetvlmax_e32m4();
  vfloat32m4_t t = __riscv_vle32_v_f32m4(p, vl);
  for (int j = 1; j < rows; j++)
    t = __riscv_vfmax_vv_f32m4(t, __riscv_vle32_v_f32m4(p + j * 16, vl), vl);
  __riscv_vse32_v_f32m4(d, t, vl);
}
void add_rows(int *d, const int *p, int rows) {
  size_t vl = __riscv_vsetvlmax_e32m1();
  vint32m1_t t = __riscv_vle32_v_i32m1(p, vl);
  for (int j = 1; j < rows; j++)
    t = __riscv_vxor_vv_i32m1(__riscv_vadd_vv_i32m1(t, __riscv_vle32_v_i32m1(p + j * 4, vl), vl),
                              __riscv_vsll_vx_i32m1(t, 3, vl), vl);
  __riscv_vse32_v_i32m1(d, t, vl);
}
#else
void fmax_rows(float *, const float *, int);
void add_rows(int *, const int *, int);
int main(void) {
  static float f[16 * 40], fd[16];
  static int x[4 * 40], xd[4];
  unsigned s = 12345;
  for (int i = 0; i < 16 * 40; i++) { s = s * 1103515245u + 12345u; f[i] = (int)(s >> 8) % 2001 - 1000; }
  for (int i = 0; i < 4 * 40; i++) { s = s * 1103515245u + 12345u; x[i] = s; }
  for (int rows = 1; rows <= 40; rows++) {
    fmax_rows(fd, f, rows);
    for (int l = 0; l < 16; l++) {
      float m = f[l];
      for (int j = 1; j < rows; j++) m = f[j * 16 + l] > m ? f[j * 16 + l] : m;
      if (fd[l] != m) return 1;
    }
    add_rows(xd, x, rows);
    for (int l = 0; l < 4; l++) {
      unsigned t = x[l];
      for (int j = 1; j < rows; j++) t = (t + (unsigned)x[j * 4 + l]) ^ (t << 3);
      if ((unsigned)xd[l] != t) return 2;
    }
  }
  return 0;
}
#endif
