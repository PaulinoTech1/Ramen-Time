# Handoff: next steps toward the Dec 30 playable path (tests, playtest, decisions)

- **From:** Claude (PaulinoPower1 session, 2026-12-08), at Boss's request: "push these tests to the github, I can't run them now."
- **To:** whoever picks up next: Boss on the Pixel, or an agent on PS5Killer or a VM.
- **Base:** `main` @ `cb0ef2f` (PR #25 merged). Plan: `docs/plans/playable-by-dec30.md`. Triage so far: `docs/validation/m1-test-triage.md`.

Format follows `handoffs/README.md`.

---

## 1. Task and objective

Move the Dec 30 plan forward on three tracks that can run in parallel:

| Track | Who | What |
|---|---|---|
| **A. Owner decisions** | Boss | Answer four questions that hold red suites (section 6.1). About 10 minutes. |
| **B. Act 1 device playtest** | Boss, on the Pixel | New Game → Practice Rooster → opening → Geno → errand → rematch → Seal 1 (section 6.2). |
| **C. M1: make the host suite green** | Agent | Classify and fix the 42 red suites below, starting with the two-press group that breaks the campaign bot (section 6.3). |

## 2. Current status

### 2.1 Host suite on `main` @ `cb0ef2f` (measured 2026-12-08, MSVC/Ninja Release, full ctest)

- **281/323 pass, 42 fail.** `HOST_BENCH_CHECKSUM=3329` (the acknowledged baseline).
- **Count history:** 37 → 28 → 25 (M1 batches 1–2) → 46 after PR #21 (`c651c69`, playability fixes) → 42 after PR #25.
- **Biggest finding:** `full_campaign_run` **fails at Seal 1**: `Seal 1/14: Kettle Warden @ Canal Ramen District (Lv2) ... FAILED TO START!`. The scripted bot can no longer start a regional fight, so the "bot finishes the whole campaign" claim in the plan is **not true on `main` today**.

The groups below come from each suite's first failure message plus the commit history. They are **hypotheses to confirm**, not verdicts.

| Group | Likely cause | Suites | First failure (example) |
|---|---|---|---|
| **1. Two-press boss challenge** (priority 1) | `c651c69` made every regional boss need a deliberate two-press challenge. Tests and the campaign bot still press once. Probably stale tests; confirm the two-press flow itself works (`playability_fixes_tests` passes). | `rail_conductor`, `brine_matriarch`, `chalk_comb`, `lattice_bantam`, `blizzard_broody`, `orchard_hen`, `chimney_rooster`, `bellringer`, `archivist_chick`, `broth_broker`, `lantern_fowl`, `fourteen_seals_campaign`, `regional_wipe_retry`, `full_campaign_run` | "Square at the platform starts the Rail Conductor fight"; "one press at another trigger challenges that boss" |
| **2. Gate travel and guard routing** | `4607abd`: a guarded gate now starts the guard fight, and the gate cooldown went from 30 to 15 ticks (triage doc: deliberate). | `fight_end_travel`, `qf_map_navigation`, `guard_aware_routes`, `guard_guidance_both_routes` | "29 idle ticks hold the party; a Confirm press on the 30th travels…" |
| **3. 12-district world and new routes** | Wave 2 areas plus the Canal south exit changed first hops and map text (triage doc: deliberate). | `guidance_fixes`, `r1_guidance_map`, `r1_m4_guidance`, `r1_m4_markers`, `r1_m5`, `r2_active`, `r3_handoff`, `street_connectivity`, `long_duration_soak`, `seamless_loading`, `seamless_gate` | "unvisited objective names the first hop, not the area"; "tour: all 10 areas visited (mask 1023)" |
| **4. Map length** (needs owner decision 3) | Pause map reaches 63 lines across 12 areas. | `fight_hud`, `text_focus` | "the full map is at most forty lines" |
| **5. Tether** (needs owner decision 2) | Radius 6 → 8 lets one player pull the party through a gate. | `tether`, `traversability_tests` | "every gate disc is walkable from spawn" |
| **6. Golden replay hashes** (needs owner decision 4) | Recorded before many intentional simulation changes. Re-baseline last, once groups 1–5 are classified. | `replay`, `qa_lab` | "REPLAY_CHECKPOINT tick=60 … result=FAIL" |
| **7. Scenes vs new gates** | The scene models still show closed ends where gameplay now has gates. Needs a device look. | `kelley_scene_tests`, `norwich_scene_tests`, `district_look` | (see the triage doc) |
| **8. Not yet examined** | Unknown: read before changing. | `counter_input`, `npc_selection`, `susano_cinematics`, `post_defeat_errand` | "the victory banner carries the ending line verbatim"; "the party walks to the diner" |

### 2.2 Device (Pixel 10 Pro XL)

- **Installed:** `com.ramentime.game` **0.1.78-main-cb0ef2f**, signed with PaulinoPower1's debug key. It replaced the earlier PS5Killer-signed install, whose save was discarded with Boss's OK. A build signed with a different key needs `adb uninstall com.ramentime.game` first, which wipes the save.
- **External monitor:** HDMI is display 29 on 2026-12-08. Re-check with `adb shell dumpsys display | grep displayId`.
- **DualSense triggers (PR #24, owner-approved feel):**
  - R2 builds with the throw charge.
  - L2 stiffens with depth and pulses while held.
  - The Bluetooth relay now works from the game over loopback TCP. Rerun the relay after every install.
- **Not yet verified on the device:**
  - Golden Chicken hardening (PR #22);
  - playability fixes 1–7 (PR #21);
  - tutorial refinement (PR #16);
  - certification defects D2, D9 and D10.

## 3. References

- **Plan and triage:** `docs/plans/playable-by-dec30.md`, `docs/validation/m1-test-triage.md` (the open owner decisions are at its end).
- **Boss decisions log:** `docs/agents/DECISIONS.md`.
- **Two-press challenge:** `c651c69` (`gameplay/session.h`); `tests/playability_fixes_tests.cpp` shows the intended presses.
- **Campaign bot:** `tests/full_campaign_run_tests.cpp`.
- **Trigger relay:** `tools/dualsense-bt/README.md`, `tools/dualsense-bt/start-relay.sh`.
- **Golden Chicken hardening and its open companion question:** PR #22, `tests/chicken_hardening_tests.cpp`.

## 4. Tests actually executed (2026-12-08, PaulinoPower1)

| What | Result |
|---|---|
| Full host ctest, `main` @ `cb0ef2f` (MSVC 2022, Ninja, Release, 14 jobs) | 281/323 pass, 42 fail (list above) |
| `profile_bench` | `HOST_BENCH_CHECKSUM=3329` |
| Java checks (`tests/run-java-checks.cmd`, at PR #24's head) | 23/23 suites pass |
| `assembleDebug`, `:app:testDebugUnitTest` (at PR #24's head) | build succeeds; 8/8 pass |
| Device install of `cb0ef2f`; trigger relay up; game on display 29 | done, title menu shown on the monitor |

No playtest was run on this build. Boss couldn't play this session.

## 5. Known limitations and risks

- **The groupings in 2.1 are inferred from first-failure lines only.** Each suite can hide more failures behind the first `require()`. Use the triage doc's method: compile a "keep going" copy to list every failing check.
- **Group 1 may hide a real bug.** If the bot still can't start a fight after pressing twice as `playability_fixes_tests` does, the game is broken, not the test. **Check this first.**
- **Golden Chicken difficulty is measured on the host only.** PR #22 left "companions help too much" open; Act 1 is the place to judge it.
- **Saves:** the save format didn't change (43 records). The old device save is gone, so Act 1 starts from New Game.

## 6. Exact actions requested

### 6.1 Boss: four decisions (they unblock groups 4–6 and story pacing)

1. **Story pacing.** Keep the authored timing (late quests start around visit 30), or shift whole quest timelines earlier, beats and choice together?
2. **Co-op tether.** Keep "one player can pull the party through a gate" (radius 8), or require the party near the gate?
3. **Pause map length.** Trim the about 10 duplicate cross-street lines, or raise the caps (40 lines in `fight_hud`, 55 lines / 2,600 characters in `text_focus`)?
4. **Replay hashes.** OK to re-record `replay` and `qa_lab` golden hashes once groups 1–5 are classified as intentional?

### 6.2 Boss: Act 1 playtest on the Pixel

**Setup**, from a PC with adb, the Pixel on wireless debugging:

```
adb devices                                  # the Pixel must be listed
tools/dualsense-bt/start-relay.sh            # expect "relay up" and "HID host ready"
adb shell am start --display <id> --windowingMode 1 \
  -n com.ramentime.game/com.ramentime.game.controllers.ControllerActivity
```

Use the HDMI display id from `dumpsys display`; omit `--display` to play on the phone.

**Play, and note anything blocking, confusing or annoying:**
1. **New game**, solo with crew on (the default).
2. **Practice Rooster warm-up:** are the prompts clear, and do the companions not skip steps?
3. **Opening, Golden Chicken:**
   - Feel the Wing Sweep (dodge out of the suck-back), the Phase 2 black hole pull, and the Phase 3 loud cluck with screen shake.
   - **Is it still too easy with Theo and Wren?** That's the open PR #22 question.
   - Also try it with crew off.
4. **Win or lose:** if you lose, check that Geno greets you and the recovery errand is obvious.
5. **Errand** to Miss Ramen and back. Do you always know where to go?
6. **Golden rematch, then Seal 1 (Kettle Warden, Canal).** Check that the two-press challenge reads clearly.
7. **Quit and resume** once mid-act. Nothing should be lost.
8. **Triggers:** R2 builds while charging; L2 deepens and pulses; both go slack when paused.

**Report:** one line per issue, tagged *blocker*, *confusing* or *annoying*, with where it happened. Add a photo or screenshot if a screen looks wrong: `adb exec-out screencap -p -d <physical display id> > shot.png`.

### 6.3 Agent: M1, in this order

1. **Group 1:**
   - Confirm the two-press challenge works the way `playability_fixes_tests` exercises it.
   - Update the 13 regional suites and the `full_campaign_run` bot to press twice.
   - **Exit:** `full_campaign_run` reaches 14/14 seals → THE FIFTH BOWL with `issues=0` again.
   - If the second press doesn't start the fight, stop and report it as a game bug.
2. **Groups 2, 3, 7, 8:** classify each failing check as stale or a regression, with the method in `docs/validation/m1-test-triage.md`. Fix the game for regressions; update the test for deliberate changes, with the commit that changed the behaviour.
3. **Groups 4–6:** once Boss answers 6.1.
4. **Throughout:**
   - Branch and PR per batch; Boss merges.
   - Keep `HOST_BENCH_CHECKSUM=3329`.
   - No save-format change.
   - Record each classification in `docs/validation/m1-test-triage.md`.

## 7. Expected completion evidence

- **M1:**
  - Full ctest on `main` passes, with the passing count and the denominator.
  - `profile_bench` still prints 3329.
  - Every one of the 42 suites appears in the triage doc as stale or regression, with the commit.
- **Act 1:** Boss's issue list (or "no issues"), with the build `versionName` played. Blockers and confusing items get fixed the same week (plan, M3).
- **Decisions:** Boss's four answers, recorded in `docs/agents/DECISIONS.md`.
