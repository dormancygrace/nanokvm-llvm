// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
typedef unsigned U;

long last(const U *a, unsigned long n) {
  long last = -1;
  for (unsigned long i = 0; i < n; ++i)
    if (a[i])
      last = i;
  return last;
}

int last32(const U *a, U n) {
  int last = -1;
  for (U i = 0; i < n; ++i)
    if (a[i])
      last = i;
  return last;
}

int last8(const unsigned char *a, U n) {
  int last = -1;
  for (U i = 0; i < n; ++i)
    if (a[i])
      last = i;
  return last;
}

int last16(const unsigned short *a, U n) {
  int last = -1;
  for (U i = 0; i < n; ++i)
    if (a[i])
      last = i;
  return last;
}

#define TEST(name, expr, old)                                                  \
  void name(U *restrict d, const U *a, const U *b, U n) {                      \
    for (U i = 0; i < n; ++i)                                                  \
      d[i] = (a[i] & 31u) < b[i] ? (expr) : (old);                             \
  }
TEST(add, a[i] + b[i], a[i])
TEST(mul, a[i] * b[i], a[i])
TEST(sub, a[i] - b[i], 0xa551038fu)
TEST(and_bits, a[i] & b[i], 0xa551038fu)
TEST(or_bits, a[i] | b[i], 0xa551038fu)
TEST(xor_bits, a[i] ^ b[i], 0xa551038fu)
TEST(shl, a[i] << b[i], 0xa551038fu)
TEST(shr, a[i] >> b[i], 0xa551038fu)
TEST(sar, (int)a[i] >> b[i], 0xa551038fu)
// Non-neutral operand and reversed subtraction must not become masked
// adds/subs.
TEST(nonzero, a[i] + b[i], a[i] + 3)
TEST(reversed, b[i] - a[i], 0u - a[i])

#ifdef TEST_AUTO
int lastSigned(const U *a, int n) {
  int last = -77;
  for (int i = 0; i < n; ++i)
    if (a[i])
      last = i;
  return last;
}

long lastZero(const U *a, long n, long fallback) {
  long last = fallback;
  for (long i = 0; i < n; ++i)
    if (!a[i])
      last = i;
  return last;
}

int computedBound(const U *a, U n) {
  int last = -1;
  for (U i = 0; i < n - 1; ++i)
    if (a[i])
      last = i;
  return last;
}

int disabled(const U *a, U n) {
  int last = -1;
#pragma clang loop vectorize(disable)
  for (U i = 0; i < n; ++i)
    if (a[i])
      last = i;
  return last;
}

#define KEY_SCAN(name, test)                                                   \
  int name(const U *a, U n, U key) {                                           \
    int last = -1;                                                             \
    for (U i = 0; i < n; ++i)                                                  \
      if (test)                                                                \
        last = i;                                                              \
    return last;                                                               \
  }
KEY_SCAN(findKey, a[i] == key)
KEY_SCAN(aboveKey, a[i] > key)
KEY_SCAN(matchBits, a[i] & key)
#endif

#ifdef TEST_POLICY
typedef struct {
  const U *a;
  U n;
} Span;

int scanSpan(const Span *s) { return last32(s->a, s->n); }
int fixed64(const U *a) { return last32(a, 64); }
int fixed4096(const U *a) { return last32(a, 4096); }

int scan4(const U *a, U n) {
  int last = -1;
#pragma clang loop vectorize_width(4)
  for (U i = 0; i < n; ++i)
    if (a[i])
      last = i;
  return last;
}

int scan8(const U *a, U n) {
  int last = -1;
#pragma clang loop vectorize_width(8)
  for (U i = 0; i < n; ++i)
    if (a[i])
      last = i;
  return last;
}

int scanCopy(const U *a, U n, char *restrict d, const char *s, U m) {
  for (U i = 0; i < m; ++i)
    d[i] = s[i];
  return last32(a, n);
}

int scanRotate(const U *a, U n, U *restrict d, const U *s, U m) {
  for (U i = 0; i < m; ++i)
    d[i] = __builtin_rotateleft32(s[i], 7);
  return last32(a, n);
}
#endif
