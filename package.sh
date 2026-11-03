#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT_DIR"

if [[ "${1:-}" == "--help" || "${1:-}" == "-h" ]]; then
  echo "Usage: ./package.sh"
  echo "Builds and tests Release, then creates build/Release/DarkBass-<version>.pkg."
  echo "Developer ID signing and notarization are enabled by default."
  echo "SKIP_NOTARIZATION=1 creates a signed-only package; identities/profile can be overridden."
  exit 0
fi
[[ $# == 0 ]] || { echo "Usage: ./package.sh" >&2; exit 2; }
[[ "$(uname -s)" == Darwin ]] || { echo "macOS packaging requires macOS." >&2; exit 2; }
CODESIGN_IDENTITY="${CODESIGN_IDENTITY:-Developer ID Application: Márton Ferenczi (Y8272MS92K)}"
INSTALLER_IDENTITY="${INSTALLER_IDENTITY:-Developer ID Installer: Márton Ferenczi (Y8272MS92K)}"
NOTARY_PROFILE="${NOTARY_PROFILE:-moth-notary}"

if [[ "${SKIP_NOTARIZATION:-0}" != 1 ]]; then
  if [[ -z "${CODESIGN_IDENTITY:-}" || -z "${INSTALLER_IDENTITY:-}" || -z "${NOTARY_PROFILE:-}" ]]; then
    echo "CODESIGN_IDENTITY, INSTALLER_IDENTITY and NOTARY_PROFILE are required for notarization." >&2
    exit 2
  fi
fi

PACKAGE_NAME="DarkBass"
VERSION="$(sed -nE 's/^project\(DarkBass VERSION ([0-9.]+).*/\1/p' CMakeLists.txt | head -n 1)"
IDENTIFIER_BASE="com.mothproduction.darkbass"

if [[ -z "$VERSION" ]]; then
  echo "Could not read the DarkBass version from CMakeLists.txt" >&2
  exit 2
fi

./build.sh Release --with-tests

RELEASE_DIR="build/Release"
WORK_DIR="$RELEASE_DIR/.package-work"
COMPONENTS_DIR="$WORK_DIR/components"
RESOURCES_DIR="$WORK_DIR/resources"
OUTPUT_PKG="$RELEASE_DIR/${PACKAGE_NAME}-${VERSION}.pkg"

APP_SOURCE="build/Standalone/DarkBass.app"
VST3_SOURCE="build/VST3/DarkBass.vst3"
AU_SOURCE="build/AU/DarkBass.component"

for path in "$APP_SOURCE" "$VST3_SOURCE" "$AU_SOURCE" "Installer/ReadMe.html"; do
  if [[ ! -e "$path" ]]; then
    echo "Missing package input: $path" >&2
    exit 3
  fi
done

rm -rf "$WORK_DIR"
mkdir -p "$COMPONENTS_DIR" "$RESOURCES_DIR"
cp "Installer/ReadMe.html" "$RESOURCES_DIR/ReadMe.html"

ENTITLEMENTS="$WORK_DIR/entitlements.plist"
cat > "$ENTITLEMENTS" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
    <key>com.apple.security.device.audio-input</key><true/>
</dict></plist>
PLIST

sign_bundle() {
  local bundle="$1"
  codesign --force --deep --options runtime --timestamp \
    --entitlements "$ENTITLEMENTS" --sign "$CODESIGN_IDENTITY" "$bundle"
  codesign --verify --deep --strict "$bundle"
}

component_plist() {
  local root="$1" output="$2"
  pkgbuild --analyze --root "$root" "$output"
  /usr/bin/python3 - "$output" <<'PYPLIST'
import plistlib, sys
path = sys.argv[1]
with open(path, 'rb') as stream:
    entries = plistlib.load(stream)
for entry in entries:
    entry['BundleIsRelocatable'] = False
with open(path, 'wb') as stream:
    plistlib.dump(entries, stream)
PYPLIST
}

# Standalone component -----------------------------------------------------
STANDALONE_STAGING="$WORK_DIR/staging-standalone"
STANDALONE_SCRIPTS="$WORK_DIR/scripts-standalone"
mkdir -p "$STANDALONE_STAGING/Applications/Moth Production" "$STANDALONE_SCRIPTS"
ditto "$APP_SOURCE" "$STANDALONE_STAGING/Applications/Moth Production/DarkBass.app"
sign_bundle "$STANDALONE_STAGING/Applications/Moth Production/DarkBass.app"

cat > "$STANDALONE_SCRIPTS/postinstall" <<'POSTINSTALL'
#!/usr/bin/env bash
set -euo pipefail
/System/Library/Frameworks/CoreServices.framework/Frameworks/LaunchServices.framework/Support/lsregister \
  -f "/Applications/Moth Production/DarkBass.app" >/dev/null 2>&1 || true
exit 0
POSTINSTALL
chmod +x "$STANDALONE_SCRIPTS/postinstall"

component_plist "$STANDALONE_STAGING" "$WORK_DIR/standalone-components.plist"
pkgbuild --root "$STANDALONE_STAGING" --component-plist "$WORK_DIR/standalone-components.plist" \
  --identifier "$IDENTIFIER_BASE.standalone" --version "$VERSION" \
  --install-location / --scripts "$STANDALONE_SCRIPTS" \
  "$COMPONENTS_DIR/standalone.pkg"

# VST3 component ----------------------------------------------------------
VST3_STAGING="$WORK_DIR/staging-vst3"
mkdir -p "$VST3_STAGING/Library/Audio/Plug-Ins/VST3"
ditto "$VST3_SOURCE" "$VST3_STAGING/Library/Audio/Plug-Ins/VST3/DarkBass.vst3"
sign_bundle "$VST3_STAGING/Library/Audio/Plug-Ins/VST3/DarkBass.vst3"
component_plist "$VST3_STAGING" "$WORK_DIR/vst3-components.plist"
pkgbuild --root "$VST3_STAGING" --component-plist "$WORK_DIR/vst3-components.plist" \
  --identifier "$IDENTIFIER_BASE.vst3" --version "$VERSION" --install-location / \
  "$COMPONENTS_DIR/vst3.pkg"

# AU component ------------------------------------------------------------
AU_STAGING="$WORK_DIR/staging-au"
mkdir -p "$AU_STAGING/Library/Audio/Plug-Ins/Components"
ditto "$AU_SOURCE" "$AU_STAGING/Library/Audio/Plug-Ins/Components/DarkBass.component"
sign_bundle "$AU_STAGING/Library/Audio/Plug-Ins/Components/DarkBass.component"
component_plist "$AU_STAGING" "$WORK_DIR/au-components.plist"
pkgbuild --root "$AU_STAGING" --component-plist "$WORK_DIR/au-components.plist" \
  --identifier "$IDENTIFIER_BASE.au" --version "$VERSION" --install-location / \
  "$COMPONENTS_DIR/au.pkg"

# Distribution installer -------------------------------------------------
DIST_XML="$WORK_DIR/distribution.xml"
cat > "$DIST_XML" <<XML
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="1">
    <title>DarkBass</title>
    <organization>com.mothproduction</organization>
    <domains enable_localSystem="true"/>
    <options customize="always" require-scripts="false" rootVolumeOnly="true"/>
    <readme file="ReadMe.html" mime-type="text/html"/>
    <choices-outline>
        <line choice="standalone"/><line choice="vst3"/><line choice="au"/>
    </choices-outline>
    <choice id="standalone" title="Standalone application" description="Installs DarkBass into /Applications/Moth Production." start_selected="true"><pkg-ref id="$IDENTIFIER_BASE.standalone"/></choice>
    <choice id="vst3" title="VST3 plug-in" description="Installs DarkBass into /Library/Audio/Plug-Ins/VST3." start_selected="true"><pkg-ref id="$IDENTIFIER_BASE.vst3"/></choice>
    <choice id="au" title="Audio Unit (AU) plug-in" description="Installs DarkBass into /Library/Audio/Plug-Ins/Components." start_selected="true"><pkg-ref id="$IDENTIFIER_BASE.au"/></choice>
    <pkg-ref id="$IDENTIFIER_BASE.standalone" version="$VERSION" onConclusion="none">standalone.pkg</pkg-ref>
    <pkg-ref id="$IDENTIFIER_BASE.vst3" version="$VERSION" onConclusion="none">vst3.pkg</pkg-ref>
    <pkg-ref id="$IDENTIFIER_BASE.au" version="$VERSION" onConclusion="none">au.pkg</pkg-ref>
</installer-gui-script>
XML

rm -f "$OUTPUT_PKG"
product_args=(--distribution "$DIST_XML" --package-path "$COMPONENTS_DIR" --resources "$RESOURCES_DIR")
if [[ -n "${INSTALLER_IDENTITY:-}" ]]; then
  product_args+=(--sign "$INSTALLER_IDENTITY")
fi
productbuild "${product_args[@]}" "$OUTPUT_PKG"

pkgutil --payload-files "$COMPONENTS_DIR/standalone.pkg" >/dev/null
pkgutil --payload-files "$COMPONENTS_DIR/vst3.pkg" >/dev/null
pkgutil --payload-files "$COMPONENTS_DIR/au.pkg" >/dev/null

if [[ -n "${INSTALLER_IDENTITY:-}" ]]; then
  pkgutil --check-signature "$OUTPUT_PKG"
fi

if [[ "${SKIP_NOTARIZATION:-0}" != "1" ]]; then
  NOTARY_LOG="$RELEASE_DIR/${PACKAGE_NAME}-${VERSION}-notary.json"
  xcrun notarytool submit "$OUTPUT_PKG" --keychain-profile "$NOTARY_PROFILE" --wait --output-format json > "$NOTARY_LOG"
  NOTARY_STATUS="$(/usr/bin/python3 -c 'import json,sys; print(json.load(open(sys.argv[1])).get("status", ""))' "$NOTARY_LOG")"
  if [[ "$NOTARY_STATUS" != Accepted ]]; then
    echo "Notarization failed: $NOTARY_STATUS. Details: $NOTARY_LOG" >&2
    exit 4
  fi
  xcrun stapler staple "$OUTPUT_PKG"
  xcrun stapler validate "$OUTPUT_PKG"
  spctl --assess --type install --verbose=2 "$OUTPUT_PKG"
fi

rm -rf "$WORK_DIR"

echo
echo "==> Package complete"
echo "    Output: $OUTPUT_PKG"
echo "    Signing: $INSTALLER_IDENTITY"
if [[ "${SKIP_NOTARIZATION:-0}" == 1 ]]; then
  echo "    Notarization skipped (signed-only package)"
else
  echo "    Notarized and stapled; Gatekeeper accepted"
fi
