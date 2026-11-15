# Engine efficiency: handoff

Living handoff for the `engine-efficiency` work. A new conversation should read this first, then the plan. Update the "State" and "Log" sections at every stopping point and commit it with the work.

## Direction from the owner (2026-11-15)

- The ML upscaler was **not a success in this game**: the internal resolution it has to render at is too low. Do not pursue ML upscaling, LiteRT or lower internal resolution as a performance route.
- Continue with **graphical efficiencies that do not reduce fidelity**. Output-neutral work (same picture, less CPU/GPU) is the default. Work that raises fidelity (native resolution, anti-aliasing, shadow filtering) is allowed but needs the owner's approval of before-and-after screenshots.

## Where things are

- Repo: `C:\Users\PS5Killer\AndroidStudioProjects\Ramen Time`, branch `engine-efficiency`, based on remote `game/main` (the live game; local `main` is stale).
- Plan: `docs/superpowers/plans/2026-11-15-engine-cpu-gpu-efficiency.md` (nine tasks; constraints and review focus are binding).
- Figures: `docs/performance.md`. Raw captures: `docs/evidence/perf/<date>/<label>.log`.
- Device: Pixel 10 Pro XL over adb (`%LOCALAPPDATA%\Android\Sdk\platform-tools\adb.exe`; not on PATH). Test package `com.ramentime.upscaletest`, side by side with the real game. Never uninstall the real game or clear its data.
- Capture: `tools/perf/capture.sh <label> <seconds> probe <scene>` or `... live`; summary by `tools/perf/summarise.py <log>`. Graphics mode 2, UPSCALE off.
- Host tests: `tests\run-*.cmd` (MSVC). `HOST_BENCH_CHECKSUM` must stay 2626.

## State

| Task | Status |
|---|---|
| Cherry-pick: one vertex upload per frame, shadow pass first | Done (`7aed14a`, `5fdb5f0`) |
| 1. Live-gameplay measurement | Partly done: three runs recorded in `docs/performance.md` ("Frame-span baseline"). Rain, counter, 12 players, regional fight not captured (need a controller or scripted input) |
| 2. Stop rebuilding animated models | Not started |
| 3. Rain on the GPU | Not started |
| 4. No steady-state allocation / GC | Not started |
| 5. Simulation at 12 players (conditional) | Not started |
| 6. Compiler settings | Not started |
| 7. Native panel resolution (owner approval) | Not started |
| 8. 4x MSAA (owner approval) | Not started |
| 9. Hardware shadow filtering (owner approval) | Not started |

## Log

(newest last)

- 2026-11-15 11:05 EST: handoff started. Test package on the Pixel was last installed 06:15 today; `docs/evidence/perf/20261115/` was empty, so no Task 1 capture had been recorded yet.

- 2026-11-15 11:30 EST: test package rebuilt and reinstalled (the direct native build had been missing `upscale/gl_upscaler.cpp`, so the earlier install could not load). Baseline captured. Ranking: (1) Java allocates 18.5 KB per frame in live play, 10 collections in 120 s, worst frame 40 ms; (2) model building is 0.7 to 0.9 ms of 2.1 to 2.5 ms scene CPU; (3) simulation is negligible.

## How to build and install the test package

```
export JAVA_HOME='C:\Program Files\Android\Android Studio\jbr'
./gradlew.bat :app:assembleDebug "-PramenDirectNative=true" "-PramenApplicationId=com.ramentime.upscaletest" "-PramenDebugKeystore=C:/Users/PS5Killer/.android/debug.keystore" --console=plain
adb install -r app/build/outputs/apk/debug/app-debug.apk
```

Run from Git Bash with each `-P` argument quoted (PowerShell splits them). Confirm `applicationId` in `app/build/outputs/apk/debug/output-metadata.json` is `com.ramentime.upscaletest` before installing.

## Next action

See the last Log entry.
