// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Compare direct saturating operations against widened scalar arithmetic.
typedef unsigned char B;
typedef unsigned short H;
typedef unsigned U;
typedef signed char S;
#ifdef ORACLE
#define ADD(x, y) ((long)(x) + (y) > max ? max : (long)(x) + (y))
#define SUB(x, y) ((x) < (y) ? 0 : (x) - (y))
#define CLAMP(x) ((x) > 127 ? 127 : (x) < -128 ? -128 : (x))
#define CASE(name, T, expr)                                                    \
  void name(T *, const T *, const T *, U);                                     \
  static int check_##name(void) {                                              \
    const long max = (T) - 1;                                                  \
    T a[66], b[66], d[66];                                                     \
    for (U n = 0; n <= 65; ++n) {                                              \
      for (U i = 0; i <= 65; ++i) {                                            \
        a[i] = (i + n) * 0x9e3779b9u;                                          \
        b[i] = (3 * i + n) * 0xd7654321u;                                      \
        d[i] = 42;                                                             \
      }                                                                        \
      unsigned long rm = n & 3, sat = (n >> 2) & 1, p, q;                      \
      asm volatile("csrw 10,%0\ncsrw 9,%1" ::"r"(rm), "r"(sat) : "memory");    \
      name(d, a, b, n);                                                        \
      asm volatile("csrr %0,10\ncsrr %1,9" : "=r"(p), "=r"(q)::"memory");      \
      if (rm != p || sat != q)                                                 \
        return 1;                                                              \
      for (U i = 0; i <= 65; ++i) {                                            \
        long x = a[i], y = b[i];                                               \
        if (d[i] != (i < n ? (T)(expr) : 42))                                  \
          return 1;                                                            \
      }                                                                        \
    }                                                                          \
    return 0;                                                                  \
  }
#define SUM(x, y) CLAMP((x) + (y))
#define DIFF(x, y) CLAMP((x) - (y))
#else
#define ADD __builtin_elementwise_add_sat
#define SUB __builtin_elementwise_sub_sat
#define SUM ADD
#define DIFF SUB
#define CASE(name, T, expr)                                                    \
  void name(T *restrict d, const T *a, const T *b, U n) {                      \
    for (U i = 0; i < n; ++i) {                                                \
      T x = a[i], y = b[i];                                                    \
      d[i] = (expr);                                                           \
    }                                                                          \
  }
#endif
CASE(add8, B, ADD(x, y))
CASE(sub8, B, SUB(x, y))
CASE(add16, H, ADD(x, y))
CASE(sub16, H, SUB(x, y))
CASE(add32, U, ADD(x, y))
CASE(sub32, U, SUB(x, y))
CASE(reverse, S, DIFF(y, SUM(x, y)))
CASE(first, S, DIFF(SUM(x, y), x))
#ifdef ORACLE
int main(void) {
  asm volatile(".word 0x00007057" ::: "memory");
  return check_add8() || check_sub8() || check_add16() || check_sub16() ||
         check_add32() || check_sub32() || check_reverse() || check_first();
}
#endif
