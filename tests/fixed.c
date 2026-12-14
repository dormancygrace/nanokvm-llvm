// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
typedef void operation(void *, void *, void *);
extern operation fixed0, fixed1, fixed2, fixed3, fixed4, fixed5, fixed6, fixed7;
static operation *const ops[] = {fixed0, fixed1, fixed2, fixed3,
                                 fixed4, fixed5, fixed6, fixed7};
extern operation fixed8, fixed9, fixed10, fixed11;
// MIN * MIN saturates. +/- 0.5 and -1.5 round toward positive infinity.
#define PRODUCT(fn, T, min, half)                                              \
  do {                                                                         \
    T x[32 / sizeof(T)] = {min, 1, -1, -3},                                    \
             y[32 / sizeof(T)] = {min, half, half, half};                      \
    T z[32 / sizeof(T)];                                                       \
    fn(x, y, z);                                                               \
    if (z[0] != -(min + 1) || z[1] != 1 || z[2] != 0 || z[3] != -1)            \
      return 11;                                                               \
  } while (0)
static int wide(void) {
  short src[32];
  signed char dst[32];
  for (int i = 0; i < 32; ++i)
    src[i] = 72 * (i - 16) + 4;
  fixed8(src, src, dst);
  for (int i = 0; i < 32; ++i) {
    int v = 9 * (i - 16) + 1;
    if (dst[i] != (v < -128 ? -128 : v > 127 ? 127 : v))
      return 10;
  }
  PRODUCT(fixed9, short, (-32768), 1 << 14);
  PRODUCT(fixed10, int, (-2147483647 - 1), 1 << 30);
  PRODUCT(fixed11, long, (-9223372036854775807L - 1), 1L << 62);
  return 0;
}
static unsigned short w[16];
static signed char a[16], b[16];
static unsigned char out[16];

int main(void) {
  unsigned long orig_rm, orig_sat;
  asm volatile("csrr %0, 10\ncsrr %1, 9" : "=r"(orig_rm), "=r"(orig_sat));
  int err = wide();
  for (int op = 0; op < 8 && !err; ++op) {
    for (int base = 0; base < 65536; base += 16) {
      for (int i = 0; i < 16; ++i) {
        w[i] = base + i;
        a[i] = w[i];
        b[i] = op < 6 ? i : w[i] >> 8;
      }
      unsigned long rm = (base >> 4) & 3, sat = (base >> 6) & 1, x, y;
      asm volatile("csrw 10, %0\ncsrw 9, %1" ::"r"(rm), "r"(sat) : "memory");
      ops[op](op < 6 ? (void *)w : (void *)a, b, out);
      asm volatile("csrr %0, 10\ncsrr %1, 9" : "=r"(x), "=r"(y)::"memory");
      if (x != rm || y != sat) {
        err = 16 + op;
        break;
      }
      for (int i = 0; i < 16; ++i) {
        int u = op >= 3 && op < 6;
        int v = op < 6 ? (u ? (int)w[i] : (short)w[i])
                       : a[i] * (op == 6 ? b[i] : -128);
        int shift = op >= 6 ? 7 : op % 3 == 2 ? i : 3;
        if (shift)
          v = (v + (1 << (shift - 1))) >> shift;
        if (v < (u ? 0 : -128))
          v = u ? 0 : -128;
        if (v > (u ? 255 : 127))
          v = u ? 255 : 127;
        if (out[i] != (unsigned char)v) {
          err = 1 + op;
          break;
        }
      }
      if (err)
        break;
    }
  }
  asm volatile("csrw 10, %0\ncsrw 9, %1" ::"r"(orig_rm), "r"(orig_sat)
               : "memory");
  return err;
}
