// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// RV64 XuanTie intrinsics. Each extension follows the selected -march.
#ifndef __CLANG_RISCV_THEAD_H
#define __CLANG_RISCV_THEAD_H
#if !defined(__riscv) || __riscv_xlen != 64
#error "riscv_thead.h requires RV64"
#endif
#include <stdint.h>

#define __TH_INLINE                                                            \
  static __inline__ __attribute__((__always_inline__, __nodebug__))
#define __TH_RANGE(x, lo, hi)                                                  \
  _Static_assert(__builtin_constant_p(x) && (__int128)(x) >= (lo) &&           \
                     (__int128)(x) <= (hi),                                    \
                 "T-Head immediate out of range or not constant")

#if defined(__riscv_xtheadba)
#define __riscv_th_addsl(x, y, k)                                              \
  __extension__({                                                              \
    __TH_RANGE(k, 0, 3);                                                       \
    uint64_t __th_result;                                                      \
    __asm__("th.addsl %0, %1, %2, %3"                                          \
            : "=r"(__th_result)                                                \
            : "r"((uint64_t)(x)), "r"((uint64_t)(y)), "i"(k));                 \
    __th_result;                                                               \
  })
#endif

#if defined(__riscv_xtheadbb)
#define __TH_UNARY(op, ret)                                                    \
  __TH_INLINE ret __riscv_th_##op(uint64_t __x) {                              \
    ret __out;                                                                 \
    __asm__("th." #op " %0, %1" : "=r"(__out) : "r"(__x));                     \
    return __out;                                                              \
  }
__TH_UNARY(ff0, uint64_t)
__TH_UNARY(ff1, uint64_t)
__TH_UNARY(rev, uint64_t)
__TH_UNARY(revw, int64_t)
__TH_UNARY(tstnbz, uint64_t)
#undef __TH_UNARY

#define __TH_EXTRACT(op, ret, x, hi, lo)                                       \
  __extension__({                                                              \
    __TH_RANGE(hi, 0, 63);                                                     \
    __TH_RANGE(lo, 0, hi);                                                     \
    ret __th_result;                                                           \
    __asm__("th." #op " %0, %1, %2, %3"                                        \
            : "=r"(__th_result)                                                \
            : "r"((uint64_t)(x)), "i"(hi), "i"(lo));                           \
    __th_result;                                                               \
  })
#define __riscv_th_ext(x, hi, lo) __TH_EXTRACT(ext, int64_t, x, hi, lo)
#define __riscv_th_extu(x, hi, lo) __TH_EXTRACT(extu, uint64_t, x, hi, lo)
#endif

#define __TH_SHIFT(op, ret, x, k, maxshift)                                    \
  __extension__({                                                              \
    __TH_RANGE(k, 0, maxshift);                                                \
    ret __th_result;                                                           \
    __asm__("th." #op " %0, %1, %2"                                            \
            : "=r"(__th_result)                                                \
            : "r"((uint64_t)(x)), "i"(k));                                     \
    __th_result;                                                               \
  })
#if defined(__riscv_xtheadbb)
#define __riscv_th_srri(x, k) __TH_SHIFT(srri, uint64_t, x, k, 63)
#define __riscv_th_srriw(x, k) __TH_SHIFT(srriw, int64_t, x, k, 31)
#endif
#if defined(__riscv_xtheadbs)
#define __riscv_th_tst(x, k) __TH_SHIFT(tst, uint64_t, x, k, 63)
#endif

// The first parameter is a read/write destination, including on a false
// conditional move. XTheadMac word and half operations sign-extend bit 31.
#define __TH_ACC(op, ret)                                                      \
  __TH_INLINE ret __riscv_th_##op(ret __acc, uint64_t __x, uint64_t __y) {     \
    __asm__("th." #op " %0, %1, %2" : "+r"(__acc) : "r"(__x), "r"(__y));       \
    return __acc;                                                              \
  }
#if defined(__riscv_xtheadcondmov)
__TH_ACC(mveqz, uint64_t)
__TH_ACC(mvnez, uint64_t)
#endif
#if defined(__riscv_xtheadmac)
__TH_ACC(mula, uint64_t)
__TH_ACC(muls, uint64_t)
__TH_ACC(mulaw, int64_t)
__TH_ACC(mulsw, int64_t)
__TH_ACC(mulah, int64_t)
__TH_ACC(mulsh, int64_t)
#endif
#undef __TH_ACC
#include <__riscv_thead_csr.h>
#include <__riscv_thead_half.h>
#include <__riscv_thead_memory.h>
#include <__riscv_thead_system.h>
#undef __TH_INLINE
#endif
