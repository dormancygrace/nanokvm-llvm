// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#define PRODUCTS(M)                                                            \
  M(q7, signed char, int, 7) M(q15, short, int, 15) M(q31, int, long, 31)
#ifndef ORACLE
#define MUL(d, x, y, W, Q)                                                     \
  do {                                                                         \
    W high = ((W)1 << Q) - 1;                                                  \
    W r = ((W)(x) * (y) + ((W)1 << (Q - 1))) >> Q;                             \
    (d) = r > high ? high : r < -high - 1 ? -high - 1 : r;                     \
  } while (0)
#define PRODUCT(name, T, W, Q)                                                 \
  void name(T *restrict d, const T *a, const T *b, unsigned n) {               \
    for (unsigned i = 0; i < n; ++i)                                           \
      MUL(d[i], a[i], b[i], W, Q);                                             \
  }                                                                            \
  void name##x(T *restrict d, const T *a, T k, unsigned n) {                   \
    for (unsigned i = 0; i < n; ++i)                                           \
      MUL(d[i], a[i], k, W, Q);                                                \
  }
PRODUCTS(PRODUCT)
void alias(short *d, short *a, short *b, unsigned n) {
  for (unsigned i = 0; i < n; ++i)
    MUL(d[i], a[i], b[i], int, 15);
}
void inplace(short *restrict a, short *b, unsigned n) {
  for (unsigned i = 0; i < n; ++i)
    MUL(a[i], a[i], b[i], int, 15);
}
void wide(short *restrict d, short *a, short *b, unsigned n) {
#if !defined(__OPTIMIZE_SIZE__)
#pragma clang loop vectorize_width(32)
#endif
  for (unsigned i = 0; i < n; ++i)
    MUL(d[i], a[i], b[i], int, 15);
}
#else
#define RUN(name, T, W, Q)                                                     \
  do {                                                                         \
    extern void name(T *, const T *, const T *, unsigned);                     \
    extern void name##x(T *, const T *, T, unsigned);                          \
    T a[65], b[65], d[65], k = (T)(1u << Q);                                   \
    for (unsigned i = 0; i < 65; ++i) {                                        \
      a[i] = i % 3 ? i * 0x9e3779b9u : k;                                      \
      b[i] = i % 5 ? ~i * 37u : k;                                             \
    }                                                                          \
    for (unsigned n = 0; n <= 64; ++n)                                         \
      for (int vx = 0; vx <= 1; ++vx) {                                        \
        for (int i = 0; i < 65; ++i)                                           \
          d[i] = 42;                                                           \
        unsigned long rm = n & 3, sat = (n >> 2) & 1, p, q;                    \
        asm volatile("csrw 10,%0\ncsrw 9,%1" ::"r"(rm), "r"(sat) : "memory");  \
        if (vx)                                                                \
          name##x(d, a, k, n);                                                 \
        else                                                                   \
          name(d, a, b, n);                                                    \
        asm volatile("csrr %0,10\ncsrr %1,9" : "=r"(p), "=r"(q)::"memory");    \
        if (rm != p || sat != q)                                               \
          return Q + 1;                                                        \
        for (unsigned i = 0; i < 65; ++i) {                                    \
          long v = (long)a[i] * (vx ? k : b[i]);                               \
          long r = (v >> Q) + ((v >> (Q - 1)) & 1);                            \
          if (d[i] != (i >= n ? 42 : r > (1L << Q) - 1 ? (1L << Q) - 1 : r))   \
            return Q;                                                          \
        }                                                                      \
      }                                                                        \
  } while (0);
int main(void) {
  asm volatile(".word 0x00007057" ::: "memory");
  PRODUCTS(RUN)
  return 0;
}
#endif
