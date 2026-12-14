// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
typedef unsigned char B;
typedef unsigned short H;
typedef unsigned U;
#define PROTO(name, T, I) void name(U *restrict d, const T *a, const I *indices, U n)
#ifdef ORACLE
PROTO(byte, B, B);
PROTO(half, H, B);
PROTO(word, U, B);
PROTO(high, B, U);
PROTO(masked, B, U);
int main(void) {
  B bytes[256], ix[131];
  H halves[256];
  U words[256], u[131], out[131];
  for (U i = 0; i < 256; ++i) {
    words[i] = ~i * 0x9e3779b9u;
    bytes[i] = halves[i] = words[i];
  }
  for (U i = 0; i < 131; ++i) u[i] = ix[i] = ~i * 13;
#define CHECK(name, a, ids)                                                    \
  name(out, a, ids, n);                                                        \
  for (U j = 0; j < n; ++j) if (out[j] != a[ix[j]]) return 1
  for (U n = 0; n <= 131; ++n) {
    CHECK(byte, bytes, ix);
    CHECK(half, halves, ix);
    CHECK(word, words, ix);
    CHECK(high, bytes, u);
  }
  for (U i = 0; i < 131; i += 2) u[i] = ~0u;
  masked(out, bytes, u, 131);
  for (U i = 0; i < 131; ++i)
    if (out[i] != (i % 2 ? bytes[ix[i]] : 0)) return 2;
  return 0;
}
#else
#define LOOKUP(name, T, I) PROTO(name, T, I) {                                 \
    for (U i = 0; i < n; ++i) d[i] = a[indices[i]];                            \
  }
LOOKUP(byte, B, B)
LOOKUP(half, H, B)
LOOKUP(word, U, B)
LOOKUP(high, B, U)
PROTO(masked, B, U) {
  for (U i = 0; i < n; i++) d[i] = indices[i] < 256 ? a[indices[i]] : 0;
}
#endif
