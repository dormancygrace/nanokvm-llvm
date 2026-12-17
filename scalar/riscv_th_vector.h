// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Direct include for code that explicitly requests draft XTheadVector.
#ifndef __CLANG_RISCV_TH_VECTOR_H
#define __CLANG_RISCV_TH_VECTOR_H
#if !defined(__riscv_xtheadvector) || __riscv_xlen != 64
#error "riscv_th_vector.h requires RV64 XTheadVector"
#else
#include <riscv_vector.h>
#endif
#endif
