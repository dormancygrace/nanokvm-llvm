// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// OS access to each counter is independent. Only inspect the object.
#include <riscv_thead.h>
void counters(uint64_t *out) {
  out[0] = __riscv_th_rdcycle();
  out[1] = __riscv_th_rdtime();
  out[2] = __riscv_th_rdinstret();
  out[3] = __riscv_th_rdhpmcounter(3);
  out[4] = __riscv_th_rdhpmcounter(31);
}
