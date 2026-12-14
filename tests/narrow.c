// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
typedef unsigned U;
typedef unsigned short H;
#ifdef ORACLE
extern void pack(H *, const U *, const H *, U, U);
extern void dyn(H *, const int *, const H *, U, U);
extern void lanes(H *, const U *, const H *, U, U);
int main(void) {
  U a[131]; H b[131], d[131];
  for (U i = 0; i < 131; i++) {
    a[i] = 0x9e3779b9u * i;
    b[i] = (i * 13) & 31;
  }
  for (U n = 0; n < 131; n++) {
    pack(d, a, b, 0, n);
    for (U i = 0; i < n; i++)
      if (d[i] != (H)((a[i] >> 13) + b[i])) return 1;
    dyn(d, (const int *)a, b, n & 31, n);
    for (U i = 0; i < n; i++)
      if (d[i] != (H)(((int)a[i] >> (n & 31)) ^ b[i])) return 2;
    lanes(d, a, b, 0, n);
    for (U i = 0; i < n; i++)
      if (d[i] != (H)((a[i] >> b[i]) + b[i])) return 3;
  }
  return 0;
}
#else
void pack(H *restrict d, const U *a, const H *b, U k, U n) {
  for (U i = 0; i < n; i++) d[i] = (H)(a[i] >> 13) + b[i];
}
void dyn(H *restrict d, const int *a, const H *b, U k, U n) {
  for (U i = 0; i < n; i++) d[i] = (H)(a[i] >> k) ^ b[i];
}
void lanes(H *restrict d, const U *a, const H *b, U k, U n) {
  for (U i = 0; i < n; i++) d[i] = (H)(a[i] >> b[i]) + b[i];
}
#endif
