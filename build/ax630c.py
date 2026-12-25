"""Generate the AX630C scheduling model from the pinned Cortex-A53 description.

The processor and its units are a copy of the A53 model. The costs of the
instructions were measured on the chip and stand in ax630c.td.
"""
from pathlib import Path
import re
import sys

target = Path(sys.argv[1])
source = (target / 'AArch64SchedA53.td').read_text()
# A34, A35 and other CPUs use CortexA53Model too: it stays as it is.
header, start, _ = source.partition('let SchedModel = CortexA53Model in {\n')
units = re.findall(r'^def (A53Unit\w+) ', header, re.M)
if not start or len(units) != 7:
    raise SystemExit('Unrecognized A53 schedule')
model = re.sub(r'\b(?:Cortex)?A53(?=Model\b|Unit)', 'AX630C', header + start)
rules = Path(__file__).with_name('ax630c.td').read_text()
(target / 'AArch64SchedAX630C.td').write_text(model + '\n' + rules + '\n}\n')
