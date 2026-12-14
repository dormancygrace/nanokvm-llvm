// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// All accumulator arithmetic wraps. Signed products fit in a double-width lane.
typedef unsigned U;
typedef unsigned long L;
#ifdef ORACLE
#define MAC(name, X, Y, rhs)                                                   \
  extern void name(L *, const X *, const Y *, X, U);                           \
  static int check_##name(void) {                                              \
    X a[99]; Y b[99]; L d[99];                                                 \
    for (U i = 0; i < 99; ++i) {                                               \
      a[i] = i * 0x9e3779b9u; b[i] = ~i * 0x45a37a9u;                         \
    }                                                                          \
    for (U n = 0; n < 99; ++n) {                                               \
      X k = a[n];                                                              \
      for (U i = 0; i < 99; ++i) d[i] = ~((L)i * 1337);                        \
      name(d, a, b, k, n);                                                     \
      for (U i = 0; i < 99; ++i)                                               \
        if (d[i] != ~((L)i * 1337) + (i < n ? (L)(rhs) * b[i] : 0)) return 1; \
    }                                                                          \
    return 0;                                                                  \
  }
#else
#define MAC(name, X, Y, rhs)                                                   \
  void name(L *restrict d, const X *a, const Y *b, X k, U n) {                 \
    for (U i = 0; i < n; ++i) d[i] += (L)(rhs) * b[i];                         \
  }
#endif
MAC(sv, int, int, a[i])
MAC(uv, U, U, a[i])
MAC(mv, int, U, a[i])
MAC(vm, U, int, a[i])
MAC(sx, int, int, k)
MAC(ux, U, U, k)
MAC(ms, int, U, k)
MAC(mu, U, int, k)
#ifdef ORACLE
int main(void) {
  return check_sv() || check_uv() || check_mv() || check_sx() ||
         check_ux() || check_ms() || check_mu() || check_vm();
}
#endif
