# Pedal project / Codex handoff

Treat this directory as ONE consolidated B7K Ultra measurement dataset. Read README.md, index.json and meresi-terv.json first. Do not search for additional exports or interpret the original workflows as separate tasks. The authoritative included list is index.json.measurements (21 records). The invalid old Bass capture has been removed; consolidated measurement 02 is the valid replacement.

Each included record gives an authoritative package-relative folder and calibrationFolder. Use referenceMeasurementId for the supplemental comparisons; these IDs refer to the consolidated list. Source workflow IDs, revision IDs, original step IDs and timestamps are retained solely for provenance. Source manifests and worker jobs have not been rewritten: their absolute paths may point to the acquisition machine or temporary jobs. Do not execute old jobs unchanged; reconstruct paths from this index.

1. Reconstruct actual physical settings and exact plugin parameters/state from each manifest and detailed report. Do not infer state from a folder title alone. Keep actual timestamps distinct from the logical order.
2. Inspect alignment, clipping, signal/noise, gain differences and correlation before using a comparison as DSP evidence. Included means captured and not operator-excluded, not a guarantee of measurement quality.
3. The probe is deterministic guarded noise, not a sine sweep/THD measurement. Absolute analog levels were not calibrated. Supplement references were reused across sessions; drift is unresolved. Do not claim full pedal characterization.
4. Bass measurement 02 is the valid replacement capture. Supplemental Low Mid, High Mid, Attack and Grunt comparisons explicitly point to earlier matching references. Plugin settings during switch probes were held at the reference settings, not verified equivalents of each hardware switch.
5. Derive concrete DSP hypotheses and verification tasks tied to consolidated IDs. Separate gain/routing/calibration issues from nonlinear or EQ behavior. Use the user's pedal repository and implementation request to guide code changes; this package contains evidence, not plugin source.

All WAVs are byte-identical to the source export. SHA256SUMS.json covers every other package file. The original two journals in provenance are historical snapshots, not the active combined index. No new physical measurement or mathematical averaging was performed during consolidation.
