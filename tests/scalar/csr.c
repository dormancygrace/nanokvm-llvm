// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <riscv_thead.h>
#ifdef __cplusplus
extern "C"
#endif
int main(void) {
  // Only the process-local floating point status is changed and restored.
  uint64_t saved = __riscv_th_csrrwi(1, 0);
  uint64_t a = __riscv_th_csrrsi(1, 3);
  uint64_t b = __riscv_th_csrrci(1, 2);
  uint64_t c = __riscv_th_csrrs(1, 4);
  uint64_t d = __riscv_th_csrrc(1, 1);
  uint64_t e = __riscv_th_csrr(1);
  uint64_t f = __riscv_th_csrrw(1, saved);
  __riscv_th_fence_i();
  return a != 0 || b != 3 || c != 1 || d != 5 || e != 4 || f != 4 ||
         __riscv_th_csrr(1) != saved;
}
