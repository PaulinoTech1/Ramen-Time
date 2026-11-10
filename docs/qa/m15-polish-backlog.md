# M15 polish backlog (groundwork, docs only)

Date: 2026-11-10. Base: main HEAD 10db7c0f (b10 worker copy).

Coordinator correction (2026-11-10): M15-01 states 'the cfbe49fd merge is unapproved'. That is wrong: the merge IS done (dfe87e7e, 2026-11-09). The real blockers for the M14 device playtest are the home-PC signing key and the in-place update decision. The rest of this file is unchanged.
Scope: collect and prioritize known playtest findings, device-only gaps,
and polish candidates. No fixes implemented here, no code changed, no
release criteria changed.

Sources read in this copy: docs/fixes.md, docs/pixel-main-reconciliation.md,
docs/qa/release-criteria.md, docs/shortcomings.md, docs/qa/accessibility.md,
docs/qa/architecture.md, docs/qa/known-limitations.md,
docs/qa/performance-checkpoints.md, docs/qa/phase10-validation.md,
docs/qa/test-matrix.md, docs/qa/reports/qf-20261108-234727.md,
docs/known_issues.md, docs/nightmare-playtest-checklist.md,
docs/visual/material-kit.md, docs/historical_worcester.md,
gameplay/blackstone_canal.h, tests/java/HudTextChecks.java,
app/src/main/java/com/ramentime/game/controllers/HudText.java,
plus the coordinator log ~/workspace/ramen-time-workers/coordinator-log.md
(read-only) for the visual re-haul streams (w04-w24, b01-b12 wave 1).

Severity follows docs/qa/release-criteria.md: P0 is save corruption with
data loss, startup crash, blocked campaign, serious invalid memory access,
or irrecoverable state. P1 is a broken major mechanic, progression exploit,
stuck input, severe sustained performance failure, or significant
accessibility barrier. P2 is a localized visual defect, inconsistent
noncritical dialogue, moderate recoverable stutter, or minor
save-recovery inconsistency. P3 is cosmetic.

Status tags: IMPLEMENTED_UNVERIFIED means built and host-checked only, no
device evidence. BLOCKED_DEVICE_UNAVAILABLE means the check needs a Pixel
and none is attached to this VM. OPEN means undecided or unstarted.

## Counts

- P0: 0 recorded. No P0 defect is on file in the sources read.
- P1: 18 items.
- P2: 28 items.
- P3: 3 items.
- Total: 49 items.
- Needs a device to verify: 28 items.
- Blocked on Boss's word: 6 items (M15-01, M15-02, M15-04, M15-19,
  M15-20, M15-21).

## P1

### M15-01 M14 device playtest still owed: 14 seals, Golden rematch, Convergence, Domain, Susano
- Source: docs/pixel-main-reconciliation.md:127-133, step 5 ("Verify on
  device... Confirm the M3-M13 bosses and the renderer optimization are
  both present in the same build. Save compatibility for the merged build
  is unverified until this step passes."). Also docs/fixes.md:73 (complete
  campaign playthrough not established).
- Severity: P1. Needs device: Yes. Blocked on Boss: Yes. The merged
  candidate does not exist yet: the cfbe49fd merge is unapproved and the
  original signing key is on the home PC (see M15-21 and
  docs/pixel-main-reconciliation.md:105-123). Status:
  BLOCKED_DEVICE_UNAVAILABLE, IMPLEMENTED_UNVERIFIED for all host-side
  seal logic (M3-M13 host regression green; device behavior unproven).

### M15-02 Renderer frame times and sustained thermal acceptance unmeasured
- Source: docs/pixel-main-reconciliation.md:127-129 ("logcat for crashes
  and RamenProbe frame profiles, thermal over a sustained session
  (long-duration thermal acceptance for the renderer optimization is
  still pending)"); docs/fixes.md:73 ("measured phase-two frame-time
  improvement" not established, "no measured live FPS improvement is
  claimed"); docs/qa/performance-checkpoints.md:3-5 (30 FPS, 33.33 ms
  budget; P95/P99/memory gates).
- Severity: P1. Needs device: Yes. Blocked on Boss: Yes (gated on the
  M14 merged install from M15-01). Status: BLOCKED_DEVICE_UNAVAILABLE.
  Host numbers are callback intervals, not presented frames
  (docs/qa/known-limitations.md:9-11).

### M15-03 HudTextChecks.java fails to compile: missing HudText.combatCue(int, int)
- Source: docs/pixel-main-reconciliation.md:159-160 ("unit-test
  compilation fails because HudTextChecks.java references a missing
  HudText.combatCue(int, int). The :app:assembleDebug build passes.");
  tests/java/HudTextChecks.java:13,14,16 call HudText.combatCue; a grep
  for combatCue across app/ in this copy returns no definition, and
  app/src/main/java/com/ramentime/game/controllers/HudText.java
  (line 4, final class HudText) defines no such method.
- Severity: P1. Needs device: No. Blocked on Boss: No. The Java unit-test
  gate cannot run green while its own compilation fails; the Gradle build
  passing does not cover it.

### M15-04 Per-character first-clear XP ledger missing: late joiners get repeat-clear XP
- Source: docs/fixes.md:71 (P1 limitation, "a late-joining character's
  personal first Kettle clear can receive repeat-clear XP because the
  clear ledger is shared"); docs/shortcomings.md:157-160, section 10
  ("Standing known issue: the per-character XP ledger (P1, gated)");
  docs/qa/reports/qf-20261108-234727.md:38 (open finding: player 1
  personal first Kettle clear paid halved 50 XP).
- Severity: P1 (recorded as P1 in all three sources). Needs device: No
  (host-reproducible). Blocked on Boss: Yes. Save-format decision is
  Boss's; docs/shortcomings.md:157-160 says it "must not be implemented
  unilaterally".

### M15-05 Cache-slot scheme undecided
- Source: coordinator log, w21 entry. docs/visual/material-kit.md:176
  states the scheme as decided (one combined model per area swapped into
  slot 0 outside Market, merged into hall in Market) while the harness
  treats it OPEN per 03-scene-contract.md. Coordinator decision needed
  at integration. Also coordinator log w23: "6 cache-slot constraint
  open". Slot accounting in this copy: docs/visual/material-kit.md:176
  ("kit needs 1 slot, slot 0, of the 6 in GpuScene") and :214 (swap into
  slot 0 on gate travel; slots 2-5 stay the four players; slot 1 stays
  the wet hall, Market only).
- Severity: P1. Needs device: No (integration decision; device perf
  check follows). Blocked on Boss: No.

### M15-06 Market hall budget overrun: polish plus hall exceeds the 2500 planning target
- Source: coordinator log, w24 entry (merged polish 2088 + dry hall 684
  = about 2772 tris, OVER the 2500 hall+stalls planning target in
  03-scene-contract.md; options are accept the overrun or drop flat
  floor dressing, tile seams 228 + shadow discs 240 = 468, to reach
  about 2304) and w07 entry (Market shell 1296 + props 480 = 1776;
  combined with polish it exceeds the 2500 hall target). In-copy
  budgets: docs/visual/material-kit.md:165-169 (Market 1884/3300,
  total 12652 of 25000).
- Severity: P1. Needs device: No (budget decision; device frame check
  follows under M15-02/M15-14). Blocked on Boss: No. Coordinator decides
  at integration; if the overrun is accepted, the w21 harness
  Market-hall budget assertion must be updated to match.

### M15-07 GL context loss, asset reload, and world streaming untested
- Source: docs/qa/test-matrix.md:67 ("GL context loss + asset reload +
  world streaming | BLOCKED | BLOCKED_DEVICE_UNAVAILABLE: surface
  lifecycle is Android-only"); docs/qa/known-limitations.md:5-8
  (GL context loss unmeasured); docs/fixes.md:73 (GL-context-loss
  recovery on the physical Pixel not established).
- Severity: P1. Needs device: Yes. Blocked on Boss: No.

### M15-08 Casting interruption and local game not built (DM-09..DM-14)
- Source: docs/qa/test-matrix.md:66 ("Casting interruption + local game
  | BLOCKED | BLOCKED_DEVICE_UNAVAILABLE: no casting infrastructure;
  DM-09..DM-14 not built"); docs/fixes.md:73 (casting interruption not
  established).
- Severity: P1. Needs device: Yes. Blocked on Boss: No.

### M15-09 Complete campaign playthrough and boss reachability unproven
- Source: docs/fixes.md:73 ("Not established: complete campaign
  playthrough"); docs/qa/known-limitations.md:13-16 ("A test that
  initializes a boss at Stage 5, or grants 14 seals by construction,
  proves the mechanic works from that state. It does not prove a player
  can reach it. Campaign reachability (11 regional bosses) is still open
  work.").
- Severity: P1. Needs device: Yes (human playthrough on the Pixel).
  Blocked on Boss: No (verification is Boss's hand, not a decision
  gate). All seal and endgame suites are synthetic fixtures
  (docs/qa/test-matrix.md M12/M13 rows, HOST_TESTED).

### M15-10 Atmosphere shader patch unlanded and uncompiled
- Source: coordinator log, w20 entry. docs/atmosphere-shader-unlanded.patch
  is UNLANDED (uniforms atmosphereTint/Brightness/fogColour in gfx.h +
  game.vert lit model path only; game.frag unchanged; Vulkan
  push-constant plumbing is stream 1's decision). Design finding: telegraph
  rings stay UNTINTED while ground is tinted; both-tinted red contrast
  fell to 1.28 at 00:00, shipped-path night red contrast above 3.5.
  No device check (telegraph/HUD readability noon/dusk/night, clear/rain,
  interiors dry).
- Severity: P1. Needs device: Yes. Blocked on Boss: No.

### M15-11 Red execute ring contrast weak on water: 1.32 clear, 1.67 rain on luminance alone
- Source: coordinator log, w13 entry. Analytic WCAG + deuteranopia
  simulation in code: amber ring 3.81 clear / 4.81 rain passes 3:1
  including deuteranopia; red execute ring is weak on luminance alone
  (1.32 clear, 1.67 rain), distinguished by RGB distance (0.72) and the
  preceding amber telegraph; asserted as measured values, not a 3:1
  claim. Contrast is analytic, not a rendered-frame check.
- Severity: P1 (telegraph readability is a major combat mechanic; below
  3:1 on luminance). Needs device: Yes (rendered-frame check owed).
  Blocked on Boss: No.

### M15-12 Boss model wiring not compiled inside native.cpp; no device check for 17 models
- Source: coordinator log, w04 entry (group A: Kettle Warden, Census
  Hen, Glassbeak, Rail Conductor, Brine Matriarch; wiring snippet not
  applied or compiled in place), w05 entry (group B: Chalk Comb, Lattice
  Bantam, Blizzard Broody, Orchard Hen, Chimney Rooster; snippet only),
  w06 entry (group C: Bellringer, Archivist Chick, Broth Broker, Lantern
  Fowl, Chashu Emperor, Tonkotsu Titan, Truffle Tyrant; type-checked in
  a standalone TU only). Integration note: merge w04/w05/w06 into ONE
  drawRegionalFight dispatch chain with a single drewModel flag and a
  single fallback box. Caveats in all three: no device check (telegraph
  readability, occlusion, frame cost); MSVC cl path untested.
- Severity: P1. Needs device: Yes. Blocked on Boss: No.

### M15-13 Nightmare human verdicts open: beatability, fairness, difficulty
- Source: docs/nightmare-playtest-checklist.md, "Verdict prompts"
  (unanswered: could a highly skilled unupgraded solo player win with
  starting equipment and chicken-supplied eggs only; did every death
  have a visible telegraph and a usable counter; difficulty vs
  pre-overhaul) and "What to look for" (transition ring burst, 25
  damage on exactly the completion tick, can hit a player mid-revive or
  stunned at the burst because stunned players cannot leave it; poison
  is lethal with no solo cure by design). Bot baselines are host-only
  (docs/nightmare-calibration.md via the checklist).
- Severity: P1. Needs device: Yes (human playtest on the Pixel).
  Blocked on Boss: No.

### M15-14 PERF device checkpoints not started (17 of 20)
- Source: docs/qa/performance-checkpoints.md:22-41. NOT_STARTED (device):
  PERF-01, 02, 03, 05, 06, 07, 09, 10, 11, 12, 13, 14, 17, 18, 20.
  HOST_ONLY: PERF-04 (host sim percentiles + determinism; device
  BLOCKED) and PERF-08 (profile_bench world workload; not a device
  checkpoint). Protocol (warmup 60 s, measure 120 s, repeat 3 times)
  is defined in the same file, lines 43-48.
- Severity: P1. Needs device: Yes. Blocked on Boss: No. PERF-15, 16, 19
  are tracked separately as M15-35.

### M15-15 Accessibility device audit owed: telegraphs, health bars, poison, Mooncake, Bellringer audio
- Source: docs/qa/accessibility.md:18-20 ("Color independence (PARTIAL):
  ... Boss telegraphs, health bars, poison indicators, and Mooncake's
  optical interaction still need a device-side audit with protanopia /
  deuteranopia / tritanopia simulations"); :29-36 (device-only list,
  including "audio alternatives for sound-dependent mechanics
  (Bellringer especially: audio must never be the only cue)").
- Severity: P1. Needs device: Yes. Blocked on Boss: No.

### M15-16 Touch targets, multi-player HUD legibility, reduced motion, photosensitivity, QTE assistance
- Source: docs/qa/accessibility.md:29-36 (device-only BLOCKED list:
  touch-target sizes, aim 48dp, larger for critical combat controls;
  2-player and 4-player HUD legibility; long dialogue scrolling;
  reduced-motion behavior during boss attacks / camera zooms / weather /
  black-hole / steam; photosensitivity review of electric effects and
  Susano stage transitions; QTE timing assistance).
- Severity: P1. Needs device: Yes. Blocked on Boss: No.

### M15-17 No sanitizer runs wired into the host build
- Source: docs/qa/known-limitations.md:18-20 ("Concurrency is sampled,
  not proven. Sanitizer runs (ASan/UBSan/TSan) are not wired into the
  host build yet. One clean run does not prove a race is absent.").
  Thread-ownership audit is the current evidence
  (docs/qa/architecture.md, QF-07 section).
- Severity: P1. Needs device: No. Blocked on Boss: No.

### M15-18 Save interruption durability unmeasured
- Source: docs/qa/architecture.md, thread ownership section
  ("Save operations: persistFight() on pause; SharedPreferences apply()
  is asynchronous. Interruption durability is device-unmeasured.");
  docs/known_issues.md (multiple sections: abrupt kill before lifecycle
  save can lose recent changes; commit latency / process-death behavior
  remains device-unmeasured).
- Severity: P1. Needs device: Yes. Blocked on Boss: No.

## P2

### M15-19 Canal lock count fact conflict: repo says 49, reference PDF says NPS reports 48
- Source: coordinator log, w23 entry ("Fact conflict open: repo/Canal
  marker say 49 canal locks, PDF says NPS reports 48") and w08 entry
  ("Fact conflict NOT resolved"). In-copy position: gameplay/
  blackstone_canal.h:25-27 (nomination and contemporary reporting agree
  on October 7, 1828 and 49 locks) and docs/historical_worcester.md:
  358-360 (48 locks from one modern retelling "are not used");
  gameplay/historical_map.h:53 and gameplay/world.h:737 record 49 locks
  in-game. The PDF source (S01-S30) was not re-fetched by w23.
- Severity: P2. Needs device: No. Blocked on Boss: Yes (fact decision:
  confirm 49 or correct the game text, marker, and registry together).

### M15-20 RTNPC v3 migration gated (World.md first-slice roster route)
- Source: coordinator log, w23 entry ("RTNPC v3 gated on Boss").
  In-copy context: docs/shortcomings.md and the World first-slice
  proposal record that the roster route needs an RTNPC v3 migration
  while walk-up speakers need no save change but consequences would not
  persist across Continue.
- Severity: P2. Needs device: No. Blocked on Boss: Yes.

### M15-21 Work PC uncommitted files at discard risk; identity change is a separate decision
- Source: docs/pixel-main-reconciliation.md:136-153 ("Work PC holds an
  uncommitted working tree at HEAD c8812c3 (M7)... docs/pixel-pc-build.md
  and pixel-build.properties therefore remain on the work PC only...
  a git checkout -- . on the PC would discard them, so commit or save
  them first. The app/build.gradle.kts identity change is a separate
  decision from this document; it is not pushed here."). Also the
  signing-key route in the same file, steps 1-2: the original key is the
  home PC debug keystore and the cfbe49fd merge "is a separate owner
  decision; it has not been approved".
- Severity: P2. Needs device: No. Blocked on Boss: Yes (merge approval,
  signing-key transfer via home PC Tailscale, identity-change decision).

### M15-22 Canal inlay overlaps the old blue paving strip at (2.4, -2)
- Source: coordinator log, w08 entry ("Old blue strip and new inlay
  cross at (2.4,-2) at slightly different heights; review overlap
  before landing."). Inlay passes through trigger centres at z=-2 by
  design (flat paving, max height 0.05, exempt from bounds audit like
  existing blue paving).
- Severity: P2. Needs device: No (geometry review; device visual check
  follows under M15-29). Blocked on Boss: No.

### M15-23 Southbridge has no graphicsMode>=2 gate; generic dressing still draws there
- Source: coordinator log, w12 entry. (1) w12's call site has NO
  graphicsMode>=2 gate, unlike Canal/Portland/Lake which fall back to
  drawModel below mode 2; verify the cached path is valid in all
  graphics modes or add the fallback at integration. (2) Generic
  district dressing (blue canal trace, Kelley marker, Copper Spoon
  table) still draws in Southbridge; removing it was out of scope, now
  a cross-area integration decision for the merged drawDistrict.
- Severity: P2. Needs device: No. Blocked on Boss: No.

### M15-24 Norwich cached variant not implemented; facade-boundary exemption unconfirmed
- Source: coordinator log, w15 entry. Snippet uses per-frame drawModel,
  NOT the cached slot-0 variant; the cached variant needs a coordinator
  decision (revision keying for shared slot 0, stale-cache collision
  risk). Facade-boundary exemption needs coordinator confirmation:
  south wall at z about 4.8 is 1.65 plan units from the machine shop
  trigger (3,3); wall is outside walk bounds and has no interact, so it
  cannot swallow the trigger.
- Severity: P2. Needs device: No. Blocked on Boss: No.

### M15-25 Pedestrian crowd deviates from AmbientPedestrian::step()
- Source: coordinator log, w17 entry ("Deliberate deviation flagged:
  crowd does NOT call AmbientPedestrian::step() (it walks straight
  lines through triggers/lane); stepPedestrian reimplements the same
  pause/speed behaviour with clearance checks."). Native draw snippet
  not compiled on host (needs Android/GLES toolchain); no device draw
  check.
- Severity: P2. Needs device: Yes. Blocked on Boss: No.

### M15-26 Vistas wiring and registration not landed
- Source: coordinator log, w16 entry. Wiring snippet (native.cpp
  drawDistrict, after Market/non-Market if/else, before details loop)
  and registration (CMake, run-vistas.cmd, runner 'vistas') not applied
  here; coordinator applies. No device render check (oblique camera
  read, grayscale, red-green deficiency); no full regression.
  Dependency: vistas.h includes procedural_textures.h from the in-flight
  renderer work; confirm that header lands in the integrated tree or the
  compile fails.
- Severity: P2. Needs device: Yes. Blocked on Boss: No.

### M15-27 Lake-first drawDistrict ordering interacts with every other scene's wiring
- Source: coordinator log, w13 entry. Lake branch goes FIRST,
  immediately after the two ground boxes and before the Market if, so
  the generic non-Market else branch does NOT run on the lake. Canal
  and Portland gate inside the else branch, so the coordinator designs
  the merged drawDistrict dispatch.
- Severity: P2. Needs device: No. Blocked on Boss: No.

### M15-28 Street-kit real scene placement audit owed; no device or grayscale check
- Source: coordinator log, w19 entry ("real scene placement audit
  belongs to scene streams"; "no device check; no grayscale/red-green-
  deficiency check"). Placement helper and rules exist in
  gameplay/street_kit.h (streetValidatePlacement, radius 2.0+prop
  radius triggers, 0.3+prop radius gates, 2.4 lane clear). Awnings dip
  up to 0.3 below mount origin, place at y >= 1.1.
- Severity: P2. Needs device: Yes. Blocked on Boss: No.

### M15-29 Visual QA matrix not run; 5 reference gaps open
- Source: coordinator log, w23 entry. docs/qa/visual-rehaul-qa.md (744
  lines, w23 copy only): QA matrix adapted from PDF p.24, Pass/Fail
  blank (NOT RUN); device checklist, all 20 PERF checkpoints,
  everything IMPLEMENTED_UNVERIFIED; gaps/open decisions: 48 vs 49
  locks OPEN, 5 reference gaps, 6 cache-slot constraint open, RTNPC v3
  gated on Boss. "After" entries are contract-specified planned work,
  not verified builds. PDF sources S01-S30 not re-fetched.
- Severity: P2. Needs device: Yes. Blocked on Boss: No (the locks item
  inside it is tracked separately as M15-19).

### M15-30 No grayscale or red-green-deficiency validation across new scenes
- Source: coordinator log, w08, w11, w13, w16, w19, and w24 entries
  (each records "no grayscale/red-green-deficiency check" or "no
  device visual check" for its scene/kit). This is one shared gap,
  listed once here rather than once per stream.
- Severity: P2. Needs device: Yes. Blocked on Boss: No.

### M15-31 Floor 6 and Southbridge sub-budget sums exceed area totals
- Source: coordinator log, w21 entry ("floor 6 and Southbridge
  sub-budget sums exceed area totals (area total binds)"). Harness:
  23 per-slot budgets + 10 per-area caps (sum 30500, total binds at
  25000); synthetic area total 23988 under 25000.
- Severity: P2. Needs device: No. Blocked on Boss: No.

### M15-32 Polish shadow discs are not true translucent discs
- Source: coordinator log, w24 entry ("ModelPart carries RGB only, no
  alpha, so shadow discs are very dark flat cylinders, not true
  translucent discs; stated in header."). No grayscale/red-green-
  deficiency check; no bench placement.
- Severity: P2. Needs device: Yes (visual check). Blocked on Boss: No.

### M15-33 Render-cost synthetic totals are a standalone proof, not real geometry
- Source: coordinator log, w21 entry ("synthetic totals are a standalone
  proof, not real geometry; real scene counts wired at integration").
  Cache slots 6/6 occupied (counter 0, hall 1, players 2-5), facade
  swap decision OPEN; worst dynamic flush 7392 verts inside 8190
  scratch.
- Severity: P2. Needs device: No. Blocked on Boss: No.

### M15-34 Visual test matrix suites are naming proposals; boss A/B/C split unassigned
- Source: coordinator log, w22 entry ("other suites in matrix are naming
  proposals, not established facts; boss A/B/C split not assigned in
  matrix"). Deliverables in w22 copy only: tests/visual_test_util.h,
  tests/visual_test_util_tests.cpp (51 checks passed), docs/
  visual-test-matrix.md (18 visual suites).
- Severity: P2. Needs device: No. Blocked on Boss: No.

### M15-35 PERF-15, PERF-16, PERF-19 status needs re-check
- Source: docs/qa/performance-checkpoints.md:36-40. PERF-15 (regional
  boss encounter) is BLOCKED_CONTENT_NOT_IMPLEMENTED for 11 of 14
  bosses; PERF-16 (Susano, stages 1-5) is a SYNTHETIC fixture only,
  campaign reachability not proven; PERF-19 (mural-heavy downtown) is
  BLOCKED_CONTENT_NOT_IMPLEMENTED (downtown geography missing).
  Caveat: the PERF-15 blocker predates the Fourteen Seals M3-M13
  landing on main and may be stale; re-verify against main M13 before
  treating it as a content gap.
- Severity: P2. Needs device: Yes. Blocked on Boss: No.

### M15-36 QF matrix combinations NOT_STARTED
- Source: docs/qa/test-matrix.md:64-67. Combat + multiplayer +
  cinematics: NOT_STARTED (needs QTE + 4-player cinematic fixtures).
  Weather + district transition + rendering: NOT_STARTED (transition
  FPS is device work). Historical discovery + map + save: NOT_STARTED
  (cross-system save leg owed). Menu input + controller reassignment +
  Android resume: NOT_STARTED (device work; host part is
  qf_input_race). Equipment + synergy + boss damage is covered in part
  by progression/combat suites.
- Severity: P2. Needs device: Yes (several legs are device-only).
  Blocked on Boss: No.

### M15-37 Soak coverage is thin
- Source: docs/qa/known-limitations.md:22-24 ("No 30-minute thermal
  soak, no 500-cycle traversal soak, no extended memory-leak soak has
  run. profile_bench is a short deterministic microbenchmark, not a
  soak.").
- Severity: P2. Needs device: Yes. Blocked on Boss: No.

### M15-38 Folklore notes are staged, not in-game
- Source: docs/qa/known-limitations.md:28-29 ("The Fourteen Seals
  research briefs live outside the repo until the tree frees; in-game
  notes must be verified against sources before shipping.").
- Severity: P2. Needs device: No. Blocked on Boss: No.

### M15-39 Phase 10 human enjoyment verdict and new modal text on Pixel owed
- Source: docs/qa/phase10-validation.md:107-111 ("Human enjoyment: Not
  host-verifiable. Boss's Pixel playthrough is the verdict: cook a
  bowl, argue the debate, save the restaurant, win the Last Bowl, visit
  the festival, and reach the shop at 2:13 AM.
  IMPLEMENTED_UNVERIFIED."); :36-38 (new modals render through existing
  JNI text paths; device verification of the rendered text on the Pixel
  is owed, IMPLEMENTED_UNVERIFIED).
- Severity: P2. Needs device: Yes. Blocked on Boss: No.

### M15-40 59-float native snapshot layout and uiScale setting need device verification
- Source: docs/qa/test-matrix.md:60 ("the 59-float native snapshot
  layout is IMPLEMENTED_UNVERIFIED, Pixel only"); docs/qa/
  accessibility.md:22-28 (HUD text size now comes from a user setting,
  GameActivity uiScale, 14/16/20sp, persisted in the "display" prefs;
  "Device verification of the setting is still owed
  (IMPLEMENTED_UNVERIFIED)").
- Severity: P2. Needs device: Yes. Blocked on Boss: No.

### M15-41 No presented-frame backend; host sim time is not device time
- Source: docs/qa/known-limitations.md:9-12 ("FrameTiming and Profiler
  measure callback intervals and CPU wall scopes. A 60 Hz callback does
  not prove 60 presented frames."); docs/qa/performance-checkpoints.md:
  8-14 ("No presented-frame backend exists for the GLSurfaceView path
  yet; Perfetto / SurfaceFlinger timing must be verified against the
  actual rendering path before any FPS claim. Unavailable metrics are
  null, never zero."); docs/qa/known-limitations.md:13-14 ("Host sim
  time is not device time. PERF-04 host percentiles describe this VM's
  CPU only.").
- Severity: P2. Needs device: Yes. Blocked on Boss: No.

### M15-42 CMake Windows compiler ABI probe stalls (tooling limitation)
- Source: docs/fixes.md:73 ("CMake's stalled compiler probe is still a
  tooling limitation; 119 passing suites came from the documented
  direct MSVC runner, not a claimed successful CTest run.");
  docs/shortcomings.md section 9 (proxy failure and stalled CMake
  probe; two concurrent builds on the same build directory corrupted
  each other).
- Severity: P2. Needs device: No. Blocked on Boss: No.

### M15-43 Known-issues device-unverified UI and weather items
- Source: docs/known_issues.md (Phase 10, 11, 12, 13 sections). Still
  owed on device: rain visibility/clipping, wet/dry contrast, shelter
  canopy/cat framing, boss telegraph readability in every weather
  phase, four-player HUD/notice scroll (counter scene framing, HUD
  length with four players, six-button RAMEN COUNTER layout), cat HUD
  and seven-button action bar, touch movement/gate confirm, party
  visibility and transitions, LOD pop-in, Canal signage/blue trace,
  checkpoint/world/menu restore. No FPS/CPU/GPU/memory/thermal/power/
  latency measurements in any of those phases. Also: no new
  four-controller/rumble isolation/external-display/GPU/presentation/
  thermal/power/sustained FPS result (top of the same file).
- Severity: P2. Needs device: Yes. Blocked on Boss: No.

### M15-44 Pixel not connected over adb since 2026-11-09 13:35
- Source: docs/pixel-main-reconciliation.md:155-157 ("The Pixel is not
  currently connected to the work PC over adb (empty device list since
  2026-11-09 13:35). Reconnect it by USB, unlock it, and allow USB
  debugging before any device step.").
- Severity: P2. Needs device: Yes. Blocked on Boss: No.

### M15-45 Physical rumble and audibility acceptance
- Source: docs/fixes.md:73 ("final-build physical rumble/audibility
  acceptance" not established); docs/known_issues.md (arrival silence/
  impact/utensil SFX and audio transition refinement remain unfinished;
  music loop seams/volume/audio focus interruptions/duck/permanent-loss
  behavior/mute/headphones remain unverified).
- Severity: P2. Needs device: Yes. Blocked on Boss: No.

### M15-46 C++-authoritative attack descriptions refactor queued
- Source: docs/qa/test-matrix.md:22 (attack registry row: "Java
  attacks[] pinned by the regional_presentation tripwire;
  C++-authoritative-descriptions refactor queued (MAKE IT WORK section
  20)").
- Severity: P2. Needs device: No. Blocked on Boss: No.

## P3

### M15-47 Render-cost doc check count stale: 2844 vs 3126
- Source: coordinator log, w21 entry ("docs/visual/material-kit.md:192
  says test has 2844 checks; now 3126; update the count at
  integration."). In-copy text: docs/visual/material-kit.md:192
  ("tests/render_cost_tests.cpp (ctest render_cost, runner
  render-cost, 2844 checks)").
- Severity: P3. Needs device: No. Blocked on Boss: No.

### M15-48 Suite-count note unreconciled: 119 vs 121
- Source: docs/fixes.md:73 and the suite-count note in the same file
  (merged branch registers 121 suites in CMakeLists.txt while the 0.1.5
  record reports 119 passing; the list actually passed to
  tools/verify-native-focused.ps1 is not stored in the repo, so the two
  numbers cannot be reconciled from source alone).
- Severity: P3. Needs device: No. Blocked on Boss: No.

### M15-49 Harding Street photo gap
- Source: coordinator log, w08 entry ("Harding Street photo gap
  noted"). Canal scene provenance is otherwise recorded in
  gameplay/scenes/canal_scene.h (w08 copy only, not in this base).
- Severity: P3. Needs device: No. Blocked on Boss: No.

## What this backlog does not contain

- No P0 defect is recorded in the sources read. That is not a claim that
  no P0 exists; it is a statement about the files listed above.
- Visual re-haul stream deliverables (w04-w24) live only in their worker
  copies, not in this base copy. Items citing the coordinator log are
  integration and verification work owed at integration, not findings
  against code in this tree.
- Items whose only evidence is a host test passing are not listed as
  findings. The QF latest run (docs/qa/reports/qf-20261108-234727.md)
  is PASS_WITH_FINDINGS with exactly one open finding, the P1 in
  M15-04.
- No finding was invented. Every item cites its source file and line or
  section above. Where a source may be stale (M15-35, PERF-15), that is
  stated in the item.
