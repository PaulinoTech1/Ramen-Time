# M15 host-checkable triage of the f01 device test plan

Date: 2026-11-10. Author: worker g02 (backfill, M15 polish groundwork part 2).
Base: main HEAD 10db7c0f (g02 worker copy). Docs only. No code changed, no
build run, no push, no commit.

Sources read read-only: f01 device test plan
(docs/qa/device-test-plan.md in the f01 copy, 116 checklist items, all
IMPLEMENTED_UNVERIFIED) and b10 M15 polish backlog
(docs/qa/m15-polish-backlog.md in the b10 copy, 49 items). Both source files
were read in their own copies and not edited. This file is new, in the g02
copy only. Cross-checks against this copy were done by file read and grep of
the base tree (tests/, gameplay/, app/src/main/java/, tools/gfx-probe.py).

## Verdicts

- H: fully host-checkable. A host test run, a file read, or a static check
  settles the item with no device. A device re-check may still be nice, but
  it is confirmatory, not required to call the item verified.
- P: partially host-checkable. A named host leg settles a defined sub-check
  (an existing suite, a file read, or one named new host assertion). The
  rendered-frame, physical, or live-play verdict still needs the Pixel.
  Each P row says whether the host leg is "existing" (a suite or file in
  this base copy) or a "new assertion" (exact check to add; no code was
  written here).
- D: device-only. No host test, file read, or static check settles the item.
  Host background (budgets, logic suites) may exist, but the item asks for a
  rendered frame, a physical input, a live frame time, or a human verdict.
- [BOSS]: Boss-blocked. The item, or a named sub-question of it, cannot
  proceed without Boss's word. Boss-blocked is orthogonal to H/P/D: an item
  can be P and Boss-blocked at the same time.

## Counts

| Bucket | Count |
| --- | --- |
| H, fully host-checkable | 2 |
| P, partially host-checkable | 65 |
| D, device-only | 49 |
| Total (must equal 116) | 116 |
| Host covers at least part of (H + P) | 67 |
| Device-only | 49 |
| Boss-blocked (overlapping count, see below) | 1 |

Per section:

| Section | H | P | D | Total |
| --- | --- | --- | --- | --- |
| S setup and pre-flight | 1 | 1 | 4 | 6 |
| A per-area visual | 1 | 30 | 20 | 51 |
| T telegraph and HUD | 0 | 3 | 7 | 10 |
| F frame time and thermal | 0 | 7 | 15 | 22 |
| M M14 playtest chain | 0 | 19 | 0 | 19 |
| L lifecycle and input | 0 | 5 | 3 | 8 |
| Total | 2 | 65 | 49 | 116 |

## Base-tree caveat (read before trusting any P row)

The re-haul scene code (streams w04-w24: canal inlay, Kelley peanut kit,
Common fountain, Portland vistas, Technocopia interiors, Southbridge,
Norwich, lake, polish) lives only in individual worker copies. This base
copy has no gameplay/scenes/ directory, no canal inlay in
gameplay/blackstone_canal.h, no street kit header, and no per-area scene
builders for the new geometry. Host legs for A items therefore rest on base
headers and suites (area graph, clearance probes, budgets, weather logic,
text content) plus named new assertions that can only run once the
integrated tree exists. A P row whose host leg is tagged "new assertion
(needs integrated tree)" is not verifiable today in this copy. Where the
geometry lives only in a worker copy, the row says so.

Two more scope facts, verified in this copy:

- No contrast suite exists in base. The analytic numbers f01 quotes (amber
  ring 3.81 clear / 4.81 rain, red execute ring 1.32 clear / 1.67 rain)
  appear nowhere in this tree; docs/qa/accessibility.md:17 says the
  deficiency simulations are "Not asserted here". The contrast host legs
  below are new assertions, not existing suites.
- The plan's render heights (900 / 720 / 540) do not match the code
  presets in this tree: tests/display_scaling_tests.cpp asserts
  Performance 720 and Balanced 1080 targets, and
  app/src/main/java/com/ramentime/game/controllers/GameActivity.java:657
  documents Performance 720p and Balanced 1080p. See flag F-3 under F-22.

## Flags found while triaging

- FLAG-1 (A-37 wording error): f01 A-37 says the Totality interaction
  shows attribution "and no year is asserted anywhere in the interaction".
  The base code asserts 2017: tests/totality_wall_tests.cpp:30 ("the
  registry dates the wall to 2017") and :59 ("beat 3 text dates the wall
  to 2017"), and gameplay/totality_wall.h:39 ("2017, Artifakt Studios").
  The no-year rule in b10 belongs to Betty's and the lunch car, not to
  Totality. A-37 is P, not H, and the item text needs correction before
  the device run, or the run will record a fail against correct code.
- FLAG-2 (M chain Boss block, b10 vs f01): b10 M15-01 marks the whole M14
  device playtest Boss-blocked, saying the merged candidate does not
  exist. f01 (same date) states the merged build is installed as
  com.ramentime.game (main 10db7c0f, v0.1.0, installed 2026-11-10) and
  that section M runs on it. This triage follows f01: M-01 to M-14 and
  M-16 to M-19 are not Boss-blocked. What b10 calls the missing merged
  candidate is the cfbe49fd-combined candidate (seals plus the renderer
  optimisation in one build), and only M-15 asks about that combination,
  so only M-15 carries the Boss block. If b10's reading is the right one,
  all 19 M items plus the F section would be Boss-blocked instead of 1.
- FLAG-3 (F-22 heights): see the base-tree caveat above. Confirm which
  heights the build under test actually steps through (900/720/540 per
  the plan, or the 720/1080 presets in code) before recording F-22.
- FLAG-4 (A-10 is not Boss-blocked): the Canal lock count decision (49 in
  the repo and marker, 48 per NPS in the PDF) is Boss's (b10 M15-19), but
  f01 A-10 only records what the marker shows and does not resolve the
  count, so the item itself can run. The decision stays open and is not
  counted as a block here.
- FLAG-5 (S-05 confirmed host-side): tools/gfx-probe.py does target
  com.ramentime.controllers (lines 41-62: force-stop, activity, pm path,
  dumpsys package). f01's package-name caution is correct, and checking
  it is a host file read, which is why S-05 is H.

## Section S: setup and pre-flight (H 1, P 1, D 4)

| Item | Verdict | Host cover (suite, file, or new assertion) | b10 | Note |
| --- | --- | --- | --- | --- |
| S-01 | D | None. | M15-44 | Reconnecting the Pixel over adb is physical. No host substitute. |
| S-02 | P | Existing: host file read of the APK artifact (commit hash, APK SHA-256, apksigner verify, APK size, package from the manifest). Device remainder: confirming the v0.1.13 controllers app is still installed and untouched. | M15-21 | Build identity is host work; installed-app state is device work. |
| S-03 | D | None. | - | Device model, battery, brightness, ambient, and RNG seed are session state on the device. |
| S-04 | D | Host analogue only: tests/reward_save_tests.cpp, tests/checkpoint_tests.cpp (save/load round trip in host sim). That does not prove this Pixel save loads. | M15-01 | The item is about the existing Pixel save. If it does not load, the session stops here. |
| S-05 | H | Existing: file read of tools/gfx-probe.py (lines 41-62 name com.ramentime.controllers) plus docs/qa/performance-checkpoints.md procedure text. | - | Confirm the probe target package from the file before running any probe command. See FLAG-5. |
| S-06 | D | None. | - | Deciding the evidence folder and naming scheme is session procedure, not a check. |

## Section A: per-area visual checks (H 1, P 30, D 20)

Host background for the whole section: tests/render_cost_tests.cpp asserts
per-area kit budgets from 03-scene-contract.md, the Market hall inside 2500
triangles, the counter inside 800, the kit Market composition inside 3300,
the Convergence disc at 264 inside 400, and the ten area kits under 25000
total. Budgets are not visual reads; they are cited only where a row uses
them.

### A1. Market

| Item | Verdict | Host cover | b10 | Note |
| --- | --- | --- | --- | --- |
| A-01 | D | Budget background only (render_cost_tests.cpp). | M15-06 | Entrance reading as a market hall entrance is a rendered judgement. |
| A-02 | D | Budget background only. | M15-06 | Five stalls distinct without labels is a rendered judgement. |
| A-03 | D | New assertion: a Market prop-vs-trigger clearance probe in the style of tests/world_tests.cpp clearance probes. No existing suite asserts it; tests/market_space_tests.cpp is arena and combat, not prop clearance. | M15-28 | Counter, props, and Mabel reading clearly, with no prop hiding a trigger, gate plate, or talk spot. |
| A-04 | P | Existing: render_cost budgets. New assertion: telegraph ring contrast computed from the ring colour constants in gameplay/telegraph_ring.h (no contrast suite exists in base; the analytic numbers live only in the w13 copy). | M15-12, M15-30 | Telegraph plus 4-player HUD readable in clear weather. Rendered verdict is device. |
| A-05 | P | Existing: tests/weather_tests.cpp (rainBatch, Weather::exposed, rain never spawned under the back canopy, dry shelter tile via surfaceWetness). | M15-43 | Rain logic is host; the rendered hall staying dry is device. |
| A-06 | D | Static fact per b10 M15-32 (ModelPart carries RGB only, no alpha, so the discs are very dark flat cylinders, not true translucent discs). The by-eye verdict is device-only. | M15-32 | Judge the discs by eye and record the verdict. |

### A2. Canal District

| Item | Verdict | Host cover | b10 | Note |
| --- | --- | --- | --- | --- |
| A-07 | D | None in base. The inlay geometry lives only in the w08 copy; gameplay/blackstone_canal.h has no inlay. | M15-27 | Inlay reading as blue stone inlay at z=-2 is a rendered judgement. |
| A-08 | P | New assertion (needs integrated tree): compare the old blue strip height against the inlay height at (2.4,-2) in the integrated canal scene header. | M15-22 | Whether one z-fights or clips the other is judged on device. |
| A-09 | P | Existing: gameplay/world.h:737 names the pressure house (east) and the broth lab (west). | M15-09 | Positions and names are host; findability from the default camera without a label is device. |
| A-10 | P | Existing: file read, gameplay/world.h:737 and gameplay/historical_map.h:53 show "49 locks" on the marker. | M15-19 | Marker readability from the camera is device. Count decision is Boss's; this item only records. See FLAG-4. |
| A-11 | D | None that settles readability. Weather logic (weather_tests.cpp) does not assert the inlay stays readable in heavy rain. | M15-43 | Rainy Canal readability is rendered. |
| A-12 | P | Existing: tests/world_tests.cpp area graph (10 areas, bidirectional gates) and clearance probes; tests/street_connectivity_tests.cpp gate graph. | M15-28 | Lane clearance of at least 2.4 and unblocked gates are host assertions; the walk itself is device. |

### A3. Kelley Square

| Item | Verdict | Host cover | b10 | Note |
| --- | --- | --- | --- | --- |
| A-13 | D | None in base. The peanut kit lives only in the w09 copy. | M15-30 | Instant recognition plus no cars, in colour and in grayscale, is rendered. |
| A-14 | D | None in base. Shopfront geometry lives only in the w09 copy. | - | Storefront distinctness and sign legibility at 900p are rendered. |
| A-15 | D | None in base. Three-decker geometry lives only in the w09 copy. | - | Silhouette reading as a Worcester three-decker is rendered. |
| A-16 | P | Existing: tests/street_connectivity_tests.cpp (Kelley north gate reads +2; Common south gate goes to Kelley Square) and tests/world_tests.cpp area graph. | M15-28 | Gate graph is host; gates working by controller is device. |
| A-17 | P | Existing: tests/scooter_tests.cpp (mount and dismount on dodge; dismount clears riding and velocity). | M15-28 | Scooter-vs-island clipping, Ana and Ben reachable at (0,0), and Chashu entry locatable are device. |
| A-18 | P | Existing: tests/stuggle_brother_tests.cpp (afternoon 12:00-17:00 schedule; wandering stays in the pedestrian zone and out of the central traffic circle). | - | Whether the peanut kit obstructs the path is device; the kit lives only in the w09 copy. |

### A4. Worcester Common

| Item | Verdict | Host cover | b10 | Note |
| --- | --- | --- | --- | --- |
| A-19 | D | None in base. Fountain geometry lives only in the w10 copy. | M15-29 | Fountain reading as a boy on a turtle atop a pink-granite basin is rendered. |
| A-20 | P | Existing: tests/world_tests.cpp clearance probes (Common markers and plaques clear of Turtle Boy, the Convention marker, the Burnside plaque, and the Elm Park marker). | M15-28 | Positions and clearance are host; visibility from the oblique camera without hiding a trigger is device. |
| A-21 | D | New assertion: contrast arithmetic for telegraph colours on grass and paving (same new assertion as A-04). No existing suite asserts it. | M15-15, M15-30 | Telegraphs staying visible on both surfaces in a fight is rendered. |
| A-22 | P | Existing: tests/convergence_tests.cpp (Convergence availability gated on unlock; the seventh bowl unlocks the Domain; an unearned circle unlocks nothing). | M15-09 | Unlock gating is host; the disc appearing with 7 bowl seats and 4 rim markers is device. |
| A-23 | P | Existing: tests/world_tests.cpp clearance probes. | M15-28 | Marker and statue positions are host; unobscured from the oblique camera is device. |
| A-24 | P | Existing: tests/world_tests.cpp clearance probes plus tests/cooperative_tests.cpp (60000-tick 4-player repeatable soak). | M15-28, M15-36 | Four-player traversal logic is host; rendered occlusion in the densest area is device. |

### A5. Portland Street

| Item | Verdict | Host cover | b10 | Note |
| --- | --- | --- | --- | --- |
| A-25 | D | None in base. Printers Building geometry lives only in the w11 copy. | M15-26 | Reading as a 7-story printing loft is rendered. |
| A-26 | P | New assertion (needs integrated tree): count Union Station builders in the Portland scene header plus the vistas pack (w16) and flag two; visual distinctness is device. | M15-26 | Two silhouettes visible at once is the duplication flag, not a pass. |
| A-27 | D | None in base. Technocopia entry geometry lives only in the w11/w14 copies. | - | Findability without guessing is rendered. |
| A-28 | P | Existing: tests/world_tests.cpp area graph (Portland south gate to Southbridge) and tests/union_station_tests.cpp. | M15-09 | Encounter area and interactables existing is host; each independently interactable by controller is device. |
| A-29 | P | Existing: tests/world_tests.cpp clearance probes (Portland east side clear of the ledger office). | M15-28 | Dressing not blocking a lane or gate is host; the end-to-end walk is device. |

### A6. Technocopia lobby and floor 6

| Item | Verdict | Host cover | b10 | Note |
| --- | --- | --- | --- | --- |
| A-30 | P | Existing: tests/session_integration_tests.cpp, tests/checkpoint_tests.cpp, tests/reward_save_tests.cpp (save and Continue round trip). | - | Transition logic and save integrity are host; the smoke walk (entrance, lobby, floor 6, lobby, outside) is device. |
| A-31 | D | None in base. Lift geometry lives only in the w14 copy. | - | Findability without UI guessing is rendered. |
| A-32 | D | None in base. Interiors are authored spaces in the w14 copy only. | - | Lobby reading as a different space from floor 6 is rendered. |
| A-33 | P | Existing: tests/technocopia_tests.cpp (pH samples numeric with uncertainty shown, never simply the lowest pH; ratio scoring numeric, balanced default passes, maxed fails). | - | Numeric readability is host; the five stations identifiable without wall text is device. |
| A-34 | P | New assertion (needs integrated tree): tabletop props at most 0.25 high and overhead ducts at least 2.3 up, from gameplay/technocopia.h in the integrated tree. Those numbers live only in the w14 copy today. | - | Four players gathered at one station without hiding controls is device. |
| A-35 | P | Existing: tests/weather_tests.cpp (Weather::exposed, rain never spawned under cover, interiors dry logic for covered areas). | M15-43 | Dry-interior logic is host; the rendered lobby and floor 6 staying dry in rain is device. |

### A7. Southbridge Street

| Item | Verdict | Host cover | b10 | Note |
| --- | --- | --- | --- | --- |
| A-36 | D | None in base. Lineup geometry lives only in the w12 copy. | - | Three sites identifiable without labels at 900p is rendered. |
| A-37 | P | Existing: tests/totality_wall_tests.cpp (beat 2 names Kai Griffiths and Ryan Gardell; beat 3 names Artifakt Studios; registry year 2017) and gameplay/public_art.h:32-36 (placeholder art only until licensed). | - | Attribution is host. See FLAG-1: the f01 "no year" clause contradicts the code, which asserts 2017. Item text needs correction. |
| A-38 | P | Existing: tests/world_tests.cpp area graph. | - | Three interactions existing is host; each independently interactable by controller is device. |
| A-39 | P | Existing: tests/world_tests.cpp clearance probes. | M15-28 | Lunch car and chimneyworks not blocking a lane or gate is host; the walk is device. |
| A-40 | P | Existing static check: read the Southbridge call site in app/src/main/cpp/native.cpp for a graphicsMode gate (none, per b10 M15-23; Canal, Portland, and Lake fall back to drawModel below mode 2). | M15-23 | Whether the scene renders correctly below mode 2 is device. If the mode cannot be set, record Blocked with the reason. |

### A8. Norwich Street

| Item | Verdict | Host cover | b10 | Note |
| --- | --- | --- | --- | --- |
| A-41 | D | None in base. Norwich geometry lives only in the w15 copy. | M15-24 | Reading as normal downtown Worcester, not a film set, is rendered. |
| A-42 | H | Existing: tests/antiquarian_society_tests.cpp:22,34 (beat 3 is Antiquarian Hall at 185 Salisbury Street; the registry fact carries 185 Salisbury Street and the 1910 hall) and gameplay/antiquarian_society.h:35 (condensed-map stand-in note). | - | Placard text is fully determined by code strings. The rendered placard display is confirmatory only. |
| A-43 | P | New assertion (needs integrated tree): file read of the film-stand text in the integrated Norwich header (w15 copy only today). | M15-24 | Reading as a temporary 2024 production notice is rendered. |
| A-44 | P | Existing: tests/street_connectivity_tests.cpp (gate graph; Norwich east gate to the Common) and tests/world_tests.cpp area graph. | M15-28 | West closed and east gate existing is host; the east gate working by controller is device. |
| A-45 | P | New assertion (needs integrated tree): south wall position (z about 4.8) against the machine shop trigger at (3,3) in the integrated Norwich header (w15 copy only today). | M15-24 | The trigger staying interactable and unswallowed is device. |

### A9. Quinsigamond Lake

| Item | Verdict | Host cover | b10 | Note |
| --- | --- | --- | --- | --- |
| A-46 | D | None in base. Lake geometry lives only in the w13 copy. | M15-27 | Lake reading as long, inland, and navigable, with the opposite shore visible, is rendered. |
| A-47 | D | None that settles legibility. Boss model wiring is snippet-only in the w04-w06 copies and uncompiled in native.cpp (b10 M15-12). | M15-12 | Boss legible in clear weather without relying on coloured water is rendered. |
| A-48 | D | None that settles legibility. | M15-12, M15-43 | Boss, water, bank, reeds, buoys, and brine deck staying readable in rain is rendered. |
| A-49 | P | Existing: tests/world_tests.cpp area graph (Quinsigamond Lake west gate to Southbridge Street). | M15-28 | The gate existing is host; visibility from the shore is device. |
| A-50 | P | New assertion (needs integrated tree): file read of the integrated lake branch confirming no water collision or walkable-water path was added. | M15-27 | The shore walk confirming the player cannot enter the water as a walkable area is device. |
| A-51 | P | New assertion: WCAG luminance contrast of the amber and red ring colours from gameplay/telegraph_ring.h against water colours, asserting amber at least 3:1. The analytic values (amber 3.81 clear / 4.81 rain, red 1.32 clear / 1.67 rain) live only in the w13 copy, not in base. | M15-11, M15-10 | Rendered-frame contrast on water, clear and rain, is device. This is the item most likely to fail. |

## Section T: telegraph and HUD readability (H 0, P 3, D 7)

| Item | Verdict | Host cover | b10 | Note |
| --- | --- | --- | --- | --- |
| T-01 | D | None that settles it. tests/display_scaling_tests.cpp covers render targets, not telegraph legibility per height. | M15-43 | Telegraphs readable at 900, 720, and 540 in a boss fight per area group is rendered. |
| T-02 | P | Existing: tests/display_scaling_tests.cpp (render targets per preset) and app/src/main/java/com/ramentime/game/controllers/GameActivity.java:665-667 (HUD text size from uiScale). | M15-16 | HUD text at window resolution is host; legibility of the 4-player HUD, health bars, and notice scroll at each height is device. |
| T-03 | D | None. No grayscale simulation exists in base; docs/qa/accessibility.md:17 says the deficiency simulations are "Not asserted here". | M15-30, M15-15 | One HUD-on screenshot per area converted to grayscale is rendered. |
| T-04 | D | None. Red-green deficiency simulation needs rendered frames. | M15-30, M15-15 | Deuteranopia and protanopia on one HUD-on screenshot per area is rendered. |
| T-05 | D | None. Tritanopia simulation needs rendered frames. | M15-30, M15-15 | Tritanopia spot check on Lake and Market screenshots is rendered. |
| T-06 | D | None in base. The peanut kit lives only in the w09 copy. | M15-30 | The one explicitly required grayscale check (Kelley top-oblique peanut) is rendered. |
| T-07 | P | New assertion: telegraph rings stay untinted while the ground is tinted (atmosphere shader patch unlanded per b10 M15-10; shipped-path night red contrast above 3.5 is a design claim, not a base assertion). | M15-10 | Night rendered red contrast is device. If the rings look tinted at night, record it as a fail. |
| T-08 | D | Host notes only that the distinguishing features are authored in code (tests/actor_pose_tests.cpp); grayscale identifiability from front and rear is rendered. | M15-16 | Each player identifiable in grayscale as well as in colour, front and rear, is rendered. |
| T-09 | D | Host notes only that the downed-player model is authored in code; visibility and distinguishability at 900p and in grayscale is rendered. | M15-16 | Downed player (5-part model, white cross, outstretched arms) vs living player is rendered. |
| T-10 | P | Existing: file read, app/src/main/java/com/ramentime/game/controllers/GameActivity.java:661-667 (uiScale persisted in the "display" prefs; 14/16/20sp; applied to HUD text size). | M15-40, M15-16 | Resizing, legibility at each size, and persistence across a relaunch are device. |

## Section F: frame time and thermal runs (H 0, P 7, D 15)

Standing host limit for the whole section: there is no presented-frame
backend in base (b10 M15-41). tests/profile_bench.cpp measures host sim
time and submission wall time, never GPU execution time or presented-frame
time. FrameTimingTest.java and the RamenProbe logcat tags measure callback
intervals and CPU wall scopes. No host number in this tree is a device FPS
result, and no P row below claims otherwise.

| Item | Verdict | Host cover | b10 | Note |
| --- | --- | --- | --- | --- |
| F-01 | D | Background only: tests/render_cost_tests.cpp (Market budgets) and tests/profile_bench.cpp (host sim). | M15-02, M15-14, M15-41 | PERF-01 Market exterior idle frame times are presented-frame device runs. |
| F-02 | D | Background only: render_cost budgets (hall 2500, counter 800). | M15-02, M15-14, M15-41 | PERF-02 Market interior and counter frame times are device runs. |
| F-03 | D | Logic only: tests/golden_rematch_tests.cpp covers phase logic, not frame time. | M15-02, M15-14 | PERF-03 Golden Phase 1 frame times are device runs. |
| F-04 | P | Existing host leg already done per f01: host sim percentiles plus determinism (tests/profile_bench.cpp deterministic digest; tests/golden_rematch_tests.cpp Phase 2 logic). | M15-02, M15-14 | PERF-04 device presented-frame run is still owed. The host leg does not substitute for it. |
| F-05 | D | Logic only: tests/golden_rematch_tests.cpp. | M15-02, M15-14 | PERF-05 Golden Phase 3 frame times are device runs. |
| F-06 | D | Host sim only: tests/cooperative_tests.cpp (60000-tick 4-player soak) is not device frame time. | M15-02, M15-14 | PERF-06 four-player Golden frame times are device runs. |
| F-07 | D | New assertion (once the scheme lands): measure the slot-0 swap cost in tests/profile_bench.cpp. The cache-slot scheme is undecided (b10 M15-05). | M15-05, M15-24 | PERF-07 gate-travel stutter and swap cost on area change are device runs. |
| F-08 | P | Existing host leg: tests/profile_bench.cpp world_traversal_100k workload plus determinism digest. PERF-08 is host-only in the base doc, not a device checkpoint. | M15-14 | The plan asks for one live device traversal loop as a supplementary record, not as the PERF-08 check. |
| F-09 | D | Logic only: tests/weather_tests.cpp covers rain behaviour, not rain frame cost. | M15-02, M15-14 | PERF-09 heavy rain outdoors (Canal, 1 then 4 players) frame times are device runs. |
| F-10 | P | Existing: tests/weather_tests.cpp (interiors dry logic). | M15-02, M15-14 | Interiors staying dry is host; frame times across the transition are device. |
| F-11 | D | Background only: render_cost budgets for the Common. | M15-02, M15-14 | PERF-11 Common frame times (1 and 4 players) are device runs. |
| F-12 | D | Logic only: tests/historical_map_tests.cpp covers map behaviour, not frame cost while open or closing. | M15-02, M15-14 | PERF-12 map-with-discoveries frame times are device runs. |
| F-13 | D | Logic only: tests/technocopia_tests.cpp covers interaction logic, not frame cost. | M15-02, M15-14 | PERF-13 floor 6 research interaction frame times are device runs. |
| F-14 | D | Logic only: tests/bowl_builder_tests.cpp covers logic, not frame cost. | M15-02, M15-14 | PERF-14 Bowl Builder four-player frame times are device runs. |
| F-15 | P | Existing: host recheck of the content block (file read of docs/qa/performance-checkpoints.md against main M13: tests/fourteen_seals_campaign_tests.cpp has 58 requires and tests/fourteen_seals_integration_tests.cpp has 42). | M15-35, M15-09 | Whether the PERF-15 blocker (11 of 14 bosses unimplemented) is stale after M3-M13 is host-verifiable. Encounter frame times are device. |
| F-16 | P | Existing: tests/susano_tests.cpp (124 requires, stages 1-5 fixture). | M15-35, M15-09 | Fixture stages are host; campaign reachability and per-stage frame times are device. Record fixture vs campaign reach. |
| F-17 | D | Logic only: tests/broth_walkers_tests.cpp covers logic, not frame cost. | M15-02, M15-14 | PERF-17 Broth Walker encounter frame times are device runs. |
| F-18 | D | Logic only: crowd behaviour is host (tests/cooperative_tests.cpp); the crowd deviates from AmbientPedestrian::step() per b10 M15-25. Frame cost in the most NPC-dense area is device. | M15-25, M15-14 | PERF-18 NPC-heavy environment frame times are device runs. |
| F-19 | P | Existing: host recheck of the content block (file read: Southbridge exists in base with tests/southbridge_npcs_tests.cpp; downtown geography is no longer missing). | M15-35 | Whether the PERF-19 blocker is stale is host-verifiable. Mural-heavy frame times are device. |
| F-20 | D | None. No soak exists on host (b10 M15-37: profile_bench is a short deterministic microbenchmark, not a soak). | M15-37, M15-02, M15-14 | PERF-20 30-minute thermal and memory soak is a device run, done last. |
| F-21 | D | None that quantifies it. Host cannot measure device profiler instrumentation cost. | M15-41 | Diagnostics-off baseline comparison (F-01 and F-06 repeats) is device work. |
| F-22 | P | Existing: tests/display_scaling_tests.cpp (Performance 720, Balanced 1080 targets) and GameActivity.java:657 (renderQuality presets). | M15-02, M15-14, M15-40 | Step-down logic is host; observing a thermal step-down, its timestamps, cool-down minutes, and HUD text at window resolution per height are device. See FLAG-3 on heights. |

## Section M: M14 playtest chain (H 0, P 19, D 0)

Every M item is P for the same structural reason: the seal, reward, XP,
liberation, Convergence, Domain, and Susano logic is host-green, and the
device fight plus device save behaviour is unproven. Host suites:
tests/fourteen_seals_campaign_tests.cpp (58 requires),
tests/fourteen_seals_integration_tests.cpp (42 requires),
tests/boss_registry_tests.cpp, tests/xp_awards_tests.cpp,
tests/golden_rematch_tests.cpp (103 requires), tests/convergence_tests.cpp,
tests/domain_wiring_tests.cpp (43 requires), tests/susano_tests.cpp (124
requires), tests/checkpoint_tests.cpp, tests/reward_save_tests.cpp,
tests/session_integration_tests.cpp. A fixture proves the mechanic from
that state, not campaign reachability (b10 M15-09).

| Item | Verdict | Host cover | b10 | Note |
| --- | --- | --- | --- | --- |
| M-01 | P | fourteen_seals campaign + integration suites (pressure seal, Kettle Warden). | M15-01, M15-09 | Defeat, seal, reward, liberation, XP on device. |
| M-02 | P | fourteen_seals suites (ledger seal, Census Hen). | M15-01, M15-09 | Same record per seal item. |
| M-03 | P | fourteen_seals suites (prism seal, Glassbeak). | M15-01, M15-09 | Same record per seal item. |
| M-04 | P | fourteen_seals suites (transit seal, Rail Conductor, M1). | M15-01, M15-09 | Same record per seal item. |
| M-05 | P | fourteen_seals suites (brine seal, Brine Matriarch, M2). | M15-01, M15-09 | Same record per seal item. |
| M-06 | P | fourteen_seals suites (axiom seal, Chalk Comb, M3). | M15-01, M15-09 | Same record per seal item. |
| M-07 | P | fourteen_seals suites (lattice seal, Lattice Bantam, M4). | M15-01, M15-09 | Same record per seal item. |
| M-08 | P | fourteen_seals suites (winter seal, Blizzard Broody, M5). | M15-01, M15-09 | Same record per seal item. |
| M-09 | P | fourteen_seals suites (harvest seal, Orchard Hen, M6). | M15-01, M15-09 | Same record per seal item. |
| M-10 | P | fourteen_seals suites (soot seal, Chimney Rooster, M7). | M15-01, M15-09 | Same record per seal item. |
| M-11 | P | fourteen_seals suites (resonance seal, Bellringer, M8). Extra host leg: file read confirming a visual cue exists for every Bellringer audio cue (audio must never be the only cue). | M15-01, M15-09, M15-15 | Record whether a visual cue exists for every audio cue used. |
| M-12 | P | fourteen_seals suites (archive seal, Archivist Chick, M9). | M15-01, M15-09 | Same record per seal item. |
| M-13 | P | fourteen_seals suites (broker seal, Broth Broker, M10). | M15-01, M15-09 | Same record per seal item. |
| M-14 | P | fourteen_seals suites (lantern seal, Lantern Fowl, M11). Confirm sealCount reaches 14 and allSealsCollected is true. | M15-01, M15-09 | Same record per seal item, plus the 14-seal completion flags. |
| M-15 | P [BOSS] | Existing: tests/golden_rematch_tests.cpp (phases 1-3). Boss-blocked sub-question: whether the renderer optimisation (cfbe49fd) and the seals are both present in the same build. The merge is unapproved (b10 M15-01, M15-21). | M15-01, M15-21 | The rematch fight itself can run on the installed build. Only the combined-presence question is Boss-blocked. See FLAG-2. |
| M-16 | P | Existing: tests/convergence_tests.cpp (ritual, seventh bowl unlocks the Domain) and tests/domain_wiring_tests.cpp. | M15-01, M15-09 | Convergence only via the M10 path. Disc appearance and sequence play are device. |
| M-17 | P | Existing: tests/domain_wiring_tests.cpp:60-70 (charge spends; spent until a new day; a new day restores one charge; the same day does not restore a spent charge). | M15-01 | Charge rules on device, including spending persisting across save and load, a new day only from restForNewDay at the counter, and the day counter never being the device wall clock. |
| M-18 | P | Existing: tests/susano_tests.cpp (stages 1-5, secret gate conditions). | M15-01, M15-12 | Susano has no new model in the w04/w05/w06 set; record what the boss visibly looks like on device. |
| M-19 | P | Existing: tests/checkpoint_tests.cpp, tests/reward_save_tests.cpp, tests/session_integration_tests.cpp (save and Continue round trip). | M15-01, M15-18 | After M-18: save, quit, relaunch, Continue. Confirm all 14 seals, the Golden result, Convergence, Domain state, and Susano result persist. |

## Section L: lifecycle, input, and cross-cutting checks (H 0, P 5, D 3)

| Item | Verdict | Host cover | b10 | Note |
| --- | --- | --- | --- | --- |
| L-01 | D | None that settles it. tests/gl_state_tests.cpp covers GL state reset and counting only, no Android surface lifecycle. docs/qa/test-matrix.md marks GL context loss BLOCKED_DEVICE_UNAVAILABLE. | M15-07 | Background and return, lock and unlock, during live play in a re-haul area. GL resources released and recreated, no crash or corrupted frame. |
| L-02 | P | Existing: tests/java/ControllerAssignmentsTest.java (assignment checks) and tests/counter_input_tests.cpp. | M15-36 | Assignment logic is host; two physical controllers staying assigned and responsive is device. |
| L-03 | P | Existing: same assignment suites (isolation logic). | M15-36 | Each controller controlling only its own player, with no input leak, is device. Conditional on four controllers being available; if not, record Blocked with the reason. |
| L-04 | P | Existing: tests/cooperative_tests.cpp (60000-tick 4-player repeatable soak) and tests/session_integration_tests.cpp. | M15-36 | Single-player and four-actor paths working in host sim is host; one fight each in the build under test is device. |
| L-05 | P | Existing: file read (no vehicle geometry builders in the base scene headers) plus tests/totality_wall_tests.cpp and gameplay/public_art.h:32-36 (original placeholder art, no reproduction permission). | M15-43 | No cars and no rights violations by eye in every area visited is device. |
| L-06 | D | None that settles it. tests/music_assets_tests.cpp covers assets existing, not physical rumble or audibility. | M15-45 | Rumble and audibility acceptance (arrival, impact, utensil sounds; loop seams, volume, focus, ducking, mute, headphones) is physical and device-only. |
| L-07 | P | Existing: tests/checkpoint_tests.cpp and tests/reward_save_tests.cpp (save paths). | M15-18 | Save timing behaviour on device. The force-kill variant is Boss-gated and is excluded from this item as written; do not run it unless Boss asks. |
| L-08 | D | None. A human enjoyment verdict has no host substitute. | M15-39 (M15-13 adjacent) | Cook a bowl, argue the debate, save the restaurant, win the Last Bowl, visit the festival, reach the shop at 2:13 AM. Record the human verdict per step. |

## Host-checkable list (H + P, 67 items)

Fully host-checkable (2): S-05, A-42.

Partially host-checkable (65), with the host leg named in the tables above:
S-02; A-04, A-05, A-08, A-09, A-10, A-12, A-16, A-17, A-18, A-20, A-22,
A-23, A-24, A-26, A-28, A-29, A-30, A-33, A-34, A-35, A-37, A-38, A-39,
A-40, A-43, A-44, A-45, A-49, A-50, A-51; T-02, T-07, T-10; F-04, F-08,
F-10, F-15, F-16, F-19, F-22; M-01, M-02, M-03, M-04, M-05, M-06, M-07,
M-08, M-09, M-10, M-11, M-12, M-13, M-14, M-15, M-16, M-17, M-18, M-19;
L-02, L-03, L-04, L-05, L-07.

Host legs that exist today in this copy (no new code needed): S-02 (APK
artifact read), S-05 (gfx-probe.py read), A-42 (antiquarian_society tests),
A-05/A-35/F-10 (weather_tests.cpp), A-09/A-10 (world.h and
historical_map.h reads), A-12/A-16/A-20/A-23/A-24/A-28/A-29/A-38/A-39/A-44/A-49
(world_tests.cpp clearance probes and area graph,
street_connectivity_tests.cpp gate graph), A-17 (scooter_tests.cpp), A-18
(stuggle_brother_tests.cpp), A-22 (convergence_tests.cpp), A-30/M-19
(session_integration_tests.cpp, checkpoint_tests.cpp,
reward_save_tests.cpp), A-33 (technocopia_tests.cpp), A-37
(totality_wall_tests.cpp, public_art.h), A-40 (native.cpp call-site read),
T-02/T-10/F-22 (display_scaling_tests.cpp, GameActivity.java uiScale and
renderQuality), F-04 (profile_bench.cpp determinism, golden_rematch_tests.cpp),
F-08 (profile_bench.cpp world_traversal_100k), F-15/F-19 (content-block
rechecks by file read), F-16 (susano_tests.cpp), M-01 to M-19 (fourteen
seals, golden rematch, convergence, domain wiring, susano, checkpoint and
reward-save suites), L-02/L-03 (ControllerAssignmentsTest.java), L-04
(cooperative_tests.cpp), L-05 (totality_wall_tests.cpp, public_art.h), L-07
(checkpoint_tests.cpp, reward_save_tests.cpp).

Host legs that are new assertions (exact check named in the tables, code
not written here): A-03 (Market prop clearance probe), A-04/A-21/A-51/T-07
(contrast and tint arithmetic from gameplay/telegraph_ring.h), A-08/A-26/A-34/
A-43/A-45/A-50 (geometry checks against the integrated scene headers, which
live only in worker copies today), F-07 (slot-0 swap cost in
profile_bench.cpp once the cache scheme lands), M-11 (visual cue for every
Bellringer audio cue, file read).

## Device-only list (49 items)

S-01, S-03, S-04, S-06; A-01, A-02, A-03, A-06, A-07, A-11, A-13, A-14,
A-15, A-19, A-21, A-25, A-27, A-31, A-32, A-36, A-41, A-46, A-47, A-48;
T-01, T-03, T-04, T-05, T-06, T-08, T-09; F-01, F-02, F-03, F-05, F-06,
F-07, F-09, F-11, F-12, F-13, F-14, F-17, F-18, F-20, F-21; L-01, L-06,
L-08.

Pattern: every A item that asks how a scene reads from the fixed oblique
camera is device-only. Every F item that asks for a presented-frame time,
a thermal reading, or a soak is device-only. Every T item that needs a
rendered screenshot (grayscale, deficiency simulation, night, player
identity, downed player) is device-only. The device-only set is where the
first real device evidence for the re-haul will come from; the host legs
above clear the logic, budgets, text, and gating underneath it, but none
of them is a substitute for a rendered frame.

## Boss-blocked list (1 item, partial)

- M-15 (P, Boss-blocked in part): the Golden rematch fight itself can run
  on the installed build, but the sub-question of whether the renderer
  optimisation (cfbe49fd) and the seals are both present in the same build
  needs the merge decision, which is Boss's (b10 M15-01, M15-21). See
  FLAG-2 for why the other 18 M items are not counted here.

Not counted as Boss-blocked, with reasons: A-10 (records the marker count
only; the 49 vs 48 decision stays open per FLAG-4), L-07 (the force-kill
variant is Boss-gated but the item as written excludes it), the F section
(it needs the integrated re-haul build, which is coordinator integration
work, not a Boss decision), and M-01 to M-14 plus M-16 to M-19 (runnable
on the installed com.ramentime.game build per f01; see FLAG-2).

## b10 backlog items with no f01 checklist item

These b10 items are not covered by any of the 116 items, so they do not
appear in the tables. Their host-checkability, for the record:

- M15-03 (HudTextChecks.java fails to compile): host-checkable. The Java
  unit-test gate cannot run green while its own compilation fails.
  f01 explicitly excludes it as a host gate, not a device item.
- M15-04 (per-character first-clear XP ledger): host-reproducible,
  Boss-blocked (save-format decision). f01 notes it in the M intro only.
- M15-08 (casting interruption, DM-09 to DM-14 not built): device-only.
- M15-17 (no sanitizer runs wired into the host build): host-checkable
  (build wiring work, no device).
- M15-20 (RTNPC v3 migration gated): Boss-blocked. Host work once ungated.
- M15-38 (folklore notes staged, not in-game): host-checkable (file and
  text verification once the notes land in-game).
- M15-42 (CMake Windows compiler ABI probe stalls): host-checkable
  (tooling limitation, no device).
- M15-46 (C++-authoritative attack descriptions refactor queued):
  host-checkable (code refactor, no device).
- M15-47 (render-cost doc check count stale, 2844 vs 3126):
  host-checkable (doc count update at integration).
- M15-48 (suite-count note unreconciled, 119 vs 121): host-checkable
  (count reconciliation from source).
- M15-49 (Harding Street photo gap): host-checkable (reference sourcing,
  no device).

## What this file does not do

- It does not run any host test, so no host leg above is claimed green in
  this copy. The suites named are the covering suites; their current pass
  state in this copy was not measured here.
- It does not verify the re-haul worker-copy code (w04-w24). New assertions
  tagged "(needs integrated tree)" cannot run until integration lands the
  scene headers in one tree.
- It does not change the f01 plan, the b10 backlog, or any release
  criterion. It triages the 116 items only.
- It does not authorise any device step, install, uninstall, or data
  clear. The device session remains Boss's hand, per the f01 plan.
