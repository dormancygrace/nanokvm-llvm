// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
typedef unsigned char B;
typedef unsigned U;
typedef unsigned short H1 __attribute__((aligned(1), may_alias));
typedef unsigned U1 __attribute__((aligned(1), may_alias));
typedef unsigned long L1 __attribute__((aligned(1), may_alias));

#ifdef ORACLE
#define MAP(name, T, D, C, OP)                                                 \
  void name(D *, const T *, const T *, U);                                     \
  static int check_##name(void) {                                              \
    B a[536], b[536], d[536];                                                  \
    for (U k = 0; k < 8; ++k) {                                                \
      T *x = (T *)(a + k), *y = (T *)(b + 7 - k);                              \
      D *z = (D *)(d + 1 + (3 * k) % 8);                                       \
      for (U i = 0; i < 65; ++i) {                                             \
        x[i] = (T)(0x9e3779b97f4a7c15UL * (i + 5));                            \
        y[i] = (T)(0xd562ac24e1297b91UL * (i + 11));                           \
      }                                                                        \
      for (U n = 0; n <= 65; ++n) {                                            \
        ((B *)z)[-1] = 57;                                                     \
        z[n] = 42;                                                             \
        name(z, x, y, n);                                                      \
        if (((B *)z)[-1] != 57 || z[n] != 42)                                  \
          return 1;                                                            \
        for (U i = 0; i < n; ++i)                                              \
          if (z[i] != (D)(C)((x[i] + 0u) OP y[i]))                             \
            return 1;                                                          \
      }                                                                        \
    }                                                                          \
    return 0;                                                                  \
  }
#else
#define MAP(name, T, D, C, OP)                                                 \
  void name(D *restrict d, const T *a, const T *b, U n) {                      \
    for (U i = 0; i < n; ++i)                                                  \
      d[i] = (C)((a[i] + 0u) OP b[i]);                                         \
  }
#endif
MAP(add16, H1, H1, H1, +)
MAP(add32, U1, U1, U1, +)
MAP(add64, L1, L1, L1, +)
MAP(sub16, H1, H1, H1, -)
MAP(sub32, U1, U1, U1, -)
MAP(or16, H1, H1, H1, |)
MAP(or32, U1, U1, U1, |)
MAP(xor16, H1, H1, H1, ^)
MAP(and32, U1, U1, U1, &)
MAP(or64, L1, L1, L1, |)
MAP(wide_u, H1, U1, unsigned short, +)
MAP(wide_s, H1, U1, short, +)
MAP(wide_sub, H1, U1, short, -)
MAP(wide_mul, H1, U1, short, *)
MAP(wide_and, H1, U1, short, &)
MAP(wide_or, H1, U1, short, |)
MAP(wide_xor, H1, U1, short, ^)
#ifdef ORACLE
int main(void) {
  return check_add16() || check_add32() || check_add64() || check_wide_u() ||
         check_wide_s() || check_wide_sub() || check_wide_mul() ||
         check_wide_and() || check_wide_or() || check_wide_xor() ||
         check_sub16() || check_sub32() || check_or16() || check_or32() ||
         check_xor16() || check_and32() || check_or64();
}
#endif
#ifndef ORACLE
// Two independent loops must each get a complete narrow group.
void wide_pair(U1 *restrict d, U1 *restrict e, const H1 *a, const H1 *b, U n) {
  for (U i = 0; i < n; ++i)
    d[i] = (unsigned short)(a[i] + b[i]);
  for (U i = 0; i < n; ++i)
    e[i] = (short)(a[i] - b[i]);
}

typedef unsigned v4 __attribute__((vector_size(16), aligned(1)));
void unaligned(v4 *d, const v4 *a, const v4 *b) { *d = *a + *b; }
#endif
#ifndef ORACLE
// A stride of two must never turn into a contiguous byte load.
void every_other(U1 *restrict d, const U1 *a, const U1 *b, U n) {
  for (U i = 0; i < n; ++i)
    d[i] = a[2 * i] + b[i];
}
#endif
