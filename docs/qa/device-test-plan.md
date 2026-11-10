# Device test plan: Ramen Time visual re-haul, Pixel session

Status: PLAN ONLY. Written 2026-11-10 by worker f01 (backfill, M15 device test plan).
No code was written, built, or changed. No push, no commit. No device result
exists. Every checklist item below starts at IMPLEMENTED_UNVERIFIED.
Base: main HEAD 10db7c0f. Target device: Pixel 10 Pro XL, serial 58270DLCQ004Q8.

## Read this first

This is a session plan for Boss to run when he chooses. It schedules
nothing on his behalf. Nothing in this plan authorizes an install,
an uninstall, a data clear, or any change to the Pixel. The game on
the Pixel is the second app, package com.ramentime.game. Never
uninstall it. Never overwrite the v0.1.13 build
(com.ramentime.controllers) that is already on the Pixel. The two
apps are separate; keep them separate.

Two builds are involved, and the plan splits on that line:

- Sections M (M14 playtest chain) and L (lifecycle and input) can run
  on the merged build already installed as com.ramentime.game
  (main 10db7c0f, v0.1.0, installed 2026-11-10). No re-haul build is
  needed for those.
- Sections A (per-area visual), T (telegraph and HUD), and F
  (frame time and thermal) need the integrated re-haul build. That
  build does not exist yet: re-haul code lives only in individual
  worker copies, nothing is merged, and no re-haul APK has been
  built. Do not run sections A, T, or F against the current
  installed build and record the result as a re-haul result. The
  current build has the old box geometry in every area.

Sources for this plan: b07 round-2 QA
(docs/qa/visual-rehaul-qa-round2.md, 41 items: 20 HOST-VERIFIED,
18 IMPLEMENTED_UNVERIFIED, 3 NOT RUN, 0 device-verified), b10 M15
polish backlog (docs/qa/m15-polish-backlog.md, 49 items: P0 0,
P1 18, P2 28, P3 3, 28 need a device), b06 performance profile
(docs/visual/performance-profile.md, budgets and the measurement
procedure used in section F), docs/qa/performance-checkpoints.md
(PERF-01 through PERF-20), and docs/boss_catalog.md (seal order
and Domain rules). Host test passes quoted in this plan are
structural only (budgets, clearance, determinism, contrast
arithmetic). They are never device verification.

Camera: every visual check is from the fixed oblique camera
(tiltY 0.8, tiltZ 0.55, offsetY -1.6). Do not change the camera
to make a check pass. If a check only passes from another angle,
record it as a fail with the angle noted.

Checklist total: 116 items. S setup 6, A per-area visual 51,
T telegraph and HUD 10, F frame time and thermal 22, M M14
playtest chain 19, L lifecycle and input 8.

Recording rule per item: mark Pass, Fail, or Blocked, plus the
evidence (screenshot file name, log excerpt, or run label).
An item with no evidence is still IMPLEMENTED_UNVERIFIED, not a
pass. A Fail blocks nothing by itself; record it and keep going
unless the session cannot continue (crash, save loss, or the app
will not launch), in which case stop and record where it stopped.

## Section S: setup and pre-flight (6 items)

Do these once at the start of the session, before any play.

- [ ] S-01 Reconnect the Pixel. The Pixel has not been connected
  over adb since 2026-11-09 13:35 (M15-44). Reconnect by USB,
  unlock it, allow USB debugging, and confirm it appears in the
  device list. If Wi-Fi adb is used instead, record that and the
  connection used. Status: IMPLEMENTED_UNVERIFIED.
- [ ] S-02 Confirm the build under test. Record commit hash, APK
  path, APK SHA-256, apksigner verify result, APK size, and the
  package (com.ramentime.game for the game under test). Confirm
  the v0.1.13 controllers app is still installed and untouched.
  Never compare a run against a baseline from a different commit,
  a different render height, or a different charging state.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] S-03 Confirm the session conditions. Record device model
  (Pixel 10 Pro XL), Android version, render height (900, 720,
  or 540), graphics mode, power and charging state, battery
  level, brightness, ambient conditions, player and controller
  count, weather, and RNG seed where the game shows one.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] S-04 Confirm the save. Load Continue and confirm the
  existing save loads with seals, XP, and day count intact
  before any boss or area check. If the save does not load, stop
  here, record the failure, and do not overwrite it.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] S-05 Confirm the probe tooling. Confirm tools/gfx-probe.py
  and the in-app profiler (PROFILE button, RamenProfile logcat
  JSON) are the repo copies for the commit under test. Note the
  package-name caution in section F: b06's procedure text names
  com.ramentime.controllers for logcat capture, but the game
  under test here is com.ramentime.game. Confirm which package
  the probe build targets before running any probe command.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] S-06 Confirm the screenshot plan. Decide the evidence
  folder and the naming scheme before playing (suggested:
  one folder per section, file names with area, condition, and
  run number, for example market-clear-900-run1.png). Every
  visual item below needs at least one named screenshot.
  Status: IMPLEMENTED_UNVERIFIED.

## Section A: per-area visual checks (51 items)

Suggested traversal order, following gate geography: Market,
Canal, Kelley Square, Worcester Common, Portland Street,
Technocopia, Southbridge Street, Norwich Street, Quinsigamond
Lake. Run the areas in any order Boss prefers; the order below
is a suggestion, not a requirement. For each area, take a clean
screenshot (HUD off if the game allows it) and a HUD-on
screenshot, at 900p Balanced, then repeat the key shots at 720p
Performance and 540p thermal fallback where supported. Exteriors
need a day shot and a rain shot; take a night shot if the game
clock supports it.

### A1. Market (6 items)

Host facts: w07 scene 1776 triangles (shell 1296, props 480)
inside the 3300 area budget; w24 polish 2088 inside its own
2200 cap, but polish plus dry hall is about 2772 against the
2500 hall target (see weak spot W-02).

- [ ] A-01 Exterior entrance shot. From the default camera, the
  Market entrance reads as a market hall entrance: yellow
  awning and brick facade visible at 900p. Record the
  screenshot name. Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-02 Five stalls distinct. All five stalls are visibly
  distinct from each other at 900p, without reading labels.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-03 Counter and Mabel close shot. The counter, counter
  props, and Mabel read clearly; no prop hides a trigger, a
  gate plate, or an NPC talk spot from the oblique camera.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-04 Golden Chicken telegraph shot. During a Golden fight,
  the boss telegraph and the 4-player HUD stay readable with
  the hall and polish geometry in place, in clear weather.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-05 Rain stays outside. While it rains outside, no rain
  draw masks, puddles, or wet actors appear inside the Market
  hall. Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-06 Polish shadow check. The polish contact-shadow discs
  read as shadows, not as black slabs. They are very dark flat
  cylinders, not true translucent discs (ModelPart carries RGB
  only, no alpha), so judge them by eye and record the verdict.
  Status: IMPLEMENTED_UNVERIFIED.

### A2. Canal District (6 items)

Host facts: w08 scene 3368 triangles against a 3500 budget
(132 spare, tightest area); micro-props 356 against 400. No
lock count is asserted in the scene; the in-game marker text
still says 49 locks while the PDF says NPS reports 48 (open
decision D1, Boss's word).

- [ ] A-07 Inlay reads as inlay. The buried canal reads as a blue
  stone inlay at z=-2, not as a river and not as a road.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-08 Overlap check at (2.4,-2). Look at the crossing of
  the old blue paving strip at x=2.4 and the new inlay. Record
  whether both are visible, whether one z-fights or clips the
  other, and whether the crossing reads cleanly. See weak spot
  W-03. Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-09 Both boss entrances locatable. The pressure house
  (5,-2) and the broth lab (-5,-2) are each findable from the
  default camera without a label. Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-10 Canal marker readable. The canal marker text is
  readable from the oblique camera. Record the lock count the
  marker shows (49 or 48) without correcting it; the count
  decision is Boss's, not this session's. Status:
  IMPLEMENTED_UNVERIFIED.
- [ ] A-11 Rainy Canal shot. In heavy rain, the inlay, the two
  entrances, and any active telegraph stay readable, and the
  inlay is not confused with the old blue strip.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-12 Canal traversal. Walk the full 16 by 7.6 ground with
  no prop blocking a lane (lanes at least 2.4 clear) and no
  gate blocked. Status: IMPLEMENTED_UNVERIFIED.

### A3. Kelley Square (6 items)

Host facts: w09 scene 2576 triangles against 3800 (peanut 472,
shopfronts 1888 with 112 spare, three-decker 216). Sign gantry
posts sit 0.34 from the north gate plate, a 0.04 margin (see
weak spot W-04).

- [ ] A-13 Peanut reads instantly. The double-oval peanut
  organisation is recognised immediately from the default
  camera, with no cars anywhere in the shot. This is the one
  grayscale check the visual guide explicitly requires; take
  the grayscale version too (see T-06). Status:
  IMPLEMENTED_UNVERIFIED.
- [ ] A-14 Shopfronts distinct. Chef Empanada, Golden Pockets,
  and Shawarma storefronts are distinct from each other, and
  the KELLEY SQ. PIZZA wall sign and Coca-Cola roundel on the
  red brick mill read at 900p. Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-15 Three-decker silhouette. The three-decker with
  stacked porches reads as a Worcester three-decker, not as a
  plain box. Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-16 Gate traversal. All gates work by controller: west,
  east, and north to the Common. Record any gate that needs
  more than one attempt. Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-17 Scooter and island check. Scooters cannot clip island
  boundaries; mount and dismount on dodge still work. Ana and
  Ben at (0,0) are reachable, and the Chashu entry is
  locatable. Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-18 Stuggle Brother wander. In the afternoon (12:00 to
  17:00), Stuggle Brother's wander path is unobstructed by the
  peanut kit. Note if his straight-line walk visibly crosses
  a low island wall edge. Status: IMPLEMENTED_UNVERIFIED.

### A4. Worcester Common (6 items)

Host facts: w10 scene 3072 triangles visible against 4100
(3336 with the Convergence disc); fountain plus City Hall 1068
against 1200; 13 frozen trigger points asserted clear. The
Common is the densest area: 5 boss triggers, 4 landmark
examines, 3 plaques in one 16 by 7.6 space.

- [ ] A-19 Fountain reads. The Burnside Fountain reads as a boy
  on a turtle atop a rectangular pink-granite basin, from the
  default camera. No Burnside close-up photo exists in the
  reference pack, so judge the silhouette on its own merits
  and say so in the note. Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-20 City Hall and monuments. City Hall reads as a tall
  mass beyond the west edge; the low stone monuments, 7 trees,
  and 3 plaques (1850 convention, Burnside, Elm Park) are
  visible without hiding a trigger. Status:
  IMPLEMENTED_UNVERIFIED.
- [ ] A-21 Telegraphs on grass and paving. During a Common boss
  fight, telegraphs stay visible on both grass and paving.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-22 Convergence disc hidden until unlocked. Before
  Convergence is unlocked, no disc is visible on the Common.
  After unlocking, the disc appears with its 7 bowl seats and
  4 rim markers. Record both states with screenshots.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-23 Encounter markers unobscured. All 3 encounter
  markers and the statue are unobscured from the oblique
  camera. Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-24 Common traversal. Walk the Common with 4 players;
  no player, pedestrian, or prop hides a trigger, a plaque,
  or a boss telegraph. Status: IMPLEMENTED_UNVERIFIED.

### A5. Portland Street (5 items)

Host facts: w11 scene 2136 triangles against 3000 (Printers
1656, station 180, dressing 300). Possible Union Station
duplication: the Portland scene has its own 180-triangle Union
Station silhouette and the w16 vistas pack adds a separate
144-triangle Union Station marker for the same area.

- [ ] A-25 Printers Building reads. The 7-story Printers
  Building with steel-sash windows reads as a printing loft,
  distinct from the station vista. Status:
  IMPLEMENTED_UNVERIFIED.
- [ ] A-26 Station vista distinct. The pale terra-cotta Union
  Station silhouette (pediment, twin towers, colonnade) is
  visually distinct from the Printers block. Record whether
  two Union Station silhouettes are visible at once; if so,
  that is the duplication flag, not a pass. Status:
  IMPLEMENTED_UNVERIFIED.
- [ ] A-27 Technocopia entry obvious. The Technocopia entrance
  at 44 Portland Street is findable without guessing.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-28 Rail encounter unobstructed. The rail encounter area
  is clear of dressing, and the Rail Conductor, Census Hen,
  Union marker, and Technocopia entry are each independently
  interactable. Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-29 Portland traversal. Walk the street end to end; the
  loading bay and ledger office dressing do not block a lane
  or a gate. Status: IMPLEMENTED_UNVERIFIED.

### A6. Technocopia lobby and floor 6 (6 items)

Host facts: w14 lobby 612 triangles against 1800, props 132
against 300, floor 6 high-detail 1472 against 3000. The real
lobby layout is unverified and no floor 6 interior photo
exists; the interiors are authored spaces. No station
coordinate exists in world.h; w14 froze bench centres at
x -6,-3,0,3,6 at z=-3.

- [ ] A-30 Transition smoke. Walk entrance to lobby to floor 6
  to lobby to outside, with Save and Continue intact after.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-31 Lift findable. The lift is findable without UI
  guessing. Record how it was found (sign, shape, position).
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-32 Lobby versus floor 6. The lobby is not confused with
  floor 6; each reads as a different space. Status:
  IMPLEMENTED_UNVERIFIED.
- [ ] A-33 Five stations identifiable. The five research
  stations (electronics, fabrication, cooling, broth,
  notebook) are identifiable without wall text, and the pH
  kit and ratio chart read by numbers and tick strips, never
  by hue alone. Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-34 Four players at a station. Four players can gather
  at one station without hiding its controls; tabletop props
  (at most 0.25 high) and overhead ducts (at least 2.3 up)
  keep sight lines from the oblique camera. Status:
  IMPLEMENTED_UNVERIFIED.
- [ ] A-35 Interiors dry. During rain outside, no rain, puddle,
  or wet actor appears in the lobby or on floor 6 (PERF-10
  condition). Status: IMPLEMENTED_UNVERIFIED.

### A7. Southbridge Street (5 items)

Host facts: w12 scene 1108 triangles against 3000, the largest
headroom in the set. Mural is an original placeholder with a
rights field; no trademarked George's wording, no year, no
operating-status claim for Betty's. The w12 call site has no
graphicsMode 2 or above gate (see weak spot W-07).

- [ ] A-36 Three-site lineup. At 900p, Miss Ramen, the Totality
  wall, and Hurricane Betty's are each identifiable without
  reading labels. Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-37 Totality attribution. The Totality interaction shows
  factual attribution with original placeholder art, and no
  year is asserted anywhere in the interaction.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-38 Independent interactions. Miss Ramen, Totality, and
  Betty's are each independently interactable by controller.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-39 Southbridge traversal. Walk the street; the lunch
  car and chimneyworks do not block a lane or a gate.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-40 Low graphics mode check. If the session can set
  graphics mode below 2, visit Southbridge at that mode and
  record whether the scene renders correctly or breaks; the
  cached path has no mode gate here. If the mode cannot be
  set, record Blocked with the reason. Status:
  IMPLEMENTED_UNVERIFIED.

### A8. Norwich Street (5 items)

Host facts: w15 scene 1800 triangles with the film stand (1764
without) against 2000. The wiring snippet uses per-frame
drawModel, not the cached slot-0 variant, so Norwich is the one
scene with no cached draw path until integration decides.

- [ ] A-41 Normal street read. Norwich reads as normal downtown
  Worcester, not as a film set. Status:
  IMPLEMENTED_UNVERIFIED.
- [ ] A-42 AAS placard. The placard states the true 185 Salisbury
  Street location with the condensed-map stand-in note.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-43 Film stand reads temporary. The film stand reads as a
  temporary 2024 production notice ("Dead City ... struck. No
  set dressing remains; this is a normal street"), not as
  permanent set dressing. Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-44 West closed, east open. The west endpoint is closed
  and the east gate to the Common works. Status:
  IMPLEMENTED_UNVERIFIED.
- [ ] A-45 Facade and trigger check. The south wall at z about
  4.8 does not swallow the machine shop trigger at (3,3);
  the trigger stays interactable. Status:
  IMPLEMENTED_UNVERIFIED.

### A9. Quinsigamond Lake (6 items)

Host facts: w13 scene 1120 triangles against 2300 (water 168,
bank 700 with 100 spare, brine 252). Water animation is UV
offset only, periodic over 500 ticks. The lake branch goes
first in drawDistrict, so generic district dressing does not
run on the lake.

- [ ] A-46 Lake reads. The lake reads as long, inland, and
  navigable, with the opposite shore at z about 7.2 visible.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-47 Shore with boss, clear. In clear weather, the boss
  is legible without relying on coloured water. Take the
  shore-with-boss screenshot. Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-48 Shore with boss, rain. In rain, the boss is still
  legible, and the water, bank, reeds, buoys, and brine deck
  at the south-east corner stay readable. Status:
  IMPLEMENTED_UNVERIFIED.
- [ ] A-49 West gate visible. The west gate to Southbridge
  Street is visible from the shore. Status:
  IMPLEMENTED_UNVERIFIED.
- [ ] A-50 No water collision. The trigger stays on land; no
  water collision or physics has been added. Walk the shore
  and confirm the player cannot enter the water as a
  walkable area. Status: IMPLEMENTED_UNVERIFIED.
- [ ] A-51 Lake telegraph contrast. During a lake boss fight,
  the amber telegraph and the red execute ring are each
  readable by eye on water, in clear and in rain. See weak
  spot W-01 and section T; this is the item most likely to
  fail. Status: IMPLEMENTED_UNVERIFIED.

## Section T: telegraph and HUD readability (10 items)

Contract requirements: telegraphs and the 4-player HUD readable
from the fixed oblique camera; grayscale and red-green deficiency
checks where the contract requires them. No rendered-frame
simulation exists yet; the only contrast numbers are analytic
(Lake amber 3.81 clear and 4.81 rain, passing 3:1 including
deuteranopia; red execute ring 1.32 clear and 1.67 rain on
luminance alone). Do the checks on rendered screenshots, not on
the analytic numbers.

- [ ] T-01 Telegraphs at 900, 720, 540. In one boss fight per
  area group (Market, Common, Lake minimum), confirm boss
  telegraphs stay readable at internal render heights 900,
  720, and 540. Status: IMPLEMENTED_UNVERIFIED.
- [ ] T-02 HUD at 900, 720, 540. The 4-player HUD, health bars,
  and notice scroll stay legible at 900, 720, and 540, with
  HUD text at window resolution. Status:
  IMPLEMENTED_UNVERIFIED.
- [ ] T-03 Grayscale, all areas. Convert one HUD-on screenshot
  per area to grayscale and confirm every telegraph, health
  bar, and HUD label is still distinguishable. Any area where
  a telegraph or label becomes unreadable in grayscale fails
  (release-criteria rule). Status: IMPLEMENTED_UNVERIFIED.
- [ ] T-04 Red-green deficiency, all areas. Run a red-green
  deficiency simulation (deuteranopia and protanopia) on one
  HUD-on screenshot per area and confirm telegraphs, health
  bars, poison indicators, and Mooncake's optical interaction
  stay readable. Status: IMPLEMENTED_UNVERIFIED.
- [ ] T-05 Tritanopia spot check. Run a tritanopia simulation on
  the Lake and Market screenshots and confirm the same items
  stay readable. Status: IMPLEMENTED_UNVERIFIED.
- [ ] T-06 Kelley grayscale. The Kelley grayscale top-oblique
  screenshot: the peanut double-oval reads instantly without
  cars. This is the one grayscale check the visual guide
  explicitly requires. Status: IMPLEMENTED_UNVERIFIED.
- [ ] T-07 Night readability. At night (00:00 if the clock
  supports it), confirm red telegraph contrast stays readable.
  Design note: telegraph rings stay untinted while the ground
  is tinted; the shipped-path night red contrast is above 3.5,
  while tinting both would fall to 1.28. If the rings look
  tinted at night, record it as a fail. Status:
  IMPLEMENTED_UNVERIFIED.
- [ ] T-08 Player identity in grayscale. With 4 players, each
  player (June pale blue-white, Theo pale gold, Wren lavender,
  Sol pale green aprons; June headband, Theo cap, Wren hair,
  Sol bandana; back items spoon, towel, notebook, ladle) is
  identifiable in grayscale as well as in colour, from the
  rear view as well as the front. Status:
  IMPLEMENTED_UNVERIFIED.
- [ ] T-09 Downed player readability. A downed player (5-part
  model with white cross and outstretched arms) is visible
  and distinguishable from a living player at 900p and in
  grayscale. Status: IMPLEMENTED_UNVERIFIED.
- [ ] T-10 HUD scale setting. Change the uiScale setting (14,
  16, 20sp) and confirm HUD text resizes and stays legible at
  each size, and that the setting persists across a relaunch.
  Status: IMPLEMENTED_UNVERIFIED.

## Section F: frame time and thermal runs (22 items)

Procedure: b06 section 6, from docs/qa/performance-checkpoints.md.
Live-play runs use RamenProbe. gfx-probe render-only fixtures use
tools/gfx-probe.py. Protocol per run: 60 seconds warmup in the
area, then 120 seconds measured, then repeat 3 times per area per
condition. Conditions are separate runs: player count (1 and 4),
weather (Clear and Rain outdoors; interiors stay dry), boss
active or not, Convergence disc unlocked or not for the Common.
Record weather, boss phase, and player count separately for every
run.

Thresholds: sustained 30 FPS, 33.33 ms frame budget. P50 and P95
at or below 33.33 ms. Investigate P99 above 50 ms. Flag gaps
above 100 ms. Flag a reproducible P95 rise of 10 percent, P99
rise of 15 percent, or memory rise of 10 percent against the
scene's own baseline. Any P0 or P1 fails. Do not infer FPS from
callback cadence or from host checks: frame_callback intervals
are callback cadence, cpu_render_submission is submission wall
time, neither is GPU execution time or presented-frame time, and
no presented-frame backend exists yet.

Baseline numbers to beat or match (quoted from docs/gfx.md, not
measured by this plan): a 5-minute render-only fixture (4 player
models, phase-2 chicken, 240 eggs, simulation frozen) at 14.653
ms mean submission wall time; a 2-minute probe at 14.949 ms mean;
the pre-optimisation baseline in the same frozen counter scene
at 51.512 ms. Those are submission wall times, not GPU time and
not presented-frame time.

gfx-probe scene-index caution: in the base build,
graphicsProbeScene selects fixture scenes, not areas (0 default,
2 Market hall, 4 hall plus 4 players, 8 synthetic active combat,
10 hall plus egg scatter). The w21 proposal for one diagnostic
scene per area is NOT implemented. Until per-area probe scenes
land, do not claim a gfx-probe scene number measures a district.
Per-area measurement uses the live-play RamenProbe procedure.

RamenProbe live-play steps per run: launch normally (not the
probe intent), load Continue, walk to the target area, keep
simulation live (do not freeze it). Tap PROFILE to start a fresh
diagnostic window; long-press PROFILE resets without changing
the enabled state. Capture logcat for the whole run with tags
RamenFrame, RamenTimes, RamenGfx, RamenThermal, RamenProbe,
RamenProfile, RamenTime, AndroidRuntime:E, libc:F. Capture
dumpsys thermalservice and dumpsys meminfo at the start and end
of each run, and SurfaceFlinger latency for the game layer.
Take one screenshot per run for the readability check. Repeat
an equivalent baseline run with diagnostics OFF to quantify
instrumentation cost. Never compare charging and discharging
runs as equivalent.

Record per run (a run missing any row is incomplete, not a
pass): identity (commit, APK SHA-256, device, Android version,
render height, graphics mode, players, controllers, weather,
boss and phase, disc unlocked or not, RNG seed, battery,
charging, brightness, ambient); cpu_render_submission mean,
median, P95, P99, max, sample count; frame_callback mean,
median, P95, P99, max, count of gaps above 100 ms; draws per
frame and dynamic-upload bytes per frame; memory_jvm_heap mean
and end plus PSS from meminfo (state explicitly that JVM heap
is not total footprint); thermal status at start, max, and end;
current-HAL battery temperature and vendor virtual skin
estimate; render-height step-downs with timestamps; cool-down
minutes before any recovery step; gl_error non-zero count;
any FATAL EXCEPTION; telegraph readable in colour, grayscale,
and red-green simulation.

- [ ] F-01 PERF-01 Market exterior, idle. 1 player, clear,
  no boss. 60 s warmup, 120 s measure, 3 repeats.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] F-02 PERF-02 Market interior and counter. 1 player,
  clear, no boss. 60 s warmup, 120 s measure, 3 repeats.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] F-03 PERF-03 Golden Chicken Phase 1. 1 player, clear.
  60 s warmup, 120 s measure, 3 repeats.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] F-04 PERF-04 Golden Chicken Phase 2. Host-only to date
  (host sim percentiles plus determinism); device run owed.
  1 player, clear. 60 s warmup, 120 s measure, 3 repeats.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] F-05 PERF-05 Golden Chicken Phase 3. 1 player, clear.
  60 s warmup, 120 s measure, 3 repeats.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] F-06 PERF-06 Four-player Golden Chicken. 4 players,
  clear. 60 s warmup, 120 s measure, 3 repeats.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] F-07 PERF-07 District transition, Market to Canal.
  Record gate-travel stutter and the slot-0 cache swap cost
  on area change, if the swap scheme has landed. 3 repeats.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] F-08 PERF-08 Repeated world traversal. Host-only
  (profile_bench world workload); not a device checkpoint in
  the base doc, but record one live traversal loop on device
  for the re-haul areas and note it as a live run, not the
  host bench. Status: IMPLEMENTED_UNVERIFIED.
- [ ] F-09 PERF-09 Heavy rain outdoors. Canal in heavy rain,
  1 player, then 4 players if time allows. 60 s warmup,
  120 s measure, 3 repeats. Status: IMPLEMENTED_UNVERIFIED.
- [ ] F-10 PERF-10 Indoor transition during rain. Market hall
  and Technocopia interiors while it rains outside. Confirm
  interiors stay dry and record frame times across the
  transition. 3 repeats. Status: IMPLEMENTED_UNVERIFIED.
- [ ] F-11 PERF-11 Worcester Common. Densest area (5 bosses,
  4 examines, 3 plaques). 1 player and 4 players, clear.
  60 s warmup, 120 s measure, 3 repeats per player count.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] F-12 PERF-12 Historical map with discoveries. Open the
  map with discoveries present and record frame times while
  it is open and while closing it. 3 repeats.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] F-13 PERF-13 Technocopia research interaction. Floor 6
  research interaction, 1 player and 4 players. 60 s warmup,
  120 s measure, 3 repeats. Status: IMPLEMENTED_UNVERIFIED.
- [ ] F-14 PERF-14 Bowl Builder, four players. 4 players in
  the Bowl Builder. 60 s warmup, 120 s measure, 3 repeats.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] F-15 PERF-15 Regional boss encounter. Recheck the content
  block first: the base doc lists it BLOCKED for 11 of 14
  bosses, but that predates the Fourteen Seals M3-M13 landing
  and may be stale. Run one regional boss encounter per area
  that has one, 1 player, clear. 60 s warmup, 120 s measure,
  3 repeats. Status: IMPLEMENTED_UNVERIFIED.
- [ ] F-16 PERF-16 Susano, stages 1 through 5. Synthetic
  fixture only in the base doc; campaign reachability not
  proven. Run the fixture if it exists in the build under
  test, and record whether it was reached by campaign play
  or by fixture. 60 s warmup, 120 s measure, 3 repeats per
  stage if the fixture allows it. Status:
  IMPLEMENTED_UNVERIFIED.
- [ ] F-17 PERF-17 Broth Walker encounter. 1 player, clear.
  60 s warmup, 120 s measure, 3 repeats.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] F-18 PERF-18 NPC-heavy environment. The most NPC-dense
  area available in the build under test, 4 players if
  possible. 60 s warmup, 120 s measure, 3 repeats.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] F-19 PERF-19 Mural-heavy downtown. Recheck the content
  block first: the base doc lists it BLOCKED because downtown
  geography was missing; Southbridge now exists as a scene,
  so confirm the checkpoint is runnable before recording a
  result. 60 s warmup, 120 s measure, 3 repeats.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] F-20 PERF-20 Extended gameplay soak. 30-minute thermal
  and memory soak: continuous live play, thermal status and
  headroom recorded throughout, render-scaling fallback
  (900 to 720 to 540) live with HUD text at window
  resolution, no sustained thermal frame loss in rain
  traversal. This is the one long run; do it last.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] F-21 Diagnostics-off baseline. Repeat one F-01 run and
  one F-06 run with diagnostics OFF and compare, to quantify
  profiler instrumentation cost. Status:
  IMPLEMENTED_UNVERIFIED.
- [ ] F-22 Render-scaling fallback. Force or observe a thermal
  step-down (900 to 720, then to 540 if it occurs) and record
  the timestamps, the cool-down minutes before any recovery
  step, and whether HUD text stays at window resolution at
  each height. If no step-down occurs, record that as the
  result, not as a skipped item. Status:
  IMPLEMENTED_UNVERIFIED.

## Section M: M14 playtest chain (19 items)

This section runs on the merged build already installed as
com.ramentime.game. It is the M14 device playtest owed since
2026-11-10 (b10 M15-01, P1): 14 seals, Golden rematch,
Convergence, Domain, Susano. Host regression for the seal logic
is green; device behaviour is unproven. The merged candidate
exists; the cfbe49fd merge decision and the home-PC signing key
are separate Boss decisions and are not part of this plan.

Seal order from the registry (boss ids 0-13): pressure, ledger,
prism, transit, brine, axiom, lattice, winter, harvest, soot,
resonance, archive, broker, lantern. Bosses in that order:
Kettle Warden, Census Hen, Glassbeak, Rail Conductor (M1),
Brine Matriarch (M2), Chalk Comb (M3), Lattice Bantam (M4),
Blizzard Broody (M5), Orchard Hen (M6), Chimney Rooster (M7),
Bellringer (M8), Archivist Chick (M9), Broth Broker (M10),
Lantern Fowl (M11). M12 is integration and M13 is campaign;
both are host-tested only. Victory records defeat, liberation,
reward, the seal, and 100 XP per present player. A defeated
boss must have been encountered with bestPhase at least 1;
rewardClaimed requires defeated.

For each seal item, record: boss defeated or not, seal
recorded or not, reward claimed or not, XP paid per present
player, liberation recorded or not, and any crash or softlock.
Use the save from S-04; do not start from a fixture unless the
campaign path cannot reach the boss, and if a fixture is used,
record that plainly because a fixture proves the mechanic from
that state, not campaign reachability.

- [ ] M-01 Seal 1, pressure: Kettle Warden. Defeat, seal,
  reward, liberation, XP. Status: IMPLEMENTED_UNVERIFIED.
- [ ] M-02 Seal 2, ledger: Census Hen. Defeat, seal, reward,
  liberation, XP. Status: IMPLEMENTED_UNVERIFIED.
- [ ] M-03 Seal 3, prism: Glassbeak. Defeat, seal, reward,
  liberation, XP. Status: IMPLEMENTED_UNVERIFIED.
- [ ] M-04 Seal 4, transit: Rail Conductor (M1). Defeat, seal,
  reward, liberation, XP. Status: IMPLEMENTED_UNVERIFIED.
- [ ] M-05 Seal 5, brine: Brine Matriarch (M2). Defeat, seal,
  reward, liberation, XP. Status: IMPLEMENTED_UNVERIFIED.
- [ ] M-06 Seal 6, axiom: Chalk Comb (M3). Defeat, seal, reward,
  liberation, XP. Status: IMPLEMENTED_UNVERIFIED.
- [ ] M-07 Seal 7, lattice: Lattice Bantam (M4). Defeat, seal,
  reward, liberation, XP. Status: IMPLEMENTED_UNVERIFIED.
- [ ] M-08 Seal 8, winter: Blizzard Broody (M5). Defeat, seal,
  reward, liberation, XP. Status: IMPLEMENTED_UNVERIFIED.
- [ ] M-09 Seal 9, harvest: Orchard Hen (M6). Defeat, seal,
  reward, liberation, XP. Status: IMPLEMENTED_UNVERIFIED.
- [ ] M-10 Seal 10, soot: Chimney Rooster (M7). Defeat, seal,
  reward, liberation, XP. Status: IMPLEMENTED_UNVERIFIED.
- [ ] M-11 Seal 11, resonance: Bellringer (M8). Defeat, seal,
  reward, liberation, XP. Bellringer is audio-sensitive: audio
  must never be the only cue for its mechanic; record whether
  a visual cue exists for every audio cue used.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] M-12 Seal 12, archive: Archivist Chick (M9). Defeat,
  seal, reward, liberation, XP. Status:
  IMPLEMENTED_UNVERIFIED.
- [ ] M-13 Seal 13, broker: Broth Broker (M10). Defeat, seal,
  reward, liberation, XP. Status: IMPLEMENTED_UNVERIFIED.
- [ ] M-14 Seal 14, lantern: Lantern Fowl (M11). Defeat, seal,
  reward, liberation, XP. Confirm sealCount reaches 14 and
  allSealsCollected is true. Status: IMPLEMENTED_UNVERIFIED.
- [ ] M-15 Golden rematch. With 14 seals, fight the Golden
  Chicken rematch through phases 1-3. Record bestPhase,
  whether the renderer optimisation (cfbe49fd) and the seals
  are both present in the same build, and the frame-time
  behaviour per phase. Status: IMPLEMENTED_UNVERIFIED.
- [ ] M-16 Ramen Convergence. Reach Convergence through the
  M10 path (the only unlock route; no story, quest, or seal
  step unlocks it). Confirm the Convergence disc appears on
  the Common only after unlocking (see A-22) and that the
  Convergence sequence plays. Status: IMPLEMENTED_UNVERIFIED.
- [ ] M-17 Domain Expansion. Confirm the Domain charge rules
  on device: one party-wide charge per in-game day, never
  stacked, spending persists across save and load, a new day
  comes only from restForNewDay at the counter with no boss
  encounter and no modal open, and the day counter is
  in-game, never the device wall clock. Use Domain on the
  final Golden and record domainActivatedOnFinalGolden.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] M-18 Susano, stages 1 through 5. Fight Susano through
  all 5 stages. Record bestStage, attemptCount, and whether
  the secret gate conditions held (14 seals, Convergence,
  Domain used on the final Golden, charge consumed). Susano
  has no new model in the w04/w05/w06 set; record what the
  boss visibly looks like on device rather than assuming a
  model exists. Status: IMPLEMENTED_UNVERIFIED.
- [ ] M-19 Save and Continue after the chain. After M-18,
  save, quit, relaunch, and Continue. Confirm all 14 seals,
  the Golden result, Convergence, Domain state, and Susano
  result persist. Record any loss. Status:
  IMPLEMENTED_UNVERIFIED.

## Section L: lifecycle, input, and cross-cutting checks (8 items)

- [ ] L-01 GL context loss. Background the app and return, and
  lock and unlock the device, during live play in a re-haul
  area. Confirm all new GL resources are released and
  recreated, the scene renders correctly after return, and no
  crash or corrupted frame appears. Status:
  IMPLEMENTED_UNVERIFIED.
- [ ] L-02 Two-controller smoke. With two physical controllers,
  play one fight and one traversal per area group (Market,
  Common, Lake minimum). Confirm both controllers stay
  assigned and responsive. Status: IMPLEMENTED_UNVERIFIED.
- [ ] L-03 Four-controller isolation, if hardware is available.
  With four controllers, confirm each controls only its own
  player and no input leaks between players. If four
  controllers are not available, record Blocked with the
  reason; do not mark it a pass. Status:
  IMPLEMENTED_UNVERIFIED.
- [ ] L-04 Single-player and four-actor fixtures. Confirm the
  single-player and four-actor paths both work in the build
  under test (one fight each). Status: IMPLEMENTED_UNVERIFIED.
- [ ] L-05 No cars, no rights violations, by eye. In every area
  visited, confirm no vehicle geometry appears, and confirm
  the Totality mural is the original placeholder (no
  trademarked George's wording or exact sign graphics) and
  no year is asserted for the lunch car or neon.
  Status: IMPLEMENTED_UNVERIFIED.
- [ ] L-06 Rumble and audibility. Confirm physical rumble and
  audibility acceptance on the final build: arrival, impact,
  and utensil sounds present; music loop seams, volume,
  audio focus, ducking, and mute behaviour acceptable on
  device and on headphones if available. Status:
  IMPLEMENTED_UNVERIFIED.
- [ ] L-07 Save interruption durability. After a normal save,
  note the save timing behaviour only; do not force-kill the
  app to test interruption unless Boss explicitly asks for
  that test, because an abrupt kill before the lifecycle save
  can lose recent changes. If an interruption happens by
  accident, record exactly what was lost. Status:
  IMPLEMENTED_UNVERIFIED.
- [ ] L-08 Phase 10 enjoyment verdict. Cook a bowl, argue the
  debate, save the restaurant, win the Last Bowl, visit the
  festival, and reach the shop at 2:13 AM. Record the human
  verdict per step; this is the only item that is a judgement
  call rather than a measurement. Status:
  IMPLEMENTED_UNVERIFIED.

## Known weak spots (check these first, they are the likeliest fails)

- W-01 Red execute ring on water. Analytic contrast only, never
  a rendered frame. Amber ring 3.81 clear and 4.81 rain passes
  3:1 including deuteranopia. Red execute ring is 1.32 clear
  and 1.67 rain on luminance alone, distinguished only by RGB
  distance (0.72) and the preceding amber telegraph. A player
  who misses the amber cue, or a red-green deficiency
  simulation on a rendered frame, may still fail to read the
  execute ring on water. Items A-51, T-04, T-05. Open decision:
  accept the RGB-distance plus sequencing argument, strengthen
  the ring, or record it as a known limitation.
- W-02 Market hall density. w07 scene plus props is 1776, inside
  the 2500 hall target, but w24 polish alone is 2088, and polish
  plus dry hall is about 2772, over the 2500 target by 272.
  Every merge of polish with anything exceeds 2500. The
  coordinator options are accept the overrun or drop flat floor
  dressing (tile seams 228 plus shadow discs 240 is 468) to
  reach about 2304. Until that decision lands, watch the Market
  frame times (F-01, F-02) hardest. Items A-01 through A-06.
- W-03 Canal tight budget and overlap. Combined scene 3368
  against 3500 leaves 132 triangles, the smallest margin in the
  set. The old blue paving strip at x=2.4 and the new inlay
  cross at (2.4,-2) at slightly different heights; review the
  overlap on device. Items A-07, A-08, A-11, F-09.
- W-04 Kelley gantry margin. Sign gantry posts sit 0.34 from
  the north gate plate, a 0.04 margin over the 0.3 clearance
  rule. Shopfronts are 1888 against a 2000 budget (112 spare).
  Items A-13 through A-18.
- W-05 Common density. The densest area (5 bosses, 4 examines,
  3 plaques) with the tightest clearance audit (13 frozen
  trigger points, 2549 host checks). Fountain plus City Hall
  is 1068 against 1200 (132 spare). Watch frame times and
  occlusion hardest here. Items A-19 through A-24, F-11.
- W-06 Norwich has no cached draw path. Its snippet uses
  per-frame drawModel, not the cached slot-0 variant, pending
  a coordinator decision on revision keying for shared slot 0.
  Watch Norwich frame times and gate-travel stutter. Items
  A-41 through A-45, F-07.
- W-07 Southbridge has no graphicsMode gate. Its cached call
  site does not fall back to drawModel below mode 2, unlike
  Canal, Portland, and Lake. Generic district dressing (blue
  canal trace, Kelley marker, Copper Spoon table) still draws
  in Southbridge. Items A-36 through A-40.
- W-08 Portland Union Station duplication. The Portland scene
  has its own 180-triangle Union Station silhouette and the
  vistas pack adds a separate 144-triangle Union Station
  marker for the same area. Item A-26.
- W-09 Cache slots are 6 of 6 occupied (counter 0, wet hall 1,
  players 2-5). No slot is free for a per-area facade cache.
  The swap-into-slot-0 scheme is stated as decided in
  material_kit.h and treated as open in the harness; the
  coordinator decides at integration. If the slot count grows,
  memory must be profiled and the PERF checkpoints re-run.
  Item F-07.
- W-10 No device result exists for any of this. All 17 regional
  and pig boss models exist only as header builders with
  wiring snippets that have never been compiled inside
  native.cpp. The Golden Chicken keeps its existing model.
  Susano has no new model. The atmosphere shader patch is
  unlanded. The first device run is as likely to surface a
  wiring or integration failure as a visual one; record the
  build identity (S-02) before drawing any conclusion from a
  failure.

## Results log template (copy per session)

```
Session date: <date> / Build: <commit, APK SHA-256>
Device: Pixel 10 Pro XL 58270DLCQ004Q8 / Android: <version>
Render height: <900/720/540> / Graphics mode: <mode>
Charging: <yes/no> / Battery start-end: <% to %>
Item: <id> / Result: <Pass/Fail/Blocked> / Evidence: <file or log>
Note: <one line: what was seen, not what was expected>
```

Suggested run order for a single session: S setup, then M chain
on the installed build (it needs no re-haul build), then A and T
visual checks on the integrated re-haul build once it exists,
then F frame-time runs, then F-20 soak last, then L items that
need the session state. Split across sessions if the day does
not allow one; record the build identity per session so results
from different builds are never mixed.

## What this plan does not cover

- No P0 defect is recorded in the b10 backlog, and this plan
  invents none. A P0 found during the session (save corruption
  with data loss, startup crash, blocked campaign, serious
  invalid memory access, irrecoverable state) is recorded as a
  Fail with the evidence and the session stops at that item.
- The Canal lock count (49 in the repo and marker, 48 per NPS
  in the PDF) is an open fact decision for Boss, not a test
  item. Item A-10 records what the marker shows; it does not
  resolve the count.
- The RTNPC v3 route (Della, Ilya, Anselm) is gated on Boss's
  word. No first-slice item is in this plan.
- HudTextChecks.java fails to compile (missing
  HudText.combatCue(int, int)); that is a host unit-test gate,
  not a device item, and is not in this plan.
- The per-character first-clear XP ledger (late joiners get
  repeat-clear XP) is gated on Boss's save-format decision and
  is not a device item in this plan; note it if it is observed
  during section M.
- The work-PC uncommitted files at discard risk and the signing
  key route are Boss decisions, not test items.
```
