param([switch]$RerunTasks,[string]$Label='gameplay-final')
# Android-only build and host verification. Never installs or cleans.
$ErrorActionPreference='Continue'
Set-Location (Split-Path $PSScriptRoot -Parent)
$env:JAVA_HOME='C:\Program Files\Android\Android Studio\jbr'
$step=Join-Path 'docs/evidence' ($Label+'-'+(Get-Date -Format 'yyyyMMdd-HHmmss'))
if(Test-Path $step) { throw 'Evidence directory exists; use a new run timestamp.' }
New-Item -ItemType Directory $step | Out-Null
$utf8=New-Object System.Text.UTF8Encoding($false)
function Redact([string]$text) {
 foreach($value in @($env:USERNAME,$env:COMPUTERNAME)) { if($value) { $text=$text -replace [regex]::Escape($value),'[REDACTED]' } }
 return $text
}
function SourceFingerprint {
 $paths=@('CMakeLists.txt','app/build.gradle.kts','controller-diagnostics/build.gradle.kts')
 foreach($dir in @('app/src','gameplay','tests')) { $paths+=@(Get-ChildItem $dir -Recurse -File | ForEach-Object { $_.FullName }) }
 return (($paths | Sort-Object | ForEach-Object { $hash=Get-FileHash -Algorithm SHA256 $_; (Redact $hash.Path)+' '+$hash.Hash }) -join "`n")
}
function Invoke-Logged([string]$command,[string[]]$arguments,[string]$name) {
 & $command @arguments 2>&1 | ForEach-Object { Redact "$_" } | Tee-Object (Join-Path $step "$name.log") | Out-Host
 $code=$LASTEXITCODE
 [IO.File]::AppendAllText((Join-Path $PWD (Join-Path $step 'exit-codes.txt')), "$name=$code`n",$utf8)
 return $code
}
$before=SourceFingerprint
[IO.File]::WriteAllText((Join-Path $PWD (Join-Path $step 'source-sha256.txt')),$before,$utf8)
$argsList=@(':app:assembleDebug',':app:assembleDebugAndroidTest',':app:testDebugUnitTest',':app:lintDebug',':controller-diagnostics:assembleDebug','--console=plain')
if($RerunTasks) { $argsList+='--rerun-tasks' }
$failed=0
# Only results written by THIS run count. Stale XML from an earlier build must never
# be reported as this gate's JUnit totals (a gradle failure leaves them behind).
$gateStart=Get-Date
$code=Invoke-Logged '.\gradlew.bat' $argsList 'gradle'; if($code -ne 0) { $failed++ }
$runnerFailed=0
foreach($runner in @('host','arena','boss','boss-feedback','boss-flow','chicken-pressure','arrival','cooperative','phoenix','poltriumph','checkpoint','pickup','collision3d','opening','restaurant','narrative','cat','weather','world','sites','tether','seamless-loading','transition-residency','seamless-gate','seamless-camera','profile','winter','fortune','dialogue','area-dialogue','area-dialogue-more','walkup-speakers','players','character-profile','save-migration','jni-contract','twelve-player','twelve-player-soak','profile-routing','camera-accommodation','counter-seats','world-systems','phase-f-checks','boss-scaling','save-progression','quests','story','culinary','cooking','customer','progression-integration','bowl-builder','narrative-validation','cooperative-builds','mastery','noodle','bowl-builder-display','box-batch','black-hole','poison-pool','pixel-feedback','geno','combat-validation','pressure-challenge','boss-registry','kettle-warden','kettle-world','brine-matriarch','chalk-comb','lattice-bantam','blizzard-broody','orchard-hen','chimney-rooster','bellringer','archivist-chick','broth-broker','lantern-fowl','boss-models-a','boss-models-b','boss-models-c','fourteen-seals-integration','fourteen-seals-campaign','qte','cinematic','fourth-egg','camera','mesh','models','environment','pause-menu','world-map','phase-cinematic','regional-cinematic','susano-cinematics','census-glassbeak','census-glassbeak-world','campaign','convergence','historical-landmarks','historical-easter-eggs','street-connectivity','miss-ramen-exterior','miss-ramen-interior','totality-wall','worcester-common','kelley-scene','common-scene','lake-scene','union-station','portland-scene','mechanics-hall','blackstone-canal','canal-scene','bancroft-tower','green-hill-park','antiquarian-society','vistas','historical-map','susano','secret-ending','xp-awards','hurricane-bettys-exterior','hurricane-bettys-interior','southbridge-npcs','southbridge-scene','domain-wiring','broth-walkers','public-art','pigs','pigs-world','chashu-heat','pig-difficulty','tonkotsu-emulsion','truffle-trial','pig-mechanics','guard','display-scaling','regional-presentation','golden-rematch','stuggle-brother','turtle-boy','scooter','worcester-npcs','pedestrians','norwich-scene','npc-memory','technocopia','technocopia-scene','session-integration','music-assets','walkin','progression','baseline','nightmare','counter-input','visuals','reward-save','fireball','market-space','market-scene','market-interior','pause-navigation','lobby-navigation','java-checks','controller-registry','controller-mapper','layout-format','wireless-checks','controllers-compile','debate','restaurant-quest','competition','festival','late-night','gl-state','stream','box-instance','actor-pose','street-kit','atmosphere','visual-test-util','polish-kit','render-cost','player-models','player-number','npc-model','render-cache','perf-scaling','haptic-events','haptic-router','virtual-gamepad','acceptance-matrix','save-integrity','exploration-guide','companion-label','boss-disc','post-fight-retry','moves-tutorial','anime-figure','golden-phase1','golden-phases','susano-model','market-showcase','anime-breathing','anime-templates','anime-qa','npc-separation','npc-selection','voice','district-cache','fight-hud','text-focus','upscale-manifest','upscale-selection','upscale-miss-policy','upscale-thermal-policy','upscale-gl','egg-guarantee','arena-zone','arena-lethality','npc-scheduler','npc-density','npc-mesh-cache','npc-lod','npc-resident','gpu-timeline','disconnect-fairness','post-defeat-errand','replay','telemetry','qa-lab','entry-state','validation-env','mathadv-baseline','mathadv-phase1','mathadv-boss-sweep','mathadv-phase6','long-duration-soak','pickup-feedback','lock-aim','transition-cutscene','domain-show','amaterasu-flame','guard-aware-routes','guard-guidance-both-routes','fight-end-travel','guidance-fixes','r1-journal-story','r1-guidance-map','r1-record-crosscheck','r1-mirror','r1-derivation','r1-resolver','r1-journal-repoint','r1-journal-stage','r1-m4-guidance','r1-m4-markers','r1-m5','r1-review-fix','r4-journal','boss-suite-s0','counter-collect-guard','canal-retreat','tour-beat-interrupt','poltriumph-rescue','market-story-guard','counter-rest','counter-story-branch','boss-suite-s1','boss-suite-s1-isolation','boss-suite-s2','boss-suite-s3','regional-wipe-retry','phase-stage-display','venue-name-agreement','r3-handoff','wayfinding','wipe-disconnect','first-fight-attacks','gate-transition','r2-active','r2-bridge','r2-journal-query','historical-npcs','job-pool','arena-props','signal-tests','errand-xp-tests','charge-stack','h-torn-commit','h-batch','h-teach','walking-space','boss-overhead-bar','boss-resident','market-npc-clipping','npc-tpu-brain')) {
 $code=Invoke-Logged 'cmd.exe' @('/c',"tests\run-$runner.cmd") $runner
 if($code -ne 0) { $runnerFailed++ }
 if($runner -eq 'controllers-compile') { $controllersCode=$code }
}
# A-F2 (Grok G-037): a controllers-compile SKIP exits 0, exactly like a
# compile, so the gate output must distinguish them. The .cmd writes a
# SKIPPED marker on SKIP and removes it before compiling; report the
# marker only when the runner exited 0 (a failure is already counted
# above and makes no skip/compile claim).
if($controllersCode -eq 0) {
 if(Test-Path '.tools\controllers-compile\SKIPPED') { $controllersVerdict='controllers-compile: SKIPPED (JDK or android.jar missing; see controllers-compile.log)' }
 else { $controllersVerdict='controllers-compile: COMPILED' }
 Write-Host $controllersVerdict
 [IO.File]::WriteAllText((Join-Path $PWD (Join-Path $step 'controllers-compile-verdict.txt')),$controllersVerdict,$utf8)
}
# Known-failure registry (async validation, steps 1-2). A runner that exits nonzero
# fails the gate only if tools/known-failures.py classifies it NEW, CHANGED or RETIRE.
# A registered failure with its exact signature is KNOWN and does not fail the gate.
# With an empty registry this is identical to counting every runner failure.
if(!(Get-Command python -ErrorAction SilentlyContinue)) { Write-Host 'known-failures: python not found; cannot classify runner failures'; $failed++ }
else {
 $classifyCode=Invoke-Logged 'python' @('tools\known-failures.py','--registry','tests\known_failures.tsv','--evidence',$step) 'known-failures'
 $verdictPath=Join-Path $PWD (Join-Path $step 'known-failure-verdict.txt')
 if(Test-Path $verdictPath) { Write-Host ([IO.File]::ReadAllText($verdictPath)) }
 if($classifyCode -ne 0) { $failed++ }
}
# Host-only benchmark and non-secret machine metadata; never device metrics.
$cpu=Get-CimInstance Win32_Processor | Select-Object -First 1
$os=Get-CimInstance Win32_OperatingSystem
$environment="HOST ONLY; NOT PIXEL`nCPU: $($cpu.Name)`nCores: $($cpu.NumberOfCores); logical processors: $($cpu.NumberOfLogicalProcessors)`nOS: $($os.Caption), version $($os.Version), build $($os.BuildNumber), $($os.OSArchitecture)`nCompiler workload flags: MSVC x64 /std:c++20 /O2 /DNDEBUG /W4 /WX; profiler OFF in host benchmark`nClock: std::chrono::steady_clock wall time; 1000-update warmup; 5 repeats/workload; fixture setup+updates+digest; no correctness assertions, renderer or paired replay timed.`nNo GPU/display/FPS/thermal/power/TPU/device memory inference.`n"
[IO.File]::WriteAllText((Join-Path $PWD (Join-Path $step 'host-environment.txt')),$environment,$utf8)
$code=Invoke-Logged 'cmd.exe' @('/c','tests\run-profile-bench.cmd') 'host-bench'; if($code -ne 0) { $failed++ }
try {
 $line=Get-Content (Join-Path $step 'profile.log') | Where-Object { $_.StartsWith('PROFILE_TEST_JSON=') } | Select-Object -Last 1
 if(!$line) { throw 'Profile diagnostic JSON missing' }
 $parsed=$line.Substring('PROFILE_TEST_JSON='.Length) | ConvertFrom-Json
 if(!$parsed.synthetic_test_data -or $parsed.profile.persisted -or $parsed.profile.metrics.Count -ne 13) { throw 'Invalid profile diagnostic snapshot' }
 [IO.File]::WriteAllText((Join-Path $PWD (Join-Path $step 'profile-json-validation.txt')),'Synthetic host-test diagnostic JSON parsed successfully; 13 metrics; persisted=false; NOT device measurements.',$utf8)
} catch { $failed++; [IO.File]::WriteAllText((Join-Path $PWD (Join-Path $step 'profile-json-validation.txt')),"FAILED: $_",$utf8) }
$total=0; $failures=0; $errors=0; $skipped=0
foreach($f in @(Get-ChildItem 'app/build/test-results/testDebugUnitTest' -Filter '*.xml' -File | Where-Object { $_.LastWriteTime -ge $gateStart })) {
 [xml]$xml=[IO.File]::ReadAllText($f.FullName)
 $total+=[int]$xml.testsuite.tests; $failures+=[int]$xml.testsuite.failures; $errors+=[int]$xml.testsuite.errors; $skipped+=[int]$xml.testsuite.skipped
 [IO.File]::WriteAllText((Join-Path $PWD (Join-Path $step $f.Name)),(Redact ([IO.File]::ReadAllText($f.FullName))),$utf8)
}
$lintPath='app/build/reports/lint-results-debug.txt'
$lint='Lint report missing'
if(Test-Path $lintPath) {
 $text=Redact ([IO.File]::ReadAllText((Join-Path $PWD $lintPath)))
 [IO.File]::WriteAllText((Join-Path $PWD (Join-Path $step 'lint-results-debug.txt')),$text,$utf8)
 $match=[regex]::Match($text,'\d+ errors?, \d+ warnings?'); if($match.Success) { $lint=$match.Value }
}
$stable=(SourceFingerprint) -eq $before
$summary="Android verification $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss') America/New_York`nCommand: .\gradlew.bat $($argsList -join ' ')`nFailed commands: $failed`nRunner exit failures (classified against tests/known_failures.tsv): $runnerFailed; verdict in known-failure-verdict.txt`nJUnit: $total tests, $failures failures, $errors errors, $skipped skipped`nLint: $lint`nSource unchanged during verification: $stable`nNative runners: host, arena, boss, boss-feedback, cooperative, phoenix, poltriumph, checkpoint, pickup, collision3d, opening, restaurant, narrative, cat, weather, world, profile, winter, fortune, dialogue, players, quests, story, culinary, progression-integration, music-assets, walkin, progression, baseline, nightmare (see individual logs and exit-codes.txt)`nHost-only benchmark: host-bench.log and host-environment.txt; not Pixel/GPU/FPS measurements. Profile JSON parse validation retained. No device installation or hardware checks are performed by this script.`n"
[IO.File]::WriteAllText((Join-Path $PWD (Join-Path $step 'verification.md')),$summary,$utf8)
Write-Output $summary
Write-Output "EVIDENCE=$step"
if($failed -gt 0 -or !$stable -or $total -eq 0 -or $failures -gt 0 -or $errors -gt 0) { exit 1 }
exit 0
