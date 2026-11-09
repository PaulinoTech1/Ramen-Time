param([Parameter(Mandatory=$true)][string[]]$Suites,[Parameter(Mandatory=$true)][string]$EvidenceDirectory)
# Resolve the evidence path against the caller's directory first, then work
# from the repo root so the relative .tools/, tests/ and /I . paths below work
# no matter where this script is invoked from.
$EvidenceDirectory=[IO.Path]::GetFullPath($EvidenceDirectory)
Set-Location (Split-Path $PSScriptRoot -Parent)
$ErrorActionPreference='Stop'
New-Item -ItemType Directory -Force $EvidenceDirectory,'.tools' | Out-Null
$results=@()
foreach($suite in $Suites) {
 if($suite -notmatch '^[a-z0-9_]+$') { throw 'Invalid native suite name.' }
 $compilerScript=".tools\compile-focused-$suite.cmd"
 @(
  '@echo off',
  'call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul',
  'if errorlevel 1 exit /b 1',
  "cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\${suite}_tests.cpp /Fe:.tools\focused_$suite.exe /Fo:.tools\focused_$suite.obj",
  'exit /b %ERRORLEVEL%'
 ) | Set-Content $compilerScript
 $log=Join-Path $EvidenceDirectory "$suite.log"
 # Capture native stderr notes without judging them by PowerShell's stream type.
 $ErrorActionPreference='Continue'
 & cmd.exe /d /c $compilerScript > $log 2>&1
 $compileCode=$LASTEXITCODE; $runCode=$null; $marker=$false
 if($compileCode -eq 0) {
  # Run directly: a batch loop can lose a signed Windows crash exit code.
  & ".tools/focused_$suite.exe" >> $log 2>&1
  $runCode=$LASTEXITCODE
  $marker=([IO.File]::ReadAllText((Join-Path $PWD $log)) -match 'PASS|passed|ALL GREEN')
 }
 $ErrorActionPreference='Stop'
 $passed=$compileCode -eq 0 -and $runCode -eq 0 -and $marker
 $results+=@{suite=$suite;compileExit=$compileCode;runExit=$runCode;completionMarker=$marker;passed=$passed}
 Write-Output "$suite : $(if($passed){'PASS'}else{'FAIL'}) (compile=$compileCode run=$runCode)"
}
$results | ConvertTo-Json | Set-Content (Join-Path $EvidenceDirectory 'results.json')
if(@($results | Where-Object { !$_.passed }).Count) { throw "Native checks failed. Evidence: $EvidenceDirectory" }
