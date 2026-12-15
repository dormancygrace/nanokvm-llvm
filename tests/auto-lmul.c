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
typedef unsigned char B;
typedef unsigned short H;
typedef unsigned U;

U dot8(const B *a, const B *b, U n) {
  U s = 0;
  for (U i = 0; i < n; ++i)
    s += a[i] * b[i];
  return s;
}

U pressure(const H *a, const H *b, U n) {
  U s = 0;
  for (U i = 0; i < n; ++i)
    s += (a[i] + b[i]) >> 3;
  return s;
}

U two(B *restrict d, const B *a, const B *b, const U *c, U n, U m) {
  for (U i = 0; i < n; ++i)
    d[i] = a[i] ^ b[i];
  U s = 0;
  for (U i = 0; i < m; ++i)
    s += c[i];
  return s;
}

U sad(const B *a, const B *b, U n) {
  U s = 0;
  for (U i = 0; i < n; ++i)
    s += __builtin_abs((int)a[i] - b[i]);
  return s;
}

void wrap8(U *restrict out, const B *a, const B *b, U n) {
  for (U i = 0; i < n; ++i)
    out[i] = (B)(a[i] + b[i]);
}
void imm8(U *restrict out, const B *a, U n) {
  for (U i = 0; i < n; ++i)
    out[i] = (B)(a[i] + 7);
}
void signed16(U *restrict out, const H *a, const H *b, U n) {
  for (U i = 0; i < n; ++i)
    out[i] = (short)((U)a[i] * b[i]);
}
void diff8(U *restrict out, const B *a, const B *b, U n) {
  for (U i = 0; i < n; ++i)
    out[i] = __builtin_abs((int)a[i] - b[i]);
}

U selected(const B *a, const B *b, U n) {
  U seed = 0;
  for (U i = 0; i < n; ++i)
    seed += a[i] > b[i] ? a[i] - b[i] : b[i] - a[i];
  return seed;
}

U swapped(const B *a, const B *b, U n) {
  U s = 0;
  for (U i = 0; i < n; ++i)
    s += a[i] > b[i] ? b[i] - a[i] : a[i] - b[i];
  return s;
}

U seeded(const B *a, const B *b, U n, U seed) {
  for (U i = 0; i < n; ++i)
    seed += __builtin_abs((int)a[i] - b[i]);
  return seed;
}

void offset(B *restrict d, const B *a, const B *b, U n) {
  d += 8;
  for (U i = 0; i < n; ++i)
    d[i] = a[i] ^ b[i];
}

void swap32(U *restrict d, const U *a, U n) {
  for (U i = 0; i < n; ++i)
    d[i] = __builtin_bswap32(a[i]);
}

void hinted(U *restrict d, const B *a, const B *b, U n) {
#pragma clang loop vectorize(enable)
  for (U i = 0; i < n; ++i)
    d[i] = (B)(a[i] + 7);
}

void both(U *restrict d, const B *a, const B *b, U n, U m) {
  for (U i = 0; i < n; ++i)
    d[i] = (B)(a[i] + 7);
  for (U i = 0; i < m; ++i)
    d[i] ^= b[i];
}

void load8(U *restrict d, const B *a, U n) {
  for (U i = 0; i < n; ++i)
    d[i] = a[i];
}

U sad_energy(const B *a, const B *b, U n) {
  U sad = 0, energy = 0;
  for (U i = 0; i < n; ++i) {
    sad += __builtin_abs((int)a[i] - b[i]);
    energy += a[i] * a[i];
  }
  return sad ^ energy;
}

// Legal vector IR, but the wrapped tree requires element alignment.
typedef H UnalignedH __attribute__((aligned(1)));
typedef U UnalignedU __attribute__((aligned(1)));
#define PACKED(name, D, X, Y)                                                  \
  void name(D *restrict d, const X *a, const Y *b, U n) {                      \
    for (U i = 0; i < n; ++i)                                                  \
      d[i] = (H)(a[i] + b[i]);                                                \
  }
PACKED(packed_a, U, UnalignedH, H)
PACKED(packed_b, U, H, UnalignedH)
PACKED(packed_out, UnalignedU, H, H)

typedef unsigned long L;
L sad64(const B *a, const B *b, U n) {
  L s = 0;
  for (U i = 0; i < n; ++i)
    s += __builtin_abs((int)a[i] - b[i]);
  return s;
}

L selected64(const B *a, const B *b, U n) {
  L s = 0;
  for (U i = 0; i < n; ++i)
    s += a[i] > b[i] ? a[i] - b[i] : b[i] - a[i];
  return s;
}

L seeded64(const B *a, const B *b, U n, L seed) {
  for (U i = 0; i < n; ++i)
    seed += __builtin_abs((int)a[i] - b[i]);
  return seed;
}

L sad_energy64(const B *a, const B *b, U n) {
  L sad = 0, energy = 0;
  for (U i = 0; i < n; ++i) {
    sad += __builtin_abs((int)a[i] - b[i]);
    energy += a[i] * a[i];
  }
  return sad ^ energy;
}

L sad_energy_rhs(const B *a, const B *b, U n) {
  L sad = 0, energy = 0;
  for (U i = 0; i < n; ++i) {
    sad += __builtin_abs((int)a[i] - b[i]);
    energy += b[i] * b[i];
  }
  return sad ^ energy;
}

U energy32(const B *x, U n) {
  U sum = 0;
  for (U i = 0; i < n; ++i)
    sum += x[i] * x[i];
  return sum;
}

L energy64(const B *x, U n) {
  L sum = 0;
  for (U i = 0; i < n; ++i)
    sum += x[i] * x[i];
  return sum;
}

U sad_foreign(const B *a, const B *b, const B *c, U n) {
  U sum = 0, energy = 0;
  for (U i = 0; i < n; ++i) {
    sum += __builtin_abs((int)a[i] - b[i]);
    energy += c[i] * c[i];
  }
  return sum ^ energy;
}

U sad_three(const B *a, const B *b, U n) {
  U sum = 0, energy = 0, total = 0;
  for (U i = 0; i < n; ++i) {
    sum += __builtin_abs((int)a[i] - b[i]);
    energy += a[i] * a[i];
    total += b[i];
  }
  return sum ^ energy ^ total;
}
