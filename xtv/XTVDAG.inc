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
  if (R.Flags &
      (Extract | Insert | Make | Truncate | Extend | Reinterpret | Undefined)) {
    unsigned Sub = R.Mode == 1   ? RISCV::sub_vrm1_0
                   : R.Mode == 2 ? RISCV::sub_vrm2_0
                                 : RISCV::sub_vrm4_0;
    SDValue Result;
    if (R.Flags & (Extract | Insert))
      Sub += cast<ConstantSDNode>(Arg(1))->getZExtValue();
    switch (R.Flags) {
    case Undefined:
      Result = SDValue(
          CurDAG->getMachineNode(TargetOpcode::IMPLICIT_DEF, DL, VT), 0);
      break;
    case Reinterpret:
      Result = Arg(0);
      break;
    case Make: {
      SmallVector<SDValue, 17> Fields;
      Fields.push_back(CurDAG->getTargetConstant(R.Real, DL, MVT::i32));
      for (unsigned I = 0; I < R.Arity; ++I) {
        Fields.push_back(Arg(I));
        Fields.push_back(CurDAG->getTargetConstant(Sub + I, DL, MVT::i32));
      }
      Result = SDValue(
          CurDAG->getMachineNode(TargetOpcode::REG_SEQUENCE, DL, VT, Fields),
          0);
      break;
    }
    case Truncate:
    case Extract:
      Result = CurDAG->getTargetExtractSubreg(Sub, DL, VT, Arg(0));
      break;
    case Insert:
      Result = CurDAG->getTargetInsertSubreg(Sub, DL, VT, Arg(0), Arg(2));
      break;
    case Extend:
      Result = CurDAG->getTargetInsertSubreg(
          Sub, DL, VT,
          SDValue(CurDAG->getMachineNode(TargetOpcode::IMPLICIT_DEF, DL, VT),
                  0),
          Arg(0));
      break;
    }
    ReplaceUses(SDValue(Node, 0), Result);
    ReplaceUses(SDValue(Node, 1), Node->getOperand(0));
    CurDAG->RemoveDeadNode(Node);
    return;
  }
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
  if (R.Flags & (Round | FRM))
    Ops.push_back(CurDAG->getTargetConstant(
        cast<ConstantSDNode>(Arg(R.AVL - 1))->getZExtValue(), DL, XLenVT));
  Ops.push_back(Node->getOperand(0));
  ReplaceNode(Node,
              CurDAG->getMachineNode(R.Pseudo, DL, Node->getVTList(), Ops));
  return;
}
