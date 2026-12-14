// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Widen before adding the bias for the full-range, large-shift cases.
// The signed 2E bias tests deliberately stay within the nsw input domain.
#ifdef ORACLE
#define TEST(name, D, A, T, E, shift, product)                                 \
  extern void name(D *, const A *, const A *, unsigned);                       \
  static int check_##name(void) {                                              \
    typedef __int128 I;                                                        \
    const I high = ((I)1 << (E - 1)) - 1, low = -high - 1;                     \
    const I max = ((I)1 << (8 * sizeof(A) - 1)) - 1;                           \
    const I scale = (I)1 << shift, half = scale / 2;                           \
    const I limit = max - (!product && sizeof(T) == sizeof(A) ? half : 0);     \
    const I edges[] = {                                                        \
        -max - 1,          limit, -1, 0, 1, -half, half, high * scale + half,  \
        low * scale - half};                                                   \
    A a[513], b[513];                                                          \
    D d[514];                                                                  \
    for (unsigned i = 0; i < 513; ++i) {                                       \
      I x = edges[i % 9] + (int)(i / 81 % 3) - 1;                              \
      if (i >= 243)                                                            \
        x = (A)(i * 0x9e3779b97f4a7c15UL);                                     \
      a[i] = x > limit ? limit : x < -max - 1 ? -max - 1 : x;                  \
      b[i] = edges[i / 9 % 7];                                                 \
    }                                                                          \
    d[513] = 42;                                                               \
    name(d, a, b, 513);                                                        \
    for (unsigned i = 0; i < 513; ++i) {                                       \
      I x = product ? (I)a[i] * b[i] : a[i];                                   \
      I v = (x >> shift) + ((x >> (shift - 1)) & 1);                           \
      if (d[i] != (v < low ? low : v > high ? high : v))                       \
        return 1;                                                              \
    }                                                                          \
    return d[513] != 42;                                                       \
  }
#else
#define TEST(name, D, A, T, E, shift, product)                                 \
  void name(D *restrict d, const A *a, const A *b, unsigned n) {               \
    const T high = ((T)1 << (E - 1)) - 1;                                      \
    for (unsigned i = 0; i < n; ++i) {                                         \
      T x = product ? (T)a[i] * b[i] : a[i];                                   \
      T v = (x + ((T)1 << (shift - 1))) >> shift;                              \
      d[i] = v > high ? high : v < -high - 1 ? -high - 1 : v;                  \
    }                                                                          \
  }
#endif
TEST(q15, short, short, int, 16, 15, 1)
TEST(q31, int, int, long, 32, 31, 1)
TEST(clip16, short, int, int, 16, 3, 0)
TEST(clip32, int, long, long, 32, 3, 0)
TEST(hi16, short, int, long, 16, 16, 0)
TEST(hi32, int, long, __int128, 32, 32, 0)
#ifdef ORACLE
int main(void) {
  return check_q15() || check_q31() || check_clip16() || check_clip32() ||
         check_hi16() || check_hi32();
}
#endif
