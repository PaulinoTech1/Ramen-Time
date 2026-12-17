# HW-0 — 2026-12-17

Plan: `docs/superpowers/plans/2026-12-16-finished-product.md`, Task 3.1. The owner said "run the HW-0 smoke test on the Pixel" in chat on 2026-12-17.

- **Device:** Pixel 10 Pro XL 58270DLCQ004Q8, Android 17 (CP4A.261205.008.B3), screen PIXEL-HANDHELD (landscape 2404×1080 in game, portrait lobby).
- **Build:** `com.ramentime.hwtest` 0.1.122-prs352-360 (code 122), APK SHA-256 `2b4af76f9293e2b4fe1bdba9747e3dfb937f0d09a30ae9983b0b30e3384d5f80`, signer 6c323ad9 (PS5KILLER). Made by `tools/build-rc.ps1`.
- **Commit:** local branch `integration/prs-352-360` (3bf2240d) = main 5288ad52 plus PRs #352–#360, merged locally, not pushed. This is main plus the open PRs, not main alone.
- **Input:** VIRTUAL-PAD, one uhid pad (`rtpadd`, focus-guarded to `com.ramentime.hwtest`).
- **Thermal start/end:** status 0 / status 0.
- **Single-window rule:** `com.ramentime.game`, `com.ramentime.hwtest` and `com.ramentime.game.test` were force-stopped before the session.
- **Raw evidence:** `C:\Users\Public\ramen-time-evidence\ramen-time-2026-12-17-hw0-0.1.122\` (all screenshots, UI dumps, pad log). Key frames are in this folder.

## Results

| Row | Result | Notes / evidence file |
|---|---|---|
| S1 | PASS | Cold launch 275 ms (`am start -W`), lobby focused. No `AndroidRuntime:E`, empty crash buffer. `S1-lobby.png` |
| S2 | PASS | One Confirm: "P1 Ready + Crew (Theo & Wren)", "Player 1: Ready". |
| S3 | PASS | After `pm clear`: the lobby shows only "Start new game". New game → Slot 1 → Market arrival "You came for lunch" (`S3-after-slot1.png`) → B starts Moves Practice, Lesson 1 of 8 (`S3-practice.png`). |
| S4 | PASS | Holding L1+L2 for 3.2 s returns to the Market arrival with the practice offer gone. `S4-after-skip.png` |
| S5 | PASS | Pause → World Map opens (`S5-world-map.png`). "Main Street" appears nowhere on the map. D14: the Common row was still "???" (unvisited) at this checkpoint, so that row was not read. |
| S6 | PASS | Stick south 5 s from the Market: "Now entering Quinsigamond Lake", no Confirm needed (gate-less Tier A, #336). D15 does not reproduce. `S6-south-1.png` |
| S7 | PASS (see note) | Pause → Return to Main Menu, force-stop, cold relaunch (313 ms), Continue → Slot 1. Campaign state kept: Day 1, Seals 0/14, same quest, P1 24 HP and unspent point, map "Explored 2/12" with the Lake listed (`S7-map-after-continue.png`). The party resumes at the Market, not the Lake. That is by design: Continue places the party at the furthest ramen-shop checkpoint (save slots + shop checkpoints, 2026-12-09, `Session::applyCheckpointPlacement`). The plan's "same area" wording predates that design. |
| S8 | PASS | Canal District → pressure house → Kettle Warden shop → order → fight. The HUD is a compact top strip: boss name, HP bar 268/400, one party line (`S8-fight-hud.png`). D7 is fixed on device, in the same fight the certification reported. |

Setup note: S5–S8 ran from the act checkpoint `01-after-opening`, exported from main 5288ad52 and loaded with `tools/load-m3-checkpoint.py --package com.ramentime.hwtest --checkpoints .tools/checkpoints-5288ad52` (PR #358) after `pm clear`. That is the first device use of the new loader options; the load verified and the lobby showed "Saved Campaign · Act I · Day 1 · Bosses Defeated: 1".

## Defect checks on device

| ID | Result |
|---|---|
| D3 | PASS. A fresh lobby shows only "> Start new game", focused, no Continue (`S1-lobby.png`). With a save, "> Continue game" is focused and New game sits below it. |
| D6 | Looks fixed. The combat card rim is bronze/orange, not grey (`S8-fight-hud.png`). P3; not measured against the colour. |
| D7 | PASS (S8). |
| D14 | Partial (S5). No "Main Street" anywhere on the map, but the Common row was not visible yet. |
| D15 | PASS (S6). |

## Perf
NOT_RUN. HW-0 has no perf rows. Soaks are HW-1.

## New defects

- **D16 (P3, new):** the red "GATE LOCKED — Defeat the boss guarding this gate to open the east gate" banner stays up inside the Kettle Warden's ramen shop, on top of the shop's own text (`S8-after-confirm.png`). Repro: checkpoint 01-after-opening, Continue, walk east into the Canal District to the pressure house, press Confirm.
- **D17 (P3, new, seen once):** in the "New game: choose a save slot" dialog, the first Confirm did nothing; the list had no focus until a D-pad press. The Continue dialog had Slot 1 focused at once. Repro: clear hwtest data, launch, join with Confirm, Confirm on "Start new game", then Confirm again. Needs a second repro (possibly a launch-timing race).

## Notes

- The checkpoint loader leaves `shared_prefs/` and `market-campaign.xml` world-readable and world-writable (777 / 666) after a `pm clear`. The game's own files are 660. Debug test package only, but worth tightening in `tools/load-m3-checkpoint.py`.
- `com.ramentime.game` (RT_2 0.1.119) is installed only in the Private space (user 10) and has never been launched there. User 0 has no install and no data, so there is no owner campaign on this phone. Task 6.3's "existing campaign loads" step needs the owner's decision.
- The pad was unregistered, the daemon stopped, and the phone left on its home screen.

## Open questions for the owner
1. S7: should the plan's S7 pass rule be "campaign state kept, party at its shop checkpoint", matching the 2026-12-09 design?
2. Task 6.3: RT_2 has no campaign on this phone. Install 1.0.0 into the Private space (user 10), into the main profile, or both?
