param([string]$Sdk = "$env:LOCALAPPDATA/Android/Sdk", [string]$Output = "$PSScriptRoot/../.tools/native-package/lib/arm64-v8a/libramentime.so")
$ErrorActionPreference='Stop'
$compiler=Join-Path $Sdk 'ndk/29.0.14206865/toolchains/llvm/prebuilt/windows-x86_64/bin/clang++.exe'
if(!(Test-Path $compiler)) { throw 'Pinned NDK r29 missing' }
New-Item -ItemType Directory -Force (Split-Path $Output -Parent) | Out-Null
$root=Split-Path $PSScriptRoot -Parent
# Sources come from the add_library(ramentime SHARED ...) line in CMakeLists.txt,
# so this direct build and the Gradle/CMake build always compile the same files.
# A hand-kept list here once missed gameplay/forge_boss_models.cpp and the
# gameplay/forge_bosses/*_tu.cpp files: the library linked (a shared library may
# leave symbols undefined) and then failed to load on the phone with
# "cannot locate symbol ramen::forgeBossFrame". --no-undefined below makes any
# such gap a link error here instead of a crash on the device.
$cmake=Get-Content -Raw (Join-Path $root 'CMakeLists.txt')
$m=[regex]::Match($cmake,'add_library\(ramentime SHARED ([^)]*)\)')
if(!$m.Success) { throw 'add_library(ramentime SHARED ...) not found in CMakeLists.txt' }
$sources=@($m.Groups[1].Value -split '\s+' | Where-Object { $_ } | ForEach-Object { Join-Path $root $_ })
foreach($s in $sources) { if(!(Test-Path $s)) { throw "CMake source missing: $s" } }
Write-Output "Compiling $($sources.Count) sources listed for ramentime in CMakeLists.txt"
& $compiler --target=aarch64-linux-android29 -std=c++20 -O3 -mcpu=cortex-x4 -flto=thin -ffp-contract=off -fno-math-errno -fno-trapping-math -fvisibility=hidden -fvisibility-inlines-hidden -ffunction-sections -fdata-sections -Wall -Wextra -Werror -g -fstack-protector-strong -fPIC -shared -static-libstdc++ '-Wl,--no-undefined' '-Wl,-z,max-page-size=16384' '-Wl,-z,relro,-z,now' '-Wl,--gc-sections' '-Wl,--icf=safe' -I $root @sources -lGLESv3 -lEGL -llog -o $Output
if($LASTEXITCODE -ne 0) { throw 'Native compile/link failed' }
Write-Output "Built native ARM64 library: $Output"
