// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <riscv_thead.h>

#ifdef __cplusplus
extern "C"
#endif
int main(void) {
  uint64_t v = 0x123456789abcdef0ULL;
  if (__riscv_th_addsl(4, 5, 3) != 44 || __riscv_th_tst(v, 63) ||
      !__riscv_th_tst(v, 4))
    return 1;
  if (__riscv_th_ext(v, 7, 4) != -1 || __riscv_th_extu(v, 7, 4) != 15 ||
      __riscv_th_extu(v, 63, 0) != v)
    return 2;
  if (__riscv_th_ff0(~0ULL) != 64 || __riscv_th_ff1(0) != 64 ||
      __riscv_th_ff0(~v) != 3 || __riscv_th_ff1(v) != 3)
    return 3;
  if (__riscv_th_rev(v) != 0xf0debc9a78563412ULL ||
      __riscv_th_revw(v) != (int32_t)0xf0debc9a ||
      __riscv_th_tstnbz(0x0100030005060700ULL) != 0x00ff00ff000000ffULL)
    return 4;
  if (__riscv_th_srri(v, 4) != (v >> 4) ||
      __riscv_th_srriw(1, 1) != (int32_t)0x80000000)
    return 5;
  if (__riscv_th_mveqz(1, 2, 0) != 2 || __riscv_th_mveqz(1, 2, 1) != 1 ||
      __riscv_th_mvnez(3, 4, 1) != 4 || __riscv_th_mvnez(3, 4, 0) != 3)
    return 6;
  if (__riscv_th_mula(7, 9, 10) != 97 || __riscv_th_muls(97, 9, 10) != 7 ||
      __riscv_th_mulaw(1, 0x7fffffff, 1) != (int32_t)0x80000000 ||
      __riscv_th_mulsw(1, 7, 2) != -13 ||
      __riscv_th_mulah(1, 0x1ffff, 5) != -4 ||
      __riscv_th_mulsh(1, 0x1ffff, 5) != 6)
    return 7;
  return 0;
}
