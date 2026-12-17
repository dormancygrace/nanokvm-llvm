// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
if (MI.getOpcode() >= RISCV::PseudoXTVAPI_FPR32 &&
    MI.getOpcode() <= RISCV::PseudoXTVAPI_VRNoV0) {
#include "XTVTable.inc"
  unsigned Defs = MI.getNumExplicitDefs();
  const auto &R = Recipes[MI.getOperand(Defs + 1).getImm()];
  if (BeforeRA)
    continue;
  DebugLoc DL = MI.getDebugLoc();
  Register Length =
      R.AVL < 0 ? Register(RISCV::X0) : MI.getOperand(Defs).getReg();
  if (R.Flags & ReadVL) {
    BuildMI(BB, MI, DL, TII.get(RISCV::CSRRS), MI.getOperand(0).getReg())
        .addImm(0xc20)
        .addReg(RISCV::X0);
  } else {
    Register RD =
        R.Flags & SetVL ? MI.getOperand(0).getReg() : Register(RISCV::X0);
    BuildMI(BB, MI, DL, TII.get(RISCV::TH_VSETVLI), RD)
        .addReg(Length)
        .addImm(R.Mode);
    if (!(R.Flags & SetVL)) {
      auto B = BuildMI(BB, MI, DL, TII.get(R.Real));
      auto Add = [&](unsigned I) {
        auto MO = MI.getOperand(I);
        MO.clearParent();
        auto Reg = MO.getReg();
        if (RISCV::VRM2RegClass.contains(Reg) ||
            RISCV::VRM4RegClass.contains(Reg) ||
            RISCV::VRM8RegClass.contains(Reg))
          MO.setReg(RISCV::V0 + TRI.getEncodingValue(Reg));
        B.add(MO);
      };
      if (Defs)
        Add(0);
      for (unsigned J = 0; J < R.Count; ++J)
        Add(Defs + 2 + (R.Old >= 0) + J);
      if (Defs + R.Count < TII.get(R.Real).getNumOperands())
        B.addReg(0);
    }
  }
  Current = -1;
  MI.eraseFromParent();
  Changed = true;
  continue;
}
