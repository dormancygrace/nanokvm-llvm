// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
typedef unsigned long U;
#define ONES 0x0101010101010101UL
#define HIGH (ONES << 7)
#define BORROW(x) (((x) - ONES) & ~(x) & HIGH)
#ifdef ORACLE
extern U any_zero(U), no_zero(U), exact(U), per_byte(U), raw(U), different(U, U);
extern U has32(unsigned), seven(U);
extern U find_zero(const U *);
int main(void) {
  const U words[] = {~0UL, ONES, 0x100UL, 0UL};
  if (find_zero(words) != 2 || find_zero(words + 3) ||
      exact(0) != ~0UL || per_byte(~0UL) || per_byte(0) != ~0UL ||
      exact(0x00ff00ff00ff00ffUL) != 0xff00ff00ff00ff00UL)
    return 1;
  // Exhaust each adjacent pair, including 00 01 borrow chains.
  for (unsigned i = 0; i < 65536; ++i)
    for (unsigned j = 0; j <= 48; j += 8) {
      U x = (ONES & ~(65535UL << j)) | ((U)i << j);
      U want = (!(i & 255) ? 255UL : 0) | (!(i >> 8) ? 65280UL : 0);
      if (has32((unsigned)x) != !!(unsigned)(want << j) ||
          seven(x) != ((want << j) & 0x00ffffffffffffffUL) ||
          any_zero(x) != !!want || no_zero(x) != !want ||
          exact(x) != (want << j) || per_byte(x) != (want << j) ||
          raw(x) != BORROW(x) ||
          different(x, ~x) != (((x | (ONES - 1 - ~x)) & HIGH) == HIGH))
        return 1;
    }
  return 0;
}
#else
U find_zero(const U *a) {
  const U *p = a;
  while (!BORROW(*p))
    ++p;
  return p - a;
}
U any_zero(U x) { return BORROW(x) != 0; }
U no_zero(U x) { return BORROW(x) == 0; }
U has32(unsigned x) {
  return ((x - 0x01010101u) & ~x & 0x80808080u) != 0;
}
U raw(U x) { return BORROW(x); }
U different(U x, U y) { return ((x | (ONES - 1 - y)) & HIGH) == HIGH; }
U exact(U x) {
  U lo = ~HIGH;
  return (~(((x & lo) + lo) | x | lo) >> 7) * 255;
}
static inline U bytes(U x, unsigned end) {
  U r = 0;
#pragma clang loop unroll(full)
  for (unsigned i = 0; i < end; i += 8)
    if (!((x >> i) & 255))
      r |= 255UL << i;
  return r;
}
U per_byte(U x) { return bytes(x, 64); }
U seven(U x) { return bytes(x, 56); }
#endif
