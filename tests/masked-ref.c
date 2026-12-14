// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
typedef unsigned U;
extern long last(const U *, unsigned long);
extern int last8(const unsigned char *, U);
extern int last16(const unsigned short *, U);
extern int last32(const U *, U);
extern int extract(const U *, const U *, int);
extern int extract16(const U *, const U *, int);
extern int before_store(U *, const U *, int);
static U a[100], b[100], d[100];

static int check(U n) {
  static unsigned char x[100];
  static unsigned short y[100];
  int want = -1;
  for (U i = 0; i < n; ++i) {
    x[i] = a[i] ? 0x80 : 0;
    y[i] = a[i] ? 0x8000 : 0;
    if (a[i])
      want = i;
  }
#ifdef TEST_AUTO
  extern int lastSigned(const U *, int);
  extern long lastZero(const U *, long, long);
  long zero = 0x100000001L;
  for (U i = 0; i < n; ++i)
    if (!a[i])
      zero = i;
  if (lastSigned(a, n) != (want < 0 ? -77 : want) ||
      lastZero(a, n, 0x100000001L) != zero)
    return 1;
#endif
  return last(a, n) != want || last32(a, n) != want ||
         last8(x, n) != want || last16(y, n) != want;
}

int main(void) {
  for (U bits = 0; bits < 65536; ++bits) {
    int value = -77, wide = -77;
    for (U i = 0; i < 16; ++i) {
      a[i] = bits & (1u << i);
      b[i] = 12345 + 71 * i;
      if (!a[i])
        wide = b[i];
      if (i < 4 && a[i])
        value = b[i];
    }
    if (extract(a, b, -77) != value)
      return 1;
    if (extract16(a, b, -77) != wide)
      return 15;
    if (check(16))
      return 2;
#ifdef TEST_AUTO
    // Length 16 now takes the short path. Exercise each mask in a full
    // vector scan too, followed by an empty group for each polarity.
    for (U fill = 0; fill <= 1; ++fill) {
      for (U i = 16; i < 32; ++i)
        a[i] = fill;
      if (check(32))
        return 18;
    }
    // At each shorter length, visit every low-n-bit mask exactly once.
    for (U n = 15; n && bits < (1u << n); --n)
      if (check(n))
        return 17;
#endif
  }
  a[0] = a[1] = a[2] = a[3] = 0;
  if (before_store(a, b, -77) != -77 || a[0] != 1)
    return 16;
  for (U n = 0; n <= 99; ++n)
    for (U j = 0; j <= n; ++j) {
      for (U i = 0; i < 100; ++i)
        a[i] = i == j ? 0x80000000u : 0;
      if (check(n))
        return 3;
    }
  for (U i = 0; i < 100; ++i) {
    a[i] = i % 3 ? i % 11 : 0x80000001u + i;
    b[i] = (i * 13) & 31;
  }
#define RUN(name, expr, old, code)                                             \
  do {                                                                         \
    extern void name(U *, const U *, const U *, U);                            \
    d[99] = 0x12345678u;                                                       \
    name(d, a, b, 99);                                                         \
    if (d[99] != 0x12345678u)                                                  \
      return code;                                                             \
    for (U i = 0; i < 99; ++i)                                                 \
      if (d[i] != ((a[i] & 31u) < b[i] ? (U)(expr) : (U)(old)))                \
        return code;                                                           \
  } while (0)
  RUN(add, a[i] + b[i], a[i], 4);
  RUN(mul, a[i] * b[i], a[i], 5);
  RUN(sub, a[i] - b[i], 0xa551038fu, 6);
  RUN(and_bits, a[i] & b[i], 0xa551038fu, 7);
  RUN(or_bits, a[i] | b[i], 0xa551038fu, 8);
  RUN(xor_bits, a[i] ^ b[i], 0xa551038fu, 9);
  RUN(shl, a[i] << b[i], 0xa551038fu, 10);
  RUN(shr, a[i] >> b[i], 0xa551038fu, 11);
  RUN(sar, (int)a[i] >> b[i], 0xa551038fu, 12);
  RUN(nonzero, a[i] + b[i], a[i] + 3, 13);
  RUN(reversed, b[i] - a[i], 0u - a[i], 14);
  return 0;
}
