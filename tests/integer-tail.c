// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
typedef unsigned char B;
typedef unsigned short H;
typedef unsigned U;
#define OPS(M, T) M(T, add, +) M(T, sub, -) M(T, and, &) M(T, or, |) M(T, xor, ^)
#define ALL(M) OPS(M, B) OPS(M, H) OPS(M, U)
#ifndef ORACLE
#define LOOP(T, name, op)                                                      \
  void name##T(T *restrict d, const T *a, const T *b, U n) {                   \
    for (U i = 0; i < n; ++i)                                                  \
      d[i] = a[i] op b[i];                                                     \
  }
ALL(LOOP)
void overlap(B *d, const B *a, const B *b, U n) {
  for (U i = 0; i < n; ++i)
    d[i] = a[i] - b[i];
}
#else
#define PROTO(T, name, op) void name##T(T *, const T *, const T *, U);
ALL(PROTO)
void overlap(B *, const B *, const B *, U);
#define CHECK(T, name, op)                                                     \
  do {                                                                         \
    T a[130], b[130], d[130];                                                  \
    for (U i = 0; i <= n; ++i) {                                               \
      a[i] = (T)(i * 0x71351ac1u + 9);                                         \
      b[i] = (T)(i * 0x97b23055u + 227);                                       \
      d[i] = (T)~(a[i] op b[i]);                                               \
    }                                                                          \
    name##T(d, a, b, n);                                                       \
    for (U i = 0; i <= n; ++i) {                                               \
      T value = (T)(a[i] op b[i]);                                             \
      if (d[i] != (i == n ? (T)~value : value))                                \
        return 1;                                                              \
    }                                                                          \
  } while (0);
int main(void) {
  for (U n = 0; n <= 129; ++n) {
    ALL(CHECK)
    B a[131], b[129], x = 31;
    a[0] = x;
    a[n + 1] = 0x5a;
    for (U i = 0; i < n; ++i)
      b[i] = (B)(37 * i + 5);
    overlap(a + 1, a, b, n);
    for (U i = 0; i < n; ++i)
      if (a[i + 1] != (x -= b[i]))
        return 2;
    if (a[n + 1] != 0x5a)
      return 3;
  }
  return 0;
}
#endif
