[CmdletBinding()]
param(
    [Parameter(Mandatory)]
    [ValidatePattern('^[a-zA-Z0-9_.:\[\]-]+$')]
    [string]$Serial,
    [switch]$Offline
)

$ErrorActionPreference = 'Stop'
$package = 'com.ramentime.preview'
$sdk = $env:ANDROID_HOME
if (!$sdk) { $sdk = Join-Path $env:LOCALAPPDATA 'Android/Sdk' }
$adb = Join-Path $sdk 'platform-tools/adb.exe'
$aapt2 = Get-ChildItem (Join-Path $sdk 'build-tools') -Directory |
    Sort-Object Name -Descending |
    ForEach-Object { Join-Path $_.FullName 'aapt2.exe' } |
    Where-Object { Test-Path -LiteralPath $_ -PathType Leaf } |
    Select-Object -First 1
if (!(Test-Path -LiteralPath $adb -PathType Leaf) -or !$aapt2) {
    throw 'Install Android SDK Platform-Tools and Build-Tools.'
}
if (!$env:RAMEN_DEBUG_KEYSTORE -or !(Test-Path -LiteralPath $env:RAMEN_DEBUG_KEYSTORE -PathType Leaf)) {
    throw 'Set RAMEN_DEBUG_KEYSTORE to an existing debug keystore.'
}

$model = & $adb -s $Serial shell getprop ro.product.model
if ($LASTEXITCODE -ne 0 -or $model -notmatch '^Pixel') {
    throw 'Select an online Pixel serial from adb devices -l.'
}

Push-Location (Join-Path $PSScriptRoot '..')
try {
    $gradleArgs = @(':app:assembleDebug', '--console=plain')
    if ($Offline) { $gradleArgs += '--offline' }
    & .\gradlew.bat @gradleArgs "-PramenApplicationId=$package" '-PramenAppLabel=Ramen Time Preview'
    if ($LASTEXITCODE -ne 0) { throw 'Preview build failed.' }

    $apk = (Resolve-Path 'app/build/outputs/apk/debug/app-debug.apk').Path
    $badging = & $aapt2 dump badging $apk
    if ($LASTEXITCODE -ne 0 -or !($badging -match "^package: name='$([regex]::Escape($package))' ")) {
        throw "APK identity check failed. Expected $package."
    }
    $launcher = $badging | Select-String "^launchable-activity: name='([^']+)'" | Select-Object -First 1
    if (!$launcher) { throw 'The preview APK has no launcher activity.' }
    $activity = $launcher.Matches[0].Groups[1].Value

    & $adb -s $Serial install -r $apk
    if ($LASTEXITCODE -ne 0) { throw 'Preview install failed.' }
    $launch = & $adb -s $Serial shell am start -W -n "$package/$activity"
    $launch
    if ($LASTEXITCODE -ne 0 -or !($launch -match '^Status: ok\s*$')) {
        throw 'Android did not confirm the preview launch.'
    }
}
finally {
    Pop-Location
}
