"""Measure the actual VST3 against unseen samples from each physical setting."""
import sys
import numpy as np
from pedalboard import load_plugin
from train import ids, load, test, esr
import json
from pathlib import Path

x, recordings, _ = load()
expected = json.loads((Path(__file__).parent/'metrics.json').read_text())
p = load_plugin(sys.argv[1])
for j, i in enumerate(ids):
    for mode in ('fir', 'model'):
        for name,value in dict(input_pad=1,capture=j/15,neural=float(mode=='model'),
                               output=.5,mix=1,bypass=0).items():
            p.parameters[name].raw_value=value
        a=p.process(x[:36000],48000,buffer_size=127,reset=True)
        b=p.process(x[:36000],48000,buffer_size=512,reset=True)
        assert np.isfinite(a).all() and np.max(np.abs(a-b))<1e-6
        score=float(esr(a[test],recordings[i][test]))
        predicted=expected['profiles'][str(i)][mode]
        print(i,mode,score,predicted,flush=True)
        assert abs(score-predicted)<1e-5
