// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
typedef unsigned char B;
typedef unsigned short H;
typedef unsigned U;
#ifdef ORACLE
#define MAP(name, D, T, C, op)                                                 \
  void name(D *, const T *, const T *, U);                                     \
  static int check_##name(void) {                                              \
    T a[66], b[66];                                                            \
    D out[66];                                                                 \
    for (U n = 0; n <= 65; ++n) {                                              \
      for (U i = 0; i <= n; ++i) {                                             \
        a[i] = (i + n) * 0x97b9u;                                              \
        b[i] = (3 * i + n) * 0x859du;                                          \
      }                                                                        \
      out[n] = 42;                                                             \
      name(out, a, b, n);                                                      \
      if (out[n] != 42)                                                        \
        return 1;                                                              \
      for (U i = 0; i < n; ++i)                                                \
        if (out[i] != (D)(C)(a[i] op b[i]))                                    \
          return 1;                                                            \
    }                                                                          \
    return 0;                                                                  \
  }
#else
#define MAP(name, D, T, C, op)                                                 \
  void name(D *restrict out, const T *a, const T *b, U n) {                    \
    for (U i = 0; i < n; ++i)                                                  \
      out[i] = (C)(a[i] op b[i]);                                              \
  }
#endif
MAP(byte_sub, H, B, B, -)
MAP(byte_add, H, B, signed char, +)
MAP(byte_diff, U, B, signed char, -)
MAP(byte_and, U, B, signed char, &)
MAP(half_or, U, H, short, |)
MAP(half_xor, U, H, H, ^)
#ifdef ORACLE
int main(void) {
  return check_byte_sub() || check_byte_add() || check_byte_diff() ||
         check_byte_and() || check_half_or() || check_half_xor();
}
#endif
