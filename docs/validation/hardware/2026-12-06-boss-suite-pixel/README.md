# Pixel 10 Pro XL Boss Suite bench: 0.1.65 / 0.1.66 / 0.1.67 at 12 players, 0.1.67 at 1/4/8/12 players, 0.1.68 upload fix (2026-12-06)

Physical Pixel 10 Pro XL (serial 58270DLCQ004Q8, wireless adb, on battery,
not charging). Three builds that landed on 2026-12-06 were run through the
same 12-player Boss Suite capture: The Kettle Warden, then The Blizzard
Broody, about 50 s of telemetry each. The 0.1.67 run's capture finished at
19:56 EST but its summary was never written because the session that ran it
ended. This report finishes that analysis and puts the data in the repo.
At 21:38-21:48 EST, 0.1.67 was also run at 1, 4 and 8 players with the
same capture ([Player scaling](#player-scaling-0167-1--4--8--12-players)).

## Verdict

- **0.1.67 holds 60 Hz at 1, 4, 8 and 12 players in both fights**, with 0
  presented frames past 1.5 vsync at any player count. The CPU cost and
  per-frame upload are flat across player counts. GPU busy time grows from
  1.9 ms (1 player) to 2.7 ms (12 players).

- **All three builds hold 60 Hz at 12 players in both fights.** Not one
  presented frame ran past 1.5 vsync (0 of about 3,100 per fight), the worst
  p99 present interval was 16.93 ms, and thermal status stayed 0 (none) the
  whole time.
- **Corrected 2026-12-06 22:30: the 277-325 KiB/frame upload in 0.1.65 and
  0.1.67 is the Ramen Forge boss models, not the overhaul slice, and it is
  now fixed.** Each Forge boss was a 7-10k-vertex keyframe blend, decoded on
  the CPU and streamed every frame (~296 KiB for the Kettle Warden). 0.1.66
  only looked cheaper because its APK was most likely built without the
  Forge models (finding 2). Renderer R5 ("forgemorph", 0.1.68) keeps the
  keyframes on the GPU. It brings the boss upload to ~0 and per-frame upload
  to 8.7 KiB (1 player) and 29 KiB (12 players), and halves scene CPU
  ([Fix](#fix-renderer-r5-forgemorph-0168)).
- **The GPU side improves in 0.1.67.** Busy time falls from 2.93/3.06 ms to
  2.69/2.71 ms mean, and draws from 13.1-13.4 to 10.2-10.4. This matches the
  floor egg scatter being removed from Boss Suite fights (finding 3).
- This is a **load and frame-pacing bench**. It does not validate gameplay:
  the bot inputs never damage the boss (finding 4).

## Builds under test

| Build | versionCode | Source | Installed (device clock) | Provenance |
|---|---|---|---|---|
| 0.1.65-main.4607abd | 65 | `4607abd` (main) | 2026-12-06 18:29:44 | From versionName only. APK hash not recorded. |
| 0.1.66-wave2 | 66 | Worcester Wave 2 working tree, **most likely not `32890c9`** | 2026-12-06 18:58:07 | **Corrected.** It draws the procedural (kettle-shaped) Kettle Warden and does not pay the Forge per-frame cost (`pack_ms` 0.19 vs 0.62). The `Ramen-Time-main-build` worktree held Wave 2 uncommitted on `tensor-g5-live-pixel` (`662adf3`), which predates the Forge models (`b5c6422`); its CMakeLists has no Forge sources. So 0.1.66 measured a tree without Forge bosses. No APK hash was kept, so this is inferred, not hash-verified. |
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

## Player scaling (0.1.67: 1 / 4 / 8 / 12 players)

The 1/4/8-player runs (`overhaul-{1,4,8}pad-20261206-*`) used
`tools/ramen-npad-bench.py`. It has the same pad pattern, timing and
sampling as the 12-player driver, plus a focus guard. The phone was on the
launcher, unlocked, and nobody was using it. The second boss was confirmed
by reading the selected Boss Suite row (`› The Blizzard Broody - Elm Park`)
before each Blizzard capture. The 12-player row is the 19:53 run from the
table above.

| Players | Fight | Frames | Callback Hz (min) | Present p99 worst / max (ms) | >1.5 vsync | Scene CPU mean / p99 worst (ms) | Submit CPU mean (ms) | Upload KiB/frame | GPU busy mean / p99 worst (ms) | App CPU (% of 1 core) | Skin °C start → end |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | Kettle | 3,120 | 59.97 | 16.84 / 17.27 | 0 | 2.60 / 8.74 | 3.09 | 301 | 1.94 / 2.77 | 39.0 | 28.3 → 29.4 |
| 1 | Blizzard | 3,240 | 59.98 | 16.84 / 16.89 | 0 | 2.41 / 8.13 | 2.87 | 253 | 1.91 / 2.61 | 39.4 | 29.5 → 30.2 |
| 4 | Kettle | 3,120 | 59.98 | 16.89 / 19.28 | 0 | 2.57 / 8.42 | 3.04 | 310 | 2.10 / 3.02 | 39.1 | 29.8 → 30.7 |
| 4 | Blizzard | 3,240 | 59.98 | 17.05 / 17.85 | 0 | 2.36 / 8.53 | 2.85 | 262 | 2.14 / 3.24 | 37.2 | 30.6 → 31.1 |
| 8 | Kettle | 3,120 | 59.98 | 16.88 / 17.15 | 0 | 2.56 / 8.10 | 3.03 | 317 | 2.42 / 3.06 | 39.7 | 30.6 → 31.5 |
| 8 | Blizzard | 3,240 | 59.98 | 16.83 / 17.45 | 0 | 2.41 / 6.85 | 2.88 | 269 | 2.47 / 3.24 | 38.6 | 31.4 → 32.0 |
| 12 | Kettle | 3,120 | 59.74 | 16.93 / 17.14 | 0 | 2.60 / 7.46 | 3.32 | 325 | 2.69 / 3.39 | 46.9 | 35.9 → 36.3 |
| 12 | Blizzard | 3,120 | 59.88 | 16.89 / 17.05 | 0 | 2.40 / 8.41 | 3.14 | 277 | 2.71 / 3.47 | 45.0 | 36.2 → 36.4 |

Thermal status was 0 in every sample. Draws are 10.2-10.4 at every player
count. Simulation stays under 0.02 ms per tick.

What this shows:

- **Frame pacing does not depend on party size.** Callback rate is
  59.97-59.98 Hz after the first window at every count. The present p99 is
  at most 17.05 ms, and no frame ran 1.5 vsync late.
- **The 0.1.67 upload and scene-CPU cost is fixed, not per-player.** At 1
  player the upload is already 253-301 KiB/frame and scene CPU 2.4-2.6 ms,
  the same as at 12. It is one boss model per fight, not per-actor work
  (finding 2).
- **GPU is the part that scales with players:** +0.8 ms busy from 1 to 12
  players (about 0.07 ms per player), still under 3.5 ms at p99.
- App CPU is 37-40 % of a core at 1-8 players and 45-47 % at 12. The
  12-player run was the earlier session and started about 5 °C warmer
  (skin 35.9 vs 28.3-31.4 °C). Part of that gap may be DVFS rather than load.
- **Solo fights restart during the capture.** At 1 player the lone fighter
  is knocked out, and the bots' Cross pulse retries from the results screen.
  The Kettle and Blizzard timers read 0:03.73 and 0:15.80 at the final
  sample, so the 1-player windows include a few results/retry frames. 4, 8
  and 12 players were not checked frame by frame for the same thing.
- The driver's blind Boss Suite scroll (`down(7)`) dropped two presses on
  the first 1-player attempt (21:34), which landed on The Chalk Comb. That
  attempt's data is excluded (`overhaul-1pad-20261206-213457`). The driver
  now steps one row at a time and reads the selected row. In landscape the
  lobby also hides the BOSS SUITE button below the fold, so the driver now
  scrolls to find it.

## Findings

1. **60 Hz at 12 players holds on all three builds** in both Boss Suite
   fights. No frame-pacing regression from Wave 2 or the overhaul slice.
2. **The upload difference is the Forge boss models (root cause found;
   fixed in 0.1.68).** The original hypothesis here, `drawBossArenaVenue()`,
   was wrong: that function adds 7 boxes, while the gap is ~6,600 vertices
   per frame. What the evidence shows:
   - Upload count (~1 per frame) and draw counts don't explain it. The CPU
     split does: 0.1.65 and 0.1.67 spend 0.62 ms per frame packing
     vertices, 0.1.66 0.19 ms.
   - The Forge Kettle Warden (`b5c6422`) is 9,468 vertices × 32 B = 296 KiB,
     decoded from two baked keyframes and streamed every frame
     (`forge_boss_models.h`: "drawn through the dynamic GpuScene::model()
     path"). That is almost all of the 301 KiB measured at 1 player.
   - 0.1.66 drew the procedural Kettle Warden (finding 6). Its build tree
     very likely lacked the Forge models (see Builds under test).
   - So 0.1.67 matches 0.1.65 (325.0 vs 324.7 KiB), and 0.1.66 was the
     outlier. Fixed by renderer R5 (below).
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
5. **The in-game PROFILE banner reads "diagnostic only / Pixel acceptance
   UNVERIFIED".** That is the perf-profile overlay's own label. This bench
   does not claim Pixel acceptance.
6. **The Kettle Warden model differs between builds (explained).** 0.1.66
   draws the procedural, kettle-shaped Kettle Warden. 0.1.65, 0.1.67 and
   0.1.68 draw the bird-shaped Ramen Forge model. The earlier guess that all
   three builds contained `b5c6422` was wrong for 0.1.66 (finding 2).

## Fix: renderer R5 forgemorph (0.1.68)

Commit `99d6012` (on top of `f516cc7`). Installed on the Pixel as
0.1.68-forgemorph: APK sha256
`bf720f708235aaab871a09cb6f4a97648e66e95bd5da3bf74e4c0ed402ab64bc`, PS5Killer
key `6c323ad9…`, `install -r`. The save was kept and the app data backed up
first.

- **How it works:** the active Forge boss's keyframes stay on the GPU, one
  buffer per keyframe. Each is uploaded once on first use, at 12 B per vertex
  (raw int16 position, int8 normal), at most 12.5 MiB per asset. The vertex
  shader (`FORGE_MORPH`, used by both the colour and shadow-depth programs)
  runs the generated `decode()` on the same integers, in the same order.
- **Fallback:** the CPU model still draws when R5 is unavailable: the
  Vulkan backend, a failed shader variant, or `debug.ramen.forgemorph=0`.
- **Exactness:** `forge_morph_tests` proves that the GPU decomposition
  reproduces `forgeBossModel` with **error 0**. It covers all 25 assets,
  every clip, and every boss state with placement and hit flash.
- **Upload contract:** `forge_morph_gpu_tests` pins the uploads against fake
  GL. A resident frame uploads 0 B for the boss, and each keyframe uploads
  once.

Same bench, same phone, 0.1.67 → 0.1.68:

| Players | Fight | Upload KiB/frame | Scene CPU mean (ms) | Submit CPU mean (ms) | App CPU (% of 1 core) | GPU busy mean (ms) | Present p99 / >1.5 vsync |
|---|---|---|---|---|---|---|---|
| 1 | Kettle | 301 → **8.7** | 2.60 → **1.10** | 3.09 → **1.81** | 39.0 → **30.2** | 1.94 → 2.01 | 16.84 → 16.82 / 0 |
| 1 | Blizzard | 253 → **8.5** | 2.41 → **1.17** | 2.87 → **1.86** | 39.4 → **30.7** | 1.91 → 1.98 | 16.84 → 16.87 / 0 |
| 12 | Kettle | 325 → **29.3** | 2.60 → **1.05** | 3.32 → **2.00** | 46.9 → **31.4** | 2.69 → 2.88 | 16.93 → 16.81 / 0 |
| 12 | Blizzard | 277 → **29.2** | 2.40 → **1.11** | 3.14 → **1.51** | 45.0 → **32.2** | 2.71 → 2.90 | 16.89 → 16.87 / 0 |

- **CPU vertex packing (`pack_ms`) is now 0.00** (was 0.62-0.63). The
  remaining upload is the players, eggs and contact shadows.
- **GPU busy rises 0.07-0.2 ms on average, and all of the rise is
  keyframe first use.** In the last third of each 12-player fight, busy time
  is 2.66-2.70 ms, the same as 0.1.67 (2.58-2.78 ms). The earlier windows,
  while each attack clip's keyframes upload once (~100-125 KiB each), show
  GPU p99 spikes of up to 6.9 ms. Frame pacing is unaffected (0 frames over
  1.5 vsync). If those spikes matter, a later step could prefetch an asset's
  keyframes at fight start.
- **Visual check:** the Kettle Warden and Blizzard Broody render with the
  same Forge model, colours and posed shadow as on 0.1.67
  (`screens/0.1.68-*`). This is a visual check, not a pixel-diff A/B. The
  host test is the exactness proof.
- **Thermal:** 0.1.68 ran at skin 31 °C at the start versus 28-36 °C for the
  0.1.67 runs, with status 0 throughout.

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

- ~~1- and 4-player runs~~: **done** at 21:38-21:48 EST, with 8 players
  added (see Player scaling). That covers the audit's 1/4/12-player frame
  pacing and thermal request for Boss Suite fights. These are short runs,
  not a sustained soak.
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

- `bench-data.json`: per-build, per-fight extracted metrics for the
  12-player comparison.
- `bench-data-player-scaling.json`: 0.1.67 at 1/4/8/12 players.
- `bench-data-forgemorph.json`, `frames/0.1.68-{1,12}p-*-frames.log` and
  `screens/0.1.68-1p-*.png`: the R5 fix runs
  (`forgemorph-{1,12}pad-20261206-*`), with the matching 0.1.67 runs for
  comparison.
- `frames/0.1.67-{1,4,8}p-*-frames.log`, `screens/0.1.67-{1,4,8}p-kettle-t0105.png`
  and `screens/0.1.67-1p-blizzard-select-verified.png`: the player-scaling
  runs (raw captures in `overhaul-{1,4,8}pad-20261206-*`).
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
