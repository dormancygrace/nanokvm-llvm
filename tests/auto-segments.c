// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Fill all three fields and check the tail past the last complete tuple.
typedef unsigned char B;
typedef unsigned long N;
#define SHAPES(F)                                                              \
  F(pair16, unsigned short, 2)                                                 \
  F(quad32, unsigned, 4) F(five8, B, 5) F(pair64, N, 2) F(five32, unsigned, 5) \
      F(eight8, B, 8)
// Also run these at the ordinary loop-vectorizer width.
#ifdef ORACLE
#define GRAY(name, value)                                                      \
  extern void name(B *, const B *, N);                                         \
  static int check_##name(const B *p, N n) {                                   \
    B out[100];                                                                \
    out[n] = 42;                                                               \
    name(out, p, n);                                                           \
    for (N i = 0; i < n; ++i)                                                  \
      if (out[i] != (B)((value) >> 8))                                         \
        return 1;                                                              \
    return out[n] != 42;                                                       \
  }
#else
#define GRAY(name, value)                                                      \
  void name(B *restrict out, const B *p, N n) {                                \
    for (N i = 0; i < n; ++i)                                                  \
      out[i] = (value) >> 8;                                                   \
  }
#endif
GRAY(gray2, 77 * p[2 * i] + 150 * p[2 * i + 1])
GRAY(blend, 77 * p[2 * i] + 179 * p[2 * i + 1])
GRAY(low, p[2 * i] + 77 * p[2 * i + 1])
GRAY(high, 77 * p[2 * i] + p[2 * i + 1])
GRAY(gray4,
     77 * p[4 * i] + 150 * p[4 * i + 1] + 29 * p[4 * i + 2] + p[4 * i + 3])
GRAY(biased, 77 * p[3 * i] + 150 * p[3 * i + 1] + 29 * p[3 * i + 2] + 128)
GRAY(wrapbias, 77 * p[3 * i] + 150 * p[3 * i + 1] + 29 * p[3 * i + 2] + 0xff80)
GRAY(power, 64 * p[3 * i] + 150 * p[3 * i + 1] + 29 * p[3 * i + 2] + 128)
GRAY(shifted, 77 * p[3 * i] + 128 * p[3 * i + 1] + 29 * p[3 * i + 2])
GRAY(purepow, 64 * p[3 * i] + 128 * p[3 * i + 1] + 32 * p[3 * i + 2] + 128)
GRAY(too_wide, 256 * p[3 * i] + 67 * p[3 * i + 1] + 77 * p[3 * i + 2])
GRAY(pair_bias, 77 * p[2 * i] + 150 * p[2 * i + 1] + 128)
GRAY(pair_shift, 64 * p[2 * i] + 150 * p[2 * i + 1])
#ifdef ORACLE
#define TEST(name, T, M)                                                       \
  {                                                                            \
    extern void name(T *, const T *, N);                                       \
    T a[64 * M], b[64 * M];                                                    \
    for (N i = 0; i < 64 * M; ++i) {                                           \
      a[i] = i * 1234567 + 17;                                                 \
      b[i] = 0;                                                                \
    }                                                                          \
    name(b, a, 63);                                                            \
    for (N i = 0; i < 64 * M; ++i)                                             \
      if (b[i] != (i < 63 * M ? a[i / M * M + M - 1 - i % M] : 0))             \
        return 1;                                                              \
  }
static int more(void) { SHAPES(TEST) return 0; }
#else
#define TEST(name, T, M)                                                       \
  void name(T *restrict d, const T *a, N n) {                                  \
    for (N i = 0; i < n; ++i) {                                                \
      _Pragma("clang loop unroll(full)") for (int j = 0; j < M; ++j)           \
          d[M * i + j] = a[M * i + M - 1 - j];                                 \
    }                                                                          \
  }
SHAPES(TEST)
// Near misses for the width hint. Inspect the input to LoopVectorize.
#define CONTROL(name, T, first, value)                                         \
  void name(B *restrict d, const T *p, N n) {                                  \
    for (N i = first; i < n; ++i)                                              \
      d[i] = value;                                                            \
  }
CONTROL(wrong_shift, B, 0, (77 * p[2 * i] + 150 * p[2 * i + 1]) >> 7)
CONTROL(signed_fields, signed char, 0,
        (77 * p[2 * i] + 150 * p[2 * i + 1]) >> 8)
CONTROL(gray5, B, 0,
        (77 * p[5 * i] + 99 * p[5 * i + 1] + 29 * p[5 * i + 2] +
         11 * p[5 * i + 3] + 3 * p[5 * i + 4]) >>
            8)
CONTROL(offset, B, 1, (77 * p[2 * i] + 150 * p[2 * i + 1]) >> 8)
void gray(B *restrict dst, const B *p, N n) {
  for (N i = 0; i < n; ++i)
    dst[i] = (77 * p[3 * i] + 150 * p[3 * i + 1] + 29 * p[3 * i + 2]) >> 8;
}
#endif
#ifdef ORACLE
void gray(B *, const B *, N);
void split(const B *, B *, B *, B *, N);
void join(B *, const B *, const B *, const B *, N);
void reverse(B *, const B *, N);
int main(void) {
  B src[400], dst[300], rev[300], x[100], y[100], z[100];
  for (N i = 0; i < 400; ++i)
    src[i] = 53 * i + 41;
  for (N n = 0; n < 100; ++n) {
    for (N i = 0; i < 300; ++i)
      dst[i] = rev[i] = 42;
    for (N i = 0; i < 100; ++i)
      x[i] = y[i] = z[i] = 42;
    if (check_gray2(src, n) || check_blend(src, n) || check_low(src, n) ||
        check_high(src, n) || check_gray4(src, n) || check_biased(src, n) ||
        check_wrapbias(src, n) ||
        check_power(src, n) || check_shifted(src, n) ||
        check_purepow(src, n) || check_too_wide(src, n) ||
        check_pair_bias(src, n) || check_pair_shift(src, n))
      return 2;
    gray(dst, src, n);
    for (N j = 0; j < n; ++j)
      if (dst[j] !=
          (77 * src[3 * j] + 150 * src[3 * j + 1] + 29 * src[3 * j + 2]) >> 8)
        return 1;
    split(src, x, y, z, n);
    join(dst, x, y, z, n);
    reverse(rev, src, n);
    for (N i = 0; i < 300; ++i) {
      B v = i < 3 * n ? src[i] : 42;
      if (dst[i] != v || rev[i / 3 * 3 + 2 - i % 3] != v ||
          (i % 3 == 0   ? x
           : i % 3 == 1 ? y
                        : z)[i / 3] != v)
        return 1;
    }
  }
  return more();
}
#else
void split(const B *src, B *restrict x, B *restrict y, B *restrict z, N n) {
  for (N i = 0; i < n; ++i) {
    x[i] = src[3 * i];
    y[i] = src[3 * i + 1];
    z[i] = src[3 * i + 2];
  }
}
void join(B *restrict dst, const B *x, const B *y, const B *z, N n) {
  for (N i = 0; i < n; ++i) {
    dst[3 * i] = x[i];
    dst[3 * i + 1] = y[i];
    dst[3 * i + 2] = z[i];
  }
}
void reverse(B *restrict dst, const B *src, N n) {
  for (N i = 0; i < n; ++i) {
    dst[3 * i] = src[3 * i + 2];
    dst[3 * i + 1] = src[3 * i + 1];
    dst[3 * i + 2] = src[3 * i];
  }
}
#endif
