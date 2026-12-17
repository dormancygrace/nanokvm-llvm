// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Compile and disassemble only. Never link this unit into a runtime test.
#include <riscv_thead.h>
void check_cache(uintptr_t x) {
  __riscv_th_dcache_call();
  __riscv_th_dcache_cva(x);
  __riscv_th_dcache_cpa(x);
  __riscv_th_dcache_csw(x);
  __riscv_th_dcache_iall();
  __riscv_th_dcache_iva(x);
  __riscv_th_dcache_ipa(x);
  __riscv_th_dcache_isw(x);
  __riscv_th_dcache_ciall();
  __riscv_th_dcache_civa(x);
  __riscv_th_dcache_cipa(x);
  __riscv_th_dcache_cisw(x);
  __riscv_th_icache_iall();
  __riscv_th_icache_ialls();
  __riscv_th_icache_iva(x);
  __riscv_th_icache_ipa(x);
}
