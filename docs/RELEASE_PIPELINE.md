# DarkBass release pipeline

Product ID: `darkbass`. Repository: `edeori/DarkBass-VST` (public).
Free product, no activation or licence key. Product/installer identity remains DarkBass.

- `Build installers`: default-branch pushes and manual dispatch; reserves the next
  CMake patch version and builds its exact bot commit. macOS universal Intel/Apple
  Silicon AU/VST3/Standalone PKG; Windows x64 VST3/Standalone EXE.
- `Publish installers`: manual only, default Latest successful build; supports a
  specific build ID. `verify_only=true` validates without changing public downloads.
- Shared pipeline pinned in `.github/workflows/release.yml` and `publish.yml`.
  Registration uses the existing shared Apple credentials and a DarkBass-scoped
  storage identity. No secrets are committed.
- macOS uses `package.sh` through `ci/package-mac.sh`; Developer ID signing,
  notarization and stapling are mandatory. Windows uses Inno Setup and static
  MSVC runtime; the shared workflow requires a clean Defender report matching
  the installer's SHA-256 before publication.
- Build and tests include the current Attack/Grunt and DI/DG-calibrated DSP work.
  Large local musical WAV references under `docs/example` stay outside Git;
  their hashes, state and analysis are tracked. No licensing module was added.

Stable destinations:

- https://download.mothproduction.hu/downloads/plugins/darkbass/mac/DarkBass.pkg
- https://download.mothproduction.hu/downloads/plugins/darkbass/win/DarkBass-Setup.exe

The Shop entry was initially hidden/unavailable until the first verified live
installers were uploaded. Subsequent build pushes do not automatically publish.
