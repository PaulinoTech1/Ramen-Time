# NOT-RUN. Stage H-virtual Layer 2, step 2: touch drive.
# Launches the app on the emulator, taps through the lobby with the
# touch buttons, and captures a screenshot at every step. Asserts
# NOTHING: every step prints an OBSERVE prompt for human review.
# Touch input never exercises Controllers.key()/motion(); this drive
# verifies GAME paths on a real Android runtime only.
# See tests/emulator/stage-h-virtual-runbook.md.
param(
  [string]$Serial = "emulator-5554",
  [string]$Adb = "adb",
  [string]$Package = "com.ramentime.game",
  [string]$Activity = "com.ramentime.game/.controllers.ControllerActivity",
  [string]$OutDir = ""
)
$ErrorActionPreference = "Continue"
if ([string]::IsNullOrWhiteSpace($OutDir)) {
  $stamp = Get-Date -Format "yyyyMMdd-HHmmss"
  $OutDir = Join-Path $PSScriptRoot "stage-h-virtual-evidence\touch-drive-$stamp"
}
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
Write-Output "NOT-RUN artifact executing for the first time: touch drive, evidence only, no assertions."
$sizeOut = & $Adb -s $Serial shell wm size 2>&1 | Out-String
Write-Output $sizeOut
$width = 1080; $height = 2400
if ($sizeOut -match "Physical size:\s*(\d+)x(\d+)") { $width = [int]$Matches[1]; $height = [int]$Matches[2] }
elseif ($sizeOut -match "Override size:\s*(\d+)x(\d+)") { $width = [int]$Matches[1]; $height = [int]$Matches[2] }
Write-Output "Window: ${width}x${height} (reference portrait lobby is 1080x2400; coordinates scale from it)"
function Scale-X($x) { return [int][Math]::Round($x * $width / 1080) }
function Scale-Y($y) { return [int][Math]::Round($y * $height / 2400) }
function Shot($name) {
  $path = Join-Path $OutDir "$name.png"
  & $Adb -s $Serial exec-out screencap -p > $path
  Write-Output "SHOT: $path"
}
function Tap($x, $y) {
  & $Adb -s $Serial shell input tap (Scale-X $x) (Scale-Y $y)
  Start-Sleep -Seconds 2
}
Write-Output "STEP 1: launch $Activity"
& $Adb -s $Serial shell am start -n $Activity 2>&1 | Out-String | Write-Output
Start-Sleep -Seconds 4
Shot "01-lobby"
Write-Output "OBSERVE: lobby renders; Continue / New game visible?"
Write-Output "STEP 2: tap Continue (reference 540,710)"
Tap 540 710
Start-Sleep -Seconds 3
Shot "02-after-continue"
Write-Output "OBSERVE: game loads (exploration or fight, per save)? HUD renders player rows?"
Write-Output "STEP 3: tap center-right (join/confirm region, reference 1800,540 in landscape; skipped if portrait)"
if ($width -gt $height) { Tap 1800 540; Shot "03-after-tap" ; Write-Output "OBSERVE: any join/confirm response?" }
else { Write-Output "SKIP: portrait window; landscape tap does not apply." }
Write-Output "STEP 4: logcat snapshot (last 200 lines, no filter; crash check is human review)"
& $Adb -s $Serial logcat -d -t 200 2>&1 | Out-File (Join-Path $OutDir "logcat.txt")
Write-Output "OBSERVE: logcat.txt shows no crash during the drive?"
Write-Output "STEP 5: back to lobby (BACK key is keyboard-source; it only tests the activity stack, not game input)"
& $Adb -s $Serial shell input keyevent KEYCODE_BACK
Start-Sleep -Seconds 2
Shot "04-after-back"
Write-Output "Evidence: $OutDir"
Write-Output "Record the runbook section 2 checklist against these captures. No step here is a gamepad result."
