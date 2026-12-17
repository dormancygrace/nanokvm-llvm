// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
if (MI.getOpcode() >= RISCV::PseudoXTVAPI_FPR32 &&
    MI.getOpcode() <= RISCV::PseudoXTVAPI_VRNoV0) {
#include "XTVTable.inc"
  unsigned Defs = MI.getNumExplicitDefs();
  const auto &R = Recipes[MI.getOperand(Defs + 1).getImm()];
  if (BeforeRA) {
    auto Clobber = [&](Register Reg) {
      MachineInstrBuilder(MF, &MI).addReg(Reg, RegState::ImplicitDefine |
                                                   RegState::Dead |
                                                   RegState::EarlyClobber);
      Changed = true;
    };
    if (R.Flags & (Sat | FaultFirst))
      Clobber(RISCV::X5);
    if (R.Flags & (Round | FRM | RTZ))
      Clobber(RISCV::X6);
    if (R.Flags & (Mask | ZeroMask))
      Clobber(RISCV::V0);
    continue;
  }
  unsigned First = Defs + 2 + (R.Old >= 0);
  unsigned N = R.Count - !!(R.Flags & Mask) - !!(R.Flags & FaultFirst);
  DebugLoc DL = MI.getDebugLoc();
  Register Length =
      R.AVL < 0 ? Register(RISCV::X0) : MI.getOperand(Defs).getReg();
  if (R.Flags & ReadVL) {
    BuildMI(BB, MI, DL, TII.get(RISCV::CSRRS), MI.getOperand(0).getReg())
        .addImm(0xc20)
        .addReg(RISCV::X0);
  } else {
    if (R.Flags & (Mask | ZeroMask)) {
      // Copy a full, packed MLEN mask. A previous short VL must not
      // truncate the upper bits. V0 was reserved before allocation.
      BuildMI(BB, MI, DL, TII.get(RISCV::TH_VSETVLI), RISCV::X0)
          .addReg(RISCV::X0)
          .addImm(0);
      if (R.Flags & Mask)
        BuildMI(BB, MI, DL, TII.get(RISCV::TH_VMV_V_V), RISCV::V0)
            .addReg(MI.getOperand(First + R.Count - 1).getReg());
      else
        BuildMI(BB, MI, DL, TII.get(RISCV::TH_VMV_V_I), RISCV::V0).addImm(0);
    }
    Register RD =
        R.Flags & SetVL ? MI.getOperand(0).getReg() : Register(RISCV::X0);
    // Only a known unchanged AVL and mode can reuse a setup. Explicit queries
    // must produce their result. Copying a packed mask changed the mode.
    if (C906VL == cl::boolOrDefault::BOU_FALSE ||
        (R.Flags & (SetVL | Mask | ZeroMask)) ||
        APIType != int(R.Mode) || APILength != Length)
      BuildMI(BB, MI, DL, TII.get(RISCV::TH_VSETVLI), RD)
          .addReg(Length)
          .addImm(R.Mode);
    if (!(R.Flags & SetVL)) {
      if (R.Flags & Sat)
        BuildMI(BB, MI, DL, TII.get(RISCV::CSRRS), RISCV::X5)
            .addImm(9)
            .addReg(RISCV::X0);
      if (R.Flags & (Round | FRM | RTZ))
        BuildMI(BB, MI, DL, TII.get(RISCV::CSRRWI), RISCV::X6)
            .addImm(R.Flags & Round ? 10 : 2)
            .addImm(R.Flags & RTZ ? 1
                                  : MI.getOperand(First + R.Count).getImm());
      auto B = BuildMI(BB, MI, DL, TII.get(R.Real));
      auto Add = [&](unsigned I) {
        auto MO = MI.getOperand(I);
        MO.clearParent();
        auto Reg = MO.getReg();
        // T-Head MC uses the 32-bit name for all scalar FP encodings.
        if (RISCV::FPR64RegClass.contains(Reg))
          MO.setReg(TRI.getSubReg(Reg, RISCV::sub_32));
        if ((R.Flags & Tuple) && I == (Defs ? 0 : First)) {
          unsigned Sub = (R.Mode & 3) == 0   ? RISCV::sub_vrm1_0
                         : (R.Mode & 3) == 1 ? RISCV::sub_vrm2_0
                                             : RISCV::sub_vrm4_0;
          Reg = TRI.getSubReg(Reg, Sub);
          MO.setReg(Reg);
        }
        if (RISCV::VRM2RegClass.contains(Reg) ||
            RISCV::VRM4RegClass.contains(Reg) ||
            RISCV::VRM8RegClass.contains(Reg))
          MO.setReg(RISCV::V0 + TRI.getEncodingValue(Reg));
        B.add(MO);
      };
      if (Defs)
        Add(0);
      Register Dst = Defs ? B->getOperand(0).getReg() : Register();
      if (R.Flags & (Accumulator | ScalarMove))
        B.addReg(Dst, R.Old < 0 ? RegState::Undef : RegState());
      if (R.Flags & Self)
        B.addReg(Dst, RegState::Undef).addReg(Dst, RegState::Undef);
      for (unsigned J = 0; J < N; ++J)
        Add(First + J);
      if (R.Flags & Zero)
        B.addReg(RISCV::X0);
      if (R.Flags & MinusOne)
        B.addImm(-1);
      if (B->getNumOperands() - TII.get(R.Real).implicit_defs().size() -
              TII.get(R.Real).implicit_uses().size() <
          TII.get(R.Real).getNumOperands())
        B.addReg(R.Flags & (Mask | ZeroMask) ? RISCV::V0 : 0);
      // Keep register-unit liveness for subsequent subregister extracts.
      auto PreserveGroup = [&](unsigned I) {
        auto MO = MI.getOperand(I);
        auto Reg = MO.getReg();
        if (RISCV::FPR64RegClass.contains(Reg)) {
          MO.clearParent();
          MO.setImplicit();
          B.add(MO);
          return;
        }
        if (((R.Flags & Tuple) && I == (Defs ? 0 : First)) ||
            RISCV::VRM2RegClass.contains(Reg) ||
            RISCV::VRM4RegClass.contains(Reg) ||
            RISCV::VRM8RegClass.contains(Reg)) {
          MO.clearParent();
          MO.setImplicit();
          B.add(MO);
        }
      };
      if (Defs)
        PreserveGroup(0);
      for (unsigned J = 0; J < N; ++J)
        PreserveGroup(First + J);
      if (R.Flags & FaultFirst) {
        BuildMI(BB, MI, DL, TII.get(RISCV::CSRRS), RISCV::X5)
            .addImm(0xc20)
            .addReg(RISCV::X0);
        BuildMI(BB, MI, DL, TII.get(RISCV::SD))
            .addReg(RISCV::X5)
            .addReg(MI.getOperand(First + N).getReg())
            .addImm(0);
      }
      if (R.Flags & Invert) {
        bool Pred = R.Flags & Mask;
        BuildMI(BB, MI, DL,
                TII.get(Pred ? RISCV::TH_VMXOR_MM : RISCV::TH_VMNAND_MM), Dst)
            .addReg(Dst)
            .addReg(Pred ? Register(RISCV::V0) : Dst);
      }
      if (R.Flags & (Round | FRM | RTZ))
        BuildMI(BB, MI, DL, TII.get(RISCV::CSRRW), RISCV::X0)
            .addImm(R.Flags & Round ? 10 : 2)
            .addReg(RISCV::X6);
      if (R.Flags & Sat)
        BuildMI(BB, MI, DL, TII.get(RISCV::CSRRW), RISCV::X0)
            .addImm(9)
            .addReg(RISCV::X5);
    }
  }
  APIType = R.Mode;
  APILength = Length;
  if (R.Flags & SetVL) {
    // Reapplying VL as AVL with identical VTYPE would be an identity.
    APILength = MI.getOperand(0).getReg();
    if (APILength == RISCV::X0)
      APIType = -1;
  } else if ((R.Flags & (ReadVL | FaultFirst)) ||
             (Length != RISCV::X0 && MI.modifiesRegister(Length, &TRI))) {
    APIType = -1;
  }
  Current = -1;
  MI.eraseFromParent();
  Changed = true;
  continue;
}
