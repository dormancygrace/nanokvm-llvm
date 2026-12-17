// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <riscv_thead.h>
#if !defined(__riscv_xtheadfmemidx) || !defined(__riscv_zfh)
#error "incomplete C906 target"
#endif

#define CHECK_LOAD(suffix, type, shift)                                        \
  do {                                                                         \
    type a[5] = {0, 0, (type) - 7, (type) - 9, 0};                             \
    type *p = a + 2;                                                           \
    if (__riscv_th_lr##suffix(a, 2, shift) != a[2] ||                          \
        __riscv_th_lur##suffix(a, 0x100000003ULL, shift) != a[3])              \
      return __LINE__;                                                         \
    if (__riscv_th_l##suffix##ia(&p, 1, shift) != a[2] || p != a + 3)          \
      return __LINE__;                                                         \
    if (__riscv_th_l##suffix##ib(&p, -1, shift) != a[2] || p != a + 2)         \
      return __LINE__;                                                         \
  } while (0)
#define CHECK_STORE(suffix, type, shift)                                       \
  do {                                                                         \
    type a[5] = {0};                                                           \
    type *p = a + 2;                                                           \
    __riscv_th_sr##suffix(11, a, 1, shift);                                    \
    __riscv_th_sur##suffix(19, a, 0x100000003ULL, shift);                      \
    __riscv_th_s##suffix##ia(13, &p, 2, shift);                                \
    if (p != a + 4 || a[2] != 13)                                              \
      return __LINE__;                                                         \
    __riscv_th_s##suffix##ib(23, &p, -2, shift);                               \
    if (p != a + 2 || a[0] || a[1] != 11 || a[2] != 23 || a[3] != 19 || a[4])  \
      return __LINE__;                                                         \
  } while (0)
#define CHECK_FP(suffix, type, shift)                                          \
  do {                                                                         \
    type a[4] = {0};                                                           \
    __riscv_th_fsr##suffix(3.5, a, 1, shift);                                  \
    __riscv_th_fsur##suffix(-1.25, a, 0x100000002ULL, shift);                  \
    if (__riscv_th_flr##suffix(a, 1, shift) != 3.5 ||                          \
        __riscv_th_flur##suffix(a, 0x100000002ULL, shift) != -1.25)            \
      return __LINE__;                                                         \
  } while (0)
#ifdef __cplusplus
extern "C"
#endif
    int main(void) {
  CHECK_LOAD(b, int8_t, 0);
  CHECK_LOAD(bu, uint8_t, 0);
  CHECK_LOAD(h, int16_t, 1);
  CHECK_LOAD(hu, uint16_t, 1);
  CHECK_LOAD(w, int32_t, 2);
  CHECK_LOAD(wu, uint32_t, 2);
  CHECK_LOAD(d, int64_t, 3);
  CHECK_STORE(b, int8_t, 0);
  CHECK_STORE(h, int16_t, 1);
  CHECK_STORE(w, int32_t, 2);
  CHECK_STORE(d, int64_t, 3);
  CHECK_FP(w, float, 2);
  CHECK_FP(d, double, 3);
  static uint64_t d[6];
  static uint32_t w[6] __attribute__((aligned(16)));
  __riscv_th_swd(-2, 42, w, 1);
  __riscv_th_sdd(-5, 17, d, 2);
  __riscv_th_pair_t s = __riscv_th_lwd(w, 1);
  __riscv_th_pair_t u = __riscv_th_lwud(w, 1);
  __riscv_th_pair_t z = __riscv_th_ldd(d, 2);
  if (w[2] != 0xfffffffeU || w[3] != 42 || d[4] != (uint64_t)-5 || d[5] != 17)
    return 80;
  if (s.first != (uint64_t)-2 || u.first != 0xfffffffeU ||
      z.first != (uint64_t)-5 || s.second != 42 || u.second != 42 ||
      z.second != 17)
    return 81;
  return 0;
}
