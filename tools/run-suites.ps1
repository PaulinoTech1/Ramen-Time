# Build several host test targets in one parallel cmake call, then run
# each exe and print "name | exit=N | first failure line".
# Usage: powershell -File tools\run-suites.ps1 -targets voice_tests,fight_hud_tests [-jobs 4]
# Keep -jobs low when memory is short (a 16-job build was killed for low
# memory on a 13 GB machine). Needs an existing host-build and tests\vsdev.cmd.
param([Parameter(Mandatory=$true)][string[]]$targets, [int]$jobs = 4)
Set-Location (Split-Path -Parent $PSScriptRoot)
# powershell -File passes "a,b" as one string; accept both forms.
$targets = @($targets | ForEach-Object { $_ -split "," } | ForEach-Object { $_.Trim() } | Where-Object { $_ })
$log = "host-build\suites-build.log"
$t = $targets -join " "
cmd /c "call tests\vsdev.cmd && cmake --build host-build --target $t -- -j $jobs -k 0" > $log 2>&1
"BUILD_EXIT=$LASTEXITCODE (log: $log)"
$failed = 0
foreach ($name in $targets) {
  $exe = (Get-ChildItem -Path "host-build" -Recurse -Filter "$name.exe" | Select-Object -First 1).FullName
  if (-not $exe) { "$name | NO EXE"; $failed++; continue }
  $out = & $exe 2>&1 | Out-String
  $code = $LASTEXITCODE
  if ($code -ne 0) { $failed++ }
  $first = ($out -split "`n" | Where-Object { $_ -match "FAIL|assert|failed|Exception" } | Select-Object -First 1)
  if ($first) { $first = $first.Trim() }
  "$name | exit=$code | $first"
}
exit $failed
