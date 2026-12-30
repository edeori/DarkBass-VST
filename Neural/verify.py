"""Check actual native controls against the physical records and model export."""

import sys
import json
from pathlib import Path
import numpy as np
from pedalboard import load_plugin
from train import ids, load, test, esr, position

x, recordings, _ = load()
expected = json.loads((Path(__file__).parent / "metrics.json").read_text())
p = load_plugin(str(Path(sys.argv[1]).resolve()))
names = "drive character blend level bass lo_mid hi_mid treble low_mid_frequency high_mid_frequency attack grunt distortion".split()
assert set(p.parameters) == set(names + ["bypass"])


def render(values, block=127):
    for name, value in zip(names, values, strict=True):
        p.parameters[name].raw_value = value
    p.parameters["bypass"].raw_value = 0
    return p.process(x[:36000], 48000, buffer_size=block, reset=True)


for i in ids:
    a = render(position(i))
    b = render(position(i), 512)
    assert np.isfinite(a).all() and np.max(np.abs(a - b)) < 1e-6
    score = float(esr(a[test], recordings[i][test]))
    target = expected["profiles"][str(i)]["model"]
    print(i, score, target, flush=True)
    assert abs(score - target) < 1e-5

# Off-grid knob moves must affect audio even between measured settings.
for k, name in enumerate(names[:8]):
    values = position(15)
    values[2] = 0.75
    values[k] = 0.361
    a = render(values)
    values[k] = 0.362
    b = render(values)
    assert 0 < np.linalg.norm(a - b) < 0.05 * np.linalg.norm(a), name
