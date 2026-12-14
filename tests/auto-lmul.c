// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#define XOR(T, name)                                                           \
  void name(T *restrict d, const T *a, const T *b, unsigned n) {               \
    for (unsigned i = 0; i < n; ++i)                                           \
      d[i] = a[i] ^ b[i];                                                      \
  }
XOR(unsigned char, bytes)
XOR(unsigned, words)
void widen(unsigned short *restrict d, const unsigned char *a, unsigned n) {
  for (unsigned i = 0; i < n; ++i)
    d[i] = a[i];
}
unsigned fold(const unsigned short *a, const unsigned short *b, unsigned n) {
  unsigned s = 0;
  for (unsigned i = 0; i < n; ++i)
    s += (unsigned)a[i] * b[i];
  return s;
}
