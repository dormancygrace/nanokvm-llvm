# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
"""Check every chapter 15 mnemonic in each object configuration."""
from pathlib import Path
import re
import subprocess
import sys

expected = set(Path(__file__).with_name("c906.txt").read_text().lower().split())
assert len(expected) == 128
for lang in ("c", "c++"):
    for level in (0, 2):
        files = [f"{name}-{lang}-{level}.o" for name in
                 ("integer", "memory", "half", "sync", "cache")]
        dump = subprocess.check_output([sys.argv[1], "-d", "-M", "no-aliases", *files], text=True)
        ops = re.findall(r"^\s*[0-9a-f]+:\s+[0-9a-f]+\s+([\w.]+)", dump, re.M)
        missing = expected - {op.removeprefix("th.") for op in ops}
        if missing:
            sys.exit(f"{lang} O{level} missing {sorted(missing)}")
        print(f"{lang} O{level} verified {len(expected)} C906 extension mnemonics")
