# Pixel 10 Pro XL Boss Suite bench, 12 players: 0.1.65 / 0.1.66 / 0.1.67 (2026-12-06)

Physical Pixel 10 Pro XL (serial 58270DLCQ004Q8, wireless adb, on battery,
not charging). Three builds that landed on 2026-12-06 were run through the
same 12-player Boss Suite capture: The Kettle Warden, then The Blizzard
Broody, about 50 s of telemetry each. The 0.1.67 run's capture finished at
19:56 EST but its summary was never written because the session that ran it
ended. This report finishes that analysis and puts the data in the repo.

## Verdict

- **All three builds hold 60 Hz at 12 players in both fights.** Not one
  presented frame ran past 1.5 vsync (0 of about 3,100 per fight), the worst
  p99 present interval was 16.93 ms, and thermal status stayed 0 (none) the
  whole time.
- **0.1.67 (overhaul slice) brings back the CPU-side cost that 0.1.66 had
  removed.** Per-frame upload goes from 102-118 KiB to 277-325 KiB (back to
  the 0.1.65 level). Scene CPU mean rises from 1.50 to 2.40-2.60 ms, and app
  CPU from 33-34 % to 45-47 % of one core. It still has plenty of headroom
  inside the 16.7 ms budget. See finding 2.
- **The GPU side improves in 0.1.67.** Busy time falls from 2.93/3.06 ms to
  2.69/2.71 ms mean, and draws from 13.1-13.4 to 10.2-10.4. This matches the
  floor egg scatter being removed from Boss Suite fights (finding 3).
- This is a **load and frame-pacing bench**. It does not validate gameplay:
  the bot inputs never damage the boss (finding 4).

## Builds under test

| Build | versionCode | Source | Installed (device clock) | Provenance |
|---|---|---|---|---|
| 0.1.65-main.4607abd | 65 | `4607abd` (main) | 2026-12-06 18:29:44 | From versionName only. APK hash not recorded. |
| 0.1.66-wave2 | 66 | Worcester Wave 2, landed as `32890c9` | 2026-12-06 18:58:07 | Installed 8 min before the `32890c9` commit. That tree equals the APK source is **unverified**. |
| 0.1.67-overhaul-slice | 67 | `f2ce0a5` | 2026-12-06 19:53:16 | **Verified.** The installed `base.apk` sha256 `164c9805258a49dde82033fbf376afc6baa6c7bdb4f5fbec152da9809e1c339e` equals the APK built in a clean `f2ce0a5` worktree. |

## Method

- 12 virtual USB HID gamepads, registered with `adb shell hid -`
  (`tools/ramen-12pad-bench.py`, `tools/ramen-wave2-bench.py`).
- The game is launched with `--ez perfProfile true`, and all 12 pads must
  read `Player N: Ready` in the lobby.
- Boss Suite → Kettle Warden. Every pad holds Cross on every 4th 200 ms tick
  and sweeps its stick, for 55 s. The run then moves to Blizzard Broody and
  repeats.
- Every 35 ticks (~8 s) the bench samples `dumpsys thermalservice`,
  `/proc/stat`, `/proc/<pid>/stat` (0.1.66+) and `dumpsys battery`, and takes
  a screenshot.
- Frame data comes from the game's own `RamenFrame` / `RamenGpu` / `RamenPerf`
  logcat windows (120-frame windows; the first window of each fight is
  dropped). Present interval = `EGL_ANDROID_get_frame_timestamps`. GPU busy
  = EGL/GL fence timing.
- Extraction: `tools/rt-bench-extract.py` → `bench-data.json`.

## Results (12 players)

| Build | Fight | Frames | Callback Hz (min) | Present p99 worst / max (ms) | >1.5 vsync | Scene CPU mean / p99 worst (ms) | Submit CPU mean (ms) | Draws | Upload KiB/frame | GPU busy mean / p99 worst (ms) | App CPU (% of 1 core) | Device CPU % |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 0.1.65 | Kettle | 3,240 | 59.98 | 16.89 / 17.03 | 0 | 2.65 / 8.21 | 3.12 | 13.2 | 325 | 3.23 / 3.99 | n/a | 29.5 |
| 0.1.65 | Blizzard | 3,000 | 59.99 | 16.87 / 17.60 | 0 | 2.46 / 7.99 | 2.95 | 13.4 | 277 | 3.26 / 4.08 | n/a | 29.7 |
| 0.1.66 | Kettle | 3,120 | 58.96* | 16.80 / 16.87 | 0 | 1.51 / 6.67 | 2.09 | 13.1 | 118 | 2.93 / 3.68 | 34.1 | 31.3 |
| 0.1.66 | Blizzard | 3,120 | 59.98 | 16.79 / 16.97 | 0 | 1.50 / 5.49 | 2.06 | 13.4 | 102 | 3.06 / 3.68 | 33.4 | 27.0 |
| 0.1.67 | Kettle | 3,120 | 59.74* | 16.93 / 17.14 | 0 | 2.60 / 7.46 | 3.32 | 10.2 | 325 | 2.69 / 3.39 | 46.9 | 34.0 |
| 0.1.67 | Blizzard | 3,120 | 59.88 | 16.89 / 17.05 | 0 | 2.40 / 8.41 | 3.14 | 10.4 | 277 | 2.71 / 3.47 | 45.0 | 33.8 |

\* The lowest callback-rate window in each case is the first one after the
fight starts. It holds that run's one long callback: 158.6 ms on 0.1.66
Kettle and 47.6 ms on 0.1.67 Kettle. Every later window is at 59.97-60.01 Hz.

Simulation cost is negligible in every run (0.015-0.019 ms mean per tick).
Render size was 1869x900 (render mode 2) for every window.

### Thermal (start → end of each ~50 s fight)

| Build | Fight | Skin °C | SoC °C | BIG °C | Battery °C | Status |
|---|---|---|---|---|---|---|
| 0.1.65 | Kettle | 33.4 → 34.9 | 35.0 → 35.9 | 40 → 40 | 31.7 → 31.8 | 0 |
| 0.1.65 | Blizzard | 33.9 → 35.1 | 35.4 → 36.4 | 40 → 40 | 31.9 → 32.1 | 0 |
| 0.1.66 | Kettle | 36.0 → 36.5 | 42.8 → 40.3 | 46 → 44 | 35.8 → 35.6 | 0 |
| 0.1.66 | Blizzard | 36.8 → 37.3 | 39.7 → 39.8 | 44 → 44 | 35.6 → 35.4 | 0 |
| 0.1.67 | Kettle | 35.9 → 36.3 | 38.3 → 38.2 | 43 → 42 | 33.7 → 33.8 | 0 |
| 0.1.67 | Blizzard | 36.2 → 36.4 | 37.8 → 38.2 | 42 → 42 | 33.8 → 33.8 | 0 |

These are short runs, not a sustained soak. The starting temperatures
differ between builds (0.1.66 started warmest), so CPU-percent comparisons
across builds carry some DVFS uncertainty. The upload and draw counts do
not.

## Findings

1. **60 Hz at 12 players holds on all three builds** in both Boss Suite
   fights. No frame-pacing regression from Wave 2 or the overhaul slice.
2. **0.1.67 CPU/upload regression compared with 0.1.66 (open).** Per-frame
   upload is 2.7x higher (325 vs 118 KiB in Kettle, 277 vs 102 KiB in
   Blizzard). Scene CPU is +60-73 % and app CPU +37 %.
   - *Hypothesis, not verified:* the new `drawBossArenaVenue()`
     (`app/src/main/cpp/native.cpp`, called every frame of every regional and
     Golden fight) emits its floor, trim and structure boxes through the
     per-frame dynamic path. That would defeat whatever let 0.1.66 skip most
     of the upload.
   - Suggested check: an A/B on the device with `drawBossArenaVenue` stubbed
     out, or with the `debug.ramen.*` framecache/bossresident switches,
     comparing `upload_bytes_mean`.
3. **Floor egg scatter removed in Boss Suite fights (intended).** The
   0.1.65/0.1.66 screenshots show a field of a few hundred floor eggs. The
   0.1.67 screenshots show supply piles only (`screens/`). This matches
   `gameplay/egg_scatter_policy.h` (the floor scatter is reserved for the
   opening tutorial) and the 3-draw drop.
4. **Bots deal no boss damage.** The boss bar stays full (3700/3700 and
   4500/4500) throughout on all builds, while players take damage. The input
   pattern is only a Cross pulse plus stick sweeps, and whatever Cross does
   in this state never lands a hit. So these numbers are a 12-actor render
   and simulation load, not a fight playthrough. No combat or balance
   conclusion should be drawn from them.
6. **The Kettle Warden model differs between builds.** 0.1.66 draws a
   kettle-shaped Kettle Warden; 0.1.65 and 0.1.67 draw a bird-shaped model
   (compare the `screens/*-kettle-*` frames). The cause was not traced.
   All three builds contain the Ramen Forge boss-model integration
   (`b5c6422`), so the choice between the authored model and the procedural
   fallback is the first place to look. Worth a look, since it is a visible
   difference between consecutive builds.
5. **The in-game PROFILE banner reads "diagnostic only / Pixel acceptance
   UNVERIFIED".** That is the perf-profile overlay's own label. This bench
   does not claim Pixel acceptance.

## Host gate (Windows MSVC, Release, full `ctest`, 2026-12-06)

| Tree | Suites | Failed | Notes |
|---|---|---|---|
| `main` `32890c9` (baseline) | 304 | 40 | Includes `restaurant`, which **hangs**. It was stopped after 58 min at 100 % CPU. |
| `f2ce0a5` (overhaul slice) | 305 | 41 | `restaurant` timed out at 300 s (same hang). New failures: `orchard_hen`, `fourteen_seals_integration`. Fixed: `lake_scene_tests`. New suite `overhaul_contract` passes (106 checks). |
| `f2ce0a5` + test fix (this landing) | 305 | 39 + hang | The two new failures were stale test coordinates (below). There are no new failures compared with `main`, and one fewer. |

- The overhaul moved the Brine Matriarch shallows from (5,2) to (3.2,4.2) to
  clear the Lake east gate. `fight_end_travel_tests` was updated to use
  `kLakeShallowsX/Z`, but `orchard_hen_tests` and
  `fourteen_seals_integration_tests` still placed the player at (5,2). That
  spot is now 2.84 from the trigger, outside its radius of 2.
- The new spot is 7.20 from the Orchard Hen trigger (3,-3), so the two
  triggers do not overlap. Both tests now use the constants and pass (64 and
  246 checks).
- **The baseline itself is red: 39 suites fail on current `main`**, plus the
  `restaurant` hang. Examples: `world` ("the guard table matches the
  recomputed overlaps exactly"), `tether` ("tether radius base is 6.0 world
  units"), `seamless_loading`, `fight_hud`, `text_focus`, `world_map`,
  `replay`, `qa_lab`, `session_integration`, the `r1_*`/`r2_*`/`r4_*`
  guidance suites, and `long_duration_soak`. These predate this landing and
  are not addressed here.

## Not done in this session (owed)

- **1- and 4-player runs of the same bench on 0.1.67.** The overhaul audit
  (`docs/overhaul_audit_report.md`) asks for 1/4/12-player 60 FPS thermal
  and frame-pacing metrics; only 12 players is covered here. The phone was
  in use when this report was written (another app in the foreground). After
  that it dropped off wireless adb, so no input was sent.
  `tools/ramen-npad-bench.py PADS LABEL` is ready. It is the same capture,
  takes a pad count, and refuses to start, or aborts with all pads neutral,
  if anything other than Ramen Time has focus.
- **Overhaul feature screenshots**: Practice Rooster tutorial, the 19 arena
  venues, regroup, and liquid-glass dialogue over snow. Per the audit, the
  tutorial is not started by the live tutorial path, and the dialogue policy
  is not called by the HUD. Those two cannot be shown on the device until
  they are wired in.
- **Physical controllers** (DEV-159 "12-player acceptance on device", and
  DEV-158). Virtual HID pads prove only above the USB layer. This run gives
  the frame-time and thermal part of DEV-159 at 12 players. It is not
  recorded as evidence in `device-backlog.json` because the item's other
  checks (JoinGate, calibration, save migration, hub) were not run.

## Files

- `bench-data.json`: per-build, per-fight extracted metrics (all tables
  above).
- `frames/<build>-12p-<fight>-frames.log`: the raw `RamenFrame`, `RamenGpu`,
  `RamenPerf` and `RamenProfile` logcat lines from each capture.
- `screens/<build>-12p-kettle-t0105.png`, `screens/<build>-12p-blizzard-t0140.png`:
  mid-fight frames, about 27-35 s in.
- `tools/`: the two bench drivers used, the original summary script, the
  extractor, and the N-pad bench for the owed runs.
- The full raw captures (thermal dumps, `/proc` samples, every screenshot)
  stay on PS5KILLER under `C:\Users\Public\ramen-time-evidence\`:
  `12pad-20261206-184450`, `wave2-12pad-20261206-185813` and
  `overhaul-12pad-20261206-195326`.
