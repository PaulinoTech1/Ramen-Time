# G5+G6 — Area-transition feedback + gate labels and prompts (Day 3 task 10, Phase 6)

Date: 2026-11-11. Audit gaps G5 (HIGH) and G6 (MEDIUM) from
`docs/automation/muse-week/navigation-audit-2026-11-11.md`.
Main HEAD at work: b683e604 (G4). No push made by this task.

## What was wrong

- G5: `DistrictWorld::travel()` repositioned the party with no banner,
  sound, or text. GameActivity had no area-change detection; travel set
  no player event, so no haptic/audio cue fired. The player walked
  through a gate and only the scenery changed.
- G6: gates were color-coded but unlabeled, small (0.08-thick posts),
  and gave no "at gate" feedback. Travel needs an interact/fire edge
  press inside radius 1, and nothing told the player to press anything.
  The "AT GATE - Cross to travel" line existed only in the guide's
  per-player status list at the end of a long scrollable text, and it
  did not name the destination.

## What was built

1. **Arrival banner (G5)**: `Session::showArrivalBanner()` rides the
   existing transient-text path (`ambientText`, 240 ticks = 4 s). The
   `worldText` JNI already shows ambientText while its timer runs and
   falls back to the guide when it expires, so no JNI or Java change was
   needed. Line 1 is the area name; line 2 is the objective when the
   objective is in this area (the most actionable thing on arrival),
   else the area's arrival line. Travel is detected by an area change
   across the single `world.step()` call in `Session::step` (see the
   invariant below). The banner fires exactly once per travel.
2. **Arrival line, one derivation (G5)**: `areaArrivalLine(area,
   missRamenEnterable)` in `gameplay/world.h` is the first area-specific
   line of the guide. `worldText()` now calls it for each area's first
   line, and the banner calls it for the area just entered, so the
   banner and the guide cannot disagree about what is here. Only Miss
   Ramen's door state changes its area's first line. The refactor is
   byte-identical: every existing worldText quote assertion still passes.
3. **Gate prompt (G6)**: `DistrictWorld::gateDestination(player)`,
   `gatePrompt(player)`, `gateLine(player)` in `gameplay/world.h` — pure
   functions of area + walker position. The prompt reads "Press Confirm
   to travel to <destination>." ("Press Confirm", not "Cross", so
   GameActivity's existing `replace("Press Confirm", buttonLabel(...))`
   renders the player's actual Confirm binding, per the G7 fix.) The
   prompt is prepended to the guide after the objective line
   (`Session::gatePromptLines`, same `gateLine` derivation as the
   trailing per-player status list), so a player at a gate reads it
   without scrolling. It appears the moment a walker enters a trigger
   and clears the moment they leave, because the guide is re-derived
   live. The trailing status line now uses `gateLine` too, replacing
   "AT GATE - Cross to travel".
4. **3D gates (G6)**: `native.cpp` `drawDistrict` — posts thickened
   0.08 -> 0.14, plates enlarged (west/east 0.5x0.8 -> 0.6x1.0,
   north/south 0.8x0.5 -> 1.0x0.6), and a gate with a present player in
   its trigger draws bright (its side colour lightened). Occupancy is
   derived live from walker positions via `gateSide`, the same
   derivation the HUD prompt uses — no new snapshot signal. NEEDS
   ANDROID BUILD + DEVICE CHECK (native.cpp is not host-compiled).
5. **No Java change.** Both surfaces ride existing ones: the banner
   rides ambientText, the prompt rides the guide. `showHud()` already
   shows the panel when in-world text is non-empty.

## Defect-discovery analysis (Boss's standing rule)

### Invariants
- The banner fires exactly once per travel: not on every tick, not on
  re-entry without travel, not during a fight or modal, not on a
  Technocopia entry (those set their own ambient lines).
- The prompt shows exactly while a present player stands inside the
  trigger (radius 1, boundary inclusive, matching `gateSide`), and
  clears the moment they leave.
- Gate labels match the actual travel destination: the prompt, the
  status line, and the 3D highlight all read `gateSide` + `kAreas`,
  and the banner names the area `travel()` actually arrived in.
- The banner's line 2 never names a stale objective or a beaten boss:
  it is the live `explorationGoal()` (when the objective is here) or
  the live arrival line.

### All code paths that can modify the same state
- `world.area` writers: `travel()` (street gates only),
  `enterTechnocopiaLobby` / `takeElevator` / `exitTechnocopia`,
  `returnMarket`, `enter`, `loadWorld`. Only `travel()` can change the
  area inside `world.step()` — the Technocopia entries run in Session's
  interact routing loop and return before `world.step()` is reached, and
  `returnMarket`/`enter`/`loadWorld` run outside the exploring branch.
  So an area change across the single `world.step()` call site is
  exactly one travel. This is the load-bearing fact for the once-per-
  travel invariant; if a future change adds another area writer inside
  `world.step()`, the banner would fire for it too, and the test
  "the banner fires on travel" would need a companion pinning that
  writer's own feedback.
- `ambientText` / `ambientTextTicks` writers: the banner, Broth Walker
  spawns, Stuggle lines, NPC talk lines, boss-fight lines, Geno
  guidance, Miss Ramen ordering, winter, fortune, narrative. The
  banner's guard yields when a line is visibly showing
  (`!ambientText.empty() && ambientTextTicks>0`, the same condition the
  JNI uses): an encounter or dialogue line owns the tick, the banner
  does not overwrite it, and the guide still names the new area. The
  guard deliberately checks the JNI's visibility condition, not just
  non-emptiness: `genoScene.step` can leave a stale non-empty
  ambientText with ticks==0, and the banner must overwrite that.
- `gateSide` readers: travel, the prompt, the highlight, the NPC-chat
  gate guard (`!world.nearGate(i)` keeps Silas from eating travel
  presses), the Rail Conductor branch. The prompt adds no new reader
  that can consume a press: it is display-only.
- The tick-down (`ambientTextTicks>0 && --ambientTextTicks==0` clears)
  runs in the exploring branch BEFORE the routing loop and `world.step()`,
  so a banner set after `world.step()` gets its full 240 ticks.

### Cross-system interactions examined
- **Travel vs Technocopia entries**: entries set their own ambient
  lines and return before `world.step()`; the banner never fires for
  them and never overwrites their lines. Tested by the existing G4
  flows (entry/exit/elevator lines intact).
- **Travel vs modals/fights**: every modal (ordering, builder, cooking,
  chats, winter, festival, story) and every regional fight returns
  before `world.step()` is reached, so travel — and therefore the
  banner — cannot fire during one. Tested: interact at the north gate
  while Miss Ramen ordering is open neither travels nor banners.
- **Travel vs Broth Walker spawn**: the spawn roll runs before
  `world.step()` on the same tick and sets the walker line; the banner
  yields. The walker can only spawn in Norwich/Portland (eligible
  districts), so a Canal/Portland arrival can coincide with a spawn;
  the guide's Norwich line still offers the bowl after the walker line
  expires. Tested via the guard (forced ambient line on the travel tick).
- **Banner vs G3 objective line**: the banner reuses `explorationGoal()`
  when the objective is in the new area, so the banner and the guide's
  first line agree. When the objective is elsewhere, the banner shows
  the arrival line and the guide still shows the objective first.
- **Prompt vs G3 objective prepend**: the gate prompt sits AFTER the
  objective line in the guide, so the objective stays line 1 and the
  prompt is line 2. Tested: walker at a gate with a live objective
  shows objective first, prompt second. (Order pinned by the
  "prompt precedes the area detail" test plus the G3 first-line tests.)
- **Prompt vs seamless adjacent-area drawing**: gates draw for the
  current area only (S2); the player can only stand at current-area
  gates, so the highlight and the prompt always agree. Adjacent-area
  gates are never highlighted and never promptable.
- **Prompt vs map**: the map's destination is unaffected; the prompt
  names the gate's destination, which is the next hop on the map route,
  not necessarily the objective area. No conflict: the prompt answers
  "where does this gate go", the objective answers "where next".
- **Save/reload**: ambientText is transient and in no save record, so a
  load starts with no banner and the guide re-derives for the loaded
  area. Tested: save mid-banner, restore into a fresh session, no
  banner, guide correct.
- **Disconnect**: travel moves all four walkers regardless of presence,
  and the banner is session-global, so a disconnect mid-travel still
  banners and the disconnected walker's position moves with the party.
  Tested.

### Sound cue: surveyed, none fits, none added
- The existing feedback path is per-player arena events
  (`GameActivity.java:1008`, `Feedback.Event`: EggThrow, EggImpact,
  Dodge, ChargeReady, EggPickup, Cluck, PlayerDamage, PoisonPeck,
  PhoenixScream, Revived, PlayerThrown, GroundSlam, BossDefeated).
  None of them means "arrived in a new area", and travel sets no arena
  event. Reusing one (e.g. EggPickup) would mislabel the feedback.
  Adding a travel cue would need a new event bit + a new
  `Feedback.Event` value + a sound asset — new cue infrastructure, not
  a display-only fix. The banner text is the feedback in this pass; a
  future audio pass can add a dedicated arrival cue. This is the brief's
  "if one fits" condition, and none fits.

### 3D sign: not built, and why
- There is no text-in-GL path: native.cpp draws boxes only, and all
  text is Android TextViews fed by JNI strings. A 3D destination sign
  would need a text-rendering system. The HUD prompt (guide prepend)
  plus the enlarged/highlighted gate geometry covers the requirement
  with existing surfaces. If Boss wants literal 3D gate signs, that is
  a renderer task, not a G6 follow-up.

### Adversarial tests (permanent)
- `tests/world_tests.cpp` (+34 requires): every gate's destination and
  prompt (Market west/east, Kelley north, interiors none, player>=4
  none); trigger boundary (1.0 inside, 1.01 outside); arrival line for
  all 10 areas + both Miss Ramen door states; guide/guide-first-line
  agreement; prompt prepend order (before "WALKING |"); prompt clears
  on stepping away; two players at two gates get one line each with the
  right destinations; presence gates the prompt lines.
- `tests/session_integration_tests.cpp` (+22 checks, 289 -> 311):
  banner fires once on travel (area name + arrival line + 240 ticks);
  no re-fire over 60 idle ticks (ticks decay 240 -> 180); expiry after
  240 ticks (guide returns); return crossing fires its own banner;
  save/reload mid-banner (no banner survives, guide correct); a
  showing transient line survives the travel tick (banner yields);
  disconnect during travel (party travels, banner fires, disconnected
  walker moves); four players at different gates (banner names the
  travelled destination only); no travel or banner while Miss Ramen
  ordering is open.
- One test-expectation bug found during development (not a code
  defect): the presence-gating assertion checked for the bare area name
  "Canal Ramen District", which the guide's gate-direction lines always
  contain. The presence gate applies to the *prompt* ("Press Confirm
  to travel to ..."), not the gate listing. Assertion fixed to check
  the prompt string.

## Files changed
- `gameplay/world.h`: `DistrictWorld::gateDestination`,
  `gatePrompt`, `gateLine`; `areaArrivalLine` + worldText first-line
  refactor (byte-identical) + trailing per-player line via `gateLine`.
- `gameplay/session.h`: `Session::gatePromptLines`,
  `showArrivalBanner`, guide prepend (objective, then gate prompt),
  travel detection around the `world.step()` call site.
- `app/src/main/cpp/native.cpp`: gate plates/posts enlarged, live-gate
  bright highlight via `gateSide`. NEEDS ANDROID BUILD + DEVICE CHECK.
- `tests/world_tests.cpp`: G1 gate assertion updated to the new prompt
  wording; G5/G6 block (+31 requires).
- `tests/session_integration_tests.cpp`: G5/G6 flow block (+22 checks).
- No Java change. No gameplay behavior, travel-rule, save-format, or
  canon change.

## Verification
- Targeted suites: world_tests 4,005,427 checks PASS; session_integration
  311 checks PASS.
- Full regression: see below.

## Full regression result
- First full run: **100% tests passed, 0 failed out of 170**,
  **HOST_BENCH_CHECKSUM=3422** (unchanged), EXIT_CODE=0, "build-and-test:
  ALL GREEN". Log `~/workspace/ramen-regression-2026-11-11-g5g6.log`.
- One follow-up test was added after that run (objective + gate prompt
  ordering, 3 requires; it pins the combination the analysis claims:
  objective line 1, gate prompt line 2, area detail after). Targeted
  world_tests passed (4,005,430 checks, +3 exactly).
- Final full run on the final tree: **100% tests passed, 0 failed out
  of 170**, **HOST_BENCH_CHECKSUM=3422**, EXIT_CODE=0, ALL GREEN. Log
  `~/workspace/ramen-regression-2026-11-11-g5g6-final.log`.

## NEEDS ANDROID BUILD + DEVICE CHECK (not host-compiled)
- `native.cpp`: enlarged gate plates/posts + live-gate bright highlight.
- On device: walk to a gate and confirm the plate/posts read larger and
  brighten while standing in the trigger; travel and confirm the banner
  shows the area name + arrival line for ~4 s, then the guide returns;
  confirm the gate prompt names the destination at the top of the guide.
