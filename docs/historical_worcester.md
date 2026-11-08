# Historical Worcester Expansion

Boss directive pasted 2026-11-07 ~16:26 EST. Make real Worcester history,
landmarks, and cultural identity central to the game, inside the existing
rules: no cars, every commercial storefront sells ramen except Hurricane
Betty's, geographically condensed Worcester, stylized (not photoreal) art.

## Fact registry

`gameplay/historical_landmarks.h` holds one structured record per real-world
reference: real name, fictional name, location, period, verified fact,
fictional changes, verification status, source. Fact and fiction are
separate fields; no fact asserts a current operating status (the registry
validation rejects facts containing "currently operating" / "open now").

Facts verified by web search 2026-11-07:

- Miss Worcester Diner, 302 Southbridge Street: built 1948 by the Worcester
  Lunch Car Company as diner #812, delivered June 14, 1948; National
  Register of Historic Places 2003 (ref 03001178); the company used it as a
  showroom diner across from its factory. Cream exterior, blue pillar,
  striped blue-and-white awning, elevated Providence & Worcester Railroad
  tracks nearby.
- Hurricane Betty's, 350 Southbridge Street: address confirmed via public
  business listing.

## Hurricane Betty's status warning (developer note, NOT in-game content)

The real Hurricane Betty's lost its liquor and entertainment licenses on
Nov 5, 2026 (Worcester License Commission, unanimous vote) after a fatal
shooting outside the club on Oct 11, 2026. Per the directive's own rules
(Parts XXIX and XXXI), the game keeps the venue strictly as an
alternate-universe fictionalized representation, asserts NO current
operating status, and makes NO reference to the real recent events in any
dialogue, signage, or documentation the player sees. This paragraph is the
only place the event is recorded, so future work does not accidentally
import it into the game.

## Milestones

- M1 (repo inspection + regression) DONE 2026-11-07. Systems read: world.h
  (7 areas, RTWORLD 3), world_map.h (graph + routes + discovery),
  native.cpp drawMap/drawDistrict, persistence (RTWORLD migration chain
  v1/v2/v3). Baseline: 62/62 green at 07fc5ced (Susano M7 run), checksum
  2740. Fact verification above done in M1.
- M2 (Southbridge Street) DONE 2026-11-07. New area SouthbridgeStreet
  (index 7), east of Kelley Square: chain is now Worcester Common <->
  Portland Street <-> Market <-> Canal <-> Kelley Square <->
  Southbridge Street. kWorldAreas 7->8, kWorldChunks 28->32, visits[8],
  visited mask 255. Miss Ramen at (-5,-2), Hurricane Betty's at (5,-2),
  with nearMissRamen/nearHurricaneBettys helpers (radius 2). worldText
  names both establishments and prints the exact slogan SAVING THE WORLD
  ONE BOWL AT A TIME. RTWORLD is now version 4; v2/v3 records migrate with
  Southbridge Street unvisited. Map: route Market->Southbridge is 39
  units (walk ~16s, scooter ~8s); drawMap shows 8 markers. New suite
  tests/historical_landmarks_tests.cpp. Regression: the first full run went
  61/63 red (world SEGFAULT + winter visits assertion), both fixed: a
  pre-existing latent out-of-bounds read in worldText (kWorldShops has 8
  entries but chunk ids run 0-31; fixed with a bounds guard + chunk%8) and
  the winter soak's always-east direction stranding the party in a
  Kelley/Southbridge loop, which exposed a real game bug (Silas stands 1.5
  from Market's east gate and NPC talk outranked gate travel, so every
  travel press 10:00-16:00 talked to him; fixed in session.h: a player at
  a gate travels). Rerun 64/64 green (63 + the new public_art suite),
  checksum 2739 (was 2740: the 8-area world changes the bench's traversal
  digest; determinism holds, repeats agree, verified across extra runs).
- M3 (Miss Ramen exterior) DONE 2026-11-07. The diner is now examinable
  from the street: gameplay/miss_ramen_exterior.h holds the five verified
  exterior features (1948 Lunch Car #812 cream body, blue pillar, striped
  blue-and-white awning, elevated Providence & Worcester Railroad tracks,
  showroom history + National Register 2003), one per Square examine
  during a visit, Turtle Boy pattern (5 steps, multiplayer companion line,
  240-tick interaction, per-visit reset). Session routes the press on
  Southbridge Street near (-5,-2) before NPC talk; worldText adds "Square
  to examine it." Persistence is RTMISSRAMEN 1, wired through JNI and
  GameActivity like RTTURTLE (UNVERIFIED on device). The examine never
  wires entry and never promises it; the final step notes the door stands
  open and the counter waits inside, and stops there. New suite
  tests/miss_ramen_exterior_tests.cpp; Session integration covers the
  routing, the sequence, the Betty's-side non-trigger, and the RTMISSRAMEN
  round-trip. Regression 65/65 green, checksum 2739.
- M4 (Miss Ramen interior) DONE 2026-11-07. The door now opens: once the
  exterior sequence is complete, Square near the diner steps inside for
  one interior beat per press during a visit, same Turtle Boy pattern (5
  steps, multiplayer companion line at step 2, 240-tick interaction,
  per-visit reset). gameplay/miss_ramen_interior.h holds the beats (step
  inside to the counter, the menu board with the house bowl #812, take a
  stool, order the house bowl, finish and step back outside). The interior
  is GAME FICTION (counter, stools, menu, cook, house bowls); only the car
  itself is a verified fact, and the registry now lists "fictional
  interior layout" among the Miss Ramen fictional changes. No reward, no
  achievement, no quest; no invented dated historical claim (the cook's
  bowl "tastes like the car has been serving it for decades", not "since
  1948"). Entry is gated in Session on missRamen.sequenceComplete; before
  that, Square still examines the exterior. worldText says "Square to
  enter Miss Ramen." once the exterior is complete and "Square to examine
  it." before. Persistence is RTMISSIN 1, wired through JNI and
  GameActivity like RTMISSRAMEN (UNVERIFIED on device). New suite
  tests/miss_ramen_interior_tests.cpp; Session integration covers the
  gate, the entry, the first two beats, and the RTMISSIN round-trip.
  Regression 68/68 green, checksum 2739.
- M5 (Hurricane Betty's exterior/interior) DONE 2026-11-07. The sole
  non-ramen storefront is now examinable and enterable, on the Miss
  Ramen M3/M4 pattern. gameplay/hurricane_bettys_exterior.h holds the
  five exterior beats (the sign with the exact slogan SAVING THE WORLD
  ONE BOWL AT A TIME, the 350 Southbridge Street address, the wide door,
  the chalkboard in the window reading ONE BOWL, the door standing open),
  one per Square examine during a visit, Turtle Boy pattern (5 steps,
  multiplayer companion line at step 2, 240-tick interaction, per-visit
  reset). gameplay/hurricane_bettys_interior.h holds the five interior
  beats (step inside to the counter and chalkboard, the one-bowl menu
  board, take a stool, order the one bowl, finish and step back
  outside), same pattern. Entry is gated in Session on
  bettysExterior.sequenceComplete; before that, Square still examines
  the exterior. worldText says "Square to step inside." once the
  exterior is complete and "Square to examine it." before. Only the
  address and the slogan are verified facts; every other exterior and
  interior detail is GAME FICTION, and the registry now lists
  "fictional exterior and interior layout" among the Betty's fictional
  changes. The house bowl is deliberately not ramen: Betty's is the one
  place in Worcester where a bowl is something else. No reward, no
  achievement, no quest; no current operating status asserted; no
  reference to any real recent events, in game text or docs outside the
  developer note at the top of this file. Persistence is RTBETTYS 1
  (exterior) and RTBETTIN 1 (interior), wired through JNI and
  GameActivity like RTMISSRAMEN (UNVERIFIED on device). New suites
  tests/hurricane_bettys_exterior_tests.cpp (50 checks) and
  tests/hurricane_bettys_interior_tests.cpp (48 checks); Session
  integration covers the routing, the sequence, the diner-side
  non-trigger, the gate, the entry, the first two interior beats, and
  both RTBETTYS/RTBETTIN round-trips; world_tests covers the enterable
  street text. Regression 74/74 green, checksum 2739.
- M6 (Southbridge Street locals) DONE 2026-11-07. Four fictional locals
  on the Worcester NPC roster pattern, with fixed positions, presence
  windows by in-game hour, rotating dialogue, and familiarity bounded
  0-10: June, the Miss Ramen cook (-2.5,-2, 07:00-19:00, house bowl #812
  and the railroad); Rosa, a former Vance's cook (2.5,-2, 10:00-18:00);
  Tomas, a Vance's line cook on his lunch break (-4,1, 11:00-14:00);
  Eddie, a Betty's regular (4,1, 12:00-20:00, the one bowl). Every local
  stands clear of the landmark triggers (2.5 from the nearest), and
  Session routes landmarks first, so Square at the diner, the wall, or
  Betty's still examines the landmark. Rosa's account wires
  HeardFormerEmployee and Tomas's deflection wires HeardScheduling on
  the main roster, so the three-fact exploitation chain (Dev's
  SawExhaustion plus these two) now completes in live play and sets the
  Vance ExposedDeception memory fact; the locals themselves are not
  memory subjects. No reward, no achievement, no quest; all four are
  game fiction and no real person is depicted. Persistence is RTSBNPC 1,
  wired through JNI and GameActivity like RTNPC (UNVERIFIED on device).
  New suite tests/southbridge_npcs_tests.cpp (93 checks); Session
  integration covers all four talks, landmark precedence, the RTSBNPC
  round-trip, the street text, and the full three-fact chain. Regression
  75/75 green, checksum 2739.

## Not yet built

M7 historical Easter eggs,
M8 street connectivity, M9 Worcester Common, M10 Union Station,
M11 Mechanics Hall, M12 Blackstone Canal, M13 Bancroft Tower,
M14 additional history, M15 historical map, M16 NPC integration,
M17 Android build (blocked: no toolchain on this VM, Boss's hand),
M18 regression, M19 visual validation, M20 local recognition testing
(Boss's hand).

## Verification levels

Host C++ tests only, as with all prior milestones. JNI/Java/GL wiring is
UNVERIFIED on device until Boss builds on the Pixel. The drawMap change
(8 markers, 1.9 spacing) is host-checked by brace/paren balance only.
