// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __CLANG_RISCV_THEAD_H
#error "Include <riscv_thead.h> instead"
#endif

#if defined(__riscv_zfh)
// Scalar half instructions use the current FRM and accrue FFLAGS. Volatile
// keeps exceptions observable even when the caller discards a result.
#define __TH_HALF_UNARY(fn, mnemonic, out, dst, in, src)                       \
  __TH_INLINE out __riscv_th_##fn(in __x) {                                    \
    out __v;                                                                   \
    __asm__ volatile(mnemonic " %0, %1" : "=" dst(__v) : src(__x));            \
    return __v;                                                                \
  }
__TH_HALF_UNARY(fsqrt_h, "fsqrt.h", _Float16, "f", _Float16, "f")
__TH_HALF_UNARY(fclass_h, "fclass.h", uint64_t, "r", _Float16, "f")
__TH_HALF_UNARY(fmv_h_x, "fmv.h.x", _Float16, "f", uint64_t, "r")
__TH_HALF_UNARY(fmv_x_h, "fmv.x.h", int64_t, "r", _Float16, "f")
__TH_HALF_UNARY(fcvt_h_w, "fcvt.h.w", _Float16, "f", int32_t, "r")
__TH_HALF_UNARY(fcvt_h_wu, "fcvt.h.wu", _Float16, "f", uint32_t, "r")
__TH_HALF_UNARY(fcvt_h_l, "fcvt.h.l", _Float16, "f", int64_t, "r")
__TH_HALF_UNARY(fcvt_h_lu, "fcvt.h.lu", _Float16, "f", uint64_t, "r")
__TH_HALF_UNARY(fcvt_w_h, "fcvt.w.h", int32_t, "r", _Float16, "f")
__TH_HALF_UNARY(fcvt_wu_h, "fcvt.wu.h", uint32_t, "r", _Float16, "f")
__TH_HALF_UNARY(fcvt_l_h, "fcvt.l.h", int64_t, "r", _Float16, "f")
__TH_HALF_UNARY(fcvt_lu_h, "fcvt.lu.h", uint64_t, "r", _Float16, "f")
__TH_HALF_UNARY(fcvt_h_s, "fcvt.h.s", _Float16, "f", float, "f")
__TH_HALF_UNARY(fcvt_s_h, "fcvt.s.h", float, "f", _Float16, "f")
#if defined(__riscv_d)
__TH_HALF_UNARY(fcvt_h_d, "fcvt.h.d", _Float16, "f", double, "f")
__TH_HALF_UNARY(fcvt_d_h, "fcvt.d.h", double, "f", _Float16, "f")
#endif
#undef __TH_HALF_UNARY

#define __TH_HALF_BINARY(op, out, dst)                                         \
  __TH_INLINE out __riscv_th_##op##_h(_Float16 __a, _Float16 __b) {            \
    out __v;                                                                   \
    __asm__ volatile(#op ".h %0, %1, %2" : "=" dst(__v) : "f"(__a), "f"(__b)); \
    return __v;                                                                \
  }
__TH_HALF_BINARY(fadd, _Float16, "f")
__TH_HALF_BINARY(fsub, _Float16, "f")
__TH_HALF_BINARY(fmul, _Float16, "f")
__TH_HALF_BINARY(fdiv, _Float16, "f")
__TH_HALF_BINARY(fmin, _Float16, "f")
__TH_HALF_BINARY(fmax, _Float16, "f")
__TH_HALF_BINARY(fsgnj, _Float16, "f")
__TH_HALF_BINARY(fsgnjn, _Float16, "f")
__TH_HALF_BINARY(fsgnjx, _Float16, "f")
__TH_HALF_BINARY(feq, int, "r")
__TH_HALF_BINARY(flt, int, "r")
__TH_HALF_BINARY(fle, int, "r")
#undef __TH_HALF_BINARY

#define __TH_HALF_FUSED(op)                                                    \
  __TH_INLINE _Float16 __riscv_th_##op##_h(_Float16 __a, _Float16 __b,         \
                                           _Float16 __c) {                     \
    _Float16 __v;                                                              \
    __asm__ volatile(#op ".h %0, %1, %2, %3"                                   \
                     : "=f"(__v)                                               \
                     : "f"(__a), "f"(__b), "f"(__c));                          \
    return __v;                                                                \
  }
__TH_HALF_FUSED(fmadd)
__TH_HALF_FUSED(fmsub)
__TH_HALF_FUSED(fnmadd)
__TH_HALF_FUSED(fnmsub)
#undef __TH_HALF_FUSED
__TH_INLINE _Float16 __riscv_th_flh(const volatile _Float16 *__p) {
  _Float16 __v;
  __asm__ volatile("flh %0, 0(%1)" : "=f"(__v) : "r"(__p) : "memory");
  return __v;
}
__TH_INLINE void __riscv_th_fsh(_Float16 __v, volatile _Float16 *__p) {
  __asm__ volatile("fsh %0, 0(%1)" ::"f"(__v), "r"(__p) : "memory");
}
#endif
