// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <riscv_thead.h>
#ifdef __cplusplus
extern "C"
#endif
int main(void) {
  __riscv_th_sync();
  __riscv_th_sync_i();
  return 0;
}
