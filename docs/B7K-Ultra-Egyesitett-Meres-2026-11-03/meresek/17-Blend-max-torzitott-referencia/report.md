# Hardware measurement: Blend visszaállítása és torzított ismétlés

Status: recorded; interpretation remains subject to the checks below.

Type: exploratory hardware / offline-plugin comparison using a deterministic 2.6-second guarded noise probe, output peak at most -36 dBFS. This is NOT a sweep, stepped-sine, THD, calibrated transfer-function or full nonlinear characterization measurement.

The hardware path includes the DAC, reamp, pedal and ADC. Absolute analog level calibration and gain normalization were not performed. Physical knobs are operator-confirmed, not sensed; normalized plugin values are not calibrated physical-knob equivalents. Compare actual parameter snapshots rather than assuming title equivalence. Attack/Grunt have no verified matching plugin control. Residual alone is not a model-quality score.

Timing: hardware latency is removed using the fresh bypass result; candidate latency is removed by the offline host. See manifest.json for alignment method, route, rate, buffer, capture completion and xrun/error fields. Treat unreliable alignment, clipping and changed routing as limitations, not DSP mismatch evidence.


## Operator review / exclusions

```json
null
```

## Requested step, confirmed physical settings, plugin parameters and capture provenance

```json
{
  "schemaVersion": 1,
  "workflowId": "19eac26ad52140728c5368530a58f653",
  "createdUtc": "2026-11-03T20:01:07Z",
  "device": "Scarlett 2i2 USB",
  "driver": "CoreAudio",
  "inputChannel": 2,
  "outputChannel": 1,
  "inputName": "2: Input 2",
  "outputName": "1: Output 1",
  "sampleRate": 48000.0,
  "blockSize": 256,
  "outputPeakDbFS": -36,
  "profile": "B7K drive / DarkBass",
  "measurementMode": 3,
  "scenarioRevision": "b94727ae30754dcd9c450efb31c16146",
  "scenarioStep": {
    "id": "13",
    "title": "Blend visszaállítása és torzított ismétlés",
    "mode": 3,
    "settings": "PREAMP / EQ BEKAPCSOLVA; TORZÍTÁS BEKAPCSOLVA. Bass, Low Mid, High Mid, Treble középállás; Low Mid frekvencia 500 Hz; High Mid frekvencia 1,5 kHz; Blend maximum; Drive 12 óra; Level középállás; Master 9 óra; Attack FLAT; Grunt FLAT. Scarlett/DACCAPO gain és routing változatlan. Csak a Blend tér vissza maximumra; igazold vissza.",
    "reason": "A Blend-hatás visszafordíthatóságának és a torzított állapot ismételhetőségének ellenőrzése.",
    "expected": "A 11. lépéshez közeli eredmény várható. Ha az ismétlési eltérés összemérhető a Blend hatásával, annak nagysága nem tekinthető megbízhatóan meghatározottnak. Klippelés vagy bizonytalan illesztés esetén állj meg.",
    "stimulus": "guarded_noise_2.6s_-36dBFS",
    "parameters": [
      {
        "name": "Drive",
        "value": 0.5
      }
    ]
  },
  "operatorInstructionsVersion": 2,
  "requestedSettings": "Blend visszaállítása és torzított ismétlés\n\nPEDÁL: az utasítás eltér az előző tervlépéstől; ellenőrizd a lent kért állásokat.\nTEENDŐ A TERV SZERINT: Csak a Blend tér vissza maximumra; igazold vissza.\nPRÓBAJEL: ugyanaz a 2,6 s zajpróba, −36 dBFS csúcs; nem másik hangminta.\nPLUGIN VÁLTOZÁS (automatikus, 0–1): Blend: 0.50 → 1.00\n\nKÉRT PEDÁLÁLLÁSOK\nPREAMP / EQ: BEKAPCSOLVA • TORZÍTÁS: BEKAPCSOLVA\nPREAMP / EQ BEKAPCSOLVA; TORZÍTÁS BEKAPCSOLVA. Bass, Low Mid, High Mid, Treble középállás; Low Mid frekvencia 500 Hz; High Mid frekvencia 1,5 kHz; Blend maximum; Drive 12 óra; Level középállás; Master 9 óra; Attack FLAT; Grunt FLAT. Scarlett/DACCAPO gain és routing változatlan. Csak a Blend tér vissza maximumra; igazold vissza.\n\nMIÉRT MÉRÜNK: A Blend-hatás visszafordíthatóságának és a torzított állapot ismételhetőségének ellenőrzése.\nÉRTÉKELÉS: A 11. lépéshez közeli eredmény várható. Ha az ismétlési eltérés összemérhető a Blend hatásával, annak nagysága nem tekinthető megbízhatóan meghatározottnak. Klippelés vagy bizonytalan illesztés esetén állj meg.\n\nCsak az eltéréseket írd be; egyező beállításoknál a mező üresen maradhat. Igazold vissza az állásokat, majd indítsd a mérést. Folytatáskor vagy eltérés után a teljes kért állapotot ellenőrizd; az összevetés az előző TERVLÉPÉSHEZ tartozik, nem érzékeli a fizikai potmétereket.",
  "operatorNotes": "",
  "operatorConfirmedRequestedSettingsExactly": true,
  "operatorPhysicalSettings": "A kezelő visszaigazolta: pontosan a kért pedálállások, eltérés nélkül.\nPREAMP / EQ BEKAPCSOLVA; TORZÍTÁS BEKAPCSOLVA. Bass, Low Mid, High Mid, Treble középállás; Low Mid frekvencia 500 Hz; High Mid frekvencia 1,5 kHz; Blend maximum; Drive 12 óra; Level középállás; Master 9 óra; Attack FLAT; Grunt FLAT. Scarlett/DACCAPO gain és routing változatlan. Csak a Blend tér vissza maximumra; igazold vissza.",
  "pluginParameters": [
    {
      "id": "3016415",
      "name": "Bass",
      "normalizedValue": 0.5
    },
    {
      "id": "93823057",
      "name": "Blend",
      "normalizedValue": 1.0
    },
    {
      "id": "95852938",
      "name": "Drive",
      "normalizedValue": 0.5
    },
    {
      "id": "102865796",
      "name": "Level",
      "normalizedValue": 0.5
    },
    {
      "id": "119674952",
      "name": "High Mid Frequency",
      "normalizedValue": 0.5
    },
    {
      "id": "356822749",
      "name": "Low Mid",
      "normalizedValue": 0.5
    },
    {
      "id": "462557739",
      "name": "High Mid",
      "normalizedValue": 0.5
    },
    {
      "id": "773352680",
      "name": "Bypass",
      "normalizedValue": 0.0
    },
    {
      "id": "1281885780",
      "name": "Treble",
      "normalizedValue": 0.5
    },
    {
      "id": "1564195625",
      "name": "Character",
      "normalizedValue": 0.400000005960464
    },
    {
      "id": "1816769951",
      "name": "Distortion",
      "normalizedValue": 1.0
    },
    {
      "id": "1850080890",
      "name": "Low Mid Frequency",
      "normalizedValue": 0.5
    }
  ],
  "interfaceAndReampUnchangedConfirmed": true,
  "wiringConfirmed": true,
  "monitoringDisabledConfirmed": true,
  "bypassAndLowLevelsConfirmed": false,
  "requestedPedalStateConfirmed": true,
  "analogLevelCalibration": "not performed; physical knob positions are not measured",
  "initialXruns": 0,
  "finalXruns": 0,
  "capturedSamples": 124800,
  "deviceError": false,
  "status": "captured"
}
```

## Analysis summary (spectrum bins are in analysis_summary.json)

```json
{
  "schemaVersion": 1,
  "referenceRmsDbFS": -62.968884930489963,
  "candidateRmsDbFS": -54.031687168059996,
  "gainDifferenceDb": 8.937197762429967,
  "referencePeak": 0.006128311157227,
  "candidatePeak": 0.016642989590764,
  "referenceClipped": false,
  "candidateClipped": false,
  "candidateDelaySamples": 0,
  "alignmentCorrelation": 0.920633106206268,
  "alignmentReliable": true,
  "residualRmsDbFS": -57.324762021103197,
  "gainNormalization": "none",
  "alignmentMethod": "hardware shifted by fresh bypass delay; plugin reported latency removed by host; no active-signal auto alignment",
  "spectrumMethod": "4096-point Hann-windowed RMS-averaged magnitude; output spectrum, not transfer function",
  "caveat": "Residual is not a standalone quality score for nonlinear systems. Levels include configured tail. No fractional-sample/drift correction.",
  "absoluteLevelCalibration": false,
  "qualityScore": null
}
```

## Bypass calibration and route checks

```json
{
  "schemaVersion": 1,
  "workflowId": "19eac26ad52140728c5368530a58f653",
  "createdUtc": "2026-11-03T19:55:35Z",
  "device": "Scarlett 2i2 USB",
  "driver": "CoreAudio",
  "inputChannel": 2,
  "outputChannel": 1,
  "inputName": "2: Input 2",
  "outputName": "1: Output 1",
  "sampleRate": 48000.0,
  "blockSize": 256,
  "outputPeakDbFS": -36,
  "profile": "B7K full bypass",
  "measurementMode": 1,
  "scenarioRevision": "b94727ae30754dcd9c450efb31c16146",
  "scenarioStep": null,
  "operatorInstructionsVersion": 2,
  "requestedSettings": "Bekötési útmutató · 4 / 4 — Ellenőrzés\n\nVálaszd ki a Scarlettet, a kiküldő és a visszatérő fizikai csatornát. Jelöld be a három visszaigazolást, majd indítsd a tesztet. A korábban bevált beállításokat tartsd meg: Input 2 INST, gain kb. 12 óra; MONITOR közép; DACCAPO LEVEL kb. 9 óra, GND. A teljes pedál legyen kikapcsolva: preamp/EQ és torzítás KIKAPCSOLVA.\n\nA teszt 2,6 másodperc: kezdeti csend/zajmérés, két rövid próba (-36 dBFS digitális csúcs), majd csend. Minden más alkalmazáson belüli kimenet néma; nincs bemenet-visszacsatolás. A VÉSZLEÁLLÍTÁS azonnal leállítja a kimenetet. Magas bemeneti szintnél automatikusan leáll.\n\nA siker stabil, felismerhető visszatérő jelet jelent. Nem igazolja a kábelek fizikai azonosságát, az elektromos biztonságot vagy a Darkbasshoz szükséges abszolút jelszintet. Bármely kábel-, eszköz-, gain- vagy kapcsolóváltozás után új teszt kell.",
  "operatorNotes": "",
  "operatorConfirmedRequestedSettingsExactly": false,
  "operatorPhysicalSettings": "Full bypass; operator confirmed routing and low levels",
  "wiringConfirmed": true,
  "monitoringDisabledConfirmed": true,
  "bypassAndLowLevelsConfirmed": true,
  "requestedPedalStateConfirmed": true,
  "analogLevelCalibration": "not performed; physical knob positions are not measured",
  "initialXruns": 0,
  "finalXruns": 0,
  "capturedSamples": 124800,
  "deviceError": false,
  "status": "passed",
  "analysis": {
    "schemaVersion": 1,
    "passed": true,
    "noiseDbFS": -92.773725306785479,
    "signalDbFS": -52.245749038346148,
    "peakDbFS": -41.754028957700015,
    "snrDb": 40.527976268439332,
    "latencySamples": 740.0,
    "repeatDriftSamples": 0.0,
    "minimumCorrelation": 0.972294712155704,
    "issues": [],
    "scope": "Bypassed signal-path check only; not proof of physical wiring, electrical safety or absolute level calibration."
  }
}
```

## Offline render settings

```json
{
  "sampleRate": 48000.0,
  "blockSize": 256,
  "channels": 2,
  "tailSeconds": 0.0
}
```

## Plugin identity (full serialized state remains in manifest.json)

```json
{
  "plugin": "/Users/mothproduction/Library/Audio/Plug-Ins/Components/DarkBass.component",
  "descriptionXml": "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\r\n\r\n<PLUGIN name=\"DarkBass\" format=\"AudioUnit\" category=\"Effect\" manufacturer=\"Moth Production\"\r\n        version=\"0.1.0\" file=\"AudioUnit:Effects/aufx,Dkbs,Moth\" uniqueId=\"68717063\"\r\n        isInstrument=\"0\" fileTime=\"0\" infoUpdateTime=\"1a1a2ffeef5\" numInputs=\"2\"\r\n        numOutputs=\"2\" isShell=\"0\" hasARAExtension=\"0\" uid=\"68717063\"/>\r\n"
}
```

## Render diagnostics

```json
{
  "initialState": "YnBsaXN0MDDYAQIDBAUGBwgJCgsTFBUWF1xtYW51ZmFjdHVyZXJUZGF0YVxlbGVtZW50LW5hbWVXc3VidHlwZVd2ZXJzaW9uVHR5cGVfEA9qdWNlUGx1Z2luU3RhdGVUbmFtZRJNb3RoTxBsAAAAAAAAAAAAAAAMAC4G3z8AAAAFl6BRP1mZmgW2mYo/AAAABiGbhD8AAAAHIhhIPwAAABVErt0/AAAAG5ISKz8AAAAuGGzoAAAAAExoBlQ/AAAAXTu7KT7MzM1sSbWfP4AAAG5F/no/AAAA0gwNDhFRMVEy0Q8QUTBVSW5wdXTRDxJWT3V0cHV0EkRrYnMQABJhdWZ4TxECWVZDMiFQAgAAPD94bWwgdmVyc2lvbj0iMS4wIiBlbmNvZGluZz0iVVRGLTgiPz4gPERhcmtCYXNzU3RhdGU+PFBBUkFNIGlkPSJiYXNzIiB2YWx1ZT0iMS43ODgxMzkzNDMyNjE3MTllLTciLz48UEFSQU0gaWQ9ImJsZW5kIiB2YWx1ZT0iMS4wIi8+PFBBUkFNIGlkPSJieXBhc3MiIHZhbHVlPSIwLjAiLz48UEFSQU0gaWQ9ImNoYXJhY3RlciIgdmFsdWU9IjAuNDAwMDAwMDA1OTYwNDY0NSIvPjxQQVJBTSBpZD0iZGlzdG9ydGlvbl9lbmFibGVkIiB2YWx1ZT0iMS4wIi8+PFBBUkFNIGlkPSJkcml2ZSIgdmFsdWU9IjI0LjAiLz48UEFSQU0gaWQ9ImhpZ2hfbWlkIiB2YWx1ZT0iMS43ODgxMzkzNDMyNjE3MTllLTciLz48UEFSQU0gaWQ9ImhpZ2hfbWlkX2ZyZXF1ZW5jeSIgdmFsdWU9IjEuMCIvPjxQQVJBTSBpZD0ibGV2ZWwiIHZhbHVlPSItNS4zNjQ0MTgwMjk3ODUxNTZlLTciLz48UEFSQU0gaWQ9Imxvd19taWQiIHZhbHVlPSIxLjc4ODEzOTM0MzI2MTcxOWUtNyIvPjxQQVJBTSBpZD0ibG93X21pZF9mcmVxdWVuY3kiIHZhbHVlPSIxLjAiLz48UEFSQU0gaWQ9InRyZWJsZSIgdmFsdWU9IjEuNzg4MTM5MzQzMjYxNzE5ZS03Ii8+PC9EYXJrQmFzc1N0YXRlPgBYVW50aXRsZWQACAAZACYAKwA4AEAASABNAF8AZABpANgA3QDfAOEA5ADmAOwA7wD2APsA/QECA18AAAAAAAACAQAAAAAAAAAYAAAAAAAAAAAAAAAAAAADaA==",
  "metadata": {
    "pluginName": "DarkBass",
    "pluginFormat": "AudioUnit",
    "auxiliaryInputPolicy": "disabled where supported; otherwise enabled and zero-filled",
    "totalInputChannels": 2,
    "totalOutputChannels": 2,
    "pluginIdentifier": "AudioUnit:Effects/aufx,Dkbs,Moth",
    "pluginVersion": "0.1.0",
    "pluginId": "AudioUnit-DarkBass-2c30c971-68717063",
    "reportedLatencySamples": 6,
    "reportedTailSeconds": 0.2,
    "latencyCompensation": "removed reported leading latency; uncompensated capture in separate -raw.wav",
    "tailPolicy": "explicit user duration; may truncate longer/infinite tails",
    "channelMapping": "mono->stereo duplicate; stereo->mono arithmetic mean; otherwise identity"
  },
  "finalState": "YnBsaXN0MDDYAQIDBAUGBwgJCgsTFBUWF1xtYW51ZmFjdHVyZXJUZGF0YVxlbGVtZW50LW5hbWVXc3VidHlwZVd2ZXJzaW9uVHR5cGVfEA9qdWNlUGx1Z2luU3RhdGVUbmFtZRJNb3RoTxBsAAAAAAAAAAAAAAAMAC4G3z8AAAAFl6BRP1mZmgW2mYo/AAAABiGbhD8AAAAHIhhIPwAAABVErt0/AAAAG5ISKz8AAAAuGGzoAAAAAExoBlQ/AAAAXTu7KT7MzM1sSbWfP4AAAG5F/no/AAAA0gwNDhFRMVEy0Q8QUTBVSW5wdXTRDxJWT3V0cHV0EkRrYnMQABJhdWZ4TxECWVZDMiFQAgAAPD94bWwgdmVyc2lvbj0iMS4wIiBlbmNvZGluZz0iVVRGLTgiPz4gPERhcmtCYXNzU3RhdGU+PFBBUkFNIGlkPSJiYXNzIiB2YWx1ZT0iMS43ODgxMzkzNDMyNjE3MTllLTciLz48UEFSQU0gaWQ9ImJsZW5kIiB2YWx1ZT0iMS4wIi8+PFBBUkFNIGlkPSJieXBhc3MiIHZhbHVlPSIwLjAiLz48UEFSQU0gaWQ9ImNoYXJhY3RlciIgdmFsdWU9IjAuNDAwMDAwMDA1OTYwNDY0NSIvPjxQQVJBTSBpZD0iZGlzdG9ydGlvbl9lbmFibGVkIiB2YWx1ZT0iMS4wIi8+PFBBUkFNIGlkPSJkcml2ZSIgdmFsdWU9IjI0LjAiLz48UEFSQU0gaWQ9ImhpZ2hfbWlkIiB2YWx1ZT0iMS43ODgxMzkzNDMyNjE3MTllLTciLz48UEFSQU0gaWQ9ImhpZ2hfbWlkX2ZyZXF1ZW5jeSIgdmFsdWU9IjEuMCIvPjxQQVJBTSBpZD0ibGV2ZWwiIHZhbHVlPSItNS4zNjQ0MTgwMjk3ODUxNTZlLTciLz48UEFSQU0gaWQ9Imxvd19taWQiIHZhbHVlPSIxLjc4ODEzOTM0MzI2MTcxOWUtNyIvPjxQQVJBTSBpZD0ibG93X21pZF9mcmVxdWVuY3kiIHZhbHVlPSIxLjAiLz48UEFSQU0gaWQ9InRyZWJsZSIgdmFsdWU9IjEuNzg4MTM5MzQzMjYxNzE5ZS03Ii8+PC9EYXJrQmFzc1N0YXRlPgBYVW50aXRsZWQACAAZACYAKwA4AEAASABNAF8AZABpANgA3QDfAOEA5ADmAOwA7wD2APsA/QECA18AAAAAAAACAQAAAAAAAAAYAAAAAAAAAAAAAAAAAAADaA=="
}
```

## Artifacts and use for plugin development

- stimulus.wav: exact test input.
- reference-raw.wav: unaligned hardware capture.
- reference.wav: latency-corrected hardware signal.
- candidate.wav: latency-corrected plugin signal (left channel).
- residual.wav: plugin minus hardware.
- manifest.json: reproducibility settings, plugin serialized state, routing, physical settings and calibration.
- analysis_summary.json: exact metrics and spectrum bins; output spectra are not a measured transfer function.
- operator-review.json, when present: later corrections; these override original requested-state claims.

No plugin binary is bundled. Reproduction requires the matching installed binary, not just its name. Separate level/alignment errors from spectral/nonlinear hypotheses. Do not fit excluded captures or infer missing switch states. Treat historical references as potentially drifted when no new reference was captured. Specify further measurements needed before changing DSP, and validate any proposed change with independent captures.
