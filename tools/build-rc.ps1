# build-rc.ps1 - build a device APK and refuse it unless its identity and signer are right.
#
#   powershell -ExecutionPolicy Bypass -File tools\build-rc.ps1 -VersionCode 120 -VersionName 0.1.120-hw0
#     [-ApplicationId com.ramentime.hwtest] [-Label "Ramen Time HWTest"]
#     [-Keystore %USERPROFILE%\.android\debug.keystore] [-ExpectedCertPrefix 8f69835b,6c323ad9]
#
# Finished-product plan, Task 0.3. Builds :app:assembleDebug with explicit
# package, label and version, then checks with aapt2 and apksigner that the
# APK carries exactly those values, the ControllerActivity launcher, and a
# signer whose certificate SHA-256 starts with one of ExpectedCertPrefix.
# Two PCs build (owner decision 2026-12-16), each with its own debug key:
# 8f69835b (the owner's PC, the key of the installed com.ramentime.game) and
# 6c323ad9 (PS5KILLER). Test packages accept either. A com.ramentime.game
# build accepts only 8f69835b, the one key that can install over the owner's
# campaign without an uninstall. On success it copies the APK
# to .tools\apk\<ApplicationId>-<VersionName>.apk and prints RC_APK= and
# RC_SHA256=. Any mismatch prints "build-rc: <what> expected <x> got <y>"
# and exits 1. It never installs anything and never reads key material: the
# keystore path goes to Gradle only.
param(
  [Parameter(Mandatory=$true)][int]$VersionCode,
  [Parameter(Mandatory=$true)][string]$VersionName,
  [string]$ApplicationId = 'com.ramentime.hwtest',
  [string]$Label = 'Ramen Time HWTest',
  [string]$Keystore = "$env:USERPROFILE\.android\debug.keystore",
  [string[]]$ExpectedCertPrefix = @('8f69835b','6c323ad9')
)
$OwnerGameKey = '8f69835b' # signs the installed com.ramentime.game
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/..").Path
Set-Location $root
function Fail([string]$what, [string]$expected, [string]$got) {
  Write-Host "build-rc: $what expected $expected got $got"
  exit 1
}
if (-not $env:JAVA_HOME) { $env:JAVA_HOME = 'C:\Program Files\Android\Android Studio\jbr' }

# SDK: local.properties sdk.dir, else ANDROID_HOME, else the default install.
$sdk = $null
if (Test-Path -LiteralPath 'local.properties') {
  $line = Get-Content -LiteralPath 'local.properties' | Where-Object { $_ -match '^\s*sdk\.dir\s*=' } | Select-Object -First 1
  if ($line) { $sdk = ($line -replace '^\s*sdk\.dir\s*=\s*', '') -replace '\\:', ':' -replace '\\\\', '\' }
}
if (-not $sdk) { $sdk = $env:ANDROID_HOME }
if (-not $sdk) { $sdk = "$env:LOCALAPPDATA\Android\Sdk" }
if (-not $env:ANDROID_HOME) { $env:ANDROID_HOME = $sdk }
$bt = Join-Path $sdk 'build-tools\36.0.0'
if (-not (Test-Path -LiteralPath (Join-Path $bt 'aapt2.exe'))) { Fail 'build-tools' "$bt\aapt2.exe" 'missing' }

# 1. Build.
& .\gradlew.bat :app:assembleDebug --console=plain `
  "-PramenDebugKeystore=$Keystore" "-PramenApplicationId=$ApplicationId" "-PramenAppLabel=$Label" `
  "-PramenVersionCode=$VersionCode" "-PramenVersionName=$VersionName"
if ($LASTEXITCODE -ne 0) { Fail 'gradle exit code' '0' "$LASTEXITCODE" }

# 2. Find the APK.
$apk = Join-Path $root 'app\build\outputs\apk\debug\app-debug.apk'
if (-not (Test-Path -LiteralPath $apk)) { Fail 'APK' $apk 'missing' }

# 3. Identity (aapt2).
$badging = (& (Join-Path $bt 'aapt2.exe') dump badging $apk) -join "`n"
if ($LASTEXITCODE -ne 0) { Fail 'aapt2 exit code' '0' "$LASTEXITCODE" }
$pkg = [regex]::Match($badging, "package: name='([^']*)' versionCode='([^']*)' versionName='([^']*)'")
if (-not $pkg.Success) { Fail 'package line' 'present' 'missing' }
if ($pkg.Groups[1].Value -ne $ApplicationId) { Fail 'package name' $ApplicationId $pkg.Groups[1].Value }
if ($pkg.Groups[2].Value -ne "$VersionCode") { Fail 'versionCode' "$VersionCode" $pkg.Groups[2].Value }
if ($pkg.Groups[3].Value -ne $VersionName) { Fail 'versionName' $VersionName $pkg.Groups[3].Value }
$launcher = [regex]::Match($badging, "launchable-activity: name='([^']*)'")
if ($launcher.Groups[1].Value -ne 'com.ramentime.game.controllers.ControllerActivity') {
  Fail 'launchable-activity' 'com.ramentime.game.controllers.ControllerActivity' $launcher.Groups[1].Value
}
$appLabel = [regex]::Match($badging, "application-label:'([^']*)'")
if ($appLabel.Groups[1].Value -ne $Label) { Fail 'application-label' $Label $appLabel.Groups[1].Value }

# 4. Signer (apksigner).
$certs = (& (Join-Path $bt 'apksigner.bat') verify --print-certs $apk) -join "`n"
if ($LASTEXITCODE -ne 0) { Fail 'apksigner verify exit code' '0' "$LASTEXITCODE" }
$digest = [regex]::Match($certs, 'Signer #1 certificate SHA-256 digest: ([0-9a-fA-F]+)')
if (-not $digest.Success) { Fail 'signer certificate' 'present' 'missing' }
$got = $digest.Groups[1].Value.ToLowerInvariant()
$allowed = @($ExpectedCertPrefix | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim().ToLowerInvariant() } | Where-Object { $_ }) # -File passes 'a,b' as one string
if ($ApplicationId -eq 'com.ramentime.game') { $allowed = @($OwnerGameKey) } # only the owner's key updates the owner's game in place
if (-not ($allowed | Where-Object { $got.StartsWith($_) })) { Fail 'signer SHA-256 prefix' ($allowed -join ' or ') $got }

# 5. Archive and report.
$outDir = Join-Path $root '.tools\apk'
New-Item -ItemType Directory -Force -Path $outDir | Out-Null
$out = Join-Path $outDir "$ApplicationId-$VersionName.apk"
Copy-Item -LiteralPath $apk -Destination $out -Force
$hash = (Get-FileHash -LiteralPath $out -Algorithm SHA256).Hash.ToLowerInvariant()
Write-Host "RC_APK=.tools\apk\$ApplicationId-$VersionName.apk"
Write-Host "RC_SHA256=$hash"
exit 0
