// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// 256 blocks cover every pair of signed bytes and every 16-bit bit pattern.
typedef signed char S;
typedef unsigned char U;
typedef unsigned short W;
typedef unsigned N;
#define SAT(x) ((x) < -128 ? -128 : (x) > 127 ? 127 : (x))
#define USAT(x) ((x) > 255 ? 255 : (x))
#ifdef TWO_LOOPS
void twice(S *restrict d, const short *a, S *restrict e, const short *b, N n) {
  for (N i = 0; i < n; ++i) d[i] = SAT((a[i] + 4) >> 3);
  for (N i = 0; i < n; ++i) e[i] = SAT((b[i] + 4) >> 3);
}
#else
#ifdef ORACLE
#define CHECK(name, T, V, expr)                                                \
  extern void name(T *, const V *, const S *, S, N);                           \
  static int check_##name(void) {                                              \
    V a[257];                                                                  \
    S b[257];                                                                  \
    T d[257];                                                                  \
    for (N j = 0; j < 256; ++j) {                                              \
      S k = j;                                                                 \
      N n = j + 1;                                                             \
      for (N i = 0; i < 257; ++i) {                                            \
        a[i] = (j << 8) | (i & 255);                                           \
        b[i] = j ^ i;                                                          \
        d[i] = 42;                                                             \
      }                                                                        \
      for (N rep = 0; rep < 2; ++rep, n = 256) {                               \
        unsigned long rm = j & 3, sat = (j >> 2) & 1, p, q;                    \
        asm volatile("csrw 10,%0\ncsrw 9,%1" ::"r"(rm), "r"(sat) : "memory");  \
        name(d, a, b, k, n);                                                   \
        asm volatile("csrr %0,10\ncsrr %1,9" : "=r"(p), "=r"(q)::"memory");    \
        if (p != rm || q != sat)                                               \
          return 1;                                                            \
        for (N i = 0; i < 257; i++) {                                          \
          int x = a[i], y = b[i];                                              \
          if (d[i] != (i < n ? (T)(expr) : 42))                                \
            return 1;                                                          \
        }                                                                      \
      }                                                                        \
    }                                                                          \
    return 0;                                                                  \
  }
#else
#define CHECK(name, T, V, expr)                                                \
  void name(T *restrict d, const V *a, const S *b, S k, N n) {                 \
    for (N i = 0; i < n; i++) {                                                \
      int x = a[i], y = b[i];                                                  \
      d[i] = (expr);                                                           \
    }                                                                          \
  }
#endif
CHECK(qmul, S, S, SAT((x * y + 64) >> 7))
CHECK(qscale, S, S, SAT((x * k + 64) >> 7))
CHECK(clip, S, short, SAT((x + 4) >> 3))
CHECK(clipu, U, W, USAT((x + 4) >> 3))
#define ROUND(x, base) (((x) + (1 << ((base) & 7))) >> (((base) & 7) + 1))
CHECK(svx, S, short, SAT(ROUND(x, k)))
CHECK(uvx, U, W, USAT(ROUND((unsigned)x, k)))
CHECK(svv, S, short, SAT(ROUND(x, y)))
CHECK(uvv, U, W, USAT(ROUND((unsigned)x, y)))
CHECK(offbyone, S, short, SAT((x + (1 << (y & 7))) >> ((y & 7) + 2)))
CHECK(high, S, short, SAT((x + 128) >> 8))
CHECK(plain, S, short, SAT(x))
CHECK(add, S, S, SAT(x + y))
CHECK(sub, S, S, SAT(x - y))
static inline S saturate(int value) { return SAT(value); }
CHECK(pair, S, S, saturate(saturate(x + y) - y))
CHECK(bias, S, short, SAT((x + 3) >> 3))
CHECK(wrap, U, W, USAT((W)(x + 4) >> 3))
CHECK(bound, S, S, ((x * y + 64) >> 7) > 126 ? 126 : ((x * y + 64) >> 7))
#ifdef ORACLE
int main(void) {
  asm volatile(".word 0x00007057" ::: "memory");
  return check_pair() || check_svx() || check_uvx() || check_svv() || check_uvv() ||
         check_offbyone() || check_qmul() || check_qscale() || check_clip() ||
         check_clipu() || check_high() || check_plain() || check_add() ||
         check_sub() || check_bias() || check_wrap() || check_bound();
}
#endif
#endif
