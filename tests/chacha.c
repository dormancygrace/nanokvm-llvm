// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
typedef unsigned int word;
typedef void transform(const word *, const word *, word *, unsigned long);
extern transform scalar, four, mixed;
static word state[16] = {0x61707865, 0x3320646e, 0x79622d32, 0x6b206574};
static word in[16*130], expected[16*130], actual[16*130+2];
static word random_word(void) {
  static word s = 0x77312;
  s ^= s << 13;
  s ^= s >> 17;
  s ^= s << 5;
  return s;
}
int main(void) {
  transform *cases[] = {four, mixed};
  for (unsigned n = 0; n <= 130; ++n) {
    for (unsigned i = 4; i < 16; ++i) state[i] = random_word();
    if (n % 2) state[12] = 0xfffffffd;
    for (unsigned i = 0; i < 16*n; ++i) in[i] = random_word();
    scalar(state, in, expected, n);
    for (unsigned j = 0; j < 2; ++j) {
      for (unsigned i = 0; i < 16*n+2; ++i) actual[i] = 0xdbdbdbdb;
      cases[j](state, in, actual+1, n);
      if (actual[0] != 0xdbdbdbdb || actual[16*n+1] != 0xdbdbdbdb) return 1;
      for (unsigned i = 0; i < 16*n; ++i)
        if (actual[i+1] != expected[i]) return 2+j;
    }
  }
  return 0;
}
