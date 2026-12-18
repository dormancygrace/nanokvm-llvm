// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Rotates and funnel shifts of fixed vectors (llvm.fshl and llvm.fshr).
typedef unsigned char B __attribute__((vector_size(16)));
typedef unsigned short H __attribute__((vector_size(16)));
typedef unsigned U __attribute__((vector_size(16)));
typedef unsigned long L __attribute__((vector_size(16)));
#define ROL(x, s, w) (((x) << (s)) | ((x) >> ((-(s)) & ((w) - 1))))
#ifndef ORACLE
void rol32(U *d, const U *a) { *d = (*a << 5) | (*a >> 27); }
void ror64(L *d, const L *a) { *d = (*a >> 13) | (*a << 51); }
void rol16(H *d, const H *a, const H *s) { *d = ROL(*a, *s & 15, 16); }
void funnel8(B *d, const B *a, const B *b) { *d = (*a << 3) | (*b >> 5); }
void funnel32(U *d, const U *a, const U *b, const U *s) {
  U k = *s & 31;
  *d = (*b >> k) | ((*a << 1) << (31 - k));
}
// One SHA-1 round on four lanes: a rotate by 5 and one by 30.
void sha1(U *s, const U *w) {
  U a = s[0], b = s[1], c = s[2], d = s[3], e = s[4];
  U n = e + ((a << 5) | (a >> 27)) + (d ^ (b & (c ^ d))) + w[0] + 0x5a827999u;
  s[0] = n; s[1] = a; s[2] = (b << 30) | (b >> 2); s[3] = c; s[4] = d;
}
#else
void rol32(U *, const U *);
void ror64(L *, const L *);
void rol16(H *, const H *, const H *);
void funnel8(B *, const B *, const B *);
void funnel32(U *, const U *, const U *, const U *);
void sha1(U *, const U *);
static unsigned long seed = 0x9e3779b97f4a7c15UL;
static unsigned long next(void) {
  seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17;
  return seed;
}
static unsigned long rol(unsigned long x, unsigned s, unsigned w) {
  unsigned long m = w == 64 ? ~0UL : (1UL << w) - 1;
  s &= w - 1;
  return s ? ((x << s) | (x >> (w - s))) & m : x & m;
}
int main(void) {
  for (int t = 0; t < 2000; t++) {
    union { B b[2]; H h[2]; U u[6]; L l[2]; unsigned char c[96]; } x, y, z, k;
    for (int i = 0; i < 96; i++) {
      x.c[i] = next(); y.c[i] = next(); z.c[i] = next();
    }
    k = z;
    rol32(&y.u[0], &x.u[0]);
    for (int i = 0; i < 4; i++)
      if (y.u[0][i] != rol(x.u[0][i], 5, 32)) return 1;
    ror64(&y.l[0], &x.l[0]);
    for (int i = 0; i < 2; i++)
      if (y.l[0][i] != rol(x.l[0][i], 51, 64)) return 2;
    rol16(&y.h[0], &x.h[0], &k.h[0]);
    for (int i = 0; i < 8; i++)
      if (y.h[0][i] != rol(x.h[0][i], k.h[0][i], 16)) return 3;
    funnel8(&z.b[0], &x.b[0], &x.b[1]);
    for (int i = 0; i < 16; i++)
      if (z.b[0][i] != (unsigned char)(x.b[0][i] << 3 | x.b[1][i] >> 5)) return 4;
    funnel32(&z.u[0], &x.u[0], &x.u[1], &k.u[1]);
    for (int i = 0; i < 4; i++) {
      unsigned s = k.u[1][i] & 31, a = x.u[0][i], b = x.u[1][i];
      if (z.u[0][i] != (s ? (b >> s | a << (32 - s)) : b)) return 5;
    }
    U st[5], w[1];
    for (int j = 0; j < 5; j++) st[j] = x.u[j];
    w[0] = y.u[5];
    sha1(st, w);
    for (int i = 0; i < 4; i++) {
      unsigned a = x.u[0][i], b = x.u[1][i], c = x.u[2][i], d = x.u[3][i], e = x.u[4][i];
      unsigned n = e + rol(a, 5, 32) + (d ^ (b & (c ^ d))) + y.u[5][i] + 0x5a827999u;
      if (st[0][i] != n || st[1][i] != a || st[2][i] != rol(b, 30, 32) ||
          st[3][i] != c || st[4][i] != d) return 6;
    }
  }
  return 0;
}
#endif
