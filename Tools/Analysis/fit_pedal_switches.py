#!/usr/bin/env python3
"""Relative Attack/Grunt output voicing fit, not a nonlinear circuit identification.
Requires numpy/scipy. Prints JSON; never modifies the measurement package.
"""
import argparse
import json
import pathlib
import numpy as np
from scipy import optimize, signal
from scipy.io import wavfile

ROOT = pathlib.Path(__file__).resolve().parents[2]


def shelf_db(f, fc, gain_db, high):
    gain = 10**(gain_db/20)
    w = 2*48000*np.tan(np.pi*fc/48000)
    s = 2j*48000*np.tan(np.pi*f/48000)
    h = (gain*(s+w/np.sqrt(gain))/(s+w*np.sqrt(gain)) if high
         else (s+w*np.sqrt(gain))/(s+w/np.sqrt(gain)))
    return 20*np.log10(abs(h))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--dataset', type=pathlib.Path,
                        default=ROOT/'docs/B7K-Ultra-Egyesitett-Meres-2026-11-03')
    p = parser.parse_args().dataset
    index = {m['id']: m for m in json.loads((p/'index.json').read_text())['measurements']}
    data, audit, fits = {}, [], []
    for identifier in ('17','18','19','20','21'):
        m = index[identifier]
        d = p/m['folder']
        manifest = json.loads((d/'manifest.json').read_text())
        summary = json.loads((d/'analysis_summary.json').read_text())
        fs, x = wavfile.read(d/'stimulus.wav')
        fy, y = wavfile.read(d/'reference.wav')
        assert fs == fy == 48000 and x.ndim == y.ndim == 1
        assert np.issubdtype(x.dtype, np.floating) and np.issubdtype(y.dtype, np.floating)
        count = min(len(x), len(y))
        x, y = x[:count].astype(float), y[:count].astype(float)
        f, px = signal.welch(x, fs, nperseg=4096)
        _, py = signal.welch(y, fs, nperseg=4096)
        _, xy = signal.csd(x, y, fs, nperseg=4096)
        data[identifier] = xy/np.maximum(px, 1e-30), abs(xy)**2/np.maximum(px*py, 1e-30)
        hw = manifest['hardware']
        assert not hw['deviceError'] and hw['finalXruns'] == hw['initialXruns']
        assert not summary['referenceClipped']
        if identifier != '17':
            assert m['referenceMeasurementId'] == '17'
        audit.append(dict(id=identifier, calibration=m['calibrationFolder'],
                          reference=m.get('referenceMeasurementId'), physicalSettings=hw['operatorPhysicalSettings'],
                          pluginParameters=hw['pluginParameters'], timestamp=manifest['createdUtc'],
                          originalAlignmentReliable=summary['alignmentReliable'],
                          originalCorrelation=summary['alignmentCorrelation'],
                          bypassAnalysis=manifest['bypassCheck']['analysis']))
    for identifier, name, high in [('18','Attack Cut',True),('19','Attack Boost',True),
                                    ('20','Grunt Boost',False),('21','Grunt Cut',False)]:
        h, c = data[identifier]
        h0, c0 = data['17']
        mask = (f>=80)&(f<=6000)&(c>.9)&(c0>.9)
        ff = np.geomspace(max(90,f[mask].min()),min(5800,f[mask].max()),160)
        target = np.interp(ff, f[mask], 20*np.log10(abs(h[mask]/h0[mask])))
        def residual(v):
            return shelf_db(ff, np.exp(v[0]), v[1], high)+v[2]-target
        result = optimize.least_squares(residual,[np.log(800),3,0],
                     bounds=([np.log(30),-24,-20],[np.log(12000),24,20]),loss='soft_l1',f_scale=.2)
        assert result.success
        v = result.x
        anchors = np.array([200,500,1000,3000,5000])
        fits.append(dict(id=identifier, control=name, frequencyHz=float(np.exp(v[0])),
                         shelfGainDb=float(v[1]), relativeOutputGainDb=float(v[2]),
                         fittedRmseDb=float(np.sqrt(np.mean(residual(v)**2))),
                         coherentBins=int(mask.sum()), anchorHz=anchors.tolist(),
                         anchorDb=np.interp(anchors,ff,target).tolist(),
                         provisional=identifier=='21'))
    print(json.dumps(dict(method='4096 Hann Welch H1 relative magnitude; >0.9 coherence in both captures; 90–5800 Hz log grid; robust first-order shelf + gain',
                          limitations='Cross-session drift unresolved. 21 original alignment unreliable: provisional spectral-only approximation, not timing recovery. Single low-level probe, no joint-switch or input-level validation. Flat refers to legacy plugin sound, not an absolute hardware calibration.',
                          audit=audit, fits=fits),indent=2,ensure_ascii=False))


if __name__ == '__main__':
    main()
