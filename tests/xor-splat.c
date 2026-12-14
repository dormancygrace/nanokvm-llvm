// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// A splat in an even number of lanes cancels under XOR, including at n=0.
typedef unsigned v4ui __attribute__((vector_size(16)));
static const v4ui data[] = {{1,2,3,4},{11,44,55,66}};
__attribute__((noinline)) unsigned fold(const v4ui *p, unsigned long n) {
  v4ui acc = {7,7,7,7};
  for (unsigned long i=0; i<n; ++i) acc ^= p[i];
  return __builtin_reduce_xor(acc);
}
__attribute__((noinline)) unsigned sum(const v4ui *p, unsigned long n) {
  v4ui acc = {~0u, ~0u, ~0u, ~0u};
  for (unsigned long i=0; i<n; ++i) acc += p[i];
  return __builtin_reduce_add(acc);
}
int main(void) {
  return sum(data,0) != ~3u || sum(data,1) != 6 ||
         sum(data,2) != 182 || fold(data,0) != 0 || fold(data,1) != 4 ||
         fold(data,2) != (4 ^ 11 ^ 44 ^ 55 ^ 66);
}
