param(
 [Parameter(Mandatory=$true)][string]$Serial,
 [Parameter(Mandatory=$true)][string]$SigningKeystore,
 [string]$Sdk="$env:LOCALAPPDATA/Android/Sdk",
 [switch]$Install
)
# Prepare an update for the existing game. Never uninstall, clear data or start New Game.
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$package='com.ramentime.controllers'
$adb=Join-Path $Sdk 'platform-tools/adb.exe'
$bt=Join-Path $Sdk 'build-tools/36.0.0'
$env:JAVA_HOME='C:\Program Files\Android\Android Studio\jbr'
function Checked([string]$exe,[string[]]$Arguments) {
 # Windows PowerShell represents native stderr as ErrorRecord, even on success.
 # Capture both streams, then judge the command by its actual exit code.
 $ErrorActionPreference='Continue'
 $lines=@(& $exe @Arguments 2>&1)
 if($LASTEXITCODE -ne 0) { throw "$exe failed: $($lines -join "`n")" }
 return ($lines -join "`n")
}
function Certificate([string]$apk) {
 $result=Checked "$bt/apksigner.bat" @('verify','--print-certs',$apk)
 $match=[regex]::Match($result,'Signer #1 certificate SHA-256 digest: ([0-9a-fA-F]+)')
 if(!$match.Success) { throw 'Signing certificate could not be determined.' }
 return $match.Groups[1].Value.ToLowerInvariant()
}
function InstalledPath {
 $paths=Checked $adb @('-s',$Serial,'shell','pm','path',$package)
 # The ^...$ anchors without the Multiline flag match the whole string only,
 # so a split APK (pm path prints one package: line per APK) cannot match at
 # all. This is the exactly-one check, not a take-the-first-match.
 $pathMatch=[regex]::Match($paths,'^package:([^\r\n]+)$')
 if(!$pathMatch.Success) { throw 'Expected exactly one installed game APK; missing/split package needs review.' }
 return $pathMatch.Groups[1].Value.Trim()
}
if(!(Test-Path -LiteralPath $SigningKeystore -PathType Leaf)) { throw 'Existing game signing key required.' }
$installedPath=InstalledPath
$stamp=Get-Date -Format 'yyMMdd-HHmmssfff'
$evidence=Join-Path $root "docs/evidence/u-$stamp"
$build=Join-Path $root ".tools/b-$stamp"
New-Item -ItemType Directory $evidence,$build | Out-Null
Checked $adb @('-s',$Serial,'pull',$installedPath,"$evidence/before.apk") | Out-File "$evidence/pull-before.log"
$beforeInfo=Checked "$bt/aapt2.exe" @('dump','badging',"$evidence/before.apk")
$beforeInfo | Out-File "$evidence/before-package.txt"
& "$PSScriptRoot/build-controller-diagnostics.ps1" -Sdk $Sdk -IncludeNative -SigningKeystore $SigningKeystore -BuildDirectory $build *> "$evidence/build.log"
if($LASTEXITCODE -ne 0) { throw "Build failed; see $evidence/build.log" }
$candidate=Join-Path $build 'controller-diagnostics-debug.apk'
Checked "$env:JAVA_HOME/bin/java.exe" @('--source','17',"$PSScriptRoot/VerifyApkMusic.java",$candidate,"$root/app/src/main/assets/music") | Out-File "$evidence/music-assets.log"
Add-Type -AssemblyName System.IO.Compression.FileSystem
$zip=[IO.Compression.ZipFile]::OpenRead($candidate)
try {
 if(@($zip.Entries | Where-Object { $_.FullName.Contains('\') }).Count) { throw 'APK contains backslash asset paths.' }
 foreach($track in @('hope-battle.ogg','medieval-fair-loop.ogg')) {
  $entry=$zip.GetEntry("assets/music/$track")
  if(!$entry -or $entry.CompressedLength -ne $entry.Length) { throw "Music asset missing or compressed: $track" }
  $stream=$entry.Open(); $sha=[Security.Cryptography.SHA256]::Create()
  try { $assetHash=([BitConverter]::ToString($sha.ComputeHash($stream))).Replace('-','') } finally { $stream.Dispose(); $sha.Dispose() }
  if($assetHash -ne (Get-FileHash "$root/app/src/main/assets/music/$track" -Algorithm SHA256).Hash) { throw "Music asset bytes differ: $track" }
 }
} finally { $zip.Dispose() }
$info=Checked "$bt/aapt2.exe" @('dump','badging',$candidate)
$info | Out-File "$evidence/candidate-package.txt"
if($info -notmatch "package: name='$([regex]::Escape($package))'") { throw 'Package differs from the installed game.' }
$oldMatch=[regex]::Match($beforeInfo,"versionCode='(\d*)'") # Legacy manifest omits version; Android treats it as zero.
$newMatch=[regex]::Match($info,"versionCode='(\d+)'")
if(!$oldMatch.Success -or !$newMatch.Success) { throw 'Package version unavailable.' }
if([long]$newMatch.Groups[1].Value -lt [long]$oldMatch.Groups[1].Value) { throw 'Candidate would downgrade the installed game.' }
$certificate=Certificate "$evidence/before.apk"
if((Certificate $candidate) -ne $certificate) { throw 'Signing certificate mismatch; refusing installation.' }
$jni=Checked "$Sdk/ndk/29.0.14206865/toolchains/llvm/prebuilt/windows-x86_64/bin/llvm-nm.exe" @('-D','--defined-only',"$root/.tools/native-package/lib/arm64-v8a/libramentime.so")
$java=Get-Content "$root/app/src/main/java/com/ramentime/game/controllers/GameActivity.java" -Raw
$bindings=[regex]::Matches($java,'private native \S+ (\w+)\(')
foreach($binding in $bindings) {
 $symbol='Java_com_ramentime_game_controllers_GameActivity_'+$binding.Groups[1].Value
 if($jni -notmatch ('\b'+[regex]::Escape($symbol)+'\b')) { throw "Missing JNI binding: $symbol" }
}
New-Item -ItemType Directory -Force "$root/artifacts" | Out-Null
$artifact=Join-Path $root "artifacts/rt-$stamp.apk"
Copy-Item -LiteralPath $candidate -Destination $artifact
$hash=(Get-FileHash $artifact -Algorithm SHA256).Hash
@{ package=$package; versionCode=[long]$newMatch.Groups[1].Value; certificateSHA256=$certificate; apkSHA256=$hash; jniBindings=$bindings.Count; artifact=$artifact; installed=$false } | ConvertTo-Json | Set-Content "$evidence/result.json"
Write-Output "Prepared $artifact; $($bindings.Count) JNI bindings verified; package and certificate match."
if($Install) {
 # Recheck device identity after the build before changing anything.
 if((InstalledPath) -ne $installedPath) { throw 'Installed package changed during preparation; rerun.' }
 Checked $adb @('-s',$Serial,'install','-r',$artifact) | Out-File "$evidence/install.log"
 $afterPath=InstalledPath
 Checked $adb @('-s',$Serial,'pull',$afterPath,"$evidence/after.apk") | Out-File "$evidence/pull-after.log"
 if((Get-FileHash "$evidence/after.apk" -Algorithm SHA256).Hash -ne $hash) { throw 'Installed APK hash differs from candidate.' }
 @{ package=$package; apkSHA256=$hash; artifact=$artifact; installed=$true; dataCleared=$false; newGameStarted=$false } | ConvertTo-Json | Set-Content "$evidence/installation.json"
 Write-Output 'Existing game updated; installed APK hash verified. No launch or New Game requested.'
}
