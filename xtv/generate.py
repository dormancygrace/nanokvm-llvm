# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
"""Generate declarations and matching instruction selectors from the same records."""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).parent


def signatures():
    for family in ("core",):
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
    t = ret if ret != "void" else args[regs[-1]]
    if ret == "void":
        regs.insert(0, regs.pop())
    op = re.sub(r"e\d+_v$", "e_v", op)
    return register(ret), "TH_" + op.upper(), config(t), avl, regs, old, flags


def generate(headers, inc):
    recipes, decls, types = {}, [], set()
    for name, alias, ret, args in signatures():
        info = recipe(name, ret, args)
        if not info:
            continue
        rc, opcode, mode, avl, regs, old, flags = info
        pseudo = "PseudoXTVAPI_" + ("TIED_" if old >= 0 else "") + rc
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
        print(*decls, "#endif", sep="\n", file=h)
    (inc / "XTVRecipes.inc").write_text("\n".join(recipes) + "\n")


if __name__ == "__main__":
    generate(*map(Path, sys.argv[1:]))
