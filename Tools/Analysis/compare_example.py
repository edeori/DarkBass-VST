#!/usr/bin/env python3
"""Compare full-length, latency-compensated renders against the supplied DG.
Requires numpy/scipy. Spectral/envelope metrics, not a nonlinear null-test score.
Usage: compare_example.py before.wav after.wav [--output report.json]
"""
import argparse
import hashlib
import json
from pathlib import Path
import numpy as np
from scipy import signal
from scipy.io import wavfile

ROOT = Path(__file__).resolve().parents[2]


def read(path):
    fs, data = wavfile.read(path)
    scale = float(2**31) if data.dtype == np.int32 else 1.0
    assert data.ndim == 2 and data.shape[1] == 2
    return fs, data[:,0].astype(float)/scale


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('before', type=Path)
    parser.add_argument('after', type=Path)
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    dg = ROOT/'docs/example/Imperium - bass DG.wav'
    di = ROOT/'docs/example/Imperium - bass DI.wav'
    fs, reference = read(dg)
    edges = np.geomspace(70,6500,29)
    def bands(x):
        f,p = signal.welch(x,fs,nperseg=8192)
        return np.array([10*np.log10(max(np.sum(p[(f>=a)&(f<b)]),1e-20))
                         for a,b in zip(edges[:-1],edges[1:])])
    def frames(x):
        n = len(x)//(fs//10)
        return 20*np.log10(np.sqrt(np.mean(x[:n*(fs//10)].reshape(n,fs//10)**2,axis=1))+1e-12)
    all_rows, peaks = {}, {}
    for name,path in [('before',args.before),('after',args.after)]:
        rate,audio = read(path)
        assert rate == fs and len(audio) == len(reference) and np.all(np.isfinite(audio))
        peaks[name] = dict(peak=float(np.max(abs(audio))),overFullScaleSamples=int(np.sum(abs(audio)>1)))
        rows = []
        for start in [5,20,60,100,140,200,240]:
            x = audio[start*fs:(start+12)*fs]
            y = reference[start*fs:(start+12)*fs]
            delta = bands(x)-bands(y)
            envelope = frames(x)-frames(y)
            rows.append(dict(startSeconds=start,durationSeconds=12,role='fit' if start==20 else 'held-out',
                             shapeErrorDb=float(np.std(delta)),
                             rmsDifferenceDb=float(10*np.log10(np.mean(x*x)/np.mean(y*y))),
                             envelopeShapeErrorDb=float(np.std(envelope[frames(y)>-60]))))
        all_rows[name] = rows
    improvements = [1-a['shapeErrorDb']/b['shapeErrorDb']
                    for a,b in zip(all_rows['after'],all_rows['before'])]
    def sha(path):
        return hashlib.sha256(path.read_bytes()).hexdigest()
    report = dict(method='28 log-spaced 70–6500 Hz bands, 8192-point Hann/Welch, scalar gain removed per excerpt; envelope = 100 ms RMS dB, DG frames above -60 dBFS, scalar gain removed',
                  limits='Same recording and hardware setting; held-out time excerpts, not independent instruments/settings. Hardware phase/delay not nulled. Raw amplitude metrics include recording-chain gain. No listening result claimed.',
                  sourceSha256={'DI':sha(di),'DG':sha(dg),'state':sha(ROOT/'docs/analysis/imperium-host-state.xml')},
                  rendersSha256={'before':sha(args.before),'after':sha(args.after)},
                  results=all_rows,peaks=peaks,shapeImprovementFraction=improvements,
                  acceptance=dict(everyExcerptImprovesAtLeast35Percent=all(v>=.35 for v in improvements),
                                  meanEnvelopeErrorImproves=np.mean([v['envelopeShapeErrorDb'] for v in all_rows['after']]) < np.mean([v['envelopeShapeErrorDb'] for v in all_rows['before']]),
                                  noRenderedFullScaleOvers=peaks['after']['overFullScaleSamples']==0))
    report['acceptance']={k:bool(v) for k,v in report['acceptance'].items()}
    text = json.dumps(report,indent=2)
    if args.output:
        args.output.write_text(text+'\n')
    else:
        print(text)
    if not all(report['acceptance'].values()):
        raise SystemExit('One or more comparison criteria failed; inspect the report.')


if __name__ == '__main__':
    main()
