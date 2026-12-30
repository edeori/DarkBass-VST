"""Fit a causal shared temporal network directly to the hardware captures."""

from pathlib import Path
import hashlib
import json
import numpy as np
import soundfile as sf
import torch
from torch import nn
from scipy.signal import correlate

root = Path(__file__).resolve().parent
data = root.parent / "docs/B7K-Ultra-Egyesitett-Meres-2026-11-03"
ids = [1, 2, 4, 5, 6, 8, 9, 10, 12, 14, 15, 16, 18, 19, 20, 21]
taps = 256
# All profiles use the same probe. Keep the time partitions identical for all
# profiles, discarding at least 256 samples between scored windows.
train, valid, test = slice(24512, 31500), slice(32012, 33500), slice(34012, 35800)


def esr(pred, truth):
    return ((pred - truth) ** 2).sum(0) / (truth**2).sum(0)


def load():
    records = json.loads((data / "index.json").read_text())["measurements"]
    assert [int(r["id"]) for r in records] == list(range(1, 22))
    ys, audit = {}, {}
    for rec in records:
        i = int(rec["id"])
        path = data / rec["folder"]
        meta = json.loads((path / "manifest.json").read_text())
        h = meta["hardware"]
        assert meta["reference"]["kind"] == "hardware" and rec["status"] == "included"
        assert h["requestedPedalStateConfirmed"] and h["wiringConfirmed"]
        assert h["interfaceAndReampUnchangedConfirmed"] and not h["deviceError"]
        assert h["finalXruns"] == h["initialXruns"] == 0 and h["status"] == "captured"
        assert (h["device"], h["inputChannel"], h["outputChannel"]) == (
            "Scarlett 2i2 USB",
            2,
            1,
        )

        def read(name):
            v, rate = sf.read(path / (name + ".wav"), dtype="float32")
            assert (
                rate == 48000
                and v.ndim == 1
                and np.isfinite(v).all()
                and abs(v).max() < 1
            )
            return v

        x, y = read("stimulus"), read("reference")
        if i == 1:
            probe = x
        assert np.array_equal(probe, x)
        assert np.array_equal(x[24000:36000], x[72000:84000])
        assert not np.any(x[36000:72000])
        assert meta["hardwareLatencyRemovedSamples"] == 740 and np.array_equal(
            read("reference-raw")[740:], y
        )
        ys[i] = y
        corr = correlate(y, x)
        peak = np.argmax(abs(corr))
        audit[i] = dict(
            lag=int(peak - len(x) + 1),
            peak=float(abs(y).max()),
            correlation=round(
                float(corr[peak] / np.linalg.norm(y) / np.linalg.norm(x)), 5
            ),
            active_vs_guard_dB=round(
                float(20 * np.log10(y[24512:35500].std() / y[:22000].std())), 2
            ),
            sha256=hashlib.sha256(y.tobytes()).hexdigest(),
        )
    # Reserve 13 and 17 entirely for repeatability checks.
    ys[1] = np.mean([ys[k] for k in (1, 3, 7, 11)], axis=0)
    return probe[: len(ys[1])], ys, audit


# Physical knob positions normalized to [0,1]. Switches use 0, .5, 1.
def position(i):
    p = [0.2, 0.4, 1, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, float(i >= 14)]
    if i in (2, 4, 5, 6, 8, 9, 10, 12):
        p[{2: 4, 4: 5, 5: 5, 6: 5, 8: 6, 9: 6, 10: 6, 12: 7}[i]] = 0.7
    if i in (5, 6, 9, 10):
        p[8 if i < 8 else 9] = float(i in (6, 10))
    if i >= 15:
        p[0] = 0.5
    if i == 16:
        p[2] = 0.5
    if i >= 18:
        p[10 if i < 20 else 11] = float(i in (19, 21))
    return p


def features(p):
    drive, character, blend, level, bass, lo, hi, treble, lf, hf, attack, grunt, on = p
    wet = blend * on

    def band(v, f):
        return [(v - 0.5) * 5 * float(f == s) for s in (0.5, 0, 1)]

    return [
        1,
        (bass - 0.5) * 5,
        *band(lo, lf),
        *band(hi, hf),
        (treble - 0.5) * 5,
        wet,
        wet * (drive - 0.5) / 0.3,
        4 * wet * (1 - blend),
        wet * (attack == 0),
        wet * (attack == 1),
        wet * (grunt == 0),
        wet * (grunt == 1),
    ]


def fit(x, ys, omit=None):
    torch.manual_seed(5150)
    design = torch.tensor([features(position(i)) for i in ids], dtype=torch.float32)
    keep = [j for j, i in enumerate(ids) if i != omit]
    # Remove the unobserved term. For frequency selectors estimate the centre
    # from the two equally spaced neighbours in log frequency, for Blend
    # omit the curvature term (use the physical clean/wet mix prior).
    if omit in (4, 8):
        j = ids.index(omit)
        design[j, j] = 0
        design[j, j + 1 : j + 3] = 0.5
    if omit == 16:
        design[ids.index(16), 11] = 0
    d = design[keep]
    y = torch.from_numpy(np.stack([ys[ids[j]] for j in keep], axis=1))
    y[train] = (y[train] + y[72512:79500]) * 0.5
    gain = y[train].square().mean(0).sqrt()
    scale = gain.mean()
    y = y / scale
    history = (
        torch.nn.functional.pad(torch.from_numpy(x) * 320, (taps - 1, 0))
        .unfold(0, taps, 1)
        .flip(1)
    )
    a = history[train].double()
    lin = torch.linalg.solve(
        a.T @ a + 10 * torch.eye(taps), a.T @ y[train].double()
    ).float()
    # Joint control-conditioned temporal model. Columns are effects of
    # controls and their interactions, never a bank of preset predictions.
    skip = torch.linalg.pinv(d) @ lin.T
    base = history @ skip.T
    hidden = nn.Linear(48, 24)
    readout = nn.Linear(24, 16, bias=False)
    correction = nn.Linear(48, 16, bias=False)
    nn.init.zeros_(correction.weight)
    nn.init.zeros_(readout.weight)
    opt = torch.optim.AdamW(
        [*hidden.parameters(), *readout.parameters(), *correction.parameters()],
        lr=0.001,
    )

    def predict(i):
        u = history[i, :48]
        return (
            base[i] + correction(u) + readout(hidden(u).tanh() - hidden.bias.tanh())
        ) @ d.T

    best = float("inf")
    for epoch in range(60):
        for batch in torch.randperm(train.stop - train.start).split(1024):
            i = batch + train.start
            loss = ((predict(i) - y[i]) * scale / gain).square().mean()
            opt.zero_grad()
            loss.backward()
            opt.step()
        with torch.no_grad():
            score = float(esr(predict(valid), y[valid]).mean())
            if score < best:
                best = score
                saved = [
                    p.detach().clone()
                    for p in (
                        hidden.weight,
                        hidden.bias,
                        readout.weight,
                        correction.weight,
                    )
                ]
                chosen = epoch
    wt, bias, out, delta = saved
    skip[:, :48] += delta
    pred = (
        (
            history @ skip.T
            + ((history[:, :48] @ wt.T + bias).tanh() - bias.tanh()) @ out.T
        )
        @ design.T
        * scale
    )
    return (
        chosen,
        pred,
        base @ design.T * scale,
        [
            ("hidden", wt),
            ("bias", bias),
            ("output", out * scale),
            ("skip", skip * scale),
        ],
    )


def main():
    torch.set_num_threads(2)
    x, ys, audit = load()
    metrics = dict(
        probe=hashlib.sha256(x.tobytes()).hexdigest(),
        audit=audit,
        profiles={},
        held_out={},
    )
    for i in (4, 8, 16):
        _, pred, base, _ = fit(x, ys, i)
        j = ids.index(i)

        def error(z):
            return float(esr(z[test].numpy(), ys[i][test]))

        metrics["held_out"][i] = dict(
            model=error(pred[:, j]),
            fir=error(base[:, j]),
            nearest=error(pred[:, ids.index({4: 5, 8: 9, 16: 15}[i])]),
        )
        print(i, metrics["held_out"][i], flush=True)
    metrics["epoch"], pred, base, weights = fit(x, ys)
    for j, i in enumerate(ids):
        row = dict(
            fir=float(esr(base[test, j].numpy(), ys[i][test])),
            model=float(esr(pred[test, j].numpy(), ys[i][test])),
            controls=position(i),
        )
        if i in (1, 15):
            repeat = ys[13 if i == 1 else 17]
            row["repeat_esr"] = float(esr(pred[test, j].numpy(), repeat[test]))
        metrics["profiles"][i] = row
        print(i, row)
    (root / "metrics.json").write_text(json.dumps(metrics, indent=2) + "\n")
    with (root / "DarkBassNeural/Weights.hpp").open("w") as f:
        print(
            "// Generated from physical captures by Neural/train.py.\n#pragma once\nnamespace db {",
            file=f,
        )
        for key, z in weights:
            print("inline constexpr float " + key + "[] = {", file=f)
            for chunk in z.reshape(-1).split(8):
                print("  " + ", ".join(f"{v:.8e}f" for v in chunk) + ",", file=f)
            print("};", file=f)
        print("}", file=f)
    # External fixture for the independent native prediction check. Never packaged.
    import os

    if "DARKBASS_PARITY" in os.environ:
        with open(os.environ["DARKBASS_PARITY"], "wb") as f:
            np.asarray([position(i) for i in ids], dtype="<f4").tofile(f)
            np.column_stack((x, pred.numpy())).astype("<f4").tofile(f)


if __name__ == "__main__":
    main()
