// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __CLANG_RISCV_THEAD_H
#error "Include <riscv_thead.h> instead"
#endif

// Indexed addresses use an XLEN register. The UR forms zero extend its
// low 32 bits in hardware. The shift is a literal in [0,3].
#define __TH_LOAD(op, T, rc, p, i, k)                                          \
  __extension__({                                                              \
    __TH_RANGE(k, 0, 3);                                                       \
    T __th_v;                                                                  \
    __asm__ volatile("th." #op " %0, %1, %2, %3"                               \
                     : "=" rc(__th_v)                                          \
                     : "r"((const volatile void *)(p)), "r"((uint64_t)(i)),    \
                       "i"(k)                                                  \
                     : "memory");                                              \
    __th_v;                                                                    \
  })
#define __TH_STORE(op, T, rc, v, p, i, k)                                      \
  __extension__({                                                              \
    __TH_RANGE(k, 0, 3);                                                       \
    volatile void *__th_addr = (p);                                            \
    __asm__ volatile("th." #op " %0, %1, %2, %3" ::rc((T)(v)), "r"(__th_addr), \
                     "r"((uint64_t)(i)), "i"(k)                                \
                     : "memory");                                              \
  })

#if defined(__riscv_xtheadmemidx)
// Update the caller's pointer once. IA accesses the old address, IB the new.
#define __TH_LOAD_UPDATE(op, T, pp, d, k)                                      \
  __extension__({                                                              \
    __TH_RANGE(d, -16, 15);                                                    \
    __TH_RANGE(k, 0, 3);                                                       \
    __typeof__(pp) __th_pp = (pp);                                             \
    __typeof__(*__th_pp) __th_base = *__th_pp;                                 \
    T __th_v;                                                                  \
    __asm__ volatile("th." #op " %0, (%1), %2, %3"                             \
                     : "=&r"(__th_v), "+r"(__th_base)                          \
                     : "i"(d), "i"(k)                                          \
                     : "memory");                                              \
    *__th_pp = __th_base;                                                      \
    __th_v;                                                                    \
  })
#define __TH_STORE_UPDATE(op, v, pp, d, k)                                     \
  __extension__({                                                              \
    __TH_RANGE(d, -16, 15);                                                    \
    __TH_RANGE(k, 0, 3);                                                       \
    __typeof__(pp) __th_pp = (pp);                                             \
    volatile void *__th_base = *__th_pp;                                       \
    __asm__ volatile("th." #op " %1, (%0), %2, %3"                             \
                     : "+&r"(__th_base)                                        \
                     : "r"((uint64_t)(v)), "i"(d), "i"(k)                      \
                     : "memory");                                              \
    *__th_pp = (__typeof__(*__th_pp))__th_base;                                \
    (void)0;                                                                   \
  })
#define __riscv_th_lrb(p, i, k) __TH_LOAD(lrb, int64_t, "r", p, i, k)
#define __riscv_th_srb(v, p, i, k) __TH_STORE(srb, int64_t, "r", v, p, i, k)
#define __riscv_th_lurb(p, i, k) __TH_LOAD(lurb, int64_t, "r", p, i, k)
#define __riscv_th_surb(v, p, i, k) __TH_STORE(surb, int64_t, "r", v, p, i, k)
#define __riscv_th_lbia(pp, d, k) __TH_LOAD_UPDATE(lbia, int64_t, pp, d, k)
#define __riscv_th_sbia(v, pp, d, k) __TH_STORE_UPDATE(sbia, v, pp, d, k)
#define __riscv_th_lbib(pp, d, k) __TH_LOAD_UPDATE(lbib, int64_t, pp, d, k)
#define __riscv_th_sbib(v, pp, d, k) __TH_STORE_UPDATE(sbib, v, pp, d, k)
#define __riscv_th_lrbu(p, i, k) __TH_LOAD(lrbu, uint64_t, "r", p, i, k)
#define __riscv_th_lurbu(p, i, k) __TH_LOAD(lurbu, uint64_t, "r", p, i, k)
#define __riscv_th_lbuia(pp, d, k) __TH_LOAD_UPDATE(lbuia, uint64_t, pp, d, k)
#define __riscv_th_lbuib(pp, d, k) __TH_LOAD_UPDATE(lbuib, uint64_t, pp, d, k)
#define __riscv_th_lrh(p, i, k) __TH_LOAD(lrh, int64_t, "r", p, i, k)
#define __riscv_th_srh(v, p, i, k) __TH_STORE(srh, int64_t, "r", v, p, i, k)
#define __riscv_th_lurh(p, i, k) __TH_LOAD(lurh, int64_t, "r", p, i, k)
#define __riscv_th_surh(v, p, i, k) __TH_STORE(surh, int64_t, "r", v, p, i, k)
#define __riscv_th_lhia(pp, d, k) __TH_LOAD_UPDATE(lhia, int64_t, pp, d, k)
#define __riscv_th_shia(v, pp, d, k) __TH_STORE_UPDATE(shia, v, pp, d, k)
#define __riscv_th_lhib(pp, d, k) __TH_LOAD_UPDATE(lhib, int64_t, pp, d, k)
#define __riscv_th_shib(v, pp, d, k) __TH_STORE_UPDATE(shib, v, pp, d, k)
#define __riscv_th_lrhu(p, i, k) __TH_LOAD(lrhu, uint64_t, "r", p, i, k)
#define __riscv_th_lurhu(p, i, k) __TH_LOAD(lurhu, uint64_t, "r", p, i, k)
#define __riscv_th_lhuia(pp, d, k) __TH_LOAD_UPDATE(lhuia, uint64_t, pp, d, k)
#define __riscv_th_lhuib(pp, d, k) __TH_LOAD_UPDATE(lhuib, uint64_t, pp, d, k)
#define __riscv_th_lrw(p, i, k) __TH_LOAD(lrw, int64_t, "r", p, i, k)
#define __riscv_th_srw(v, p, i, k) __TH_STORE(srw, int64_t, "r", v, p, i, k)
#define __riscv_th_lurw(p, i, k) __TH_LOAD(lurw, int64_t, "r", p, i, k)
#define __riscv_th_surw(v, p, i, k) __TH_STORE(surw, int64_t, "r", v, p, i, k)
#define __riscv_th_lwia(pp, d, k) __TH_LOAD_UPDATE(lwia, int64_t, pp, d, k)
#define __riscv_th_swia(v, pp, d, k) __TH_STORE_UPDATE(swia, v, pp, d, k)
#define __riscv_th_lwib(pp, d, k) __TH_LOAD_UPDATE(lwib, int64_t, pp, d, k)
#define __riscv_th_swib(v, pp, d, k) __TH_STORE_UPDATE(swib, v, pp, d, k)
#define __riscv_th_lrwu(p, i, k) __TH_LOAD(lrwu, uint64_t, "r", p, i, k)
#define __riscv_th_lurwu(p, i, k) __TH_LOAD(lurwu, uint64_t, "r", p, i, k)
#define __riscv_th_lwuia(pp, d, k) __TH_LOAD_UPDATE(lwuia, uint64_t, pp, d, k)
#define __riscv_th_lwuib(pp, d, k) __TH_LOAD_UPDATE(lwuib, uint64_t, pp, d, k)
#define __riscv_th_lrd(p, i, k) __TH_LOAD(lrd, int64_t, "r", p, i, k)
#define __riscv_th_srd(v, p, i, k) __TH_STORE(srd, int64_t, "r", v, p, i, k)
#define __riscv_th_lurd(p, i, k) __TH_LOAD(lurd, int64_t, "r", p, i, k)
#define __riscv_th_surd(v, p, i, k) __TH_STORE(surd, int64_t, "r", v, p, i, k)
#define __riscv_th_ldia(pp, d, k) __TH_LOAD_UPDATE(ldia, int64_t, pp, d, k)
#define __riscv_th_sdia(v, pp, d, k) __TH_STORE_UPDATE(sdia, v, pp, d, k)
#define __riscv_th_ldib(pp, d, k) __TH_LOAD_UPDATE(ldib, int64_t, pp, d, k)
#define __riscv_th_sdib(v, pp, d, k) __TH_STORE_UPDATE(sdib, v, pp, d, k)
#endif

#if defined(__riscv_xtheadfmemidx) && defined(__riscv_f)
#define __riscv_th_flrw(p, i, k) __TH_LOAD(flrw, float, "f", p, i, k)
#define __riscv_th_fsrw(v, p, i, k) __TH_STORE(fsrw, float, "f", v, p, i, k)
#define __riscv_th_flurw(p, i, k) __TH_LOAD(flurw, float, "f", p, i, k)
#define __riscv_th_fsurw(v, p, i, k) __TH_STORE(fsurw, float, "f", v, p, i, k)
#if defined(__riscv_d)
#define __riscv_th_flrd(p, i, k) __TH_LOAD(flrd, double, "f", p, i, k)
#define __riscv_th_fsrd(v, p, i, k) __TH_STORE(fsrd, double, "f", v, p, i, k)
#define __riscv_th_flurd(p, i, k) __TH_LOAD(flurd, double, "f", p, i, k)
#define __riscv_th_fsurd(v, p, i, k) __TH_STORE(fsurd, double, "f", v, p, i, k)
#endif
#endif

#if defined(__riscv_xtheadmempair)
typedef struct {
  uint64_t first, second;
} __riscv_th_pair_t;
#define __TH_PAIR_LOAD(op, p, i, k)                                            \
  __extension__({                                                              \
    __TH_RANGE(i, 0, 3);                                                       \
    __riscv_th_pair_t __th_pair;                                               \
    __asm__ volatile("th." #op " %0, %1, (%2), %3, " #k                        \
                     : "=&r"(__th_pair.first), "=&r"(__th_pair.second)         \
                     : "r"((const volatile void *)(p)), "i"(i)                 \
                     : "memory");                                              \
    __th_pair;                                                                 \
  })
#define __TH_PAIR_STORE(op, a, b, p, i, k)                                     \
  __extension__({                                                              \
    __TH_RANGE(i, 0, 3);                                                       \
    volatile void *__th_addr = (p);                                            \
    __asm__ volatile("th." #op " %0, %1, (%2), %3, " #k::"r"((uint64_t)(a)),   \
                     "r"((uint64_t)(b)), "r"(__th_addr), "i"(i)                \
                     : "memory");                                              \
  })
#define __riscv_th_lwd(p, i) __TH_PAIR_LOAD(lwd, p, i, 3)
#define __riscv_th_lwud(p, i) __TH_PAIR_LOAD(lwud, p, i, 3)
#define __riscv_th_ldd(p, i) __TH_PAIR_LOAD(ldd, p, i, 4)
#define __riscv_th_swd(a, b, p, i) __TH_PAIR_STORE(swd, a, b, p, i, 3)
#define __riscv_th_sdd(a, b, p, i) __TH_PAIR_STORE(sdd, a, b, p, i, 4)
#endif
