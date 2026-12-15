// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
typedef unsigned char B;
typedef unsigned short H;
typedef unsigned U;
#define PROTO(name, T, I) void name(U *restrict d, const T *a, const I *indices, U n)
#define TABLE(name, D, T, I) void name(D *restrict d, const T *a, const I *x, U n)
#ifdef ORACLE
TABLE(zero16, H, B, B);
TABLE(sign16, H, B, signed char);
TABLE(zero8, B, B, B);
TABLE(bias, B, B, B);
TABLE(times7, B, B, B);
void subtract(U *restrict d, const U *a, const B *x, U n, U k);
TABLE(consumer, U, U, B);
TABLE(full16, H, H, H);
PROTO(byte, B, B);
PROTO(half, H, B);
PROTO(word, U, B);
PROTO(high, B, U);
PROTO(masked, B, U);
int main(void) {
  B bytes[256], ix[131];
  H halves[256], ids[131], h[131]; B b[131]; signed char s[131];
  U words[256], u[131], out[131];
  for (U i = 0; i < 256; ++i) {
    words[i] = ~i * 0x9e3779b9u;
    bytes[i] = halves[i] = words[i];
  }
  for (U i = 0; i < 131; ++i) u[i] = ix[i] = ~i * 13;
#define CHECK(name, a, ids)                                                    \
  name(out, a, ids, n);                                                        \
  for (U j = 0; j < n; ++j) if (out[j] != a[ix[j]]) return 1
  for (U i = 0; i < 131; ++i) {
    if (i < 4) u[i] = ix[i] = (B[]){0, 127, 128, 255}[i];
    ids[i] = ix[i];
    s[i] = ix[i] & 127;
  }
  for (U n = 0; n <= 131; ++n) {
    zero16(h, bytes, ix, n);
    zero8(b, bytes, ix, n);
    for (U i = 0; i < n; ++i)
      if (h[i] != bytes[ix[i]] || b[i] != h[i]) return 3;
    bias(b, bytes, ix, n);
    consumer(out, words, ix, n);
    for (U i = 0; i < n; ++i)
      if (b[i] != (B)(bytes[ix[i]] + 17) || out[i] != words[ix[i]] + 3)
        return 6;
    times7(b, bytes, ix, n);
    subtract(out, words, ix, n, 3 * n + 1);
    for (U i = 0; i < n; ++i)
      if (b[i] != (B)(bytes[ix[i]] * 7) ||
          out[i] != words[ix[i]] - (3 * n + 1))
        return 7;
    sign16(h, bytes, s, n);
    for (U i = 0; i < n; ++i) if (h[i] != bytes[s[i]]) return 4;
    full16(h, halves, ids, n);
    for (U i = 0; i < n; ++i) if (h[i] != halves[ids[i]]) return 5;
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
#define READ(name, D, T, I) TABLE(name, D, T, I) { \
  for (U i = 0; i < n; ++i) d[i] = a[x[i]]; \
}
READ(zero16, H, B, B)
READ(sign16, H, B, signed char)
READ(zero8, B, B, B)
READ(full16, H, H, H)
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

#ifndef ORACLE
// Exact multiple of VF so optsize can vectorize without a scalar epilogue.
void fixed(U *restrict d, const U *a, const B *x) {
  for (unsigned long i = 0; i < 1024; ++i) d[i] = a[x[i]];
}
TABLE(reverse, U, U, B) {
  for (unsigned long i = n; i--;) d[i] = a[x[i]];
}
TABLE(stepin, U, U, B) {
  for (unsigned long i = 0; i < n; ++i) d[i] = a[x[2*i]];
}
TABLE(stepout, U, U, B) {
  for (unsigned long i = 0; i < n; ++i) d[2*i] = a[x[i]];
}
void indirect(U *restrict d, const U **table, const B *x, U n) {
  const U *a = *table;
  for (U i = 0; i < n; ++i) d[i] = a[x[i]];
}
TABLE(bias, B, B, B) {
  for (U i = 0; i < n; ++i) d[i] = a[x[i]] + 17;
}
TABLE(times7, B, B, B) {
  for (U i = 0; i < n; ++i) d[i] = a[x[i]] * 7;
}
void subtract(U *restrict d, const U *a, const B *x, U n, U k) {
  for (U i = 0; i < n; ++i) d[i] = a[x[i]] - k;
}
TABLE(divide, U, U, B) {
  for (U i = 0; i < n; ++i) d[i] = a[x[i]] / 7;
}
TABLE(consumer, U, U, B) {
  for (U i = 0; i < n; ++i) d[i] = a[x[i]] + 3;
}
#endif
