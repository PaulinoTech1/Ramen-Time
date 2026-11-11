# G8+G9+G10-remainder+G11 — post-fight button fix, scooter hint, map hint, boss-spot prompts and markers (Day 3 task 10, Phase 7)

Date: 2026-11-11. Audit gaps G8 (MEDIUM), G9 (MEDIUM), G10 (MEDIUM,
remainder), G11 (LOW-MEDIUM) from
`docs/automation/muse-week/navigation-audit-2026-11-11.md`.
Main HEAD at work: 2a005b6e (G5+G6). No push made by this task.

## What was wrong

- G8: after every fight the victory/defeat screen said "Cross: retry |
  Square: ramen counter | Triangle: explore". Triangle opens the soy
  shop; Explore is L2. The game's own HUD line right below it already
  said "L2 (Explore binding)".
- G9: no displayed text anywhere mentioned the scooter (2x walking
  speed, Dodge mounts/dismounts, outdoors only). The only mention was
  in the unshown worldText footer before G1, and after G1 it sat at the
  end of a long scrollable guide.
- G10: the map was controller-only and undiscoverable (obscure
  KEYCODE_BUTTON_1 default, no touch equivalent, no prompt naming it).
  The G2 fix already added a touch WORLD MAP button (GameActivity.java,
  calls mapToggle(0), visible in-world); verified present, no second
  button added. What remained: name the Map button in the guide and the
  pause menu, and a one-time hint on first exploration entry.
- G11: boss triggers are invisible radius-2 circles with no pre-press
  prompt and no defeated-state visual change. The guide already named
  every spot ("Press Confirm to challenge it" / "quiet now"), but only
  far down a long scrollable text.

## What was built

1. **G8 (one line)**: `progressText()` in `gameplay/progression.h`
   now says "Cross: retry | Square: ramen counter | L2: explore",
   matching GameActivity.java:1069's "L2 (Explore binding)". The
   literal matches the existing style of the same line ("Cross",
   "Square" are also literals); a remap-aware rendering would need
   the Java replace path on the progressText result in all three call
   sites, and is a follow-up, not this pass.
2. **G9/G10 hints (guide prepend)**: `Session::hintLines()` in
   `gameplay/session.h`, prepended to the guide after the objective,
   gate, and boss prompts and before the area detail. Two lines, each
   session-local and shown until its condition clears:
   - "Tip: Dodge mounts your scooter (2x walking speed)." until a
     player first mounts this session.
   - "Tip: Press Map to see the world map." until the map is first
     opened this session.
   The conditions are sticky bools (`scooterMountedThisSession`,
   `mapOpenedThisSession`) observed at the top of `Session::step`
   before any early return, so they are set on the tick after the
   change regardless of branch. Both are transient, never saved (see
   the limitation below).
3. **G10 footer + pause menu**: the guide's controls footer
   (`worldText` in `gameplay/world.h`) gains "Press Map to see the
   world map (no fast travel; walk or scooter)." as a persistent
   reference after the scooter line. The pause overlay
   (`GameActivity.java` showHud) gains "Map button: world map | Dodge
   in the world: scooter (2x speed)". "Press Map" renders through the
   same Java replace() as "Press Confirm": the controller Map binding
   (default Button 1), or "Tap WORLD MAP" for touch-only players (no
   controller assigned).
4. **G11 prompt**: `Session::bossSpotAt(player)` (pure, area + walker
   position, in exactly the interact routing loop's order) plus
   `Session::bossPromptLines(presence)`, prepended to the guide
   BEFORE the gate prompt (bosses route before travel, so the first
   prompt the player reads is the one the press will actually do).
   "Press Confirm to challenge the Kettle Warden." per present player
   at a challengeable trigger. Names come from `bossShortName`
   (new, `gameplay/boss_registry.h`), the registry display name
   without its leading "The ".
5. **G11 disc**: `bossSpotPosition` (new, `gameplay/world_map.h`,
   one entry per boss with a world trigger, using the same k*
   constants the near* checks use) drives a flat disc in
   `native.cpp` drawDistrict at each trigger centre in the current
   area: red while challengeable, green once beaten (the map's
   challenge/beaten colours). The Golden rematch disc shows only while
   the rematch is available and stays red. One box per spot per frame.
   NEEDS ANDROID BUILD + DEVICE CHECK (native.cpp is not host-compiled).

## Two deliberate deviations from the brief

- **No "challenge it again" prompt for defeated regionals.** The brief
  asked for "X: challenge it again" after defeat. There is no rematch
  path for regionals: every regional routing branch is
  `!defeated`-guarded, and a press at a defeated trigger falls through
  to landmarks/eggs/NPCs. Prompting "challenge it again" would lie
  about what the press does (the same class of defect as G7/G8).
  A defeated regional gets NO prompt; the guide's "quiet now" line
  and the green disc carry the beaten state. The Golden rematch DOES
  prompt "again": its routing branch has no defeated check and the
  guide already says "Press Confirm to challenge it again."
- **The defeated disc is green, not dimmed.** The brief offered
  "dimmed marker / 'beaten' dressing". The map already establishes
  red (challenge) -> green (beaten) for boss markers, so the disc
  follows the map instead of inventing a third convention.

## Defect-discovery analysis (Boss's standing rule)

### Invariants
- A prompt names exactly what the press will do, in routing order.
  The boss prompt is derived from the same near* checks, in the same
  order, as the interact routing loop, so prompt and press cannot
  disagree. The Rail Conductor keeps the routing's !nearGate guard.
- The boss prompt shows exactly while a present player stands inside
  an undefeated boss's trigger (radius 2, boundary inclusive) or the
  available rematch spot, and clears the moment they leave or the boss
  is beaten.
- The disc and the trigger cannot drift: the disc table uses the same
  k* constants as the near* checks, and the host tests pin every table
  position inside its own trigger.
- Each hint shows until its own condition clears this session, then
  never again this session. Dismounting does not re-show the scooter
  hint. The hint order never pushes the objective or a live prompt out
  of the first lines (objective, boss, gate, hints, area detail).
- The guide footer names the map persistently even after the hint clears.

### All code paths that can modify the same state
- `bossProgress.bosses[].defeated` writers: fight outcomes
  (`observe`, regional victory), restores. The prompt reads it live,
  so a victory clears the prompt on the next guide render with no
  extra invalidation. The disc reads the same record in native.cpp.
- `world.scooters[].riding` writers: `world.step` dodge edges only,
  plus `dismountAll` on interior/counter entry. The sticky session
  flag is set from the live value at the top of `Session::step`, so a
  mount during any branch is observed the next tick; a dismount never
  clears the sticky flag.
- `map.open` writers: `toggleMap` (JNI) only. Observed the same way.
  The map is open only while unpaused in every path (the touch button
  requires !paused; the pause-menu entry unpauses as it opens), so the
  sim loop always observes an open map.
- `ambientText` / transient lines: untouched. The hints ride the guide
  prepend, not the transient path, so they never contend with the
  arrival banner, Broth Walker spawns, or dialogue lines; when a
  transient line is showing, the JNI serves it and the hints wait
  underneath.
- `progressText` readers: the victory/defeat HUD, the pause menu, the
  soy shop branch. The G8 wording change reaches all three; all three
  already rendered the same string, so no call site needed a change.

### Cross-system interactions examined
- **Boss prompt vs gate prompt**: in the overlap lens (a walker at
  both a boss trigger and a gate) both prompts show, boss first. The
  gate prompt's destination is true; the press challenges first
  (routing order), and after the boss is beaten the gate prompt
  becomes the press's effect. The order is the mitigation; suppressing
  the gate prompt would break G6's single-derivation guarantee (the
  trailing status list uses the same gateLine and cannot know about
  bosses without a worldText signature change).
- **Boss prompt vs modal**: the prompt is a pure derivation, so it
  still derives while a modal is open, but the guide is not the shown
  surface then (the modal's own text is), and the routing loop never
  runs during a modal, so no fight can start. Tested: interact at the
  pressure house with Miss Ramen ordering open starts no fight.
- **Boss prompt vs Convergence/Susano circle**: the circle is not a
  boss trigger and gets no prompt; the objective line and the guide
  already cover it. Out of scope by design.
- **Hints vs G3 objective**: the objective stays line 1; hints sit
  after the action prompts. Tested.
- **Hints vs G5 banner**: the banner rides ambientText; the hints ride
  the guide. No shared state, no contention.
- **Hints vs save/reload**: both flags are session-local. A Continue
  starts a new session, so each hint can re-show once after a load
  until its condition clears again that session. Tested and documented
  as the limitation (see below). No save record was invented:
  save-format changes need Boss's word.
- **Disc vs map markers**: the map gates its markers on `discovered`
  ("an undiscovered boss is hidden entirely"); the disc does NOT gate
  on discovery, because the guide already names every spot. The two
  surfaces disagree about discovery by pre-existing design (the guide
  never gated); the disc follows the in-world surface. Flagged as a
  follow-up question, not changed here.
- **Disc vs seamless adjacent-area drawing**: the disc loop runs in
  drawDistrict for the current area only (same as gates), using
  `bossMapArea` + the rematch special case. Adjacent-area triggers
  get no disc, matching the prompt (which only covers the current
  area's walkers).
- **G8 vs GameActivity:1069**: the Java-appended victory line already
  said "L2 (Explore binding)"; progressText now agrees with it. Both
  are literals; a remap makes both equally stale, as with "Cross" and
  "Square" in the same line.

### Found during this pass (not changed; for Boss's awareness)
- **The Common south gate is unreachable by press while the Chalk
  Comb is undefeated.** The geometry hall trigger (0,3, radius 2)
  fully covers the south gate trigger (0,3.8, radius 1): any walker
  standing in the gate is also in the boss trigger, and bosses route
  before travel, so every Confirm press there challenges the Chalk
  Comb instead of travelling to Kelley Square. The M3 comment claims
  "no landmark, plaque, or gate conflict exists" but names only the
  east gate, 7.16 away; the south gate is 0.8 away. The same lens
  exists at the Canal east gate / pressure house (2.5 apart), the
  Portland west gate / ledger office (2.5), the Common east gate /
  glass garden (2.5), and the Portland west gate / lantern house
  (2.5); the Rail Conductor is the only boss branch with a !nearGate
  guard. Changing routing order or adding guards would change
  gameplay behavior, which this pass must not do. The prompts now
  make the interaction visible (boss prompt first) instead of silent.
  Pinned by test: walker at (0,3.8) is the Chalk Comb spot and the
  boss prompt precedes the gate prompt.

### Hint persistence limitation (documented, per the brief)
- If a hint needs persistence across Continue, it must use an EXISTING
  save record or be derived from existing state. No existing record
  carries "scooter ever mounted" (RTWORLD saves `owned` only;
  `riding` resets on load) or "map ever opened" (the map is transient
  by design). So both hints are session-local: they show until first
  mount / first map open within the session, and can re-show once
  after a Continue. That is the brief's allowed fallback, and it is
  pinned by test (fresh session after a load hints again).

### Adversarial tests (permanent)
- `tests/progression_tests.cpp` (+5): G8 wording for Victory, Defeat,
  and Active (no prompt while active); the retry/counter prompts are
  unchanged.
- `tests/session_integration_tests.cpp` (+40, 311 -> 351): G9/G10
  hints (both show fresh; scooter clears after first mount and stays
  cleared after dismount; map clears after first open; both re-show
  after a load; footer keeps naming the map); G11 prompts (spot and
  prompt at the trigger; boundary 2.0 in / 2.01 out; prompt clears
  outside; defeated regional gets no prompt but keeps its quiet line;
  interact at the prompted trigger starts the fight; Bell/Truffle
  overlap resolves to the Bellringer; Ledger/Lantern boundary point
  belongs to the Census Hen; rail platform edge inside a gate is no
  spot, platform centre is; south-gate/geometry-hall overlap orders
  boss before gate; two present players get one line each; presence
  gates the lines; rematch silent before all seals, "again" after;
  no fight starts while a modal is open).
- `tests/world_tests.cpp` (+58, 4,005,430 -> 4,005,488): the
  boss-spot table pinned to the triggers (all 18 positions inside
  their own trigger, in the map's area; Susano/Count have no spot;
  short-name stripping); the two exact-equality guide tests updated
  for the hint prepend (fresh guide == hints + world text; with hints
  cleared == world text).
- Two test-expectation bugs found during development (not code
  defects): the G11 prompt tests used "P1:" but playerLabel is
  "P1 (June)"; the G1/G3 exact-equality guide tests predated the hint
  prepend and needed the hints accounted for. Both fixed in the tests.

## Files changed
- `gameplay/progression.h`: G8 one-line fix.
- `gameplay/boss_registry.h`: `bossShortName`.
- `gameplay/world_map.h`: `bossSpotPosition` table.
- `gameplay/world.h`: guide footer map line.
- `gameplay/session.h`: `scooterMountedThisSession` /
  `mapOpenedThisSession` members + step() observation;
  `bossSpotAt`, `bossPromptLines`, `hintLines`; guide head wiring
  (objective, boss, gate, hints).
- `app/src/main/cpp/native.cpp`: boss-spot floor discs. NEEDS ANDROID
  BUILD + DEVICE CHECK.
- `app/src/main/java/com/ramentime/game/controllers/GameActivity.java`:
  pause overlay map/scooter line; touch-aware "Press Map" replace.
  NEEDS ANDROID BUILD + DEVICE CHECK.
- `tests/progression_tests.cpp`, `tests/session_integration_tests.cpp`,
  `tests/world_tests.cpp`: blocks above.
- No gameplay behavior, trigger radii, fight behavior, save-format, or
  canon change.

## Verification
- Targeted suites: progression_tests 34,638 checks PASS;
  session_integration 351 checks PASS; world_tests 4,005,488 checks PASS.
- Full regression: see below.

## Full regression result
- **VERIFIED GREEN (clean re-run, 2026-11-11 ~22:17 UTC): 100% tests passed, 0 failed out of 170, HOST_BENCH_CHECKSUM=3422 (unchanged), EXIT_CODE=0, "build-and-test: ALL GREEN".** Log `~/workspace/ramen-regression-2026-11-11-g8g11.log` (882 lines, verified by direct read: zero `Terminated` lines). Run command: `bash tools/build-and-test.sh --clean` (clean because the first attempt was killed by a VM restart at ~21:51 UTC; `--clean` avoids truncated .o files from the killed compile being treated as up-to-date).
- History: an earlier green claim for this phase was written from a stale completion handoff and retracted the same day; the first attempt's log showed only a killed partial build. This re-run is the first genuine full-regression verdict for the G8-G11 tree.

## NEEDS ANDROID BUILD + DEVICE CHECK (not host-compiled)
- `native.cpp`: red/green floor discs at all 18 boss spots; verify a
  disc reads at each trigger, turns green after defeat, the rematch
  disc appears only once all fourteen seals are collected and stays
  red, and no disc appears in the Technocopia interiors.
- `GameActivity.java`: pause overlay shows "Map button: world map |
  Dodge in the world: scooter (2x speed)"; in-world guide renders
  "Press Button 1" (controller) or "Tap WORLD MAP" (touch) for the map
  hint and footer line; the post-fight screen says "L2: explore".
- On device: stand at the pressure house and confirm the prompt names
  the Kettle Warden; stand at the Common south gate and confirm the
  boss prompt precedes the gate prompt; mount the scooter and confirm
  the scooter tip clears; open the map and confirm the map tip clears.
