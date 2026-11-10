# Visual re-haul QA round 3 prep: checkpoint-3 landings, updated matrix, device checklist, open decisions
Coordinator note (2026-11-10): since this prep doc was written, the d06 re-run is DONE: area_dialogue_more passes with 2255 checks in the checkpoint-3 targeted regression (13/13 green, 2026-11-10 ~13:15 EST), so the d06 row's IMPLEMENTED_UNVERIFIED / re-run-pending status is stale. The checkpoint-3 targeted regression is likewise done, not still running.

Status: DOCS ONLY. Written 2026-11-10 by worker g06 (visual QA round 3 prep, backfill).
No code was written, built, or changed in this copy. No push, no commit.
Base: main HEAD 10db7c0f. Target device: Pixel 10 Pro XL.

## Honesty banner: read this first

Round 1 (worker w23, `docs/qa/visual-rehaul-qa.md`) described "After" entries
as contract-specified planned work, because no re-haul code existed in the
w23 copy. Round 2 (worker b07, `docs/qa/visual-rehaul-qa-round2.md`, 1011
lines, 41 items) recorded re-haul code landed as header plus test files
inside individual worker copies, with host tests passed there and wiring
snippets still unapplied. Round 3 prep is different in one respect only:
integration has now happened on the coordinator side. Checkpoints 1 and 2
landed code into one integrated tree with wiring applied and targeted ctest
runs green; checkpoint 3 landed the remaining five cross-cutting kits plus
area dialogue part 2, with its targeted regression still running at the
time this document was written. Nothing has been built for Android, nothing
has been on a device, and no Android build exists: the checkpoint-2 Android
build attempt was blocked on tunnel approval (see below). Every "landed"
entry below means: the file exists in the integrated tree per the
coordinator log, its host test passed in a worker copy or in a cited
integrated-tree ctest run, and the wiring is applied where the log says so.
Host test passes are NOT device verification. No item in this document is
marked device-verified, because no device result exists. Any sentence that
says a scene "reads as" something from the fixed oblique camera is a
structural claim from a header (part counts, colours, clearance asserts),
not an eyeball check of a rendered frame.

## Method and sources

Read, read-only:

- Round-1 QA doc: `~/workspace/ramen-time-workers/w23/docs/qa/visual-rehaul-qa.md`
  (744 lines).
- Round-2 QA doc: `~/workspace/ramen-time-workers/b07/docs/qa/visual-rehaul-qa-round2.md`
  (1011 lines, 41 items: HOST-VERIFIED 20, IMPLEMENTED_UNVERIFIED 18,
  NOT RUN 3, device-verified 0).
- Coordinator log: `~/workspace/ramen-time-workers/coordinator-log.md`
  (438 lines at time of reading; its last entry is the checkpoint-3 code
  landing, 2026-11-10 about 13:00 EST, with a targeted regression build
  running in the background and no result yet).

No worker copy was re-run by this worker and no file was compared by this
worker. Every count and status below is taken from the round-2 doc or the
coordinator log, and each entry says which source it rests on. Where the
log and round 2 disagree on a number, the log is the newer source and the
disagreement is flagged in the entry.

Global invariants still apply to every area (round 1, section a): no cars
anywhere; playable ground 16 by 7.6 with walk bounds x plus/minus 7,
z plus/minus 3.8; facades outside walk bounds at z about plus/minus 4.8;
primary lanes at least 2.4 clear; no new opaque prop inside a radius-2
trigger or within 0.3 of a gate plate; boss telegraphs and the 4-player HUD
readable from the fixed oblique camera (tiltY 0.8, tiltZ 0.55, offsetY -1.6);
weather outdoor only, interiors dry.

## (1) Checkpoint-3 landings: what changed since round 2

Round 2 closed with 22 original streams delivered in worker copies only
and no integration. Since then the coordinator integrated in three
checkpoints. The items below are the checkpoint-3 landings only; the
checkpoint-1 and checkpoint-2 landings are recorded in section (2) entries
and in the "Resolved since round 2" list in section (4).

### Checkpoint 3 landed (coordinator log, 2026-11-10 about 13:00 EST)

- Pedestrians (w17): session.h wiring APPLIED in the integrated tree.
  `#include "pedestrians.h"` after worcester_npcs.h; fields
  `PedestrianCrowd pedestrians{}` and `int pedestrianDay{-1}` after
  `NpcRoster npcs{}`; step after npcs.step, rebuilding via
  makePedestrianCrowd(world.area, clock.day) on area or day change,
  then stepPedestrianCrowd. No save-format change (transient, never
  saved; no new RT record). WorldClock.tickInMinute confirmed
  (world_clock.h:13); the w17 tick expression
  session.clock.minuteOfDay*60+session.clock.tickInMinute is valid.
  Native.cpp pedestrian draw APPLIED: drawModel of
  buildPedestrianCrowdModel immediately before the player-walker loop
  in drawDistrict (empty indoors, so a no-op in Technocopia).
- Street kit (w19): registration applied (CMake block, ps1 runner
  'street-kit', run-street-kit.cmd). No wiring was needed beyond the
  per-area combined static model pattern.
- Atmosphere (w20): header plus tests plus registration only. The
  shader patch (docs/atmosphere-shader-unlanded.patch) was NOT applied,
  per its own header ("DO NOT APPLY WITHOUT STREAM 1 (SHADERS) REVIEW")
  and e02. No gfx.h, game.vert, or native.cpp atmosphere wiring: without
  the patch there is no API to pass per-frame values through (the
  patch's uniforms() hunk hardcodes neutral defaults), and the patch's
  shader-body hunks use atmosphereTint, atmosphereBrightness, and
  fogColour identifiers whose uniform declarations are not in the patch
  text, so landing it blind risks a device-only shader compile failure.
  The computation runs in host tests (9339 checks) but has no visual
  effect until stream 1 reviews and lands the shader hunk plus Vulkan
  plumbing.
- Visual test utils (w22): registration applied (CMake block, ps1
  runner 'visual-test-util', run-visual-test-util.cmd with /I tests,
  matching its CMake block).
- Polish kit (w24): Market overrun ACCEPTED (decision D4, see
  section 4). Native.cpp polish merge APPLIED: #include
  gameplay/polish_kit.h plus gameplay/pedestrians.h; a mergedMarketStatic()
  helper (scene plus polish, static const) with a budget comment, merged
  into drawCachedWetHall, the drawMarketHall dry static, and the
  graphicsMode below 2 else branch. Merged total 4068 triangles in w07
  accounting (dry 684 plus scene 1296 plus polish 2088) against the 2500
  planning target; the log also records 5040 dry static with dress. No
  selective merge of the full polish fits (w24's drop-seams/discs option
  reaches 3600, still over by 1100). The w21 harness guards
  buildMarketHallModel directly (684, untouched), so no harness change
  was needed.
- Area dialogue part 2 (d06): registration applied (CMake block
  area_dialogue_more after area_dialogue, ps1 runner
  'area-dialogue-more', run-area-dialogue-more.cmd). The d06 fix-up was
  APPLIED in the integrated copy: kB03SpeakerNames is now derived from
  ramen::kAreaSpeakers (area_dialogue.h include added to the test); the
  "listed" comment and the size-assertion wording were updated to
  "derived". Re-run of both dialogue suites was pending at log read
  time (targeted regression running, see Q3-46).
- Gate-count CORRECTION: street_connectivity is ALREADY ON MAIN
  10db7c0f. The main clone has tests/street_connectivity_tests.cpp
  (159 lines, byte-identical to c03's copy), tests/run-street-connectivity.cmd,
  the ps1 runner entry, and the CMake block at lines 260-262. c03
  re-delivered pre-existing content. It is part of the base 142, NOT a
  new suite. Final gate corrected: 166 down to 165 suites
  (142 plus 19 plus 4 backfills: b03, b02, c02, d06). Expected new checks
  corrected: 748,225 down to 748,163 (c03's 62 already in base).
- CMake: 6 blocks added (f03's 5 verbatim: pedestrians after
  worcester_npcs; street_kit, atmosphere, visual_test_util, polish_kit
  before render_cost; plus coordinator-written area_dialogue_more after
  area_dialogue). add_test count now 165.
- Targeted regression: cmake configure OK (0.8 s). Incremental build of
  all targets started (session.h touched many TUs); running in the
  background at log read time, session proc_c924bf38d0e0. Targeted ctest
  set after the build: pedestrians, street_kit_tests, atmosphere_tests,
  visual_test_util_tests, polish_kit_tests, area_dialogue,
  area_dialogue_more, worcester_npcs, cinematic, regional_cinematic,
  session-integration. No integrated-tree edits until it finishes. No
  result exists yet in any source read for this document.

### Checkpoint 1 and 2 landings carried into this matrix (from the log)

- Checkpoint 1 COMPLETE 2026-11-10 about 12:00 EST (streams 1-8):
  6 CMake blocks plus 6 ps1 runners plus 6 run-*.cmd files; CMake 148
  add_test lines (142 plus 6). Native.cpp wiring: Market counter props
  merged, Market scene merged, drawCachedCanalScene plus Canal gate,
  drawRegionalFight merged A plus B plus C dispatch (17 encounters,
  single fallback to the generic box; Golden and Susano keep the box;
  ring plus health bar unchanged). Verification: cmake configure OK;
  9/9 ctest PASS (models, actor_pose, render_cost, player_models,
  boss_models_a, boss_models_b_tests, boss_models_c, market_scene,
  canal_scene; exit 0). Correction found by the dispatch check: group A
  builders are directly in namespace ramen, NOT ramen::regionalModelsA
  (that namespace closes at regional_models_a.h:39, before the builders
  at 45 plus); fixed to ramen::buildXModel.
- Checkpoint 2 COMPLETE (host side) 2026-11-10 about 12:30 EST
  (streams 9-16 plus b03 plus b02 plus c02): 24 files copied
  byte-identical; 11 CMake blocks plus 11 ps1 runners plus 11
  run-*.cmd files; CMake 159 add_test lines. Native.cpp wiring: c03
  dispatcher adopted (buildAreaSceneModel plus AreaSceneKey plus
  nextSlot0Revision plus drawCachedAreaScene plus drawAreaScene);
  drawCachedCounter now takes its revision from nextSlot0Revision
  (checkpoint-1 bug fixed: two independent slot-0 counters starting at
  1 would skip the first scene upload after a counter upload and draw
  the wrong model); counter triple merge (counter plus w07 props plus
  c02 interior, both branches); drawDistrict replaced wholesale from
  the c03 prototype (Technocopia wrap, lake-first empty branch, Kelley
  else-gate, single dispatch, vistas, Common disc gated on
  convergenceAvailable or complete). Verification: cmake configure OK;
  ctest 14/14 PASS (exit 0). Check counts match d01 exactly: Kelley
  932, Common 2549, Portland 529, Southbridge 677, Lake 1521,
  Technocopia 429, Norwich 135, vistas 346, area_dialogue 1088,
  susano_cinematics 107, market_interior 2814, cinematic 37,
  regional_cinematic 62, render_cost 3152.
- Android build BLOCKED (tunnel approval) 2026-11-10 about 12:00 EST:
  tarball /tmp/ramen-integrated-cp2.tar.gz ready (4,075,528 bytes,
  integrated tree excluding build/). SSH to muse-build@paulinopower1
  FAILED: the ssh-proxy CONNECT timed out and the runtime raised
  userConfirmationRequired, which timed out (no approval granted). The
  tunnel needs Boss's approval in the main chat; the coordinator will
  NOT retry blindly. Retry at the final 17:00-18:00 window, or when the
  parent confirms approval. Checkpoint-2 host side is complete and
  green (14/14); only the Android compile check is pending.

## (2) Updated QA matrix

States: HOST-VERIFIED means a host test in a worker copy passed and
asserts the property structurally (budget, clearance, determinism,
colour or contrast arithmetic), or a cited integrated-tree ctest run
passed. It never means device-verified. IMPLEMENTED_UNVERIFIED means
the code or design exists in a worker copy or in the integrated tree
but the cited check has not passed yet (this includes all device-only
checks, the pending checkpoint-3 targeted regression, and the full
165-suite regression, which has not run). NOT RUN means no check exists
yet in any cited form. Nothing is marked device-verified: zero device
results exist.

Counts: 47 items total. HOST-VERIFIED 23. IMPLEMENTED_UNVERIFIED 22.
NOT RUN 2. Device-verified 0.

Round-2 comparison: round 2 had 41 items (HOST-VERIFIED 20,
IMPLEMENTED_UNVERIFIED 18, NOT RUN 3). Round 3 has 47 items: 6 new
items added (Q3-42 to Q3-47, checkpoint-2 and checkpoint-3 landings
that had no round-2 row), and 1 item moved (Q2-40, full regression,
from NOT RUN to IMPLEMENTED_UNVERIFIED, because targeted integrated
ctest runs now exist but the full 165-suite run has not happened).
The move from round 2 to round 3 is a move from "host-built in worker
copies" to "integrated into one tree with wiring applied and targeted
ctest green", not a move toward device verification. Device-verified
remains 0 in both rounds.

| ID | Area / subsystem | Must stay true | Evidence | State |
|---|---|---|---|---|
| Q2-01 | Market | Hall shell plus stalls and counter props inside budget; frozen coordinates, trigger, gate, and counter clearance hold | w07 market_scene_tests, 159 checks, shell 1296/2500, props 480/800; round-2 re-run; wiring merged at checkpoint 1 | HOST-VERIFIED |
| Q2-02 | Canal | Combined scene and micro-props inside budget; frozen coordinates and clearance hold; no lock count asserted | w08 canal_scene_tests, 1909 checks, scene 3368/3500, micros 356/400; round-2 re-run; dispatcher wiring at checkpoint 2 | HOST-VERIFIED |
| Q2-03 | Kelley | Peanut, shopfronts, three-decker inside budget; north gate and cut-through clear; 2.0 trigger and 0.3 gate clearance hold | w09 kelley_scene_tests, 932 checks, combined 2576/3800; round-2 re-run; checkpoint-2 ctest 14/14 PASS | HOST-VERIFIED |
| Q2-04 | Common | Fountain plus City Hall, paths plus monuments plus trees, and Convergence disc inside budget; 13 frozen triggers clear; disc gated | w10 common_scene_tests, 2549 checks, combined 3072/4100, disc 264/400; round-2 re-run; checkpoint-2 ctest 14/14 PASS; disc gate now convergenceAvailable or complete | HOST-VERIFIED |
| Q2-05 | Portland | Printers, station vista, dressing inside budget; frozen coordinates hold | w11 portland_scene_tests, 529 checks, total 2136/3000; round-2 re-run; checkpoint-2 ctest 14/14 PASS | HOST-VERIFIED |
| Q2-06 | Technocopia | Lobby, props, stations, floor 6 inside budget; tabletop props at most 0.25 high, ducts at least 2.3 up, aisles at least 2.4 wide | w14 technocopia_scene_tests, 429 checks, lobby 612/1800, floor 6 1472/3000; round-2 re-run; checkpoint-2 ctest 14/14 PASS; station coordinates frozen by w14 (bench centres x -6,-3,0,3,6 at z=-3), see D12 | HOST-VERIFIED |
| Q2-07 | Southbridge | Three facades plus lunch car and chimneyworks inside budget; mural is original placeholder with rights field; no trademark wording, no year, no operating-status claim | w12 southbridge_scene_tests, 677 checks, combined 1108/3000; coordinator log; checkpoint-2 ctest 14/14 PASS; uniform graphicsMode 2 or above fallback added at checkpoint 2 (decision C5) | HOST-VERIFIED |
| Q2-08 | Norwich | Scene inside budget; AAS placard states true 185 Salisbury Street; film stand is removable; west endpoint closed, east gate works | w15 norwich_scene_tests, 135 checks, 1800 with stand / 1764 without; round-2 re-run; checkpoint-2 ctest 14/14 PASS; cached variant now the NorwichStreet case in buildAreaSceneModel (decision C6); facade-boundary exemption CONFIRMED | HOST-VERIFIED |
| Q2-09 | Lake | Water, bank, brine inside budget; no water collision or physics; trigger stays on land | w13 lake_scene_tests, 1521 checks, total 1120/2300; round-2 re-run; checkpoint-2 ctest 14/14 PASS; lake-first empty branch (decision C8) | HOST-VERIFIED |
| Q2-10 | Vistas | Five vistas background-only, walkable false, trigger false; per-area totals hold | w16 vistas_tests, 346 checks after e01 dedupe (was 421 before Union removal), total 864 (was 1008); coordinator log; checkpoint-2 ctest 14/14 PASS | HOST-VERIFIED |
| Q2-11 | Players | 13 base parts plus markers; per-player apron, headwear, back item; secondary colours distinct in grayscale; worst dynamic flush inside scratch | w03 player_models_tests, 144 checks, worst flush 6708/8190; round-2 re-run; checkpoint-1 ctest 9/9 PASS; all 5 w03 snippets applied (actor_pose, shader tag decode, test updates) | HOST-VERIFIED |
| Q2-12 | Bosses A | Kettle Warden, Census Hen, Glassbeak, Rail Conductor, Brine Matriarch each inside part budget with wind-up pose | w04 boss_models_a_tests, 468 checks; coordinator log; checkpoint-1 dispatch merged, 9/9 PASS; namespace correction applied (ramen::, not ramen::regionalModelsA::) | HOST-VERIFIED |
| Q2-13 | Bosses B | Chalk Comb, Lattice Bantam, Blizzard Broody, Orchard Hen, Chimney Rooster each inside part budget with wind-up pose | w05 boss_models_b_tests, 521 checks; coordinator log; checkpoint-1 dispatch merged, 9/9 PASS | HOST-VERIFIED |
| Q2-14 | Bosses C | Bellringer, Archivist Chick, Broth Broker, Lantern Fowl, Chashu Emperor, Tonkotsu Titan, Truffle Tyrant each inside part budget with wind-up pose | w06 boss_models_c_tests, 130 checks; coordinator log, re-verified fresh; checkpoint-1 dispatch merged, 9/9 PASS | HOST-VERIFIED |
| Q2-15 | Bosses | Telegraph wind-up poses readable from the fixed oblique camera in clear and rain | No rendered frame exists; poses exist only as header geometry; dispatch now merged in the integrated tree | IMPLEMENTED_UNVERIFIED |
| Q2-16 | Street kit | 15 builders build; demo inside budget; placement helper enforces trigger, gate, and lane rules | w19 street_kit_tests, 485 checks, demo 956/1100; coordinator log; registration applied at checkpoint 3 | HOST-VERIFIED |
| Q2-17 | Market polish | Polish kit builds inside its own 2200 cap; stall framing, slats, brass, lantern, seams, shadow discs as specified | w24 polish_kit_tests, 839 checks, polish 2088/2200; coordinator log; merged into Market at checkpoint 3; overrun ACCEPTED, see D4 | HOST-VERIFIED |
| Q2-18 | Pedestrians | Crowd cap 4 outdoors, 0 indoors; 2.0 from 38 keep-out spots; lane clear; deterministic from area and day; never saved | w17 pedestrians_tests, 720354 checks incl. 2000-tick sweep; coordinator log; session.h wiring and native.cpp draw APPLIED at checkpoint 3; integrated re-run pending, see Q3-46 | HOST-VERIFIED |
| Q2-19 | Atmosphere | Time-of-day tint, wet sheen, fog, contrast compute per frame; telegraph path stays untinted; shipped-path night red contrast above 3.5 | w20 atmosphere_tests, 9339 checks; coordinator log; header plus tests plus registration only at checkpoint 3; shader patch UNLANDED, see Q3-47 | HOST-VERIFIED |
| Q2-20 | Budgets | Per-area caps and total bind hold; worst dynamic flush inside scratch; slots accounted | w21 render_cost_tests, 3152 checks after the d03 3-way merge (was 3126 in round 2); coordinator log; checkpoint-2 ctest 14/14 PASS | HOST-VERIFIED |
| Q2-21 | Test utils | Helper asserts (budget, trigger, gate, palette, determinism) work; 18-suite matrix documented | w22 visual_test_util_tests, 51 checks; coordinator log; registration applied at checkpoint 3 | HOST-VERIFIED |
| Q2-22 | Market visual | Five stalls visibly distinct; yellow awning and brick facade read at 900p; no opaque prop hides chicken telegraphs or the 4-player HUD | No screenshot exists; polish now merged, so the check must cover the merged 4068-triangle hall | IMPLEMENTED_UNVERIFIED |
| Q2-23 | Canal visual | Buried canal reads as inlay, not a river; both boss entrances locatable; canal marker readable; rainy Canal shot | No screenshot exists; overlap at (2.4,-2) still undecided, see D7 | IMPLEMENTED_UNVERIFIED |
| Q2-24 | Kelley visual | Double-oval organisation recognised without cars; peanut reads instantly; grayscale shot passes | No screenshot exists | IMPLEMENTED_UNVERIFIED |
| Q2-25 | Common visual | Fountain reads as boy on turtle atop rectangular pink-granite basin; telegraphs visible on grass and paving, including for colourblind players | No screenshot exists; disc gate now wired (convergenceAvailable or complete) but still needs a device check | IMPLEMENTED_UNVERIFIED |
| Q2-26 | Portland visual | Printing loft visually distinct from station vista; Technocopia entry obvious; rail encounter unobstructed | No screenshot exists; Union Station dedupe applied (w16 geometry dropped, w11 kept), so the shot must confirm no duplicate station | IMPLEMENTED_UNVERIFIED |
| Q2-27 | Technocopia visual | Lift findable without UI guessing; lobby not confused with floor 6; five stations identifiable without wall text; pH and ratio readable | No screenshot exists; station coordinates frozen by w14, see D12 | IMPLEMENTED_UNVERIFIED |
| Q2-28 | Southbridge visual | Each of the three sites identifiable from a 900p screenshot without reading labels; Totality shows factual attribution with original placeholder art | No screenshot exists | IMPLEMENTED_UNVERIFIED |
| Q2-29 | Norwich visual | Reads as normal downtown Worcester, not a film set; AAS labelled with true 185 Salisbury Street; west endpoint closed, east gate works | No screenshot exists | IMPLEMENTED_UNVERIFIED |
| Q2-30 | Lake visual | Lake reads as long, inland, navigable; boss legible without relying on coloured water; shore-with-boss shot in clear and rain | Analytic contrast only (amber passes, red weak, see D5); no rendered frame | IMPLEMENTED_UNVERIFIED |
| Q2-31 | HUD/telegraph | HUD and telegraphs readable at 900, 720, and 540 internal rendering heights; grayscale and red-green deficiency simulation pass, all areas | No screenshots at any height; no simulation on rendered frames; atmosphere has no visual effect yet, so dusk and night tint checks cannot run, see Q3-47 | IMPLEMENTED_UNVERIFIED |
| Q2-32 | Occlusion | No new prop occludes a trigger, gate plate, NPC talk spot, or boss telegraph from the fixed camera angle | Host clearance asserts exist; rendered occlusion never checked; pedestrians now drawn in the integrated tree, so the check must include crowd figures | IMPLEMENTED_UNVERIFIED |
| Q2-33 | PERF-01..20 | Frame times on device per performance-checkpoints.md (sustained 30 FPS, 33.33 ms budget; P50/P95 at or below 33.33 ms; investigate P99 above 50 ms) | No device run; PERF-04 host-only to date; PERF-15 content-blocked for 11 of 14 bosses; PERF-19 content-blocked (downtown geography missing); recheck both before running; Android build blocked on tunnel approval | IMPLEMENTED_UNVERIFIED |
| Q2-34 | Thermal | 30-minute live soak, thermal status and headroom; render-scaling fallback 900/720/540 live with HUD text at window resolution; no sustained thermal frame loss in rain traversal | No device measurement; audit quotes short frozen charging probes only, thermal status 0 | IMPLEMENTED_UNVERIFIED |
| Q2-35 | Save/Continue | Save and Continue intact after the re-haul; no save-format change; Convergence disc hidden until unlocked; Technocopia research quest logic intact | No device run; host note: no landed visual stream changes a save record, and the w18 save-change patch is UNLANDED; pedestrians add no save record (transient) | IMPLEMENTED_UNVERIFIED |
| Q2-36 | Lifecycle | All new GL resources released and recreated on context loss; no raw pointers into ephemeral world data; no new nonrecoverable JNI/GL or Android lifecycle behaviour | No device run; no Android build exists yet | IMPLEMENTED_UNVERIFIED |
| Q2-37 | Input | Physical two-controller smoke per re-hauled area; four-controller isolation only if hardware is available; single-player and four-actor fixtures | No device run | IMPLEMENTED_UNVERIFIED |
| Q2-38 | Interiors dry | No rain draw masks, puddles, or wet actors inside the Market hall or either Technocopia interior, including an indoor transition while it rains outside (PERF-10) | No device run | IMPLEMENTED_UNVERIFIED |
| Q2-39 | No cars, no rights violations | Asset scan of the merged tree: no vehicle geometry, no uncleared art, mural rights field present | No merged-tree scan cited in any source read; per-scene host asserts only (Kelley and Portland assert no vehicle); integrated tree now exists, so the scan is runnable but unrun | NOT RUN |
| Q2-40 | Full regression | All suites green on the integrated tree (165 suites: 142 base plus 19 original plus 4 backfills) plus Android build | Targeted runs only: checkpoint 1 9/9 PASS, checkpoint 2 14/14 PASS, checkpoint 3 targeted regression running with no result yet; full 165-suite run has not happened; Android build blocked on tunnel approval | IMPLEMENTED_UNVERIFIED |
| Q2-41 | First slice | Della, Ilya, Anselm with one distinguishing part each; consequences persist or are explicitly walk-up only | Design and unlanded patch only (w18); Boss route decision pending, see D2; area dialogue parts 1 and 2 are separate items, Q3-42 and Q3-43 | NOT RUN |
| Q3-42 | Area dialogue part 1 (b03) | 21 speakers, 63 lines, 3 speakers x 3 lines x 7 areas; walk-up only, no persistence; no roster names reused; no whole-word "car"; Southbridge lines assert no year | b03 area_dialogue_tests, 1088 checks; coordinator log; checkpoint-2 ctest 14/14 PASS | HOST-VERIFIED |
| Q3-43 | Area dialogue part 2 (d06) | Dialogue part 2 landed and registered; speaker names derived from kAreaSpeakers, not a separately listed copy | Landed in the integrated tree at checkpoint 3; d06 fix-up applied (names derived from kAreaSpeakers); registration applied; re-run of both dialogue suites pending, no check count cited in the log | IMPLEMENTED_UNVERIFIED |
| Q3-44 | Market interior (c02) | Market interior scene landed and registered; counter triple merge (counter plus w07 props plus c02 interior, both branches) | c02 market_interior_tests, 2814 checks; coordinator log; checkpoint-2 ctest 14/14 PASS | HOST-VERIFIED |
| Q3-45 | Susano cinematics (b02) | Susano cinematic suites landed and registered | b02 susano_cinematics 107 checks, cinematic 37, regional_cinematic 62; coordinator log; checkpoint-2 ctest 14/14 PASS | HOST-VERIFIED |
| Q3-46 | Checkpoint-3 targeted regression | Pedestrians, street_kit, atmosphere, visual_test_util, polish_kit, area_dialogue, area_dialogue_more, worcester_npcs, cinematic, regional_cinematic, session-integration green on the integrated tree after the checkpoint-3 edits | CMake configure OK (0.8 s); incremental build running in the background at log read time (session proc_c924bf38d0e0); no ctest result exists yet in any source read | IMPLEMENTED_UNVERIFIED |
| Q3-47 | Atmosphere shader effect | Time-of-day tint, wet sheen, fog, and contrast have a visible effect on device; telegraph rings stay untinted while the ground is tinted | Shader patch exists as docs/atmosphere-shader-unlanded.patch (6,119 bytes) but is UNLANDED pending stream-1 review; no gfx.h, game.vert, or native.cpp wiring exists; the computation has no visual effect until the patch lands | IMPLEMENTED_UNVERIFIED |

## (3) Remaining device-verification items per area

Every item below needs a Pixel run. None has one. The minimum acceptance
shots from round 1 (PDF section 18, p. 23) still apply unchanged: each at
900p Balanced, 720p Performance, and 540p thermal fallback where
supported; day and rain for exteriors; nighttime if the game clock
supports it; clean screenshot and HUD-on screenshot. One change since
round 2: the Android build that would produce the APK for these runs is
blocked on tunnel approval (checkpoint-2 attempt failed; retry at the
final 17:00-18:00 window or when the parent confirms approval). The
b01 device-verification runbook was never produced (worker refusal, see
the coordinator log), so the device runs below also lack a runbook.

### Market

- Exterior entrance shot; counter and Mabel close shot; Golden Chicken
  phase telegraph shot. Five stalls visibly distinct; yellow awning and
  brick facade read at 900p.
- Boss telegraphs and 4-player HUD readable with the merged hall and
  polish geometry in place (4068 triangles, overrun accepted), clear
  and rain (rain must not appear indoors).
- PERF-01 (exterior idle), PERF-02 (interior and counter), PERF-03/04/05
  (Golden phases 1/2/3), PERF-06 (four-player Golden). PERF-04 is
  host-only to date.
- Grayscale and red-green deficiency checks on telegraphs, counter
  affordances, and HUD.
- Frame times and thermal over a live Market session; render-scaling
  fallback live.
- Pedestrian crowd visible outdoors in the Market area without blocking
  the counter zone (crowd is drawn now; clearance was host-verified
  only).

### Canal District

- Rainy Canal screenshot with the canal line: buried canal must read as
  a blue stone inlay, not a river, and must not be confused with the old
  blue paving strip at (2.4,-2) if both survive integration (overlap
  still undecided, see D7).
- Both boss entrances (pressure house (5,-2), broth lab (-5,-2))
  locatable; canal marker readable; check the shipped marker text
  against the D1 lock-count decision.
- PERF-07 (Market to Canal transition), PERF-09 (heavy rain outdoors),
  PERF-15 (regional boss encounter; recheck the content block first).
- Grayscale and red-green checks on the inlay, entrances, and telegraphs.
- Frame times and thermal in rain.

### Kelley Square

- Grayscale top-oblique screenshot: the peanut double-oval must read
  instantly without cars. This is the one grayscale check the PDF
  explicitly requires (p. 10).
- Controller traversal: all gates (west, east, north to the Common)
  traversable; scooters cannot clip island boundaries; scooter
  mount/dismount on dodge still works.
- Chashu entry locatable; Ana and Ben (0,0) reachable; Stuggle Brother
  afternoon wander unobstructed (note from the w09 full report: Stuggle
  Brother straight-line walks can cross low island wall edges visually;
  no prop collision exists in game, so this is a visual-only check).
- Grayscale and red-green checks on the peanut, crosswalks, and
  telegraphs. Frame times and thermal.

### Worcester Common

- Fountain screenshot with readable banner: boy on turtle atop a
  rectangular pink-granite basin, from the default camera.
- Telegraphs visible on grass and paving, including for colourblind
  players; grayscale and red-green simulation shots.
- Convergence disc hidden until unlocked (quest flags plus event
  screenshot); the gate is now wired in the integrated tree
  (convergenceAvailable or complete) but still needs a device check.
- All 3 encounter markers and statue unobscured.
- PERF-11 (Common on device). Frame times and thermal in the densest
  area (5 bosses, 4 examines, 3 plaques).

### Portland Street

- Screenshot with the printing block plus the distant station: the two
  must be visually distinct; Technocopia entry obvious; rail encounter
  unobstructed.
- Confirm no duplicate Union Station: e01 dedupe dropped the w16 vista
  geometry and kept the w11 scene geometry; the shot must show exactly
  one station.
- Union marker, Rail Conductor, Census Hen, and Technocopia entry
  independently interactable (multiple interaction route checks).
- PERF-13 (Technocopia research interaction). Grayscale and red-green
  checks. Frame times and thermal.

### Technocopia lobby and floor 6

- Transition smoke: entrance to lobby to floor 6 to lobby to outside;
  save and Continue intact.
- Lift findable without UI guessing; lobby not confused with floor 6;
  no real security or access details modelled (content inspection).
- Five stations identifiable without wall text; pH and ratio activities
  readable; 1-4 players can gather at a station without hiding
  controls; tabletop props and overhead ducts keep sight lines from
  the oblique camera. Station coordinates are frozen by w14 (bench
  centres x -6,-3,0,3,6 at z=-3); the device check must use those
  positions.
- Interiors dry during rain (PERF-10). Grayscale and red-green checks
  on station indications (numbers and icons, never hue alone).
- Frame times and thermal.

### Southbridge Street

- Three-site lineup screenshot at 900p: Miss Ramen, Totality wall,
  Hurricane Betty's each identifiable without reading labels.
- Totality interaction shows factual attribution with original
  placeholder art; rights manifest check (OriginalPlaceholder field).
- Miss Ramen, Totality, and Betty's interactions independent
  (tap and controller tests). PERF-19 recheck first (listed as
  content-blocked in round 1).
- Grayscale and red-green checks. Frame times and thermal.

### Norwich Street

- Plaque screenshot: AAS labelled with the true 185 Salisbury Street
  location and condensed-map stand-in note; film stand reads as a
  temporary 2024 production notice, not permanent set dressing.
- Traversal: west endpoint closed, east gate to the Common works.
- Area reads as normal downtown Worcester, not a zombie set.
  Grayscale and red-green checks. Frame times and thermal.

### Quinsigamond Lake

- Shore-with-boss screenshot in clear and rain; lake reads as long,
  inland, navigable; boss legible without relying on coloured water.
- Telegraph contrast validated on rendered frames in clear and rain,
  not just analytically: the red execute ring is weak on luminance
  alone (1.32 clear, 1.67 rain) and must be checked by eye plus
  simulation (see D5).
- West gate to Southbridge Street visible; no water collision added;
  trigger stays on land. Grayscale and red-green checks. Frame times
  and thermal.

### Cross-area device items (all areas)

- PERF-08 (repeated world traversal), PERF-12 (historical map with
  discoveries), PERF-14 (Bowl Builder, four players), PERF-16 (Susano
  stages 1-5, synthetic fixture only, campaign reachability not
  proven), PERF-17 (Broth Walker), PERF-18 (NPC-heavy environment),
  PERF-20 (30-minute thermal and memory soak).
- Atmosphere dusk and night checks (telegraph and HUD readability at
  noon, dusk, and night, in clear and rain, interiors dry) CANNOT run
  until the shader patch lands (Q3-47); the computation currently has
  no visual effect.
- Baseline numbers the device runs must beat or match (quoted from
  round 1, not measured by this worker): best measured submission time
  was a 5-minute render-only fixture (4 player models, phase-2
  chicken, 240 eggs, simulation frozen) at 14.653 ms mean submission
  wall time, 13 draws, 216,960 dynamic-upload bytes; a 2-minute probe
  recorded 14.949 ms mean; the pre-optimisation baseline in the same
  frozen counter scene was 51.512 ms. These are submission wall time,
  not GPU execution time and not presented-frame time. GPU execution
  time is unavailable (no timer query backend). Live 4-player combat
  frame time, district traversal frame time, rain frame time, thermal
  behaviour over 30 minutes, and any P95/P99 on device are unmeasured
  and therefore not claimable.
- GL context loss: all new GL resources released and recreated;
  no raw pointers into ephemeral world data.
- No new nonrecoverable JNI/GL or Android lifecycle behaviour.
- Physical two-controller input smoke per area; four-controller
  isolation only if hardware is available; single-player and
  four-actor fixtures.

## (4) Open decisions carried forward

### D1. Canal lock count: 48 vs 49. OPEN, do not resolve here.

Unchanged from rounds 1 and 2. The repo registry fact says 49 granite
locks and the in-game Canal marker text says "45 miles, 49 locks, last
toll 1848". The PDF (p. 6) says NPS reports 48 and some accounts
enumerate 49 using different conventions, and instructs: use NPS 48
for signage unless an alternate count is explicitly attributed, or omit
the count. Round-2 addition, unchanged: w08 deliberately asserts no
lock count anywhere in the Canal scene or tests, so the scene cannot
fail this check by accident, but the in-game marker text is unchanged
and the decision still belongs to the stream that owns the Canal work,
with Boss's word where the fact register requires it. QA must fail the
Canal row if 49 still appears unqualified after the decision.

### D2. RTNPC v3 route (first slice: Della, Ilya, Anselm). OPEN, gated on Boss's word.

Unchanged in status, preparation complete. w18 delivered a full design
(304 lines) and a complete unlanded patch (553 lines) implementing the
roster route: RTNPC v2 to v3 and RTNPCMEM v1 to v2, with v1/v2 loaders
kept. The walk-up alternative (no save change, consequences do not
persist across Continue) is described in the design. Nothing lands
until Boss picks one. Sequencing from 05-city-life-gaps.md section 3
still holds: build Della and Ilya first, then Anselm; do not build the
ambient pedestrian system until this slice lands, because the slice
establishes the NPC visual identity pattern (one distinguishing part
per NPC) that pedestrians reuse. Note the tension this creates, now
sharper after checkpoint 3: w17 pedestrians are built AND wired into
session.h and native.cpp as a transient crowd with 8 distinct looks,
while the identity pattern they are meant to reuse is still gated on
this decision. Area dialogue parts 1 and 2 (b03, d06) are walk-up only
and do not resolve this decision.

### D3. The 6 static cache-slot scheme and facade-swap policy. OPEN.

Sharpened, not resolved. GpuScene has 6 static cache slots (gfx.h:24).
The hall uses 1, the counter uses 1, players use 4 (indices 2-5); all 6
are occupied, none is free for a per-area facade cache. The checkpoint-2
dispatcher settles the slot-0 MECHANICS (buildAreaSceneModel plus
AreaSceneKey plus nextSlot0Revision plus drawCachedAreaScene; the
checkpoint-1 bug of two independent slot-0 counters is fixed), and
material_kit.h states the scheme as decided (one combined model per
area swapped into slot 0 outside the Market, merged into the hall in
the Market). But the facade-swap POLICY stays OPEN per the coordinator
log (decision C2, carried at checkpoint 2): the scene contract says
decide in Sprint A (more slots, a per-area swap on gate travel, or one
combined static model per area) and do not grow the slot count without
profiling the memory cost. QA impact: if the slot count grows, memory
cost must be profiled and the PERF checkpoints re-run on device. If a
per-area swap is chosen, PERF-07 (gate travel) and PERF-08 (repeated
traversal) become the gating checks. Related stale-data note,
unchanged: the worldText detail literal ("Detail: high1 / mid1 / low1 /
unloaded5") is stale (40 chunks, 1 high plus 1 mid plus 1 low leaves 37
unloaded, not 5); if the HUD keeps a detail readout, it must be
computed from DistrictWorld::lod.

### D4. Market hall budget overrun. RESOLVED at checkpoint 3: overrun accepted.

Closed by coordinator decision at checkpoint 3. w07 shell (1296) plus
props (480) is 1776, inside the 2500 hall-plus-stalls target. w24
polish alone is 2088 against its own 2200 cap. Merged polish plus dry
hall (684) is about 2772 in the w24 accounting; merged scene plus
polish is 4068 in the w07 accounting used at checkpoint 3 (dry 684 plus
scene 1296 plus polish 2088) against the 2500 target, and the log also
records 5040 dry static with dress. The two accountings count
different model sets; QA records both as cited and does not reconcile
them here. No selective merge of the full polish fits (w24's
drop-seams/discs option reaches 3600, still over by 1100). The
coordinator accepted ALL polish merged. The w21 harness guards
buildMarketHallModel directly (684, untouched), so no harness change
was needed. QA consequence: the Market visual row (Q2-22) and the
Market PERF rows (PERF-01, PERF-02) must be checked against the merged
4068-triangle hall, not the 1776 dry scene; the overrun is a recorded
trade-off, not a hidden one.

### D5. Red execute-ring contrast weak on water: 1.32 clear, 1.67 rain. OPEN, needs a rendered-frame decision.

Unchanged from round 2 (from w13, analytic). The amber telegraph ring
passes 3:1 against water including deuteranopia simulation (3.81
clear, 4.81 rain). The red execute ring does NOT pass 3:1 on luminance
alone (1.32 clear, 1.67 rain); it is distinguished by RGB distance
(0.72) and by the preceding amber telegraph. The w13 tests assert these
as measured values, not as a 3:1 claim. This is honest, but it leaves a
real readability question: a player who misses the amber cue, or a
red-green deficiency simulation on a rendered frame, may still fail to
read the execute ring on water. Decision needed: accept the RGB-distance
plus sequencing argument, strengthen the ring (thicker ring, brighter
red, added shape or icon cue), or accept it as a known limitation with
a recorded trade-off. The same question extends to telegraphs on grass
and paving (Q2-31); only the lake has numbers. Related w20 finding,
now with a landing consequence: telegraph rings stay untinted while the
ground is tinted, because both-tinted red contrast fell to 1.28 at
00:00 while the shipped-path night red contrast stays above 3.5. That
design choice must survive the shader landing, which has not happened
yet (Q3-47).

### D6. Render-cost test merge and material-kit count. RESOLVED as a merge; count update carried.

The d03 3-way merge landed at checkpoint 2 as tests/render_cost_tests.cpp
(renderer kit plus w21 scene section plus w03 maxPlayer update), and
the checkpoint-2 ctest run passed it at 3152 checks (round 2 recorded
3126 before the w03 update). Still carried: docs/visual/material-kit.md:192
says the test has 2844 checks; it now has 3152. Update the count at
integration.

### D7. Merged drawDistrict dispatch and generic dressing. PARTLY RESOLVED at checkpoint 2; Canal overlap still OPEN.

The coordinator designed and landed one merged dispatch at checkpoint 2
(c03 dispatcher adopted): Technocopia wrap, lake-first empty branch,
Kelley else-gate, single dispatch, vistas, Common disc gated on
convergenceAvailable or complete. Generic dressing decisions landed as
decision C10: kept per-area as the snippets specify (Lake skips via
lake-first; Kelley skips via else-gate; others keep). Still OPEN inside
this item: the Canal overlap (decision C4, carried at checkpoint 2).
The generic else boxes stay under the Canal snippet (Copper Spoon
table, winter cat, old blue paving strip at x=2.4 remain). The old blue
strip and the new inlay cross at (2.4,-2) at slightly different heights;
review the overlap before landing. The inlay passes through trigger
centres at z=-2 by design (flat paving, max height 0.05, exempt from
the bounds audit like the existing blue paving). Until the overlap
review happens, no Canal "generic dressing removed" claim is
verifiable, and the rainy Canal device shot must check both strips.

### D8. Southbridge graphicsMode gate and Norwich cached variant. RESOLVED at checkpoint 2.

(a) Decision C5: the uniform graphicsMode 2 or above fallback was
added for Southbridge (fail-closed, matches Canal, Portland, and
Lake). (b) Decision C6: the Norwich cached variant is the
NorwichStreet case in buildAreaSceneModel (coordinator-written, keyed
like every other area). (c) Norwich facade-boundary exemption
CONFIRMED: the south wall at z about 4.8 is outside walk bounds, has
no interact, and cannot swallow the machine-shop trigger (3,3).

### D9. Vistas dependency on in-flight renderer headers. OPEN, integration check.

Unchanged from round 2. vistas.h includes procedural_textures.h from
streams 1-2. Confirm that header lands in the integrated tree from
streams 1-2 before the final build, or the compile fails. The renderer
sibling agent (streams 1-2) was quiet 17-plus minutes at the
coordinator's last check in round 2; no newer renderer status appears
in the log read for this document. Note: the checkpoint-2 ctest run
passed vistas at 346 checks, which exercises the header on host, but
that does not settle the final-build header question.

### D10. Union Station duplication (w11 scene vs w16 vistas). RESOLVED at checkpoint 2 by e01 dedupe.

w16 Union Station geometry dropped, w11 kept. vistas.h: kVistaCount 6
to 5, UnionStation removed from the VistaId enum (required: vistaById
indexes kVistas by enum value, a row-only delete would misalign every
later vista), union_station row plus buildUnionStationVista() plus Union
validVistas checks removed, comments and provenance updated.
vistas_tests.cpp: 9 edits (Portland vista total 144 to 0 via the generic
zero check, total 1008 to 864). Verified in the log: zero Union refs
left; vistas test passes with 346 checks (421 minus 75 removed Union
assertions, as predicted). Device consequence: the Portland device shot
must confirm exactly one station is visible (see section 3, Portland).

### D11. Reference-pack gaps and rights. OPEN, unchanged from rounds 1 and 2.

No usable image was found for: Market interior photo; Burnside
Fountain close-up (boy-and-turtle figure and pink granite basin);
Harding Street street-level photo; Technocopia floor 6 interior (real
lobby layout also UNVERIFIED); Norwich Street photo. The scene
contract was written to be buildable without them, and rounds 1 and 2
confirm all five scenes were built without them; QA cannot verify the
affected details against a photo and must say so in the evidence for
each area. Related notes, unchanged: no Google satellite tiles were
downloaded (USGS aerials serve the same role, public domain);
portland-05.webp is WEBP, convert before use; greenhill-02.jpg shows
the Biotech Park area near Green Hill, not the park proper; George's
mural rights are NOT cleared, the game uses an original placeholder
and tracks the rights status as an asset field; George's sign photos
show "Established 1917" in one image while the fact register says the
diner opened in 1918 and the neon dates to 1938, so do not assert a
year in-game. One new manifest note from the log (b04): greenhill-03.jpg
is cited in reference/manifest.md but was NOT present in the reference
folder listing. Manifest error to fix at integration.

### D12. Technocopia station coordinates frozen by w14. FROZEN by the worker; coordinator confirmation still owed.

No station coordinate exists in world.h or technocopia.h; w14 froze
bench centres (x -6,-3,0,3,6 at z=-3). The coordinator was to confirm
that choice. No confirmation appears in the log read for this document.
QA consequence: the floor 6 device checks (station identifiability,
pH and ratio readability, 1-4 player gathering without hiding
controls) must use the w14 frozen positions, and any later coordinate
change re-opens those checks.

### D13. Other open items carried forward from rounds 1 and 2.

- Susano, Broth Walker, Stuggle Brother, and Turtle Boy render paths
  were not read in the Sprint A audit; their visual state is
  UNVERIFIED. Do not assume Susano has a model or that the Stuggle
  Brother and Turtle Boy have distinct models. (Susano has no new
  model in the w04/w05/w06 set; b02 Susano cinematics are a separate
  suite, Q3-45, not a Susano model.)
- The PDF's source URLs [S01]-[S30] were not re-fetched in the audit
  or in rounds 2 or 3. Any fact used in a public release must be
  rechecked against its source at build time. Whether the Public
  Market's current vendor list still includes Kuru Kuru Ramen is
  UNVERIFIED.
- Union Station street number is DISPUTED (sources give both 2 and 34
  Washington Square); the game deliberately does not assert a number.
  Keep it that way. Union Station closure year is DISPUTED (boarded
  up 1972, closed 1974, abandoned in the 1970s); keep the vague form
  "abandoned in the 1970s".
- Green Hill Park acreage is DISPUTED (470, 480, 482.4, and 549 for the
  estate at Andrew Green's death); the game under-claims as "almost 500
  acres" and must not assert a single number.
- Hurricane Betty's current operating status must never be asserted
  and must never enter dialogue, signage, or in-game documentation.
- The PDF's audit step 0 cites models.h at app/src/main/cpp/models.h;
  that path is wrong, it is at gameplay/models.h. Any QA or build
  script using the PDF's path will fail.
- The Vance accountability quest is designed, not implemented, and
  needs its own design pass and Boss's word; it must not be folded
  into the visual sprints. NPC distribution is lopsided: 5 of the 9
  roster NPCs are in the Market, 3 in the Canal, 1 in Kelley Square,
  and 0 in the other 7 areas. That is a city-life gap, not a
  visual-sprint defect, but it bounds what the re-haul alone can fix
  about the boss-hall feel.
- w17 pedestrians deliberately do not call AmbientPedestrian::step();
  the deviation is flagged, not hidden, but the two step
  implementations must not drift apart unnoticed. This matters more
  now that the pedestrian step is wired into session.h.
- w20 atmosphere shader patch is unlanded; see Q3-47 and D5. Stream 1
  owns the uniform landing, and the uniforms must land once, not twice.
- w18 world-first-slice patch is unlanded; see D2.
- b10's "M14 playtest Boss-blocked on the unapproved cfbe49fd merge"
  misstates the blocker; the merge IS done (dfe87e7e). The real
  blockers are the home-PC signing key plus the in-place update
  decision. Correct at integration.
- b01's device-verification runbook was never produced (worker refusal
  recorded in the coordinator log; not re-spawned). The device runs in
  section (3) lack a runbook. The parent must tell Boss this part
  cannot be helped with, and decide whether to ask again in a later
  turn.
- Android build blocked on tunnel approval (checkpoint-2 attempt;
  userConfirmationRequired timed out). Retry at the final 17:00-18:00
  window, or when the parent confirms approval.

## What this worker could not verify

- Whether any re-haul code is correct on a device. No Pixel was
  available to this worker. All frame times, thermal behaviour, and
  visual checks are IMPLEMENTED_UNVERIFIED or NOT RUN by design.
- Whether the checkpoint-3 targeted regression passed. At log read
  time its build was still running in the background (session
  proc_c924bf38d0e0) with no ctest result. Q3-46 is marked
  IMPLEMENTED_UNVERIFIED for exactly this reason, and Q2-18, Q2-16,
  Q2-19, Q2-21, Q2-17, Q3-42, and Q3-43 rest on worker-copy or
  earlier-checkpoint results, not on a checkpoint-3 integrated run.
- Whether the worker copies cited in round 2 actually pass as the
  coordinator log reports, for the suites round 2 did not re-run
  (w04, w05, w06, w12, w16, w17, w19, w20, w21, w22, w24). This
  document cites the log for those and says so in each entry, as
  round 2 did.
- The PDF's source URLs [S01]-[S30] were not re-fetched, matching the
  audit's own limitation.
- The 6-slot cache-swap policy (D3), the RTNPC v3 route decision (D2),
  and the 48 vs 49 lock count (D1) have no decision record in the
  files read; all three are recorded as open. The Canal inlay overlap
  at (2.4,-2), the lake red-ring contrast (1.32 clear, 1.67 rain), and
  the Technocopia station-coordinate confirmation (D12) are likewise
  open or unconfirmed.
- Whether the in-flight renderer agent (streams 1-2) has delivered its
  final files; its headers were already in the base snapshot, and no
  newer status appears in the log read for this document.
- The two Market budget accountings (2772 in w24 accounting, 4068 in
  w07 accounting, 5040 dry static with dress in the checkpoint-3 log)
  count different model sets and are recorded as cited, not reconciled.

## Sources

- `~/workspace/ramen-time-workers/w23/docs/qa/visual-rehaul-qa.md`
  (round 1, 744 lines).
- `~/workspace/ramen-time-workers/b07/docs/qa/visual-rehaul-qa-round2.md`
  (round 2, 1011 lines, 41 items).
- `~/workspace/ramen-time-workers/coordinator-log.md` (438 lines at
  time of reading; last entry checkpoint-3 code landing, 2026-11-10
  about 13:00 EST).
- Round-1 sources carried forward unchanged: 01-audit.md,
  02-fact-register.md, 03-scene-contract.md, 05-city-life-gaps.md,
  Ramen_Time_Visual_Guide_0_euuo.pdf, reference/manifest.md,
  reference/areas.md, docs/qa/performance-checkpoints.md,
  docs/qa/release-criteria.md.
