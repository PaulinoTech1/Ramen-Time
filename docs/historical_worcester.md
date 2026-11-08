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
- M7 (historical Easter eggs) DONE 2026-11-07. Eight plaques and markers
  in the existing districts, each carrying one verified fact from the
  fact registry (now 10 entries): the smiley face (Harvey Ball, 1963,
  $45, Market center), Esther Howland's valentines (1847/1849, Mother of
  the American Valentine, Market east), the 1850 Women's Rights
  Convention marker (Brinley Hall, October 23-24, 1850, Common), the
  Burnside Fountain plaque (1912, Henry Bacon, Sherry Edmundson Fry,
  Common), Salisbury Mansion (1772, moved to 40 Highland Street in
  1929, Portland Street), the Blackstone Canal marker (45 miles, 49
  locks, last toll 1848, Canal), the three-decker row (Worcester's
  likely invention, 6,000 built, Kelley Square), and Elm Park (27 acres,
  March 1854, Levi Lincoln and John Hammond, Common). Square near a
  plaque reads it; the first read discovers it into the field guide
  (RTHISTEGG 1, one bit per egg), a reread says so. No reward, no
  achievement, no quest; no operating status asserted; no invented
  quotation or date. The Elm Park fact under-claims on purpose ("one of
  the first", not "the first": Hartford's Bushnell Park bought its land
  earlier the same year), and the plaque text says so. Positions are
  clear of the fixed radius-2 triggers and roster NPCs in each area
  (closest: fountain plaque 2.24 from Turtle Boy, valentine plaque 2.83
  from Silas, three-decker row 2.83 from Ana and Ben); the Canal marker
  sits at (0,-2) because Priya stands at (0,2). Session routes the eggs
  after the fixed landmarks and boss triggers and before NPC talk, the
  Stuggle Brother, and the Broth Walkers, so a wandering Stuggle Brother
  or a shuffling walker never steals the plaque press; Turtle Boy still
  routes first at the statue. worldText names each area's unfound
  plaques and drops them from the street text once found (new
  `eggsFound` bitmask parameter, bits in field-guide order). JNI trio +
  GameActivity key historicalEasterEggs wired in both persist paths
  (UNVERIFIED on device; CRLF preserved via byte-level edit script
  /tmp/eggs_jni_edit.py). New suite tests/historical_easter_eggs_tests.cpp
  (255 checks); Session integration covers the Market reads, the
  reread, Mara precedence, and the Turtle Boy / fountain plaque
  separation, plus the RTHISTEGG round-trip; world_tests covers every
  area's street text and the found-mask lines. Regression 76/76 green,
  checksum 2739.
- M8 (street connectivity) DONE 2026-11-07. The chain is no longer the
  only way across town: two verified cross-street links join it into
  loops, as north/south gates (north z=-3.8, south z=+3.8, both at x=0,
  radius 1, gateSide -2 south / +2 north). Main Street links Kelley
  Square north to Worcester Common south: Main Street runs from Madison
  Street at Kelley Square north past the Common (City Hall and the Common
  sit east of Main between Front and Franklin Streets). Green Street and
  Franklin Street link Southbridge Street north to Portland Street south:
  Green Street enters Kelley Square at its north side and runs to
  Franklin Street, which faces the Common and meets Portland Street
  (Main and Franklin Streets Historic District, bounded by Main,
  Franklin, Federal, Portland, and Salem Streets). The Green Street link
  is drawn from Southbridge Street's north edge as a condensed-map
  shortcut: Green Street proper starts at Kelley Square, one area north
  of where the game draws it; the code and this doc say so. Every
  cross-street gate carries its street name in the area definition and
  validWorldDefinitions requires reciprocity plus a name. Routes shorten:
  Market to Southbridge Street is now 26 units via Portland Street
  (was 39 round the chain) and Norwich Street to Southbridge Street is
  39 via the Common and Kelley Square (was 78). worldText names the
  gates ("North gate (top, amber): ... via Main Street.") and the map
  lists the cross-streets for visited areas; the route planner treats a
  cross-street edge as 13 units, one street-length walk. The Southbridge
  north gate sits 1.8 from the Totality wall, inside its radius-2
  trigger, so Session now guards that branch with the M2 gate rule (a
  player at a gate travels); the other landmarks and eggs are clear of
  every cross gate (closest: Elm Park marker 2.69 from the Common south
  gate). native.cpp draws the cross gates amber, plate-and-posts rotated
  (UNVERIFIED on device; host-checked by brace/paren balance only, and
  the naive count's pre-existing +1 is unchanged by the edit). No save
  format change: the graph is code, not save data, so RTWORLD stays 5
  and v3/v4/v5 records still load. New suite
  tests/street_connectivity_tests.cpp (61 checks); world_map_tests
  routes updated to the shorter paths. Regression 77/77 green,
  checksum 2739 (unchanged).

- M9 (Worcester Common) DONE 2026-11-08. The Common itself is examinable
  from the City Hall steps on the west side north (-5,-2), on the
  Totality Wall pattern: five beats, one verified fact per press, 240-tick
  interaction, per-visit reset, multiplayer companion line, no reward, no
  achievement, no quest. The beats: the green established 1669, 20 acres
  then and 4.4 now; the brass star, July 14, 1776, Isaiah Thomas reading
  the Declaration of Independence, the first public reading in New
  England; City Hall, cornerstone 1896 on the western end, on the site of
  the 1719 meeting house where the first town meeting was held in 1722;
  the Oval, the reflecting pool removed and replaced by 12,000 square
  feet of ice first skated November 30, 2012; three war memorials, the
  most per acre of any Worcester park, plus the Southwest Asia War
  Memorial designated in 1993, the official State monument for the
  veterans of that war. All five facts are verified in the registry (new
  entry "worcester_common", registry now 11 entries; sources: City of
  Worcester City Hall Common page, Park Spirit Worcester, Athletic
  Business; verified 2026-11-08). The steps sit 4.0 from the truffle
  house (-5,2), so the boss trigger routes first and a press at the
  (-5,0) midpoint challenges the Tyrant; the west gate (-6.5,0) sits 2.5
  away, so Session guards the branch with the M2 gate rule exactly as
  the Totality wall does. The 1850 convention marker sits 3.0 from the
  steps; the fixed landmarks route before the eggs, so a press between
  them examines the Common. Persistence RTCOMMON 1, JNI trio +
  GameActivity key worcesterCommon wired in both persist paths
  (UNVERIFIED on device; CRLF preserved via byte-level edit script
  /tmp/common_jni_edit.py). New suite tests/worcester_common_tests.cpp
  (56 checks); Session integration covers the first two beats, the
  Truffle Tyrant precedence, the west-gate travel guard, and the
  RTCOMMON round-trip; world_tests covers the steps spot and the street
  text. Regression 78/78 green, checksum 2739.

- M10 (Union Station) DONE 2026-11-08. The 1911 station is examinable
  from Portland Street's east side north (5,-2), on the Totality Wall
  pattern: five beats, one verified fact per press, 240-tick
  interaction, per-visit reset, multiplayer companion line, no reward, no
  achievement, no quest. The beats: opened June 4, 1911, replacing the
  1875 station known for its 212-foot clock tower; Watson & Huckel,
  French Renaissance Revival, built for the Boston and Albany Railroad,
  also serving the New York, New Haven and Hartford and Boston and Maine
  railroads, whose names are engraved in marble above the entrance;
  twin 175-foot towers, removed in 1926 after train vibration weakened
  them and rebuilt in the restoration in steel sheathed in fiberglass;
  abandoned in the 1970s, listed on the National Register of Historic
  Places in 1980, restored for $32 million by the Worcester
  Redevelopment Authority and reopened to passengers in July 2000; the
  Grand Hall, elliptical stained-glass ceiling, marble floor and
  columns, mahogany trim, called the most beautiful building in
  Massachusetts when completed. All five facts are verified in the
  registry (new entry "union_station", registry now 12 entries; sources:
  Great American Stations, SAH Archipedia, Wikipedia, Lost New England;
  verified 2026-11-08). Two facts are deliberately under-claimed: the
  street number is not asserted (sources give 2 Washington Square and 34
  Washington Square) and the closure year is not asserted (sources
  disagree: boarded up 1972, closed 1974, abandoned in the 1970s), so
  the fact says "abandoned in the 1970s". The station sits 3.0 from the
  Salisbury Mansion marker, so the fixed landmarks route before the
  eggs; the east gate (6.5,0) sits 2.5 away, so Session guards the
  branch with the M2 gate rule exactly as the Totality wall and the
  Common do. Persistence RTUNION 1, JNI trio + GameActivity key
  unionStation wired in both persist paths (UNVERIFIED on device; CRLF
  preserved via byte-level edit script /tmp/union_jni_edit.py). New
  suite tests/union_station_tests.cpp (56 checks); Session integration
  covers the first two beats, the Census Hen precedence, the east-gate
  travel guard, and the RTUNION round-trip; world_tests covers the
  station spot and the street text. Regression 79/79 green, checksum
  2739.

- M11 (Mechanics Hall) DONE 2026-11-08. The 1857 concert hall is
  examinable from Worcester Common's north-center-east (2,-2), on the
  Main Street side of the Common next to City Hall, on the Totality
  Wall pattern: five beats, one verified fact per press, 240-tick
  interaction, per-visit reset, multiplayer companion line, no reward, no
  achievement, no quest. The beats: dedicated March 19, 1857, built by
  the Worcester County Mechanics Association (founded 1842), ground
  broken July 1855, cornerstone laid September 3, 1855; designed by
  Elbridge Boyden in Renaissance Revival style, its Great Hall on the
  third floor with acoustics so clear that audiences heard speakers and
  music distinctly without amplification, judged the nation's finest
  pre-Civil War concert hall; the Hook Organ, built in 1864 by E. & G.G.
  Hook of Boston, 52 stops and 3,504 pipes, the oldest unaltered
  four-keyboard organ in the Western Hemisphere still at its installation
  site; speakers from Charles Dickens to Susan B. Anthony and performers
  from Enrico Caruso to Ella Fitzgerald, and home to the Worcester Music
  Festival since 1859, the nation's oldest music festival; 321 Main
  Street, restored in 1977 and reopened December 4, 1977, listed on the
  National Register of Historic Places. All five facts are verified in
  the registry (new entry "mechanics_hall", registry now 13 entries;
  sources: National Park Service, mechanicshall.org, Wikipedia, Worcester
  Telegram & Gazette; verified 2026-11-08). One fact is deliberately
  under-claimed: the year of the National Register listing is not
  asserted, because sources confirm the listing but the year was not
  verified for this run. The hall sits 4.0 from the 1850 convention
  marker and 3.0 from the Burnside Fountain plaque, so the fixed
  landmarks route before the eggs; Turtle Boy sits 2.83 away and routes
  first at the statue; the Convergence circle sits 3.0 away and routes
  before the landmarks. The Common has no north gate and the nearest
  gate, east (6.5,0), sits 4.92 away, well outside the trigger, so no
  gate conflict exists; the M2 gate guard is kept for consistency with
  the other landmarks. (An earlier draft of this entry wrongly placed a
  north cross gate at (0,-3.8) on the Common; that gate belongs to Kelley
  Square's north edge, not the Common. The error was caught by reading
  the area definitions before the push.) Persistence RTMECH 1, JNI trio
  + GameActivity key mechanicsHall wired in both persist paths
  (UNVERIFIED on device; CRLF preserved via byte-level edit script
  /tmp/mech_jni_edit.py). New suite tests/mechanics_hall_tests.cpp
  (60 checks); Session integration covers the first two beats, the
  Convention marker precedence, the Turtle Boy precedence, and the
  RTMECH round-trip; world_tests covers the hall spot and the street
  text. Regression 80/80 green, checksum 2739.

- M12 (Blackstone Canal) BUILT 2026-11-08, NOT YET PUSHED. The buried
  canal is examinable from the Harding Street trace on the Canal
  District's west side south (-5,2), on the Totality Wall pattern: five
  beats, one verified fact per press, 240-tick interaction, per-visit
  reset, multiplayer companion line, no reward, no achievement, no quest.
  The beats: opened October 7, 1828, the packet boat Lady Carrington
  arriving in Worcester first, cost $750,000; 45 miles, 49 granite
  locks, a 451-foot rise, Benjamin Wright and Holmes Hutchinson; the
  Worcester route, Thomas Street through downtown, past Union Station,
  down Harding Street, Mill Brook, The Island at Crompton Park; the
  working canal, two-day trips in 72-foot barges, built by Irish
  immigrant labor; the end and the burial, Providence and Worcester
  Railroad 1847, last toll 1848, used as a sewer, arched over in the
  1890s, a portion still flowing beneath Harding Street, no open
  waterway. All five facts are verified in the registry (the
  blackstone_canal entry, already registered for the M7 marker, is
  extended with the new details; registry stays 13 entries; sources:
  Wikipedia, National Park Service NRHP nomination, Worcester Business
  Journal Harding Green, Historical Marker Database, Clio; verified
  2026-11-08). Two facts are deliberately under-claimed: the
  construction start is not restated (the nomination dates the work
  1824-1828, contemporary reporting says construction began in 1825),
  and one modern retelling's 1827 opening and 48 locks are not used
  (the nomination and contemporary reporting agree on October 7, 1828
  and 49 locks). The trace sits 4.0 from the Tonkotsu Titan's broth lab,
  so the boss trigger routes first; 6.4 from the canal marker, so the
  fixed landmarks route before the eggs; 5.0 from Priya and 2.83 from
  Dev, so the landmarks route before NPC talk; the west gate (-6.5,0)
  sits 2.5 away, so Session guards the branch with the M2 gate rule.
  The trace was first placed at (5,2) east side south; the first full
  run went 80/82 with npc_memory failing because Mr. Vance stands at
  (3,2), exactly 2.0 from that spot, inside the radius-2 trigger, so a
  press at Vance examined the canal instead of talking to him. The
  trace moved to (-5,2) and the rerun went 81/82 (see the push hold
  below). The first draft of the header comment also misstated two
  clearances (broth lab 10.0, marker 7.07); the true distances are
  10.8 and 6.4, corrected in the same fix. Persistence RTBLACKSTONE 1,
  JNI trio + GameActivity key blackstoneCanal wired in both persist
  paths (UNVERIFIED on device; CRLF preserved via byte-level edit
  script /tmp/canal_jni_edit.py). New suite
  tests/blackstone_canal_tests.cpp (63 checks, 63/63 standalone);
  Session integration covers the first two beats, the Tonkotsu Titan
  precedence, the west-gate travel guard, and the RTBLACKSTONE
  round-trip; world_tests covers the trace spot and the street text.
  Regression 81/82 green, HOST_BENCH_CHECKSUM=2739 (verified by a
  direct profile_bench run; the full script stops at the failing ctest
  suite before the bench). PUSH HELD: the one red suite is susano,
  the main chat's in-progress Susano choice suite, failing on "the
  Common text names the open secret gate" because its worldText gate
  block builds a DistrictWorld without calling enter(), so worldText
  returns the EXPLORE DISTRICT string; verified by a probe program
  (no-enter: gate line absent; after enter: present). The fix is one
  line in their test (w.enter(15) before the worldText gate calls),
  but the Susano choice is the main chat's claimed work, so this run
  did not edit their test. The main chat applied the one-line fix and
  pushed M12 together with the Susano choice as commit 844a5185 on
  2026-11-08 (21 paths; remote HEAD verified live == 844a5185).
  Regression 82/82 green, HOST_BENCH_CHECKSUM=2739.

- M13 (Bancroft Tower) DONE 2026-11-08. The 1900 stone memorial tower
  is examinable from Worcester Common's west side center (-4,0), the
  condensed-map stand-in for Salisbury Park, on the Totality Wall
  pattern: five beats, one verified fact per press, 240-tick
  interaction, per-visit reset, multiplayer companion line, no reward, no
  achievement, no quest. The beats: built in 1900 to honor George
  Bancroft (1800-1891), historian and statesman, born at the foot of the
  hill on Salisbury Street, the plaque reading THIS TOWER WAS BUILT IN
  1900 TO HONOR THE MEMORY OF GEORGE BANCROFT; built by Stephen
  Salisbury III as a memorial to his father's childhood friend and
  designed by Worcester architects Stephen C. Earle and Clellan W.
  Fisher (Earle and Fisher) at a cost of about $15,000; 56 feet high,
  boulders, cobblestones, and rock-faced granite, looking like a
  miniature feudal castle; Salisbury Park atop Prospect Hill on the
  northwest end of the city, one of three stone observation towers built
  in Worcester's parks and the only one remaining; bequeathed to the
  Worcester Art Museum, deeded to the Parks Department in 1912, listed
  on the National Register of Historic Places on March 5, 1980, Bancroft
  having been Secretary of the Navy and founder of the U.S. Naval
  Academy. All five facts are verified in the registry (new entry
  "bancroft_tower", registry now 14 entries; sources: City of Worcester,
  Wikipedia, Worcester Magazine; verified 2026-11-08). One fact is
  deliberately under-claimed: Stephen Salisbury III's death year is not
  asserted, because sources disagree (1905 vs 1907). No current
  operating status is asserted either: the real tower is usually closed
  and opens only for occasional tours, so the examine is exterior only
  and no entry is offered. The tower sits 2.24 from the truffle house,
  so the boss trigger routes first; 2.24 from the Worcester Common
  examine, which routes before this branch; 2.83 from the Elm Park
  marker and the 1850 convention marker, so the fixed landmarks route
  before the eggs; 4.0 from Turtle Boy, which routes first at the
  statue; the west gate (-6.5,0) sits 2.5 away, so the gate's radius-1
  zone and the tower's radius-2 zone overlap, and Session guards the
  branch with the M2 gate rule. The tower was first placed at (-5,2)
  west side south; the first full run went 81/83 with world and
  session_integration failing because that spot is the Truffle Tyrant's
  truffle house, so a press there challenges the boss and the tower was
  unreachable. The tower moved to (-4,0) and the rerun went green.
  (The first draft of the header comment also called the gate "inside
  the radius-2 trigger"; 2.5 is outside radius 2, and the guard is
  needed because the zones overlap, corrected before the push.) No NPC stands
  on the Common and the Broth Walkers spawn only on Norwich and
  Portland, so no roster conflict exists. Persistence RTBANCROFT 1, JNI
  trio + GameActivity key bancroftTower wired in both persist paths
  (UNVERIFIED on device; CRLF preserved via byte-level edit script
  /tmp/bancroft_jni_edit.py). New suite tests/bancroft_tower_tests.cpp
  (65 checks); Session integration covers the first two beats, the Elm
  Park marker precedence, the west-gate travel guard, and the
  RTBANCROFT round-trip; world_tests covers the tower spot and the
  street text. Regression 83/83 green, checksum 2739.

- M14 (additional history: Green Hill Park + American Antiquarian
  Society) DONE 2026-11-08. Two more verified-history examinable
  landmarks on the Totality Wall pattern: five beats, one verified
  fact per press, 240-tick interaction, per-visit reset, multiplayer
  companion line, no reward, no achievement, no quest. Green Hill
  Park is examinable from the Market's center-east (2,0), the
  condensed-map stand-in for the park's east-side grounds; the real
  park sits in eastern Worcester. The beats: Worcester's largest
  municipal park, almost 500 acres, atop one of the city's seven
  hills, holding the Massachusetts Vietnam Veterans' Memorial
  (dedicated June 2002); the Green family estate from 1754, when Dr.
  Thomas Green bought about 180 acres and his son built the first
  homestead in 1757; Andrew Green, given the land in 1848, who
  enlarged and landscaped it and became Commissioner of Central Park
  in 1857; Andrew's death in 1903, the sale to the City of Worcester
  for $104,900 with $50,000 contributed by the family, the land
  officially becoming Green Hill Park on December 27, 1905; Green
  Hill Pond, a 30-acre artificial pond made by damming a brook, and
  the Green Hill Park Shelter built in 1910-11. The American
  Antiquarian Society is examinable from Norwich Street's
  north-center (0,-2), the condensed-map stand-in for 185 Salisbury
  Street. The beats: founded October 24, 1812 by Isaiah Thomas,
  Revolutionary War patriot and printer, the third historical society
  in America and the first national in scope; Thomas's gift of about
  8,000 books and a $20,000 endowment, Worcester chosen as an inland
  town safe from the British fleet in the War of 1812; the first
  library building in 1820 downtown and the second in 1853 on
  Highland Street, this hall the third home; Antiquarian Hall at 185
  Salisbury Street, Georgian Revival by Winslow, Bigelow &
  Wadsworth, completed in 1910, made possible by Stephen Salisbury's
  $200,000 bequest, a National Historic Landmark; the collection of
  more than four million items printed through 1876, including more
  than half of all books and pamphlets published in America before
  1821, the largest collection of Esther Howland's valentine cards,
  and the National Humanities Medal in 2013. All ten facts are
  verified in the registry (new entries "green_hill_park" and
  "antiquarian_society", registry now 16 entries; sources: City of
  Worcester, Park Spirit Worcester, Wikipedia, Fifty Plus Advocate,
  National Park Service NRHP nomination, American Antiquarian
  Society; verified 2026-11-08). One fact is deliberately
  under-claimed: the park acreage is "almost 500" because sources
  give 470, 480, and 482.4 acres for the park today and 549 acres
  for the estate at Andrew Green's death. No current operating status
  is asserted for either site and both examines are exterior only;
  no entry is offered. The park sits 2.83 from Mara and 2.24 from
  Okafor, both outside the NPC talk radius, and 2.83 from the Smiley
  plaque and 2.24 from the Valentines plaque, both outside the egg
  radius; the Golden rematch sits 7.28 away and its boss trigger
  routes first; the east gate sits 4.5 away, so no gate conflict
  exists. Norwich Street holds no other landmark, no Easter egg, no
  boss trigger, and no fixed NPC, so nothing overlaps the hall
  trigger; the east gate sits 6.5 away. Session guards both branches
  with the M2 gate rule for consistency. Persistence RTGREENHILL 1 +
  RTANTIQUARIAN 1, JNI trios + GameActivity keys greenHillPark /
  antiquarianSociety wired in both persist paths (UNVERIFIED on
  device; CRLF preserved via byte-level edit script). New suites
  tests/green_hill_park_tests.cpp (65 checks) +
  tests/antiquarian_society_tests.cpp (67 checks); Session
  integration covers the first two beats of each, the Smiley plaque
  precedence for the park, the Norwich east-gate travel guard, and
  both round-trips; world_tests covers both spots and the street
  text. Regression 86/86 green, checksum 2739.

## M15 historical map

DONE and PUSHED by the hourly run (Sun 2026-11-08 ~07:00 EST).
Regression 88/88 green, HOST_BENCH_CHECKSUM=2794 (unchanged from the
Pixel feedback batch; the map adds no simulated combat). Baseline
verified first: clean 87/87 green at acbaf5d8 before any edit. The
historical layer of the world map: eighteen mappable sites (eight
Easter egg plaques + nine examinable landmarks + the Totality wall),
grouped by district in the map text, with a one-line verified fact per
discovered site. A site appears only once its examine sequence is
complete (landmarks, wall) or its plaque has been read for the first
time; until then the map counts the undiscovered sites in a visited
district but never names or locates one, and unvisited districts show
nothing at all. Discovery persists (RTHISTMAP 1, 18-bit mask) and is
also re-derived every exploration frame by Session::syncHistoricalMap,
so a save made before this record existed heals itself on load (a
wall/eggs-only restore fills the map back in on the first frame). The
map text is a section of the world map (mapText takes an optional
HistoricalMap; callers without one are unchanged) and the schematic
gains one amber marker per area with a discovered site. JNI trio +
GameActivity key historicalMap wired in both persist paths
(UNVERIFIED on device; CRLF preserved via byte-level edit script).
New suite tests/historical_map_tests.cpp (89 checks): registry
cross-check (every site id unique, every registry id resolves, every
position matches the egg defs or the world.h constants), discovery
(idempotent, bounded, per-area counts), the listing (visited districts
only, undiscovered counted never named), the world-map section, the
RTHISTMAP 1 round-trip + tamper/version/range rejection, and Session
integration (five wall examines discover Totality, one plaque read
discovers Smiley, the record round-trips, the pre-record save
self-heals). Two test-side fixes during the run, no game code changed:
the tamper flipped a mask digit that was already 9, and the wall text
assertion needed the visited bit that real travel sets. One frame of
latency by design: the map sync runs before the press is routed in
step(), so a completing press lands on the map on the next frame.
## M16 NPC integration

DONE and PUSHED by the hourly run (Sun 2026-11-08 ~08:00 EST).
Regression 93/93 green, HOST_BENCH_CHECKSUM=2794 (unchanged).
Baseline verified first: clean 92/92 green at 04c832a8 before any edit.
The Southbridge Street locals now know their street, and the roster
NPCs remember the Totality wall. New gameplay/historical_npcs.h: a
knowledge table of eight (local, site) pairs, two sites per local,
covering all three Southbridge sites (June: diner + wall; Rosa:
diner + Betty's; Tomas: diner + wall; Eddie: Betty's + wall). Talking
to a local appends one history remark to the usual rotating line: a
comment for a known site the player has discovered but the local has
not commented on yet (told once, one verified fact per comment:
1948 / diner #812, 2017 / Kai Griffiths and Ryan Gardell, 350
Southbridge Street), else a hint for a known site not yet discovered
(a nudge toward the site, never the fact, never a position). The
street text already names all three sites and tells the player to
examine them, so naming the site in a hint is consistent with the
in-world text; the stricter never-name rule belongs to the historical
map listing (M15), not to NPC chatter. Which comments have been told
persists (RTHISTNPC 1, one told bit per table entry). Talking to a
roster NPC after completing the Totality examine records
RecognizedMural (Direct source) for that subject, and the cook chat
does the same for the Cook; the memory dialogue selection gains a
Recent-priority mural line ("You saw the faces on Southbridge
Street? Totality. Hard to miss once you've seen it.") that fires
once, below every subject-specific line (Vance evidence, cook
victory/usual, engineer quest, Stuggle repeat all still win; Mira
and Eli never get it, so the winter silence stays intact). JNI trio
+ GameActivity key historicalNpcs wired in both persist paths
(UNVERIFIED on device; CRLF preserved via byte-level edit script
/tmp/histnpcs_jni_edit.py; native.cpp is LF-only, GameActivity.java
is CRLF). New suite tests/historical_npcs_tests.cpp (104 checks):
table validation (every site resolves, every comment carries its
fact anchor, no hint gives the fact away), the remark state machine
(comments first, told once, hints repeat, per-local independence),
the RTHISTNPC 1 round-trip + tamper/version/bounds rejection, the
dialogue priority (mural below Vance/cook/engineer/Stuggle, never
for Mira/Eli), and Session integration (June hints then comments,
Mara records the fact and shows the line once, nothing without the
wall first, the cook chat shows it third after victory and usual).
Docs: this M16 record; docs/narrative/npc_memory.md now lists
RecognizedMural as recorded. Next: M17 Android build (Boss's hand),
M18 regression, M19 visual validation, M20 local recognition
testing (Boss's hand).

## Not yet built

M17 Android build (blocked: no toolchain on this VM, Boss's hand),
M18 regression, M19 visual validation, M20 local recognition testing
(Boss's hand).

## Verification levels

Host C++ tests only, as with all prior milestones. JNI/Java/GL wiring is
UNVERIFIED on device until Boss builds on the Pixel. The drawMap change
(8 markers, 1.9 spacing) is host-checked by brace/paren balance only.
