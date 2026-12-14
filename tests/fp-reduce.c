// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifdef ORACLE
#define REDUCE(name, T, cmp, start)                                            \
  extern T name(const T *, unsigned);                                          \
  static int check_##name(void) {                                              \
    T a[131];                                                                  \
    T r = start;                                                               \
    for (int n = 0; n < 131; ++n) {                                            \
      a[n] = ((n * 677) % 127 - 63) * 0.25;                                    \
      if (name(a, n) != r)                                                     \
        return 1;                                                              \
      if (a[n] cmp r)                                                          \
        r = a[n];                                                              \
    }                                                                          \
    return 0;                                                                  \
  }
#else
#define REDUCE(name, T, cmp, start)                                            \
  T name(const T *a, unsigned n) {                                             \
    T r = start;                                                               \
    for (unsigned i = 0; i < n; ++i)                                           \
      r = a[i] cmp r ? a[i] : r;                                               \
    return r;                                                                  \
  }
#endif
REDUCE(lo32, float, <, 32)
REDUCE(hi32, float, >, -32)
REDUCE(lo64, double, <, 32)
REDUCE(hi64, double, >, -32)
REDUCE(seedlo32, float, <, -100)
REDUCE(seedhi32, float, >, 100)
REDUCE(seedlo64, double, <, -100)
REDUCE(seedhi64, double, >, 100)
#ifdef ORACLE
int main(void) {
  return check_lo32() || check_hi32() || check_lo64() || check_hi64() ||
         check_seedlo32() || check_seedhi32() || check_seedlo64() || check_seedhi64();
}
#endif
