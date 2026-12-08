# Hardware test: GitHub `main` on the Pixel 10 Pro XL (2026-12-07)

- **Build:** `main` @ `41ddb52` (FULL-RUN-1 merged), installed as `0.1.73-main` (versionCode 73, `com.ramentime.game` / RT_2, debug, arm64).
- **Scope:** These results describe `41ddb52` only. While the test ran, `main` moved to `42f9655` (28 commits: LIVING-WORCESTER-2, AAA Slices 1–5 and Wave 2, Complete-Game Cohesion, the DualSense triggers). None of that code was on the phone, and this report says nothing about it.
- **Device:** Pixel 10 Pro XL (Tensor G5, PowerVR D-Series DXT-48-1536), wireless adb, game on the external HDMI monitor (1920×1080, desktop windowing). On AC power, battery 37→56% over the run.
- **Input:** a virtual USB HID pad (`hid -`) driven by `hwtest.py` in this folder. **Not a human and not a DualSense.**
- **Previous install:** `0.1.72-aaa` was signed with a key that is not on this PC, so `main` could not install over it. With Boss's OK it was uninstalled, which deleted its save. Its APK and app data are kept in `C:\Users\PS5Killer\ramen-device-backups\` (`RT_2-0.1.72-aaa.apk`, `pre-hwtest-0.1.72-aaa-2026-12-07.tar`).

## Results

| # | Test | Result |
|---|---|---|
| 1 | **Device gate** (`tools/device-check.sh 73 0.1.73-main`): build, install, instrumented tests | **PASS: 4/4 tests.** The script reported FAIL because it expected 2 tests. `NpcTpuBrainDeviceTest` (commit `862e155`) added 2, and `EXPECTED_TESTS` was never updated. Fixed locally to 4. Replay: two on-device runs agree (10 checkpoints); `replay600` best 6.47 ms, median 6.53 ms. |
| 2 | **8-min soak:** Boss Suite, Susano Chicken, Crew ON, perfProfile (`run1-8min/`) | **PASS.** No crash (same pid for the whole run). Thermal status 0, battery 28.4–29.0 °C, PSS 204–218 MB, no upward trend. In-game profile over 29,280 frames: callback mean 16.669 ms, max 29.8 ms. |
| 3 | **10-min soak:** same fight, logcat streamed for the whole run (`logcat-soak.txt`, `run-soak.log`) | **PASS.** 60 perf windows (36,000 frames): **59.97–60.00 Hz** (mean 59.989). Callback p95 median 17.3 ms (worst 17.7); p99 worst 20.9 ms; worst single frame 33.1 ms. 0 windows with a frame over 33.4 ms. 304/304 `RamenGfx` samples `gl_error=0`. 0 `AndroidRuntime`/`libc`/`DEBUG` fatal lines. Thermal status 0, battery 28.0–29.1 °C, PSS 185–214 MB, no growth. |
| 4 | **Crew damage cap** (observed in test 2) | **Working as designed.** Boss stuck at 1285/2000 from 4:04 to 8:03: the crew had hit their 35% cap (700) and the pad's random mashing added about 15. Pad input can't finish Susano; a human has to. |
| 5 | **Taskbar resume** (`resume` mode): fight → HOME → tap the RT_2 taskbar icon | **PASS.** Same `GameActivity`, no recreate; fight state intact (`r-taskbar-tap-1-after-resume.png`). In desktop mode HOME leaves the window resumed. |
| 6 | **Minimize → restore** (`window` mode) | **PASS.** `wm_pause` + `wm_stop`, then `wm_resume` of the **same** activity, no destroy. Fight timer did not advance while minimized; boss HP and stage were kept (`w-minimize-restore-*.png`). |
| 7 | **Maximize** the window mid-fight | **PASS.** No relaunch event; fight continued, scene re-laid out at full screen (`w-maximize-2-after.png`). |
| 8 | **Crew ON New Game → opening** (`crew` mode) | **PASS with a gap.** Lobby shows Crew checked by default and "Solo play ready". At the counter June, Theo and Wren stand together. Opening Golden Chicken HUD: `Phase I … /600`, `P1 · Theo(NPC) · Wren(NPC)`, so boss HP is not inflated by the crew. Wipe → Chef Geno lesson with the west-gate route. **Crew revive not observed:** all three went down between two screenshots 4 s apart. |

## Harness notes (not game bugs)
- The first soak attempt found a "lost fight" after resume. That was the harness: `am start -n ControllerActivity` (NEW_TASK only) stacked a **second** lobby on the running task, and the pad's X presses then started the campaign from it. Real users resume through the taskbar, which tests 5–6 cover. The `soak` mode's closing resume step still uses that launcher intent; ignore its after-resume screenshot and use the `resume` and `window` modes instead.
- The HDMI display id changed from 15 to 25 since the last run; the script now finds and wakes the external display itself.
- The device's log ring buffer holds only about 15 s at this log rate, so logcat is streamed to a file for each pass.
- The replay log prints a `golden=` list that differs from the run hashes. The instrumented test only asserts that run 1 and run 2 agree, which they do. Whether `golden=` is meant to match this build was not checked.

## Not covered
- No human played. Difficulty, feel and readability are untested (`boss-solo-playtest-sheet.md` on the DualSense is still owed).
- Crew-revive-the-human was not caught on camera (test 8).
- The phone screen (internal display), screen lock/unlock mid-fight, and battery-only (unplugged) thermals were not tested.
