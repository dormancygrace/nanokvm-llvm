// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
typedef unsigned char B;
typedef unsigned U;
typedef unsigned long L;
L sad64(const B *, const B *, U);
L selected64(const B *, const B *, U);
L seeded64(const B *, const B *, U, L);
U sad_energy(const B *, const B *, U);
L sad_energy64(const B *, const B *, U);
L sad_energy_rhs(const B *, const B *, U);
U energy32(const B *, U);
L energy64(const B *, U);
U dot8(const B *, const B *, U);
U sad(const B *, const B *, U);
U selected(const B *, const B *, U);
U seeded(const B *, const B *, U, U);
U swapped(const B *, const B *, U);

typedef unsigned short H;
void wrap8(U *, const B *, const B *, U);
void signed16(U *, const H *, const H *, U);

int main(void) {
  H x[65], y[65];
  U d[65];
  B a[65], b[65];
  U sum = 0, energy = 0, rhs = 0, dot = 0, seed = ~100u;
  for (U n = 0; n <= 65; ++n) {
    if (n) {
      U i = n - 1;
      a[i] = i % 3 ? 255 : 0;
      b[i] = i % 3 ? (i == 1 ? 0 : i * 17) : 255;
      x[i] = 65535 - 791 * i;
      y[i] = 65535 - 413 * i;
      int diff = (int)a[i] - b[i];
      energy += a[i] * a[i];
      rhs += b[i] * b[i];
      dot += a[i] * b[i];
      sum += diff < 0 ? -diff : diff;
    }
    wrap8(d, a, b, n);
    for (U i = 0; i < n; ++i)
      if (d[i] != (B)(a[i] + b[i]))
        return 2;
    signed16(d, x, y, n);
    for (U i = 0; i < n; ++i)
      if (d[i] != (U)(short)((U)x[i] * y[i]))
        return 3;
    L high = 0x12345678fffffff0UL;
    if (sad64(a, b, n) != sum || selected64(a, b, n) != sum ||
        seeded64(a, b, n, high) != high + sum)
      return 4;
    if (sad_energy(a, b, n) != (sum ^ energy) ||
        sad_energy64(a, b, n) != (sum ^ energy) ||
        sad_energy_rhs(a, b, n) != (sum ^ rhs) ||
        energy32(b, n) != rhs || energy64(b, n) != rhs)
      return 6;
    if (dot8(a, b, n) != dot ||
        sad(a, b, n) != sum || selected(a, b, n) != sum ||
        seeded(a, b, n, seed) != seed + sum ||
        swapped(a, b, n) != 0u - sum)
      return 1;
  }
  // The reduced sum crosses 2^32 even though each lane still fits in i32.
  enum { N = 0x01010110 };
  static B zeros[N], ones[N];
  for (U i = 0; i < N; ++i)
    ones[i] = 255;
  // A two-byte tail carries the full-group result across 2^32.
  if (selected64(ones, zeros, 0x01010102) != 0x1000000feUL ||
      sad64(ones, zeros, N - 1) != 255UL * (N - 1))
    return 7;
  // The byte squares cross 2^32 before the SAD accumulator does.
  const U count = 66055;
  const L squares = 65025UL * count;
  if (energy32(ones, count) != (U)squares || energy64(ones, count) != squares ||
      sad_energy64(ones, zeros, count) != (squares ^ (255UL * count)) ||
      sad_energy_rhs(zeros, ones, count) != (squares ^ (255UL * count)))
    return 8;
  if (sad64(ones, zeros, N) != 255UL * N)
    return 5;
  return 0;
}
