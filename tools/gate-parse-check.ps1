# Parse check for the Windows gate script. Fails (exit 1) on any PowerShell
# syntax error in tools/verify-gameplay.ps1, without running the gate.
# Usage: powershell -NoProfile -File tools\gate-parse-check.ps1
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$gate = Join-Path $root 'tools\verify-gameplay.ps1'
$errors = $null
$tokens = $null
[void][System.Management.Automation.Language.Parser]::ParseFile($gate, [ref]$tokens, [ref]$errors)
if ($errors -and $errors.Count -gt 0) {
    foreach ($e in $errors) { Write-Output ("PARSE ERROR line {0}: {1}" -f $e.Extent.StartLineNumber, $e.Message) }
    exit 1
}
Write-Output 'gate-parse-check: verify-gameplay.ps1 parses'
exit 0
