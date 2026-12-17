// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
if (ID == Intrinsic::xtheadvector_api || ID == Intrinsic::xtheadvector_write) {
#include "XTVTable.inc"
  uint64_t Index = Node->getConstantOperandVal(2);
  if (!Subtarget->is64Bit() || !Subtarget->hasVendorXTHeadVector() ||
      Index >= std::size(Recipes) ||
      Recipes[Index].Arity + 3 != Node->getNumOperands())
    report_fatal_error("invalid RV64 XTheadVector intrinsic");
  const auto &R = Recipes[Index];
  auto Arg = [&](unsigned I) { return Node->getOperand(I + 3); };
  SmallVector<SDValue, 10> Ops;
  Ops.push_back(R.AVL < 0
                    ? SDValue(CurDAG->getMachineNode(
                                  RISCV::ADDI, DL, XLenVT,
                                  CurDAG->getRegister(RISCV::X0, XLenVT),
                                  CurDAG->getTargetConstant(0, DL, XLenVT)),
                              0)
                    : Arg(R.AVL));
  Ops.push_back(CurDAG->getTargetConstant(Index, DL, XLenVT));
  if (R.Old >= 0)
    Ops.push_back(Arg(R.Old));
  for (unsigned J = 0; J < R.Count; ++J)
    Ops.push_back(Arg(R.Order[J]));
  if (R.Flags & Round)
    Ops.push_back(CurDAG->getTargetConstant(
        cast<ConstantSDNode>(Arg(R.AVL - 1))->getZExtValue(), DL, XLenVT));
  Ops.push_back(Node->getOperand(0));
  ReplaceNode(Node,
              CurDAG->getMachineNode(R.Pseudo, DL, Node->getVTList(), Ops));
  return;
}
