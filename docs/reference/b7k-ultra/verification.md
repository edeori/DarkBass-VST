# B7K Ultra collection - verification (2026-10-09)

Two questions:
1. Is the collected material correct, and does it say what the
   [README](README.md) claims?
2. Is it interpretable enough to turn into DSP algorithms?

**Method**
- Files: every file was checked against [sources.json](sources.json) (hash,
  size, page count).
- Schematics: both were read at 600 dpi.
- Numerical check: the linear sub-circuits were solved numerically with a
  small nodal-analysis script, `Tools/Analysis/b7k_clone_mna.py`.
  - The op-amps are treated as ideal, and pots as two resistors.
  - The results were compared with the Ultra-Mod tables and the manual.

**Not covered:**
- No hardware measurement.
- The JFET and CMOS stages were only read, not simulated.

## 1. Integrity and README claims

| Check | Result |
|---|---|
| SHA-256, size, page count for all 7 files | **All match** the manifest |
| Primary schematic = PDF page 4, Ultra-Mod = page 3 | Correct (vector drawing; text is outlined, so not machine-readable) |
| Backup schematic: 1 page, "B7K", 2021-04-23 | Correct (embedded 3307×2557 raster, readable at full size) |
| Maelstrom schematic on PDF page 8, B3K-based | Correct ("based on Darkglass Microtubes B3K ... Vintage Microtubes") |
| Old Black Mirror doc p.6 "Schematic - Coming soon." | Correct |
| Manual "includes cabinet-simulation features" | **Wrong.** It is a Chrome print of the web manual page (Skia/PDF, 2024-09-03). It covers controls and specs only; there is no cab-sim content. Its disclaimer about "factory modes / 1176 / SSL" is generic Darkglass boilerplate, not B7K Ultra content. |

## 2. Is the clone schematic read correctly?

The clone and the manual give the same control set and terminal specs:
1 MΩ input (R1), 1 kΩ output (R47), Blend, Level, Drive, Grunt, Bass,
Treble, Lo-Mid and Hi-Mid. They differ in a few places:

| Ultra (manual) | Black Mirror VII clone |
|---|---|
| Master knob | absent |
| Attack: 3-way Boost / Flat / Cut | "Ultra-Hi": 2-way, C8 220 pF across R8 (boost) or to ground (cut) |
| Lo-Mid: 250 / 500 / 1k selectable | fixed (one capacitor) |
| Hi-Mid: 750 / 1.5k / 3k selectable | fixed (one capacitor) |

**Numerical cross-check:** the Ultra-Mod tables were produced by the clone
designers independently of our reading. Our model of the clone's mid stage
reproduces them:

| Hi-Mid wiper cap | Ultra-Mod table | Our model |
|---|---|---|
| 3300 pF | 1.55 kHz, 23 dB | 1546 Hz, +23.3 dB |
| 2200 pF | 1.9 kHz, 21 dB | 1903 Hz, +21.3 dB |
| 1000 pF | 2.8 kHz, 16.6 dB | 2816 Hz, +16.8 dB |
| 680 pF (stock) | 3.3 kHz, 14 dB | 3426 Hz, +14.5 dB |
| 500 pF | 4 kHz, 12.6 dB | 3980 Hz, +12.6 dB |

| Lo-Mid wiper cap | Ultra-Mod table | Our model |
|---|---|---|
| 22 nF | 340 Hz, 24 dB | 333 Hz, +26.1 dB |
| 10 nF | 500 Hz, 21 dB | 494 Hz, +23.0 dB |

Bass and Treble: ±11.3 / −11.8 dB at 100 Hz. That matches the manual's
"±12 dB @ 100 Hz". Treble is ±16 dB at 5 kHz, against "±12 dB @ 5 kHz" in
the manual.

**Conclusion:** the topology and values read from the drawing are
consistent. The mid-band boost range of the clone (up to ±26 dB at the
pot ends) is larger than the manual's ±12 dB. This is either a real
difference between the clone and the Ultra, or different pot ends and
tapers; it cannot be settled without a unit.

## 3. Disagreements between documents (do not merge blindly)

| Part | Primary schematic + BOM | Ultra-Mod page text | Backup B7K schematic |
|---|---|---|---|
| Lo-Mid wiper cap (C33 / C32) | 22 nF -> 333 Hz | "stock C33 = 10 nF, 500 Hz" | 2.2 nF -> 1057 Hz |
| Grunt switch | 4n7 always + (47n / none / 220n), SPDT On-Off-On | - | 4n7 always + (47n / 22n), 2-way |
| Attack / Ultra-Hi | 2-way | - | 2-way ("ULTRAHI") |

*Interpretation, not proven:* the three Lo-Mid values (≈333 Hz / 494 Hz /
1057 Hz) sit close to the Ultra's switchable 250 / 500 / 1k positions.
Each document seems to show a different switch position or revision,
rather than one being a misprint.

Grunt corner frequencies (series cap into R16 6k8 / virtual ground):

| Grunt setting | Coupling C | High-pass corner |
|---|---|---|
| 4n7 only | 4.7 nF | ≈5.0 kHz |
| 4n7 + 47n | 51.7 nF | ≈453 Hz |
| 4n7 + 220n (primary) | 224.7 nF | ≈104 Hz |
| 4n7 + 22n (backup) | 26.7 nF | ≈877 Hz |

The Obsidian notes reach the same readings independently: the Grunt
topology, C13 220n vs 22n, Drive 4-78×, and the 4049 supply resistor. They
label the Ultra-only features (3-way Attack, Master, mid-frequency sets) as
engineered `[ENG]` approximations fitted to their own captures. Those parts
are not schematic facts.

## 4. Can it be turned into algorithms? Yes - block by block

Signal flow of the clone, read from the primary schematic:

```text
IN -> 1M / 10k -> IC1A buffer --------------------------------------------+-> BLEND (clean)
        |                                                                 |
        +-> C2 1n / R4 100k (HP ≈145 Hz) -> JFET Q1 (J201, 3k3‖220n source)  |
            with Q2 (J201) bootstrapped active load (C4 22n)               |
        -> voicing net: R7 200k ‖ 3rd-order CR ladder (3×22n, 6k8, 22k)    |
        -> R8 470k, Attack/Ultra-Hi (C8 220p across R8 or to GND),        |
           R11 470k                                                       |
        -> IC2A non-inverting: 330k‖47p feedback, 3k3 + DRIVE(100k C) + 1k |
           -> gain 4.2×..77.7× (12-38 dB)                                 |
        -> GRUNT series cap bank -> R16 6k8, D1/D2 1N4148 rail clamps      |
        -> IC3A CD4049UBE inverter, 330k‖220p feedback (-48.5×, LP 2.2 kHz),
           VDD fed via 1 kΩ (R19) -> soft, supply-dependent clipping      |
        -> C15 2u2 -> IC2B buffer -> 680p / 100k / 33k / 22n shaping       |
        -> Sallen-Key LP 10.7 kHz (Q 0.46) -> Sallen-Key LP 3.3 kHz (Q 0.69)
           (-3 dB ≈ 3 kHz, -10 dB @ 5 kHz, -20 dB @ 8 kHz)                |
        -> LEVEL -> BLEND (dirty) <---------------------------------------+
-> IC5A/B (gain -2.2) -> Baxandall Bass/Treble -> Lo-Mid -> Hi-Mid -> IC6B -> OUT (1k) / XLR DI
```

| Block | Kind | Algorithmisable from the docs? |
|---|---|---|
| Input buffer, clean tap, blend, level | linear | **Yes**, trivially |
| Voicing net + Attack | linear, switched | **Yes.** Computed here: Ultra-Hi on lifts 3-8 kHz by +7 to +14 dB vs off. The net assumes a low-impedance drive from the JFET node; check it once the JFET stage is modelled. |
| Drive gain stage | linear | **Yes.** C-taper pot law needed for the knob mapping. |
| Grunt | linear, switched | **Yes.** Primary-schematic values are the ones to use; the backup differs. |
| Post-clip shaping + 2× Sallen-Key | linear | **Yes**, directly as biquads or state-space |
| 4-band Baxandall EQ | linear | **Yes.** Verified against the Ultra-Mod tables. Ultra mid frequencies need switched caps (values above). |
| JFET Q1/Q2 stage | **nonlinear** | Topology readable. Needs a J201 device model (square-law / Shichman-Hodges) and bias. Mild distortion; values present, parameters not. |
| CD4049UBE clipper | **nonlinear, the core** | Topology and feedback readable. Needs a CMOS inverter model (two-MOSFET or a fitted curve) **including the 1 kΩ supply resistor**: the rail sags, so the clip level depends on signal. This is the one block the documents cannot fully specify. It needs either a published device model or a measurement. |

## 5. What this means for BASSMVRK

- The material is correct and usable as a **B7K-style reference**. It is
  not proof of the Ultra's exact circuit: the README's own caveat stands.
- Enough is known to build a B7K-inspired MID engine as our own design:
  pre-emphasis (Attack) → gain → selectable low-cut (Grunt) → CMOS-style
  soft clip with supply sag → fixed 4th-order lowpass → clean blend. All
  the linear parts can be designed from the numbers above. The CMOS clip
  curve should be our own model, fitted to datasheet behaviour or our own
  measurements.
- Our EQ already sits after the band sum in BASSMVRK, which matches the
  B7K ordering: EQ after the blend.
- An exact Ultra clone is still blocked by the same unknowns as before: the
  hardware revision, the mid-switch capacitor values and a real
  measurement. The brief puts exact Darkglass cloning out of scope anyway.
