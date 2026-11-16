# Engine efficiency: handoff

Living handoff for the `engine-efficiency` work. A new conversation should read this first, then the plan. Update the "State" and "Log" sections at every stopping point and commit it with the work.

## Direction from the owner (2026-11-15)

- The ML upscaler was **not a success in this game**: the internal resolution it has to render at is too low. Do not pursue ML upscaling, LiteRT or lower internal resolution as a performance route.
- Continue with **graphical efficiencies that do not reduce fidelity**. Output-neutral work (same picture, less CPU/GPU) is the default. Work that raises fidelity (native resolution, anti-aliasing, shadow filtering) is allowed but needs the owner's approval of before-and-after screenshots.

## Where things are

- Repo: `C:\Users\PS5Killer\AndroidStudioProjects\Ramen Time`, branch `engine-efficiency`, rebased onto remote `game/main` at `76e0723` (the live game; local `main` is stale). Tag `engine-efficiency-pre-rebase` marks the branch before the rebase.
- Plan: `docs/superpowers/plans/2026-11-15-engine-cpu-gpu-efficiency.md` (nine tasks; constraints and review focus are binding).
- Figures: `docs/performance.md`. Raw captures: `docs/evidence/perf/<date>/<label>.log`.
- Device: Pixel 10 Pro XL over adb (`%LOCALAPPDATA%\Android\Sdk\platform-tools\adb.exe`; not on PATH). Target package is **RT_2**, `com.ramentime.game` (owner's direction, 2026-11-15): builds are installed over it with `adb install -r`, which keeps its save. Never uninstall it or clear its data; never touch the original `com.ramentime.controllers`. RT_2 is versionCode 26, so build with `-PramenVersionCode=26 -PramenVersionName=0.1.26`. A copy of the RT_2 APK and save from before the first install is in `artifacts/rt2-backup-20261115/` (not in git). `com.ramentime.upscaletest` is still installed and can be used for throwaway runs.
- Capture: `RAMEN_PACKAGE=com.ramentime.game tools/perf/capture.sh <label> <seconds> probe <scene>` or `... live`; summary by `tools/perf/summarise.py <log>`. Graphics mode 2, UPSCALE off. RT_2's save resumes paused in the Canal district: the `live` capture does not unpause it, so tap Resume (940,113) before the logging window.
- Host tests: the CMake gate under MSVC (Visual Studio's bundled cmake and ctest, generator `Visual Studio 17 2022`, Release): 223 of 223 suites, and `profile_bench` must print `HOST_BENCH_CHECKSUM=2629` (the live game moved it from 2626). The per-suite `tests\run-*.cmd` runners use `/W4 /WX` and 107 of 183 fail on warnings in the live game's own code; they are not the gate.

## State

| Task | Status |
|---|---|
| Cherry-pick: one vertex upload per frame, shadow pass first | Done (`7aed14a`, `5fdb5f0`) |
| 1. Live-gameplay measurement | Partly done: re-baselined on RT_2 after the rebase (`docs/performance.md`, "Frame-span baseline on RT_2"), including one live district run. Rain, counter, 12 players, regional fight not captured (need a controller or scripted input) |
| 2. Stop rebuilding animated models | In progress: NPCs, walk-ups and pedestrians are GPU-resident (live district upload 978 KB to 3 KB per frame). Boss and remaining per-frame builders not yet done |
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

- 2026-11-15 11:40 EST: restarted on RT_2 at the owner's request. Rebased onto `game/main` `76e0723` (one conflict, `stream.h`: the live game had added the same single-upload watermark, kept theirs plus the `beforeColorDraw` hook). Host gate 223/223, checksum 2629. Installed over RT_2 with its save intact. Baseline re-captured. Ranking: (1) the live Canal district uploads 978 KB of vertices per frame and spends 1.26 ms building and packing, of 3.32 ms scene CPU; (2) Java allocation 9.8 KB per frame, 5 collections in 120 s, worst frame 23.8 ms; (3) simulation negligible. Next: find what the district uploads each frame (Task 2), noting the live game now has `gameplay/npc_mesh_cache.h` and `gameplay/npc_lod.h`, which Task 2 must build on, not duplicate.

- 2026-11-15 12:25 EST: NPCs, walk-up speakers and pedestrians drawn from GPU-resident slots (`gameplay/npc_resident.h`, slots 25 to 88, kinds 28 to 91). Live Canal district: scene CPU 3.32 to 0.70 ms mean, upload 978 KB to 3 KB per frame. Probes byte-identical. Gate 224/224, checksum 2629. Installed over RT_2 at the owner's request; save kept. Next: the Java allocation (Task 4) and the boss builders.

- 2026-11-15 12:25 EST: at the owner's request RT_2 was uninstalled and installed fresh from the local build (`0bf8eb0`); its save was wiped. The save as it was just before the wipe is in `artifacts/rt2-backup-20261115/rt2-data-before-wipe.tar`. The Canal-district live capture depended on that save, so a new save has to reach the district again before that scenario can be re-run.

## How to build and install the test package

```
export JAVA_HOME='C:\Program Files\Android\Android Studio\jbr'
./gradlew.bat :app:assembleDebug "-PramenDirectNative=true" "-PramenApplicationId=com.ramentime.game" "-PramenVersionCode=26" "-PramenVersionName=0.1.26" "-PramenDebugKeystore=C:/Users/PS5Killer/.android/debug.keystore" --console=plain
adb install -r app/build/outputs/apk/debug/app-debug.apk
```

Run from Git Bash with each `-P` argument quoted (PowerShell splits them). Confirm `applicationId` in `app/build/outputs/apk/debug/output-metadata.json` is `com.ramentime.game` and `versionCode` is 26 before installing.

## Next action

See the last Log entry.
