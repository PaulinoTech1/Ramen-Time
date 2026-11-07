param([string]$Sdk = "$env:LOCALAPPDATA/Android/Sdk")
$ErrorActionPreference='Stop'
$cmake=Join-Path $Sdk 'cmake/3.22.1/bin/cmake.exe'
$ninja=Join-Path $Sdk 'cmake/3.22.1/bin/ninja.exe'
$toolchain=Join-Path $Sdk 'ndk/29.0.14206865/build/cmake/android.toolchain.cmake'
foreach($required in @($cmake,$ninja,$toolchain)) { if(!(Test-Path $required)) { throw "Required tool missing: $required" } }
$root=Split-Path $PSScriptRoot -Parent
$build=Join-Path $root '.tools/native-arm64'
& $cmake -S $root -B $build -G Ninja "-DCMAKE_MAKE_PROGRAM=$ninja" "-DCMAKE_TOOLCHAIN_FILE=$toolchain" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-29 -DCMAKE_BUILD_TYPE=Debug '-DCMAKE_CXX_FLAGS=-Wall -Wextra -Werror -fstack-protector-strong'
if($LASTEXITCODE -ne 0) { throw 'Native configure failed' }
& $cmake --build $build
if($LASTEXITCODE -ne 0) { throw 'Native build failed' }
Write-Output "Native ARM64 library built: $build/libramentime.so (not an APK)"
