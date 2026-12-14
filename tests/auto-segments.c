// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Fill all three fields and check the tail past the last complete tuple.
typedef unsigned char B;
typedef unsigned long N;
#ifdef ORACLE
void split(const B *, B *, B *, B *, N);
void join(B *, const B *, const B *, const B *, N);
void reverse(B *, const B *, N);
int main(void) {
  B src[300], dst[300], rev[300], x[100], y[100], z[100];
  for (N i = 0; i < 300; ++i)
    src[i] = 53 * i + 41;
  for (N n = 0; n < 100; ++n) {
    for (N i = 0; i < 300; ++i)
      dst[i] = rev[i] = 42;
    for (N i = 0; i < 100; ++i)
      x[i] = y[i] = z[i] = 42;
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
  return 0;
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
