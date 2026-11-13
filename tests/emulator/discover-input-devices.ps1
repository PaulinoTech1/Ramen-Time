# NOT-RUN. Stage H-virtual Layer 2, step 1: discovery.
# Collects the emulator's actual input topology before anything
# asserts anything. See tests/emulator/stage-h-virtual-runbook.md.
# Run conditions: tunnel recovered, emulator-5554 up, adb reachable.
param(
  [string]$Serial = "emulator-5554",
  [string]$Adb = "adb",
  [string]$OutDir = ""
)
$ErrorActionPreference = "Continue"
if ([string]::IsNullOrWhiteSpace($OutDir)) {
  $stamp = Get-Date -Format "yyyyMMdd-HHmmss"
  $OutDir = Join-Path $PSScriptRoot "stage-h-virtual-evidence\discovery-$stamp"
}
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
Write-Output "NOT-RUN artifact executing for the first time: discovery only, no assertions."
Write-Output "Serial: $Serial  OutDir: $OutDir"
$devices = & $Adb devices 2>&1
$devices | Out-File (Join-Path $OutDir "adb-devices.txt")
Write-Output ($devices -join "`n")
if ($devices -notmatch [regex]::Escape($Serial)) {
  Write-Output "STOP: serial $Serial not listed by adb devices. Start the emulator and retry."
  exit 1
}
function Invoke-AdbOut($name, $args) {
  $path = Join-Path $OutDir $name
  Write-Output "--- $name"
  & $Adb -s $Serial @args 2>&1 | Tee-Object -FilePath $path | Out-String -Width 200 | Write-Output
}
Invoke-AdbOut "dumpsys-input.txt" @("shell", "dumpsys", "input")
Invoke-AdbOut "getevent-i.txt" @("shell", "getevent", "-i")
Invoke-AdbOut "getevent-p.txt" @("shell", "getevent", "-p")
Invoke-AdbOut "dev-input.txt" @("shell", "ls", "-l", "/dev/input/")
Invoke-AdbOut "wm-size.txt" @("shell", "wm", "size")
Invoke-AdbOut "dumpsys-display.txt" @("shell", "dumpsys", "display")
Write-Output ""
Write-Output "DECISION QUESTIONS (answer from the captures above, do not guess):"
Write-Output "Q1: Is there a joystick/gamepad-class input node (BTN_/ABS, joystick source bits)?"
Write-Output "Q2: What is its /dev/input/eventN node, event codes, and axis ranges?"
Write-Output "Q3: What is the window size (for touch-drive coordinate scaling)?"
Write-Output "If Q1 is NO, the sendevent template does not run. Record that outcome."
Write-Output "Evidence: $OutDir"
