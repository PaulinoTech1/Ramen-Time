# Disposable-emulator smoke run for Ramen Time (validation Tier 2).
#
# Launches the QA AVD headless with a wiped userdata image, installs the
# given debug APK, and runs scripted checks: launch, rotation survival,
# background + restore, permission-state capture, and a logcat crash scan.
# Captures game-only screenshots from the emulator framebuffer. Tears the
# emulator down in all cases. Writes one JSON evidence file + logs under
# docs/evidence/emulator-<timestamp>/ in the repo tree the script runs
# from. Exits 0 only if every phase passes.
#
# SAFETY (hard rules, enforced in code):
#  1. Every adb command that touches a device uses -s emulator-<Port>.
#     No bare adb device command exists in this script.
#  2. The run refuses to start if emulator-<Port> is already listed: it
#     never kills, reuses, or talks to an emulator it did not start.
#  3. After boot, the target must prove it is the emulator:
#     ro.kernel.qemu == 1 AND ro.product.cpu.abi starts with x86_64.
#     Anything else aborts the run before install.
#  4. No uninstall, no push, no shell writes to the device, no adb root.
#     The only device mutations are: install the QA APK, launch the
#     launcher activity, rotate + restore display settings, press HOME,
#     dismiss the swipe keyguard. All on the emulator only.
#  5. Screenshots come only from `adb exec-out screencap` (the emulator
#     framebuffer). Nothing on the host desktop is ever captured.
#
# ENVIRONMENT LABEL: every log and the evidence JSON state that this is a
# generic x86_64 EMULATOR, not Tensor G5. Emulator results are functional
# evidence only: never Pixel performance, thermals, TPU, or feel.
#
# Usage (work PC, PowerShell, from a staged repo tree; emulator binary
# from the dalex SDK, system image from the muse-build SDK):
#   .\run-emulator-smoke.ps1 -SdkRoot 'C:\Users\dalex\AppData\Local\Android\Sdk' `
#     -ImageSdkRoot 'C:\Users\muse-build\Android\Sdk' `
#     -AdbExe 'C:\Users\muse-build\Android\Sdk\platform-tools\adb.exe' `
#     -ApkPath 'C:\Users\muse-build\gradle-build\app\outputs\apk\debug\app-debug.apk'
param(
  [Parameter(Mandatory = $true)][string]$SdkRoot,
  [Parameter(Mandatory = $true)][string]$ApkPath,
  [string]$ImageSdkRoot = '',
  [string]$AvdName = 'ramen_qa_api36',
  [int]$Port = 5554,
  [int]$BootTimeoutSec = 420,
  [string]$EvidenceDir = '',
  [string]$EmulatorExe = '',
  [string]$AdbExe = '',
  [string]$Commit = '',
  [string]$Package = 'com.ramentime.controllers'
)
# NOTE: 'Continue', not 'Stop'. adb writes transport errors (e.g. "device
# offline" while the emulator boots) to stderr, and PowerShell turns a
# native command's stderr into a terminating error under 'Stop'. Every
# real failure in this script is an explicit Fail() throw or an explicit
# result check; nothing relies on preference-driven termination.
$ErrorActionPreference = 'Continue'

$repoRoot = (Get-Item $PSScriptRoot).Parent.Parent.Parent.FullName
$serial = "emulator-$Port"
$utf8 = New-Object System.Text.UTF8Encoding($false)
$phases = New-Object System.Collections.Generic.List[object]
$evidenceFiles = New-Object System.Collections.Generic.List[string]
$emuProc = $null

function Fail($message) { throw $message }
function Phase($name, $result, $detail) {
  $phases.Add([pscustomobject]@{ name = $name; result = $result; detail = $detail })
  Write-Output "PHASE $name :: $result :: $detail"
}
function Adb([string[]]$deviceArgs) {
  # The ONLY device-command path: always -s <emulator serial>. stderr is
  # discarded: adb transport noise must never terminate the script or
  # pollute parsed stdout; every caller checks the stdout result.
  return & $script:AdbExe -s $script:serial @deviceArgs 2>$null
}
function AdbOut([string[]]$deviceArgs) { return (Adb $deviceArgs | Out-String) }
function GetProp([string]$name) { return (AdbOut @('shell', 'getprop', $name)).Trim() }
function RelPath([string]$full) {
  if ($full.StartsWith($repoRoot)) { return $full.Substring($repoRoot.Length + 1) }
  return $full
}
function WriteEvidence([string]$name, [string]$content) {
  $p = Join-Path $script:EvidenceDir $name
  [IO.File]::WriteAllText($p, $content, $script:utf8)
  $script:evidenceFiles.Add((RelPath $p))
  return $p
}
function Screencap([string]$name) {
  # Binary-safe: cmd.exe redirection preserves bytes; PowerShell's >
  # would transcode. The image comes from the emulator framebuffer only.
  $p = Join-Path $script:EvidenceDir $name
  $cmd = "`"$script:AdbExe`" -s $script:serial exec-out screencap -p > `"$p`""
  & cmd /c $cmd | Out-Null
  if (-not (Test-Path $p)) { return $null }
  $bytes = [IO.File]::ReadAllBytes($p)
  $isPng = ($bytes.Length -gt 8 -and $bytes[0] -eq 0x89 -and $bytes[1] -eq 0x50 -and $bytes[2] -eq 0x4E -and $bytes[3] -eq 0x47)
  if (-not $isPng) { return $null }
  $script:evidenceFiles.Add((RelPath $p))
  return $p
}
function ResumedHasPackage() {
  $d = AdbOut @('shell', 'dumpsys', 'activity', 'activities')
  # Require a resumed-activity line naming the package, not any mention
  # in the dump (history entries would be a false pass).
  return ($d -match "(?m)^.*ResumedActivity.*$([regex]::Escape($Package))")
}
function PidAlive() {
  $p = (AdbOut @('shell', 'pidof', $Package)).Trim()
  return ($p -ne '' -and $p -match '^\d+')
}

try {
  # ---- Resolve tools, APK, commit -------------------------------------
  if ($EmulatorExe -eq '') { $EmulatorExe = Join-Path $SdkRoot 'emulator\emulator.exe' }
  if ($AdbExe -eq '') { $AdbExe = Join-Path $SdkRoot 'platform-tools\adb.exe' }
  if (-not (Test-Path $EmulatorExe)) { Fail "emulator.exe not found: $EmulatorExe" }
  if (-not (Test-Path $AdbExe)) { Fail "adb.exe not found: $AdbExe" }
  if (-not (Test-Path $ApkPath)) { Fail "APK not found: $ApkPath" }
  $ApkPath = (Get-Item $ApkPath).FullName
  if ($Commit -eq '') {
    $syncPath = Join-Path $repoRoot '.github-sync.json'
    if (-not (Test-Path $syncPath)) { Fail ".github-sync.json not found at $syncPath; pass -Commit explicitly." }
    $Commit = (Get-Content $syncPath -Raw | ConvertFrom-Json).base_commit
    if (-not $Commit) { Fail ".github-sync.json has no base_commit; pass -Commit explicitly." }
  }
  if ($EvidenceDir -eq '') {
    $EvidenceDir = Join-Path $repoRoot ("docs\evidence\emulator-" + (Get-Date -Format 'yyyyMMdd-HHmmss'))
  }
  if (Test-Path $EvidenceDir) { Fail "Evidence directory exists; use a new run timestamp: $EvidenceDir" }
  New-Item -ItemType Directory -Force -Path $EvidenceDir | Out-Null
  $script:EvidenceDir = $EvidenceDir
  $script:AdbExe = $AdbExe
  Write-Output "ENVIRONMENT: EMULATOR (generic x86_64, NOT Tensor G5; functional evidence only)"
  Write-Output "HOST: $env:COMPUTERNAME"
  Write-Output "COMMIT: $Commit"
  Write-Output "SERIAL: $serial"

  # ---- Phase: environment ---------------------------------------------
  $emuVersion = (& $EmulatorExe -version 2>$null | Out-String).Trim() -split "`r`n" | Select-Object -First 1
  $apkHash = (Get-FileHash -Algorithm SHA256 $ApkPath).Hash
  $avdHome = if ($env:ANDROID_AVD_HOME) { $env:ANDROID_AVD_HOME } else { Join-Path $env:USERPROFILE '.android\avd' }
  $avdConfig = Join-Path $avdHome "$AvdName.avd\config.ini"
  if (-not (Test-Path $avdConfig)) { Fail "AVD config not found: $avdConfig. Create the AVD first (new-ramen-qa-avd.ps1)." }
  $configText = Get-Content $avdConfig -Raw
  WriteEvidence 'avd-config.ini' $configText | Out-Null
  $imageSysdir = (($configText -split "`r`n") | Where-Object { $_ -match '^image\.sysdir\.1=' } | ForEach-Object { $_ -replace '^image\.sysdir\.1=', '' } | Select-Object -First 1)
  if ($ImageSdkRoot -eq '') { $ImageSdkRoot = $SdkRoot }
  # Resolve the image to an absolute -sysdir: the emulator binary and the
  # system image may live in different SDKs (work PC: dalex SDK has the
  # emulator, muse-build SDK has the image). -sysdir removes all SDK-root
  # guessing from image lookup. The evidence JSON still records the AVD
  # config's image.sysdir.1, which names the booted image.
  $sysDir = Join-Path $ImageSdkRoot ($imageSysdir.TrimEnd('\'))
  if (-not (Test-Path $sysDir)) { Fail "System image directory not found: $sysDir" }
  Phase 'environment' 'PASS' "emulator=$emuVersion avd=$AvdName image=$imageSysdir apk_sha256=$apkHash"

  # ---- Guard: the port must be free ------------------------------------
  $devList = (& $AdbExe devices 2>$null | Out-String)
  WriteEvidence 'adb-devices-before.txt' $devList | Out-Null
  if ($devList -match [regex]::Escape($serial)) { Fail "$serial is already listed; refusing to reuse or kill an emulator this run did not start." }

  # ---- Phase: launch ---------------------------------------------------
  $emuOut = Join-Path $EvidenceDir 'emulator-stdout.log'
  $emuErr = Join-Path $EvidenceDir 'emulator-stderr.log'
  $evidenceFiles.Add((RelPath $emuOut)); $evidenceFiles.Add((RelPath $emuErr))
  $emuArgs = @('-avd', $AvdName, '-port', "$Port", '-no-window', '-no-audio', '-no-boot-anim', '-wipe-data', '-gpu', 'swiftshader_indirect', '-memory', '4096', '-cores', '4', '-no-snapshot-load', '-no-snapshot-save', '-sysdir', $sysDir)
  # No -prop ro.adb.secure override: tried 2026-11-15, it does not override
  # a user build's setting. The fix is the image choice itself: the QA AVD
  # uses the google_apis (userdebug) image, whose adbd accepts the host key
  # without an on-screen dialog. Playstore images cannot serve headless.
  $emuProc = Start-Process -FilePath $EmulatorExe -ArgumentList $emuArgs -RedirectStandardOutput $emuOut -RedirectStandardError $emuErr -PassThru -WindowStyle Hidden
  Write-Output "Emulator PID: $($emuProc.Id)"
  $deadline = (Get-Date).AddSeconds(120)
  $seen = $false
  $lastList = ''
  while ((Get-Date) -lt $deadline) {
    # Require state "device": the serial appears as "offline" first, and
    # commands issued while offline fail.
    $devList = (& $AdbExe devices 2>$null | Out-String)
    $lastList = ($devList -replace '\s+', ' ').Trim()
    if ($devList -match "(?m)^$([regex]::Escape($serial))\s+device\s*$") { $seen = $true; break }
    if ($emuProc.HasExited) { Fail "Emulator process exited during startup (exit $($emuProc.ExitCode)). See emulator-stderr.log." }
    Start-Sleep -Seconds 5
  }
  if (-not $seen) { Fail "$serial never reached state 'device' within 120s. Last adb devices: $lastList" }
  $deadline = (Get-Date).AddSeconds($BootTimeoutSec)
  $booted = $false
  while ((Get-Date) -lt $deadline) {
    if ((GetProp 'sys.boot_completed') -eq '1') { $booted = $true; break }
    if ($emuProc.HasExited) { Fail "Emulator process exited during boot (exit $($emuProc.ExitCode)). See emulator-stderr.log." }
    Start-Sleep -Seconds 5
  }
  if (-not $booted) { Fail "sys.boot_completed never reached 1 within ${BootTimeoutSec}s." }
  # Prove the target is the emulator before any install.
  $isQemu = GetProp 'ro.kernel.qemu'
  $abi = GetProp 'ro.product.cpu.abi'
  if ($isQemu -ne '1') { Fail "Refusing to proceed: ro.kernel.qemu='$isQemu', expected '1'. Target is not proven to be the emulator." }
  if (-not $abi.StartsWith('x86_64')) { Fail "Refusing to proceed: ro.product.cpu.abi='$abi', expected x86_64. Target is not the emulator." }
  Adb @('shell', 'wm', 'dismiss-keyguard') | Out-Null
  Phase 'launch' 'PASS' "serial=$serial qemu=$isQemu abi=$abi"

  # ---- Phase: install --------------------------------------------------
  $installOut = AdbOut @('install', '-r', $ApkPath)
  WriteEvidence 'adb-install.log' $installOut | Out-Null
  if ($installOut -notmatch 'Success') { Fail "adb install did not report Success. See adb-install.log." }
  $pkgs = AdbOut @('shell', 'pm', 'list', 'packages')
  if ($pkgs -notmatch [regex]::Escape($Package)) { Fail "Package $Package not listed after install." }
  Phase 'install' 'PASS' "installed $Package"

  # ---- Phase: launch ---------------------------------------------------
  Adb @('shell', 'monkey', '-p', $Package, '-c', 'android.intent.category.LAUNCHER', '1') | Out-Null
  Start-Sleep -Seconds 8
  if (-not (PidAlive)) { Fail "Package process not alive 8s after launcher start." }
  if (-not (ResumedHasPackage)) { Fail "Resumed activity does not belong to $Package after launcher start." }
  if (-not (Screencap '01-launcher.png')) { Fail "Launcher screenshot was not a valid PNG." }
  Phase 'launch' 'PASS' "launcher activity resumed, pid alive, screenshot 01-launcher.png"

  # ---- Phase: rotation -------------------------------------------------
  # GameActivity is landscape-locked, so this exercises the launcher
  # activity's survival across a rotation, not the game view.
  $rotBefore = (AdbOut @('shell', 'settings', 'get', 'system', 'accelerometer_rotation')).Trim()
  $userBefore = (AdbOut @('shell', 'settings', 'get', 'system', 'user_rotation')).Trim()
  try {
    Adb @('shell', 'settings', 'put', 'system', 'accelerometer_rotation', '0') | Out-Null
    Adb @('shell', 'settings', 'put', 'system', 'user_rotation', '1') | Out-Null
    Start-Sleep -Seconds 3
    if (-not (PidAlive)) { Fail "Process died across rotation." }
    if (-not (ResumedHasPackage)) { Fail "Resumed activity lost across rotation." }
    if (-not (Screencap '02-rotated.png')) { Fail "Rotated screenshot was not a valid PNG." }
  } finally {
    Adb @('shell', 'settings', 'put', 'system', 'accelerometer_rotation', $rotBefore) | Out-Null
    Adb @('shell', 'settings', 'put', 'system', 'user_rotation', $userBefore) | Out-Null
  }
  Phase 'rotation' 'PASS' "survived rotation, settings restored, screenshot 02-rotated.png"

  # ---- Phase: background + restore -------------------------------------
  Adb @('shell', 'input', 'keyevent', 'KEYCODE_HOME') | Out-Null
  Start-Sleep -Seconds 3
  if (-not (PidAlive)) { Fail "Process died after HOME (background)." }
  Adb @('shell', 'monkey', '-p', $Package, '-c', 'android.intent.category.LAUNCHER', '1') | Out-Null
  Start-Sleep -Seconds 5
  if (-not (PidAlive)) { Fail "Process not alive after restore." }
  if (-not (ResumedHasPackage)) { Fail "Resumed activity does not belong to $Package after restore." }
  if (-not (Screencap '03-restored.png')) { Fail "Restored screenshot was not a valid PNG." }
  Phase 'background_restore' 'PASS' "HOME + relaunch, screenshot 03-restored.png"

  # ---- Phase: permission states (recorded, not judged) -----------------
  $dump = AdbOut @('shell', 'dumpsys', 'package', $Package)
  WriteEvidence 'dumpsys-package.txt' $dump | Out-Null
  if ($dump.Length -lt 100 -or $dump -notmatch [regex]::Escape($Package)) { Fail "dumpsys package output unusable." }
  Phase 'permission_states' 'PASS' "dumpsys captured (grant states recorded, not asserted)"

  # ---- Phase: crash scan -----------------------------------------------
  $logcat = AdbOut @('logcat', '-d')
  WriteEvidence 'logcat.txt' $logcat | Out-Null
  $fatals = @($logcat -split "`r`n" | Where-Object { $_ -match 'FATAL EXCEPTION' -and $_ -match [regex]::Escape($Package) })
  if ($fatals.Count -gt 0) { Fail "Logcat shows FATAL EXCEPTION lines mentioning $Package. See logcat.txt." }
  Phase 'crash_scan' 'PASS' "no FATAL EXCEPTION lines mentioning $Package"
}
catch {
  $errText = "$_"
  Write-Output "ERROR: $errText"
  Phase 'run' 'FAIL' $errText
}
finally {
  # ---- Teardown: always kill ONLY the emulator this run started --------
  if ($emuProc -ne $null -and -not $emuProc.HasExited) {
    try { Adb @('emu', 'kill') | Out-Null } catch { Write-Output "emu kill failed (ignored): $_" }
    if (-not $emuProc.WaitForExit(30000)) {
      Write-Output "Emulator PID $($emuProc.Id) did not exit after emu kill; stopping our own process only."
      try { Stop-Process -Id $emuProc.Id -Force -ErrorAction Stop } catch { Write-Output "Stop-Process failed: $_" }
    }
  }
  $gone = ($emuProc -eq $null) -or $emuProc.HasExited
  Phase 'teardown' $(if ($gone) { 'PASS' } else { 'FAIL' }) "emulator process exited=$gone"
}

$failed = @($phases | Where-Object { $_.result -eq 'FAIL' })
$verdict = if ($failed.Count -eq 0) { 'PASS' } else { 'FAIL' }
if ($EvidenceDir -ne '' -and (Test-Path $EvidenceDir)) {
  $report = [pscustomobject]@{
    environment      = 'EMULATOR'
    environment_note = 'Generic x86_64 emulator, NOT Tensor G5. Functional evidence only; never Pixel performance, thermals, TPU, or feel.'
    host             = $env:COMPUTERNAME
    emulator_version = $emuVersion
    avd              = $AvdName
    image_sysdir     = $imageSysdir
    apk              = [pscustomobject]@{ path = $ApkPath; sha256 = $apkHash }
    commit           = $Commit
    package          = $Package
    serial           = $serial
    result           = $verdict
    phases           = $phases
    evidence         = $evidenceFiles
  }
  $reportJson = $report | ConvertTo-Json -Depth 6
  [IO.File]::WriteAllText((Join-Path $EvidenceDir 'emulator-evidence.json'), $reportJson, $utf8)
  Write-Output "EVIDENCE: $EvidenceDir"
}
Write-Output "VERDICT: $verdict"
if ($verdict -ne 'PASS') { exit 1 }
exit 0
