# Navigation and objective clarity audit — Ramen Time

Date: 2026-11-11 (Day 3, task 10, Phase 1 — audit only)
Tree audited: copy of main at 27a213ab (`~/workspace/ramen-time-day3/task10`)
Method: code trace only. No source modified. `native.cpp` and `GameActivity.java` are
NOT host-compiled, so rendering/Java findings are from reading, not device verification.
No push made.

## What works

- **The opening is well guided.** Arrival pages (3 pages, `opening.h` `kArrivalStory`)
  end with "Follow the steam. Steam Lantern is still taking orders. Go inside and
  find the counter." Outside the Market the text reads "160 GREEN STREET | Walk
  through the lit center doorway", and the doorway IS drawn: a cyan floor plate at
  (0, .05, -3.5) plus a tan lintel across the top (`native.cpp` `drawOpening`,
  ~native.cpp:309). Inside, "Find the north ramen counter. South doorway: return
  outside." Near the counter: "STEAM LANTERN RAMEN / Press X to order one bowl."
- **Counter to exploration is prompted.** At the counter, when exploration is allowed,
  the HUD appends "Press L2 to leave the market." (`GameActivity.java:1042`).
  `exploreRefusalReason()` (`session.h:1127`) names the actual blocker
  ("Close the story dialogue first", "Finish the fight first", etc.).
- **Post-fight orientation exists, with one wrong button (see G8).** The victory/defeat
  screen shows "Cross: retry | Square: ramen counter | Triangle: explore"
  (`progression.h:70`) and "L2 (Explore binding) / EXPLORE DISTRICT"
  (`GameActivity.java:1069`).
- **The map is strong content.** `drawMap()` (`native.cpp:386`) shows 10 area boxes
  west to east plus the Technocopia interiors below: visited blue, unvisited dark,
  current area white marker, destination gold marker, boss markers red/green,
  historical sites amber. `mapText()` (`world_map.h:120`) lists areas, discovered
  bosses per area, cross-streets, and a route with walk/scooter times
  ("Route to X: A -> B -> C | walk 27s | scooter 14s"). No fast travel, by design.
- **Miss Ramen is visually identifiable in 3D.** The Southbridge scene draws a real
  lunch car: blue corner pillar, striped awning, cream body
  (`scenes/southbridge_scene.h:114-115`). The one destination that does not depend
  on text to be found.
- **Some boss spots have 3D dressing.** Canal pressure house model
  (`scenes/canal_scene.h:155`), Portland ledger office window/drawers
  (`scenes/portland_scene.h:192-210`).
- **Gates are color-coded in 3D.** West/east cyan, north/south amber
  (`native.cpp:484-506`).

## First-hour route trace (what the player actually experiences)

1. **New game.** Arrival pages (each needs 90 ticks / 1.5 s before Confirm works),
   then outside the Market with the doorway prompt. Door trigger is |x| < 1.2,
   z < -3.3 (`opening.h` `stepWalking`); walking through moves the whole party
   inside. No transition feedback beyond the scene change.
2. **Inside the Market.** "Find the north ramen counter." Counter trigger is
   |x| < 2.5, z < -1.5 (`nearCounter`); Confirm opens the 9-line order dialogue
   (forced four ajitama), then a 4 s unskippable entrance cinematic, then the
   Golden Chicken fight (3 phases).
3. **After the fight.** Victory/defeat screen: "Cross: retry | Square: ramen
   counter | Triangle: explore" (see G8: Triangle is wrong, Explore is L2).
   Square (Collect) opens the counter; L2 begins exploration. At the counter,
   "Press L2 to leave the market."
4. **Exploration (Market).** The HUD text panel is EMPTY and hidden (see G1).
   The player sees only the 3D scene: no area name, no gate labels, no prompts,
   no objective. Walking to a gate and pressing Confirm/fire travels the whole
   party (gate trigger radius 1 at ±6.5, 0; cross-street gates at x=0, z=±3.8).
   No arrival banner, sound, or text (see G5).
5. **Defeat path (first loss).** `openingDefeatGuidance()` (`session.h:1142`)
   fires a Geno scene: "Take the east gate to the Canal District. The pressure
   house is on the east side. Beat the Kettle Warden, level up, and return."
   `explorationGoal()` (`session.h:230`) then shows "Next:" lines in the PAUSE
   menu only (see G3) until the player reaches level 2, then goes silent.
6. **Canal / Kettle Warden.** The pressure house is an invisible radius-2 trigger
   at (5, -2) with a 3D model nearby but no marker on the trigger itself and no
   prompt before pressing (see G11). The button the text names is wrong (see G7).
7. **Beyond that.** Cooking, Mabel, Miss Ramen, the other districts, and the
   fourteen seals have no in-game objective pointing at them (see G3). The map
   can show discovered bosses, but only if the player finds and opens it (see G10),
   and it routes to Technocopia, which cannot be entered (see G4).

## Ranked gaps

### G1 — CRITICAL — The entire exploration guide is dead code: `ramen::worldText()` has no production caller
- **Location:** `gameplay/world.h` `worldText()` (~line 741, ~60 lines of per-area
  guidance); `app/src/main/cpp/native.cpp:1145` `GameActivity_worldText` JNI;
  `app/src/main/java/com/ramentime/game/controllers/GameActivity.java:573-575`
  `showHud()`, `:1030-1035` in-world HUD branch.
- **What the player sees:** nothing. The JNI returns only transient text: Geno
  lesson, active NPC chat, winter modal, or `ambientText` while its 240-tick
  (4 s) timer runs. The rest of the time it returns `""`, and `showHud()` sets
  the panel `GONE` when in-world text is empty. During normal exploration the
  player sees only the 3D scene.
- **What is lost:** the whole authored guide — gate directions with destination
  names ("West gate (left, cyan): Portland Street"), every landmark/boss/plaque
  location with compass directions, "AT GATE - Cross to travel" per-player lines,
  the controls footer ("Left stick / lower-left touch: walk. Cross/R1 / right-half
  tap at gate: move whole party. Dodge/Circle: mount or dismount your scooter"),
  and the "Square / RAMEN COUNTER: return to restaurant" line. The test suites
  assert this text extensively (`tests/world_tests.cpp` etc.) while no player
  ever sees it.
- **Proposed fix:** wire `ramen::worldText()` into the `worldText` JNI (it already
  takes the same parameters the JNI can supply) and keep the HUD panel visible
  in-world with that content, scrollable as it already is. Do this before fixing
  G7, or the newly shown text will name the wrong button.

### G2 — CRITICAL — Touch players cannot return to the counter from exploration, and cannot interact with anything in exploration
- **Location:** `GameActivity.java:596` (in-world button hiding); `:494-496`
  (touch buttons); `:557` (surface right-half tap); `:612,753` (`interacting[]`);
  `gameplay/session.h:1526` (Square-interact routing), `:1994` (counter return).
- **What the player sees:** in-world (`inWorld` is `snapshot[45]==3`, i.e.
  `world.exploring`), only D-pad, INTERACT, and NPC CHAT buttons stay visible.
  PICK UP EGGS (Collect), RAMEN COUNTER, EXPLORE DISTRICT, MARKET CAT, SOY
  SAUCES, BOWL BUILDER, REST UNTIL MORNING, CANAL MOMENT are all hidden, and
  the pause menu has no counter entry (`PauseMenu.java` entries: Resume,
  Character, Bowl Builder, Quest Journal, World Map, Settings, Controller
  Options, Return to Main Menu).
- **Consequences:**
  - Counter return from exploration requires `in[i].collect` (`session.h:1994`)
    or the hidden RAMEN COUNTER button (`openCounterRequested`). A touch-only
    player who enters exploration cannot get back to the counter: no ordering,
    no cooking, no Mabel, no rest, no soy shop. Soft-lock for progression.
  - The touch INTERACT button and the right-half surface tap both set only
    `pending[4]` (fire). `pending[9]` (interact) is set only from controller
    Confirm via `interacting[]` (`GameActivity.java:612,753` — the only
    writers). The Square-interact routing (`session.h:1526`) requires
    `in[i].interact`, so touch players cannot challenge any boss, read any
    plaque, examine any landmark, enter Miss Ramen / Hurricane Betty's, talk
    to Southbridge locals, interact with the Stuggle Brother, or offer a bowl
    to a Broth Walker. Gate travel accepts fire, so touch players can walk
    between areas but interact with nothing in them. (NPC CHAT button is a
    separate path and still works.)
- **Proposed fix:** map the touch INTERACT button and right-half tap to
  `interact` (`pending[9]` / `interacting[0]`) in addition to or instead of
  fire, keeping fire for gate travel; keep a touch Collect affordance and the
  RAMEN COUNTER button visible while in-world (or let interact open the
  counter while in the Market); add a touch MAP button (see G10).

### G3 — HIGH — No objective system after the opening; the only "Next:" line goes permanently silent
- **Location:** `gameplay/session.h:230` `explorationGoal()`;
  `app/src/main/cpp/native.cpp:1159` `placeText` JNI;
  `GameActivity.java:579` (only `placeText()` caller — the pause menu);
  `gameplay/pause_menu.h:58` `questJournalText()`; `gameplay/quests.h:15`
  `QuestDef`.
- **What the player sees:** `explorationGoal()` returns `""` when
  `progress.openingVictory` is true (and when `defeats==0`). It only covers
  the post-defeat level-up path: east gate to Canal, beat the Kettle Warden,
  "Strengthen your bowl and equipment. Retry the chicken at the Market when
  ready." After the opening victory — i.e. for the entire rest of the game —
  there is no "Next:" line at all, and the one that exists is displayed only
  in the pause menu. The Quest Journal lists discovered quest titles with a
  status word only (`[?] discovered / [*] active / [X] complete`) plus a
  "Complete: n/m" count; `QuestDef` has no location, hint, or next-step field,
  so no quest ever says where to go. There is no compass, no waypoint, no
  objective marker in 3D, and no objective ever plotted on the map (the map
  destination is manual only).
- **The campaign goal is never stated.** The fourteen seals are the campaign
  spine, but the only displayed mention of them is a 4-second `ambientText`
  AFTER the player has already collected all fourteen and pressed Square at
  the rematch spot: "The Golden Chicken has returned to the Market. Fourteen
  seals, one final rematch." (`session.h:1794`). Nothing beforehand tells the
  player the seals exist, how many there are, or where the next one is.
- **Proposed fix:** a persistent objective line in the exploration HUD (not
  pause-only), driven by campaign state: next undefeated seal boss + its area
  and compass direction, then Golden rematch, then Convergence, then Susano.
  Add a location/hint field to `QuestDef` and show it in the Quest Journal.
  Plot the current objective as the default map destination.

### G4 — HIGH — Technocopia is advertised but unreachable; the map routes to a door that never opens
- **Location:** `gameplay/world.h:653-676` (`enterTechnocopiaLobby`,
  `takeElevator`, `exitTechnocopia`); `gameplay/session.h` exploring branch
  (no Technocopia branch, no `nearTechnocopia` proximity function exists);
  `gameplay/world_map.h:56-57` (map edges), `:120` `mapText`;
  `gameplay/world.h:719` (worldText lobby directions).
- **What the player sees:** Portland Street text says "Technocopia entrance
  (44 Portland Street): Square at the building to enter the lobby." The map
  lists both interiors as destinations and `mapRoute` happily routes to them
  ("walk 1s" via the 2-unit interior edges). Dialogue (Sam, Nadia, Leo, Hana,
  Victor), scene models, and area definitions all exist.
- **What actually happens:** nothing. No production code calls
  `enterTechnocopiaLobby` / `takeElevator` / `exitTechnocopia` — the only
  callers are tests (`tests/scooter_tests.cpp`, `tests/technocopia_scene_tests.cpp`)
  and comments in `scenes/portland_scene.h` and `scenes/technocopia_scene.h`.
  There is no trigger spot and no Session interact branch, so pressing Square
  at the building does nothing.
- **Proposed fix:** add a Portland Street building trigger (with a
  `nearTechnocopia`-style proximity check) and a Session interact branch
  calling `enterTechnocopiaLobby`, plus elevator/exit branches — or remove
  Technocopia from the map and worldText until it is wired. Do not ship a map
  that routes to an unreachable destination.

### G5 — HIGH — Area transitions give zero feedback
- **Location:** `gameplay/world.h` `DistrictWorld::travel()` (repositions the
  party, sets `gateCooldown=30`, no text/sound/event); `GameActivity.java`
  (no area-change detection anywhere; travel sets no player event, so no
  haptic/audio cue fires); `native.cpp` snapshot (no area-change signal).
- **What the player sees:** the scenery changes. Nothing else. No "You are now
  in X" banner, no sound, no text. The area name exists only in `placeText()`
  (pause menu only, see G3) and on the map.
- **Proposed fix:** on `travel()`, surface a transient area banner in the HUD
  (area name + one line saying what is here, e.g. the first line of that
  area's worldText) for ~4 s, and play an existing arrival/travel cue. This
  pairs with G1: if worldText is shown, the banner can be the area header.

### G6 — MEDIUM — Gates are color-coded but unlabeled, small, and give no "at gate" feedback
- **Location:** `app/src/main/cpp/native.cpp:484-506` (gate drawing);
  `gameplay/world.h` `gateSide()` (trigger radius 1 at ±6.5, 0; cross-street
  gates at x=0, z=±3.8); `gameplay/world.h` worldText gate lines (unshown, G1).
- **What the player sees:** a cyan plate 0.5 wide x 0.8 deep with two 0.08-thick
  posts (west/east), amber for north/south, at the very edge of a 16 x 7.6
  area. No destination name anywhere in 3D. No highlight, prompt, or sound
  when standing inside the trigger. Travel requires an interact/fire edge
  press while inside radius 1, and nothing tells the player to press anything.
  The "AT GATE - Cross to travel" line exists only in the unshown worldText.
- **Proposed fix:** label each gate with its destination (3D sign or HUD
  proximity prompt, e.g. "Cross to travel to Canal District"), highlight the
  gate plate/posts while a player stands in its trigger, and show the prompt
  in the HUD. Enlarge the plate/posts slightly; the current 0.08 posts are
  easy to miss at the oblique viewpoint.

### G7 — MEDIUM — worldText names the wrong button for every Square interaction (latent until G1 is fixed)
- **Location:** `gameplay/world.h` worldText ("Square to challenge it",
  "Square to examine it", "Square to read it", "Square to enter Miss Ramen",
  etc.); `gameplay/session.h:1526` (routing requires `in[i].interact`);
  `Controllers.java:27-28` (Confirm = BUTTON_A / Cross; Collect = BUTTON_X /
  Square); `GameActivity.java:1052` (HUD: "Left stick: walk | Confirm: interact").
- **What the player sees (once G1 is fixed):** "Square to challenge it" at
  every boss trigger, landmark, plaque, and restaurant door. The game actually
  wants Confirm (Cross, BUTTON_A). Square is Collect (BUTTON_X): pressing it
  at a boss trigger does nothing (Collect only opens the counter, Market only,
  `session.h:1994`). The game's own HUD calls the button "Confirm", so
  worldText contradicts the HUD.
- **Proposed fix:** change worldText's "Square to ..." lines to "Confirm (X)
  to ..." — or better, emit "Press Confirm" and let the existing
  `replace("Press Confirm", buttonLabel(...))` in `GameActivity.java:1030`
  render the player's actual binding (including remaps).

### G8 — MEDIUM — Post-fight prompt names the wrong button for Explore (this one IS displayed)
- **Location:** `gameplay/progression.h:70` `progressText()`;
  `Controllers.java:28` (Explore = KEYCODE_BUTTON_L2; Soy sauce =
  KEYCODE_BUTTON_Y / Triangle); `GameActivity.java:1069` (victory text
  correctly says "L2 (Explore binding)").
- **What the player sees:** after every fight, "Cross: retry | Square: ramen
  counter | Triangle: explore". Triangle opens the soy shop; Explore is L2.
  A player following the prompt presses Triangle and gets the soy shop (or
  nothing, mid-fight-state), not exploration.
- **Proposed fix:** change `progressText()` to "L2: explore" — or use
  `buttonLabel(controllers.buttons.get("Explore"))` the way the HUD already
  does for Confirm/Dodge.

### G9 — MEDIUM — The scooter is undiscoverable
- **Location:** `gameplay/world.h` `DistrictWorld::step` (Dodge mounts/dismounts
  the scooter, 2x walking speed, outdoors only); `gameplay/world.h` worldText
  ("Dodge/Circle: mount or dismount your scooter (2x walking speed, outdoors
  only; no cars in Worcester)").
- **What the player sees:** nothing. No displayed text anywhere outside the
  unshown worldText mentions scooters — no opening line, no first-exploration
  hint, no pause-menu or controls note. A major navigation feature (the only
  fast travel) is findable only by pressing Dodge at random while exploring.
- **Proposed fix:** a first-time hint on entering exploration ("Dodge: ride
  your scooter, 2x speed"), plus one line in the pause menu / controls list.
  Show it once per campaign (or until first mount).

### G10 — MEDIUM — The map is good but controller-only and undiscoverable
- **Location:** `Controllers.java:27-28` (Map = KEYCODE_BUTTON_1 default);
  `GameActivity.java:762-768` (Map key handling), `:493-522` (touch buttons —
  no MAP button exists), `:582` (mapText appended when open);
  `gameplay/session.h:1103` `knownPauseFeatures()` bit 4 (map unlock:
  `bowlBuilderKnown() || world.exploring || visited != Market` — fine once
  exploring).
- **What the player sees:** nothing tells the player a map exists. The default
  Map binding is KEYCODE_BUTTON_1, an obscure generic button with no in-game
  prompt naming it and no touch equivalent. The only discoverable path is
  Pause menu → World Map, which requires opening Pause first and noticing the
  entry. Touch players have no map access at all in-world.
- **Proposed fix:** add a touch MAP button visible while in-world; name the
  Map button in the exploration HUD (once G1 lands) and in the pause menu;
  show a one-time "Press [Map] to see the world map" hint on first
  exploration entry.

### G11 — LOW-MEDIUM — Boss spots have no pre-press prompt and no defeated-state visual change
- **Location:** `gameplay/session.h:1526-1800` (Square-interact routing: boss
  triggers first, then landmarks, eggs, NPCs); `gameplay/world.h`
  `nearPressureHouse` / `nearLedgerOffice` / etc. (invisible radius-2
  triggers); `gameplay/scenes/*_scene.h` (static dressing).
- **What the player sees:** an invisible circle. Some spots have nearby 3D
  dressing, but nothing marks the exact trigger, nothing says "press X to
  challenge" before the press, and after defeat the spot looks identical —
  only the unshown worldText changes to "quiet now". A player can walk over a
  boss trigger repeatedly without ever knowing it is there.
- **Proposed fix:** a proximity prompt in the HUD ("X: challenge the Kettle
  Warden" / "X: challenge it again" after defeat), a small persistent marker
  at each trigger (e.g. a floor disc in the boss's color), and a visible state
  change on defeat (dimmed marker / "beaten" dressing).

### G12 — LOW (noting as working, with a known gap) — Miss Ramen entry works for controllers; June has no talk interaction
- Miss Ramen entry is wired (`session.h:1876` routes to
  `missRamen.interact`), the diner is visually distinct in 3D, and the
  interior ordering works. It inherits G2 (touch cannot press interact) and
  G7 (text says "Square", game wants Confirm). June having no conversational
  interaction is a known separate task from the Day 2 restaurant audit, not
  re-litigated here.

## Gaps explicitly NOT in this audit (out of scope / already known)
- G2 in the Day 2 restaurant audit (touch dodge ignored by cat menu, story
  modal, festival) — separate input issue, not navigation.
- June talk interaction and Miss Ramen 3D interior — separate tasks.
- The tray-capacity defect and controller-Dodge-at-counter defect from the
  2026-11-11 review — fixed, regression running, push pending.
- The 25-NPC and seamless-world workstreams — separate trees, not audited here.
- Frame pacing / rendering quality — Day 4/5 scope.

## Suggested Phase 2 order (implementation, after the review-fixes push lands)
1. G1 (wire worldText into the HUD) + G7 (fix its button names in the same pass,
   or the newly visible text will mislead).
2. G2 (touch interact + touch counter return) — stuck-player risk, blocks all
   touch exploration.
3. G3 (persistent objective line + QuestDef hints) — the game currently has no
   objective after the opening.
4. G4 (wire Technocopia entry or remove it from the map/text) — the map
   currently routes to an unreachable destination.
5. G5 + G6 (transition banner + gate labels/prompts) — one pass, same HUD
   surface.
6. G8 (one-line progressText fix), G9 (scooter hint), G10 (touch MAP button +
   map hint), G11 (boss-spot prompts/markers).
