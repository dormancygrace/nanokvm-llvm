//===----------------------------------------------------------------------===//
// AX630C, Cortex-A53 r0p4: costs measured on the chip with loops of 64 equal
// instructions (independent, or a dependency chain), of alternating pairs, and
// of each instruction followed by each kind of reader of its result.

def : WriteRes<WriteAtomic, []> { let Unsupported = 1; }
def : WriteRes<WriteBr, [AX630CUnitB]>;
def : WriteRes<WriteBrReg, [AX630CUnitB]>;
def : WriteRes<WriteSys, [AX630CUnitB]>;
def : WriteRes<WriteBarrier, [AX630CUnitB]>;
def : WriteRes<WriteHint, [AX630CUnitB]>;
def : InstRW<[WriteI], (instrs COPY)>;

// The integer half. The latency of a write is to a read
// without a rule: an address or a shifted operand. The adders, the logic and the
// multiplier read one cycle later, which is what the ReadAdvance values say.
def AX630CShiftLat : SchedWriteRes<[AX630CUnitALU]> { let Latency = 3; }
def AX630CAluLat : SchedWriteRes<[AX630CUnitALU]> { let Latency = 2; }
def : WriteRes<WriteImm, [AX630CUnitALU]> { let Latency = 2; }
def : WriteRes<WriteI, [AX630CUnitALU]> { let Latency = 2; }
def : WriteRes<WriteIS, [AX630CUnitALU]> { let Latency = 3; }
def : WriteRes<WriteExtr, [AX630CUnitALU]> { let Latency = 3; }
def AX630CWriteISReg : SchedWriteVariant<[
    SchedVar<RegShiftedPred, [AX630CShiftLat]>, SchedVar<NoSchedPred, [AX630CAluLat]>]>;
def : SchedAlias<WriteISReg, AX630CWriteISReg>;
def AX630CWriteIEReg : SchedWriteVariant<[
    SchedVar<RegExtendedPred, [AX630CShiftLat]>, SchedVar<NoSchedPred, [AX630CAluLat]>]>;
def : SchedAlias<WriteIEReg, AX630CWriteIEReg>;
def : InstRW<[AX630CShiftLat, ReadI], (instregex "^(REV|REV16|REV32|RBIT)[WX]r$")>;
def : InstRW<[AX630CAluLat, ReadI, ReadI], (instregex "^LSLV[WX]r$")>;

def : WriteRes<WriteIM32, [AX630CUnitMAC]> { let Latency = 4; }
def : WriteRes<WriteIM64, [AX630CUnitMAC]> { let Latency = 5; let ReleaseAtCycles = [2]; }
def AX630CMulHigh : SchedWriteRes<[AX630CUnitMAC]> { let Latency = 7; let ReleaseAtCycles = [4]; }
def : InstRW<[AX630CMulHigh, ReadIM, ReadIM], (instrs SMULHrr, UMULHrr)>;
def : WriteRes<WriteID32, [AX630CUnitDiv]> { let Latency = 4; }
def : WriteRes<WriteID64, [AX630CUnitDiv]> { let Latency = 4; }

def : WriteRes<WriteLD, [AX630CUnitLdSt]> { let Latency = 4; }
def : WriteRes<WriteLDIdx, [AX630CUnitLdSt]> { let Latency = 4; }
def : WriteRes<WriteLDHi, [AX630CUnitLdSt]> { let Latency = 4; }
def AX630CLoadX : SchedWriteRes<[AX630CUnitLdSt]> { let Latency = 3; }
def : InstRW<[AX630CLoadX], (instregex "^LDRX(ui|l)$", "^LDURXi$")>;
def : InstRW<[AX630CLoadX, ReadAdrBase], (instregex "^LDRXro[WX]$")>;
def : InstRW<[WriteAdr, AX630CLoadX], (instregex "^LDRX(pre|post)$")>;
def : WriteRes<WriteAdr, []> { let Latency = 2; }

def : WriteRes<WriteST, [AX630CUnitLdSt]> { let Latency = 4; }
def : WriteRes<WriteSTP, [AX630CUnitLdSt]> { let Latency = 4; }
def : WriteRes<WriteSTIdx, [AX630CUnitLdSt]> { let Latency = 4; }
def : WriteRes<WriteSTX, [AX630CUnitLdSt]> { let Latency = 4; }

defvar AX630CInt = [WriteImm, WriteI, WriteIS, WriteExtr, AX630CShiftLat, AX630CAluLat, WriteIM32, WriteIM64,
                    AX630CMulHigh, WriteID32, WriteID64];
def : ReadAdvance<ReadExtrHi, 0>;
def : ReadAdvance<ReadAdrBase, 0>;
def : ReadAdvance<ReadST, 0>;
def : ReadAdvance<ReadVLD, 0>;
def : ReadAdvance<ReadI, 1, AX630CInt>;
def : ReadAdvance<ReadIM, 1, AX630CInt>;
def : ReadAdvance<ReadID, 0>;
// The accumulator of a 32-bit multiplication from another one.
def AX630CReadAccum32 : SchedReadAdvance<2, [WriteIM32]>;
def : ReadAdvance<ReadIMA, 1, AX630CInt>;
def : InstRW<[WriteIM32, ReadIM, ReadIM, AX630CReadAccum32], (instregex "^M(ADD|SUB)Wrrr$", "^[SU]M(ADD|SUB)Lrrr$")>;
def AX630CReadLate : SchedReadAdvance<1, AX630CInt>;
def AX630CReadShifted : SchedReadAdvance<-1, [AX630CLoadX]>;
def AX630CReadISReg : SchedReadVariant<[
    SchedVar<RegShiftedPred, [AX630CReadShifted]>, SchedVar<NoSchedPred, [AX630CReadLate]>]>;
def : SchedAlias<ReadISReg, AX630CReadISReg>;
def AX630CReadIEReg : SchedReadVariant<[
    SchedVar<RegExtendedPred, [AX630CReadShifted]>, SchedVar<NoSchedPred, [AX630CReadLate]>]>;
def : SchedAlias<ReadIEReg, AX630CReadIEReg>;

// The NEON unit is two halves of 64 bits. An operation with a 64-bit result
// takes one half, so two of them issue together, whatever they compute. An
// operation with a 128-bit result takes both. Vector loads, stores and moves
// to and from general registers take a half too. A short operation does not
// wait for a longer one that began before it (RetireOOO).
// BufferSize 1 makes the scheduler count the cycles an operation would wait for
// its operands (0 only keeps it from issuing), which many multiplications need.
def AX630CUnitV0 : ProcResource<1> { let BufferSize = 1; }
def AX630CUnitV1 : ProcResource<1> { let BufferSize = 1; }
def AX630CUnitV : ProcResource<2> { let BufferSize = 1; }

class AX630CD<int latency, int cycles = 1> : SchedWriteRes<[AX630CUnitV]> {
  let Latency = latency;
  let ReleaseAtCycles = [cycles];
  let RetireOOO = 1;
}
class AX630CQ<int latency, int cycles = 1>
    : SchedWriteRes<[AX630CUnitV0, AX630CUnitV]> {
  let Latency = latency;
  let ReleaseAtCycles = [cycles, cycles];
  let RetireOOO = 1;
}
foreach n = 1-5 in {
  def AX630CD#n : AX630CD<n>;
  def AX630CQ#n : AX630CQ<n>;
}

// A latency is to a read without a rule: shifts, multiplications, permutations,
// comparisons. The adders and the logic read one cycle later.
def AX630CLate1 : SchedReadAdvance<1>;
def AX630CLate2 : SchedReadAdvance<2>;
def AX630CLate3 : SchedReadAdvance<3>;

// Four cycles unless a rule below says otherwise: multiplication, saturating
// shifts and all floating-point arithmetic and conversions.
def : SchedAlias<WriteVd, AX630CD4>;
def : SchedAlias<WriteVq, AX630CQ4>;
def : SchedAlias<WriteF, AX630CD4>;
def : SchedAlias<WriteFMul, AX630CD4>;
def : SchedAlias<WriteFCvt, AX630CD4>;
def : SchedAlias<WriteFImm, AX630CD4>;
def : SchedAlias<WriteFCopy, AX630CD2>;
def : SchedAlias<WriteFCmp, AX630CQ4>;

// Vector loads and stores of n cycles. A load leaves half of the NEON unit
// free in its last cycle; a store of 128 bits takes the whole.
class AX630CLoad<int n> : SchedWriteRes<
    !if(!eq(n, 1), [AX630CUnitLdSt, AX630CUnitV],
                   [AX630CUnitLdSt, AX630CUnitV0, AX630CUnitV1])> {
  let Latency = !add(n, 2);
  let ReleaseAtCycles = !if(!eq(n, 1), [1, 1], [n, n, !sub(n, 1)]);
  let RetireOOO = 1;
}
class AX630CStore<int n> : SchedWriteRes<[AX630CUnitLdSt, AX630CUnitV0, AX630CUnitV1]> {
  let Latency = 1;
  let ReleaseAtCycles = [n, n, n];
  let RetireOOO = 1;
}
foreach n = 1-9 in def AX630CLoad#n : AX630CLoad<n>;
foreach n = 1-5 in def AX630CStore#n : AX630CStore<n>;
def AX630CStoreD : SchedWriteRes<[AX630CUnitLdSt, AX630CUnitV]> {
  let Latency = 1;
  let RetireOOO = 1;
}
def AX630CLoadD2 : AX630CLoad<2> { let Latency = 3; }
def AX630CLoadQ2 : AX630CLoad<4> { let Latency = 4; }
// The second register of a pair: its cycles are in the first write.
def AX630CLoadPairD : SchedWriteRes<[]> { let Latency = 4; let NumMicroOps = 0; }
def AX630CLoadPairQ : SchedWriteRes<[]> { let Latency = 6; let NumMicroOps = 0; }

// Writes of the upper half alone.
foreach n = 2-4 in def AX630CHigh#n : AX630CD<n>;

// Operations that read the lower half of a register get it a cycle earlier from
// a load of 128 bits, and sooner from an instruction that wrote the upper half.
def AX630CLow : SchedReadAdvance<1, [AX630CLoad2, AX630CLoad4, AX630CLoad6, AX630CLoad7, AX630CLoadPairQ,
                                     AX630CHigh2, AX630CHigh3, AX630CHigh4]>;

// One rule for the 64-bit and one for the 128-bit forms of the operations.
multiclass AX630CVec<string ops, SchedWrite d, SchedWrite q, list<SchedRead> reads = []> {
  def : InstRW<!listconcat([d], !if(!empty(reads), [AX630CLow, AX630CLow, AX630CLow], reads)),
               (instregex "^(" # ops # ")v(8i8|4i16|2i32|1i64|4f16|2f32)")>;
  def : InstRW<!listconcat([q], reads),
               (instregex "^(" # ops # ")v(16i8|8i16|4i32|2i64|8f16|4f32|2f64)")>;
}

defvar late2 = [AX630CLate1, AX630CLate1];
defm : AX630CVec<"AND|ORR|EOR|BIC|ORN|NOT", AX630CD2, AX630CQ2, late2>;
defm : AX630CVec<"ADD|SUB|NEG|[SU]R?HADD|[SU]HSUB", AX630CD3, AX630CQ3, late2>;
defm : AX630CVec<"[SU]Q(ADD|SUB)", AX630CD4, AX630CQ4, late2>;
defm : AX630CVec<"CM(EQ|GE|GT|HI|HS|LE|LT)|[SU](MAX|MIN)P?"
                 # "|[SU]?SHL|[SU]SHR|CLS|CLZ|CNT|RBIT|REV(16|32|64)|EXT|ZIP2|UZP[12]|TRN[12]"
                 # "|FCM(EQ|GE|GT|LE|LT)",
                 AX630CD2, AX630CQ2>;
defm : AX630CVec<"ZIP1", AX630CD2, AX630CQ2, [AX630CLow, AX630CLow]>;
defm : AX630CVec<"[SU]ABD|ADDP|CMTST|ABS|[SU]RSH[LR]|[SU]ADDLP|PMUL",
                 AX630CD3, AX630CQ3>;
def : InstRW<[AX630CD2], (instregex "^(SHL|[SU]SHR)d$", "^BSPv8i8", "^MOVID$",
                                    "^(MOVI|MVNI)v(8b|2i32|2s|4i16)", "^DUPv.*(8i8|4i16|2i32)lane",
                                    "^DUPi(8|16|32|64)$")>;
def : InstRW<[AX630CQ2], (instregex "^BSPv16i8", "^(MOVI|MVNI)v(16b|2d|4i32|4s|8i16)",
                                    "^DUPv(16i8|8i16|4i32|2i64)lane")>;
defm : AX630CVec<"BSL|BIT|BIF", AX630CD2, AX630CQ2, [ReadDefault, AX630CLate1, AX630CLate1]>;

// The model of LLVM gives the 64-bit cost to a multiplication by a lane.
def : InstRW<[AX630CQ4], (instregex "^(SQR?DMULH|FMULX?)v(8i16|4i32|2i64)_indexed$",
                                    "^SQDMULLv.*_indexed$")>;

// Widening takes both halves, narrowing only one.
defvar half = "v(8i8|4i16|2i32|1i64)";
defvar whole = "v(16i8|8i16|4i32|2i64)";
def : InstRW<[AX630CQ2, AX630CLow], (instregex "^[SU]?SHLL" # half)>;
def : InstRW<[AX630CQ2], (instregex "^[SU]?SHLL" # whole)>;
def : InstRW<[AX630CQ3, AX630CLate1, AX630CLow], (instregex "^[SU](ADD|SUB)W" # half)>;
def : InstRW<[AX630CQ3, AX630CLate1], (instregex "^[SU](ADD|SUB)W" # whole)>;
def : InstRW<[AX630CQ3, AX630CLow, AX630CLow], (instregex "^[SU](ADDL|SUBL|ABDL)" # half, "^PMULLv8i8")>;
def : InstRW<[AX630CQ3], (instregex "^[SU](ADDL|SUBL|ABDL)" # whole, "^PMULLv16i8")>;
def : InstRW<[AX630CQ4, AX630CLate1, AX630CLate1],
             (instregex "^(ADD|SUB)HNv(8i16_v8i8|4i32_v4i16|2i64_v2i32)$")>;
def : InstRW<[AX630CQ4, AX630CLate3, AX630CLate1, AX630CLate1],
             (instregex "^(ADD|SUB)HNv(8i16_v16i8|4i32_v8i16|2i64_v4i32)$")>;
def AX630CRoundHigh : AX630CQ<5, 2>;
def : InstRW<[AX630CRoundHigh, AX630CLate1, AX630CLate1],
             (instregex "^R(ADD|SUB)HNv(8i16_v8i8|4i32_v4i16|2i64_v2i32)$")>;
def : InstRW<[AX630CRoundHigh, AX630CLate3, AX630CLate1, AX630CLate1],
             (instregex "^R(ADD|SUB)HNv(8i16_v16i8|4i32_v8i16|2i64_v4i32)$")>;
// The forms that write the upper half keep the lower one, which they need late
// and which a reader of the lower half does not wait for.
defvar low = "v(8i8|4i16|2i32)(_shift)?$";
defvar high = "v(16i8|8i16|4i32)(_shift)?$";
def : InstRW<[AX630CD2], (instregex "^(XTN|SHRN)" # low)>;
def : InstRW<[AX630CD3], (instregex "^RSHRN" # low)>;
def : InstRW<[AX630CD4], (instregex "^(SQXTN|SQXTUN|UQXTN|[SU]QR?SHRN|SQR?SHRUN)" # low)>;
def : InstRW<[AX630CHigh2, AX630CLate3], (instregex "^(XTN|SHRN)" # high)>;
def : InstRW<[AX630CHigh3, AX630CLate3], (instregex "^RSHRN" # high)>;
def : InstRW<[AX630CHigh4, AX630CLate3], (instregex "^(SQXTN|SQXTUN|UQXTN|[SU]QR?SHRN|SQR?SHRUN)" # high)>;
defm : AX630CVec<"ADDV|[SU]ADDLV", AX630CD3, AX630CQ3>;

// The accumulator, the tied first operand, is read later than the others.
class AX630CLate<int cycles, list<SchedWrite> writes> : SchedReadAdvance<cycles, writes>;
def AX630CShiftInsert : AX630CLate<1, [AX630CD2, AX630CQ2]>;
defm : AX630CVec<"S[LR]I", AX630CD2, AX630CQ2, [AX630CShiftInsert]>;
defm : AX630CVec<"[SU]SRA", AX630CD3, AX630CQ3, [AX630CLate1]>;

def AX630CWideAddD : AX630CD<4, 2>;
def AX630CWideAddQ : AX630CQ<4, 2>;
def AX630CWideAccum : SchedReadAdvance<2>;
defm : AX630CVec<"[SU]RSRA|[SU]ADALP|[SU]ABA", AX630CWideAddD, AX630CWideAddQ, [AX630CWideAccum]>;
def : InstRW<[AX630CWideAddQ, AX630CWideAccum], (instregex "^[SU]ABALv")>;

// The accumulator of an integer MLA takes the result of a multiplication of the
// same kind three cycles early, but only from the instruction directly before
// it: one instruction between them, and it waits for the whole latency. LLVM has
// no such rule, and interleaved sums are what compiled loops have, so the model
// says four cycles.
def AX630CMlaD : AX630CD<4>;
def AX630CMlaQ : AX630CQ<4>;
defm : AX630CVec<"MUL", AX630CMlaD, AX630CMlaQ>;
defm : AX630CVec<"MLA|MLS", AX630CMlaD, AX630CMlaQ>;
def AX630CMull : AX630CQ<4>;
def : InstRW<[AX630CMull, AX630CLow, AX630CLow], (instregex "^[SU]MULL" # half)>;
def : InstRW<[AX630CMull], (instregex "^[SU]MULL" # whole)>;
def : InstRW<[AX630CMull, ReadDefault, AX630CLow, AX630CLow], (instregex "^[SU]ML[AS]L" # half)>;
def : InstRW<[AX630CMull], (instregex "^[SU]ML[AS]L" # whole)>;

// FMLA is a multiplication and then an addition: 4 + 4.
def AX630CFmaD : AX630CD<8>;
def AX630CFmaQ : AX630CQ<8>;
def AX630CFmaAccum : SchedReadAdvance<4>;
defm : AX630CVec<"FML[AS]", AX630CFmaD, AX630CFmaQ, [AX630CFmaAccum]>;
def : InstRW<[AX630CFmaD, AX630CFmaAccum], (instregex "^FML[AS]v1i(16|32)_indexed")>;
def : InstRW<[AX630CFmaQ, AX630CFmaAccum], (instregex "^FML[AS]L2?(lane)?v")>;
def : InstRW<[AX630CFmaD, ReadDefault, ReadDefault, AX630CFmaAccum],
             (instregex "^FN?M(ADD|SUB)[HSD]rrr")>;
defm : AX630CVec<"FRECPS|FRSQRTS", AX630CFmaD, AX630CFmaQ>;
def : InstRW<[AX630CFmaD], (instregex "^(FRECPS|FRSQRTS)(16|32|64)$")>;

// The divider. The 64-bit forms keep the costs of the A53 model.
class AX630CDivide<int latency, int cycles> : SchedWriteRes<[AX630CUnitFPMDS]> {
  let Latency = latency;
  let ReleaseAtCycles = [cycles];
}
def AX630CDivSP : AX630CDivide<13, 10>;
def AX630CSqrtSP : AX630CDivide<12, 9>;
def AX630CDivDP : AX630CDivide<33, 29>;
def AX630CSqrtDP : AX630CDivide<32, 28>;
def : SchedAlias<WriteFDiv, AX630CDivDP>;
def : InstRW<[AX630CDivSP], (instregex "^FDIV(Srr|v.*32)$")>;
def : InstRW<[AX630CSqrtSP], (instregex "^FSQRT(Sr|v.*32)$")>;
def : InstRW<[AX630CSqrtDP], (instregex "^FSQRT(Dr|v.*64)$")>;

// A table of n registers takes n cycles, one more to keep the old bytes.
foreach n = 1-4 in {
  defvar name = !cond(!eq(n, 1): "One", !eq(n, 2): "Two", !eq(n, 3): "Three", true: "Four");
  def AX630CTbl#n : AX630CQ<!add(n, 1), n>;
  def AX630CTbx#n : AX630CQ<!add(n, 2), !add(n, 1)>;
  def : InstRW<[!cast<SchedWrite>("AX630CTbl"#n)], (instregex "^TBLv.*"#name#"$")>;
  def AX630CTbxRest#n : SchedReadAdvance<!add(n, 1)>;
  def : InstRW<[!cast<SchedWrite>("AX630CTbx"#n), !cast<SchedRead>("AX630CTbxRest"#n)],
               (instregex "^TBXv.*"#name#"$")>;
}

// Moves between lanes and general registers.
def : InstRW<[AX630CD2], (instregex "^INSvi(8|16|32|64)lane$")>;
def : InstRW<[AX630CD2], (instregex "^INSvi(8|16|32|64)gpr$", "^DUPv.*gpr$")>;
def : InstRW<[AX630CD3, AX630CLow], (instregex "^[SU]MOVvi")>;
def : InstRW<[AX630CD2, AX630CLate1], (instregex "^FMOV([HSD]r|SWr|DXr)$")>;

def : SchedAlias<WriteVLD, AX630CLoad2>;
def : SchedAlias<WriteVST, AX630CStore1>;
def : InstRW<[AX630CLoad1], (instregex "^LDR[BHSD](ui|l|ro[WX])$", "^LDUR[BHSD]i$")>;
def : InstRW<[AX630CLoad2], (instregex "^LDRQ(ui|l|ro[WX])$", "^LDURQi$")>;
def : InstRW<[WriteAdr, AX630CLoad1], (instregex "^LDR[BHSD](pre|post)$")>;
def : InstRW<[WriteAdr, AX630CLoad2], (instregex "^LDRQ(pre|post)$")>;
def : InstRW<[AX630CLoadD2, AX630CLoadPairD], (instregex "^LDN?P[SD]i$")>;
def : InstRW<[AX630CLoadQ2, AX630CLoadPairQ], (instregex "^LDN?PQi$")>;
def : InstRW<[WriteAdr, AX630CLoadD2, AX630CLoadPairD], (instregex "^LDP[SD](pre|post)$")>;
def : InstRW<[WriteAdr, AX630CLoadQ2, AX630CLoadPairQ], (instregex "^LDPQ(pre|post)$")>;

def : InstRW<[AX630CStoreD, AX630CLate1], (instregex "^STR[BHSD](ui|ro[WX])$", "^STUR[BHSD]i$")>;
def : InstRW<[AX630CStore1, AX630CLate1], (instregex "^STRQ(ui|ro[WX])$", "^STURQi$")>;
def : InstRW<[AX630CStore1, AX630CLate1, AX630CLate1], (instregex "^STN?P[SD]i$")>;
def : InstRW<[AX630CStore2, AX630CLate1, AX630CLate2], (instregex "^STN?PQi$")>;
def : InstRW<[WriteAdr, AX630CStoreD, AX630CLate1], (instregex "^STR[BHSD](pre|post)$")>;
def : InstRW<[WriteAdr, AX630CStore1, AX630CLate1], (instregex "^STRQ(pre|post)$")>;
def : InstRW<[WriteAdr, AX630CStore1, AX630CLate1, AX630CLate1], (instregex "^STP[SD](pre|post)$")>;
def : InstRW<[WriteAdr, AX630CStore2, AX630CLate1, AX630CLate2], (instregex "^STPQ(pre|post)$")>;

multiclass AX630CStruct<string ops, SchedWrite cost, list<SchedRead> data = []> {
  def : InstRW<!listconcat([cost], data), (instregex "^(" # ops # ")$")>;
  def : InstRW<!listconcat([WriteAdr, cost], data), (instregex "^(" # ops # ")_POST$")>;
}
defvar D = "v(8b|4h|2s|1d)";
defvar Q = "v(16b|8h|4s|2d)";
defm : AX630CStruct<"LD1i.*[0-9]|LD2i.*[0-9]|LD[12]Rv.*[bhsd]|LD1One" # D, AX630CLoad1>;
defm : AX630CStruct<"LD[34]i.*[0-9]|LD[34]Rv.*[bhsd]|LD1One" # Q # "|LD[12]Two" # D, AX630CLoad2>;
defm : AX630CStruct<"LD1Three" # D, AX630CLoad3>;
defm : AX630CStruct<"LD[12]Two" # Q # "|LD1Four" # D # "|LD3Three" # D, AX630CLoad4>;
defm : AX630CStruct<"LD4Four" # D, AX630CLoad5>;
defm : AX630CStruct<"LD1Three" # Q # "|LD3Threev(4s|2d)", AX630CLoad6>;
defm : AX630CStruct<"LD3Threev(16b|8h)", AX630CLoad7>;
defm : AX630CStruct<"LD1Four" # Q # "|LD4Fourv(4s|2d)", AX630CLoad8>;
defm : AX630CStruct<"LD4Fourv(16b|8h)", AX630CLoad9>;

defm : AX630CStruct<"ST[12]i.*[0-9]|ST1One" # D # "|ST1One" # Q # "|ST[12]Two" # D, AX630CStore1, [AX630CLate1]>;
defm : AX630CStruct<"ST[34]i.*[0-9]|ST1Three" # D # "|ST1Four" # D # "|ST[12]Two" # Q, AX630CStore2, [AX630CLate1]>;
defm : AX630CStruct<"ST1Three" # Q # "|ST3Three" # D # "|ST3Threev2d|ST4Four" # D, AX630CStore3, [AX630CLate1]>;
defm : AX630CStruct<"ST1Four" # Q # "|ST3Threev(16b|8h|4s)|ST4Fourv2d", AX630CStore4, [AX630CLate1]>;
defm : AX630CStruct<"ST4Fourv(16b|8h|4s)", AX630CStore5, [AX630CLate1]>;
