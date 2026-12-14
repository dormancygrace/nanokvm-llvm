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
HIGH(vm, U, int, a[i])
HIGH(sx, int, int, k)
HIGH(ux, U, U, k)
HIGH(ms, int, U, k)
HIGH(mu, U, int, k)
typedef unsigned char B;
typedef unsigned short H;
#ifdef ORACLE
#define CASE(F, D, W, A, B, K)                                                 \
  extern void F(D *, const A *, const B *, U);                                 \
  static int check_##F(void) {                                                 \
    A a[35];                                                                   \
    B b[35];                                                                   \
    D d[35];                                                                   \
    for (U i = 0; i < 35; i++) {                                               \
      a[i] = i * 0x9e3779b97f4a7c15UL;                                         \
      b[i] = ~((L)i * 0x45a37a977c14b1UL);                                     \
    }                                                                          \
    F(d, a, b, 35);                                                            \
    for (U i = 0; i < 35; i++)                                                 \
      if (d[i] != (D)(((W)a[i] * b[i]) >> K))                                  \
        return 1;                                                              \
    return 0;                                                                  \
  }
#else
#define CASE(F, D, W, A, B, K)                                                 \
  void F(D *restrict d, const A *a, const B *b, U n) {                         \
    for (U i = 0; i < n; i++)                                                  \
      d[i] = (W)a[i] * b[i] >> K;                                              \
  }
#endif
CASE(e8, B, unsigned short, B, B, 8)
CASE(e16, H, int, short, short, 16)
CASE(e64, L, unsigned __int128, L, L, 64)
CASE(lo, U, L, U, U, 31)
CASE(hi, U, L, U, U, 33)
CASE(shorter, U, L, short, U, 32)
CASE(truncated, H, L, U, U, 32)
#ifdef ORACLE
int main(void) {
  if (check_e8() || check_e16() || check_e64() || check_lo() || check_hi() ||
      check_shorter() || check_truncated())
    return 2;
  return check_sv() || check_uv() || check_mv() || check_sx() || check_ux() ||
         check_ms() || check_mu() || check_vm();
}
#endif
