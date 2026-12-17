# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
"""Emit one externally visible function per spelling for verified object builds."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "xtv"))
from generate import ctype, signatures

out = Path(sys.argv[1])
out.mkdir(exist_ok=True)
forms = []
for name, alias, ret, args in signatures():
    params = ", ".join(f"{ctype(t)} a{i}" for i, t in enumerate(args)) or "void"
    values = [f"a{i}" for i in range(len(args))]
    if name.startswith(("vget_", "vset_")):
        values[1] = "0"
    if "_rm" in name or name.startswith(("vsmul", "vnclip", "vssrl", "vssra")):
        values[-2] = "0u"
    for spelling in (name, alias):
        if spelling == "-":
            continue
        prefix = "" if ret == "void" else "return "
        forms.append(f"{ctype(ret)} check_{len(forms)}({params}) {{ "
                     f"{prefix}__riscv_{spelling}({', '.join(values)}); }}")
assert len(forms) == 70350
for i in range(0, len(forms), 1600):
    src = "#include <riscv_vector.h>\n" + "\n".join(forms[i:i+1600]) + "\n"
    (out / f"batch-{i:05}.c").write_text(src)
