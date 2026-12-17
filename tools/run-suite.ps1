# Build one host test target and run it; prints the exit code and the
# first failure line. Usage: powershell -File tools\run-suite.ps1 voice_tests [-jobs 4]
# Needs an existing host-build (run tools\run-host-gate.cmd once) and
# the MSVC environment from tests\vsdev.cmd.
param([Parameter(Mandatory=$true)][string]$t, [int]$jobs = 4)
Set-Location (Split-Path -Parent $PSScriptRoot)
$log = "host-build\suite-$t.log"
cmd /c "call tests\vsdev.cmd && cmake --build host-build --target $t -- -j $jobs" > $log 2>&1
if ($LASTEXITCODE -ne 0) {
  "BUILD FAIL $t (log: $log)"
  Select-String -Path $log -Pattern "error C" | Select-Object -First 3 | ForEach-Object { $_.Line.Substring(0,[Math]::Min(220,$_.Line.Length)) }
  exit 1
}
$exe = (Get-ChildItem -Path "host-build" -Recurse -Filter "$t.exe" | Select-Object -First 1).FullName
$out = & $exe 2>&1 | Out-String
$code = $LASTEXITCODE
"$t exit=$code"
($out -split "`n" | Where-Object { $_ -match "FAIL|assert|failed|checks passed" } | Select-Object -First 2) -join "`n"
exit $code
