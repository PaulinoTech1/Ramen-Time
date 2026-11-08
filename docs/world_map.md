# World Map

The world map (Cinematic Combat and Visual Overhaul, M12-M14, Sections
30-32). The map is derived from the existing world, boss, and quest
state; it is never a separate data source. There is no fast travel: the
map is a view, and the route planner reports the walking vs scooter
times for the walk the player still has to make.

## Opening the map

- Gamepad: the Map action (BUTTON_1 by default). One player opens it
  and owns it; only the owner's Map press (or Dodge) closes it. Other
  players' Map presses are ignored while it is open (the single
  interaction owner rule, co-op).
- Pause menu: the World Map entry (added in M12; M11 deliberately
  omitted it until the map existed). It opens the map for player 1 and
  unpauses.
- Touch: the MENU: WORLD MAP action-bar button (active only while
  paused).

## What the map shows

- The seven areas, west to east (Worcester Common, Portland Street,
  Market, Canal, Kelley Square, then the Technocopia lobby and Floor 6
  below). An unvisited area shows as "??? (unvisited)"; a visited area
  shows its name. The player's current area is marked.
- Boss markers in visited areas: a boss shows as its name plus
  "(challenge)" or "(beaten)" once discovered. An undiscovered boss is
  hidden entirely; the map never leaks that one is there. Susano never
  appears unless legitimately discovered (`susanoDiscovered`).
- The route planner (M14): D-pad left/right while the map is open
  cycles the destination through the seven areas. The map shows the
  route (the BFS path over the area graph) with the walking and scooter
  times. The graph edges are the west/east gates (13 units, gate to
  gate) and the Technocopia links (2 units, lobby/elevator). Walking is
  0.04 units/tick (2.4/s); a scooter is 0.08 (4.8/s, exactly 2x).
  Example: Market to Kelley Square is 26 units, walk 11s, scooter 5s.

## Rendering

Two parts: the HUD text map (`mapText`, the names, bosses, and route)
and the schematic in the renderer (`drawMap`, a row of area boxes:
visited areas blue, unvisited dark, a white marker above the current
area, a gold marker for the destination, a boss marker per discovered
boss in the area — green beaten, red challenge). The schematic takes
precedence in the render branch while the map is open; the simulation
keeps running underneath (the map is a view, not a pause).

## Files

- `gameplay/world_map.h` — `MapState` (open/owner/destination),
  `mapEdge`, `mapRoute` (BFS), `bossMapArea`, `mapText`.
- `gameplay/session.h` — `MapState map{}` (transient, never saved).
- `app/src/main/cpp/native.cpp` — `drawMap`, the render-branch hook,
  JNI `mapToggle`/`mapOpen`/`mapText`/`mapDestination`.
- `app/src/main/java/com/ramentime/game/controllers/GameActivity.java`
  — the Map button routing, the destination cycling, the showHud map
  text, the pause menu's World Map entry and touch button.
- Tests: `tests/world_map_tests.cpp` (30 checks).

## Known gaps

- The schematic has no text labels (the renderer has no text); the
  names live in the HUD text map.
- Bosses whose districts are not in the 7-area world yet (Downtown and
  the rest) have no map area and never appear until their areas exist.
- All Java/JNI and renderer wiring is UNVERIFIED on device until Boss
  builds on the Pixel (the map model, routes, and discovery are
  host-tested).
