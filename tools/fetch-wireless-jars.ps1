# fetch-wireless-jars.ps1: download + SHA-1-verify the three pinned jars
# the wireless controller code compiles and runs against. The jars live
# in .tools\wireless-jars (a cache, never committed): present + hash-OK
# means no download. A hash mismatch deletes the file and fails loudly;
# a failed download fails loudly. Nothing proceeds on an unverified jar.
#
# Pinned versions (Milestone B audit + Boss review):
#   org.java-websocket:Java-WebSocket:1.6.0  (140,686 bytes)
#   io.nayuki:qrcodegen:1.8.0                (38,132 bytes)
#   org.slf4j:slf4j-api:2.0.13                (68,605 bytes, compile-scope dep of Java-WebSocket)
# True jar cost: 247,423 bytes before web assets. No slf4j binding ships.
param([string]$CacheDir = ".tools\wireless-jars")
$ErrorActionPreference = 'Stop'
$jars = @(
  @{ Name = 'Java-WebSocket-1.6.0.jar'; Url = 'https://repo1.maven.org/maven2/org/java-websocket/Java-WebSocket/1.6.0/Java-WebSocket-1.6.0.jar'; Sha1 = '52d7f6dc1b06607d4d12e438c840c25f1a0bb854' },
  @{ Name = 'qrcodegen-1.8.0.jar'; Url = 'https://repo1.maven.org/maven2/io/nayuki/qrcodegen/1.8.0/qrcodegen-1.8.0.jar'; Sha1 = 'f30b3bd825bfe374f53b8f02e19f4896af3aa909' },
  @{ Name = 'slf4j-api-2.0.13.jar'; Url = 'https://repo1.maven.org/maven2/org/slf4j/slf4j-api/2.0.13/slf4j-api-2.0.13.jar'; Sha1 = '80229737f704b121a318bba5d5deacbcf395bc77' }
)
if (-not (Test-Path $CacheDir)) { New-Item -ItemType Directory -Path $CacheDir | Out-Null }
foreach ($jar in $jars) {
  $path = Join-Path $CacheDir $jar.Name
  $ok = $false
  if (Test-Path $path) {
    $actual = (Get-FileHash -Algorithm SHA1 -Path $path).Hash.ToLowerInvariant()
    if ($actual -eq $jar.Sha1) { $ok = $true; Write-Host "wireless jar cached: $($jar.Name)" }
    else { Write-Host "wireless jar hash mismatch, re-downloading: $($jar.Name)"; Remove-Item $path -Force }
  }
  if (-not $ok) {
    Write-Host "downloading $($jar.Name) from Maven Central..."
    Invoke-WebRequest -Uri $jar.Url -OutFile $path -UseBasicParsing
    $actual = (Get-FileHash -Algorithm SHA1 -Path $path).Hash.ToLowerInvariant()
    if ($actual -ne $jar.Sha1) {
      Remove-Item $path -Force -ErrorAction SilentlyContinue
      throw "SHA-1 mismatch for $($jar.Name): got $actual, want $($jar.Sha1)"
    }
    Write-Host "wireless jar verified: $($jar.Name)"
  }
}
Write-Host "wireless jars ready in $CacheDir"
