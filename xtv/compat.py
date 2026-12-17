# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
"""GCC declarations that cannot map to one legal C906 operation."""
import re


def width(t):
    return int(re.search(r"\d+", t)[0])


def indexed(name, ret, args, ctype):
    # Index offsets are in bytes. Truncating an index, or passing it to
    # vlxe at a different SEW, can silently reference another element.
    store = ret == "void"
    mask = args[0].startswith("b")
    ptr = next(i for i, t in enumerate(args) if t.endswith("*"))
    idx = args[ptr + 1]
    data = args[ptr + 2] if store else ret
    sew, mul, nf = map(int, re.fullmatch(r".(\d+)m(\d)(?:x(\d))?", data).groups("1"))
    count = 128 * mul // sew
    u = f"u{sew}m{mul}"
    shape = f"seg{nf}e{sew}" if nf > 1 else f"e{sew}"
    temp = ctype(data.split("m")[0])
    yield f"size_t __n = __riscv_vsetvl_e{sew}m{mul}(__a{len(args)-1});"
    yield f"uint{width(idx)}_t __offset[{count}];"
    yield f"__riscv_vse{width(idx)}_v_{idx}(__offset, __a{ptr+1}, __n);"
    yield f"{temp} __data[{count * nf}];"
    if store or ptr > int(mask):
        src = ptr + 2 if store else ptr - 1
        yield f"__riscv_vs{shape}_v_{data}(__data, __a{src}, __n);"
    if mask:
        yield f"uint{sew}_t __enabled[{count}];"
        yield f"{ctype(u)} __zero = __riscv_vmv_v_x_{u}(0, __n);"
        yield (f"__riscv_vse{sew}_v_{u}(__enabled, "
               f"__riscv_vmerge_vxm_{u}(__zero, 1, __a0, __n), __n);")
    yield "for (size_t __i = 0; __i < __n; ++__i) {"
    if mask:
        if not store and ptr == 1:
            yield (f"if (!__enabled[__i]) {{ __builtin_memset(__data + {nf} * __i, "
                   f"0, {nf} * sizeof({temp})); continue; }}")
        else:
            yield "if (!__enabled[__i]) continue;"
    const = "" if store else "const "
    addr = f"(({const}unsigned char *)__a{ptr}) + __offset[__i]"
    buf = f"__data + {nf} * __i"
    dst, src = (addr, buf) if store else (buf, addr)
    yield f"__builtin_memcpy({dst}, {src}, {nf} * sizeof({temp}));"
    yield "}"
    if not store:
        yield f"return __riscv_vl{shape}_v_{data}(__data, __n);"


def odd(name, ret, args, ctype):
    # Round toward zero, then jam an inexact finite result's low bit.
    # Comparing only enabled non-NaN lanes avoids touching masked sNaNs.
    src = args[-2]
    u = "u" + ret[1:]
    m = "b" + str(width(ret) // int(ret[-1]))
    pred = args[0].startswith("b")
    vl = f"__a{len(args)-1}"
    x = f"__a{len(args)-2}"
    prefix = ", ".join(f"__a{i}" for i in range(len(args)-1))
    policy = name.split(ret)[1]
    yield (f"{ctype(ret)} __r = __riscv_vfncvt_f_f_w_{ret}_rm{policy}"
           f"({prefix}, __RISCV_FRM_RTZ, {vl});")
    enable = "_m(__a0, " if pred else "("
    yield f"{ctype(src)} __w = __riscv_vfwcvt_f_f_v_{src}{enable}__r, {vl});"
    yield f"{ctype(m)} __valid = __riscv_vmfeq_vv_{src}_{m}{enable}{x}, {x}, {vl});"
    if pred:
        yield f"__valid = __riscv_vmand_mm_{m}(__valid, __a0, {vl});"
    yield (f"{ctype(m)} __diff = __riscv_vmfne_vv_{src}_{m}_mu"
           f"(__valid, __valid, __w, {x}, {vl});")
    yield f"{ctype(u)} __bits = __riscv_vreinterpret_v_{ret}_{u}(__r);"
    yield f"__bits = __riscv_vor_vx_{u}_mu(__diff, __bits, __bits, 1, {vl});"
    yield f"return __riscv_vreinterpret_v_{u}_{ret}(__bits);"


def wide(name, ret, args, ctype):
    # A wide m1 operand would need a fractional narrow LMUL. Widen the
    # scalar exactly and use a same-width vector operation instead.
    fp = ret.startswith("f")
    op = "sub" if "sub" in name else "add"
    scalar = len(args) - (3 if "_rm" in name else 2)
    value = f"__a{scalar}"
    if fp:
        # Widening an sNaN sets NV. Do it once if any lane participates,
        # and keep both widths in side-effecting vector operations so a
        # scalar cast cannot be speculated or folded away.
        vl = f"__a{len(args)-1}"
        active = (f"__riscv_vcpop_m_{args[0]}(__a0, {vl})"
                  if args[0].startswith("b") else vl)
        dst = ret.split("m")[0]
        yield (f"{ctype(dst)} __wide = {active} ? "
               f"__riscv_vfmv_f_s_{dst}m2_{dst}(__riscv_vfwcvt_f_f_v_{dst}m2("
               f"__riscv_vfmv_v_f_{args[scalar]}m1({value}, 1), 1)) : 0;")
        value = "__wide"
    prefix = "vf" + op + "_vf" if fp else "v" + op + "_vx"
    call = "__riscv_" + prefix + "_" + ret + name.split(ret)[1]
    params = [f"__a{i}" for i in range(len(args))]
    params[scalar] = f"({ctype(ret.split('m')[0])})({value})"
    if "_rm" in name:
        yield f"switch (__a{scalar+1}) {{"
        for rm in range(5):
            params[scalar+1] = str(rm)
            yield f"case {rm}: return {call}({', '.join(params)});"
        yield "default: __builtin_unreachable(); }"
    else:
        yield f"return {call}({', '.join(params)});"


def wrappers(name, alias, ret, args, ctype):
    impl = indexed if "ei" in name else odd if "_rod_" in name else wide
    params = ", ".join(f"{ctype(t)} __a{i}" for i, t in enumerate(args))
    for spelling in (name, alias):
        if spelling == "-":
            continue
        attr = "__always_inline__, __nodebug__"
        if spelling == alias:
            attr += ", __overloadable__"
        if "_rm" in name:
            arg = f"__a{len(args)-2}"
            attr += (f', __diagnose_if__(!__builtin_constant_p({arg}) || {arg} > 4, '
                     '"FRM must be a constant between 0 and 4", "error")')
        yield f"static inline {ctype(ret)} __riscv_{spelling}({params}) __attribute__(({attr})) {{"
        if spelling == name or "_rm" in name:
            yield from impl(name, ret, args, ctype)
        else:
            prefix = "" if ret == "void" else "return "
            argv = ", ".join(f"__a{i}" for i in range(len(args)))
            yield f"{prefix}__riscv_{name}({argv});"
        yield "}"
