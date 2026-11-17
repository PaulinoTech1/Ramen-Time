# list-controller-sources.ps1 - write a javac @argfile with every controller source.
#
# Used by tests/run-controllers-compile.cmd so the compile-only gate always
# covers the whole controllers package (including new files) instead of a
# hand-maintained list that drifts. Adds the diagnostics CutsceneVideos
# stand-in: GameActivity needs it outside Gradle, where there is no app R class.
#   powershell -File tools/list-controller-sources.ps1 OUT.txt
param([Parameter(Mandatory)][string]$Out)
$ErrorActionPreference = 'Stop'
$root = Resolve-Path "$PSScriptRoot/.."
$sources = @(Get-ChildItem "$root/app/src/main/java/com/ramentime/game/controllers" -Recurse -File -Filter *.java | Sort-Object FullName)
$sources += Get-Item "$root/controller-diagnostics/src/main/java/com/ramentime/game/CutsceneVideos.java"
# Forward slashes + quotes: javac argfiles treat backslash as an escape inside quotes.
$lines = $sources | ForEach-Object { '"' + ($_.FullName -replace '\\', '/') + '"' }
Set-Content -Path $Out -Value $lines -Encoding ascii
Write-Host "controller sources: $($sources.Count)"
