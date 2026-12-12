# Hardware test: world accessibility and game mechanics (2026-12-11)

Device: Pixel 10 Pro XL (Android, wireless adb), game shown on an **external
1920x1080 monitor** (V156F1, logical display 37), fullscreen. Input: virtual USB
HID gamepads (`adb shell hid -`), generic vendor, so the game labels buttons A/B/X/Y.
Build under test: side-by-side debug app `com.ramentime.hwtest`, code at
`909ecc6` (PR #273 branch: #272 revive/poison fixes + #273 traversal fixes +
the native build fix below), plus a test-only world trace (see Harness). The
owner's RT_2 (`com.ramentime.game`) was not used for testing.

Evidence: [hardware/2026-12-11-world-access-45493cd/](hardware/2026-12-11-world-access-45493cd/)
(screenshots, `route2-*.jsonl` per-crossing records with position traces,
`trace-repro.log`, driver tools). Fight recording: `artifacts/hwtest-2026-12-11-golden-fight.mp4` (not in git, 26 MB).

## Summary

- **Every district and interior is reachable on hardware.** All 30 directed
  street crossings were driven with a closed-loop "player" (stick re-aimed at
  the gate every ~0.15 s), in a fresh campaign and with all 14 seals, plus the
  Technocopia lobby, the elevator to Floor 6 and back out.
- **Gate locks behave exactly as the code says.** Fresh campaign: the 8
  guarded gates refused and named their guard; the other 22 crossed. 14 seals:
  26 crossed and the 3 gates held by the optional pigs (still alive in that save)
  refused; Market S was not completed in that save (the D13 arrival freeze
  outlasted the driver's timeout) but crossed in the fresh save. Elm Park (changed in #273): 14 of 14 crossings in or out succeeded, 1.6-6.4 s,
  with no side-steps.
- **Critical build defect found and fixed (D12):** the direct-native APK path
  shipped a library that cannot load (`cannot locate symbol
  ramen::forgeBossFrame`). This also affects the RT_2 0.1.85 now on the phone.
- **Revive is broken in the Golden Chicken retry fight (D15)**: defeat screen
  plus "Your crew is coming to revive you!", and no revive comes.
- Movement locks for ~20 s on gate arrival in the Market (D13), crew can pull
  the party through a gate early (D14), and several button-label defects on
  non-PlayStation pads (D16).

## World accessibility

| Run | Save | Attempts | Result |
|---|---|---|---|
| W1 | checkpoint 01 (after opening, no gate guards beaten) | 32 + repro runs (all 30 directed gates covered) | 22 open gates crossed (21 closed-loop, Market E in the calibration walk), 8 guarded gates refused with a locked prompt, 0 stuck |
| W2 | checkpoint 04 (14/14 seals, pigs alive) | 34 + mechanics runs | 26 crossed; Kelley W, Common W, Canal W refused (pig guards alive: correct); Market S timed out behind the D13 freeze |
| Interiors | checkpoint 04 | 4 | Portland door -> Technocopia Lobby -> elevator -> Floor 6 -> elevator -> Lobby -> Portland: all PASS |

Locked gates seen in W1 (prompt text from the HUD): Canal W (Tonkotsu, optional),
Canal E (Kettle Warden), Kelley W (Chashu, optional), Common W (Truffle,
optional), Common E (Glassbeak), Common S (Chalk Comb), Portland W (Census Hen
+ Lantern Fowl), Portland E (Rail Conductor).

Design notes (not defects, decide if intended):
- In a fresh campaign, walking into Canal or Worcester Common enters a cluster
  (Canal, Norwich, Elm Park, Common) with no walkable way back to the Market
  side until a guard is beaten; Collect is the only way out. Collect worked
  every time (Norwich -> Market spawn).
- The three "optional" pigs keep their gates locked even at 14/14 seals.
- World map on device: "Explored: N/12 areas", "(locked: west gate)" row
  suffixes and boss "- east gate" lines all render (PR #273).

## Mechanics

| Mechanic | Result | Notes |
|---|---|---|
| Walk | PASS | 3.60 units/s measured (spec 3.6) |
| Scooter (Dodge) | PASS | 7.20 units/s measured (2x); header still says WALKING (D19) |
| Gate travel / refusal | PASS | see above |
| Collect returns to Market | PASS | label says "Square"/"A" on this pad (D16) |
| World map open/close | PASS | |
| Pause / resume (Start / B) | PASS | |
| Controller drop and rejoin | PASS | "P1 DISCONNECTED", touch controls appear, A rejoins as P1 |
| Story choices | PASS (UX defect D13) | one A answered/deferred both stacked prompts |
| Ramen counter order / eat | PASS | ordering and eating work (fullness 36 -> 44); tab header defect D17 |
| Boss fight (Golden Chicken retry) | PASS | starts, boss HP 600 -> 446, telegraph zones, crew fights |
| Throw / guard / charge / dodge inputs | PARTIAL | inputs delivered; effects not isolated (virtual pad has no analog trigger axis) |
| Crew revive of downed P1 | **FAIL (D15) -> PASS after fix `057f4b1b`** | round 2: Theo revived P1 and Wren on the fixed build |
| P1 revive / cure hold on a controller (Field Manual lessons 11-12) | **FAIL (D22) -> PASS after fix `5cd41645`** | round 2 |
| Antidote (Guard+Confirm, lesson 13) | PASS | poison 1 -> 0 instantly |
| Save persistence across force-close | PASS | Day 2 and 12/12 explored kept |
| Cooking, Bowl Builder, Miss Ramen/Betty's interiors, 2-human revive, rumble/adaptive triggers | NOT_RUN | |

## Defects (numbering continues from round 1, D1-D11)

**D12, critical, FIXED in `909ecc6`.** `tools/build-native-direct.ps1`
(the `-PramenDirectNative=true` path used for RT_2) compiled 2 sources; the
Forge boss models moved to 26 more (`b5c6422d`). A shared library may link with
undefined symbols, so the build passed and the game refused to start a
session: "Native arena library is missing" (`dlopen failed: cannot locate
symbol ramen::forgeBossFrame`). The RT_2 0.1.85 installed on the phone has the
same two undefined symbols. Fix: the script reads the source list from
`CMakeLists.txt` and links with `--no-undefined`. **RT_2 still needs the fixed
APK installed** (`artifacts/rt2-0.1.86-45493cd-nativefix.apk`, same signer).

**D13, major UX.** Arriving in the Market through a gate (from the Lake or
Portland) opens story choices ("The Alleyway Chairman", "The shop at 2:13 AM")
at the same time. While open, the left stick moves the choice cursor, so the
player cannot walk for ~20 s; nothing says movement is locked, and both
prompts say "Press A / RB: decide". Trace: P1 frozen at (-0.90, 6.03) from
21:42:39.8 to 21:43:00.7 with the stick held (`trace-repro.log`). Arriving by
Collect does not trigger it.

**D14, moderate.** A crew companion stepping into an open gate disc carries the
whole party across before the player arrives. Portland S at 21:41:40.6: P1 at
(0.90, 7.57), outside the trigger; Theo at (-0.03, 8.37), inside; the party
crossed. The auto-cross loop (`session.h` ~7940) checks every member; the
ambush loop just above it skips companions. Crew hold a fixed +z offset, so on
south gates they lead and trigger ~0.75 units early.

**D15, major, FIXED in `057f4b1b` (root cause in Round 2).** Golden Chicken retry fight (checkpoint 04, solo + crew): P1
went down at ~14 s; the screen showed the defeat panel ("You're cooked ...
Press A: retry") together with "Your crew is coming to revive you!" for 15+ s.
The crew were no longer drawn in the arena and no revive happened. The message
(`GameActivity.java:2816`, `humanDown && crewMask!=0`) ignores the fight-over
state. Root cause of the defeat itself (crew also down, or crew not counted)
is not established. Evidence: `25c-throw.png`, `25e-charge.png`,
`26-after-wait.png`, the fight recording.

**D16, minor, labels on generic/Xbox pads.**
- "Press Square to return to the Market" becomes "Press X to return..." and a
  later rewrite in `HudText.readable` turns every "Press X to" into the
  Confirm label: the HUD says **"Press A to return to the Market"**, but Collect is X.
- "Press Square (Collect)", "Confirm (X)" and "Press A / RB" (story) phrases are
  not converted at all, so the pad sees PlayStation names.

**D17, minor.** The counter shows "TABS (Left/Right)" but no input switches
tabs: `stepCounterTabCursor` (`complete_game_cohesion.h`) is never called.
Scrolling up/down moves through all sections, which works.

**D18, minor.** The Continue save-slot dialog ignored gamepad A on the virtual
pad (keyboard Enter worked). Recheck with a real DualSense.

**D19, minor.** HUD header reads "WALKING" while riding the scooter.

**D20, minor.** After an arrival or Collect, the gate cooldown only counts down
once input arrives, so the first move lags ~0.5 s.

**D21, content.** The Kuru Kuru cook says "Seven seals. Halfway there" on a
14/14 save.

Also seen: a crew bark can replace the HUD status for a few seconds and hide
the "[LOCKED GATE]" line right when the player reaches a locked gate.

## Round 2 (same day): revive, cure, poison, and the D15 root cause

Build: hwtest 0.1.90-0.1.93 with a test-only fight trace (`tools/hwtest-fighttrace.patch`:
arena ticks, result, per-player present/connected/health/revive/poison, P1's frame input,
tag `RamenFight`). Evidence in `hardware/2026-12-11-world-access-45493cd/r2/`.

**D22, critical, FIXED in `5cd41645`: P1 on a controller could not finish a
revive or cure hold.** Field Manual lesson 11, P1 within 1.75 of the downed
partner, A held 3 s: `reviveTicks` climbed to 15-18 and reset several times a
second (`11-revive-input-trace.log`) while P1's stick, fire, dodge, charge and
cancel stayed idle; the frame input showed interact dropping to 0 for single
frames. The HUD refresh in `GameActivity` cleared `interacting[0]` (meant for a
held touch INTERACT when a pad takes P1) whenever it was set, and that flag is
also P1's controller Confirm. Players 2-12 were not affected; host tests feed
native inputs and could not see it. After the fix the same hold runs straight
to 90 (`12-revive-fixed-trace.log`), the revive and cure lessons complete, and
the antidote lesson passes.

**D15, FIXED in `057f4b1b`, root cause found.** `native.cpp` calls
`Session::prepareArenaFrame()` every frame, which reset the arena presence to
the humans-only mask. With the lone human down, `fightOver()` saw no living
present player, `bossFightActive()` went false so `step()` skipped restoring
the crew, `arena.step()` marked them disconnected, and `progress.observe()`
declared Defeat the frame P1 fell (`17-d15-fight-trace.log`: crew present
flickering, crew alive but disconnected at the defeat). Regional fights were
unaffected. Fixed build: no flicker, P1 down no longer ends the fight; in one
run Theo revived P1 and Wren (P1 back at 50 HP, `21-d15-fixed-trace3.log`); in
another the boss knocked Theo out mid-channel, a real wipe. New host test drives
frames the native way and fails without the fix. Host gate 512/512, checksum 3521.

Also found in round 2:
- **D20 (extended):** after an arrival or Collect, a Collect press does not open
  the counter until the stick has moved once (the same idle freeze).
- **D23, minor:** Settings says "20-Lesson Field Manual"; the manual has 21 lessons.
- **D17 (refined):** `GameActivity` forwards D-pad left/right to the counter as a
  horizontal axis with a comment saying it switches tabs, but the native counter
  never reads it.
- **Harness:** D-pad presses in menus are occasionally dropped on the virtual
  pad (recheck with a real controller); `tools/menu_select.py` reads the
  highlighted row instead of counting presses.

## Harness

- `tools/hwd.py` / `hwc.py`: driver daemon from round 1 (two virtual pads,
  screenshots via `screencap -d <physical id>`, uiautomator); now survives a
  client dying mid-reply.
- `tools/hwtest-worldtrace.patch`: **test-only** native log of area, P1-P3
  positions, gate side and cooldown every 6 frames when
  `adb shell setprop debug.ramen.worldtrace 1`. Applied only to the hwtest
  builds 0.1.88/0.1.89; not committed to the game.
- `tools/route2.py`: closed-loop crossing driver (re-aims at the gate, records
  corrections, stalls, wrong-area arrivals, locked prompts). `one.py` runs one
  crossing. `world_model.py` mirrors `kAreas`/`kGateGuards` for expected results.
- The first open-loop attempt (`route.py`, `route-w1-fresh.jsonl`) is kept for
  the record; its Elm Park "stayed" results were driver error (fixed-time
  steering after a pond detour), not game defects: the closed-loop runs crossed
  Elm Park E every time.
