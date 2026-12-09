# Seamless-world merge (onto current main)

Boss directive 2026-11-13 17:18 EST: fix the player tether radius issue
and the S4 camera work, resolve the issues, keep going. Source: the
verified seamless change set in `~/workspace/ramen-time-seamless-workers/`
(4 stream trees + `integrated/`), inventoried in
`~/workspace/ramen-time-seamless-verification-2026-11-13.md` (9 modified
+ 9 new files, zero production defects, 6 test-helper conflicts D1-D4).

Method: hand re-application in stream order S3 (tether) -> S2 (loading)
-> S1 (gates) -> S4 (camera), gating + measuring the checksum after each
step. NOT a three-way merge: main moved in 217 files since the ccac6ecf
baseline (the mechanical 4-to-12 migration), and a tree merge would fight
all of them to deliver 9 files of changes.

STOP RULE: HOST_BENCH_CHECKSUM is 2626 on main. The verification bisect
proves S1+S3 move the bench (S3-only 1387, S1-only 3359, combined 3417
on the old 3422 anchor). The moment any step's gate shows a moved
checksum, the merge STOPS: no integration, no push. The per-step
measurements below + the bisect evidence go to Boss for a re-baseline
decision. Never re-baseline unilaterally.

RESOLVED 2026-11-13 18:12 EST: Boss authorized "Finish all 4 steps,
re-baseline and push." The re-baseline covers the FINAL MEASURED
checksum after all four steps land, recorded below with the per-step
measurements + bisect evidence. The S3-only value 631 is not the
re-baseline value.

## Decision M-TETHER: the tether radius at 12 players

RESOLVED. The radius is count-scaled: `tetherRadiusForCount(n)` returns
6.0 for n <= 4 (the S3 calibration, bit-identical 1-4 behavior) and
8*(n-1)/n for n >= 5 (6.4 at 5, 7.0 at 8, 7.33 at 12).

Derivation. The clamp constrains distance from the presence-weighted
centroid. For a lone runner at x with n-1 grouped at a, the distance is
(n-1)/n * (x-a): the centroid barely moves when one of 12 runs, so a
fixed radius tightens as the party grows. The S3 calibration holds the
lone runner at x = 3.0 for the canonical group-at-(-5) arrangement at
n = 4 (stall 2.5 units short of the gate trigger at 5.5). Holding that
stall point constant at every count requires R(n) = 8*(n-1)/n. The rule
preserves the S3 guard invariant (a lone player cannot reach a gate
while the group is far behind) at every count while giving a 12-player
lone explorer the same roaming range a 4-player one has.

AMENDED 2026-12-07 (guard fix). Boss decision: fix the guard to work at
8.0. The position guard above is gone, but the guard intent is restored
in `DistrictWorld::travel()`, which refuses a crossing from a player
the tether is holding at the radius circle (`tetherHeld`, recorded by
`step()` from the participation anchor and recomputed every tick, so
the hold clears the moment the party regroups). A lone player can
reach the disc and stand inside it, but cannot cross alone on Confirm;
a lone driver with idle slots present is never held, and a grouped
party at the gate is never held, so the traversability and
seamless-gate crossings are unaffected. The tether suite pins the
refusal at 4 and 12 players, including a second Confirm from a
standstill on the circle.

AMENDED 2026-12-06/07. Commit 4607abd2 ("Add open-world gate encounters
and local voice selection") widened the radius to 8.0 for n <= 4 and
10*(n-1)/n for n >= 5 (8.0 at 5, 8.33 at 6, 8.75 at 8, 9.17 at 12).
Boss decision 2026-12-07: update the tests to 8.0 rather than revert
the radius. The S3 guard invariant above NO LONGER HOLDS at this
radius: the lone-runner stall for the canonical group-at-(-5)
arrangement is now x = 5.67 at n <= 4 and x = 5.0 at n >= 5, and both
points sit INSIDE the east gate trigger disc (edge x = 4.55, gate at
x = 6 with trigger radius 1.45), so a lone player who reached the disc
and pressed Confirm crossed alone until the 2026-12-07 guard fix
above. The tether still clamps (the runner
stops at the stall point instead of walking to the wall at 7.0), and
for a pair the lone runner still stalls at the wall (the widest a
two-player spread can reach is 7.0, inside the 8.0 radius). A fixed
8.0 would stall the 12-player lone runner at 3.73. The original S3
derivation and sim table below are kept as the history of the 6.0
rule; the tether suite pins the 8.0 behavior.

Sim evidence (probe `/tmp/tether_radius_probe.cpp`, production tether
functions, move+clamp loops replicating `DistrictWorld::step` order,
0.04/tick walking; log `~/workspace/tether-radius-sims-2026-11-13.log`,
28 checks PASS):

| n | R | lone-runner stall (group at -5) | fixed-6.0 stall (closed form) |
|---|---|---|---|
| 1 | 6.00 | 7.00 (wall; never clamped) | 7.00 |
| 2 | 6.00 | 7.00 (inherited pair behavior, see below) | 7.00 |
| 3 | 6.00 | 4.02 | 4.00 |
| 4 | 6.00 | 3.01 | 3.00 |
| 6 | 6.67 | 3.01 | 2.20 |
| 8 | 7.00 | 3.01 | 1.86 |
| 12 | 7.33 | 3.00 | 1.55 |

- Guard: a player standing AT the gate (5.5) with the group at -5 is
  pulled to 3.2-4.5 by one clamp tick at n = 3/4/8/12, well short of
  the trigger.
- Splits: an 8/4 split reaches its +5 target under the decided rule
  (fixed 6.0 stalls the 4 at 4.0); a 10/2 split reaches 3.81 (fixed
  6.0: 2.21), still short of the gate.
- Grouped walk: all 12 walking east together, 0 clamps over 300 ticks.
- Random walk (bench-like inputs, 100k ticks, n = 12): decided rule 0
  clamps, max spread 8.37; fixed 6.0: 18 clamps, max spread 8.06. The
  random-walk difference is small; the decisive evidence is the stall
  and split sims, which model deliberate spread. The comparison harness
  was validated bit-identical to the production clamp at n = 4, where
  both rules agree.
- Pair case (n = 2, INHERITED, unchanged): the centroid of a pair is
  the midpoint, so a lone runner stalls at the wall (7.0) and CAN cross
  with the partner at -5. S3's calibration never covered pairs; the
  merge preserves 1-4 behavior bit-identically and does not retune it.
  Flagged for Boss awareness, not silently changed.
- Count-change continuity: the radius depends only on the present
  count, and the clamp is mover-only and continuous, so a join or
  disconnect moves the radius smoothly (6.0 at 4 -> 6.4 at 5) and never
  snaps a position. Pinned by test (add/remove 8 players at a stall
  point: zero movement).

Templates: `tetherCentroid`, `tetherDistance`, `clampToTether` are
generalized to `std::array<Walker,N>` (N deduced). Production walkers
are 12-wide; the template keeps 4-wide callers working.

## Decision M-S4: the exploration camera composes with Phase F accommodation

RESOLVED (design; implementation lands in the S4 step, after any
re-baseline decision). S4's `followExploration` is composed with the
Phase F accommodated base instead of overwriting it, and the
reduced-motion pin WINS over S4's ignore-reduced-motion stance.

Composition (exact):
- `ExplorationCamera::update` grows its centroid loop from 4 to 12
  (presence is a 12-bit mask; same presence-weighted centroid
  `refresh()` uses).
- `ExplorationCamera::frame(const CameraFrame& base)` starts from the
  passed base (the accommodated `gameplayBase`) instead of the raw
  gameplay frame: pan comes from the world focus (clamped to the
  exploration pan bounds), tilt/offset/zoom come from the base. When
  accommodation is off (aspect 0, the default), the base IS the
  gameplay frame, so behavior equals the S4 original exactly. When
  accommodation is on, the zoom-out for a spread 12-player party is
  preserved instead of snapping back to 1.
- `CinematicCamera::followExploration` keeps its deferral (return blend
  or shake owns the frame) and sets `current =
  exploration.frame(gameplayBase)`.
- Session call site (after `holdCloseUp`, same conditions as S4 plus
  one): `if(world.exploring && !cinematicActive() &&
  arena.boss.state!=Transition && !reducedMotion)
  camera.followExploration(world,presence);`

Why reduced motion wins: the reduced-motion pin is an accessibility
contract (Phase F: "Reduced motion ignores it [the base] and pins the
raw gameplay frame"; `CinematicCamera::update` pins
`gameplayCameraFrame()` and clears shake). S4's rationale (smooth
tracking of the player's own movement, no zoom/shake/cinematic pan)
does not override it: the follow DOES move the camera (pan across
boundaries), which is exactly what the pin exists to prevent. With
reduced motion on, exploring players keep the fixed frame (pre-S4
behavior): no regression, just no follow. The S4 stance is recorded
here as considered and overridden by the established contract + the
Boss directive to resolve the issue, not silently kept.

Preserved S4 properties (pinned by the adapted `seamless_camera`
suite at 12): no-snap continuity (1.5-unit world-focus steps across
crossings), re-anchor on scene changes, save/Continue round-trip
(the exploration state is transient, never serialized; it re-anchors
after load), opening/counter keeping the fixed frame.

Resume checklist for the S4 step: (1) verify the `#include "world.h"`
in `camera.h` introduces no include cycle on main (`world.h` does not
include `camera.h`; the transitive weight through `gfx.h`/`vk_game.h`
needs a PC/device compile check, owed: NDK syntax compile of a TU
including `gfx.h`); (2) adapt `seamless_camera_tests.cpp` to 12 +
RTWORLD 7 pins + the reduced-motion gate pin + the accommodated-base
zoom pin; (3) carry over `run-seamless-camera.cmd` + ps1 registration.

## Interaction adaptations (merge requirements)

- Walk-across `travel()` keeps checking `gateBlockMask` (the block
  lives in `travel()` itself; `Session::refreshGateGuards()` runs at
  step head). A guarded gate simply never auto-travels.
- `gatePrompt()` text is adapted for walk-across: "Press Confirm to
  travel to X." is stale when no press exists. The guard variant
  ("Defeat the <guard> to travel to X.") is already press-free and
  stays. The G7 comment (replace() renders the Confirm binding) and
  the G11 comment (first prompt is the one the press will do) are
  updated with the new text, and the tests pinning the prompt are
  updated. (S1 step.)
- Adjacent-area neighbor draws use the uncached `drawModel`/`box()`
  path (S2's own design); no render-cache kind contact (actors 5..16,
  eggs 17 unaffected); no new stream kind. (S2 step.)
- Technocopia interior entry/exit/elevator stay interaction-based
  (untouched by all streams; verified in the change set).
- Tether suspension at counter/boss/opening preserved: `step()`
  returns early while `!exploring`; fights run in `Arena::step()`.
- No save-format changes: no save/load function is touched by any
  stream; the tether and the exploration camera hold no serialized
  state. Two test pins move RTWORLD 6 -> 7 (test-only, S1/S4 steps).

## D1-D4 test-helper fixes (ownership)

- D1 (exact-center helpers): fixed in the S1 step (return on area
  change / gate-zone entry). Suites: `world`, `street_connectivity`,
  `seamless_loading`.
- D2 (solo-steering vs tether): fixed in the S3 step for the existing
  suites (steer all present walkers) and in the S1 step for
  `seamless_gate` (steer all + return on area change).
- D3 (settle positions inside gate triggers): fixed in the S3 step by
  writing the adapted `tether` suite with probe-3's diagonal
  gate-free arrangement from the start.
- D4 (press-sequenced `travelHop`): fixed in the S1 step (rewrite for
  auto-travel; assert the travel the wait loop performed).
- D5 (latent): the S1 step greps for `gateCooldown=0` + stepping
  patterns in tests.

## Per-step measurements

| Step | Suites | Checksum | Result |
|---|---|---|---|
| Baseline (main 8268b2ab) | 186 | 2626 | (parent-verified) |
| S3 (tether) | 187 | 631 | STOP: checksum moved 2626 -> 631. Gate 187/187, 0 Terminated (log: ~/workspace/seamless-s3-worktree-gate2.log). Two D5-latent test patterns fixed test-side (see S3 step record). No integration, no push. Re-baseline decision owed from Boss. |
| S2 (loading) | 188 | 631 | Gate 188/188, 0 Terminated (log: ~/workspace/seamless-s2-worktree-gate.log). Checksum UNCHANGED from S3-only 631: LOD/refresh changes do not move walker trajectories, matching the verification bisect (S2 contributes zero). Zero production defects. |
| S1 (gates) | 189 | 2629 | Gate 189/189, 0 Terminated (log: ~/workspace/seamless-s1-worktree-gate2.log; first gate 188/189, tether slide block). Checksum moved 631 -> 2629: the S1+S3 interaction, matching the verification bisect pattern (combined value not derivable from the parts). Zero production defects; all failures were test-side helper conflicts (see S1 step record). |
| S4 (camera) | 190 | 2629 | Gate 190/190, 0 Terminated (log: ~/workspace/seamless-s4-worktree-gate2.log; first gate 189/190, camera_accommodation no-aspect pin). Checksum UNCHANGED from S1: camera-only, no trajectory effect. Zero production defects. FINAL re-baseline value: 2629 (Boss-authorized 2026-11-13 18:12 EST). |

## S3 step record (2026-11-13, worktree only, STOPPED at the checksum move)

Changed files (11; verified by diff against the main clone): NEW
`gameplay/tether.h`, `tests/tether_tests.cpp`, `tests/run-tether.cmd`,
`docs/seamless-merge.md`; MODIFIED `gameplay/world.h` (one clamp call
site + include), `tests/world_tests.cpp`,
`tests/street_connectivity_tests.cpp`,
`tests/session_integration_tests.cpp`, `CMakeLists.txt`,
`tools/verify-gameplay.ps1`, `tools/build-and-test.sh`. The only
production behavior change is the clamp call in `DistrictWorld::step`;
the checksum move is attributable to it alone.

First full gate (log: ~/workspace/seamless-s3-worktree-gate.log):
186/187, `session_integration` failed, 0 Terminated. Two D5-latent
test patterns, both fixed test-side, zero production defects:

1. Union Station block: walker 0 parked at (5,-2) while walkers 1-3
   sat at the lobby formation (x=-5); centroid (-2.5,-0.35), walker 0
   7.68 from it, clamped to x~3 over 250 idle ticks, out of the
   station trigger. Fix: park all 4 present walkers at the spot.
2. Four-gates banner block: walkers at the Market west (-6.5,0) and
   east (6.5,0) gates, 13 apart; centroid (0.6,0.75), walker 0 7.14
   from it, clamped to (-5.37,0.12), 1.14 from the west gate, outside
   the radius-1 trigger, so the press did not travel. Fix: moved the
   block to Kelley Square (west + north gates 7.53 apart, both stands
   inside the tether; Chashu Emperor defeated first, it guards the
   west gate). Same intent: the banner names the travelled gate only.

Second full gate (incremental, log:
~/workspace/seamless-s3-worktree-gate2.log): 187/187, 0 Terminated,
GATE_EXIT=0, HOST_BENCH_CHECKSUM=631.

Bisect context: the verification report measured S3-only 1387 on the
old 3422 anchor; the same clamp mechanism moves the 2626 anchor to
631. The bench workload (presence 15, 4 walkers, LCG seed 531, 100k
ticks) is unchanged; the clamp changes walker trajectories, so the
digest changes. S1+S3 interaction (combined value not derivable from
the parts) still applies: the S1 step's measurement cannot be
predicted from S3's alone, and the final re-baseline value must be
measured after all four steps land, not taken from 631.

Resume: after Boss's re-baseline decision, continue in this worktree
in order S2 -> S1 -> S4 per the resume notes in the task record, gate
+ checksum measurement per step, then integration only if Boss
re-baselines to the final measured value. (Decision received 18:12
EST; resume in progress.)

## S2 step record (2026-11-13, worktree only)

Changed files (8 beyond S3; verified by diff against the main clone):
NEW `tests/seamless_loading_tests.cpp`, `tests/run-seamless-loading.cmd`;
MODIFIED `gameplay/world.h` (`areaNeighborOffset` + rewritten
`refresh()`), `app/src/main/cpp/native.cpp` (`drawAreaSceneAt` +
adjacent-area block + current-area scoping of the details/Low loops),
`tests/world_tests.cpp` (`cache()` helper updated to the new LOD
contract), `CMakeLists.txt`, `tools/verify-gameplay.ps1`,
`tools/build-and-test.sh` (gate count 187 -> 188).

Adaptations to current main: the suite drives all 12 walkers
(presence 4095, presence-weighted centroid in the independent
recomputation); the walk helper steers all present walkers and
returns on area change OR exact-center arrival, so it passes both
before and after the S1 step lands (the S2 shipped-suite helper
conflict fixed from the start, test-side). The neighbour draws use
the uncached builder path; slot 0 of the Phase I render cache stays
current-area only, no kind contact.

First full gate (log: ~/workspace/seamless-s2-worktree-gate.log):
188/188, 0 Terminated, GATE_EXIT=0, HOST_BENCH_CHECKSUM=631,
unchanged from S3-only. Targeted pre-check: the new suite passed
standalone (107 checks, matching the S2 worker's count) and
`world_tests` passed (4,006,113 checks). Zero production defects;
no other suite needed a change: the grep for old-LOD pins outside
`world_tests.cpp` came back empty.

## S1 step record (2026-11-13, worktree only)

Changed files in the S1 step (14): NEW
`tests/seamless_gate_tests.cpp`, `tests/run-seamless-gate.cmd`;
MODIFIED `gameplay/world.h` (walk-across `step()`, gate prompt
wording, guide footer, C9-1 comment), `gameplay/session.h` (G11
comment), `tests/world_tests.cpp` (walk helper + nearGate pin +
held-button block + prompt pins), `tests/street_connectivity_tests.cpp`
(walk helpers + held-button block), `tests/quality_fortress/qf_map_navigation_tests.cpp`
(`travelHop`, D4), `tests/tether_tests.cpp` (S1 conversions),
`tests/session_integration_tests.cpp` (prompt pin), `CMakeLists.txt`,
`tools/verify-gameplay.ps1`, `tools/build-and-test.sh` (gate count
188 -> 189), `docs/automation/muse-week/STATUS.md` (G6 line),
`docs/seamless-merge.md` (this record).

Production changes, all in `gameplay/world.h`: `step()` drops the
interact/fire edge from the travel check (walking into a street gate
travels; `confirmHeld` tracking is preserved for Session-level press
handling); `gatePrompt` returns "Cross to travel to <destination>."
instead of "Press Confirm to travel to <destination>." (the guard
variant "Defeat the <guard> to travel to <destination>." is unchanged;
the G7 binding-render rationale no longer applies to gates, and
GameActivity's replace() leaves a prompt with no "Press Confirm"
untouched, so no Java change is needed); the guide footer now says
"Walk into a gate to move the whole party." and the Detail line reads
"two detail slots follow the two closest chunks; adjacent areas stay
loaded" (the old "high1/mid1/low1/unloaded5; no other area geometry
resident" line went stale under S2). `travel()` is unchanged: the
gateBlockMask guard check still blocks guarded gates. Technocopia
entry/exit/elevator stay interaction-based.

The gate suite is adapted to current main: 12-wide inputs, presence
15 for the original blocks, walk helpers steer every present walker
(D2 fixed from the start), the arrival check covers the 12-wide
formation `travel()` writes, the RTWORLD pin is 7, and a 12-player
grouped-crossing block is added. Two shipped-suite defects were found
and fixed test-side, zero production defects:

1. The S1 worker's `visits[2]==2` pin miscounts: Kelley Square is
   visited three times in the chain block (pass-through, Southbridge
   return, Common return). The miscount was masked in the integrated
   tree by the D2 helper timeout and fails in the stream1 tree too
   (both reproduced standalone). Main's own street_connectivity
   suite already pins 3. Fixed to 3 with a counting comment.
2. The M2 block's premise is superseded on current main: the
   boss-gate-guard feature (Boss directive 2026-11-11, pushed
   57d64cb2) makes the Rail Conductor GUARD Portland Street's east
   gate, so a press at the platform edge challenges the Conductor
   and travel stays blocked until it is beaten ("the M2 gate rule
   is superseded for boss branches", session.h). The block now pins
   the guard behavior (challenge + no travel while alive, walk-across
   travel once beaten), and the Union Station sub-block defeats the
   Conductor in setup so its examine-guard assertion keeps its
   meaning. The Totality wall and Silas sub-blocks are unguarded and
   pass unchanged.

D1/D4 helper conflicts fixed test-side: `walkToGate` (world_tests),
`walkEast`/`walkToCrossGate` (street_connectivity), and `travelHop`
(QF) return on area change; the held-button blocks in world_tests and
street_connectivity now pin cooldown-blocked standing + expiry travel
instead of press-edge semantics; the tether suite's slide block is
shifted to a (0,1) centroid, its two grouped-crossing blocks use the
auto-travel settle form, the 12-player split formation is shifted to
z=2.5, and the solo block parks clear of the gate. The
winter/brine/geno `gateCooldown=0` + idle-step patterns pass
unchanged: the idle step travels.

First full gate (log: ~/workspace/seamless-s1-worktree-gate.log):
188/189, `tether` failed on the slide block, 0 Terminated. Second
full gate (log: ~/workspace/seamless-s1-worktree-gate2.log): 189/189,
0 Terminated, GATE_EXIT=0, HOST_BENCH_CHECKSUM=2629.

Checksum: 631 -> 2629. The bench workload is unchanged; S1 auto-travel
plus the S3 clamp move walker trajectories across areas, so the digest
moves. The value 2629 is close to the old 2626 anchor by digest
coincidence only; it is the measured S1+S2+S3 value, not a return to
the old behavior. S4 (camera-only) is not expected to move it; the S4
gate measurement decides the final re-baseline value.

## S4 step record (2026-11-13, worktree only)

Production (the DECIDED M-S4 design, docs/seamless-merge.md M-S4
section): `gameplay/camera.h` gains `#include "world.h"` (with a
no-cycle comment; the world.h include chain never reaches camera.h,
verified by reading it, and the host compile is clean), the
`ExplorationCamera` struct (12-wide presence-weighted centroid loop,
`frame(const CameraFrame& base)` starting from the passed
accommodated gameplayBase, pan from the world focus clamped to the
exploration bounds), and `CinematicCamera::followExploration`
(deferral on returnTicks/shakeTicks kept; `current =
exploration.frame(gameplayBase)`). `gameplay/session.h` gains the
call site after `holdCloseUp`, gated on exploring, no cinematic,
not a boss Transition, and `!reducedMotion` (reduced motion WINS).

Suite `tests/seamless_camera_tests.cpp` (347 checks): 12-wide
inputs, presence 4095, travel-spread gathers, `frame(base)` calls,
RTWORLD 7, plus 12-player no-snap/re-anchor/round-trip blocks, the
M-S4 composition pin (pan from the focus, zoom/tilt/offset from the
base), and the reduced-motion gate pin (frame pinned while exploring
and after crossing). Registered in CMake, verify-gameplay.ps1,
`tests/run-seamless-camera.cmd`, and the build-and-test.sh count
(190).

First full gate (log: ~/workspace/seamless-s4-worktree-gate.log):
189/190, `camera_accommodation` failed on its no-aspect pin, 0
Terminated. The pin asserted the pre-S4 behavior ("with no aspect
set, stepping never moves the camera"), which S4 legitimately
replaces: the follow pans to the centroid while accommodation
leaves the base alone. Fixed TEST-SIDE: the block now pins the
follow pan plus the gameplay projection with no aspect, and the
M-S4 composition (pan from the live centroid, tilt/offset/zoom
from the accommodated base) with an aspect set. Zero production
defects. Second full gate (log:
~/workspace/seamless-s4-worktree-gate2.log): 190/190, 0
Terminated, GATE_EXIT=0, HOST_BENCH_CHECKSUM=2629.

Checksum: 2629 UNCHANGED from S1. Camera-only: no trajectory
effect, as predicted. FINAL RE-BASELINE VALUE: 2629. Per-step:
2626 (baseline) -> 631 (S3) -> 631 (S2) -> 2629 (S1) -> 2629
(S4). The re-baseline to 2629 was Boss-authorized 2026-11-13
18:12 EST ("Finish all 4 steps, re-baseline and push"); the
2626 expectation is updated to 2629 wherever it is recorded as
the live gate anchor (build-and-test.sh comments carry no
checksum; DECISIONS.md, STATUS.md, PERFORMANCE.md, HANDOFF.md,
BLOCKERS.md, and docs/agents/ updated). profile_bench.cpp is
untouched: it prints, never asserts.

## What remains unverified

- `native.cpp` adjacent-area drawing (S2): never host-compiled
  anywhere; IMPLEMENTED_UNVERIFIED in both trees.
- MSVC gate + the 4 new `.cmd` runners: never run (no Windows
  toolchain on the VM; PC channel down; Grok gone). The merge owns a
  PC compile + checks run when the channel recovers.
- Device behavior: camera follow, neighbor drawing, auto-travel feel
  all need a Pixel pass after a merge.
- The 25-NPC merge interaction (mesh cache / instancing / LOD vs the
  S2 neighbor block): not assessed; belongs to merge planning.
- The S4 design is implemented and gated (190/190). The camera.h ->
  world.h include compiled clean on the host in both orders, but an
  NDK `-fsyntax-only` TU including gfx.h (mirroring native.cpp's
  include order: gl_stats.h, stream.h, gfx.h) is still owed on the
  PC; gfx.h is intentionally non-self-contained.
