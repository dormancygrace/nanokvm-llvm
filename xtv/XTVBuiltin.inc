// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// The declaration has already undergone C or C++ overload resolution.
unsigned ID;
if (Tag.getAsInteger(10, ID))
  continue;
SmallVector<llvm::Value *, 8> Inputs{Builder.getInt64(ID)};
for (auto *Arg : E->arguments()) {
  auto *V = EmitScalarExpr(Arg);
  if (V->getType()->isIntegerTy() && !V->getType()->isIntegerTy(64))
    V = Builder.CreateIntCast(V, Int64Ty,
                              Arg->getType()->isSignedIntegerType());
  // Preserve FP16 payloads without requiring scalar Zfh or converting to
  // float. The register carrier holds a NaN-boxed half.
  if (V->getType()->isHalfTy()) {
    auto *Bits = Builder.CreateBitCast(V, Int16Ty);
    V = Builder.CreateBitCast(
        Builder.CreateOr(Builder.CreateZExt(Bits, Int32Ty),
                         Builder.getInt32(0xffff0000)),
        FloatTy);
  }
  Inputs.push_back(V);
}
auto *Result = ConvertType(E->getType());
auto *Carrier = Result->isIntegerTy() ? Int64Ty
                : Result->isHalfTy()  ? FloatTy
                                      : Result;
auto *Op = Result->isVoidTy()
               ? CGM.getIntrinsic(llvm::Intrinsic::xtheadvector_write)
               : CGM.getIntrinsic(llvm::Intrinsic::xtheadvector_api, Carrier);
llvm::Value *V = Builder.CreateCall(Op, Inputs);
if (Result->isHalfTy())
  V = Builder.CreateBitCast(
      Builder.CreateTrunc(Builder.CreateBitCast(V, Int32Ty), Int16Ty), Result);
else if (Carrier != Result)
  V = Builder.CreateTrunc(V, Result);
return Result->isVoidTy() ? RValue::getIgnored() : RValue::get(V);
