#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT_DIR"
CONFIG=Release
RUN_TESTS=0
INSTALL_AU=0
for arg in "$@"; do
  case "$arg" in
    Debug|Release) CONFIG="$arg" ;;
    --with-tests) RUN_TESTS=1 ;;
    --install-au) INSTALL_AU=1 ;;
    -h|--help)
      echo "Usage: ./build.sh [Debug|Release] [--with-tests] [--install-au]"
      echo "Builds VST3, AU (macOS), Standalone and the UI snapshot tool."
      echo "--install-au installs and validates AU for the current macOS user."
      exit 0 ;;
    *) echo "Unknown argument: $arg" >&2; exit 2 ;;
  esac
done
PLATFORM="$(uname -s)"
if [[ "$INSTALL_AU" == 1 && "$PLATFORM" != Darwin ]]; then
  echo "AU installation requires macOS." >&2; exit 2
fi
CONFIG_LOWER="$(printf '%s' "$CONFIG" | tr '[:upper:]' '[:lower:]')"
CMAKE_BUILD_DIR="build/cmake/$CONFIG_LOWER"
cmake_args=(-S . -B "$CMAKE_BUILD_DIR" "-DCMAKE_BUILD_TYPE=$CONFIG" -DDARKBASS_BUILD_TESTS=ON)

# Reuse JUCE across configurations and when migrating the initial build tree.
juce_path="${JUCE_SOURCE_DIR:-}"
if [[ -z "$juce_path" ]]; then
  for candidate in JUCE build/cmake/release/_deps/juce-src build/cmake/debug/_deps/juce-src build/_deps/juce-src; do
    if [[ -f "$candidate/CMakeLists.txt" ]]; then juce_path="$ROOT_DIR/$candidate"; break; fi
  done
fi
if [[ -z "$juce_path" && -f build/CMakeCache.txt ]]; then
  candidate="$(sed -n 's/^DARKBASS_JUCE_PATH:PATH=//p' build/CMakeCache.txt)"
  if [[ -n "$candidate" && -f "$candidate/CMakeLists.txt" ]]; then juce_path="$candidate"; fi
fi
if [[ -n "$juce_path" ]]; then
  cmake_args+=("-DDARKBASS_JUCE_PATH=$juce_path")
fi
if [[ -n "${CMAKE_OSX_ARCHITECTURES:-}" ]]; then
  cmake_args+=("-DCMAKE_OSX_ARCHITECTURES=$CMAKE_OSX_ARCHITECTURES")
fi
if [[ -n "${CMAKE_OSX_DEPLOYMENT_TARGET:-}" ]]; then
  cmake_args+=("-DCMAKE_OSX_DEPLOYMENT_TARGET=$CMAKE_OSX_DEPLOYMENT_TARGET")
fi
JOBS="${BUILD_JOBS:-$(sysctl -n hw.ncpu 2>/dev/null || echo 4)}"
targets=(DarkBass_VST3 DarkBass_Standalone DarkBassSnapshot)
if [[ "$PLATFORM" == Darwin ]]; then targets+=(DarkBass_AU); fi
if [[ "$RUN_TESTS" == 1 ]]; then targets+=(DarkBassTests); fi

echo "==> DarkBass $CONFIG build"
cmake "${cmake_args[@]}"
cmake --build "$CMAKE_BUILD_DIR" --config "$CONFIG" --target "${targets[@]}" -j "$JOBS"
if [[ "$RUN_TESTS" == 1 ]]; then
  ctest --test-dir "$CMAKE_BUILD_DIR" -C "$CONFIG" --output-on-failure
fi

ARTEFACTS="$CMAKE_BUILD_DIR/DarkBass_artefacts/$CONFIG"
formats=(VST3 Standalone)
if [[ "$PLATFORM" == Darwin ]]; then formats+=(AU); fi
for format in "${formats[@]}"; do
  case "$format" in
    VST3) name=DarkBass.vst3 ;;
    AU) name=DarkBass.component ;;
    Standalone)
      if [[ "$PLATFORM" == Darwin ]]; then name=DarkBass.app; else name=DarkBass; fi ;;
  esac
  source_bundle="$ARTEFACTS/$format/$name"
  [[ -e "$source_bundle" ]] || { echo "Missing build artifact: $source_bundle" >&2; exit 3; }
  if [[ "$PLATFORM" == Darwin ]]; then
    # VST3 moduleinfo is generated after linking; re-seal the complete bundle.
    codesign --force --deep --sign - "$source_bundle"
    codesign --verify --deep --strict "$source_bundle"
  fi
  mkdir -p "build/$format"
  rm -rf "build/$format/$name"
  if [[ "$PLATFORM" == Darwin ]]; then
    ditto "$source_bundle" "build/$format/$name"
  else
    cp -R "$source_bundle" "build/$format/$name"
  fi
done
mkdir -p build/Tools
cp "$CMAKE_BUILD_DIR/DarkBassSnapshot" build/Tools/DarkBassSnapshot

if [[ "$INSTALL_AU" == 1 ]]; then
  components="$HOME/Library/Audio/Plug-Ins/Components"
  destination="$components/DarkBass.component"
  mkdir -p "$components"
  staging="$(mktemp -d "$components/.darkbass-install.XXXXXX")"
  trap 'rm -rf "$staging"' EXIT
  ditto build/AU/DarkBass.component "$staging/DarkBass.component"
  codesign --verify --deep --strict "$staging/DarkBass.component"
  if [[ -e "$destination" ]]; then
    backup="$(mktemp -d "$ROOT_DIR/build/au-backup.XXXXXX")"
    mv "$destination" "$backup/DarkBass.component"
    echo "Previous AU saved to: $backup/DarkBass.component"
  fi
  mv "$staging/DarkBass.component" "$destination"
  echo "==> Installed AU: $destination"
  validation_log="$ROOT_DIR/build/au-validation-$CONFIG_LOWER.log"
  if ! /usr/bin/auval -v aufx Dkbs Moth > "$validation_log" 2>&1; then
    # A newly installed AU can be absent from the per-user registrar cache.
    # Retry only discovery failures, never hide an actual validation failure.
    if grep -q "didn't find the component" "$validation_log"; then
      cp "$validation_log" "$validation_log.initial"
      /usr/bin/killall -u "$(id -un)" AudioComponentRegistrar 2>/dev/null || true
      sleep 2
      if ! /usr/bin/auval -v aufx Dkbs Moth > "$validation_log" 2>&1; then
        cat "$validation_log"; exit 4
      fi
    else
      cat "$validation_log"; exit 4
    fi
  fi
  cat "$validation_log"
fi
echo "==> Build complete: build/VST3, build/Standalone, build/AU (macOS), build/Tools"
