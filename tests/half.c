// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
typedef _Float16 H;
#ifdef NEGATIVE
void other(H *restrict d, const H *a, const H *b, unsigned n) {
  for (unsigned i = 0; i < n; ++i) d[i] = a[i] < b[i] ? a[i] : b[i];
}
void chain(H *restrict d, const H *a, const H *b, unsigned n) {
  for (unsigned i = 0; i < n; ++i) d[i] = a[i] * b[i] + a[i];
}
void convert(H *restrict d, const float *a, unsigned n) {
  for (unsigned i = 0; i < n; ++i) d[i] = (H)a[i];
}
#else
#ifdef ORACLE
#define BINARY(name, op)                                                       \
  extern void name(H *, const H *, const H *, unsigned);                       \
  static int check_##name(void) {                                              \
    H a[99], b[99], out[99];                                                   \
    for (int i = 0; i < 99; i++) {                                             \
      a[i] = (i * 761 % 97 - 48) * 0.25f;                                      \
      b[i] = (i % 2 ? 1 : -1) * (i * 173 % 67 + 1) * 0.125f;                   \
    }                                                                          \
    for (int n = 0; n < 99; ++n) {                                             \
      for (int i = 0; i < 99; ++i)                                             \
        out[i] = -13;                                                          \
      name(out, a, b, n);                                                      \
      for (int i = 0; i < 99; ++i) {                                           \
        H r = i < n ? (H)((float)a[i] op(float) b[i]) : (H) - 13;              \
        if (__builtin_memcmp(&out[i], &r, 2))                                  \
          return 1;                                                            \
      }                                                                        \
    }                                                                          \
    return 0;                                                                  \
  }
#else
#define BINARY(name, op)                                                       \
  void name(H *restrict d, const H *a, const H *b, unsigned n) {               \
    for (unsigned i = 0; i < n; i++)                                           \
      d[i] = a[i] op b[i];                                                     \
  }
#endif
BINARY(hadd, +)
BINARY(hsub, -)
BINARY(hmul, *)
BINARY(hdiv, /)
#ifdef ORACLE
int main(void) {
  return check_hadd() || check_hsub() || check_hmul() || check_hdiv();
}
#endif
#endif
