# G3 — Persistent objective line (Day 3 task 10, Phase 4)

Date: 2026-11-11. Audit gap G3 (HIGH): `explorationGoal()` returned "" once
`openingVictory` was true, so there was no "Next:" line for the entire rest
of the game, and the fourteen-seal campaign goal was never stated anywhere
displayed. The Quest Journal listed titles + status only (`QuestDef` had no
location/hint field), and the map destination was manual only.

## What was built

1. **Objective state machine** (`gameplay/session.h`): `ObjectivePhase`
   (None, Recovery, NextSeal, GoldenRematch, DomainCharge, Convergence,
   SusanoGate, Complete) + `ObjectiveState` {phase, seal, area} +
   `objectiveState()`. `explorationGoal()` is now THE single derivation of
   "what is next": the guide's first line, the pause menu (`placeText`),
   and the map's default destination all read it, so the three surfaces
   cannot disagree. The Recovery (defeat-path) line text is unchanged.
2. **Guide prepend**: `explorationGuideText()` prepends the objective as the
   first line of the in-world guide when exploring and non-empty. Outside
   exploration the guide is exactly `worldText` (the Triangle line), as the
   G1 tests assert.
3. **Quest hints** (`gameplay/quests.h`, `gameplay/pause_menu.h`): `QuestDef`
   gains a display-only `hint` field (24 entries, grounded in
   `story_quests.h` triggers/visit numbers, `hospital.h`, `fortune.h`,
   `winter_romance.h`, `narrative.h`). `validQuestDefs()` requires it.
   The Journal shows the hint below each known quest's title.
4. **Map default destination**: `objectiveArea()` + `mapDestinationEffective()`
   (manual pick wins, objective area is the default). Wired into the
   `mapText` JNI and the 3D gold marker in `drawMap`. New `objectiveArea`
   JNI so Java seeds its D-pad cursor from the objective on map open
   (WORLD MAP button + Map key); the close path still resets to -1.

## Defect-discovery analysis (Boss's standing rule)

### Invariants
- The line always names a real, reachable next step; it never names a
  defeated boss or a locked area.
- The line's area and the map's plotted area always agree (one derivation).
- The campaign order is fixed: seals in registry order, rematch,
  Convergence, Domain charge on the final Golden, secret gate, Susano.
- A manual map destination always overrides the default; clearing it
  restores the default.

### Code paths that can modify the same state
- `bossProgress` is written by `recordRegionalVictory` (sets defeated,
  encountered, bestPhase, victoryCount), `recordOpeningVictory` (victoryCount
  only, NEVER defeated), `recordSusanoVictory`, and the boss-encounter
  flows. The objective keys on `defeated` for the rematch gate, which is
  correct ONLY because the opening victory deliberately does not set it.
  A future change that marks the Golden defeated on the opening win would
  silently skip the rematch phase; the test "fourteen seals open the
  final rematch objective" pins the current meaning.
- `domain` is written by Convergence (`unlockDomain`), the Domain-charge
  spend (`spendDomainCharge`), and `recordDomainOnFinalGolden`. The
  objective keys on `susanoGateOpen` (not merely `domainUnlocked`) for the
  gate phase: there is a real window (Domain unlocked, charge not yet spent
  on the final Golden) where the gate is closed, and the objective must
  point at the charge, never at a closed gate. A `DomainCharge` phase
  exists for exactly this window.
- `map.destination` is written by the `mapDestination` JNI (visited-only
  gate) and cleared by Java on map open/close. The effective destination
  is computed at display time, never stored, so it cannot go stale.

### Cross-system interactions
- Guide (G1 surface), pause menu (`placeText`), map text, 3D map markers,
  and the Java map cursor all consume the objective. One derivation feeds
  all five; a second derivation would drift.
- The map's route text keeps the existing visited-only rule: no route is
  shown to an unvisited objective area (the map never leaks unvisited
  areas). The guide's objective line DOES name an unvisited destination
  (that is its purpose), and the 3D gold marker plots it on a dark box.
  This asymmetry is deliberate and documented in the tests.
- `QuestDef` is static constexpr data; `saveQuests` serializes only the
  `QuestLog` (stages/endings/achievements/choices/marks/chosenAt), so the
  new field changes no save record and no save version. Verified by
  inspection of `saveQuests`/`loadQuests` and by the journal round-trip
  test (identical text after save/load).

### Adversarial tests (all in `tests/world_tests.cpp`, plus updates)
- Every campaign phase in order (fresh, first seal, 13 seals, rematch,
  Convergence, Domain charge, gate open, complete).
- Out-of-order defeats: last seal first leaves the first seal objective;
  all-but-one leaves the one remaining boss.
- Direction from both sides of the map (east from Market, west from Canal,
  east from Common, west from Market) and the in-area "here" form.
- Manual destination override + clear restoring the default.
- Not-exploring: guide carries no objective, pause menu still shows it.
- Save/reload: mid-campaign records round-trip exactly and re-derive the
  identical line and area.
- Map route shown for a visited objective area, hidden for an unvisited one.

### Defects found during development
- Two test-expectation bugs (not code defects): the "here" line reads
  "It is here in Canal District" (the district name carries no article),
  and the DomainCharge line has distinct here/elsewhere forms. Both were
  wrong assertions, fixed in the tests.
- One real finding: a `defeated=true`-only boss record is INVALID per
  `validBossRecord` (a defeat requires encountered + bestPhase >= 1), and
  `openingVictory` with `victories==0` is INVALID per `validProgress`.
  The G1 tests set defeated-only states that can never occur in play.
  The G3 persistence test constructs only real victory states
  (encountered + bestPhase, victories=1). Lesson recorded: adversarial
  tests must use states a real playthrough can produce, or they test a
  fiction and miss the validation layer entirely.

## Design decisions
- **Prepend to the guide, not a separate HUD line.** `explorationGuideText`
  is the G1 single-derivation surface, already visible in-world and
  scrollable; the objective is its most important line, so it goes first.
  A separate HUD line would need a new JNI + Java wiring for the same
  content and a second derivation to keep in sync.
- **Extend `explorationGoal()`, not a second function.** Two "what is next"
  functions would drift; the pause menu already reads this one, so the
  extension gives the pause menu the objective for free.
- **Map route stays visited-only.** Weakening the no-leak rule to route to
  an unvisited objective would be a scope expansion with its own review;
  the guide line already names the destination and the gate.

## Files changed
- `gameplay/session.h`: objective state machine, `explorationGoal()`
  rewrite (Recovery text unchanged), `objectiveArea()`,
  `mapDestinationEffective()`, guide prepend.
- `gameplay/quests.h`: `QuestDef.hint` + 24 hints + `validQuestDefs()`.
- `gameplay/pause_menu.h`: Journal shows the hint.
- `app/src/main/cpp/native.cpp`: `mapText` JNI + `drawMap` gold marker use
  the effective destination; new `objectiveArea` JNI.
- `app/src/main/java/com/ramentime/game/controllers/GameActivity.java`
  (CRLF): native declaration + cursor seeding on map open (button + Map key).
- `tests/chicken_pressure_tests.cpp`: victory now yields the campaign line.
- `tests/world_tests.cpp`: G3 block (phase order, out-of-order, directions,
  override, not-exploring, save/reload, map route).
- `tests/pause_menu_tests.cpp`: hint display + hidden-when-undiscovered +
  journal round-trip.

## Verification
- Targeted suites: world_tests 4,005,380 checks; chicken_pressure 33;
  pause_menu 33; world_map 68; session_integration 262 (all pass).
- Full regression: **170/170, HOST_BENCH_CHECKSUM=3422, EXIT_CODE=0, ALL GREEN**
  (log `~/workspace/ramen-regression-2026-11-11-g3.log`). Checksum unchanged
  from the 3422 baseline: the objective line, hints, and map default are
  display derivations and do not move the profile-bench digest.

## NEEDS ANDROID BUILD + DEVICE CHECK (not host-compiled)
- `native.cpp`: `mapText` JNI effective destination, `drawMap` gold marker,
  new `objectiveArea` JNI.
- `GameActivity.java`: native declaration, cursor seeding on map open.
- On device: open the map post-victory and confirm the gold marker sits on
  the objective area and D-pad cycling starts there; confirm the objective
  line is the first guide line in-world.
