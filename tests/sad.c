// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
typedef unsigned char B;
typedef unsigned U;
U dot8(const B *, const B *, U);
U sad(const B *, const B *, U);
U selected(const B *, const B *, U);
U seeded(const B *, const B *, U, U);
U swapped(const B *, const B *, U);

int main(void) {
  B a[65], b[65];
  U sum = 0, dot = 0, seed = ~100u;
  for (U n = 0; n <= 65; ++n) {
    if (n) {
      U i = n - 1;
      a[i] = i % 3 ? 255 : 0;
      b[i] = i % 3 ? (i == 1 ? 0 : i * 17) : 255;
      int diff = (int)a[i] - b[i];
      dot += a[i] * b[i];
      sum += diff < 0 ? -diff : diff;
    }
    if (dot8(a, b, n) != dot ||
        sad(a, b, n) != sum || selected(a, b, n) != sum ||
        seeded(a, b, n, seed) != seed + sum ||
        swapped(a, b, n) != 0u - sum)
      return 1;
  }
  return 0;
}
