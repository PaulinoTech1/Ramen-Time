# java-gate.ps1 - one command for every Java/Android build check.
#
#   powershell -File tools/java-gate.ps1 [-Keystore PATH]
#
# Runs, in order, and reports each step:
#   1. Gradle gate: :app:assembleDebug :app:assembleDebugAndroidTest
#      :app:testDebugUnitTest :app:lintDebug :controller-diagnostics:assembleDebug
#   2. tests/run-controllers-compile.cmd   (whole controllers package vs android.jar)
#   3. tests/run-virtual-gamepad.cmd       (fake-Android harness, tests/java-virtual)
#   4. tests/run-haptic-router.cmd         (event bits to rumble events, incl. the Living Arena props)
# Exit code 0 only if every step passes. Nothing is installed on a device.
#
# Signing: app/build.gradle.kts never generates a key. The keystore is
# -Keystore, else $env:RAMEN_DEBUG_KEYSTORE, else ~/.android/debug.keystore
# if it exists (the key that signs RT_2 on the Pixel from this PC). The gate
# only builds; it never signs anything for release.
param([string]$Keystore)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/..").Path
Set-Location $root
if (-not $env:JAVA_HOME) { $env:JAVA_HOME = 'C:\Program Files\Android\Android Studio\jbr' }
if (-not $Keystore) { $Keystore = $env:RAMEN_DEBUG_KEYSTORE }
if (-not $Keystore) {
  $default = Join-Path $env:USERPROFILE '.android\debug.keystore'
  if (Test-Path -LiteralPath $default -PathType Leaf) { $Keystore = $default }
}
if (-not $Keystore -or -not (Test-Path -LiteralPath $Keystore -PathType Leaf)) {
  throw 'No signing keystore. Pass -Keystore or set RAMEN_DEBUG_KEYSTORE to the existing Pixel debug key (no key is generated).'
}
Write-Host "java-gate: keystore $Keystore"

$results = [ordered]@{}
function Step($name, [scriptblock]$body) {
  Write-Host "`n== $name"
  $t = [Diagnostics.Stopwatch]::StartNew()
  & $body
  $ok = ($LASTEXITCODE -eq 0)
  $results[$name] = '{0} ({1:N0} s)' -f ($(if ($ok) { 'PASS' } else { "FAIL exit $LASTEXITCODE" }), $t.Elapsed.TotalSeconds)
}

Step 'gradle gate' {
  & .\gradlew.bat :app:assembleDebug :app:assembleDebugAndroidTest :app:testDebugUnitTest :app:lintDebug `
    :controller-diagnostics:assembleDebug --continue --console=plain "-PramenDebugKeystore=$Keystore"
}
Step 'controllers compile' { cmd /c tests\run-controllers-compile.cmd }
Step 'virtual gamepad' { cmd /c tests\run-virtual-gamepad.cmd }
Step 'haptic router' { cmd /c tests\run-haptic-router.cmd }

Write-Host "`n== java-gate summary"
$results.GetEnumerator() | ForEach-Object { Write-Host ('  {0,-20} {1}' -f $_.Key, $_.Value) }
if ($results.Values | Where-Object { $_ -notlike 'PASS*' }) { exit 1 }
Write-Host 'java-gate: ALL PASS'
exit 0
