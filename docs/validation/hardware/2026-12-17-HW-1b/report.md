# HW-1b — 2026-12-17

Plan: `docs/superpowers/plans/2026-12-16-finished-product.md`, Task 3.2 follow-up. These are the HW-1b rows handed off on branch `hwval-0.1.123-batch` (README), re-run on a newer build that contains every fix they were waiting for. The owner said "launch the app on the pixel, run all the hardware tests needed and make a report of the findings" in chat on 2026-12-17.

- **Device:** Pixel 10 Pro XL 58270DLCQ004Q8, Android 17, screen PIXEL-HANDHELD (landscape 2404×1080 in game).
- **Build:** `com.ramentime.hwtest` 0.1.124-main-2448da5 (code 124), APK SHA-256 `3ae7dc7762d7621f744ad79725ea83614ff10c54c23f658f042d19131f630057` (the pulled `base.apk` matches the local build). Signer `8f69835b` (PaulinoPower1 debug key). Made by `tools/build-rc.ps1`.
- **Commit:** `main` 2448da57 (PR #391), which contains the fixes #375–#380 (D9, D16, D18, D19, T2). The perf logs carry `commit=eae86180` because the capture script reads the working tree's HEAD, which had moved to the newer `main`; the installed APK is still 2448da57.
- **Input:** VIRTUAL-PAD, one uhid pad (`rtpadd`, focus-guarded to `com.ramentime.hwtest`). Some rows used touch for slot dialogs (`capture.sh` does this itself).
- **Thermal start/end:** status 0 / status 0. Status 0 at all 34 one-minute readings during the two soaks (`thermal.txt`).
- **Single-window rule:** the other `com.ramentime.*` packages were force-stopped. `com.ramentime.game` (owner, Private space user 10) was never installed, cleared or launched: before and after, 0.1.119-worcester-stories, lastUpdateTime 2026-12-16 11:47:57.
- **Backups (B.2):** `.tools/save-backups/<stamp>/hwtest.tar` (fresh install). The `com.ramentime.game` backup failed read-only ("run-as: couldn't stat /data/user/10/com.ramentime.game"); `run-as` cannot reach Private space.
- **Old hwtest replaced:** the previous hwtest (0.1.122, signer `6c323ad9`, PS5KILLER) had to be uninstalled because the signer differs; its test data is gone. A later PS5KILLER build needs an uninstall too.
- **Crashes:** none. The crash buffer is empty and there is no `AndroidRuntime:E` in any saved log.
- **Raw evidence:** `C:\Users\Public\ramen-time-evidence\ramen-time-hw1b-0.1.123\shots\` (all screenshots, UI dumps, logcats, and `hwtest-fresh-stuck.tar`, the save from D21). Perf logs: `docs/evidence/perf/20261217/hw1b-{fight,explore}.log` (git-ignored). Key frames, `perf-summaries.txt` and `thermal.txt` are in this folder.

## Results

| Row | Result | Notes / evidence file |
|---|---|---|
| S1 | PASS | Cold launch 367 ms (`am start -W`), lobby shown, no `AndroidRuntime:E`. `S1-lobby.png` |
| S2 | PASS | One Confirm: "Player 1: Ready". |
| S3 | PASS (see D21) | New game → slot → intro pages → Market arrival; B starts Moves Practice, Lesson 1 of 8. On the very first New game after install the party arrived in the wrong place and could not move (D21); two clean repeats were normal. |
| S4 | PASS | Holding L1+L2 for 3 s skips to the Market arrival. |
| S5 | PASS | From checkpoint `01-after-opening`: Pause → World Map opens; "Main Street" absent; Common "???". `S5-world-map.png` |
| S7 | PARTIAL | Relaunch → Continue → Slot 1 kept Day 1, Seals 0/14, Act I. But that save was the D21 stuck save, so the party was still stuck after Continue (`D21-still-stuck-after-continue.png`). Not re-run on a clean save. |
| Checkpoint loads | PASS (3/3) | `01-after-opening` (Market, Seals 0/14), `02-seal-03` (Worcester Common, Seals 3/14, "Bosses Defeated: 4"), `03-seal-07` (Norwich Street, Seals 7/14, quest Elm Park; `CP-03-seal-07.png`). `pm clear` before `load-m3-checkpoint.py` is required: without it the existing slot save wins. |
| D16 | **PASS** | GATE LOCKED card on the approach to the Canal District east gate (`D16-banner-at-gate.png`); absent inside the pressure-house ramen shop, the scene where HW-0 saw the bug (`D16-inside-shop-no-banner.png`); back outside on the approach (`D16-banner-back-outside.png`). Inside the gate trigger disc the card's "AT GATE" line replaces the banner, by design (`GateLockBanner.java`). |
| D18 (Sal) | **FAIL** | Portland Street. Most Sal lines are one page and each Confirm gives a new line. Twice a Sal line ran to 2 pages because a landmark or weather sentence was appended ("Those medallions on the Market Building? … A: more (1/2)"; "Rain beads on the brick… A: more (1/2)"). The next Confirm re-talked and showed a new Sal line; page 2/2 never appeared (`D18-sal-page-1of2.png` → `D18-sal-retalk-not-page2.png`). |
| D18 (Hannah) | NOT_RUN | The Conservatory is on the east side of Worcester Common, by the east gate; Owen and Bram stand near it and kept taking the Confirm prompt, so the shop menu never opened. |
| D19 | NOT_RUN | Needs the Rail Conductor fight. The platform (`kRailPlatformX/Z` = 5, 2 on Portland Street) was not found by walking from the `02-seal-03` arrival within the time box. |
| D9 (live fights) | NOT_RUN | Same reason as D19. The probe fight below measures the same rule. |
| L2 (shop menu kill) | NOT_RUN | NPCs took the Confirm prompt at the Ledger & Ladle and Conservatory doors. |
| L3 (cooking kill) | NOT_RUN | Ran out of time after the soaks; the Market counter was reached but not opened. |
| T2 (probe fight logs `RamenPerf`) | **PASS** | `capture.sh hw1b-fight 900 probe 8`: 90 `RamenPerf` windows (HW-1: zero). The fix in #380 works. |
| D9 / DEC-6 on the probe fight | **FAIL** | GC in 37 of 90 windows (41%; the bar is at most 25%). It is periodic, about every other window (windows 2, 4, 7, 9, 11 … 89), so not a start-up effect. One window over 50 ms: window 1, max 90.8 ms (the load spike). Lowest window 58.96 Hz (also window 1). Better than HW-1's live fights (80% GC, three frames over 50 ms), but still over the bar. D9 stays OPEN P2, per DEC-6. |
| Explore soak (DEC-2) | **FAIL (strict)** | `capture.sh hw1b-explore 900 live` from `03-seal-07`, no input. 1 of 87 windows below 59.5 Hz: window 1, 57.75 Hz, max 90.7 ms (the load spike right after Continue). The other 86 windows are 59.98–59.99 Hz with maxes of 18–26 ms. No window under 30 Hz. Thermal 0 throughout, 0 errors. HW-1 had 2 of 90 below the bar. If the first window after loading is allowed as warm-up, this row passes; that is an owner call (below). |

### Perf summaries (verbatim, `tools/perf/summarise.py`)

```
# hw1b-fight (probe 8, 900 s)
windows=450 frames=54000 players=4 target=2003x900
sim_ms           mean 0.03 p95 0.10 p99 0.13 max 2.58
scene_cpu_ms     mean 1.82 p95 5.89 p99 9.28 max 14.97
present_wait_ms  mean 11.64 p95 17.63 p99 20.90 max 32.77
build_ms mean 0.723 | pack_ms mean 0.240 | box_ms mean 0.022 | draws 80.4 | uploads 1.0 | upload bytes 212036 | native allocations 0.0
callback windows=90 | callbackHz min 58.96 | callback_ms worst p50 16.703 p95 20.075 p99 23.475 max 90.797
java_pre_ms worst p95 0.068 max 4.276 | java_post_ms worst p95 0.582 max 7.498
alloc_bytes_per_frame mean 5876 | GC sampled windows 89/90 | windows with GC 37 | collections in sampled windows 37
errors: 0

# hw1b-explore (live, 03-seal-07, 900 s)
windows=437 frames=52440 players=1 target=1869x900
sim_ms           mean 0.05 p95 0.20 p99 0.37 max 0.51
scene_cpu_ms     mean 1.63 p95 6.40 p99 8.99 max 19.34
present_wait_ms  mean 0.59 p95 2.85 p99 3.02 max 9.60
build_ms mean 0.011 | pack_ms mean 0.018 | box_ms mean 0.036 | draws 63.4 | uploads 1.0 | upload bytes 32776 | native allocations 0.0
callback windows=87 | callbackHz min 57.75 | callback_ms worst p50 16.681 p95 17.873 p99 43.995 max 90.659
java_pre_ms worst p95 0.067 max 0.784 | java_post_ms worst p95 0.533 max 10.293
alloc_bytes_per_frame mean 7382 | GC sampled windows 85/87 | windows with GC 35 | collections in sampled windows 35
errors: 0
```

## Defect checks on device

| ID | Result |
|---|---|
| D3 | PASS. A fresh lobby shows only "Start new game". |
| D9 | FAIL (DEC-6), see above. Stays OPEN P2. |
| D16 | PASS. |
| D17 | Reproduced 3+ times, and **also in the Continue slot dialog**, not only New game. On a fresh launch the slot list sometimes has no focus: the first Confirm does nothing; one D-pad press focuses it. It was focused correctly once out of four launches. `D17-slot-no-focus.png` |
| D18 | FAIL for Sal (see above); Hannah NOT_RUN. |
| D19 | NOT_RUN. |
| T2 | PASS. |

## New defects

| ID | Severity | Summary | Repro / evidence |
|---|---|---|---|
| D21 | P1-candidate | After the first fresh install, New game put the party **inside the Market hall** (by the "lit center doorway" text) instead of outside on Green Street, and the party could not move: stick, D-pad and touch all did nothing. Pause → World Map did nothing; Pause → Character worked. It survived Return to Main Menu, force-stop and Continue. The game rendered at 60 Hz the whole time. | Seen once; **not reproduced** in 2 tries. Differences from the clean runs: first launch after install, the GPU-profile overlay was on, the notification shade was pulled by someone at the phone during intro page 1, and practice was skipped with L1+L2. Run 2 (`pm clear`, perfProfile) and run 3 (shade opened and closed with `cmd statusbar` during the intro) both started outside and walked normally. Evidence: `D21-stuck-arrival.png`, `D21-still-stuck-after-continue.png`, `D21-clean-repro-walks.png`; the stuck save is `shots/hwtest-fresh-stuck.tar`, logs `shots/logcat-fresh-stuck.txt` and `logcat-before-s7.txt`. If it recurs it blocks a New game, and OP-1 starts from New game. Next step: load that save on host and read the party position and movement locks. |
| D22 | P3 (needs repro) | In the Market, walking north toward the Kuru Kuru counter, P1 went past the back counter line and out of view (only Theo and Wren visible at the wall); walking south brought P1 back. Possibly a collision gap at the north wall, possibly just camera occlusion. | `D22-p1-past-north-wall.png`, `D22-p1-back-on-floor.png`. From `02-seal-03`, Square to return to the Market, stick north about 3 s. |
| D18 cause (unverified) | P2 (D18 reopen) | Not the appended tail: at `gameplay/session.h:10017` the remark and weather tail is added *before* `markNpcDialogue`, so `ambientText==npcDialogueBanner` still holds. Leading lead: Sal stands beside the Portland west gate, and the GATE LOCKED card was up in the failing frame. The page-turn path gives up when `world.nearGate(i)` is true (`session.h:8706`), so near a gate Confirm falls through to a new talk. Most Sal lines fit one page, which is why it only shows on the long ones. | `D18-sal-retalk-not-page2.png` (GATE LOCKED visible). Host test idea: page a 2-page walk-up line with the speaker inside the gate radius. `tests/finish_d18_tests.cpp` does not place a speaker near a gate. |

## Observations

- A guide line is cut off: "here on Portland Confirm: more (1/4)".
- The Portland west gate shows GATE LOCKED after entering from the Common. That is expected: the map lists Portland as "locked: west and east gates".
- NPCs standing at shop doors (Owen, Bram, Sal, Ray) take the Confirm prompt before the shop does. That blocked three rows here and will slow a real player too.
- Someone at the phone turned off the developer "Profile GPU rendering" overlay (`debug.hwui.profile` is now empty) during the session.

## NOT_RUN, needs the owner

- HW-2 HDMI rows D2 and D10 (need the monitor).
- HW-3 M1–M7, including L7 (airplane mode), two DualSense controllers and Bluetooth.
- Any row that needs charge or stagger (the virtual pad has no analog trigger).
- D19, live D9, L2, L3, D18 Hannah: runnable by an agent, but not reached this session (see rows).

## Owner decisions

1. **D21:** treat it as P1 and investigate the saved stuck state now, or wait for a second sighting?
2. **D9:** GC is down from 80% to 41% of fight windows but still over the DEC-6 bar. Keep it as a P2 known issue, or make fight allocations a fix task?
3. **DEC-2 warm-up:** both soaks fail only because of the first window after loading. Should the first window after a load be excluded from DEC-2?
4. **D18:** reopen for speakers who stand near a gate (Sal on Portland)?
5. Branch `hwval-0.1.123-batch` (81 MB blob) can be deleted once this report is merged. Delete it?
