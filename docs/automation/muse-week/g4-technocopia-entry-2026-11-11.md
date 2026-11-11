# G4 — Technocopia entry wiring (Day 3 task 10, Phase 5)

Date: 2026-11-11. Audit gap G4 (HIGH): Technocopia was advertised in
worldText ("Technocopia entrance (44 Portland Street): Press Confirm at
the building to enter the lobby") and routed by the map, but unreachable.
No production code called `enterTechnocopiaLobby` / `takeElevator` /
`exitTechnocopia` (world.h:653-676); the only callers were tests. There
was no trigger spot and no Session interact branch. Dialogue (Sam, Nadia,
Leo, Hana, Victor), scene models, and area definitions all existed. The
entry is now wired; no fallback to removal was needed.

## What was built

1. **Trigger centres** (`gameplay/world.h`): `kTechnocopiaEntranceX/Z`
   (2,-4.5), `kTechnocopiaLobbyExitX/Z` (-5,0), `kTechnocopiaElevatorX/Z`
   (5,0, shared by both floors), plus `kTechnocopiaLobbyElevatorX/Z` and
   `kTechnocopiaFloor6ElevatorX/Z` aliases so the scene tests keep their
   names. Single source of truth moved to world.h: the duplicate
   definitions were removed from `gameplay/scenes/technocopia_scene.h`
   (which includes world.h), so the near* predicates and the scene can
   no longer drift apart.
2. **Proximity predicates** (`gameplay/world.h`): `nearTechnocopiaEntrance`
   (Portland Street only), `nearTechnocopiaExit` (lobby only),
   `nearTechnocopiaElevator` (lobby or floor 6), all radius 2, following
   the existing near* pattern.
3. **Session interact routing** (`gameplay/session.h`): one Technocopia
   block in the interact routing loop, placed after the Lantern Fowl boss
   branch and before the Union Station examine. Entry calls
   `enterTechnocopiaLobby`, exit calls `exitTechnocopia`, elevator calls
   `takeElevator`; each sets an ambient line and `requireRelease()`.
4. **No Java / native.cpp changes.** Drawing already handles the
   interiors (native.cpp:204-205 builds the lobby/floor-6 models;
   interiors draw only the cached Technocopia model). The guide text
   already names the entry and the lobby exit/elevator, and G2 already
   maps touch interact, so touch players enter the same way. Nothing
   here needs an Android build to verify beyond the normal device
   pass; there is nothing flagged NEEDS ANDROID BUILD + DEVICE CHECK.
5. **No save-format change.** RTWORLD 6 already persists the area;
   RTTECHNO 1 already persists the Technocopia struct. Save/reload
   inside the lobby and on floor 6 is tested below.

## Placement (the rule: new spot > 2.0 from every landmark, plaque, egg, gate, NPC trigger)

The entry centre is the doorway stoop at (2,-4.5), outside the walk
bound (z = -3.8), like the bell tower trigger (-4,4.5) on the Common:
the player stands at z = -3.8, 0.7 from the centre. Clearances from the
entry centre: Salisbury Mansion marker (2,-2) 2.50, Union Station (5,-2)
3.91, east gate (6.5,0) 6.36, lantern house (-5,-2) 7.43, rail platform
(5,2) 7.16, ledger office (-5,2) 9.55, west gate 9.62, south gate (0,3.8)
8.54. No fixed roster NPC stands on Portland Street. The (2,-3.8)
door-front spot was rejected: it is 1.8 from the Salisbury marker and
violates the rule; the stoop centre (2,-4.5) is the closest legal spot
that still covers the whole door front. The entry and Union Station
radius-2 discs overlap in a small lens around (3.5,-3.25); entry routes
first, and Union Station stays examinable from its own spot at (5,-2),
outside the entry disc. The Salisbury marker stays readable from its own
spot at (2,-2), outside the entry disc (2.50 away); the egg trigger
radius is 1.5, so the two discs overlap only in z -3.5..-2.5 at x = 2,
where entry wins and the plaque is still readable from z -2.5..-0.5.
The lobby exit (-5,0) and elevator (5,0) are 10 apart and never overlap.
The elevator clears the nearest floor 6 bench (notebook, 6,-3) by 3.16
and the nearest column (6.8,2) by 2.69. No gate guard is needed anywhere:
the nearest gate to any Technocopia trigger is 6.36 away.

## Defect-discovery analysis (Boss's standing rule)

### Invariants
- Every entry has a working exit: lobby exits to Portland Street,
  floor 6 returns by elevator. No trap state exists.
- The entry trigger never captures the Salisbury marker, Union Station,
  or any gate; the marker and the station stay usable from their own spots.
- Scooters never ride indoors: entry/elevator dismount, `validWorld`
  rejects a riding scooter inside, `pedestrianCountForArea` is 0 for both
  interiors, and `inInterior()` keeps rain outdoors.
- A save inside either interior restores to the same interior; no new
  persisted state was invented.
- The map's Portland-Lobby-Research edges (already present) now describe
  a real route instead of an unreachable destination.

### Code paths that can modify the same state
- `world.area` is written by `travel()` (street gates only; interiors
  have no gates, so `gateSide` is always 0 there), `enterTechnocopiaLobby`,
  `takeElevator`, `exitTechnocopia`, `returnMarket`, `enter`, and
  `loadWorld`. The routing block is the only new writer; it runs inside
  the exploring branch, after every modal early-return in `Session::step`,
  so an open modal (builder, cooking, chat, fortune, shop) can never
  coincide with an entry press.
- `world.walkers` are repositioned by the same functions. Entry spawns at
  x = -5 (inside the exit trigger) and the elevator spawns at x = 5
  (inside the elevator trigger); this is the frozen scene design, and
  `requireRelease()` makes the entering press unable to fire the exit or
  elevator, so a second deliberate press is needed to turn straight
  around. The elevator therefore toggles floors on repeated presses; that
  is the only interactable in the interiors (the pH/ratio mini-games have
  no interact trigger; their quests advance through dialogue), so
  ping-pong is the correct behaviour, not a trap.
- `technocopia.discovered` is written only by the per-tick Research
  branch (`session.h`: if area is Research, discover + engineer memory
  line). The lobby entry deliberately does not set it: nothing gates on
  it except save/load, and Research sets it on arrival. No new writer.
- `explorationGoal()` / `firstGateDirection()` are unchanged. From inside
  an interior, `firstGateDirection` returns "" (the interior def has no
  gates), so the objective line falls back to "Travel to X."; the lobby
  guide line below it already says "Exit to Portland Street (left)".
  Deliberately left alone: G3 scope, and the guide already answers it.
- `refresh()` is per-area chunk based; interiors load only their own
  chunks. The seamless adjacent-area loading does not apply (interiors
  have no neighbours).

### Adversarial sequences tested (permanent tests)
- Entry/exit/elevator round trips, repeated 3 elevator toggles, all with
  `validWorld` holding (world_tests + session_integration_tests).
- Save/reload inside the lobby and on floor 6 via `saveWorld` /
  `restoreWorldState` (RTWORLD 6, no format change). Found during
  testing: `loadWorld` ends with `requireRelease()`, so the first
  interact press after a restore is swallowed; one idle step clears it,
  exactly as after entering an area. Intended input-hold behaviour, not
  a defect; the tests now step idle once after each restore.
- Disconnect mid-elevator (player 1 disconnected, player 0 presses):
  the whole party still rides; the disconnected walker's position moves.
- Fire (not interact) at the doorway does nothing; entry requires
  Confirm/interact like every other interaction.
- Open modal (bowl builder) consumes the press: no entry while a modal
  is open, because step() never reaches the exploring branch.
- Routing precedence: the Salisbury marker reads from (2,-2) without
  entering; entry wins in the Union Station overlap lens (3.5,-3.25);
  Union Station still examines from (5,-2).
- World-level guards: entry/elevator/exit refuse when not exploring;
  no gate travel fires inside the lobby.
- Portland prop clearance: no footprint other than the facade, the stoop,
  and the flat north sidewalk comes within 2 of the entry centre. Found
  during testing: the Printers Building facade itself sits 0.05 from the
  entry centre (the doorway is in that wall); the first version of the
  test wrongly treated the facade as a blocking prop. The facade is the
  trigger's own building, so it is excluded like the stoop.

### Cross-system interactions checked, no change needed
- Map routing (world_map.h edges Portland-Lobby-Research) pre-existed
  and is now real; no map change.
- G3 objective line: unchanged, falls back gracefully indoors (above).
- G1 guide: the Portland entry line and the lobby lines were already
  correct ("Press Confirm at the building", "elevator (right). Exit to
  Portland Street (left)."); no worldText change.
- G2 touch: interact already maps to pending[9]; no touch change.
- Technocopia rewards (`grantTechnocopiaRewards`, once-only flags) and
  the engineer memory line run per-tick and are unaffected by entry;
  reaching floor 6 sets `discovered` on the next tick, tested.
- 25-NPC / seamless trees untouched.

## Tests

- `tests/world_tests.cpp`: Technocopia block (entry/exit/elevator
  predicates, placement-rule distances, wrong-state guards, no gate
  travel indoors).
- `tests/session_integration_tests.cpp`: two blocks, +27 checks
  (262 -> 289): entry/exit/elevator flow, spawn-inside-exit-trigger
  second press, fire does nothing, modal blocks entry, re-entry,
  elevator up/down, discovery on floor 6, save/reload in both
  interiors, disconnect mid-elevator, 3 repeated elevator toggles;
  routing precedence (marker reads, lens entry wins, station examines).
- `tests/portland_scene_tests.cpp`: frozen entry/exit/elevator centres
  and predicates, entry-centre-on-stoop cross-check, prop clearance
  around the entry trigger (549 checks total).
- `tests/technocopia_scene_tests.cpp`: unchanged, 429 checks (the
  constant move is covered by the cross-checks above).
- Full regression: `~/workspace/ramen-regression-2026-11-11-g4.log`.
  Gate 170/170, HOST_BENCH_CHECKSUM=3422, EXIT_CODE=0, "build-and-test:
  ALL GREEN" (verified 2026-11-11, ~20 min run). The checksum is
  unchanged from the 3422 baseline: the change is display/routing text
  and trigger predicates, and no profile digest moved.

## Not done / open

- Device check: walk the route on the Pixel/emulator (enter the lobby,
  ride the elevator, exit) and confirm the lobby/floor-6 scenes render
  as the scene tests assert. The C++ is host-verified; the render path
  (native.cpp drawDistrict) already handles both interiors, so this is a
  visual confirmation, not a code gate.
- The pH/ratio mini-game triggers remain dialogue-driven; there is still
  no station interact branch. If Boss wants bench interactions, that is a
  separate task (RTTECHNO quests), not G4.
