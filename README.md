# DarkBass

Independent Moth Production bass effect, extracted from BASSMVRK's DARKMATTER
engine. Builds VST3, AU (macOS), and a Standalone application. The resizable pedal UI uses the supplied marble/moth plate and its top-view
knob, with metal footswitches adapted from WITCHMVRK.

## Build

Requires CMake 3.22+, a C++17 toolchain and JUCE 8.0.6 (automatically fetched).

```sh
./build.sh Release
./build.sh Debug --with-tests
./build.sh Release --with-tests --install-au
```

Matches the sibling plugin workflow: isolated CMake trees in
`build/cmake/release` and `build/cmake/debug`, with signed local artifacts in
`build/VST3`, `build/AU`, `build/Standalone`, and the preview tool in `build/Tools`.
Tests run with `--with-tests`; normal builds build the plugin formats and preview
tool. Set `BUILD_JOBS=4` to limit parallel compilation and
`JUCE_SOURCE_DIR=/absolute/path/to/JUCE` to reuse a checkout. Existing local
JUCE checkouts and the initial `build/CMakeCache.txt` are also reused.

On macOS, `--install-au` installs `DarkBass.component` into
`~/Library/Audio/Plug-Ins/Components`, verifies its local ad-hoc signature, and
runs Apple's `auval -v aufx Dkbs Moth`. A previous installed DarkBass AU is moved
to a unique `build/au-backup.*` directory before replacement. Other plugins and
DAW processes are untouched. Without this flag the script only stages builds.
The default architecture is the current machine's native architecture; this is
a local development build, not a signed/notarized distribution installer.

Direct CMake builds remain available with `-DDARKBASS_JUCE_PATH=...` if needed.

### Optional AAX Native build

AAX is disabled by default. On macOS or Windows, extract the Avid AAX SDK
outside this repository, then configure a separate build directory:

```sh
cmake -S . -B build/cmake/aax -DCMAKE_BUILD_TYPE=Release \
  -DDARKBASS_BUILD_AAX=ON \
  -DDARKBASS_AAX_SDK_PATH="/absolute/path/to/aax-sdk-2-10-0" \
  -DDARKBASS_BUILD_TESTS=OFF
cmake --build build/cmake/aax --config Release --target DarkBass_AAX --parallel 4
```

The bundle is generated at
`build/cmake/aax/DarkBass_artefacts/Release/AAX/DarkBass.aaxplugin`.
This direct CMake workflow does not install or package it. The existing
`build.sh` and release installers do not yet stage AAX builds.
Unsigned AAX builds require a developer build of Pro Tools; distribution to
normal Pro Tools installations requires PACE signing in addition to the
platform's signing requirements. Test loading, mono/stereo processing,
automation, session recall, bypass and latency compensation in Pro Tools
before distribution.

## Controls and UI

`DarkBassAudioProcessor::getValueTreeState()` exposes automatable, saved parameters
for the attached controls:

| ID | Control | Range | Default |
| --- | --- | --- | --- |
| `drive` | Drive | 0–48 | 24 |
| `character` | Character, fat to tight | 0–1 | 0.4 |
| `attack` | Distorted high-frequency voicing | Cut / Flat / Boost | Flat |
| `grunt` | Distorted low-frequency voicing | Cut / Flat / Boost | Flat |
| `blend` | Dry/wet blend | 0–1 | 0.85 |
| `level` | Output level (dB) | −24–24 | 0 |
| `bypass` | Latency-compensated bypass (right footswitch) | bool | false |
| `distortion_enabled` | Distortion (left footswitch) | bool | true |
| `bass` / `treble` | Low/high shelf gain, fitted 159 Hz / 566 Hz | −12–12 dB | 0 |
| `low_mid` / `high_mid` | Mid bell gain, fitted Q ≈ 0.43–0.49 | −12–12 dB | 0 |
| `low_mid_frequency` | Low mid switch | 250 / 500 / 1000 Hz | 500 Hz |
| `high_mid_frequency` | High mid switch | 750 / 1500 / 3000 Hz | 1500 Hz |

Drive retains BASSMVRK's mapping (`drive / 48` internally); it is not a literal
48 dB input gain. Character combines attack emphasis and grunt coupling as in
the source. Attack and Grunt are separate three-position switches below the EQ.
Click to cycle or drag; both affect only the distorted signal. Flat/Flat adds
no switch filtering and is restored for older sessions. Parameter IDs remain stable. Double-click a knob to reset it; drag to adjust,
or use the keyboard when focused. Click a mid-frequency switch to cycle, or
drag it. Footswitch LEDs show their saved enabled state.

## Extraction scope

The original engine, supporting math/filter classes, wet level matcher and
B7K analysis script are tracked in [the import manifest](docs/import-manifest.json),
including their SHA-256 hashes. Source: sibling `BASSMVRK-VST`, HEAD
`e990b4ac2ab9ca917862eebcffd84b04500177fe`, **working-tree snapshot including
uncommitted changes**, imported 2026-11-02. That source project was not modified.
The local B7K research documents are retained in `docs/reference/b7k-ultra`.

Signal path (0.1.3): 4x IIR oversampling → Attack/Grunt on the wet input →
pedal-calibrated DARKMATTER engine → fixed wet recovery gain → linear dry/wet
blend → downsampling → 5 Hz
DC blocker → four-band EQ → output gain. Parameter smoothing is 30 ms. The host bypass uses
an integer-delayed dry signal, keeps processing warm and preserves latency.
Supports mono and stereo; oversized host blocks are split without reallocating.

The wrapper extracts the distortion path for full-band operation. It omits
BASSMVRK's crossover, band compressor, band focus/tone processing, cabinet, pedals, CLEAN/SLAY
preamp and CLEAN-dependent sustain matching. Consequently this is not a render
of the complete BASSMVRK chain. Blend zero still traverses the oversampling and
DC blocker; use Bypass for a pure delayed dry path.

This is a B7K-inspired DARKMATTER implementation with empirical pedal voicing,
a JFET surrogate and CMOS approximation. The 0.1.3 calibration removes the
second upper-drive boost and extra mid recovery, widens output bandwidth and
replaces automatic wet matching with fixed gain. See
[the DI/DG calibration](docs/IMPERIUM-CALIBRATION.md) for matched-state evidence
and limits. Active-distortion presets change in sound and level. It does not claim
an exact hardware B7K Ultra recreation; the EQ uses RBJ shelves/bells with relative small-signal fits to the physical
pedal measurements, not a reconstruction of its Baxandall circuit.
See [the measurement analysis](docs/PEDAL-EQ-CALIBRATION.md) for fitted centres,
validation and limits. The mid switch labels remain the nominal pedal settings;
effective fitted centres differ. Existing EQ presets will sound different.
See the imported research notes for modelling limits.

## Validation

Tests preserve the original CMOS feedback, symmetry, gain, Sallen-Key,
Character and post-clip network checks. Processor tests cover 44.1/48/96 kHz,
mono/stereo, silence/hot inputs, deterministic initialization, block partitioning
(including oversized blocks), bypass latency, saved parameters and editor creation.
UI bindings, EQ response and automation, legacy state migration and the two
footswitch routing behaviors also have regression coverage. Listening validation
remains a follow-up.

Validation on 2026-11-02: macOS Release VST3/AU/Standalone builds succeeded
with JUCE 8.0.6; CTest passed (1 suite, 0 failures). The imported MNA analysis
script ran successfully, and all imported code/research files matched their
BASSMVRK working-tree counterparts byte-for-byte. No DAW audition was performed.

## Artwork and UI preview

The supplied sheet in `docs/ui` is embedded unchanged. The editor renders only
its left-hand plate and masks the middle, top-down knob at runtime; the other
knob views are not displayed. Layout coordinates use a 1248×1024 reference
canvas, default 936×768, with proportional resizing down to 624×512.

`Source/UI/PedalFootswitchButton.h`, `footswitch.png`, and the Oxanium/Barlow
fonts were copied from `WITCHMVRK-VST` (HEAD
`17c40c6b8f9083896dbca7fba2d6fd17b5d2dd5f`, local working tree). The footswitch
class is unchanged; the editor masks its source photograph's backdrop.
`Source/DSP/Biquad.h` originated in BASSMVRK and now also supports first-order
shelves for the measured Attack/Grunt voicing. Both sibling projects
remain untouched.

The left switch disables only the distortion mix, leaving EQ and Level active.
The right switch bypasses the entire chain with latency-compensated dry audio.
EQ gains and switched mid frequencies are smoothed over 30 ms. Old sessions
missing the new controls restore neutral EQ and enabled distortion.

```sh
build/Tools/DarkBassSnapshot build/ui-preview.png
build/Tools/DarkBassSnapshot build/ui-preview-small.png small
```

UI/EQ validation on 2026-11-02: VST3, AU and Standalone Release builds passed;
the full CTest suite passed. Native editor snapshots were inspected at 936×768
and 624×512. EQ centre/corner gains, stereo isolation, live parameter updates,
UI-to-host/host-to-UI bindings, new/legacy state restore, and footswitch routing
are covered. This validation does not substitute for a DAW listening test.

Local build/install validation (2026-11-02):
`./build.sh Release --with-tests --install-au` completed successfully on arm64.
All CTests passed; the installed AU passed strict code-signature verification
and Apple's Audio Unit validation (`AU VALIDATION SUCCEEDED`). The validation
log is saved to `build/au-validation-release.log`. On an initial discovery
failure the script restarts only the current user's AudioComponentRegistrar
and retries validation; it does not clear unrelated plugin caches or stop DAWs.

## macOS installer package

Run `./package.sh` to build and test Release and create
`build/Release/DarkBass-0.1.0.pkg` (the filename follows the CMake version).
The installer offers AU, VST3 and Standalone as separate choices, targeting
`/Library/Audio/Plug-Ins/Components`, `/Library/Audio/Plug-Ins/VST3` and
`/Applications/Moth Production`. Packaging does not install or publish it.

Developer ID signing and Apple notarization are enabled by default, using
Márton Ferenczi's Application/Installer identities (team `Y8272MS92K`) and the
existing `moth-notary` Keychain profile. No credentials are stored in the repo.
`CODESIGN_IDENTITY`, `INSTALLER_IDENTITY`, and `NOTARY_PROFILE` may override them.
Use `SKIP_NOTARIZATION=1 ./package.sh` only for a signed-only local package.
Apple acceptance, stapling and Gatekeeper assessment must pass before reporting
successful notarization. The notarization result is retained beside the package.
The package contains the current build architecture (arm64 on this machine).

Attack/Grunt use relative response fits to pedal captures 18–21, with flat
reference 17. In 0.1.3 these filters precede the nonlinear engine to also shape
saturation; this remains an empirical approximation of the switch circuits. Grunt Cut is provisional because its source
capture had unreliable alignment. See [switch calibration](docs/PEDAL-SWITCH-CALIBRATION.md).

## Free public release

DarkBass is available free from https://mothproduction.hu/shop, without activation
or a licence key. The shared GitHub pipeline builds notarized universal macOS
installers and Defender-checked Windows x64 installers. Builds and manual
publication are separate. See [release operations and verified runs](docs/RELEASE_PIPELINE.md).
