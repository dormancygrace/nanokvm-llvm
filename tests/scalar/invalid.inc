#include <riscv_thead.h>
uint64_t dynamic(unsigned n) { return __riscv_th_srri(1, n); }
uint64_t range(void) { return __riscv_th_extu(0, 2, 3); }
