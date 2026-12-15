// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Ask TTI about vector candidates while retaining the scalar instructions
// as context, as LoopVectorize does. A vector-only IR dump loses the chain.
#include "llvm/Analysis/TargetTransformInfo.h"
#include "llvm/IR/InstIterator.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/Module.h"
#include "llvm/IRReader/IRReader.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/SourceMgr.h"
#include "llvm/Support/TargetSelect.h"
#include "llvm/Target/TargetMachine.h"

using namespace llvm;
using TTI = TargetTransformInfo;

int main() {
  LLVMInitializeRISCVTargetInfo();
  LLVMInitializeRISCVTarget();
  LLVMInitializeRISCVTargetMC();
  LLVMContext C;
  SMDiagnostic Err;
  auto M = parseIRFile("-", Err, C);
  if (!M) {
    Err.print("packed-cost", errs());
    return 1;
  }
  std::string Error;
  auto *T = TargetRegistry::lookupTarget(M->getTargetTriple(), Error);
  if (!T) {
    errs() << Error << '\n';
    return 1;
  }
  std::unique_ptr<TargetMachine> TM(T->createTargetMachine(
      M->getTargetTriple(), "generic-rv64", "+xtheadvector", {}, std::nullopt));
  if (!TM)
    return 1;
  bool Failed = false;
  for (StringRef Name : {"add16", "xor16", "wide_pair"}) {
    auto *F = M->getFunction(Name);
    if (!F) {
      errs() << "Missing " << Name << '\n';
      return 1;
    }
    auto Info = TM->getTargetTransformInfo(*F);
    unsigned Seen = 0;
    auto check = [&](InstructionCost Cost, unsigned Expected, Instruction &I) {
      ++Seen;
      if (Cost != Expected) {
        errs() << Name << " expected " << Expected << ", got " << Cost
               << " for " << I << '\n';
        Failed = true;
      }
    };
    for (auto &I : instructions(*F)) {
      if (Name == "wide_pair") {
        if (!isa<ZExtInst, SExtInst>(I) || !I.getType()->isIntegerTy(32))
          continue;
        for (unsigned VF : {4u, 8u}) {
          auto *Src = FixedVectorType::get(Type::getInt16Ty(C), VF);
          auto *Dst = FixedVectorType::get(Type::getInt32Ty(C), VF);
          check(Info.getCastInstrCost(I.getOpcode(), Dst, Src,
                                      TTI::CastContextHint::Normal,
                                      TTI::TCK_RecipThroughput, &I),
                VF == 4 ? VF * (2 + TTI::TCC_Expensive) : 0, I);
        }
      } else if (isa<LoadInst, StoreInst>(I)) {
        auto *Ty = FixedVectorType::get(Type::getInt16Ty(C), 8);
        check(Info.getMemoryOpCost(I.getOpcode(), Ty, Align(1), 0,
                                   TTI::TCK_RecipThroughput, {}, &I),
              isa<LoadInst>(I)  ? 3
              : Name == "add16" ? 6
                                : 4,
              I);
      }
    }
    if (Seen != (Name == "wide_pair" ? 4u : 3u)) {
      errs() << Name << " unexpected cost query count " << Seen << '\n';
      return 1;
    }
  }
  return Failed;
}
