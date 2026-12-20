// AX630C, Cortex-A53 r0p4. These are register dependency chains. Separate
// writes prevent the generic integer read advances from applying twice.
def AX630CBitOp : SchedWriteRes<[AX630CUnitALU]> { let Latency = 2; }
def : InstRW<[AX630CBitOp], (instrs UBFMXri, RBITXr)>;
def AX630CMac64 : SchedWriteRes<[AX630CUnitMAC]> {
  let Latency = 4;
  let ReleaseAtCycles = [2];
}
def : InstRW<[AX630CMac64], (instrs MADDXrrr)>;

// Two independent D-register adds can issue together. A Q-register
// add occupies both slots, including when mixed with D-register adds.
def AX630CSecondAdd : ProcResource<1> { let BufferSize = 0; }
def AX630CAddSlots : ProcResGroup<[AX630CUnitFPALU, AX630CSecondAdd]> {
  let BufferSize = 0;
}
def AX630CAddD : SchedWriteRes<[AX630CAddSlots]> { let Latency = 2; }
def AX630CAddQ : SchedWriteRes<[AX630CUnitFPALU, AX630CSecondAdd]> {
  let Latency = 2;
}
def : InstRW<[AX630CAddD], (instrs ADDv8i8)>;
def : InstRW<[AX630CAddQ], (instrs ADDv16i8)>;

def AX630CVecLogic : SchedWriteRes<[AX630CUnitFPALU]> { let Latency = 1; }
def AX630CVecSimple : SchedWriteRes<[AX630CUnitFPALU]> { let Latency = 2; }
def AX630CVecSat : SchedWriteRes<[AX630CUnitFPALU]> { let Latency = 3; }
def AX630CVecMul : SchedWriteRes<[AX630CUnitFPMDS]> { let Latency = 4; }
def AX630CVecFPAdd : SchedWriteRes<[AX630CUnitFPALU]> { let Latency = 4; }

def : InstRW<[AX630CVecLogic], (instrs EORv16i8)>;
def : InstRW<[AX630CVecSimple], (instrs ADDv4i32, URHADDv16i8,
    CNTv16i8, REV64v16i8, UZP1v16i8, SHLv4i32_shift, EXTv16i8)>;
def : InstRW<[AX630CVecSat], (instrs UQADDv16i8, UABDv16i8)>;
def : InstRW<[AX630CVecMul], (instrs MULv4i32, FMULv4f32)>;
def : InstRW<[AX630CVecFPAdd], (instrs FADDv4f32)>;

// The tied accumulator is the first read. A result reused as a multiplier
// takes the full latency even if the same register is the accumulator.
def AX630CMLA : SchedWriteRes<[AX630CUnitFPMDS]> { let Latency = 4; }
def AX630CFMLA : SchedWriteRes<[AX630CUnitFPMDS]> { let Latency = 8; }
def AX630CIntAccum : SchedReadAdvance<3, [AX630CMLA]>;
def AX630CFPAccum : SchedReadAdvance<4, [AX630CFMLA]>;
def : InstRW<[AX630CMLA, AX630CIntAccum, ReadDefault, ReadDefault],
             (instrs MLAv4i32)>;
def : InstRW<[AX630CFMLA, AX630CFPAccum, ReadDefault, ReadDefault],
             (instrs FMLAv4f32)>;
