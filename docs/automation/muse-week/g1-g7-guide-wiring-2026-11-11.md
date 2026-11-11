# Day 3 task 10, Phase 2: G1+G7 — exploration guide wired into the HUD, button names fixed

Date: 2026-11-11. Tree: main clone ~/workspace/ramen-time, HEAD e0b33870 (review fixes).
No push. Java/C++ JNI changes are NOT host-compiled: NEEDS ANDROID BUILD + DEVICE CHECK.

## What was wrong

- G1 (CRITICAL): `ramen::worldText()` (gameplay/world.h:714) had no production
  caller. The `worldText` JNI returned only transient text (Geno lesson, NPC
  chat, winter modal, ambientText while its 240-tick timer runs), else `""`,
  and `showHud()` hides the panel when in-world text is empty. During normal
  exploration the player saw no guidance at all.
- G7 (MEDIUM): worldText named "Square to ..." for every interaction, but the
  game wants Confirm (Cross, BUTTON_A); Square is Collect.

## Defect-discovery analysis (Boss's standing rule)

Invariants affected:
- The guide is display-only, but it must be a pure function of live state:
  same state => same text; a state transition must flip exactly the lines
  that depend on it and no others. A stale or wrong line misleads the player
  into pressing the wrong button at a spot that no longer offers that action.
- Button naming must match the input routing: interact actions say Confirm;
  the counter-return line says Square because that action IS Collect
  (session.h:1994 routes counter return on `in[i].collect`).

Every code path that can modify the same state (the guide's inputs):
- Boss defeat: `Session::bossProgress.bosses[].defeated` (17 flags feed the
  guide) — set only by fight resolution / RTBOSS restore.
- Eggs: `Session::easterEggs.found[8]` — set only by plaque reads.
- Doors: `missRamen.sequenceComplete`, `bettysExterior.sequenceComplete` —
  set only by their exterior sequences.
- Endgame: `bossProgress` (seals, Golden), `domain` (unlock/activation/spent
  day), `convergence.complete`, `bossProgress.susanoDefeated` — campaign
  predicates `goldenRematchAvailable` / `convergenceAvailable` /
  `susanoGateOpen` (campaign.h) are pure functions of those two records.
- Walker: `brothWalkers.stage` — `active()` is stage != Inactive/Despawn.
- Area/gate: `world.area`, `world.walkers[]` via `nearGate()`.

Cross-system interactions:
- The guide text is consumed by GameActivity's in-world HUD branch, which
  applies `.replace("Press Confirm", "Press " + buttonLabel(Confirm))` —
  so the guide must emit the literal "Press Confirm" for remappable bindings
  to render. The not-exploring first line and the footer ("Cross/R1",
  "Dodge/Circle") were left alone: the first is unreachable via the JNI
  (inWorld <=> world.exploring, native.cpp snapshot[45]==3), the footer
  names the correct buttons already.
- Transient text takes precedence in the JNI (Geno lesson, chat, winter,
  ambientText); the guide is the fallback only. No transient path changed.
- `showHud()` already shows the panel whenever in-world text is non-empty
  (GameActivity.java:575), so no Java change was needed for visibility.

Architectural cause, not a symptom patch: instead of wiring 27 parameters
through the JNI by hand (a second derivation that could drift from the
tests), the single derivation lives in `Session::explorationGuideText()`
(session.h, after `explorationGoal()`). The JNI calls it; the host tests
call it. One code path, one truth.

Adversarial tests added (tests/world_tests.cpp, +42 requires, all pass):
area change Market<->Canal (guide follows, Market-only lines drop and
return); boss defeat flips only that boss's line (Warden, then Titan, then
none left); egg pickup flips only that plaque (smiley, then valentine, then
canal marker); endgame in order (14 seals => rematch line, Golden defeated
=> rematch-again line, Convergence offered => completed => gate open =>
Susano fallen, each replacing the last); doors flip only on their own
sequence (Miss Ramen, then Betty's); walker arrival/departure flips the
Norwich offer; gate proximity flips the per-player AT GATE line.

## Files changed

- gameplay/world.h — G7: 44 action prompts "Square to ..." =>
  "Press Confirm to ..."; Technocopia "Square at the building" =>
  "Press Confirm at the building". KEPT deliberately: "Square / RAMEN
  COUNTER" (Collect is the correct action there) and "Kelley Square to
  the south / to the Common" (place name, not a button).
- gameplay/session.h — new `Session::explorationGuideText(presence)`,
  the single derivation of worldText parameters from live session state.
- app/src/main/cpp/native.cpp — worldText JNI: `else
  text=session.explorationGuideText(presence)` as the final fallback,
  after all transient text. NEEDS ANDROID BUILD + DEVICE CHECK.
- tests/*.cpp — 21 worldText-quote assertions updated to "Press Confirm
  to ...". NOT touched: session_integration_tests.cpp:91,436 and
  miss_ramen_exterior_tests.cpp:56 — negative assertions probing
  non-worldText text (Miss Ramen exterior/interior) that still says
  "Square"; those systems are out of this task's scope.
- tests/world_tests.cpp — +42 requires: guide-transition block above.

## Deliberately NOT changed (out of scope, for follow-up)

- GameActivity.java: no change needed. Panel visibility already keys on
  non-empty in-world text (line 575); the "Press Confirm" replace (line
  1030) already renders the player's Confirm binding.
- Other systems' "Square" wording (session.h ambientText, conversations.h,
  historical_easter_eggs.h, historical_landmarks.h, susano_choice.h):
  still name Square for interact actions. A G7-extension pass could
  rename those the same way; not done here.
- No gameplay behavior change, no save-format change, no canon change.

## Verification

- world_tests targeted run: PASS (4,005,341 checks; +42 vs the 4,005,299
  baseline = exactly the new block).
- Full regression: see below.

## Full regression result

- First full run: 167/170. Three failures, all mine: mid-string worldText
  quotes (". Square to challenge it.") in kettle_world_tests,
  census_glassbeak_world_tests, and golden_rematch_tests. My first
  test-side pass only replaced quote-prefixed `"Square to ` literals and
  missed the 7 mid-string occurrences. Root cause identified, fixed with
  the `. Square to ` => `. Press Confirm to ` pattern in those three
  files; the three suites then passed standalone (39, 65, 112 checks).
- Retry full run: **100% tests passed, 0 failed out of 170**,
  **HOST_BENCH_CHECKSUM=3422** (unchanged), GATE_EXIT=0.
  Log: ~/workspace/ramen-regression-2026-11-11-g1g7.log.

## Rule step not completed in-tree: independent challenge (step 6)

Grok has not challenged this change. The parent should route it via the
shared home-PC folder (handoffs/muse-to-grok.md) as a review task; Grok's
own RT-004b finding M1 (Square vs Confirm labels) overlaps this fix and
its verification against e0b33870 is RT-007. Do not treat the host gate
as proof the whole game is correct: native.cpp and GameActivity.java
changes are uncompiled here and need an Android build + device check.
