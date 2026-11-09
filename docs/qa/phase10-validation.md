# Phase 10 validation (MAKE WORCESTER PLAYABLE)

Validation of the Phases 1-9 cooking, story, competition, festival, and
late-night work against the directive's criteria (Parts XXIV-XXVIII).
Host-validated where possible; device behavior (Android display, human
enjoyment) is Boss's Pixel verification and is marked IMPLEMENTED_UNVERIFIED.

## Controller input (Part XXIV)

All normal gameplay activities are completable with a DualSense. No mouse
and no touchscreen are required. Every modal is driven by confirm
(interact/fire), nav (left stick up/down), and dodge/cancel (Circle/B):

- Cooking: confirm advances, dodge abandons the bowl (no penalty),
  left/right picks texture/oil, up/down picks the ingredient. The head
  cook drives selection; everyone present holds Confirm to heat.
- Debate: confirm argues, nav picks a position/support. Now also offers
  Not now (see Finding 1).
- Restaurant, competition, festival, late-night: confirm picks, nav
  moves, each offers Not now / Leave / Cook another entry as appropriate.
- Counter: the Festival action is the 15th action; the cursor wraps.

Finding 1 (FIXED): the debate was the only modal without a clean exit.
The collapse was the deferral, and it required a deliberate wrong answer.
Phase 10 adds Not now as a fourth Position option. It closes the modal,
marks the visit (closedAt), records no position, and grants nothing; the
debate reopens next visit. The Support stage keeps three evidence options.
Locked in by debate_tests (101 checks, +25: modal unit + integration E).

## Android display behavior (Part XXIV)

The Pixel is the authoritative device. The new modals render through the
existing JNI text paths (counter text for the festival, story text for the
debate/restaurant/competition/late-night, cooking text for the cooking
modal), so they inherit the display scaling (uiScale) and the HUD
refresh. No new JNI function and no new HUD branch was added for the
festival or the late-night modal. Device verification of the rendered text
on the Pixel is owed (IMPLEMENTED_UNVERIFIED).

## Readability (Parts XXIV-XXV)

- Cooking: each stage names itself (STAGE n OF 5), the ingredient, the
  parameters, and the controls. The Heat stage shows a text bar plus the
  temperature, the band, doneness, and scorch as numbers (not color-only).
  The Done screen shows the grade and all five scores as numbers.
- Competition: the Cook stage names the judges and what each values; the
  Judged stage shows each judge's score, the overall, and the card word.
- Festival: the Competition stage names the same judges; the result shows
  each score and the reward ingredient by name.
- Late-night: the Rumor, Shop, and Branch stages each name the choice and
  the consequence. The not-here line names the hour to come back (2:13 AM).
- No modal depends on color discrimination, precise audio cues, or
  frame-perfect inputs. Reduced-motion is honored by the HUD damage path
  (PR #2 follow-up); the modals are text and have no motion to reduce.

## Performance (Part XXVI)

- No per-frame dynamic allocation in any modal's step(): the step
  functions update only ints, bools, and small fixed arrays. The text()
  functions build strings, but only when the HUD renders, which is the
  existing HUD pattern (the counter and story text already build strings
  per refresh).
- No heavy simulation, no unbounded steam, no new JNI calls per frame.
  The judging is three weighted averages computed once per bowl; the
  late-night clock gate is a range check.
- profile_bench checksum is 2576, unchanged from Phases 4-9.

## Save persistence (Part XXVII)

- The new persistent data round-trips: RTQUEST marks[13] (2:13 AM chain),
  marks[15] (restaurant chain), and marks[23] (competition chain) are
  written and read by the generic marks loop and now have a round-trip
  test (story_tests, RTQUEST v2 roundtrip). The ingredient 28
  (emperor_chashu) ownership bit lives in the loadout save (a 32-bit
  mask; 29 bits fit) and is covered by the grantAllItems test.
- Interrupted cooking is a safe restart: the cooking modal state (open,
  stage, cursors, temperature) is never persisted. RTCOOK stores only
  firstBowlDone, the first-cooked mask, bowlsCooked, and bestScore.
  Closing the modal mid-bowl (dodge) abandons the bowl with no penalty
  and no save change.
- No new save record was added in Phases 8-9. The festival modal is
  transient; the late-night and competition chains live in RTQUEST marks.

## Cooperative play (Part XXVIII)

- Independent inputs: every modal's step() ORs confirm/nav across all
  present+connected players, so any player can drive a modal. The
  cooking modal restricts selection/confirm to the head cook (Phase 2),
  while heating is shared by everyone present.
- Shared ownership: the head cook is the opener (or the lowest present
  slot); if the head cook disconnects or leaves, the handoff picks the
  next present+connected player (headActive checks presence AND
  connected) and announces it (notice 3).
- Controller disconnection: a disconnected player is ignored by every
  modal (the step() checks connected). The modal keeps working with the
  remaining players.
- Simultaneous interactions: only the head cook's confirm edge advances
  cooking, so two players confirming at once cannot double-complete a
  bowl. The story and festival rewards are idempotent (storyChoose guards
  the soy sauces; grantIngredient only sets the owned bit).
- No softlocks: every modal has a close path (dodge for cooking, Not now
  / Leave / Cook another entry for the others, collapse or Not now for
  the debate, the not-here confirm for the late-night shop). The winter
  soak (a 20,000-tick random walk) caught the late-night not-here trap in
  Phase 9; the fix is locked in by late_night_tests.

## Human enjoyment

Not host-verifiable. Boss's Pixel playthrough is the verdict: cook a
bowl, argue the debate, save the restaurant, win the Last Bowl, visit the
festival, and reach the shop at 2:13 AM. IMPLEMENTED_UNVERIFIED.
