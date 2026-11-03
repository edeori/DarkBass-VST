$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
cmake -S . -B build/ci -A x64 -DDARKBASS_BUILD_TESTS=ON -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded
if ($LASTEXITCODE -ne 0) { throw 'CMake configure failed' }
cmake --build build/ci --config Release --target DarkBass_VST3 DarkBass_Standalone DarkBassTests --parallel 4
if ($LASTEXITCODE -ne 0) { throw 'CMake build failed' }
ctest --test-dir build/ci -C Release --output-on-failure
if ($LASTEXITCODE -ne 0) { throw 'DarkBass tests failed' }
$versionLine = Get-Content build/ci/CMakeCache.txt | Where-Object { $_ -match '^CMAKE_PROJECT_VERSION:STATIC=' }
$version = ($versionLine -split '=', 2)[1]
if ($version -notmatch '^\d+\.\d+\.\d+$') { throw 'Missing or invalid CMake version' }
$source = (Resolve-Path 'build/ci/DarkBass_artefacts/Release').Path
$iscc = 'C:\Program Files (x86)\Inno Setup 6\ISCC.exe'
if (!(Test-Path $iscc)) { throw 'Inno Setup 6 is required' }
New-Item -ItemType Directory -Force dist | Out-Null
$destination = (Resolve-Path dist).Path
& $iscc "/DAppVersion=$version" "/DSourceRoot=$source" "/O$destination" Installer/Windows/DarkBass.iss
if ($LASTEXITCODE -ne 0) { throw 'Inno Setup failed' }
if (!(Test-Path dist/installer.exe) -or (Get-Item dist/installer.exe).Length -eq 0) { throw 'Missing Windows installer' }
