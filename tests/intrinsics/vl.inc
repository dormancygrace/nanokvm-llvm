#include <riscv_vector.h>
void chain(uint8_t *d, const uint8_t *s, size_t n) {
  size_t vl = __riscv_vsetvl_e8m2(n);
  vuint8m2_t x = __riscv_vle8_v_u8m2(s, vl);
  x = __riscv_vadd_vv_u8m2(x, x, vl);
  __riscv_vse8(d, x, vl);
}
void barrier(uint8_t *d, const uint8_t *s, size_t n) {
  vuint8m2_t x = __riscv_vle8_v_u8m2(s, n);
  __asm__ volatile("" ::: "memory");
  __riscv_vse8(d, x, n);
}
void fault(uint8_t *d, const uint8_t *s, size_t n, size_t *actual) {
  vuint8m2_t x = __riscv_vle8ff_v_u8m2(s, actual, n);
  __riscv_vse8(d, x, n);
}
