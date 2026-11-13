# NOT-RUN TEMPLATE. Stage H-virtual Layer 2, step 3: sendevent injection.
# This is a TEMPLATE, not a runnable script: it REFUSES to run until the
# discovery values (node, event codes, axis ranges) are filled in from
# discover-input-devices.ps1 output. Do not guess codes: wrong codes
# inject into the wrong device. See
# tests/emulator/stage-h-virtual-runbook.md sections 1, 3, and 4.
# `adb shell input keyevent` can NOT substitute: it injects through the
# virtual keyboard device, which Controllers.key() correctly ignores.
param(
  [string]$Serial = "emulator-5554",
  [string]$Adb = "adb",
  # FILL IN FROM DISCOVERY. Empty means "discovery has not named this yet".
  [string]$EventNode = "",
  [int]$BtnConfirm = -1,
  [int]$AbsX = -1,
  [int]$AbsXMin = 0,
  [int]$AbsXMax = 0,
  [string]$OutDir = ""
)
$ErrorActionPreference = "Stop"
if ([string]::IsNullOrWhiteSpace($EventNode) -or $BtnConfirm -lt 0 -or $AbsX -lt 0 -or $AbsXMax -le $AbsXMin) {
  Write-Output "TEMPLATE NOT FILLED: discovery values are missing."
  Write-Output "Run discover-input-devices.ps1 first, then pass -EventNode, -BtnConfirm, -AbsX, -AbsXMin, -AbsXMax from its output."
  Write-Output "This script refuses to inject with guessed codes."
  exit 1
}
if ([string]::IsNullOrWhiteSpace($OutDir)) {
  $stamp = Get-Date -Format "yyyyMMdd-HHmmss"
  $OutDir = Join-Path $PSScriptRoot "stage-h-virtual-evidence\sendevent-$stamp"
}
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
Write-Output "NOT-RUN template executing with discovery values: node=$EventNode BTN=$BtnConfirm ABS_X=$AbsX range=[$AbsXMin,$AbsXMax]"
function Send-Event($type, $code, $value) {
  & $Adb -s $Serial shell sendevent $EventNode $type $code $value
}
function Sync-Event { Send-Event 0 0 0 }
function Shot($name) {
  $path = Join-Path $OutDir "$name.png"
  & $Adb -s $Serial exec-out screencap -p > $path
  Write-Output "SHOT: $path"
}
Write-Output "SEQUENCE 1: Confirm button press (EV_KEY down, SYN, up, SYN)"
Send-Event 1 $BtnConfirm 1; Sync-Event
Start-Sleep -Milliseconds 300
Send-Event 1 $BtnConfirm 0; Sync-Event
Start-Sleep -Seconds 2
Shot "01-after-confirm"
Write-Output "OBSERVE: did the lobby join a player? Record with the screenshot + logcat."
Write-Output "SEQUENCE 2: stick move (EV_ABS to max, SYN, hold, center, SYN)"
Send-Event 3 $AbsX $AbsXMax; Sync-Event
Start-Sleep -Milliseconds 500
$center = [int][Math]::Round(($AbsXMin + $AbsXMax) / 2)
Send-Event 3 $AbsX $center; Sync-Event
Start-Sleep -Seconds 2
Shot "02-after-stick"
Write-Output "OBSERVE: did the mapped stick move the character or menu? Record with the screenshot + logcat."
& $Adb -s $Serial logcat -d -t 200 2>&1 | Out-File (Join-Path $OutDir "logcat.txt")
Write-Output "Evidence: $OutDir"
Write-Output "A sequence that injects but produces no game response is recorded as-is. Do not guess new codes in the same run."
