"""Generate an independent scheduling model from the pinned A53 description."""
from pathlib import Path
import re
import sys

target = Path(sys.argv[1])
source = (target / 'AArch64SchedA53.td').read_text()
# A34, A35 and other CPUs use CortexA53Model too. Keep all their resource
# records and per-operand bypasses intact. Copy only the model's named defs.
names = re.findall(r'^def (\w+)\s*:', source, re.M)
if 'CortexA53Model' not in names or not source.rstrip().endswith('}'):
    raise SystemExit('Unrecognized A53 schedule')
isolated = re.sub(r'\b(' + '|'.join(names) + r')\b',
                  lambda m: m[0].replace('CortexA53', 'AX630C').replace('A53', 'AX630C'),
                  source)
# The measured FMLA form has an accumulator bypass, unlike the shared
# catch-all FP MAC rule. Leave the other widths on their original rule.
fma = '(instregex "^FML(A|S).*")'
if isolated.count(fma) != 1:
    raise SystemExit('Unrecognized A53 FMLA rule')
isolated = isolated.replace(fma, f'(sub {fma}, (instrs FMLAv4f32))')
rules = Path(__file__).with_name('ax630c.td').read_text()
(target / 'AArch64SchedAX630C.td').write_text(isolated.rstrip()[:-1] + rules + '\n}\n')
