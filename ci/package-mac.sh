#!/usr/bin/env bash
set -euo pipefail
# Universal binaries: Intel and Apple Silicon, using the shared signing setup.
export CMAKE_OSX_ARCHITECTURES='arm64;x86_64'
export CMAKE_OSX_DEPLOYMENT_TARGET=11.0
bash ./package.sh
version=$(sed -nE 's/^project\(DarkBass VERSION ([0-9.]+).*/\1/p' CMakeLists.txt)
mkdir -p dist
cp "build/Release/DarkBass-${version}.pkg" dist/installer.pkg
test -s dist/installer.pkg
