# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
"""Generate declarations and matching instruction selectors from the same records."""
import re
import sys
from pathlib import Path
from compat import wrappers

ROOT = Path(__file__).parent


def signatures():
    for family in ("core", "arithmetic", "mask", "groups", "memory", "fp"):
        spec = ROOT / (family + ".spec")
        sets = {}
        for line in spec.read_text().splitlines():
            if not line or line.startswith("#"):
                continue
            key, *fields = line.split()
            if key == "types":
                sets[fields[0]] = fields[1:]
                continue
            for instance in sets[key]:
                table = str.maketrans(dict(zip("ABCDEFGHI", instance.split(":"))))
                name, alias, ret, *args = [f.translate(table) for f in fields]
                yield name, alias, ret, args


def ctype(t):
    if t == "void":
        return t
    if t.endswith("*"):
        return ("const " if t.startswith("c") else "") + ctype(t.lstrip("c")[:-1]) + "*"
    if t in ("f16", "f32", "f64"):
        return dict(f16="_Float16", f32="float", f64="double")[t]
    prefix = "v" if "m" in t or t.startswith("b") else ""
    return prefix + dict(i="int", u="uint", b="bool", f="float")[t[0]] + t[1:] + "_t"


def group(t):
    m = re.search(r"m(\d)(?:x(\d))?", t)
    return tuple(map(int, m.groups("1"))) if m else (1, 1)


def register(t):
    if t in ("f16", "f32", "f64"):
        return "FPR64" if t == "f64" else "FPR32"
    if t == "void":
        return "STORE"
    if "m" not in t and not t.startswith("b"):
        return "GPR"
    mul, nf = group(t)
    suffix = f"N{nf}M{mul}" if nf > 1 else (f"M{mul}" if mul > 1 else "")
    return "VR" + suffix + "NoV0"


def config(t):
    width = int(re.search(r"\d+", t)[0])
    mul = group(t)[0]
    if t.startswith("b") and width < 8:
        mul, width = 8 // width, 8
    return [8, 16, 32, 64].index(width) * 4 + [1, 2, 4, 8].index(mul)


def recipe(name, ret, args):
    op = re.split(r"_[iufbe]\d", name)[0].removeprefix("th_")
    avl = len(args) - 1
    regs = list(range(avl))
    flags = []
    old = -1
    if op == "read_vl":
        return "GPR", "CSRRS", 0, -1, [], -1, ["ReadVL"]
    if op.startswith("vsetvl"):
        return "GPR", "TH_VSETVLI", config(name.split("_")[1]), avl, [], -1, ["SetVL"]
    if op in ("vget_v", "vset_v", "vcreate_v", "vlmul_trunc_v", "vlmul_ext_v",
              "vreinterpret_v", "vundefined"):
        kind = {"vget_v": "Extract", "vset_v": "Insert", "vcreate_v": "Make",
                "vlmul_trunc_v": "Truncate", "vlmul_ext_v": "Extend",
                "vreinterpret_v": "Reinterpret", "vundefined": "Undefined"}[op]
        part = ret if kind in ("Extract", "Truncate", "Undefined") else args[-1]
        return register(ret), register(ret) + "RegClassID", group(part)[0], -1, [], -1, [kind]
    policy = name.split("_")[-1]
    mask = policy in ("m", "mu", "tum", "tumu")
    if mask:
        regs.pop(0)
    if op in ("vmv_x_s", "th_vext_x_v", "vext_x_v", "vfmv_f_s"):
        regs = list(range(len(args)))
        avl = -1
    if re.match(r"v(f?w?n?m(acc|add|sub|sac)|slideup)", op) or policy in (
            "tu", "mu", "tum", "tumu"):
        old = regs.pop(0)
    if re.match(r"v(f?w?n?m(acc|add|sub|sac))", op):
        flags.append("Accumulator")
    if op.startswith(("vsadd", "vssub", "vsmul", "vnclip")):
        flags.append("Sat")
    if op.startswith(("vsmul", "vnclip", "vssrl", "vssra")):
        regs.pop()
        flags.append("Round")
    if "_rm" in name:
        regs.pop()
        flags.append("FRM")
    if "_rtz_" in op:
        flags.append("RTZ")
        op = op.replace("_rtz_", "_")
    if "_rod_" in op:
        return None
    if op in ("vfneg_v", "vfabs_v"):
        regs.append(regs[0])
        op = "vfsgnjn_vv" if op == "vfneg_v" else "vfsgnjx_vv"
    op = op.replace("redusum", "redsum")
    if ret == "void":
        regs.insert(0, regs.pop())
    t = ret
    if ret == "void" or "red" in op or ret.startswith("b") or "m" not in ret:
        t = next((args[i] for i in regs if "m" in args[i]),
                 next((args[i] for i in regs if args[i].startswith("b")), ret))
    index = re.search(r"ei(\d+)", op)
    if index:
        if int(index[1]) != int(re.search(r"\d+", t)[0]):
            return None  # Draft vector hardware has only one SEW.
        op = re.sub(r"ei\d+", "e", op.replace("ox", "x"))
    if "ff_v" in op:
        flags.append("FaultFirst")
    if "seg" in op:
        flags.append("Tuple")
    mode = config(t)
    if op.startswith(("vw", "vfw")) and "red" not in op:
        if mode % 4 == 0:
            return None  # Narrow input would require fractional LMUL.
        mode -= 5
    if op in ("vmerge_vvm", "vmerge_vxm", "vfmerge_vfm") or op.endswith(("vvm", "vxm")):
        flags.append("Mask")
    elif op.startswith(("vmadc_", "vmsbc_")):
        flags.append("ZeroMask")
        op += "m"
    if mask:
        flags.append("Mask")
        regs.append(0)
    if re.match(r"vm(s|f)g[te]u?_vv", op):
        op = op.replace("gt", "lt").replace("ge", "le")
        regs[:2] = regs[1::-1]
    if op.startswith("vmsge"):
        op = op.replace("ge", "lt")
        flags.append("Invert")
    if op in ("vmclr_m", "vmset_m"):
        flags.append("Self")
        op = "vmxor_mm" if op == "vmclr_m" else "vmxnor_mm"
    if op in ("vmmv_m", "vmnot_m"):
        regs.insert(1, regs[0])
        op = "vmand_mm" if op == "vmmv_m" else "vmnand_mm"
    if op == "vnot_v":
        op = "vxor_vi"
        flags.append("MinusOne")
    if op in ("vneg_v", "vmv_x_s", "vncvt_x_x_w", "vwcvt_x_x_v", "vwcvtu_x_x_v"):
        flags.append("Zero")
        op = {"vneg_v": "vrsub_vx", "vmv_x_s": "vext_x_v",
              "vncvt_x_x_w": "vnsrl_vx", "vwcvt_x_x_v": "vwadd_vx",
              "vwcvtu_x_x_v": "vwaddu_vx"}[op]
    if op in ("vmv_s_x", "vfmv_s_f"):
        flags.append("ScalarMove")
    op = {"vcpop_m": "vmpopc_m", "vfirst_m": "vmfirst_m"}.get(op, op)
    op = re.sub(r"^(vnsr[al])_w", r"\1_v", op)
    op = re.sub(r"e\d+(?=(?:ff)?_v$)", "e", op)
    assert 0 <= mode <= 15, name
    return register(ret), "TH_" + op.upper(), mode, avl, regs, old, flags


# Element-wise operations whose sources and result share SEW and LMUL. Draft
# 0.7.1 lets their destination reuse a source group, so an accumulator such
# as t = vfmax(t, x) stays in one register. Widening, narrowing, compares,
# reductions, slides, gathers and masked or tied forms keep the early clobber.
SAME = re.compile(r"TH_V(ADD|SUB|RSUB|AND|OR|XOR|SLL|SRL|SRA|MINU?|MAXU?|MUL|"
                  r"MULHU?|MULHSU|DIVU?|REMU?|F(ADD|SUB|RSUB|MUL|DIV|RDIV|MIN|"
                  r"MAX|SGNJ|SGNJN|SGNJX))_V[VXIF]$|TH_VMV_V_[VXI]$|"
                  r"TH_VFMV_V_F$|TH_VL(S)?E_V$")


def overlaps(rc, opcode, flags, ret, args):
    if rc not in ("VRNoV0", "VRM2NoV0", "VRM4NoV0", "VRM8NoV0"):
        return False
    if set(flags) - {"Zero", "MinusOne"} or not SAME.match(opcode):
        return False
    return all(config(t) == config(ret) for t in args
               if "m" in t and not t.endswith("*"))


def generate(headers, inc):
    recipes, decls, types = {}, [], set()
    extra = []
    for name, alias, ret, args in signatures():
        info = recipe(name, ret, args)
        if not info:
            extra.extend(wrappers(name, alias, ret, args, ctype))
            continue
        rc, opcode, mode, avl, regs, old, flags = info
        pseudo = "PseudoXTVAPI_" + ("TIED_" if old >= 0 else
                                    "SAME_" if overlaps(rc, opcode, flags, ret, args) else "") + rc
        index = ", ".join(map(str, regs))
        bits = " | ".join(flags) or "0"
        row = (f"{{RISCV::{pseudo}, RISCV::{opcode}, {mode}, {avl}, {old}, "
               f"{bits}, {len(args)}, {len(regs)}, {{{index}}}}},")
        ident = recipes.setdefault(row, len(recipes))
        types.update(ctype(t) for t in [ret, *args] if "m" in t or t.startswith("b"))
        params = ", ".join(f"{ctype(t)} __a{i}" for i, t in enumerate(args)) or "void"
        attr = f'__annotate__("xtv:{ident}")'
        for spelling in (name, alias):
            if spelling == "-":
                continue
            attrs = attr if spelling == name else attr + ", __overloadable__"
            if "Extract" in flags or "Insert" in flags:
                full, nf = group(args[0])
                limit = nf if nf > 1 else full // mode
                attrs += (f', __diagnose_if__(!__builtin_constant_p(__a1) || __a1 >= {limit}, '
                          '"invalid constant vector field index", "error")')
            if "FRM" in flags:
                arg = f"__a{avl-1}"
                attrs += (f', __diagnose_if__(!__builtin_constant_p({arg}) || {arg} > 4, '
                          '"FRM must be a constant between 0 and 4", "error")')
            if "Round" in flags:
                arg = f"__a{avl-1}"
                attrs += (f', __diagnose_if__(!__builtin_constant_p({arg}) || {arg} > 3, '
                          '"VXRM must be a constant between 0 and 3", "error")')
            decls.append(f"{ctype(ret)} __riscv_{spelling}({params}) __attribute__(({attrs}));")
    with (headers / "riscv_vector.h").open("w") as h:
        print("""#if !defined(__riscv_xtheadvector) || __riscv_xlen != 64
#include "__riscv_vector_std.h"
#elif !defined(__CLANG_XTHEAD_VECTOR_H)
#define __CLANG_XTHEAD_VECTOR_H
#include <stdint.h>
#include <stddef.h>
enum __RISCV_FRM { __RISCV_FRM_RNE, __RISCV_FRM_RTZ, __RISCV_FRM_RDN,
                   __RISCV_FRM_RUP, __RISCV_FRM_RMM };
enum __RISCV_VXRM { __RISCV_VXRM_RNU, __RISCV_VXRM_RNE,
                    __RISCV_VXRM_RDN, __RISCV_VXRM_ROD };
#define __riscv_vlenb() ((size_t)16)""", file=h)
        for t in sorted(types):
            print(f"typedef __rvv_{t[1:]} {t};", file=h)
        print(*decls, *extra, "#endif", sep="\n", file=h)
    (inc / "XTVRecipes.inc").write_text("\n".join(recipes) + "\n")


if __name__ == "__main__":
    generate(*map(Path, sys.argv[1:]))
