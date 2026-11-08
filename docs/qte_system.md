# Cinematic Combat: QTE System

Interactive boss cutscenes (quick-time events) for Ramen Time. All timing
is simulation ticks at 60 Hz; a QTE never reads wall-clock time and never
applies damage itself. It resolves to an outcome, and the caller applies
the consequence exactly once from that outcome.

## Files

- `gameplay/qte.h` — the QTE state machine and sequence runner.
- `gameplay/cinematic.h` — the cinematic definitions registry, camera
  timelines, and the HUD display helper.
- `gameplay/session.h` — the Fourth Egg hook (opening entrance) and the
  outcome application.
- `app/src/main/cpp/native.cpp` — the `cinematicText` JNI.
- `app/src/main/java/com/ramentime/game/controllers/GameActivity.java` —
  the HUD prompt with the configured button label (`cineHud`,
  `buttonLabel`).
- Tests: `tests/qte_tests.cpp` (101 checks), `tests/cinematic_tests.cpp`
  (38 checks), `tests/fourth_egg_tests.cpp` (28 checks).

## State machine (Section 11)

```
INACTIVE -> CINEMATIC_START (30) -> CAMERA_TRANSITION (30)
  -> PROMPT_PREPARATION (15) -> AWAITING_INPUT (window)
  -> RESULT_ANIMATION (30) -> next prompt (PROMPT_PREPARATION)
  -> RETURN_TO_GAMEPLAY (finished)
```

Durations are ticks at 60 Hz. The prompt is visible from
PromptPreparation onward, so the player sees the command for 15 ticks
(0.25 s) before the deadline starts. The deadline clock runs only while
the prompt is visible and the target is connected.

## QTE types

| Action | Input | Notes |
|---|---|---|
| Dodge | Dodge (Circle/B) | fresh press |
| Confirm | Confirm (Cross/A) | fresh press |
| DirectionLeft/Right | left stick x < -0.5 / > 0.5 | fresh edge |
| HoldRelease | Charge (R2): hold, then release | holdTicks must be met before release |

A button sequence is a multi-prompt sequence (e.g. Phoenix: Dodge then
Confirm). A precisely timed defensive input is a Dodge with a narrow
window. A cooperative sequence is a group prompt (target -1). There is
no button-mashing mechanic.

HoldRelease uses Charge (R2) because Guard (L1) is mapped in Java but
is not forwarded to the C++ `Input` struct. If Guard is plumbed later,
the HoldRelease input should move to it.

## Window bounds

Tutorial 90-120 ticks (1.5-2.0 s), Standard 60-90 (1.0-1.5 s), Advanced
48-72 (0.8-1.2 s), Extreme 39-60 (0.65-1.0 s). Nothing below 39 ticks
is a legal window. `QteSequence::begin` rejects out-of-range windows.

## Fairness rules (enforced in code, not by convention)

- The prompt is visible before the deadline begins (PromptPreparation).
- Only a fresh press resolves a prompt: edge detectors are seeded from
  the current input levels when AwaitingInput starts, so a button held
  from before the prompt cannot resolve it or fail it.
- A fresh press of any other prompt action fails that player
  immediately. Charge/fire/collect never fail a non-HoldRelease prompt.
- HoldRelease: a hold started before the prompt does not count; the
  player must release and re-press. The release that arms the hold does
  not itself resolve the prompt.
- Disconnect: a disconnected target suspends the deadline (it does not
  advance) instead of failing. A suspend longer than 600 ticks (10 s)
  ends the prompt as a disconnect-timeout failure, and the caller must
  treat that failure as non-lethal (`disconnectTimeout` flag).
- Pause: `step(..., paused=true)` advances nothing.
- Termination: every prompt ends at its deadline; every sequence reaches
  ReturnToGameplay. `qteMaxTicks` bounds a sequence.

## Four-player support

- Targeted prompt (`targetPlayer` 0-3): only that player's input counts;
  other players' presses are ignored (neither success nor failure).
- Group prompt (`targetPlayer` -1): every present player resolves
  independently; the prompt waits for all of them or the deadline.
  Per-player results are kept (`results[i]`).
- Rescue (M4): a prompt marked `rescueOnly` runs only after the previous
  TARGETED prompt failed, only when a rescuer is named with
  `setRescuePlayer` (a living present player other than the target; the
  caller picks, since Session knows positions and health), never after a
  disconnect timeout, and never for a group failure. The rescue prompt is
  an ordinary prompt (fresh-press, disconnect, and pause rules apply) and
  its target is the rescuer only. A rescue that succeeds MITIGATES the
  failure: the caller applies the non-lethal outcome, but the failure is
  not erased (`anyFailure` stays true, `succeeded()` stays false).
  The named rescuer survives `begin()` (it is caller configuration, not
  sequence state). The Poltriumph cinematic carries the first rescue
  prompt (a 45-tick Confirm for a second player after the ricochet dodge).
- Defeat handling: a failed QTE never kills the party; consequences are
  per-player (M3: 20 damage to the failing player only), and a successful
  rescue converts a lethal failure to the mitigated outcome. The QTE
  never applies damage itself; the caller applies the consequence exactly
  once from the outcome (`failed()`, `rescueSucceeded`,
  `disconnectTimeout`).
- Per-player failure record (M15): `everFailed[i]` is set when a player
  fails any prompt in the sequence (recorded at the end of each prompt's
  ResultAnimation, from that prompt's `results[]`). It exists because
  `results[]` alone only holds the LAST prompt, and the Phoenix ring
  exemption needs to know whether a player failed ANY prompt: a player
  who fails the Dodge but succeeds the Confirm is still caught by the
  ring. `everFailed` is sequence state (cleared by `reset()`/`begin()`),
  unlike the named rescuer.

## Phase-transition cinematics (M15/M16)

When the Golden Chicken's health hits zero in phase 1 or 2, the Session
starts the phase cinematic BEFORE the Arena transitions, and freezes the
Arena until the QTE resolves (the Fourth Egg pattern, applied to
transitions). The transition itself is unchanged: a 90-tick Transition
state ending in a ring hazard (radius 3.0, damage 25, one tick, via the
Arena's ordinary boss-damage path). The QTE gates the ring, it does not
duplicate it.

- The ring-dodge mask (`GoldenChicken::ringDodgeMask`, a per-player
  bitmask): the Session sets it from the QTE outcome, before the Arena
  steps into the transition. The Arena's boss-damage block skips a player
  who is in the mask while the ring is the damage source
  (`boss.ringImpact`). The mask survives the 90 Transition ticks and is
  spent on the tick after the ring fires (`GoldenChicken::step` clears it
  when it sees the ring was active last tick); `defeat()` clears it too.
  `beginTransition` deliberately does NOT clear it (the Session sets it
  after the QTE resolves and before the Arena transitions).
- Phoenix (group): every present player resolves independently, and a
  player must succeed EVERY prompt to dodge the ring (`!everFailed[i]`).
  A player who fails any prompt takes the ring damage normally.
- Poltriumph (targeted): only the ricochet target can dodge the ring,
  either by succeeding the Dodge prompt or by being rescued after failing
  it (`!everFailed[target] || rescueSucceeded`). The other players take
  the ring damage normally: the ring is a party-wide hazard and the QTE
  only gives the prompted player a way to avoid it. The target is the
  nearest living player at trigger time; the rescuer is a living player
  who is not the target. With no living player there is no one to prompt
  and the transition proceeds without a cinematic.
- The ring shake: the Session calls `camera.shake(20, 0.3f)` on the tick
  the ring fires (`arena.boss.ringImpact` after the Arena step), so the
  transition ring shakes the camera once (disabled under reduced motion).
- A legacy single-phase fixture (`finalPhase=1`) has no transition and
  runs no phase cinematic; the boss is defeated directly.
- Trigger-time staleness: the Arena's per-player `connected` flag is only
  refreshed when the Arena steps, so it is stale at trigger time (false
  before the first Arena step). The target/rescuer selection therefore
  uses presence + `present` + living health only, never `connected`. The
  QTE reads the live inputs each tick and suspends the prompt if the
  target is actually disconnected.

## Save / resume boundary (Section 37)

QTE state is TRANSIENT and is never persisted. No RTCINEMATIC record.
If the game is saved mid-cinematic, the cinematic restarts from its
trigger boundary on load: the opening entrance re-triggers at the
trigger tick, a phase transition re-arms. The Fourth Egg's
`cinematicDoneThisEntrance` flag is transient too, so a restore from
disk re-arms it.

## Cinematics defined (registry)

| id | trigger | prompts | lethal |
|---|---|---|---|
| fourth_egg | opening_entrance | Dodge, group, 60 | no (tutorial) |
| phoenix_awakening | phase_1_to_2 | Dodge 72, Confirm 57 | yes (second prompt, advanced) |
| poltriumph | phase_2_to_3 | Dodge 60, runtime target; Confirm 45, rescueOnly | yes (higher difficulty) |
| kettle_warden_intro | regional_entrance | Dodge, group, 60 | no (intro) |
| census_hen_intro | regional_entrance | Dodge, group, 60 | no (intro) |
| glassbeak_intro | regional_entrance | Dodge, group, 60 | no (intro) |
| chashu_emperor_intro | regional_entrance | Dodge, group, 60 | no (intro) |
| tonkotsu_titan_intro | regional_entrance | Dodge, group, 60 | no (intro) |
| truffle_tyrant_intro | regional_entrance | Dodge, group, 60 | no (intro) |

## Regional entrance cinematics (M17)

When a regional fight starts, the boss's intro QTE runs first and the
encounter is frozen until it resolves (the Fourth Egg pattern, applied
to regional fights). Each intro is one group Dodge prompt (60 ticks,
Standard) on the shared `regional_reveal` timeline; failure is 20
damage, never lethal (floored at 1 HP), per failing player, with a
camera shake. A disconnected player takes no damage. The intro runs
once per fight (a per-fight flag, reset by `startRegionalFight`, so a
re-challenge after a wipe gets its intro again).

- The def is looked up by boss: `regionalIntroDef(BossId)` builds
  `<bossIdStr>_intro` (e.g. `kettle_warden_intro`) and finds it in the
  registry. The Golden Chicken and Susano have no regional intro.
- Registry validation now requires the def's `bossId` to be a valid boss
  registry id (not just `golden_chicken`), and `regional_entrance` defs
  must be nonlethal, like the opening tutorial. This is the same
  validation a future Susano def (M18) will pass through.
- HUD: the prompt shows in the combat HUD branch (GameActivity appends
  `cinematicText()` there). That branch previously had no cinematic
  text, so the M15/M16 phase cinematics were invisible on device too;
  the same one-line fix serves both.

No Susano cinematic exists yet (M18): only when the corresponding boss
stages exist. The framework already runs five-prompt sequences (proven
by `qte_tests`), so the five Susano stages need data, not a new runner.

## The Fourth Egg (M3)

Triggers at entrance tick 135 (the "SOMETHING GOLDEN DROPS IN" beat).
The QTE skips its own prelude (`skipPrelude`) because the entrance
already is the cinematic. The entrance clock freezes while the QTE
runs, so the QTE always completes inside the entrance stage. The
entrance's SKIP ARRIVAL is deferred, not lost: it sets entranceTicks to
239 and the entrance ends on the first step after the QTE resolves.

Outcome (applied exactly once at fight start, `applyFourthEggOutcome`):
success takes no damage; failure takes 20 damage (floored at 1 HP, so
the tutorial can never kill); a player disconnected when the prompt
ended takes no damage.

## HUD display

`cinematicDisplay` returns three lines: TITLE / ACTION / SECONDS. The
ACTION is the QTE action name; the Java HUD (`cineHud`) maps it to the
player's configured button label via `Controllers.buttons`, so a
remapped controller shows its own button. During PromptPreparation the
seconds show the full window; during AwaitingInput they count down;
during ResultAnimation the third line is the outcome (DODGED! / STRUCK!).

## Camera timelines

`CameraTimeline` is a list of keyframed poses (position, look target,
zoom) with per-key durations. `cameraAt(timeline, tick)` lerps between
keyframes and clamps to the end. The poses are relative to the arena
(the chicken starts at (0,-2), players south). The default pose is the
neutral gameplay view; M5 calibrates it against native.cpp's fixed
oblique camera and wires the timeline into the renderer.

## Known gaps

- Phoenix (M15) and Poltriumph (M16) cinematics are defined but not
  hooked into the Arena transition. The Phoenix QTE gates the existing
  transition-ring mechanic rather than duplicating it; the ring
  exemption (a per-player dodge mask) is M15 work.
- Rescue prompts (M4), cinematic camera rendering (M5/M6), pause-menu
  integration (M11), and the map (M12-14) are not built yet.
- The Java HUD shows the prompt in the opening branch only. Phase
  transition prompts will need the combat HUD branch (M15/M16).
- All JNI/Java is UNVERIFIED on device until Boss builds on the Pixel.
