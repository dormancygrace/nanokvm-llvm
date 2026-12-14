// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Freestanding test helpers for the finite, normal-or-zero inputs used by
// half.c. The host cross libgcc may itself require RVV 1.0 and Zfh.
// Trap if a future test exceeds this range. Not a general-purpose runtime.
typedef union {
  _Float16 h;
  unsigned short u;
} HBits;
typedef union {
  float f;
  unsigned u;
} FBits;
float __extendhfsf2(_Float16 h) {
  unsigned v = (HBits){.h = h}.u;
  unsigned sign = (v & 0x8000u) << 16;
  v &= 0x7fff;
  if (v && (v < 1024 || v >= 0x7c00))
    __builtin_trap();
  return (FBits){.u = sign | (v ? (v << 13) + (112u << 23) : 0)}.f;
}
_Float16 __truncsfhf2(float f) {
  unsigned v = (FBits){.f = f}.u;
  unsigned sign = (v >> 16) & 0x8000;
  v &= 0x7fffffff;
  if (v && (v < (113u << 23) || v >= (143u << 23)))
    __builtin_trap();
  unsigned n = v ? (v - (112u << 23) + 4095 + ((v >> 13) & 1)) >> 13 : 0;
  if (n >= 0x7c00)
    __builtin_trap();
  return (HBits){.u = sign | n}.h;
}
