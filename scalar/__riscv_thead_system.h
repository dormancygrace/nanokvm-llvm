// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __CLANG_RISCV_THEAD_H
#error "Include <riscv_thead.h> instead"
#endif

#define __TH_BARRIER(name, op)                                                 \
  __TH_INLINE void __riscv_th_##name(void) {                                   \
    __asm__ volatile("th." op::: "memory");                                    \
  }

#ifdef __riscv_xtheadsync
__TH_BARRIER(sync, "sync")
__TH_BARRIER(sync_i, "sync.i")
#endif

// The ISA extension macro indicates assembler support, not permission.
// Cache management requires the appropriate execution mode and CPU policy.
#ifdef __riscv_xtheadcmo
#define __TH_CACHE(name, op)                                                   \
  __TH_INLINE void __riscv_th_##name(uintptr_t __operand) {                    \
    __asm__ volatile("th." op " %0" ::"r"(__operand) : "memory");              \
  }
__TH_BARRIER(dcache_call, "dcache.call")
__TH_BARRIER(dcache_iall, "dcache.iall")
__TH_BARRIER(dcache_ciall, "dcache.ciall")
__TH_BARRIER(icache_iall, "icache.iall")
__TH_BARRIER(icache_ialls, "icache.ialls")
__TH_CACHE(dcache_cva, "dcache.cva")
__TH_CACHE(dcache_iva, "dcache.iva")
__TH_CACHE(dcache_civa, "dcache.civa")
__TH_CACHE(dcache_cpa, "dcache.cpa")
__TH_CACHE(dcache_ipa, "dcache.ipa")
__TH_CACHE(dcache_cipa, "dcache.cipa")
__TH_CACHE(dcache_csw, "dcache.csw")
__TH_CACHE(dcache_isw, "dcache.isw")
__TH_CACHE(dcache_cisw, "dcache.cisw")
__TH_CACHE(icache_iva, "icache.iva")
__TH_CACHE(icache_ipa, "icache.ipa")
#undef __TH_CACHE
#endif
#undef __TH_BARRIER
