# HW-1 — 2026-12-17

Plan: `docs/superpowers/plans/2026-12-16-finished-product.md`, Task 3.2. The owner said "run the HW-1 session on the Pixel" in chat on 2026-12-17, and "mark L7 not run and move it to HW-3".

- **Device:** Pixel 10 Pro XL 58270DLCQ004Q8, Android 17 (CP4A.261205.008.B3), PIXEL-HANDHELD, on AC power.
- **Build:** `com.ramentime.hwtest` 0.1.122-prs352-360 (code 122), SHA-256 `2b4af76f…5f80`. It is main 5288ad52 plus PRs #352–#360 (local `integration/prs-352-360` 3bf2240d). Main had not moved since, so it is still the newest build with the Phase 1 fixes.
- **Input:** soaks have no input. L1–L6 and the checkpoint loads use VIRTUAL-PAD (one pad). D12, Boss Suite and Ramen Party use TOUCH (pad unregistered).
- **Thermal:** status 0 at every reading through both soaks and the whole session. Battery 25.2 °C at the start, 32.5 °C at the end.
- **Raw evidence:** `C:\Users\Public\ramen-time-evidence\ramen-time-2026-12-17-hw1-0.1.122\` holds perf logs, thermal logs, screenshots and pad logs. Perf logs: `docs/evidence/perf/20261217/hw1-explore.log` and `hw1-fight.log` in the integration worktree (git-ignored).

## Results

| Row | Result | Notes |
|---|---|---|
| Step 2: exploration soak (`03-seal-07`, `capture.sh … live`, 900 s) | **FAIL (strict)** | Two of 90 windows are below 59.5 Hz: 59.17 (the first window after loading) and 55.85, which holds one 289 ms frame. Scene CPU stayed at 3–4 ms in that window, so the stall came from outside the game loop. It may have been my own screenshot check about 40 s in; not proven. No window under 30 Hz. Thermal 0, 0 crashes, 0 `gl_error`. GC in 40 of 89 sampled windows. `explore-start.png` |
| Step 3: fight soak (`capture.sh … probe 8`, 900 s) | PARTIAL | Thermal 0 throughout (battery up to 29.9 °C), 0 errors. 54,120 frames in 900 s is about 60.1 fps on average, and the worst present wait was 34 ms. **Probe mode logs no `RamenPerf` windows**, so per-window `callbackHz` and the DEC-6 GC rule cannot be judged from this run (tooling defect T2). |
| D9 (DEC-6), measured on two live Rail Conductor fights with `perfProfile` | **FAIL** | About 20 fight windows (bossState 0–3 and 5). GC in 16 of 20 sampled windows (80%; the bar is at most 25%). Three windows had a frame over 50 ms (78.7, 109.9, 62.0 ms). Lowest fight window 59.39 Hz. UI dumps during the second fight may add spikes; GC counts are the game's own. D9 stays OPEN P2, per DEC-6. `L4-midfight.png` |
| L1 mid NPC dialogue | PASS | Talking to Sal on Portland Street, then Home, 10 s, `am kill`, relaunch, Continue. No dialogue stuck open, the party walks, and a new talk (Owen) starts normally. |
| L2 shop / counter menu with an item selected | NOT_RUN | The virtual pad could not open a shop menu: at the Conservatory door, Confirm alternated the Details panel and Chef Hannah's "A: more (1/3)" line (see D18). |
| L3 mid cooking, heat held | NOT_RUN | Needs a counter menu (same blocker as L2). |
| L4 mid boss fight | PASS | Rail Conductor fight at 363/550, then Home, 10 s, `am kill`, relaunch, Continue. Back exploring at the shop checkpoint (Worcester Common), Seals 3/14, quest names the Rail Conductor. The save is not corrupted. |
| L5 right after a seal | NOT_RUN | Needs a won boss fight; the fight bot lost the Rail Conductor (the party wiped inside 70 s). Owner session. |
| L6 force-stop during exploration | PASS | Continue works; Worcester Common, Seals 3/14. Note D19. |
| L7 airplane mode | NOT_RUN (needs owner) | Moved to HW-3 by the owner (plan row M7 added in this PR). |
| Step 5: checkpoint loads | PASS (5/5) | `01` Market 0/14 → Canal District; `02` Common 3/14 → Union Station; `03` Norwich Street 7/14 → Elm Park (`CP-03-seal-07.png`); `04` Portland Street 14/14 → the final Golden Chicken rematch (`CP-04-seal-14.png`); `05` Market 14/14 → the convergence circle. Seal counts and objectives match `reports/m3-pixel-checkpoints.md`. Loaded with `--package com.ramentime.hwtest --checkpoints .tools/checkpoints-5288ad52` (#358). |

## Extra device rows (from Tasks 1.3 and 2.1)

| Row | Result | Notes |
|---|---|---|
| D12 Boss Suite loadout, TOUCH | PASS | "› Start fight (everyone goes with their current items)" sits fully above the touch bar, about 60 px clear (`D12-loadout.png`). The select screen also clears the bar (`D12-suite-1.png`). The card scrolls; nothing lies under the bar. |
| D14 map | PASS | With the Common visited (`02-seal-03`), its row reads "Worcester Common - Burnside Fountain and Turtle Boy"; "Main Street" appears nowhere on the map (`D14-map-common.png`). |
| Boss Suite enter / leave (TOUCH) | PASS (fight start NOT_RUN) | Extras & Arcade → BOSS SUITE → select → loadout → Dodge / Back twice → lobby. |
| Extras & Arcade drawer (TOUCH) | PASS | Opens with RAMEN PARTY, BOSS SUITE and the arcade note. |
| Ramen Party (TOUCH) | PASS | The panel opens ("Party is off", approve-every-player text, Start Party, Close) and Close returns to the lobby. No permission prompt; the party was not started (`party-1.png`). |

## New defects

- **D18 (P2, needs repro):** "A: more (n/m)" on NPC chats and at a shop door does not page. Sal (Portland Street): each A shows a new line, still "(1/2)". Chef Hannah at the Conservatory door: A alternates her "(1/3)" line with the Details panel and never reaches page 2, and the shop menu does not open. Story text paging does work ("Portland Awning Queue" went 1/3 → 2/3). It blocked L2 and L3.
- **D19 (P3, observation):** after the L4 restore the quest read "The Rail Conductor holds a seal at Union Station"; after the L6 force-stop and restore (no fights in between) it read "A seal holder waits at Union Station" again. Possibly the Continue placement's `regional.reset()` followed by a later save. Seals and area were kept.
- **D20 (P3):** in touch play, a lobby button needs two taps; the first tap only focuses it.

## Tooling defects

- **T1:** `tools/perf/capture.sh live` cannot enter the game any more. It taps "Continue game" by exact text, but the focused button reads "> Continue game", and the save-slot dialog that follows is not handled. This session used a local patch (`pads/capture-slot.sh` in the evidence folder).
- **T2:** `capture.sh probe` logs no `RamenPerf`: `GameActivity.java:2565` calls `configureProfile` for probe mode but never sets `profiling=true`. So the plan's fight soak cannot measure `callbackHz` or GC (DEC-6).

## Not run
L2, L3, L5 (see above), L7 (moved to HW-3), Boss Suite fight start.

## Open questions for the owner
1. D9 fails DEC-6 (GC in 80% of fight windows). Keep it as a P2 known issue, or should allocation work in fights become a fix task?
2. The exploration soak's single 289 ms frame: re-run the 15-minute soak with no screenshots during it to settle whether it was mine?
