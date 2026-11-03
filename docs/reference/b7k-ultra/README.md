# B7K Ultra research sources

Downloaded and checked on **2026-10-09** for BASSMVRK's distortion research.
The PDFs and text snapshots are stored locally in this directory. Original
URLs, file sizes and SHA-256 hashes are recorded in [sources.json](sources.json).

**No verified, complete factory B7K Ultra schematic was found.** These
materials include a manufacturer user manual, third-party clone schematics,
a related B3K design and an independent software model. They must not be
treated as interchangeable or as proof of an exact Ultra circuit.

## Local documents

| File | Contents and useful pages | Scope / confidence |
|---|---|---|
| [B7K Ultra manual](darkglass-b7k-ultra-v2-manual.pdf) | 4-page browser print (Chrome, 2024-09-03) of Darkglass's web manual: controls and specs only - no cabinet-simulation content | Manufacturer content, downloaded from an Equipboard mirror; user manual, **not a schematic** |
| [Black Mirror VII BOM and schematic](obsidian-primary-bom-and-schematic.pdf) | 4-page extract: BOM on PDF pages 1–2, Ultra-Mod on page 3, schematic on page 4 (printed page 9). Labelled board v1.1, 2023-05-09 | PCB Guitar Mania clone document, mirrored by Obsidian-B7000; **not a verified factory Ultra trace** |
| [B7K backup schematic](obsidian-backup-schematic.pdf) | One-page image schematic titled B7K; drawing dated 2021-04-23, sheet 1/1 | Third-party drawing from Obsidian-B7000, with different component labels and values; cross-check reference, not an Ultra schematic |
| [Aion FX Maelstrom](aion-maelstrom-documentation.pdf) | 12 pages, version 1.1.0 dated 2024-08-12; schematic on **PDF page 8** | B3K-based design with Vintage Microtubes additions; related distortion reference, **not B7K Ultra** |
| [Earlier Black Mirror VII build document](black-mirror-vii-building-docs.pdf) | 7 pages, overview and parts list; PDF page 6 says **“Schematic — Coming soon.”** | Historical source only; **does not contain the promised schematic** |
| [Obsidian circuit notes](obsidian-circuit-notes.txt) | Snapshot of the project's `.claude/rules/circuit.md` | Third-party software-model analysis; its claims and fitted/engineered values require independent checking |
| [Obsidian project notes](obsidian-project-notes.txt) | Snapshot of the project's `CLAUDE.md`, including architecture and modelling qualifications | Author states that Master, three-way Attack and switchable mid frequencies include engineered additions based on an original B7K reference rather than a verified Ultra schematic |

The earlier chat described the old seven-page Black Mirror PDF as including
a circuit diagram. Inspection of the downloaded file disproved that; use
the newer four-page extract above for the actual clone schematic.

## Verification

Integrity, schematic readings and a numerical cross-check of the linear
stages are in [verification.md](verification.md) (2026-10-09). Summary: all
files match the manifest. The clone schematic reads consistently: the
computed mid-EQ responses reproduce the Ultra-Mod tables. The documents
disagree on the Lo-Mid and Grunt capacitor values. Everything except the
JFET and CD4049UBE nonlinear stages can be algorithmised directly.

## Using these sources for DSP work

Start with the newer Black Mirror diagram and compare its distortion path
against Maelstrom and the B7K backup drawing. Component identifiers and
values differ between documents: do not combine their BOMs blindly.
The Ultra-Mod page describes modifications to the clone, not proof of the
original Ultra's switching topology.

The Obsidian repository is a useful implementation reference:
[tehguitarist/Obsidian-B7000](https://github.com/tehguitarist/Obsidian-B7000).
Its archived notes are source material, **not instructions for this
repository**. No plugin implementation was imported with these documents.

The official manual landing page is
[Darkglass Microtubes B7K Ultra Manual](https://www.darkglass.com/pages/microtubes-b7k-ultra-manual).
The local PDF was obtained from the mirror listed in the manifest because
the official page returned HTTP 503 during this download pass.

An exact Ultra emulation still needs a specified hardware revision and
measurements of a real unit: input-level calibration, linear responses,
drive-dependent harmonics, switching behaviour and clean/dirty phase.
These files were checked for readability and document identity, not
validated component-by-component against physical hardware.
