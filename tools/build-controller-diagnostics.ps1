param([string]$Sdk = "$env:LOCALAPPDATA/Android/Sdk", [switch]$IncludeNative)
$ErrorActionPreference='Stop'
$build = Join-Path $PSScriptRoot '../.tools/diagnostics'
New-Item -ItemType Directory -Force "$build/classes","$build/dex" | Out-Null
$bt = Join-Path $Sdk 'build-tools/36.0.0'
$android = Join-Path $Sdk 'platforms/android-37.0/android.jar'
$java = Join-Path $env:JAVA_HOME 'bin'
function Check { if($LASTEXITCODE -ne 0) { throw "Tool failed: exit $LASTEXITCODE" } }
$sources = Get-ChildItem "$PSScriptRoot/../app/src/main/java/com/ramentime/game/controllers/*.java" | Select-Object -ExpandProperty FullName
& "$java/javac.exe" --release 17 -encoding UTF-8 -classpath $android -d "$build/classes" $sources
Check
& "$java/jar.exe" --create --file "$build/classes.jar" -C "$build/classes" .
Check
& "$bt/d8.bat" --min-api 29 --lib $android --output "$build/dex" "$build/classes.jar"
Check
$manifest = Get-Content "$PSScriptRoot/../controller-diagnostics/src/main/AndroidManifest.xml" -Raw
$manifest = $manifest.Replace('<manifest ', '<manifest package="com.ramentime.controllers" ')
$manifest = $manifest.Replace('<application ', '<uses-sdk android:minSdkVersion="29" android:targetSdkVersion="37"/><application ')
[IO.File]::WriteAllText("$build/AndroidManifest.xml",$manifest)
& "$bt/aapt2.exe" link -A "$PSScriptRoot/../app/src/main/assets" -0 ogg -I $android --manifest "$build/AndroidManifest.xml" -o "$build/unsigned.apk"
Check
& "$java/jar.exe" --update --file "$build/unsigned.apk" -C "$build/dex" classes.dex
Check
if($IncludeNative) {
 & "$PSScriptRoot/build-native-direct.ps1" -Sdk $Sdk
 & "$java/jar.exe" --update --file "$build/unsigned.apk" -C "$PSScriptRoot/../.tools/native-package" lib
 Check
}
& "$bt/zipalign.exe" -f 4 "$build/unsigned.apk" "$build/aligned.apk"
Check
if(!(Test-Path "$build/debug.keystore")) {
 & "$java/keytool.exe" -genkeypair -keystore "$build/debug.keystore" -storepass android -keypass android -alias androiddebugkey -dname 'CN=Android Debug' -keyalg RSA -keysize 2048 -validity 3650
 Check
}
& "$bt/apksigner.bat" sign --ks "$build/debug.keystore" --ks-pass pass:android --key-pass pass:android --out "$build/controller-diagnostics-debug.apk" "$build/aligned.apk"
Check
& "$bt/apksigner.bat" verify --verbose "$build/controller-diagnostics-debug.apk"
Check
Write-Output "Built $build/controller-diagnostics-debug.apk (debug only)"

exit 0
