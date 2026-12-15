// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
typedef unsigned short U16;
typedef unsigned U;
typedef _Float16 H;
#define CASTS(M)                                                               \
  M(widen, float, H, a[i])                                                     \
  M(narrow, H, float, a[i])                                                    \
  M(from_s, H, short, a[i])                                                    \
  M(from_u, H, U16, a[i])                                                      \
  M(to_s, short, H, a[i])                                                      \
  M(to_u, U16, H, a[i])                                                        \
  M(neg, H, H, -a[i])                                                          \
  M(mag, H, H, __builtin_fabsf16(a[i]))                                        \
  M(sign, H, H, __builtin_copysignf16(a[i], b[i]))
#ifndef ORACLE
#define LOOP(name, D, A, expr)                                                 \
  void name(D *restrict d, const A *a, const H *b, U n) {                      \
    for (unsigned long i = 0; i < n; ++i)                                      \
      d[i] = (D)(expr);                                                        \
  }
CASTS(LOOP)
LOOP(reverse, H, short, a[n - 1 - i])
LOOP(strided, H, short, a[2UL * i])
LOOP(reverse_neg, H, H, -a[n - 1 - i])
void reverse32(H *restrict d, const short *a, U n) {
  for (U i = 0; i < n; ++i)
    d[i] = (H)a[n - 1 - i];
}
#else
#define PROTO(name, D, A, expr) extern void name(D *, const A *, const H *, U);
CASTS(PROTO)
enum { N = 65536 };
typedef union {
  U16 u[N];
  short s[N];
  H h[N];
} Half;
static Half a, b, d;
static union {
  U u[N];
  float f[N];
} wide;
// Inputs are whole groups even at m4. The scalar arithmetic helpers
// intentionally trap on non-finite and subnormal operands.
static U16 as_half(int x) {
  if (!x)
    return 0;
  U sign = x < 0 ? 0x8000 : 0, v = x < 0 ? -x : x, exp = 0;
  while ((v >> exp) > 1)
    ++exp;
  U bits = v << 10, u = bits >> exp;
  U rem = bits - (u << exp), step = 1u << exp;
  u += 2 * rem > step || (2 * rem == step && (u & 1));
  return sign | (((exp + 14) << 10) + u);
}
int main(void) {
  for (U i = 0; i < N; ++i) {
    a.u[i] = i;
    b.u[i] = i * 7517u;
  }
  neg(d.h, a.h, b.h, N);
  for (U i = 0; i < N; ++i)
    if (d.u[i] != (i ^ 32768))
      return 1;
  mag(d.h, a.h, b.h, N);
  for (U i = 0; i < N; ++i)
    if (d.u[i] != (i & 32767))
      return 2;
  sign(d.h, a.h, b.h, N);
  for (U i = 0; i < N; ++i)
    if (d.u[i] != ((i & 32767) | (b.u[i] & 32768)))
      return 3;
  from_s(d.h, a.s, 0, N);
  for (U i = 0; i < N; ++i)
    if (d.u[i] != as_half(a.s[i]))
      return 4;
  from_u(d.h, a.u, 0, N);
  for (U i = 0; i < N; ++i)
    if (d.u[i] != as_half(i))
      return 5;
  widen(wide.f, a.h, 0, N);
  narrow(d.h, wide.f, 0, N);
  for (U i = 0; i < N; ++i)
    if ((i & 32767) > 0x7c00 ? (d.u[i] & 0x7e00) != 0x7e00 : d.u[i] != i)
      return 6;
  // Midpoints with even and odd lower mantissas, overflow boundary,
  // underflow, negative zero, smallest subnormal and a signaling NaN.
  static const U input[] = {0x3f801000, 0x3f803000, 0x477fefff,
                            0x477ff000, 0x33000000, 0x33000001,
                            0xb3000000, 0x33800000, 0x7f800001};
  static const U16 expected[2][8] = {
      {0x3c00, 0x3c02, 0x7bff, 0x7c00, 0, 1, 0x8000, 1}, // RNE
      {0x3c00, 0x3c01, 0x7bff, 0x7bff, 0, 0, 0x8000, 1}, // RTZ
  };
  for (U i = 0; i < 288; ++i)
    wide.u[i] = input[i % 9];
  U frm;
  for (U mode = 0; mode < 2; ++mode) {
#ifdef CHECK_TAIL
    // The last active lane is followed by a sentinel for each tail size.
    for (U n = 1; n < 16; ++n) {
      d.u[n] = 0x55aa;
      asm volatile("fsrm %0" : : "r"(mode) : "memory");
      narrow(d.h, wide.f, 0, n);
      asm volatile("frrm %0; fsrmi 0" : "=r"(frm) : : "memory");
      if (frm != mode || d.u[n] != 0x55aa)
        return 14;
      for (U i = 0; i < n; ++i)
        if (i % 9 == 8 ? (d.u[i] & 0x7e00) != 0x7e00
                       : d.u[i] != expected[mode][i % 9])
          return 15;
    }
#endif
    // Probe the dynamic rounding mode of the emitted vfncvt on full groups.
    asm volatile("fsrm %0" : : "r"(mode) : "memory");
    narrow(d.h, wide.f, 0, 288);
    asm volatile("frrm %0; fsrmi 0" : "=r"(frm) : : "memory");
    if (frm != mode)
      return 12;
    for (U i = 0; i < 288; ++i)
      if (i % 9 == 8 ? (d.u[i] & 0x7e00) != 0x7e00
                     : d.u[i] != expected[mode][i % 9])
        return mode ? 13 : 7;
  }
  for (U i = 0; i < 32; ++i)
    a.u[i] = i % 2 ? 0xbf00 : 0x3f00; // +/-1.75
  asm volatile("fsrmi 3" ::: "memory");
  to_s(d.s, a.h, 0, 32);
  asm volatile("frrm %0" : "=r"(frm)::"memory");
  if (frm != 3)
    return 8;
  for (U i = 0; i < 32; ++i)
    if (d.s[i] != (i % 2 ? -1 : 1))
      return 9;
  for (U i = 0; i < 32; ++i)
    a.u[i] = 0x3f00;
  to_u(d.u, a.h, 0, 32);
  asm volatile("frrm %0; fsrmi 0" : "=r"(frm)::"memory");
  if (frm != 3)
    return 10;
  for (U i = 0; i < 32; ++i)
    if (d.u[i] != 1)
      return 11;
#ifdef CHECK_TAIL
  // Inspect exact bits and the first inactive element for every partial VL.
  for (U n = 1; n <= 15; ++n) {
    for (U i = 0; i < n; ++i) {
      a.u[i] = i % 2 ? 0xbf00 : 0x3f00; // +/-1.75
      b.u[i] = i % 3 ? 0 : 0x8000;
    }
    wide.u[n] = 0xdeadbeef;
    widen(wide.f, a.h, 0, n);
    if (wide.u[n] != 0xdeadbeef)
      return 16;
    for (U i = 0; i < n; ++i)
      if (wide.u[i] != (i % 2 ? 0xbfe00000 : 0x3fe00000))
        return 17;
#define CHECK16(call, expected)                                                \
    do {                                                                       \
      d.u[n] = 0x55aa;                                                         \
      call;                                                                    \
      if (d.u[n] != 0x55aa)                                                    \
        return 18;                                                             \
      for (U i = 0; i < n; ++i)                                                \
        if (d.u[i] != (U16)(expected))                                         \
          return 19;                                                           \
    } while (0)
    CHECK16(neg(d.h, a.h, b.h, n), a.u[i] ^ 0x8000);
    CHECK16(mag(d.h, a.h, b.h, n), 0x3f00);
    CHECK16(sign(d.h, a.h, b.h, n), 0x3f00 | b.u[i]);
    asm volatile("fsrmi 3" ::: "memory");
    CHECK16(to_s(d.s, a.h, 0, n), i % 2 ? -1 : 1);
    asm volatile("frrm %0" : "=r"(frm) : : "memory");
    if (frm != 3)
      return 20;
    for (U i = 0; i < n; ++i)
      a.u[i] = 0x3f00;
    CHECK16(to_u(d.u, a.h, 0, n), 1);
    asm volatile("frrm %0; fsrmi 0" : "=r"(frm) : : "memory");
    if (frm != 3)
      return 21;
    for (U i = 0; i < n; ++i)
      a.u[i] = i * 4097;
    CHECK16(from_s(d.h, a.s, 0, n), as_half(a.s[i]));
    CHECK16(from_u(d.h, a.u, 0, n), as_half(a.u[i]));
#undef CHECK16
  }
#endif
  return 0;
}
#endif
