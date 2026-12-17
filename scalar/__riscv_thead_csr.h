// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __CLANG_RISCV_THEAD_H
#error "Include <riscv_thead.h> instead"
#endif

// These operations have compiler memory clobbers. They do not change the
// current privilege level or grant access to a protected CSR.
#if defined(__riscv_zicsr)
#define __riscv_th_csrr(csr)                                                   \
  __extension__({                                                              \
    __TH_RANGE(csr, 0, 4095);                                                  \
    uint64_t __th_old;                                                         \
    __asm__ volatile("csrr %0, %1" : "=r"(__th_old) : "i"(csr) : "memory");    \
    __th_old;                                                                  \
  })
#define __TH_CSR_REG(op, csr, x)                                               \
  __extension__({                                                              \
    __TH_RANGE(csr, 0, 4095);                                                  \
    uint64_t __th_old;                                                         \
    __asm__ volatile(#op " %0, %1, %2"                                         \
                     : "=r"(__th_old)                                          \
                     : "i"(csr), "r"((uint64_t)(x))                            \
                     : "memory");                                              \
    __th_old;                                                                  \
  })
#define __TH_CSR_IMM(op, csr, x)                                               \
  __extension__({                                                              \
    __TH_RANGE(csr, 0, 4095);                                                  \
    __TH_RANGE(x, 0, 31);                                                      \
    uint64_t __th_old;                                                         \
    __asm__ volatile(#op " %0, %1, %2"                                         \
                     : "=r"(__th_old)                                          \
                     : "i"(csr), "i"(x)                                        \
                     : "memory");                                              \
    __th_old;                                                                  \
  })
#define __riscv_th_csrrw(csr, x) __TH_CSR_REG(csrrw, csr, x)
#define __riscv_th_csrrs(csr, x) __TH_CSR_REG(csrrs, csr, x)
#define __riscv_th_csrrc(csr, x) __TH_CSR_REG(csrrc, csr, x)
#define __riscv_th_csrrwi(csr, x) __TH_CSR_IMM(csrrwi, csr, x)
#define __riscv_th_csrrsi(csr, x) __TH_CSR_IMM(csrrsi, csr, x)
#define __riscv_th_csrrci(csr, x) __TH_CSR_IMM(csrrci, csr, x)
#if defined(__riscv_zicntr)
__TH_INLINE uint64_t __riscv_th_rdcycle(void) { return __riscv_th_csrr(0xc00); }
__TH_INLINE uint64_t __riscv_th_rdtime(void) { return __riscv_th_csrr(0xc01); }
__TH_INLINE uint64_t __riscv_th_rdinstret(void) {
  return __riscv_th_csrr(0xc02);
}
#endif
#if defined(__riscv_zihpm)
#define __riscv_th_rdhpmcounter(n)                                             \
  __extension__({                                                              \
    __TH_RANGE(n, 3, 31);                                                      \
    __riscv_th_csrr(0xc00 + (n));                                              \
  })
#endif
#endif
#if defined(__riscv_zifencei)
__TH_INLINE void __riscv_th_fence_i(void) {
  __asm__ volatile("fence.i" ::: "memory");
}
#endif
