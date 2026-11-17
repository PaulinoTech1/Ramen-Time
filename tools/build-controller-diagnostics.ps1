param([string]$Sdk = "$env:LOCALAPPDATA/Android/Sdk", [switch]$IncludeNative,
 [string]$SigningKeystore, [string]$BuildDirectory)
$ErrorActionPreference='Stop'
$build = Join-Path $PSScriptRoot '../.tools/diagnostics'
if($BuildDirectory) { $build=[IO.Path]::GetFullPath($BuildDirectory) }
if($SigningKeystore -and !(Test-Path -LiteralPath $SigningKeystore -PathType Leaf)) { throw 'Existing signing keystore missing; refusing to generate a replacement.' }
New-Item -ItemType Directory -Force "$build/classes","$build/dex" | Out-Null
$bt = Join-Path $Sdk 'build-tools/36.0.0'
$android = Join-Path $Sdk 'platforms/android-37.0/android.jar'
$java = Join-Path $env:JAVA_HOME 'bin'
function Invoke-Tool {
 param([scriptblock]$Command)
 $ErrorActionPreference='Continue' # Native stderr may contain successful compiler notes.
 & $Command
 if($LASTEXITCODE -ne 0) { throw "Tool failed: $Command, exit $LASTEXITCODE" }
}
# Whole controllers package (incl. wireless/) + the diagnostics CutsceneVideos stand-in,
# listed by the same helper as tests/run-controllers-compile.cmd, so new files are never missed.
Invoke-Tool { & powershell -NoProfile -ExecutionPolicy Bypass -File "$PSScriptRoot/list-controller-sources.ps1" "$build/sources.txt" }
# The wireless package needs the three pinned jars (SHA-1 verified, cached in .tools/wireless-jars).
Push-Location "$PSScriptRoot/.."; try { Invoke-Tool { & powershell -NoProfile -ExecutionPolicy Bypass -File "tools/fetch-wireless-jars.ps1" } } finally { Pop-Location }
$wirelessJars = @("Java-WebSocket-1.6.0.jar","qrcodegen-1.8.0.jar","slf4j-api-2.0.13.jar") | ForEach-Object { (Resolve-Path "$PSScriptRoot/../.tools/wireless-jars/$_").Path }
Invoke-Tool { & "$java/javac.exe" --release 17 -encoding UTF-8 -classpath (@($android) + $wirelessJars -join ';') -d "$build/classes" "@$build/sources.txt"
 }
Invoke-Tool { & "$java/jar.exe" --create --file "$build/classes.jar" -C "$build/classes" .
 }
Invoke-Tool { & "$bt/d8.bat" --min-api 29 --lib $android --output "$build/dex" "$build/classes.jar" $wirelessJars
 }
$manifest = Get-Content "$PSScriptRoot/../controller-diagnostics/src/main/AndroidManifest.xml" -Raw
# Single version source for the installed game package (com.ramentime.controllers):
# app/build.gradle.kts is the :app module (com.ramentime.game, version 1 / 0.1.0)
# and controller-diagnostics/build.gradle.kts is unused here, so neither sets
# this. Bump code and name here together, and keep the docs that record the
# current install in step: docs/counter.md, docs/agent_handoff.md,
# docs/latest_codex_delivery.md. (docs/fixes.md records the earlier 0.1.5 install.)
$manifest = $manifest.Replace('<manifest ', '<manifest package="com.ramentime.controllers" android:versionCode="17" android:versionName="0.1.17" ')
# Single version source for the installed game package (com.ramentime.controllers):
# app/build.gradle.kts is the :app module (com.ramentime.game, version 1 / 0.1.0)
# and controller-diagnostics/build.gradle.kts is unused here, so neither sets
# this. Bump code and name here together, and keep the docs that record the
# current install in step: docs/counter.md, docs/agent_handoff.md,
# docs/latest_codex_delivery.md. (docs/fixes.md records the earlier 0.1.5 install.)
$manifest = $manifest.Replace('<application ', '<uses-sdk android:minSdkVersion="29" android:targetSdkVersion="37"/><application ')
[IO.File]::WriteAllText("$build/AndroidManifest.xml",$manifest)
Invoke-Tool { & "$bt/aapt2.exe" link -A "$PSScriptRoot/../app/src/main/assets" -0 ogg -I $android --manifest "$build/AndroidManifest.xml" -o "$build/unsigned.apk"
 }
# Windows aapt2 can emit backslashes in asset ZIP names. Extract and
# rebuild with jar's portable names and ZIP_STORED entries: Android openFd
# requires method 0, not merely deflate with a zero compression level.
Add-Type -AssemblyName System.IO.Compression.FileSystem
$assetStage=Join-Path $build ('r-'+[Guid]::NewGuid().ToString('N').Substring(0,8))
[IO.Compression.ZipFile]::ExtractToDirectory("$build/unsigned.apk",$assetStage)
Invoke-Tool { & "$java/jar.exe" --create --file "$build/resource-normalized.apk" --no-manifest --no-compress -C $assetStage . }
Copy-Item -LiteralPath "$build/resource-normalized.apk" -Destination "$build/unsigned.apk"
Invoke-Tool { & "$java/jar.exe" --update --file "$build/unsigned.apk" -C "$build/dex" classes.dex
 }
# Embed the exact dirty-source snapshot used for this package. This contains
# source hashes/toolchain identifiers only, never keys or device/save data.
$sourceFiles=@(Get-ChildItem "$PSScriptRoot/../app/src/main/cpp","$PSScriptRoot/../gameplay","$PSScriptRoot/../app/src/main/java/com/ramentime/game/controllers" -File -Recurse | Sort-Object FullName)
$sourceRoot=[IO.Path]::GetFullPath("$PSScriptRoot/..")
$sourceHashes=@{}
foreach($sourceFile in $sourceFiles) { $relative=$sourceFile.FullName.Substring($sourceRoot.Length+1).Replace('\','/'); $sourceHashes[$relative]=(Get-FileHash -LiteralPath $sourceFile.FullName -Algorithm SHA256).Hash.ToLowerInvariant() }
@{schema=1;backend='OpenGL ES 3';compiler='NDK 29.0.14206865 C++20 O2 Wall Wextra Werror';files=$sourceHashes} | ConvertTo-Json -Depth 4 | Set-Content -Encoding UTF8 "$build/rt-build.json"
Invoke-Tool { & "$java/jar.exe" --update --file "$build/unsigned.apk" -C $build rt-build.json }
if($IncludeNative) {
 & "$PSScriptRoot/build-native-direct.ps1" -Sdk $Sdk
 Invoke-Tool { & "$java/jar.exe" --update --file "$build/unsigned.apk" -C "$PSScriptRoot/../.tools/native-package" lib
 }
}
Invoke-Tool { & "$bt/zipalign.exe" -f 4 "$build/unsigned.apk" "$build/aligned.apk"
 }
$key = if($SigningKeystore) { [IO.Path]::GetFullPath($SigningKeystore) } else { "$build/debug.keystore" }
if(!(Test-Path -LiteralPath $key)) {
 Invoke-Tool { & "$java/keytool.exe" -genkeypair -keystore $key -storepass android -keypass android -alias androiddebugkey -dname 'CN=Android Debug' -keyalg RSA -keysize 2048 -validity 3650
 }
}
Invoke-Tool { & "$bt/apksigner.bat" sign --ks $key --ks-pass pass:android --key-pass pass:android --out "$build/controller-diagnostics-debug.apk" "$build/aligned.apk"
 }
Invoke-Tool { & "$bt/apksigner.bat" verify --verbose "$build/controller-diagnostics-debug.apk"
 }
Write-Output "Built $build/controller-diagnostics-debug.apk (debug only)"

exit 0