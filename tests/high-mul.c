// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Check the upper half of products modulo 2^64.
typedef unsigned U;
typedef unsigned long L;
#ifdef ORACLE
#define HIGH(name, X, Y, rhs)                                                  \
  extern void name(U *, const X *, const Y *, X, U);                           \
  static int check_##name(void) {                                              \
    X a[99];                                                                   \
    Y b[99];                                                                   \
    U d[99];                                                                   \
    for (U i = 0; i < 99; ++i) {                                               \
      a[i] = i * 0x9e3779b9u;                                                  \
      b[i] = ~i * 0x45a37a9u;                                                  \
    }                                                                          \
    for (U n = 0; n < 99; ++n) {                                               \
      X k = a[n];                                                              \
      for (U i = 0; i < 99; ++i)                                               \
        d[i] = ~(i * 1337u);                                                   \
      name(d, a, b, k, n);                                                     \
      for (U i = 0; i < 99; ++i)                                               \
        if (d[i] != (i < n ? (U)(((L)(rhs) * b[i]) >> 32) : ~(i * 1337u)))     \
          return 1;                                                            \
    }                                                                          \
    return 0;                                                                  \
  }
#else
#define HIGH(name, X, Y, rhs)                                                  \
  void name(U *restrict d, const X *a, const Y *b, X k, U n) {                 \
    for (U i = 0; i < n; ++i)                                                  \
      d[i] = ((L)(rhs) * b[i]) >> 32;                                          \
  }
#endif
HIGH(sv, int, int, a[i])
HIGH(uv, U, U, a[i])
HIGH(mv, int, U, a[i])
HIGH(sx, int, int, k)
HIGH(ux, U, U, k)
HIGH(ms, int, U, k)
HIGH(mu, U, int, k)
#ifdef ORACLE
int main(void) {
  return check_sv() || check_uv() || check_mv() || check_sx() || check_ux() ||
         check_ms() || check_mu();
}
#endif
