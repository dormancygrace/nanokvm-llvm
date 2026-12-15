typedef long I;
#define SCALE(name, count)                                                     \
  void name(short *restrict out, const I *restrict src, const I *restrict q) { \
    for (unsigned i = 0; i < count; ++i) {                                     \
      I v = src[i];                                                            \
      if (v < 0)                                                               \
        out[i] = -((-v + (q[i] >> 1)) / q[i]);                                 \
      else                                                                     \
        out[i] = (v + (q[i] >> 1)) / q[i];                                     \
    }                                                                          \
  }
SCALE(scale, 64)
SCALE(longer, 128)

void nonnegative(short *restrict out, const I *restrict src,
                 const I *restrict q) {
  for (unsigned i = 0; i < 64; ++i) {
    I v = src[i];
    if (v >= 0)
      out[i] = (v + (q[i] >> 1)) / q[i];
    else
      out[i] = -((-v + (q[i] >> 1)) / q[i]);
  }
}

static inline __attribute__((always_inline)) void transform(I *a, unsigned n) {
  for (unsigned i = 0; i < n; ++i) {
    I *p = a + i;
    I c = (p[0] * p[8] - p[24] * p[40]) >> 13;
    I d = (p[16] * p[48] + p[32] * p[56]) >> 11;
    I x = p[0] + p[8 * 7], y = p[8 * 1] + p[8 * 6], z = p[8 * 2] + p[8 * 5],
      w = p[8 * 3] + p[8 * 4];
    I s = p[0] - p[8 * 7], t = p[8 * 1] - p[8 * 6], u = p[8 * 2] - p[8 * 5],
      v = p[8 * 3] - p[8 * 4];
    p[0] = (x + w + c) * 33;
    p[8 * 1] = (s + v + d) * 45;
    p[8 * 2] = (y - z - c) * 65;
    p[8 * 3] = (t - u - d) * 93;
    p[8 * 4] = (y + z) * 23;
    p[8 * 5] = (t + u) * 87;
    p[8 * 6] = (x - w) * 51;
    p[8 * 7] = (s - v) * 25;
  }
}

void butterfly(I *a) { transform(a, 8); }
void other_trip_count(I *a) { transform(a, 9); }

void reciprocal(short *restrict dst, const I *restrict src,
                const I *restrict q) {
  for (unsigned i = 0; i < 64; ++i) {
    I v = src[i];
    if (v < 0)
      dst[i] = -(((unsigned long)(-v + q[i + 64]) * q[i]) >> q[i + 128]);
    else
      dst[i] = ((unsigned long)(v + q[i + 64]) * q[i]) >> q[i + 128];
  }
}
