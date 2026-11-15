# Creates the Ramen Time QA Android Virtual Device by writing the AVD
# directory + .ini files directly. No avdmanager exists on the work PC
# (neither SDK ships cmdline-tools there), and the AVD file format is the
# emulator's own documented layout, so manual creation is deterministic
# and needs no download.
#
# SAFETY: writes ONLY under the AVD home, ONLY paths named exactly
# <AvdName>.ini and <AvdName>.avd. Refuses to overwrite an existing AVD
# unless -Force is given, and -Force removes ONLY this AVD's own files.
# Never touches any other AVD, any project file, or any device. No adb
# device contact of any kind.
#
# The AVD is a GENERIC x86_64 profile, NOT a Pixel 10 Pro XL profile.
# Results from it are functional evidence only: never Pixel performance,
# thermals, TPU, or feel.
#
# Usage (work PC, PowerShell):
#   .\new-ramen-qa-avd.ps1 -SdkRoot 'C:\Users\dalex\AppData\Local\Android\Sdk'
param(
  [string]$AvdName = 'ramen_qa_api37',
  [Parameter(Mandatory = $true)][string]$SdkRoot,
  [string]$ImageSdkRoot = '',
  [string]$ImageSysdir = 'system-images\android-36\google_apis\x86_64',
  [string]$Target = 'android-36',
  [string]$AvdHome = '',
  [string]$EmulatorExe = '',
  [switch]$Force
)
$ErrorActionPreference = 'Stop'

if ($AvdName -notmatch '^[A-Za-z0-9_.-]+$') { throw "AvdName '$AvdName' has illegal characters." }
if (-not (Test-Path $SdkRoot)) { throw "SdkRoot not found: $SdkRoot" }
if ($ImageSdkRoot -eq '') { $ImageSdkRoot = $SdkRoot }
if (-not (Test-Path $ImageSdkRoot)) { throw "ImageSdkRoot not found: $ImageSdkRoot" }
$imageDir = Join-Path $ImageSdkRoot $ImageSysdir
if (-not (Test-Path $imageDir)) { throw "System image not found: $imageDir" }
if ($EmulatorExe -eq '') { $EmulatorExe = Join-Path $SdkRoot 'emulator\emulator.exe' }
if (-not (Test-Path $EmulatorExe)) { throw "emulator.exe not found: $EmulatorExe" }
if ($AvdHome -eq '') {
  if ($env:ANDROID_AVD_HOME) { $AvdHome = $env:ANDROID_AVD_HOME }
  else { $AvdHome = Join-Path $env:USERPROFILE '.android\avd' }
}
$iniPath = Join-Path $AvdHome "$AvdName.ini"
$avdDir = Join-Path $AvdHome "$AvdName.avd"
if ((Test-Path $iniPath) -or (Test-Path $avdDir)) {
  if (-not $Force) { throw "AVD '$AvdName' already exists at $AvdHome. Re-run with -Force to remove ONLY this AVD and recreate it." }
  Write-Output "Force: removing ONLY $iniPath and $avdDir"
  if (Test-Path $iniPath) { Remove-Item -LiteralPath $iniPath -Force }
  if (Test-Path $avdDir) { Remove-Item -LiteralPath $avdDir -Recurse -Force }
}
New-Item -ItemType Directory -Force -Path $avdDir | Out-Null
$utf8 = New-Object System.Text.UTF8Encoding($false)
$iniLines = @(
  'avd.ini.encoding=UTF-8',
  "path=$avdDir",
  "path.rel=avd\$AvdName.avd",
  "target=$Target"
)
[IO.File]::WriteAllText($iniPath, ($iniLines -join "`r`n") + "`r`n", $utf8)
# Generic profile. Deliberately NOT a Pixel profile: no device skin, no
# Pixel dimensions. The image MUST be the google_apis (userdebug) image,
# not google_apis_playstore: a playstore image is a user build whose adbd
# requires on-screen key authorization, which a fresh headless -wipe-data
# boot can never accept (verified 2026-11-15: device stuck "unauthorized";
# -prop ro.adb.secure=0 does not override the user build's setting).
# PlayStore.enabled=false keeps the Play Store app and its background
# provisioning out of a disposable QA boot.
if ($ImageSysdir -match 'google_apis_playstore') { $tagId = 'google_apis_playstore'; $tagDisplay = 'Google Play' }
else { $tagId = 'google_apis'; $tagDisplay = 'Google APIs' }
$configLines = @(
  "AvdId=$AvdName",
  'PlayStore.enabled=false',
  'abi.type=x86_64',
  'avd.ini.displayname=Ramen Time QA (generic x86_64, ' + $Target + ')',
  'avd.ini.encoding=UTF-8',
  'disk.dataPartition.size=6G',
  'hw.accelerometer=yes',
  'hw.audioInput=yes',
  'hw.battery=yes',
  'hw.camera.back=emulated',
  'hw.camera.front=emulated',
  'hw.cpu.arch=x86_64',
  'hw.cpu.ncore=4',
  'hw.dPad=no',
  'hw.gps=yes',
  'hw.gpu.enabled=yes',
  'hw.gpu.mode=swiftshader_indirect',
  'hw.initialOrientation=Portrait',
  'hw.keyboard=yes',
  'hw.lcd.density=420',
  'hw.lcd.height=2400',
  'hw.lcd.width=1080',
  'hw.mainKeys=no',
  'hw.ramSize=4096',
  'hw.sensors.light=yes',
  'hw.sensors.magnetic_field=yes',
  'hw.sensors.orientation=yes',
  'hw.sensors.proximity=yes',
  'hw.trackBall=no',
  "image.sysdir.1=$ImageSysdir\",
  'runtime.network.latency=none',
  'runtime.network.speed=full',
  'showDeviceFrame=no',
  'skin.name=1080x2400',
  "tag.display=$tagDisplay",
  "tag.id=$tagId",
  'vm.heapSize=512'
)
[IO.File]::WriteAllText((Join-Path $avdDir 'config.ini'), ($configLines -join "`r`n") + "`r`n", $utf8)
Write-Output "Wrote $iniPath"
Write-Output "Wrote $avdDir\config.ini"
$listed = & $EmulatorExe -list-avds 2>&1 | Out-String
if ($listed -notmatch [regex]::Escape($AvdName)) { throw "emulator -list-avds does not show '$AvdName'. Output: $listed" }
Write-Output "Verified: emulator -list-avds shows '$AvdName'."
Write-Output "AVD HOME: $AvdHome"
Write-Output "IMAGE: $imageDir"
