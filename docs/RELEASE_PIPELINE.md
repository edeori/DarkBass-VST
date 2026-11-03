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

## Verified first release — 2026-11-03

- Version **0.1.4**; trigger `ce8d9dc0ec21519dd5ffc2c478b6a3c24604c9e7`;
  compiled source `b1024542c72eb929448cb9abd4accc82c3815577`.
- [Build 41730958076](https://github.com/edeori/DarkBass-VST/actions/runs/41730958076):
  macOS and Windows passed all tests. PKG signature, notarization and stapling
  passed. Extracted AU/VST3/app binaries each contain arm64 and x86_64 and report
  0.1.4. Windows Defender: clean, scan exit 0, matching EXE hash.
- [Verify-only 41731466473](https://github.com/edeori/DarkBass-VST/actions/runs/41731466473):
  Latest successful build resolved to 41730958076, source/version metadata and
  both installers verified, **Publish verified installers skipped**.
- [Live publish 41732392800](https://github.com/edeori/DarkBass-VST/actions/runs/41732392800):
  explicitly selected build 41730958076, `verify_only=false`; live upload passed.
  Both URLs were previously 404. Downloaded both public installers and verified
  byte-level SHA-256 equality with the build artifacts.
- Shop: https://mothproduction.hu/shop — published/available, price 0 EUR,
  requires_license false, two direct download buttons, no checkout/activation.
  Hungarian and English descriptions and generated product image added.
  Only the DarkBass record and image changed; other live products were preserved.
- Live Shop backups:
  `/srv/mothproduction-web/.deploy-backups/darkbass-onboard-20261103T222629Z/`
  and `/srv/mothproduction-web/.deploy-backups/darkbass-publish-20261103T223906Z/`.

Public installer SHA-256:

- mac: `6aa286ea7fdb8ec2021e7f6389bca98ffb05eaedc42e9008fe137ca6cea7eb63` (37771666 bytes).
- windows: `6abcd5560386ea983f77f789444d259ed6c52101a90bed75955fa67454894a99` (11442600 bytes).

## Next release

Push the intended source changes to main. Build reserves a new patch version;
pull its bot commit before another local push. In Actions, run **Publish
installers** with **Latest successful build** (or the exact verified run ID).
Use `verify_only=true` for a dry run; use false to replace live installers.
Publish does not rebuild or change the version. After successful live publication,
update only DarkBass's Shop version to match the released artifact metadata.
Use `[skip ci]` on documentation-only commits that should not start another build.

Product art: [PNG](marketing/darkbass-product.png), generated with built-in
imagegen from the actual UI; [exact prompt and provenance](marketing/PRODUCT-IMAGE.md).
