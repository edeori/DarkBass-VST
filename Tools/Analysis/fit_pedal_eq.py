#!/usr/bin/env python3
"""Exploratory relative EQ fit; requires numpy/scipy. Never changes source captures.
Run from any directory. Output is JSON on stdout, including all capture QA/state.
Fits coherent transfer ratios, not raw output spectra or absolute chain gain.
"""
import argparse
import base64
import json
import pathlib
import plistlib
import xml.etree.ElementTree as ET

import numpy as np
from scipy import optimize, signal
from scipy.io import wavfile

ROOT = pathlib.Path(__file__).resolve().parents[2]


def response(f, fc, q, gain, kind):
    w = 2 * np.pi * fc / 48000
    c, a = np.cos(w), 10 ** (gain / 40)
    alpha = np.sin(w) / (2 * q)
    sq = 2 * np.sqrt(a) * alpha
    if kind == 'peak':
        b = [1 + alpha*a, -2*c, 1-alpha*a]
        den = [1+alpha/a, -2*c, 1-alpha/a]
    elif kind == 'low':
        b = [a*((a+1)-(a-1)*c+sq), 2*a*((a-1)-(a+1)*c), a*((a+1)-(a-1)*c-sq)]
        den = [(a+1)+(a-1)*c+sq, -2*((a-1)+(a+1)*c), (a+1)+(a-1)*c-sq]
    else:
        b = [a*((a+1)+(a-1)*c+sq), -2*a*((a-1)+(a+1)*c), a*((a+1)+(a-1)*c-sq)]
        den = [(a+1)-(a-1)*c+sq, 2*((a-1)-(a+1)*c), (a+1)-(a-1)*c-sq]
    return 20*np.log10(abs(signal.freqz(b, den, worN=f, fs=48000)[1]))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--dataset', type=pathlib.Path,
                        default=ROOT/'docs/B7K-Ultra-Egyesitett-Meres-2026-11-03')
    args = parser.parse_args()
    p = args.dataset
    index = json.loads((p/'index.json').read_text())
    data, audit, fits = {}, [], []
    for m in index['measurements']:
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
        _, cross = signal.csd(x, y, fs, nperseg=4096)
        h = cross/np.maximum(px, 1e-30)
        coherence = abs(cross)**2/np.maximum(px*py, 1e-30)
        data[m['id']] = h, coherence
        au = plistlib.loads(base64.b64decode(manifest['candidate']['state']))
        blob = au['jucePluginState']
        xml = ET.fromstring(blob[blob.index(b'<?xml'):].rstrip(b'\0'))
        hardware = manifest['hardware']
        audit.append(dict(id=m['id'], folder=m['folder'], calibration=m['calibrationFolder'],
                          reference=m.get('referenceMeasurementId'), timestamp=manifest['createdUtc'],
                          physicalSettings=hardware['operatorPhysicalSettings'],
                          pluginState={v.attrib['id']: float(v.attrib['value']) for v in xml},
                          clipped=summary['referenceClipped'], candidateClipped=summary['candidateClipped'],
                          referenceRmsDbFS=summary['referenceRmsDbFS'],
                          bypassAnalysis=manifest['bypassCheck']['analysis'],
                          deviceError=hardware['deviceError'], alignmentReliable=summary['alignmentReliable'],
                          correlation=summary['alignmentCorrelation'], gainDifferenceDb=summary['gainDifferenceDb'],
                          xruns=hardware['finalXruns']-hardware['initialXruns'],
                          coherenceQuantiles=np.quantile(coherence[(f>80)&(f<10000)], [.1,.5,.9]).tolist()))
    # Supplemental switch captures are evaluated against a flat capture to estimate
    # the whole bell; their authoritative switched reference is retained in audit.
    cases = [('02','03','low',100), ('04','03','peak',500), ('05','03','peak',250),
             ('06','03','peak',1000), ('08','07','peak',1500), ('09','07','peak',750),
             ('10','07','peak',3000), ('12','11','high',5000)]
    for mid, ref, kind, nominal in cases:
        h, c = data[mid]
        h0, c0 = data[ref]
        for identifier in (mid, ref):
            qa = next(a for a in audit if a['id'] == identifier)
            assert not qa['clipped'] and qa['alignmentReliable'] and qa['xruns'] == 0 and not qa['deviceError']
        mask = (f>=80)&(f<=10000)&(c>.9)&(c0>.9)
        ff = np.geomspace(90,9500,180)
        ff = ff[(ff>=f[mask].min())&(ff<=f[mask].max())]
        target = np.interp(ff, f[mask], 20*np.log10(abs(h[mask]/h0[mask])))
        # Gain and broadband offset are nuisance fit parameters: physical knob
        # position is not calibrated; cross-session drift must not become EQ gain.
        def predict(v):
            q = np.exp(v[1]) if kind == 'peak' else 2**-.5
            return response(ff, np.exp(v[0]), q, v[2], kind)+v[3]
        result = optimize.least_squares(lambda v: predict(v)-target,
                    [np.log(nominal), np.log(.707), 3.6, 0],
                    bounds=([np.log(40),np.log(.2),0,-2], [np.log(12000),np.log(4),12,2]),
                    loss='soft_l1', f_scale=.2)
        assert result.success
        v = result.x
        old = response(ff, nominal, 2**-.5, v[2], kind)+v[3]
        fits.append(dict(id=mid, flatReference=ref, kind=kind, nominalHz=nominal,
                         frequencyHz=float(np.exp(v[0])), q=float(np.exp(v[1]) if kind=='peak' else 2**-.5),
                         measuredGainDb=float(v[2]), nuisanceOffsetDb=float(v[3]),
                         oldShapeRmseDb=float(np.sqrt(np.mean((old-target)**2))),
                         fittedShapeRmseDb=float(np.sqrt(np.mean((predict(v)-target)**2))),
                         coherentBins=int(mask.sum())))
    print(json.dumps(dict(method='4096 Hann Welch H1; coherent (>0.9) relative responses; 90–9500 Hz log grid',
                          limits='Single low-level probe; no absolute calibration, cut/end-stop data or nonlinear identification. Cross-session drift unresolved. Errors are in-sample shape fits, not whole-plugin quality scores.',
                          audit=audit, fits=fits), indent=2, ensure_ascii=False))


if __name__ == '__main__':
    main()
