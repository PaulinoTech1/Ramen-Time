#pragma once
#include "walk_cycle.h"
#include "market_space.h" // counter geometry constants for district_look.h, included inside namespace ramen below
#include "restaurant.h"
#include "profiler.h"
#include "scooter.h"
#include <algorithm>
#include "tether.h"
#include "walker_separation.h"
#include "boss_registry.h"
#include <iomanip>
#include <cstring>
#include <limits>
namespace ramen {
// Two hand-authored subareas of the Canal District, not all Worcester or a surveyed map.
// Extended (comedy directive): Kelley Square south of the Canal, Worcester Common
// and Portland Street north of the Market, and the Technocopia interiors (lobby
// and research floor), entered by interaction rather than by a street gate.
enum class AreaId { Market, Canal, KelleySquare, WorcesterCommon, PortlandStreet, TechnocopiaLobby, TechnocopiaResearch, SouthbridgeStreet, NorwichStreet, QuinsigamondLake, ShrewsburyStreet, ElmPark, Count };
#include "district_look.h"
enum class WorldLod { Unloaded, Low, Mid, High };
inline constexpr int kWorldAreas=12,kChunksPerArea=4,kWorldChunks=48,kDetailSlots=2;
// Outdoor chain (west to east): Norwich Street <-> Worcester Common <->
// Portland Street <-> Market <-> Canal <-> Kelley Square <-> Southbridge
// Street <-> Quinsigamond Lake. Each outdoor area has a west and an east gate; an endpoint has
// AreaId::Count on that side. The Technocopia interiors have no street
// gates: the lobby is entered from Portland Street and the research floor
// is reached by the elevator from the lobby. Norwich Street (Broth
// Walkers): downtown, west of the Common; Dead City filmed here in May
// 2024 (8 Norwich Street, Norwich and Foster), so it is the first Broth
// Walker district. Compressed geography: the real Norwich Street sits
// near Main Street, here it anchors the west end of the chain.
// Quinsigamond Lake (Fourteen Seals M2): the east end of the chain, past
// Southbridge Street. The real lake is four miles long between eastern
// Worcester and western Shrewsbury, rowed since 1857 with a 2,000-meter
// course at Regatta Point; here the shallows are the Brine Matriarch's
// broth-testing platform, a condensed-map stand-in for the lake's western
// shore.
// Cross-streets (Historical Worcester M8): the chain is no longer the
// only way across town. Two north/south links join it into loops, both
// verified against real Worcester streets (see the link notes on kAreas):
// Main Street runs from Madison Street at Kelley Square north past the
// Common (City Hall and the Common sit east of Main between Front and
// Franklin Streets), and Green Street enters Kelley Square at its north
// side and runs to Franklin Street, which faces the Common and meets
// Portland Street (Main and Franklin Streets Historic District). The
// Green Street link is drawn from Southbridge Street's north edge as a
// condensed-map shortcut: Green Street proper starts at Kelley Square,
// one area north of where the game draws it. The north gate is z=-8.78
// and the south gate z=+8.78, both at x=0. West/east gates sit at
// x=+/-6. gateSide is the 1.45 disc plus a mouth cap from the gate
// centre to the walk bound, across the arch opening, and it returns
// -1 west, +1 east, -2 south, +2 north.
struct AreaDefinition { AreaId id; const char* name; AreaId west; AreaId east; float westGateX; float eastGateX; AreaId south; AreaId north; const char* southStreet; const char* northStreet; float southGateZ; float northGateZ; };
inline constexpr float kGateTriggerRadius=1.45f;
inline constexpr float kGateTriggerRadiusSq=kGateTriggerRadius*kGateTriggerRadius;
// Walk clamp in DistrictWorld::step. The mouth cap below runs out to
// this same edge.
inline constexpr float kWalkBoundX=7.f;
inline constexpr float kWalkBoundZ=9.28f;
// Half-width of a street-gate arch. drawGateArch draws posts at +/-1.35
// with half-extent 0.14 (outer edge 1.49) and a lintel of half-extent
// 1.5. 1.80 is that frame plus the player radius (0.32): a walker
// pushing straight into a post slides around its collider disc
// (post radius 0.08 + player radius) and ends at lateral 1.75 with
// its body still touching the frame, so a narrower cap left that
// push outside the trigger at the walk bound (Elm Park east,
// open_world_gate_boss, 2026-12-09). It stays clear of the boss
// spots that sit at |z|=2 one unit inside an east/west gate: the
// cap only runs from the gate centre outward. An east gate at x=6
// only keeps |z|<=1.05 inside the disc at x=7, so a straight push
// into the frame used to stay on NEAR GATE with Confirm doing
// nothing.
inline constexpr float kGateMouthHalf=1.80f;
inline constexpr std::array<AreaDefinition,12> kAreas{{
 {AreaId::Market,"Worcester Public Market - Green Street food hall",AreaId::PortlandStreet,AreaId::Canal,-6.f,6.f,AreaId::QuinsigamondLake,AreaId::Count,"Shrewsbury Street",nullptr,8.78f,0.f},
 {AreaId::Canal,"Canal District - Green / Harding link",AreaId::Market,AreaId::KelleySquare,-6.f,6.f,AreaId::NorwichStreet,AreaId::Count,"Foster Street",nullptr,8.78f,0.f},
 {AreaId::KelleySquare,"Kelley Square - the square, the circle, the negotiations",AreaId::Canal,AreaId::SouthbridgeStreet,-6.f,6.f,AreaId::ShrewsburyStreet,AreaId::WorcesterCommon,"Grafton Street","Main Street",8.78f,-8.78f},
 {AreaId::WorcesterCommon,"Worcester Common - Burnside Fountain and Turtle Boy",AreaId::NorwichStreet,AreaId::PortlandStreet,-6.f,6.f,AreaId::KelleySquare,AreaId::ElmPark,"Main Street","Highland Street",8.78f,-8.78f},
 {AreaId::PortlandStreet,"Portland Street - Union Station link, Technocopia",AreaId::WorcesterCommon,AreaId::Market,-6.f,6.f,AreaId::SouthbridgeStreet,AreaId::Count,"Green Street and Franklin Street",nullptr,8.78f,0.f},
 {AreaId::TechnocopiaLobby,"Technocopia Lobby - 44 Portland Street, ground floor",AreaId::Count,AreaId::Count,0.f,0.f,AreaId::Count,AreaId::Count,nullptr,nullptr,0.f,0.f},
 {AreaId::TechnocopiaResearch,"Technocopia Research - Floor 6",AreaId::Count,AreaId::Count,0.f,0.f,AreaId::Count,AreaId::Count,nullptr,nullptr,0.f,0.f},
 {AreaId::SouthbridgeStreet,"Southbridge Street - Miss Ramen and Hurricane Betty's",AreaId::KelleySquare,AreaId::QuinsigamondLake,-6.f,6.f,AreaId::Count,AreaId::PortlandStreet,nullptr,"Green Street and Franklin Street",0.f,-8.78f},
 {AreaId::NorwichStreet,"Norwich Street - Dead City filming location",AreaId::ElmPark,AreaId::WorcesterCommon,-6.f,6.f,AreaId::Count,AreaId::Canal,nullptr,"Foster Street",0.f,-8.78f},
 {AreaId::QuinsigamondLake,"Quinsigamond Lake - the lake shallows, where the broth is tested",AreaId::SouthbridgeStreet,AreaId::ShrewsburyStreet,-6.f,6.f,AreaId::Count,AreaId::Market,nullptr,"Shrewsbury Street",0.f,-8.78f},
 {AreaId::ShrewsburyStreet,"Shrewsbury Street - Restaurant Row, broth bars and red awnings",AreaId::QuinsigamondLake,AreaId::Count,-6.f,0.f,AreaId::Count,AreaId::KelleySquare,nullptr,"Grafton Street",0.f,-8.78f},
 {AreaId::ElmPark,"Elm Park - 1854 Highland Street ponds and red footbridges",AreaId::Count,AreaId::NorwichStreet,0.f,6.f,AreaId::WorcesterCommon,AreaId::Count,"Highland Street",nullptr,8.78f,0.f}
}};
// World-space offset of a directly adjacent area relative to its neighbour:
// areas tile edge-to-edge, because the district floor drawDistrict lays
// down is 16 wide (x) by 21.56 deep (z), in half-extents (8, 10.78). A
// west/east neighbour's centre is 16 away in x, a south/north
// neighbour's centre 21.56 away in z, so the two floors meet at a
// shared seam with no void between them. The z pitch is 2F+1.0 (F=10.28
// the facade offset): the two facing facade rows stand 1.0 apart
// across the seam instead of overlapping in plan (the old 6 pitch put
// a neighbour's row at |z|=1.2, inside the walk rect). The renderer
// draws a loaded neighbour at this offset, and DistrictWorld::refresh
// measures chunk distance in the same world space. A non-neighbour (or
// the area itself) offsets to (0,0); only the current area and its direct
// neighbours are ever placed, so that fallback is never drawn.
inline std::pair<float,float> areaNeighborOffset(AreaId from,AreaId to) {
 // District depth 6: a corrupt from indexed kAreas out of bounds
 // (UBSan), and to==Count matched an interior/endpoint's Count
 // west/east link, offsetting a non-neighbour by a full tile.
 const int f=static_cast<int>(from),t=static_cast<int>(to);
 if(f<0 || f>=kWorldAreas || t<0 || t>=kWorldAreas) return {0.f,0.f};
 const auto& def=kAreas[static_cast<std::size_t>(from)];
 if(to==def.west) return {-16.f,0.f};
 if(to==def.east) return {16.f,0.f};
 if(to==def.south) return {0.f,21.56f};
 if(to==def.north) return {0.f,-21.56f};
 return {0.f,0.f};
}
#include "area_edges.h" // edge representation + deep-water rects (inside namespace ramen)
// Living Worcester Phase B PR1 (Boss doc section 6): the old
// kWorldShops cycle is removed. It presented eight names as the
// "nearest ramen shop" by rendering-chunk index (chunk % 8); five
// of the eight had no enterable venue anywhere, so the guide could
// name a shop that did not exist in the player's district, or at
// all. A misleading information system is worse than none: the
// guide now names only venues the area text itself establishes,
// and a true nearest-venue line can return with the Phase C
// registry. No per-frame pathfinding is introduced.
// The Kettle Warden's pressure house (Susano M4): east side of the Canal
// District. Square here challenges the Warden; the fight is the route to
// the Canal restaurant's liberation.
inline constexpr float kPressureHouseX=5.f,kPressureHouseZ=-2.f;
// The Census Hen's ledger office (Susano M5): west side of Portland
// Street, downtown. Square here challenges the Hen; the fight is the
// route to the downtown restaurant's liberation.
// The Glassbeak's glass garden (Susano M5): east side of Worcester
// Common, clear of the Turtle Boy statue at the center. Square here
// challenges Glassbeak; the fight is the route to the Common
// restaurant's liberation.
inline constexpr float kLedgerOfficeX=-5.f,kLedgerOfficeZ=2.f;
inline constexpr float kGlassGardenX=5.f,kGlassGardenZ=2.f;
// The Chashu Emperor's pork house (Susano M6): west side of Kelley
// Square. Square here challenges the Emperor; the fight is the route
// to the Emperor's Chashu reward (no seal: pigs are optional).
// The Tonkotsu Titan's broth lab (Susano M6): west side of the Canal
// District, beneath the buried canal. Square here challenges the Titan.
// The Truffle Tyrant's truffle house (Susano M6): west side of
// Worcester Common, clear of the Turtle Boy statue at the center.
// Square here challenges the Tyrant.
inline constexpr float kPorkHouseX=-5.f,kPorkHouseZ=-2.f;
inline constexpr float kBrothLabX=-5.f,kBrothLabZ=-2.f;
inline constexpr float kTruffleHouseX=-5.f,kTruffleHouseZ=2.f;
// The final Golden Chicken rematch (Susano M9): west side of the Market,
// the floor where the opening fight was won. Square here challenges the
// Golden Chicken once all fourteen seals are collected. Clear of the
// Market NPCs (Mara at (0,-2), Okafor at (3,-2), Abernathy at (-4,2),
// Silas at (5,0)). The west gate (-6,0) sits 2.24 away, so the rematch
// disc and the gate disc overlap in a lens, but the rematch is
// deliberately NOT a gate guard (see kGateGuards in world_map.h): it
// opens only after all fourteen seals, so guarding would seal the direct
// Market-to-Portland link for the whole campaign behind a boss the party
// cannot challenge yet. When the rematch is available its branch routes
// before travel in the lens.
inline constexpr float kGoldenRematchX=-5.f,kGoldenRematchZ=-2.f;
// Miss Ramen (Historical Worcester M2): west side of Southbridge Street,
// the 1948 Worcester Lunch Car #812 homage. Hurricane Betty's: east side,
// the only commercial establishment that does not sell ramen.
inline constexpr float kMissRamenX=-5.f,kMissRamenZ=-2.f;
inline constexpr float kHurricaneBettysX=5.f,kHurricaneBettysZ=-2.f;
// Totality (Art of Worcester M3): the mural on the exterior side wall of
// George's Coney Island (in-game: George's Coney Counter), 158 Southbridge
// Street. Center of the street's north side, clear of Miss Ramen (west)
// and Hurricane Betty's (east).
inline constexpr float kTotalityWallX=0.f,kTotalityWallZ=-2.f;
// The Ramen Convergence (Susano M10): east side of Worcester Common,
// north of the glass garden, clear of the Turtle Boy statue at the
// center (0,0) and of the east gate (6,0). Square here begins the
// Convergence once all fourteen seals are collected and the Golden
// Chicken is beaten; seven bowls, two seals each, unlock Limitless Ajitama.
inline constexpr float kConvergenceX=5.f,kConvergenceZ=-2.f;
// Worcester Common (Historical Worcester M9): the Common itself, examined
// from the City Hall steps on the west side north, clear of Turtle Boy at
// the center and of the Convergence circle east. The truffle house sits
// four units south; the boss trigger routes first in Session.
inline constexpr float kWorcesterCommonX=-5.f,kWorcesterCommonZ=-2.f;
// Union Station (Historical Worcester M10): the 1911 station, examined
// from Portland Street's east side north, clear of the Census Hen's
// ledger office west (-5,2) and of the Salisbury Mansion marker (2,-2).
// The east gate (6,0) sits 2.24 away, so Session guards the branch
// with the M2 gate rule exactly as the Totality wall and the Common do.
inline constexpr float kUnionStationX=5.f,kUnionStationZ=-2.f;
// The Rail Conductor's platform (Fourteen Seals M1): Portland Street's
// east side south (5,2), the station's south platform. 4.0 from the
// Union Station examine (5,-2) and 2.24 from the east gate (6,0), so
// the Conductor GUARDS the east gate (see kGateGuards in world_map.h):
// the party cannot travel to the Market until the Conductor is beaten,
// the fight routes before the examine and before travel, and the old M2
// gate rule (gate wins over boss) no longer applies to this branch.
inline constexpr float kRailPlatformX=5.f,kRailPlatformZ=2.f;
// Mechanics Hall (Historical Worcester M11): the 1857 concert hall,
// examined from Worcester Common's north-center-east (2,-2), on the
// Main Street side of the Common next to City Hall. Clear of the 1850
// convention marker (-2,-2) by 4.0, the Burnside plaque (2,1) by 3.0,
// Turtle Boy (0,0) by 2.83, and the Convergence circle (5,-2) by 3.0.
// The Common has no north gate; the nearest gate, east (6,0), sits
// 4.47 away, well outside the radius-2 trigger, so no gate conflict
// exists. Session still guards the branch with the M2 gate rule for
// consistency with the other landmarks.
inline constexpr float kMechanicsHallX=2.f,kMechanicsHallZ=-2.f;
// Blackstone Canal (Historical Worcester M12): the buried canal,
// examined from the Harding Street trace on the Canal District's west
// side south (-5,2), where blue paving marks the canal bed. The trace
// moved here from the east side south (5,2): Mr. Vance stands at (3,2),
// exactly 2.0 from the east spot, inside the radius-2 trigger, so a
// press at Vance examined the canal instead of talking to him and broke
// the npc_memory suite. Clearances at the west spot: the Tonkotsu
// Titan's broth lab (-5,-2) sits 4.0 away and its boss trigger routes
// first; the Kettle Warden's pressure house (5,-2) sits 10.8 away; the
// canal marker egg (0,-2) sits 6.4 away and the fixed landmarks route
// before the eggs; Priya stands at (0,2), 5.0 away, Dev at (-3,0), 2.83
// away, and the landmarks route before NPC talk. The west gate (-6,0)
// sits 2.24 away, inside the trigger's reach for a player standing at
// the gate, so Session guards this branch with the M2 gate rule exactly
// as Union Station does.
inline constexpr float kBlackstoneCanalX=-5.f,kBlackstoneCanalZ=2.f;
// Bancroft Tower (Historical Worcester M13): the 1900 stone memorial
// tower, examined from Worcester Common's west side center (-4,0), the
// condensed-map stand-in for Salisbury Park. Clearances: the truffle
// house (-5,2) sits 2.24 away and its boss trigger routes first; the
// Worcester Common examine (-5,-2) sits 2.24 away and routes before
// this branch; the Elm Park marker (-2,2) and the 1850 convention
// marker (-2,-2) sit 2.83 away and the fixed landmarks route before
// the eggs; Turtle Boy (0,0) sits 4.0 away; the Convergence circle
// (5,-2) and the glass garden (5,2) sit 9.22 away. The west gate
// (-6,0) sits 2.0 away: the gate's radius-1 zone and the tower's
// radius-2 zone overlap, so Session guards this branch with the M2
// gate rule exactly as the Common, the station, and the canal do.
inline constexpr float kBancroftTowerX=-4.f,kBancroftTowerZ=0.f;
// Green Hill Park (Historical Worcester M14): Worcester's largest
// park, examined from the Market's center-east (2,0), the
// condensed-map stand-in for its east-side grounds; the real park
// sits in eastern Worcester. Clearances: Mara (0,-2) sits 2.83 away
// and Okafor (3,-2) 2.24 away, both outside the NPC talk radius of 2;
// Silas (5,0) sits 3.0 away; the Golden Chicken rematch (-5,-2)
// sits 7.28 away and its boss trigger routes first; the Smiley
// plaque (0,2) sits 2.83 away and the Valentines plaque (3,2) 2.24
// away, both outside the egg radius of 1.5. The east gate (6,0)
// sits 4.0 away, well outside the trigger, so no gate conflict
// exists; Session still guards the branch with the M2 gate rule for
// consistency with the other landmarks.
inline constexpr float kGreenHillParkX=2.f,kGreenHillParkZ=0.f;
// The Green Street doors (Boss play-test 2026-12-13: the Market front must be a place you can
// return to): Market only, radius 2, on the hall's south side west of the lake gate. Geno (-3,4)
// sits 3.9 away, outside the talk radius; the south gate (0,8.78) sits 4.1 away, outside its 3.2
// approach; the west planter (-6,3.5) sits 4.7 away. Confirm here steps out to 160 Green Street.
inline constexpr float kMarketFrontDoorX=-4.f,kMarketFrontDoorZ=7.8f;
// The Brine Matriarch's lake shallows (Fourteen Seals M2): Quinsigamond
// Lake's east side south (5,2), the broth-testing platform. 11.18 from
// the west gate (-6,0), so no gate conflict exists; the lake holds no
// other landmark, egg, or fixed NPC. Square here challenges the Matriarch.
inline constexpr float kLakeShallowsX=3.2f,kLakeShallowsZ=4.2f; // Moved clear of Lake east gate (6,0) to Shrewsbury Street (d2=25.48 > 9.6)
// The Chalk Comb's geometry hall: Worcester Common south side (0,5.3),
// toward Main Street and Clark University.
inline constexpr float kGeometryHallX=0.f,kGeometryHallZ=8.48f;
// The Lattice Bantam's machine shop: Norwich Street (3,3), toward
// Worcester Polytechnic Institute.
inline constexpr float kMachineShopX=3.f,kMachineShopZ=3.f;
// The Blizzard Broody's Elm Park snowfield: Worcester Common (0,-3.5),
// toward Highland Street and Elm Park.
inline constexpr float kElmParkX=0.f,kElmParkZ=-3.5f;
// The Orchard Hen's Green Hill Park orchard: Quinsigamond Lake (3,-3),
// toward Green Hill Park.
inline constexpr float kOrchardX=3.f,kOrchardZ=-3.f;
// The Chimney Rooster's Vernon Hill chimneyworks: Southbridge Street
// (0,3), toward Vernon Hill.
inline constexpr float kChimneyworksX=0.f,kChimneyworksZ=3.f;
// The Bellringer's Holy Cross bell tower: Worcester Common (-4,9.98),
// toward the College of the Holy Cross.
// Living Worcester Phase D: the Bell Chamber trigger centre moves
// inside the walk bounds (was z 9.98, centre unreachable, approach
// tolerance asymmetric; accessibility register FAIL). The disc
// still clears the Proof Kitchen disc (4.02 apart) and the south
// gate (4.0 apart); no gate guard changes.
inline constexpr float kBellTowerX=-4.f,kBellTowerZ=8.9f;
// The Archivist Chick's downtown library stacks: Kelley Square (3,-3),
// toward the downtown library.
inline constexpr float kLibraryStacksX=3.f,kLibraryStacksZ=-3.f;
// The Broth Broker's Shrewsbury Street trading floor: Market (5,3),
// toward Shrewsbury Street.
inline constexpr float kTradingFloorX=5.f,kTradingFloorZ=3.f;
// The Lantern Fowl's Lincoln Square lantern house: Portland Street
// (-5,-2), toward Lincoln Square.
inline constexpr float kLanternHouseX=-5.f,kLanternHouseZ=-2.f;
// Technocopia (Day 3 G4): the makerspace at 44 Portland Street. The
// entrance is the recessed glass doorway in the Printers Building north
// facade at x = 2, with a low stoop at (2,-9.98) (scenes/portland_scene.h:
// kPortlandEntranceX, stoop at (2,-9.98)). The entry trigger is centred
// on the stoop, outside the walk bound (z = -9.28), like the bell tower
// trigger (-4,9.98) on the Common: the player stands at z = -9.28,
// 0.7 from the centre. Clearances from the entry centre: the Salisbury
// Mansion marker (2,-2) 7.98 away, Union Station (5,-2) 8.53, the east
// gate (6,0) 10.75, the lantern house (-5,-2) 10.62, the rail platform
// (5,2) 12.35, the ledger office (-5,2) 13.88, the west gate 12.79, the
// south gate (0,8.78) 18.87, so no landmark, plaque, egg, or gate conflict
// exists and no gate guard is needed. The lobby exit (left, -5,0) and
// the elevator (right, 5,0) are the frozen centres from
// scenes/technocopia_scene.h; both floors share the elevator trigger.
// Entry spawns the party at x = -5, inside the exit trigger, and the
// elevator spawns at x = 5, inside the elevator trigger; requireRelease
// keeps the entering press from firing the exit or elevator, so a second
// deliberate press is needed to turn straight around.
inline constexpr float kTechnocopiaEntranceX=2.f,kTechnocopiaEntranceZ=-9.98f;
inline constexpr float kTechnocopiaLobbyExitX=-5.f,kTechnocopiaLobbyExitZ=0.f;
inline constexpr float kTechnocopiaElevatorX=5.f,kTechnocopiaElevatorZ=0.f;
inline constexpr float kTechnocopiaLobbyElevatorX=kTechnocopiaElevatorX,kTechnocopiaLobbyElevatorZ=kTechnocopiaElevatorZ;
inline constexpr float kTechnocopiaFloor6ElevatorX=kTechnocopiaElevatorX,kTechnocopiaFloor6ElevatorZ=kTechnocopiaElevatorZ;
// The lobby bulletin board (interiors depth 2026-12-09): wall mounted
// on the south wall at (0,3.7), the drawn placement in
// scenes/technocopia_scene.h (kTechnocopiaBulletinPlacement, pinned
// equal in tests/interiors_depth_tests.cpp). Confirm within radius 2
// reads the authored signage rotation. Clearances: Hana and Victor
// stand at (+/-6.5,3.5), Sam at (0,-1.5), the exit and elevator
// triggers 7.4 and 6.2 away, so no talk or door press is shadowed.
inline constexpr float kTechnocopiaBulletinX=0.f,kTechnocopiaBulletinZ=3.7f;
// American Antiquarian Society (Historical Worcester M14): the 1812
// learned society, examined from Norwich Street's north-center
// (0,-2), the condensed-map stand-in for 185 Salisbury Street.
// Norwich Street holds no other landmark, no Easter egg, no boss
// trigger, and no fixed NPC, so nothing overlaps the radius-2
// trigger; the east gate (6,0) sits 6.32 away. Session still guards
// the branch with the M2 gate rule for consistency.
inline constexpr float kAntiquarianX=0.f,kAntiquarianZ=-2.f;
#include "sites.h"
struct WorldLandmark { const char* name; const char* blurb; };
inline constexpr std::array<WorldLandmark,7> kWorldLandmarks{{
 {"Great Bowl Valley","the valley neighborhood, where the broth runs deep"},
 {"Worcester Broth Center","downtown, where every deal closes over noodles"},
 {"The Scroll & Bowl Library","traditional ramen shop aesthetics mixed with an archival theme"},
 {"Venture Slurp","the tech hub, where everyone aggressively slurps noodles while coding"},
 {"The Chashu Collective","melt-in-your-mouth braised pork belly (chashu); rare bowls, antique chopsticks, vintage ramen merch"},
 {"Bocado Tare Bar","mix and match small, modular flavor shots for your ramen bowls"},
 {"Wachusett Stock Yard","cooking stock and live livestock, the same word twice"},
}}; // Real Worcester places, ramen-ified. Bocado Tare Bar's flavor-shot mixing is a future
// gameplay hook, not a mechanic yet. The Chashu Collective was named once; the duplicate
// in the request was the same entry twice.
inline bool validWorldDefinitions() {
 for(int i=0;i<kWorldAreas;i++) { const auto& a=kAreas[static_cast<std::size_t>(i)]; if(static_cast<int>(a.id)!=i || !a.name || !*a.name) return false; }
 // The outdoor chain is bidirectional: every west/east link is reciprocated.
 for(int i=0;i<kWorldAreas;i++) { const auto& a=kAreas[static_cast<std::size_t>(i)];
  if(a.west!=AreaId::Count) { const auto& w=kAreas[static_cast<std::size_t>(a.west)]; if(w.east!=a.id || a.westGateX>=0) return false; }
  if(a.east!=AreaId::Count) { const auto& e=kAreas[static_cast<std::size_t>(a.east)]; if(e.west!=a.id || a.eastGateX<=0) return false; }
  if(a.west==AreaId::Count && a.westGateX!=0.f) return false;
  if(a.east==AreaId::Count && a.eastGateX!=0.f) return false;
  // Cross-street links are bidirectional too, and every one is named:
  // the street name is the verified link, not decoration.
  if(a.south!=AreaId::Count) { const auto& s=kAreas[static_cast<std::size_t>(a.south)]; if(s.north!=a.id || a.southGateZ<=0 || a.southStreet==nullptr || !*a.southStreet) return false; }
  if(a.north!=AreaId::Count) { const auto& n=kAreas[static_cast<std::size_t>(a.north)]; if(n.south!=a.id || a.northGateZ>=0 || a.northStreet==nullptr || !*a.northStreet) return false; }
  if(a.south==AreaId::Count && (a.southGateZ!=0.f || a.southStreet!=nullptr)) return false;
  if(a.north==AreaId::Count && (a.northGateZ!=0.f || a.northStreet!=nullptr)) return false;
 }
 // Interiors have no street gates.
 for(int i=5;i<7;i++) if(kAreas[static_cast<std::size_t>(i)].west!=AreaId::Count || kAreas[static_cast<std::size_t>(i)].east!=AreaId::Count || kAreas[static_cast<std::size_t>(i)].south!=AreaId::Count || kAreas[static_cast<std::size_t>(i)].north!=AreaId::Count) return false;
 return true;
}
struct WorldWalker { float x{},z{1.5f}; };
struct WorldProp { float x{},y{},z{},sx{},sy{},sz{},r{},g{},b{}; };
struct ChunkDetail { int chunk{-1},count{}; WorldLod lod{WorldLod::Unloaded}; std::array<WorldProp,8> props{}; };
// Solid exploration props (Boss playtest 2026-12-08: "Every object
// here the player can walk through"). Exploration movement had no
// prop collision at all outside the Market counter AABB: scene props
// were visual only. This shared table registers the solid prop at
// each boss/landmark trigger centre (the small house/hall/marker the
// scene draws there), the Burnside Fountain basin, and the Common
// trees, for every area. Radius is the prop footprint; the player
// radius (0.32) is added at resolve time. Trigger discs are radius
// 2, so a 0.45 prop never blocks reaching its own trigger. Flat
// ground dressing, flat examine markers on the main paths (Green
// Hill, Golden rematch, Bancroft miniature), gate plates, and
// facade rows outside the walk bounds are deliberately not colliders.
struct PropCollider { AreaId area; float x; float z; float r; const char* name; };
inline constexpr std::array<PropCollider,226> kPropColliders{{
 {AreaId::WorcesterCommon,0.f,0.f,1.25f,"Burnside Fountain basin"},
 {AreaId::WorcesterCommon,-6.8f,3.4f,0.5f,"Common tree planter"},
 {AreaId::WorcesterCommon,6.8f,3.4f,0.5f,"Common tree planter"},
 {AreaId::WorcesterCommon,-6.8f,-3.4f,0.5f,"Common tree planter"},
 {AreaId::WorcesterCommon,6.8f,-3.4f,0.5f,"Common tree planter"},
 {AreaId::WorcesterCommon,-3.5f,-3.5f,0.5f,"Common tree planter"},
 {AreaId::WorcesterCommon,3.5f,-3.5f,0.5f,"Common tree planter"},
 {AreaId::WorcesterCommon,2.5f,3.5f,0.5f,"Common tree planter"},
 {AreaId::WorcesterCommon,kGlassGardenX,kGlassGardenZ,0.45f,"glass garden"},
 {AreaId::WorcesterCommon,kTruffleHouseX,kTruffleHouseZ,0.45f,"truffle house"},
 {AreaId::WorcesterCommon,kGeometryHallX,kGeometryHallZ,0.3f,"geometry hall"},
 {AreaId::WorcesterCommon,kMechanicsHallX,kMechanicsHallZ,0.45f,"Mechanics Hall marker"},
 {AreaId::Canal,kPressureHouseX,kPressureHouseZ,0.45f,"pressure house"},
 {AreaId::Canal,4.01f,-2.9f,0.25f,"Harding Kettle porch west post"},
 {AreaId::Canal,5.99f,-2.9f,0.25f,"Harding Kettle porch east post"},
 {AreaId::Canal,6.45f,-2.9f,0.3f,"Harding Kettle menu board"},
 {AreaId::Canal,kBrothLabX,kBrothLabZ,0.45f,"broth lab"},
 {AreaId::PortlandStreet,kLedgerOfficeX,kLedgerOfficeZ,0.45f,"ledger office"},
 {AreaId::PortlandStreet,kLanternHouseX,kLanternHouseZ,0.45f,"lantern house"},
 {AreaId::PortlandStreet,kRailPlatformX,kRailPlatformZ,0.45f,"rail platform marker"},
 {AreaId::PortlandStreet,kUnionStationX,kUnionStationZ,0.45f,"Union Station marker"},
 {AreaId::KelleySquare,kPorkHouseX,kPorkHouseZ,0.45f,"pork house"},
 {AreaId::KelleySquare,kLibraryStacksX,kLibraryStacksZ,0.45f,"library stacks"},
 {AreaId::SouthbridgeStreet,kMissRamenX,kMissRamenZ,0.45f,"Miss Ramen diner"},
 {AreaId::SouthbridgeStreet,-5.95f,-2.9f,0.25f,"Miss Ramen entrance west post"},
 {AreaId::SouthbridgeStreet,-4.15f,-2.9f,0.2f,"Miss Ramen entrance east post"},
 {AreaId::SouthbridgeStreet,-3.65f,-2.9f,0.3f,"Miss Ramen menu board"},
 {AreaId::SouthbridgeStreet,kHurricaneBettysX,kHurricaneBettysZ,0.45f,"Hurricane Betty's"},
 {AreaId::SouthbridgeStreet,kTotalityWallX,kTotalityWallZ,0.45f,"Totality wall"},
 {AreaId::SouthbridgeStreet,kChimneyworksX,kChimneyworksZ,0.45f,"chimneyworks"},
 {AreaId::NorwichStreet,kMachineShopX,kMachineShopZ,0.45f,"machine shop"},
 {AreaId::NorwichStreet,kAntiquarianX,kAntiquarianZ,0.45f,"Antiquarian Society marker"},
 {AreaId::QuinsigamondLake,kOrchardX,kOrchardZ,0.45f,"orchard marker"},
 {AreaId::ShrewsburyStreet,kTradingFloorX,kTradingFloorZ,0.45f,"trading floor"},
 // Union of PR #56 dressing props and PR #57 host audit (2026-12-09):
 // #56 entries win on overlap (arrival-clearance radius caps kept);
 // #57-only props imposed except street-sign posts and the Bancroft
 // miniature, which stay decorative per #56 proof (pin pocket at the
 // gate arch post; examiner pushed into the Truffle Tyrant disc).
 // #57 tasting-counter side discs dropped: with #56 centre disc they
 // form a pocket that pins the approach (playability_fixes).
 // Dressing props (Boss, 2026-12-09): the PR #21 gap closed. Every
 // solid-looking dressing prop inside the walk bounds is imposed:
 // planters, pedestals, islands, counters, tables, furniture, cabinets.
 // Flat ground dressing, overhead awnings/canopies/signs, facade-band
 // props outside the walk bounds, and the Elm Park footbridge deck
 // (crossed on foot) stay walkable by design. Gate arch posts and
 // Gate arch posts are table entries below.
 {AreaId::Market,-6.f,3.5f,0.3f,"Market planter"},
 {AreaId::Market,6.f,3.5f,0.3f,"Market planter"},
 {AreaId::WorcesterCommon,-2.f,-2.f,0.3f,"history pedestal"},
 {AreaId::WorcesterCommon,2.f,1.f,0.03f,"history pedestal"}, // radius capped by east arrival formation clearance
 {AreaId::WorcesterCommon,-2.f,2.f,0.3f,"history pedestal"},
 {AreaId::WorcesterCommon,0.f,-3.5f,0.55f,"snowfield mounds"},
 {AreaId::PortlandStreet,3.5f,-2.5f,0.14f,"canopy post"},
  {AreaId::TechnocopiaLobby,0.f,-2.6f,0.55f,"reception desk"},
 {AreaId::TechnocopiaLobby,-3.f,2.5f,0.22f,"lobby column"},
 {AreaId::TechnocopiaLobby,3.f,2.5f,0.22f,"lobby column"},
 {AreaId::TechnocopiaLobby,-4.f,2.8f,0.15f,"delivery tote"},
 {AreaId::TechnocopiaLobby,4.f,2.8f,0.15f,"cardboard stack"},
 {AreaId::TechnocopiaLobby,-2.f,2.8f,0.15f,"folded sign"},
 {AreaId::TechnocopiaLobby,2.f,2.2f,0.12f,"rolling stool"},
 {AreaId::TechnocopiaLobby,6.55f,0.f,0.55f,"elevator housing"},
 {AreaId::TechnocopiaResearch,6.55f,0.f,0.55f,"elevator housing"},
 {AreaId::TechnocopiaResearch,-6.f,-3.f,0.5f,"research desk"},
 {AreaId::TechnocopiaResearch,-3.f,-3.f,0.5f,"research desk"},
 {AreaId::TechnocopiaResearch,0.f,-3.f,0.5f,"research desk"},
 {AreaId::TechnocopiaResearch,3.f,-3.f,0.5f,"research desk"},
 {AreaId::TechnocopiaResearch,6.f,-3.f,0.5f,"research desk"},
 {AreaId::TechnocopiaResearch,-2.2f,0.f,0.55f,"research bench"},
 {AreaId::TechnocopiaResearch,2.2f,1.2f,0.55f,"research bench"},
 {AreaId::TechnocopiaResearch,-6.8f,2.f,0.32f,"research pillar"},
 {AreaId::TechnocopiaResearch,-5.5f,2.8f,0.32f,"research pillar"},
 {AreaId::TechnocopiaResearch,0.f,2.8f,0.32f,"research pillar"},
 {AreaId::TechnocopiaResearch,5.5f,2.8f,0.32f,"research pillar"},
 {AreaId::TechnocopiaResearch,6.8f,2.f,0.32f,"research pillar"},
 {AreaId::NorwichStreet,-2.2f,-1.8f,0.14f,"lamp post"},
 {AreaId::NorwichStreet,2.4f,1.4f,0.14f,"lamp post"},
 {AreaId::NorwichStreet,5.4f,3.5f,0.2f,"film stand"},
 {AreaId::QuinsigamondLake,-4.f,8.78f,0.45f,"shore stones"},
 {AreaId::QuinsigamondLake,-2.f,8.93f,0.4f,"reed bed"},
 {AreaId::QuinsigamondLake,7.f,8.78f,0.14f,"deck guardrail post"},
 {AreaId::ShrewsburyStreet,0.f,-2.5f,0.7f,"tasting hall counter"},
 {AreaId::ShrewsburyStreet,-3.6f,2.6f,0.35f,"patio table"},
 {AreaId::ShrewsburyStreet,3.6f,2.6f,0.35f,"patio table"},
 {AreaId::ElmPark,0.f,-2.5f,0.6f,"ramen kiosk"},
 // Elm Park pond water (district visual depth 2): the twin pond
 // marks were walkable surface; the footbridge exemption in the
 // prop-collision audit states the player crosses on the bridge.
 // Three circles per pond impose the water and leave the bridge
 // lane (z=1.8, |x|<=1.5) clear.
 // East pond: the east gate's approach corridor (x>=3.8, |z|<=1.6,
 // gate_mouth_traversal) crosses the pond's east shore, so the east
 // water is imposed from its centre westward and the gate lanes stay
 // walkable.
 // Human traversal sweep 2026-12-11: the circles now sit flush inside
 // the deep-water rects (area_edges.h kDeepWaterRects). They used to
 // bulge 0.1-0.25 past the drawn rim, a bump in the shore where the
 // circle push-out and the shore slide fought, pinning a player who
 // held the stick at the south gate from the east arrival.
 {AreaId::ElmPark,2.6f,1.8f,0.6f,"east pond water"},
 {AreaId::ElmPark,2.7f,0.9f,0.5f,"east pond water"},
 {AreaId::ElmPark,2.7f,2.7f,0.5f,"east pond water"},
 {AreaId::ElmPark,-3.2f,1.2f,0.8f,"west pond water"},
 {AreaId::ElmPark,-3.2f,2.4f,0.8f,"west pond water"},
 {AreaId::ElmPark,-4.3f,1.8f,0.8f,"west pond water"},
 // WooBox cabinets (wooboxes.h) and heritage plaque posts
 // (worcester_wave3_lore.h), drawn in native.cpp.
 {AreaId::Market,5.2f,5.2f,0.3f,"WooBox cabinet"},
 {AreaId::Canal,0.f,5.8f,0.05f,"WooBox cabinet"}, // radius capped by south arrival formation clearance
 {AreaId::KelleySquare,-4.5f,5.2f,0.3f,"WooBox cabinet"},
 {AreaId::WorcesterCommon,4.5f,5.2f,0.3f,"WooBox cabinet"},
 {AreaId::PortlandStreet,4.2f,5.2f,0.3f,"WooBox cabinet"},
 {AreaId::SouthbridgeStreet,-4.2f,5.2f,0.3f,"WooBox cabinet"},
 {AreaId::NorwichStreet,4.2f,-5.2f,0.3f,"WooBox cabinet"},
 {AreaId::QuinsigamondLake,-4.2f,5.2f,0.3f,"WooBox cabinet"},
 {AreaId::ShrewsburyStreet,4.2f,-4.8f,0.3f,"WooBox cabinet"},
 {AreaId::ElmPark,4.2f,4.8f,0.3f,"WooBox cabinet"},
 {AreaId::ShrewsburyStreet,-4.2f,4.2f,0.16f,"heritage plaque post"},
 {AreaId::ElmPark,-4.2f,4.2f,0.16f,"heritage plaque post"},
 {AreaId::NorwichStreet,-4.2f,4.8f,0.16f,"heritage plaque post"},
 {AreaId::WorcesterCommon,-4.5f,5.2f,0.16f,"heritage plaque post"},
 {AreaId::KelleySquare,4.5f,4.8f,0.16f,"heritage plaque post"},
 {AreaId::Canal,-4.5f,5.2f,0.16f,"heritage plaque post"},
 {AreaId::PortlandStreet,-4.2f,5.2f,0.16f,"heritage plaque post"},
 {AreaId::Canal,4.5f,5.2f,0.16f,"heritage plaque post"},
 // Gate arch posts (drawGateArch in native.cpp, posts half 0.14 at
 // +/-1.35 lateral from each gate centre), in the table so pathfinding
 // and arrival-clearance checks see the same posts the player does.
 {AreaId::Market,-6.00f,-1.35f,0.08f,"gate arch post"},
 {AreaId::Market,-6.00f,1.35f,0.08f,"gate arch post"},
 {AreaId::Market,6.00f,-1.35f,0.08f,"gate arch post"},
 {AreaId::Market,6.00f,1.35f,0.08f,"gate arch post"},
 {AreaId::Market,-1.35f,8.78f,0.08f,"gate arch post"},
 {AreaId::Market,1.35f,8.78f,0.08f,"gate arch post"},
 {AreaId::Canal,-6.00f,-1.35f,0.08f,"gate arch post"},
 {AreaId::Canal,-6.00f,1.35f,0.08f,"gate arch post"},
 {AreaId::Canal,6.00f,-1.35f,0.08f,"gate arch post"},
 {AreaId::Canal,6.00f,1.35f,0.08f,"gate arch post"},
 {AreaId::Canal,-1.35f,8.78f,0.08f,"gate arch post"},
 {AreaId::Canal,1.35f,8.78f,0.08f,"gate arch post"},
 {AreaId::KelleySquare,-6.00f,-1.35f,0.08f,"gate arch post"},
 {AreaId::KelleySquare,-6.00f,1.35f,0.08f,"gate arch post"},
 {AreaId::KelleySquare,6.00f,-1.35f,0.08f,"gate arch post"},
 {AreaId::KelleySquare,6.00f,1.35f,0.08f,"gate arch post"},
 {AreaId::KelleySquare,-1.35f,8.78f,0.08f,"gate arch post"},
 {AreaId::KelleySquare,1.35f,8.78f,0.08f,"gate arch post"},
 {AreaId::KelleySquare,-1.35f,-8.78f,0.08f,"gate arch post"},
 {AreaId::KelleySquare,1.35f,-8.78f,0.08f,"gate arch post"},
 {AreaId::WorcesterCommon,-6.00f,-1.35f,0.08f,"gate arch post"},
 {AreaId::WorcesterCommon,-6.00f,1.35f,0.08f,"gate arch post"},
 {AreaId::WorcesterCommon,6.00f,-1.35f,0.08f,"gate arch post"},
 {AreaId::WorcesterCommon,6.00f,1.35f,0.08f,"gate arch post"},
 {AreaId::WorcesterCommon,-1.35f,8.78f,0.08f,"gate arch post"},
 {AreaId::WorcesterCommon,1.35f,8.78f,0.08f,"gate arch post"},
 {AreaId::WorcesterCommon,-1.35f,-8.78f,0.08f,"gate arch post"},
 {AreaId::WorcesterCommon,1.35f,-8.78f,0.08f,"gate arch post"},
 {AreaId::PortlandStreet,-6.00f,-1.35f,0.08f,"gate arch post"},
 {AreaId::PortlandStreet,-6.00f,1.35f,0.08f,"gate arch post"},
 {AreaId::PortlandStreet,6.00f,-1.35f,0.08f,"gate arch post"},
 {AreaId::PortlandStreet,6.00f,1.35f,0.08f,"gate arch post"},
 {AreaId::PortlandStreet,-1.35f,8.78f,0.08f,"gate arch post"},
 {AreaId::PortlandStreet,1.35f,8.78f,0.08f,"gate arch post"},
 {AreaId::SouthbridgeStreet,-6.00f,-1.35f,0.08f,"gate arch post"},
 {AreaId::SouthbridgeStreet,-6.00f,1.35f,0.08f,"gate arch post"},
 {AreaId::SouthbridgeStreet,6.00f,-1.35f,0.08f,"gate arch post"},
 {AreaId::SouthbridgeStreet,6.00f,1.35f,0.08f,"gate arch post"},
 {AreaId::SouthbridgeStreet,-1.35f,-8.78f,0.08f,"gate arch post"},
 {AreaId::SouthbridgeStreet,1.35f,-8.78f,0.08f,"gate arch post"},
 {AreaId::NorwichStreet,-6.00f,-1.35f,0.08f,"gate arch post"},
 {AreaId::NorwichStreet,-6.00f,1.35f,0.08f,"gate arch post"},
 {AreaId::NorwichStreet,6.00f,-1.35f,0.08f,"gate arch post"},
 {AreaId::NorwichStreet,6.00f,1.35f,0.08f,"gate arch post"},
 {AreaId::NorwichStreet,-1.35f,-8.78f,0.08f,"gate arch post"},
 {AreaId::NorwichStreet,1.35f,-8.78f,0.08f,"gate arch post"},
 {AreaId::QuinsigamondLake,-6.00f,-1.35f,0.08f,"gate arch post"},
 {AreaId::QuinsigamondLake,-6.00f,1.35f,0.08f,"gate arch post"},
 {AreaId::QuinsigamondLake,6.00f,-1.35f,0.08f,"gate arch post"},
 {AreaId::QuinsigamondLake,6.00f,1.35f,0.08f,"gate arch post"},
 {AreaId::QuinsigamondLake,-1.35f,-8.78f,0.08f,"gate arch post"},
 {AreaId::QuinsigamondLake,1.35f,-8.78f,0.08f,"gate arch post"},
 {AreaId::ShrewsburyStreet,-6.00f,-1.35f,0.08f,"gate arch post"},
 {AreaId::ShrewsburyStreet,-6.00f,1.35f,0.08f,"gate arch post"},
 {AreaId::ShrewsburyStreet,-1.35f,-8.78f,0.08f,"gate arch post"},
 {AreaId::ShrewsburyStreet,1.35f,-8.78f,0.08f,"gate arch post"},
 {AreaId::ElmPark,6.00f,-1.35f,0.08f,"gate arch post"},
 {AreaId::ElmPark,6.00f,1.35f,0.08f,"gate arch post"},
 {AreaId::ElmPark,-1.35f,8.78f,0.08f,"gate arch post"},
 {AreaId::ElmPark,1.35f,8.78f,0.08f,"gate arch post"},
 // PR #57 host-audit additions not already imposed above:
 {AreaId::Canal,-3.0f,2.2f,0.45f,"Copper Spoon table"},
 {AreaId::KelleySquare,-4.25f,0.9f,0.25f,"Kelley planter"},
 {AreaId::KelleySquare,-4.25f,-0.5f,0.25f,"Kelley planter"},
 {AreaId::KelleySquare,-1.3f,-0.7f,0.25f,"Kelley planter"},
 {AreaId::KelleySquare,-1.3f,1.1f,0.25f,"Kelley planter"},
 {AreaId::KelleySquare,4.25f,-0.9f,0.25f,"Kelley planter"},
 {AreaId::KelleySquare,4.25f,0.5f,0.25f,"Kelley planter"},
 {AreaId::KelleySquare,1.3f,0.7f,0.25f,"Kelley planter"},
 {AreaId::KelleySquare,1.3f,-1.1f,0.25f,"Kelley planter"},
 {AreaId::WorcesterCommon,-3.6f,0.f,0.3f,"Common wall"},
 {AreaId::WorcesterCommon,-0.3f,-3.5f,0.20f,"snowfield block"},
 {AreaId::WorcesterCommon,0.3f,-3.5f,0.20f,"snowfield block"},
 {AreaId::QuinsigamondLake,2.0f,1.4f,0.45f,"Lake dock"},
 {AreaId::QuinsigamondLake,-4.2f,8.6f,0.55f,"Lake shoreline rocks"},
 {AreaId::QuinsigamondLake,-3.1f,8.8f,0.55f,"Lake shoreline rocks"},
 {AreaId::QuinsigamondLake,3.2f,4.2f,0.45f,"brine shack counter"},
 {AreaId::ElmPark,0.f,-3.5f,0.45f,"snowfield kiosk counter"},
 {AreaId::WorcesterCommon,kBellTowerX,kBellTowerZ,0.45f,"bell tower counter"},
 {AreaId::Market,-5.f,-2.f,0.45f,"Golden rematch counter"},
 // Living Worcester Phase D1 entrance frames (Portland Street and
 // Worcester Common): posts and menu boards at the functional
 // triggers, imposed like the Harding Kettle porch. The approach
 // lane between the posts stays clear.
 {AreaId::PortlandStreet,-5.99f,1.1f,0.25f,"Ledger & Ladle entrance west post"},
 {AreaId::PortlandStreet,-4.01f,1.1f,0.25f,"Ledger & Ladle entrance east post"},
 {AreaId::PortlandStreet,-3.55f,1.1f,0.3f,"Ledger & Ladle menu board"},
 {AreaId::PortlandStreet,4.01f,1.1f,0.25f,"Track Two entrance west post"},
 {AreaId::PortlandStreet,5.99f,1.1f,0.25f,"Track Two entrance east post"},
 {AreaId::PortlandStreet,6.45f,1.1f,0.3f,"Track Two menu board"},
 {AreaId::PortlandStreet,-5.99f,-2.9f,0.25f,"Lantern House entrance west post"},
 {AreaId::PortlandStreet,-4.01f,-2.9f,0.25f,"Lantern House entrance east post"},
 {AreaId::PortlandStreet,-3.55f,-2.9f,0.3f,"Lantern House menu board"},
 {AreaId::WorcesterCommon,4.01f,1.1f,0.25f,"Conservatory entrance west post"},
 {AreaId::WorcesterCommon,5.99f,1.1f,0.25f,"Conservatory entrance east post"},
 {AreaId::WorcesterCommon,6.45f,1.1f,0.3f,"Conservatory menu board"},
 {AreaId::WorcesterCommon,-0.99f,7.58f,0.25f,"Proof Kitchen entrance west post"},
 {AreaId::WorcesterCommon,0.99f,7.58f,0.25f,"Proof Kitchen entrance east post"},
 {AreaId::WorcesterCommon,1.45f,7.58f,0.3f,"Proof Kitchen menu board"},
 {AreaId::WorcesterCommon,-4.99f,8.0f,0.25f,"Bell Chamber entrance west post"},
 {AreaId::WorcesterCommon,-3.01f,8.0f,0.25f,"Bell Chamber entrance east post"},
 {AreaId::WorcesterCommon,-2.55f,8.0f,0.3f,"Bell Chamber menu board"},
 {AreaId::WorcesterCommon,-5.99f,1.1f,0.25f,"Gilded Ladle entrance west post"},
 {AreaId::WorcesterCommon,-4.01f,1.1f,0.25f,"Gilded Ladle entrance east post"},
 {AreaId::WorcesterCommon,-3.55f,1.1f,0.3f,"Gilded Ladle menu board"},
 // Living Worcester Phase D2 entrance frames (citywide remainder):
 // posts and menu boards at the functional triggers, imposed like
 // the Harding Kettle porch; approach lanes stay clear.
 {AreaId::Canal,-5.99f,-2.90f,0.25f,"Vessel Nine entrance west post"},
 {AreaId::Canal,-4.01f,-2.90f,0.25f,"Vessel Nine entrance east post"},
 {AreaId::Canal,-3.55f,-2.90f,0.3f,"Vessel Nine menu board"},
 {AreaId::KelleySquare,-5.99f,-2.90f,0.25f,"The Peanut entrance west post"},
 {AreaId::KelleySquare,-4.01f,-2.90f,0.25f,"The Peanut entrance east post"},
 {AreaId::KelleySquare,-3.55f,-2.90f,0.3f,"The Peanut menu board"},
 {AreaId::KelleySquare,2.01f,-3.90f,0.25f,"The Reading Room entrance west post"},
 {AreaId::KelleySquare,3.99f,-3.90f,0.25f,"The Reading Room entrance east post"},
 {AreaId::KelleySquare,4.45f,-3.90f,0.3f,"The Reading Room menu board"},
 {AreaId::NorwichStreet,2.01f,2.10f,0.25f,"Dead City Midnight Broth Stand entrance west post"},
 {AreaId::NorwichStreet,3.99f,2.10f,0.25f,"Dead City Midnight Broth Stand entrance east post"},
 {AreaId::NorwichStreet,4.45f,2.10f,0.3f,"Dead City Midnight Broth Stand menu board"},
 {AreaId::SouthbridgeStreet,-0.99f,2.10f,0.25f,"Vernon Hill Wok-Hei entrance west post"},
 {AreaId::SouthbridgeStreet,0.99f,2.10f,0.25f,"Vernon Hill Wok-Hei entrance east post"},
 {AreaId::SouthbridgeStreet,1.45f,2.10f,0.3f,"Vernon Hill Wok-Hei menu board"},
 {AreaId::QuinsigamondLake,2.21f,3.30f,0.25f,"Regatta Point Brine Shack entrance west post"},
 {AreaId::QuinsigamondLake,4.19f,3.30f,0.25f,"Regatta Point Brine Shack entrance east post"},
 {AreaId::QuinsigamondLake,4.65f,3.30f,0.3f,"Regatta Point Brine Shack menu board"},
 {AreaId::QuinsigamondLake,2.01f,-3.90f,0.25f,"The Orchard Shed entrance west post"},
 {AreaId::QuinsigamondLake,3.99f,-3.90f,0.25f,"The Orchard Shed entrance east post"},
 {AreaId::QuinsigamondLake,4.45f,-3.90f,0.3f,"The Orchard Shed menu board"},
 {AreaId::ElmPark,-0.99f,-4.40f,0.25f,"The Footbridge entrance west post"},
 {AreaId::ElmPark,0.99f,-4.40f,0.25f,"The Footbridge entrance east post"},
 {AreaId::ElmPark,1.45f,-4.40f,0.3f,"The Footbridge menu board"},
 {AreaId::ShrewsburyStreet,4.01f,2.10f,0.25f,"Shrewsbury Exchange Noodle Bar entrance west post"},
 {AreaId::ShrewsburyStreet,5.99f,2.10f,0.25f,"Shrewsbury Exchange Noodle Bar entrance east post"},
 {AreaId::ShrewsburyStreet,6.45f,2.10f,0.3f,"Shrewsbury Exchange Noodle Bar menu board"},
 {AreaId::ShrewsburyStreet,-0.99f,-3.40f,0.25f,"Restaurant Row Tasting Hall entrance west post"},
 {AreaId::ShrewsburyStreet,0.99f,-3.40f,0.25f,"Restaurant Row Tasting Hall entrance east post"},
 {AreaId::ShrewsburyStreet,1.45f,-3.40f,0.3f,"Restaurant Row Tasting Hall menu board"},
}};
// Push a walker out of every solid prop in the area. Returns true if
// any push happened. A walker exactly at a prop centre is pushed
// south, so the resolve never divides by zero or leaves them inside.
// (moveX,moveZ) is the walker's attempted movement this tick; zero means
// a pure push-out (after separation) with no slide assist.
inline bool resolvePropCollision(AreaId area,float& x,float& z,unsigned walker=0,float moveX=0.f,float moveZ=0.f) {
 // District depth 6: a NaN position passed every disc test the
 // wrong way (NaN comparisons are false), reported pushed, and
 // stayed NaN. Fail closed; step()'s deep-water repair and the
 // companion snap own recovering the walker itself.
 if(!std::isfinite(x) || !std::isfinite(z)) return false;
 bool pushed=false; int pushCount=0; int contacts=0; float contactX=0.f,contactZ=0.f;
 auto resolveOne=[&](float cx,float cz,float r) {
  const float rr=r+0.32f;
  float dx=x-cx,dz=z-cz;
  const float d2=dx*dx+dz*dz;
  if(d2<=(rr+0.15f)*(rr+0.15f)) { contacts++; contactX+=cx; contactZ+=cz; }
  if(d2>rr*rr+0.000001f) return; // touching counts: the slide assist needs the contact
  if(d2<0.0001f) { dx=0.f; dz=1.f; }
  const float d=std::sqrt(dx*dx+dz*dz);
  x=cx+dx/d*rr; z=cz+dz/d*rr; pushed=true; ++pushCount;
  // Slide assist: a walker pressing dead-centre into a prop has no
  // tangential movement component and would stick forever (the
  // fountain sits on the Common's east-west path). Only a head-on push
  // gets a nudge along the prop's edge, toward the side the walker
  // already leans, or alternating by slot when exactly head-on so a
  // party splits around the prop. A walker already sliding is left to
  // slide: the old position-based nudge used a fixed side per slot and
  // pinned a diagonal walker against the Kelley Square library stacks
  // forever (playable path 2026-12-09).
  const float mv=std::sqrt(moveX*moveX+moveZ*moveZ);
  if(mv>1e-6f) {
   const float nxn=dx/d,nzn=dz/d;                // outward normal
   const float txn=-nzn,tzn=nxn;                 // tangent
   const float into=-(moveX*nxn+moveZ*nzn);      // movement into the prop
   const float tang=moveX*txn+moveZ*tzn;         // movement along its edge
   if(into>0.f && std::abs(tang)<0.3f*mv) {
    // Near-apex approaches have a tiny tangential component whose sign
    // flips tick to tick; treating it as head-on (slot parity) keeps
    // the nudge on one side until the walker is around the prop
    // (Common south gate geometry hall pin, 2026-12-09).
    float side=std::abs(tang)>0.05f*mv?(tang>0.f?1.f:-1.f):((walker%2==0)?1.f:-1.f);
    // A prop too close to the walk bound (x +/-7, z +/-9.28) to pass on
    // that side: always go round by the open side, toward the centre.
    const bool nearWall=kWalkBoundX-std::abs(cx)<rr+0.64f || kWalkBoundZ-std::abs(cz)<rr+0.64f;
    if(nearWall && side*(txn*-cx+tzn*-cz)<0.f) side=-side;
    x+=0.03f*side*txn; z+=0.03f*side*tzn;
   }
  }
 };
 for(const auto& c:kPropColliders) if(c.area==area) resolveOne(c.x,c.z,c.r);
 // Two-disc pocket: a walker pressed into the concave side of two
 // overlapping discs (a bench or counter built from two discs, or two
 // neighbouring props) is pushed back to the same point by both and
 // pins. Nudge perpendicular to the attempted movement, side by slot
 // parity, so the party splits around the pocket (research bench
 // sweep, 2026-12-09).
 if(pushCount>=2) {
  const float mv=std::sqrt(moveX*moveX+moveZ*moveZ);
  if(mv>1e-6f) {
   const float side=(walker%2==0)?1.f:-1.f;
   x+=0.03f*side*(-moveZ/mv); z+=0.03f*side*(moveX/mv);
  }
 }
 // Street-sign posts stay decorative: at (1.35,-8.35)/(-1.35,8.35)
 // they sit 0.43 from a gate arch post, and the two discs form a
 // concave pocket that pins a walker heading past (geometry hall
 // sweep, 2026-12-09). Thin posts are brushed past, not imposed.
 // Wedge escape (host audit 2026-12-09): pressing into the pocket
 // between two overlapping colliders (multi-circle counters, a boss
 // counter beside a gate post) is a local minimum: each push-out
 // lands in the other circle and the slide nudges cancel. A walker
 // in contact with two or more props while pressing gets a steady
 // sideways step, alternating by slot, until it rounds one side.
 const float mv2=std::sqrt(moveX*moveX+moveZ*moveZ);
 if(contacts>=2 && mv2>1e-6f) {
  const float px=-moveZ/mv2,pz=moveX/mv2;
  const float lean=px*(x-contactX/static_cast<float>(contacts))+pz*(z-contactZ/static_cast<float>(contacts));
  const float side=std::abs(lean)>1e-4f?(lean>0.f?1.f:-1.f):((walker%2==0)?1.f:-1.f);
  x+=0.02f*side*px; z+=0.02f*side*pz;
  for(const auto& c:kPropColliders) {
   if(c.area!=area) continue;
   const float rr=c.r+0.32f; float dx=x-c.x,dz=z-c.z; const float d2=dx*dx+dz*dz;
   if(d2>rr*rr) continue;
   if(d2<0.0001f) { dx=0.f; dz=1.f; }
   const float d=std::sqrt(dx*dx+dz*dz); x=c.x+dx/d*rr; z=c.z+dz/d*rr;
  }
 }
 return pushed;
}
struct DistrictWorld {
 bool exploring{}; AreaId area{AreaId::Market}; unsigned visited{1};
 std::array<int,12> visits{{1,0,0,0,0,0,0,0,0,0,0,0}};
 std::array<WorldWalker,12> walkers{};
 std::array<WalkCycle,12> walkCycles{};
 // Scooters (one per player, owned from the opening). No cars exist in
 // Ramen Time; scooters are the fast travel. See gameplay/scooter.h.
 std::array<Scooter,12> scooters{};
 std::array<bool,12> scooterHeld{};
 // Residency is disposable. Persistent campaign facts live in Session, never in a chunk.
 std::array<WorldLod,kWorldChunks> lod{};
 std::array<ChunkDetail,kDetailSlots> details{};
 std::array<bool,12> confirmHeld{};
 int gateCooldown{};
 // Set on the tick step() crosses a gate, cleared on the next step.
 // Transient, never saved: saveWorld serializes named fields only.
 bool crossedGate{};
 // Scooter mount refusal (traversal refinement 2026-12-09): set on the
 // tick step() refuses a mount indoors, cleared on the next step, so
 // Session can explain the refusal instead of Dodge doing nothing.
 // Transient, never saved, same pattern as crossedGate.
 bool mountRefusedIndoors{};
 bool mountRefusedUnowned{}; // depth 5: outdoor unowned refusal, same lifecycle
 // Feel Alive A5: transient tether-clamp observation for the guide.
 // Set when clampToTether holds a mover at the party edge (240 ticks
 // of notice), never saved: the RTWORLD record is unchanged.
 unsigned tetherClampTicks{};
 int lastTetherClampPlayer{-1};
 // Lone-player gate guard (Boss decision 2026-12-07, fixed at the 8.0
 // radius): step() records, per player, whether the tether is holding
 // them at the radius circle (see step()); travel() refuses a crossing
 // from a held player. Transient, never saved; reset whenever the
 // party is re-placed (travel, enter, retreat, Technocopia moves).
 std::array<bool,12> tetherHeld{};
 // Tether participation (traversability fix 2026-12-05): the tether
 // centroid anchors only on players who have given input in the
 // current area. A present-but-never-driven slot (an idle virtual
 // pad) must not anchor the group: with idle slots anchoring, the
 // centroid sat at the arrival formation and the clamp stalled the
 // driven player short of the cross-street gate discs (disc edge
 // 7.78 from center, stall near 7.05-7.36), making Portland's south
 // gate and the first quest unreachable. A participant who stops
 // giving input decays out of the anchor set after 10 s and a
 // disconnected participant leaves it at once (challenger re-check
 // 2026-12-05), so a drive-once-then-idle slot cannot re-create
 // the stall; travel re-places the whole party, so nobody is left
 // behind in place. Transient, never saved; reset whenever the
 // party is re-placed (travel, enter, retreat, Technocopia moves).
 std::array<bool,12> tetherParticipated{};
 // Idle decay: a participant who gives no input for this many ticks
 // (10 s at 60 Hz) stops anchoring, and a disconnected participant
 // stops anchoring at once. Drive-once-then-idle slots otherwise
 // re-create the stall the participation mask fixed (challenger
 // re-check 2026-12-05). Travel re-places the whole party, so an
 // idle or dropped teammate is carried, never abandoned in place.
 static constexpr unsigned kTetherIdleDecayTicks=600;
 std::array<unsigned,12> tetherIdleTicks{};
 // Shore slide side per walker (area_edges.h resolveDeepWater): the
 // side a head-on pond push is carried round, kept while the shore
 // blocks. Transient, never saved; cleared whenever the party is
 // re-placed, with the tether state below.
 std::array<signed char,12> shoreSlide{};
 void resetTetherParticipation() { tetherParticipated.fill(false); tetherIdleTicks.fill(0); tetherHeld.fill(false); walkCycles={}; shoreSlide.fill(0); }
 unsigned tetherAnchorMask(unsigned presence,unsigned mover,const std::array<Input,12>& in) const {
  unsigned mask=0;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && (i==mover || (tetherParticipated[i] && in[i].connected && tetherIdleTicks[i]<kTetherIdleDecayTicks))) mask|=1u<<i;
  return mask;
 }
 // Gate guards (Boss directive 2026-11-11): transient, set by Session
 // from kGateGuards + boss progress (refreshGateGuards), never saved
 // (saveWorld/loadWorld serialize named fields only, so these reset to
 // open on load and the refresh recomputes them before any travel can
 // occur). gateBlockMask has one bit per gate side of the CURRENT area
 // in gateSideIndex order (west, east, south, north); a set bit means
 // the gate stays shut while its guard lives. gateGuardName holds the
 // first living guard's short name per side (a stable registry pointer
 // via bossShortNameCStr), the generic "boss guarding this gate"
 // literal when the guard is undiscovered (C2 spoiler gating), or
 // nullptr when the side is open, so the gate prompt and the travel
 // block read the same derivation. A standalone
 // world has no blocks: unit tests keep travelling.
 unsigned gateBlockMask{};
 std::array<const char*,4> gateGuardName{{nullptr,nullptr,nullptr,nullptr}};
 // Pigs depth 2: whether the side's living guard is an optional
 // pig, refreshed with the name so the in-disc prompt reads
 // optional exactly when the approach prompt does. Transient,
 // never saved, same lifecycle as gateGuardName.
 std::array<bool,4> gateGuardOptional{{false,false,false,false}};
 DistrictWorld() { for(int i=0;i<12;i++) { walkers[static_cast<std::size_t>(i)].x=-1.8f+1.2f*static_cast<float>(i%4); walkers[static_cast<std::size_t>(i)].z=1.5f-1.2f*static_cast<float>(i/4); } } // grid rows z=1.5/0.3/-0.9; slots 0-3 keep the authored positions exactly
 void unload() { lod.fill(WorldLod::Unloaded); for(auto& slot:details) slot=ChunkDetail{}; }
 void requireRelease() { confirmHeld.fill(true); scooterHeld.fill(true); }
 // District depth 5: corrupt area/side/visits fail closed. A corrupt
 // area indexed kAreas out of bounds in gateSide/gatePrompt, a
 // corrupt side claimed the north gate, and a negative visits count
 // crossed further negative, leaving validWorld false.
 bool areaValid() const { const int a=static_cast<int>(area); return a>=0 && a<kWorldAreas; }
 void bumpVisit() { if(!areaValid()) return; const auto index=static_cast<std::size_t>(area); visited|=1u<<static_cast<unsigned>(area); visits[index]=std::min(100000,std::max(0,visits[index])+1); }
 static float chunkX(int id) { return (id%2)==0?-4.f:4.f; }
 static float chunkZ(int id) { return (id%4)<2?-10.78f:10.78f; }
 static float buildingZ(int id) { return (id%4)<2?-10.28f:10.28f; }
 void build(ChunkDetail& slot,int id,WorldLod level) {
  slot=ChunkDetail{}; slot.chunk=id; slot.lod=level;
  const float x=chunkX(id),z=buildingZ(id),front=z<0?z+.75f:z-.75f;
  const auto fronts=districtLook(static_cast<AreaId>(id/4));
  slot.props[0]={x,1.2f,z,2.1f,1.2f,.7f,fronts.facadeR,fronts.facadeG,fronts.facadeB};
  slot.props[1]={x,1.7f,front,1.7f,.17f,.08f,.65f,.17f,.12f};
  slot.count=2;
  if(level==WorldLod::High) {
   slot.props[2]={x,.65f,front,.28f,.65f,.08f,.18f,.16f,.13f};
   slot.props[3]={x,1.35f,front+.02f,1.9f,.06f,.3f,.82f,.65f,.35f};
   for(int i=0;i<4;i++) slot.props[static_cast<std::size_t>(4+i)]={x-1.35f+.9f*static_cast<float>(i),2.03f,front,.19f,.19f,.08f,1.f,.76f,.36f};
   slot.count=8;
  }
 }
 void refresh(unsigned presence=1,Profiler* profiler=nullptr) {
  ProfileSpan streaming(profiler,ProfileMetric::Streaming);
  if(!exploring || !areaValid()) { unload(); return; }
  float focusX=0,focusZ=0; int count=0;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && std::isfinite(walkers[i].x) && std::isfinite(walkers[i].z)) { focusX+=walkers[i].x; focusZ+=walkers[i].z; ++count; } // district depth 6: one NaN walker poisoned the centroid and every chunk distance
  if(count) { focusX/=static_cast<float>(count); focusZ/=static_cast<float>(count); } else { focusX=walkers[0].x; focusZ=walkers[0].z; }
  const int base=static_cast<int>(area)*4;
  // Chunk distance is measured in world space: a chunk's area-local
  // centre plus its area's offset from the current area (0,0 here, the
  // edge-to-edge tiling of areaNeighborOffset for a direct neighbour).
  // Only the current area and its direct neighbours are ever measured.
  auto distance=[&](int id) {
   const auto areaOf=static_cast<AreaId>(id/4);
   const auto off=areaOf==area?std::pair<float,float>{0.f,0.f}:areaNeighborOffset(area,areaOf);
   const float dx=chunkX(id)+off.first-focusX,dz=chunkZ(id)+off.second-focusZ;
   return dx*dx+dz*dz;
  };
  std::array<int,4> order{{base,base+1,base+2,base+3}};
  for(int i=1;i<4;i++) for(int j=i;j>0 && distance(order[static_cast<std::size_t>(j)])<distance(order[static_cast<std::size_t>(j-1)]);j--) std::swap(order[static_cast<std::size_t>(j)],order[static_cast<std::size_t>(j-1)]); // fixed insertion sort, no allocations
  lod.fill(WorldLod::Unloaded);
  lod[static_cast<std::size_t>(order[0])]=WorldLod::High; lod[static_cast<std::size_t>(order[1])]=WorldLod::Mid; lod[static_cast<std::size_t>(order[2])]=WorldLod::Low;
  // Adjacent areas stay loaded too, so crossing a gate never pops the
  // street behind the party into view unloaded. Every chunk of a direct
  // neighbour loads at Low, except its nearest chunk, which earns Mid
  // when it is closer to the party centroid than the current area's Low
  // chunk. Areas beyond adjacent stay Unloaded.
  const auto& def=kAreas[static_cast<std::size_t>(area)];
  const AreaId neighbours[4]={def.west,def.east,def.south,def.north};
  for(const auto neighbour:neighbours) {
   if(neighbour==AreaId::Count) continue;
   const int nbase=static_cast<int>(neighbour)*4;
   std::array<int,4> norder{{nbase,nbase+1,nbase+2,nbase+3}};
   for(int i=1;i<4;i++) for(int j=i;j>0 && distance(norder[static_cast<std::size_t>(j)])<distance(norder[static_cast<std::size_t>(j-1)]);j--) std::swap(norder[static_cast<std::size_t>(j)],norder[static_cast<std::size_t>(j-1)]);
   for(int k=0;k<4;k++) lod[static_cast<std::size_t>(norder[static_cast<std::size_t>(k)])]=WorldLod::Low;
   if(distance(norder[0])<distance(order[2])) lod[static_cast<std::size_t>(norder[0])]=WorldLod::Mid;
  }
  // Exactly two procedural detail slots, following the two closest loaded
  // chunks overall (current area plus neighbours). Ties go to the current
  // area first, then to the lower chunk id, so the assignment is a pure
  // function of the walker positions: the closest current chunk is never
  // displaced from slot 0 by a neighbour chunk sitting on the shared
  // seam at the same distance. Replaced in-place.
  std::array<int,20> loaded{}; int loadedCount=0;
  for(int id=0;id<kWorldChunks;id++) if(lod[static_cast<std::size_t>(id)]!=WorldLod::Unloaded) loaded[static_cast<std::size_t>(loadedCount++)]=id;
  auto before=[&](int a,int b) {
   const float da=distance(a),db=distance(b);
   if(da!=db) return da<db;
   const bool aCurrent=a/4==base/4,bCurrent=b/4==base/4;
   if(aCurrent!=bCurrent) return aCurrent;
   return a<b;
  };
  for(int i=1;i<loadedCount;i++) for(int j=i;j>0 && before(loaded[static_cast<std::size_t>(j)],loaded[static_cast<std::size_t>(j-1)]);j--) std::swap(loaded[static_cast<std::size_t>(j)],loaded[static_cast<std::size_t>(j-1)]);
  for(int i=0;i<2;i++) { auto& slot=details[static_cast<std::size_t>(i)]; const int id=loaded[static_cast<std::size_t>(i)]; const auto level=lod[static_cast<std::size_t>(id)]; if(slot.chunk!=id || slot.lod!=level) build(slot,id,level); }
 }
 void dismountAll() { for(auto& s:scooters) s.park(); } // interiors/retreat/counter: fully parked, no coast indoors
 void enter(unsigned presence) { exploring=true; gateCooldown=12; requireRelease(); resetTetherParticipation(); refresh(presence); }
 void returnMarket() { dismountAll(); exploring=false; area=AreaId::Market; unload(); gateCooldown=12; requireRelease(); resetTetherParticipation(); }
 // Which street gate a player stands at: -1 west, +1 east, -2 south,
 // +2 north, 0 none. Interiors have no street gates, so this is always
 // 0 there. The trigger is the 1.45 disc centred on the gate, plus the
 // mouth cap: from the gate centre out to the walk bound, across
 // kGateMouthHalf. The cap is what makes the arch frame reachable.
 // The disc is checked first, so a point inside it still reports that side.
 // The gateBlockMask / gateGuardName slot for a gateSide code: west 0,
 // east 1, south 2, north 3; -1 for no gate. Session's refresh and the
 // travel block share this mapping, so a side's mask bit and name slot
 // can never disagree.
 static int gateSideIndex(int side) { return side==-1?0:side==1?1:side==-2?2:side==2?3:-1; }
 // A36 (Batch C): is this side's gate shut by a living guard? The 3D
 // barrier reads the same mask bit the travel block reads, so the
 // picture and the block agree. Side 0 (no gate) is never guarded.
 bool gateGuarded(int side) const { const int idx=gateSideIndex(side); return idx>=0 && (gateBlockMask&(1u<<static_cast<unsigned>(idx)))!=0; }
 int gateSide(unsigned player) const {
  if(player>=12 || !areaValid()) return 0;
  const auto& p=walkers[player];
  const auto& def=kAreas[static_cast<std::size_t>(area)];
  if(def.west!=AreaId::Count) {
   const float dx=p.x-def.westGateX;
   if(dx*dx+p.z*p.z<=kGateTriggerRadiusSq) return -1;
   if(p.x<=def.westGateX && p.x>=-kWalkBoundX && std::abs(p.z)<=kGateMouthHalf) return -1;
  }
  if(def.east!=AreaId::Count) {
   const float dx=p.x-def.eastGateX;
   if(dx*dx+p.z*p.z<=kGateTriggerRadiusSq) return 1;
   if(p.x>=def.eastGateX && p.x<=kWalkBoundX && std::abs(p.z)<=kGateMouthHalf) return 1;
  }
  if(def.south!=AreaId::Count) {
   const float dz=p.z-def.southGateZ;
   if(p.x*p.x+dz*dz<=kGateTriggerRadiusSq) return -2;
   if(p.z>=def.southGateZ && p.z<=kWalkBoundZ && std::abs(p.x)<=kGateMouthHalf) return -2;
  }
  if(def.north!=AreaId::Count) {
   const float dz=p.z-def.northGateZ;
   if(p.x*p.x+dz*dz<=kGateTriggerRadiusSq) return 2;
   if(p.z<=def.northGateZ && p.z>=-kWalkBoundZ && std::abs(p.x)<=kGateMouthHalf) return 2;
  }
  return 0;
 }
 bool nearGate(unsigned player) const { return gateSide(player)!=0; }
 // Day 3 G6: the gate a player stands at, and the prompt for it. Pure
 // functions of area + walker position, so the HUD prompt, the guide's
 // per-player status line, and the 3D gate highlight all read the same
 // derivation and cannot disagree about the destination. Interiors have
 // no street gates, so this is always Count there; player>=12 is Count.
 AreaId gateDestination(unsigned player) const {
  const int side=gateSide(player);
  if(side==0) return AreaId::Count;
  const auto& def=kAreas[static_cast<std::size_t>(area)];
  return side==-1?def.west:side==1?def.east:side==-2?def.south:def.north;
 }
 std::string gatePrompt(unsigned player) const { return gatePromptForSide(gateSide(player)); }
 // The prompt for a named side, whether or not the player stands in
 // its disc: approach legibility reads the same derivation.
 std::string gatePromptForSide(int side) const {
  if(!areaValid() || gateSideIndex(side)<0) return "";
  const auto& def=kAreas[static_cast<std::size_t>(area)];
  const auto dest=side==-1?def.west:side==1?def.east:side==-2?def.south:def.north;
  if(dest==AreaId::Count) return "";
  // Gate guards: a guarded gate names its living guard, the gate, and
  // the destination instead of the crossing prompt, so the requirement is
  // visible the moment the player arrives. The name comes from the
  // transient guard state Session refreshes; with no guard set this is
  // exactly the unguarded prompt, so unguarded gates read unchanged.
  // D1 (location): the sentence names the gate itself, so the
  // requirement stays located, not just named. Session adds the Collect
  // retreat when the destination is the Market, so this line never tells
  // the player they must fight to get home.
  const std::string full=kAreas[static_cast<std::size_t>(dest)].name;
  const auto cut=full.find(" - ");
  const std::string shortName=cut==std::string::npos?full:full.substr(0,cut);
  // B11: an unvisited destination is never named, mirroring the map's
  // "??? (unvisited)" rule: the prompt renders "???" in place of the
  // destination short name in all three forms below, so the first hop
  // gives the gate and the press, never the name. The guard name still
  // follows the C2 rule (discovered named, undiscovered generic).
  const bool destVisited=(visited&(1u<<static_cast<unsigned>(dest)))!=0;
  const std::string destName=destVisited?shortName:"???";
  const char* sideWord=side==-1?"west":side==1?"east":side==-2?"south":"north";
  const char* sideLabel=side==-1?"West":side==1?"East":side==-2?"South":"North";
  const int idx=gateSideIndex(side);
  const char* guard=idx>=0?gateGuardName[static_cast<std::size_t>(idx)]:nullptr;
  if(guard!=nullptr && *guard!='\0') {
   const char* pigClause=(idx>=0 && gateGuardOptional[static_cast<std::size_t>(idx)])?kOptionalPigClause:"";
   if(std::strcmp(guard,"boss guarding this gate")==0) return std::string("A boss guards the ")+sideWord+" gate to "+destName+"."+pigClause+" Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.";
   return std::string("The ")+guard+" guards the "+sideWord+" gate to "+destName+"."+pigClause+" Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.";
  }
  // Confirm to cross (Boss, playtest G-054): standing at a gate no
  // longer travels on walk-in; the prompt names the press.
  return std::string(sideLabel)+" gate: "+destName+". Press Confirm to go.";
 }
 // One per-player status line: the prompt at a gate, " walking" away.
 // The guide's trailing status list and Session's prepended prompt use
 // this same function, so the two surfaces cannot disagree.
 // Perf depth 2: append form so the guide's 12-player status list
 // builds in place instead of allocating a string per player.
 void appendGateLine(std::string& out,unsigned player) const {
  if(player>=12) return;
  out+=playerLabel(player);
  if(nearGate(player)) { out+=" AT GATE - "; out+=gatePrompt(player); }
  else out+=" walking";
 }
 std::string gateLine(unsigned player) const {
  std::string out;
  appendGateLine(out,player);
  return out;
 }
 // The Kettle Warden's pressure house: Canal only, radius 2.
 bool nearPressureHouse(unsigned player) const {
  if(player>=12 || area!=AreaId::Canal) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kPressureHouseX,dz=p.z-kPressureHouseZ;
  return dx*dx+dz*dz<=4.f;
 }
 // The Census Hen's ledger office: Portland Street only, radius 2.
 bool nearLedgerOffice(unsigned player) const {
  if(player>=12 || area!=AreaId::PortlandStreet) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kLedgerOfficeX,dz=p.z-kLedgerOfficeZ;
  return dx*dx+dz*dz<=4.f;
 }
 // The Glassbeak's glass garden: Worcester Common only, radius 2.
 bool nearGlassGarden(unsigned player) const {
  if(player>=12 || area!=AreaId::WorcesterCommon) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kGlassGardenX,dz=p.z-kGlassGardenZ;
  return dx*dx+dz*dz<=4.f;
 }
 // The Chashu Emperor's pork house: Kelley Square only, radius 2.
 bool nearPorkHouse(unsigned player) const {
  if(player>=12 || area!=AreaId::KelleySquare) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kPorkHouseX,dz=p.z-kPorkHouseZ;
  return dx*dx+dz*dz<=4.f;
 }
 // The Tonkotsu Titan's broth lab: Canal only, radius 2.
 bool nearBrothLab(unsigned player) const {
  if(player>=12 || area!=AreaId::Canal) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kBrothLabX,dz=p.z-kBrothLabZ;
  return dx*dx+dz*dz<=4.f;
 }
 // The Truffle Tyrant's truffle house: Worcester Common only, radius 2.
 bool nearTruffleHouse(unsigned player) const {
  if(player>=12 || area!=AreaId::WorcesterCommon) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kTruffleHouseX,dz=p.z-kTruffleHouseZ;
  return dx*dx+dz*dz<=4.f;
 }
 // The final Golden Chicken rematch: Market only, radius 2.
 bool nearGoldenRematch(unsigned player) const {
  if(player>=12 || area!=AreaId::Market) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kGoldenRematchX,dz=p.z-kGoldenRematchZ;
  return dx*dx+dz*dz<=4.f;
 }
 // Miss Ramen: Southbridge Street only, radius 2. The interior arrives in
 // Historical Worcester M4; M2 only names the spot on the street.
 bool nearMissRamen(unsigned player) const {
  if(player>=12 || area!=AreaId::SouthbridgeStreet) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kMissRamenX,dz=p.z-kMissRamenZ;
  return dx*dx+dz*dz<=4.f;
 }
 // Hurricane Betty's: Southbridge Street only, radius 2.
 bool nearHurricaneBettys(unsigned player) const {
  if(player>=12 || area!=AreaId::SouthbridgeStreet) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kHurricaneBettysX,dz=p.z-kHurricaneBettysZ;
  return dx*dx+dz*dz<=4.f;
 }
 // Totality wall: Southbridge Street only, radius 2.
 bool nearTotalityWall(unsigned player) const {
  if(player>=12 || area!=AreaId::SouthbridgeStreet) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kTotalityWallX,dz=p.z-kTotalityWallZ;
  return dx*dx+dz*dz<=4.f;
 }
 // The Ramen Convergence circle: Worcester Common only, radius 2.
 bool nearConvergenceCircle(unsigned player) const {
  if(player>=12 || area!=AreaId::WorcesterCommon) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kConvergenceX,dz=p.z-kConvergenceZ;
  return dx*dx+dz*dz<=4.f;
 }
 // Worcester Common (Historical Worcester M9): the City Hall steps on
 // the west side north of the truffle house. Worcester Common only, radius 2.
 bool nearWorcesterCommon(unsigned player) const {
  if(player>=12 || area!=AreaId::WorcesterCommon) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kWorcesterCommonX,dz=p.z-kWorcesterCommonZ;
  return dx*dx+dz*dz<=4.f;
 }
 // Union Station (Historical Worcester M10): Portland Street only,
 // radius 2. The east gate sits 2.5 away, so Session guards the branch
 // with the M2 gate rule; the Salisbury Mansion marker sits 3.0 away,
 // so the fixed landmarks route before the eggs.
 bool nearUnionStation(unsigned player) const {
  if(player>=12 || area!=AreaId::PortlandStreet) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kUnionStationX,dz=p.z-kUnionStationZ;
  return dx*dx+dz*dz<=4.f;
 }
 // The Rail Conductor's platform: Portland Street only, radius 2.
 bool nearRailPlatform(unsigned player) const {
  if(player>=12 || area!=AreaId::PortlandStreet) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kRailPlatformX,dz=p.z-kRailPlatformZ;
  return dx*dx+dz*dz<=4.f;
 }
 // Mechanics Hall (Historical Worcester M11): Worcester Common only,
 // radius 2. The Convention marker sits 4.0 away and the Burnside
 // plaque 3.0 away, so the fixed landmarks route before the eggs; the
 // nearest gate, east (6,0), sits 4.47 away, well outside the
 // trigger, so no gate conflict exists.
 bool nearMechanicsHall(unsigned player) const {
  if(player>=12 || area!=AreaId::WorcesterCommon) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kMechanicsHallX,dz=p.z-kMechanicsHallZ;
  return dx*dx+dz*dz<=4.f;
 }
 // Blackstone Canal (Historical Worcester M12): Canal District only,
 // radius 2. The broth lab sits 4.0 away and its boss trigger routes
 // first; the canal marker sits 6.4 away and the fixed landmarks route
 // before the eggs; Priya stands 5.0 away, Dev 2.83 away, and the
 // landmarks route before NPC talk; the west gate sits 2.5 away, so
 // Session guards this branch with the M2 gate rule.
 bool nearBlackstoneCanal(unsigned player) const {
  if(player>=12 || area!=AreaId::Canal) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kBlackstoneCanalX,dz=p.z-kBlackstoneCanalZ;
  return dx*dx+dz*dz<=4.f;
 }
 // Bancroft Tower (Historical Worcester M13): Worcester Common only,
 // radius 2. The truffle house sits 2.24 away and its boss trigger
 // routes first; the Elm Park marker sits 2.83 away and the fixed
 // landmarks route before the eggs; the west gate sits 2.5 away, so
 // Session guards the branch with the M2 gate rule.
 bool nearBancroftTower(unsigned player) const {
  if(player>=12 || area!=AreaId::WorcesterCommon) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kBancroftTowerX,dz=p.z-kBancroftTowerZ;
  return dx*dx+dz*dz<=4.f;
 }
 // Green Hill Park (Historical Worcester M14): Market only, radius 2.
 // Mara sits 2.83 away and Okafor 2.24 away, both outside the NPC
 // talk radius; the Smiley plaque sits 2.83 away and the Valentines
 // plaque 2.24 away, both outside the egg radius; the Golden rematch
 // sits 7.28 away and its boss trigger routes first; the east gate
 // sits 4.5 away, so no gate conflict exists.
 bool nearMarketFrontDoor(unsigned player) const {
  if(player>=12 || area!=AreaId::Market) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kMarketFrontDoorX,dz=p.z-kMarketFrontDoorZ;
  return dx*dx+dz*dz<=4.f;
 }
 bool nearGreenHillPark(unsigned player) const {
  if(player>=12 || area!=AreaId::Market) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kGreenHillParkX,dz=p.z-kGreenHillParkZ;
  return dx*dx+dz*dz<=4.f;
 }
 // The Chalk Comb's geometry hall (Fourteen Seals M3): Worcester Common
// only, radius 2, at (0,5.3) on the Common's south side, toward Main Street
// and Clark University. The Truffle House sits 5.99 away, the Convergence
// circle 8.85 away, Mechanics Hall 7.57 away, Turtle Boy 8.48 away, the
// Burnside plaque 4.74 away (outside the trigger radius, so the plaque
// still reads from its own spot), and the east gate 8.39 away. The SOUTH
// gate (0,8.78) sits 0.3 away, inside the trigger: the hall fully covers
// the gate, so the Chalk Comb GUARDS the south gate (see kGateGuards in
// world_map.h) and the party cannot travel to Kelley Square until the
// Comb is beaten. An earlier comment claimed no gate conflict exists
// while naming only the east gate; it was wrong about the south gate.
// Clark University itself is not a modeled area; the hall is a lecture
// hall at Clark, reached by a short walk down Main Street from the
// Common, and the trigger sits on the Common's south side to make that
// walk legible.
 bool nearGeometryHall(unsigned player) const {
  if(player>=12 || area!=AreaId::WorcesterCommon) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kGeometryHallX,dz=p.z-kGeometryHallZ;
  return dx*dx+dz*dz<=4.f;
 }
 // The Lattice Bantam's machine shop (Fourteen Seals M4): Norwich
 // Street only, radius 2, at (3,3) on the street's south-east side,
 // toward Worcester Polytechnic Institute. The American Antiquarian
 // Society sits 5.83 away and the east gate to Worcester Common 4.61
 // away, so no landmark or gate conflict exists and no gate guard is
 // needed. WPI itself is not a modeled area; the shop is a machine shop
 // at WPI, reached by a short walk from Norwich Street, and the trigger
 // sits on Norwich Street to make that walk legible. The broth walker is
 // dynamic and can wander near, but the boss trigger routes first in
 // Session, so it never swallows a boss challenge.
 bool nearMachineShop(unsigned player) const {
  if(player>=12 || area!=AreaId::NorwichStreet) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kMachineShopX,dz=p.z-kMachineShopZ;
  return dx*dx+dz*dz<=4.f;
 }
 // The Blizzard Broody's Elm Park snowfield (Fourteen Seals M5):
 // Worcester Common only, radius 2, at (0,-3.5) on the Common's north
 // side, toward Highland Street and Elm Park. Elm Park itself is not a
 // modeled area; the snowfield is a snowfield at Elm Park, reached by a
 // short walk west along Highland Street from the Common, and the trigger
 // sits on the Common's north side to make that walk legible. The first
 // spot tried was (-2,-3), but it sat 1.0 from the 1850 convention
 // marker (-2,-2), inside the trigger radius, so it would have swallowed
 // the marker read (the M3 placement bug). At (0,-3.5) the 1850
 // convention marker and Mechanics Hall both sit 2.5 away, Turtle Boy
 // 3.5 away, the Burnside plaque 4.92 away, the Elm Park marker 5.85
 // away, and the geometry hall 8.8 away, so no landmark, plaque, or gate
 // conflict exists and no gate guard is needed.
 bool nearElmPark(unsigned player) const {
  if(player>=12 || area!=AreaId::ElmPark) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kElmParkX,dz=p.z-kElmParkZ;
  return dx*dx+dz*dz<=4.f;
 }
 // The Orchard Hen's Green Hill Park orchard (Fourteen Seals M6):
 // Quinsigamond Lake only, radius 2, at (3,-3) on the lake's north-east
 // side, toward Green Hill Park. Green Hill Park itself is not a modeled
 // area; the orchard is an orchard at Green Hill Park, reached by a
 // short walk north from the lake, and the trigger sits on the lake's
 // north side to make that walk legible. The lake shallows sit 5.39 away
 // and the west gate to Southbridge Street 9.96 away, so no landmark,
 // plaque, or gate conflict exists and no gate guard is needed. The lake
 // holds no other landmark, egg, or fixed NPC.
 bool nearOrchard(unsigned player) const {
  if(player>=12 || area!=AreaId::QuinsigamondLake) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kOrchardX,dz=p.z-kOrchardZ;
  return dx*dx+dz*dz<=4.f;
 }
 // The Chimney Rooster's Vernon Hill chimneyworks (Fourteen Seals M7):
 // Southbridge Street only, radius 2, at (0,3) on the street's south
 // side, toward Vernon Hill. Vernon Hill itself is not a modeled area;
 // the chimneyworks is a chimney works on Vernon Hill, reached by a
 // short walk south from Southbridge Street, and the trigger sits on the
 // street's south side to make that walk legible. Miss Ramen sits 7.07
 // away, Hurricane Betty's 7.07 away, the Totality wall 5.0 away, and
 // the north gate to Portland Street 9.1 away, so no landmark, plaque,
 // or gate conflict exists and no gate guard is needed.
 bool nearChimneyworks(unsigned player) const {
  if(player>=12 || area!=AreaId::SouthbridgeStreet) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kChimneyworksX,dz=p.z-kChimneyworksZ;
  return dx*dx+dz*dz<=4.f;
 }
 // The Bellringer's Holy Cross bell tower (Fourteen Seals M8):
 // Worcester Common only, radius 2, at (-4,6.8) on the Common's
 // south-west side, toward the College of the Holy Cross. Holy Cross
 // itself is not a modeled area; the bell tower is a bell tower at Holy
 // Cross, reached by a short walk west from the Common, and the trigger
 // sits on the Common's south-west side to make that walk legible. The
 // Truffle House sits 4.90 away, the Elm Park marker egg 5.20 away, the
 // geometry hall 4.27 away, and the south gate to Kelley Square 4.06
 // away, so no landmark, plaque, or gate conflict exists and no gate
 // guard is needed.
 bool nearBellTower(unsigned player) const {
  if(player>=12 || area!=AreaId::WorcesterCommon) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kBellTowerX,dz=p.z-kBellTowerZ;
  return dx*dx+dz*dz<=4.f;
 }
 // The Lantern Fowl's Lincoln Square lantern house (Fourteen Seals M11):
 // Portland Street only, radius 2, at (-5,-2) on the street's west
 // side, toward Lincoln Square. Lincoln Square itself is not a modeled
 // area; the lantern house is a lantern house at Lincoln Square,
 // reached by a short walk north from Portland Street, and the trigger
 // sits on the street's west side to make that walk legible. The ledger
 // office sits 4.00 away, Union Station 10.00 away, the rail platform
 // 10.77 away, the Salisbury Mansion marker 7.00 away, and the west
 // gate to Worcester Common 2.50 away, so the Fowl GUARDS the west gate
 // jointly with the Census Hen (see kGateGuards in world_map.h): the gate
 // opens only once both are beaten.
 bool nearLanternHouse(unsigned player) const {
  if(player>=12 || area!=AreaId::PortlandStreet) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kLanternHouseX,dz=p.z-kLanternHouseZ;
  return dx*dx+dz*dz<=4.f;
 }
 // Technocopia (Day 3 G4): the makerspace entrance on Portland Street
 // only, radius 2, centred on the doorway stoop at (2,-9.98). The
 // Salisbury Mansion marker (2,-2) sits 7.98 away, Union Station (5,-2)
 // 8.53, the east gate (6,0) 10.75, so the trigger captures the
 // doorway without capturing the marker, the station, or any gate.
 bool nearTechnocopiaEntrance(unsigned player) const {
  if(player>=12 || area!=AreaId::PortlandStreet) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kTechnocopiaEntranceX,dz=p.z-kTechnocopiaEntranceZ;
  return dx*dx+dz*dz<=4.f;
 }
 // The Technocopia lobby exit: lobby only, radius 2, at (-5,0) on the
 // lobby's west side. The elevator (5,0) sits 10 away, so the two
 // interior triggers never overlap.
 bool nearTechnocopiaExit(unsigned player) const {
  if(player>=12 || area!=AreaId::TechnocopiaLobby) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kTechnocopiaLobbyExitX,dz=p.z-kTechnocopiaLobbyExitZ;
  return dx*dx+dz*dz<=4.f;
 }
 // The Technocopia elevator: lobby and floor 6, radius 2, at (5,0) on
 // the east side of both interiors. The nearest floor 6 bench (notebook,
 // 6,-3) sits 3.16 away and the nearest column (6.8,2) 2.69, so the
 // trigger captures the shaft without capturing a bench or a column.
 bool nearTechnocopiaElevator(unsigned player) const {
  if(player>=12 || (area!=AreaId::TechnocopiaLobby && area!=AreaId::TechnocopiaResearch)) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kTechnocopiaElevatorX,dz=p.z-kTechnocopiaElevatorZ;
  return dx*dx+dz*dz<=4.f;
 }
 // The Broth Broker's Shrewsbury Street trading floor (Fourteen Seals
 // M10): Market only, radius 2, at (5,3) on the Market's south-east
 // side, toward Shrewsbury Street. Shrewsbury Street itself is not a
 // modeled area; the trading floor is a trading floor on Shrewsbury
 // Street, reached by a short walk east from the Market, and the
 // trigger sits on the Market's south-east side to make that walk
 // legible. The counter sits 9.60 away, the east gate to Canal 3.16
 // away, and the west gate to Portland Street 11.40 away, so no
 // landmark, plaque, or gate conflict exists and no gate guard is
 // needed.
 bool nearTradingFloor(unsigned player) const {
  if(player>=12 || area!=AreaId::ShrewsburyStreet) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kTradingFloorX,dz=p.z-kTradingFloorZ;
  return dx*dx+dz*dz<=4.f;
 }
 // The Archivist Chick's downtown library stacks (Fourteen Seals M9):
 // Kelley Square only, radius 2, at (3,-3) on the square's north-east
 // side, toward the downtown library. The library itself is not a
 // modeled area; the stacks are library stacks at the downtown library,
 // reached by a short walk north from Kelley Square, and the trigger
 // sits on the square's north-east side to make that walk legible. The
 // pork house sits 8.06 away, the west gate to Canal 9.49 away, the
 // east gate to Southbridge Street 4.24 away, and the north gate to
 // Worcester Common 6.51 away, so no landmark, plaque, or gate conflict
 // exists and no gate guard is needed.
 bool nearLibraryStacks(unsigned player) const {
  if(player>=12 || area!=AreaId::KelleySquare) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kLibraryStacksX,dz=p.z-kLibraryStacksZ;
  return dx*dx+dz*dz<=4.f;
 }
 // The Brine Matriarch's lake shallows: Quinsigamond Lake only, radius 2.
 bool nearLakeShallows(unsigned player) const {
  if(player>=12 || area!=AreaId::QuinsigamondLake) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kLakeShallowsX,dz=p.z-kLakeShallowsZ;
  return dx*dx+dz*dz<=4.f;
 }
 // American Antiquarian Society (Historical Worcester M14): Norwich
 // Street only, radius 2. Norwich Street holds no other landmark, no
 // Easter egg, no boss trigger, and no fixed NPC; the east gate sits
 // 6.32 away, so no gate conflict exists.
 // The site line for the door this player stands at, or null on open
 // ground. The table lives in gameplay/sites.h; this is the query.
 // H-F7: boss doors gate on discovery (mask) and the rematch door on
 // rematch availability; defaults fail closed (no boss names).
 const char* siteLine(unsigned player,unsigned bossDiscovered=0,bool goldenRematchAvailable=false) const {
  if(player>=12) return nullptr;
  return siteLineAt(area,walkers[player].x,walkers[player].z,bossDiscovered,goldenRematchAvailable);
 }
 bool nearAntiquarianSociety(unsigned player) const {
  if(player>=12 || area!=AreaId::NorwichStreet) return false;
  const auto& p=walkers[player];
  const float dx=p.x-kAntiquarianX,dz=p.z-kAntiquarianZ;
  return dx*dx+dz*dz<=4.f;
 }
 // Arrival formation for a gate crossing: the positions travel()
 // places the party at just inside the gate it came through. One
 // home for the formation so the transition prefetch simulation
 // (transition_residency.h) lands on the same positions the
 // crossing produces. West/east arrivals spread along z;
 // cross-street arrivals spread along x.
 static std::array<WorldWalker,12> arrivalFormation(int side,const AreaDefinition& arrived) {
  // Gate audit 2026-12-08: the old 1.5-in / 0.8-spread grid landed
  // slots inside radius-2 boss trigger discs on 16 of 30 directed
  // crossings (boss spots sit 1 unit inside a gate and 2 across), so
  // the party arrived already standing in a challenge disc. The
  // formation now lands 2.75 in, 0.6 across, 0.8 per row: every
  // slot on every directed crossing clears every boss disc (nearest
  // approach 2.07), every prop collider, and the return gate trigger.
  // Pinned for all 30 directed crossings in gate_transition_tests.
  std::array<WorldWalker,12> out{};
  if(side!=-1 && side!=1 && side!=-2 && side!=2) { // corrupt side: the default spawn grid, never a gate formation
   for(int i=0;i<12;i++) out[static_cast<std::size_t>(i)]={-1.8f+1.2f*static_cast<float>(i%4),1.5f-1.2f*static_cast<float>(i/4)};
   return out;
  }
  if(side==2 || side==-2) {
   const float gate=side==2?arrived.southGateZ:arrived.northGateZ;
   for(int i=0;i<12;i++) out[static_cast<std::size_t>(i)]={-.9f+.6f*static_cast<float>(i%4),gate+(gate<0?2.75f:-2.75f)+(gate<0?.8f:-.8f)*static_cast<float>(i/4)};
  } else {
   const float gate=side<0?arrived.eastGateX:arrived.westGateX;
   for(int i=0;i<12;i++) out[static_cast<std::size_t>(i)]={gate+(gate<0?2.75f:-2.75f)+(gate<0?.8f:-.8f)*static_cast<float>(i/4),-.9f+.6f*static_cast<float>(i%4)};
  }
  return out;
 }
 // The Portland Street spawn formation after exiting Technocopia,
 // shared by exitTechnocopia and the transition prefetch simulation.
 static std::array<WorldWalker,12> portlandExitFormation() {
  std::array<WorldWalker,12> out{};
  for(int i=0;i<12;i++) out[static_cast<std::size_t>(i)]={0.6f+.8f*static_cast<float>(i/4),-8.6f+.4f*static_cast<float>(i%4)}; // at the Technocopia door stoop (2,-9.98), clear of the rail platform trigger
  return out;
 }
 // The elevator spawn formation (east side, inside the elevator
 // trigger): formerly shared with the Portland exit, split when the
 // exit moved to the door stoop.
 static std::array<WorldWalker,12> elevatorFormation() {
  std::array<WorldWalker,12> out{};
  for(int i=0;i<12;i++) out[static_cast<std::size_t>(i)]={5.f-.8f*static_cast<float>(i/4),-.6f+.4f*static_cast<float>(i%4)};
  return out;
 }
 bool travel(unsigned player,unsigned presence,Profiler* profiler=nullptr) {
  if(!exploring || player>=12 || (presence&(1u<<player))==0 || gateCooldown>0) return false;
  const int side=gateSide(player);
  if(side==0) return false;
  // Gate guards: the block lives in the travel path itself, not in
  // prompt order. At the 2.24-apart lenses part of the gate trigger lies
  // outside the boss trigger, and standing there must still not cross
  // while the guard lives; the mask bit covers the whole gate trigger.
  const int idx=gateSideIndex(side);
  if(idx>=0 && (gateBlockMask&(1u<<static_cast<unsigned>(idx)))!=0) return false;
  // Lone-player gate guard (Boss decision 2026-12-07, fixed at the 8.0
  // radius): a player the tether is holding at the radius circle may
  // not cross a gate alone. At the 6.0 radius the clamp kept a lone
  // runner out of the trigger disc; at 8.0 the stall point sits inside
  // the disc, so position alone no longer guards. step() records the
  // hold from the participation anchor, so a lone driver with idle
  // slots present is never held, a grouped party at the gate is never
  // held, and the hold clears the moment the party regroups. This
  // also covers the Session ambush-dodge path, which calls travel()
  // directly.
  if(tetherHeld[static_cast<std::size_t>(player)]) return false;
  const auto& def=kAreas[static_cast<std::size_t>(area)];
  area=side==-1?def.west:side==1?def.east:side==-2?def.south:def.north;
  bumpVisit();
  // Arrive just inside the gate the party came through: the gate back is
  // on the opposite side of the new area. West/east arrivals spread along
  // z; cross-street arrivals spread along x.
  const auto& arrived=kAreas[static_cast<std::size_t>(area)];
  walkers=arrivalFormation(side,arrived);
  // Every successful crossing reports itself (2026-12-09): the Session
  // walk-through and ambush paths call travel() directly and read
  // crossedGate for the autosave trigger, but only step()'s Confirm
  // path used to set it, so walking through an open gate never saved.
  crossedGate=true;
  // Host audit 2026-12-09: with the full prop collision table, some
  // formation slots land inside a solid prop (Kelley planters, the
  // Common wall and pedestals, the Canal WooBox, the Lake dock).
  // Push each slot radially clear of colliders so nobody arrives
  // embedded in furniture; slots already clear do not move.
  for(int pass=0;pass<3;pass++) for(auto& wk:walkers) for(const auto& c:kPropColliders) {
   if(c.area!=area) continue;
   const float dx=wk.x-c.x,dz=wk.z-c.z,d=std::hypot(dx,dz),need=c.r+0.33f;
   if(d<need) { const float ux=d>0.001f?dx/d:1.f,uz=d>0.001f?dz/d:0.f; wk.x=c.x+ux*need; wk.z=c.z+uz*need; }
  }
  // Arrival momentum is parked (depth pass 2): riding survives the
  // crossing, but cruising velocity used to coast the arrival
  // formation 0.478 units with no input, into props and trigger discs.
  for(auto& s:scooters) { s.normalize(); s.vx=0; s.vz=0; s.coast=false; } // depth 6: a corrupt unowned ride does not survive the crossing either
  gateCooldown=15; requireRelease(); resetTetherParticipation(); refresh(presence,profiler); return true;
 }
 // Technocopia interiors are entered by interaction, not by a street gate.
 // The lobby is entered from Portland Street; the research floor by the
 // elevator from the lobby; the lobby exits back to Portland Street.
 bool enterTechnocopiaLobby(unsigned presence,Profiler* profiler=nullptr) {
  if(!exploring || presence==0 || area!=AreaId::PortlandStreet) return false;
  dismountAll(); // scooters cannot be ridden indoors; they are parked outside.
  area=AreaId::TechnocopiaLobby;
  bumpVisit();
  for(int i=0;i<12;i++) walkers[static_cast<std::size_t>(i)]={-5.f+.8f*static_cast<float>(i/4),-.6f+.4f*static_cast<float>(i%4)};
  gateCooldown=30; requireRelease(); resetTetherParticipation(); refresh(presence,profiler); return true;
 }
 bool takeElevator(unsigned presence,Profiler* profiler=nullptr) {
  if(!exploring || presence==0) return false;
  if(area!=AreaId::TechnocopiaLobby && area!=AreaId::TechnocopiaResearch) return false; // refusal mutates nothing: parking ran before this check and dismounted outdoor riders (depth 5)
  dismountAll(); // no scooters in the elevator or on the research floor.
  if(area==AreaId::TechnocopiaLobby) area=AreaId::TechnocopiaResearch;
  else area=AreaId::TechnocopiaLobby;
  bumpVisit();
  walkers=elevatorFormation();
  gateCooldown=30; requireRelease(); resetTetherParticipation(); refresh(presence,profiler); return true;
 }
 bool exitTechnocopia(unsigned presence,Profiler* profiler=nullptr) {
  if(!exploring || presence==0 || area!=AreaId::TechnocopiaLobby) return false;
  area=AreaId::PortlandStreet;
  bumpVisit();
  walkers=portlandExitFormation();
  gateCooldown=30; requireRelease(); resetTetherParticipation(); refresh(presence,profiler); return true;
 }
 // C9-1 safe return: the party walks back to the Market from any
 // outdoor area, ignoring gates and guards. Follows travel()'s
 // arrival pattern (visit bump, gate cooldown, release, refresh)
 // but is not a gate crossing: the arrival is the default Market
 // spawn formation, clear of every gate. It ignores the inbound
 // gate cooldown (a deliberate Collect press, not a gate crossing)
 // and sets the outbound one like travel does. Refuses only the
 // Market itself: Collect is the recovery path from every other
 // area, Technocopia interiors included.
 bool retreatToMarket(unsigned presence,Profiler* profiler=nullptr) {
  if(!exploring || presence==0 || area==AreaId::Market) return false;
  dismountAll(); // Collect is the always-available recovery, interiors included (Boss playtest 2026-12-08: Square must return him to the ramen shop from Technocopia too).
  area=AreaId::Market;
  bumpVisit();
  for(int i=0;i<12;i++) walkers[static_cast<std::size_t>(i)]={-1.8f+1.2f*static_cast<float>(i%4),1.5f-1.2f*static_cast<float>(i/4)};
  gateCooldown=30; requireRelease(); resetTetherParticipation(); refresh(presence,profiler); return true;
 }
 bool inTechnocopia() const { return area==AreaId::TechnocopiaLobby || area==AreaId::TechnocopiaResearch; }
 void step(const std::array<Input,12>& in,unsigned presence,Profiler* profiler=nullptr,bool allowStreetTravel=true) {
  if(!exploring) return;
  // Depth 6: corrupt scooter state fails closed before anyone moves.
  // Mounting already refuses indoors/unowned, but a state that says
  // riding indoors, riding unowned, or coasting indoors used to move
  // at scooter/coast speed anyway (absent slots included). Legit
  // states never look like this: entering an interior parks every
  // scooter, and ownership gates the mount.
  for(auto& s:scooters) { s.normalize(); if(inTechnocopia() && (s.riding || s.coast)) s.park(); }
  crossedGate=false;
  mountRefusedIndoors=false; mountRefusedUnowned=false;
  // District depth 6: a corrupt INT_MIN cooldown overflowed on
  // decrement (UBSan); a corrupt huge one pinned every gate shut.
  // Authored cooldowns are 12/15/30; clamp to the visits cap.
  gateCooldown=std::min(100000,std::max(0,gateCooldown));
  if(gateCooldown>0) --gateCooldown;
  if(tetherClampTicks>100000u) tetherClampTicks=100000u;
  if(tetherClampTicks>0) --tetherClampTicks;
  bool travelled=false;
  const auto preMoveWalkers=walkers; // separation mover mask: whose position movement changed this tick
  for(unsigned i=0;i<12;i++) {
   const bool active=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
   if(active && (std::abs(Arena::safe(in[i].x))>0.3f || std::abs(Arena::safe(in[i].z))>0.3f || in[i].interact || in[i].fire || in[i].dodge || in[i].charge || in[i].collect || in[i].guard)) { tetherParticipated[i]=true; tetherIdleTicks[i]=0; }
   else if(tetherIdleTicks[i]<1000000) ++tetherIdleTicks[i];
   const bool down=active && (in[i].interact || in[i].fire);
   const bool confirmEdge=down && !confirmHeld[i];
   confirmHeld[i]=down;
   if(!active) {
    // Interruption parks momentum (depth pass 2): a disconnected,
    // cancelling, or absent rider used to keep cruising velocity
    // frozen and launch on the reconnect tick with no input. Riding
    // itself is kept, so the scooter is never lost; the dodge latch
    // re-arms so the first press after reconnect is a fresh edge.
    scooters[i].vx=0; scooters[i].vz=0; scooters[i].coast=false; scooterHeld[i]=true; // depth 5: a slot joining/reconnecting already holding Dodge must release first, like every joiner edge; a fresh press after release still toggles
    confirmHeld[i]=true; // district depth 6: same joiner rule for Confirm: an absent slot's latch cleared every tick, so joining at a gate holding Confirm crossed it unread on the first tick
    walkCycles[i].step(0.f,0.f,!scooters[i].riding,kWalkSpeedPerTick); continue;
   }
   // Scooter mount/dismount on the dodge button (free in exploration).
   // Edge-triggered so holding the button does not toggle repeatedly.
   const bool scooterDown=in[i].dodge, scooterEdge=scooterDown && !scooterHeld[i]; scooterHeld[i]=scooterDown;
   if(scooterEdge) {
    if(scooters[i].riding) scooters[i].dismount();
    else if(!scooters[i].mount(!inTechnocopia())) { mountRefusedIndoors=inTechnocopia(); mountRefusedUnowned=!inTechnocopia() && !scooters[i].owned; } // refusal explains itself: indoors vs unowned, never silent, never the wrong reason (depth 4/5)
   }
   float x=Arena::safe(in[i].x),z=Arena::safe(in[i].z); const float length=std::sqrt(x*x+z*z); if(length>1) { x/=length; z/=length; }
   // Walking is direct; the scooter accelerates and coasts (momentum).
   scooters[i].step(x,z);
   const float intendedX=scooters[i].displacementX(),intendedZ=scooters[i].displacementZ();
   float nx=std::clamp(walkers[i].x+scooters[i].displacementX(),-kWalkBoundX,kWalkBoundX),nz=std::clamp(walkers[i].z+scooters[i].displacementZ(),-kWalkBoundZ,kWalkBoundZ);
   if(area==AreaId::Market && std::abs(nx)<2.95f && nz< -8.38f) { if(walkers[i].z< -8.38f) nx=walkers[i].x; else nz=-8.38f; } // simple counter AABB; buildings are outside walk bounds
   // One radial push-out per prop: a circle's push-out keeps the
   // tangential part of the move, so a walker slides around the prop;
   // the slide assist inside handles the exactly head-on case. (An
   // earlier x-first pass dropped that pass's z correction, which
   // made a walker steering past the Burnside Fountain lose ground
   // every tick and stall on its rim; playable path 2026-12-09.)
   const float moveX=nx-walkers[i].x,moveZ=nz-walkers[i].z;
   resolvePropCollision(area,nx,nz,i,moveX,moveZ);
   const bool waterBlocked=resolveDeepWater(area,walkers[i].x,walkers[i].z,nx,nz,0.32f,&shoreSlide[i],x,z); // deep ponds block; footbridge/shallows cross; a head-on push slides round the shore
   walkers[i].x=nx; walkers[i].z=nz;
   // Player tether (gameplay/tether.h): after movement, before the travel
   // check. At the 6.0 radius the clamp kept a lone player out of the
   // gate trigger disc; at 8.0 the stall point sits inside the disc, so
   // the clamp alone no longer guards: the held flag below is what
   // keeps a lone player at a gate with the group far behind from
   // crossing alone (travel() refuses a held player). step() already
   // returns early while !exploring, so the counter and the opening walk
   // never reach this. Only the player who just moved is clamped; idle
   // players are never moved by the tether.
   const unsigned anchor=tetherAnchorMask(presence,i,in);
   const bool tetherClamped=clampToTether(walkers,anchor,i);
   if(tetherClamped) { tetherClampTicks=240; lastTetherClampPlayer=static_cast<int>(i); }
   // A player at (or past) the tether circle is held, whether the clamp
   // moved them this tick or they are standing still on the circle: a
   // still player on the circle must not cross alone on Confirm either.
   // Recomputed from the same anchor every tick, so the hold clears the
   // moment the party regroups and the distance drops below the radius.
   // The anchor is the participation mask, so idle slots never hold a
   // driver back. A lone present player is never held: the anchor is
   // their own position, so the distance is zero.
   unsigned anchorCount=0; for(unsigned j=0;j<12;j++) if((anchor&(1u<<j))!=0) ++anchorCount;
   tetherHeld[static_cast<std::size_t>(i)]=tetherDistance(walkers,anchor,i)>=tetherRadiusForCount(anchorCount)-1e-4f;
   // Blocked momentum bleeds (scooter depth 3): a rider held by the
   // tether, pressed against the walk bound, or stopped at the Market
   // counter kept full cruise velocity while standing still, then
   // launched or drifted a full coast when the block cleared.
   // Velocity now reflects realized displacement on a hard block:
   // what the world did not let the scooter do, it does not keep.
   // Prop/water slide is untouched: tangential push-out is real
   // motion, and bleeding it made riders crawl around props.
   // Depth 4: deep water is the fourth hard block. The shore is
   // axis-aligned with no slide assist, so a blocked axis bleeds to
   // its realized displacement; the free axis keeps its slide.
   if(scooters[i].riding) {
    const float realizedX=walkers[i].x-preMoveWalkers[i].x,realizedZ=walkers[i].z-preMoveWalkers[i].z;
    const bool boundX=std::abs(walkers[i].x)>=kWalkBoundX-1e-4f && intendedX*walkers[i].x>0.f;
    const bool boundZ=std::abs(walkers[i].z)>=kWalkBoundZ-1e-4f && intendedZ*walkers[i].z>0.f;
    const bool counter=area==AreaId::Market && std::abs(walkers[i].x)<2.95f && walkers[i].z<=-8.38f+1e-4f && intendedZ<0.f;
    if((tetherClamped || boundX || waterBlocked) && std::abs(realizedX)<std::abs(intendedX)) scooters[i].vx=realizedX;
    if((tetherClamped || boundZ || counter || waterBlocked) && std::abs(realizedZ)<std::abs(intendedZ)) scooters[i].vz=realizedZ;
   }
   walkCycles[i].step(walkers[i].x-preMoveWalkers[i].x,walkers[i].z-preMoveWalkers[i].z,!scooters[i].riding,kWalkSpeedPerTick);
   // Street gates require a fresh Confirm/X press while standing in
   // the trigger (Boss, playtest G-054). Walking in no longer crosses.
   // The party travels together, at most once/tick, and gateCooldown
   // (30 after travel, 20 on enter) stops ping-pong. Session may pass
   // allowStreetTravel=false when the current objective says to stay.
   // Session's interaction routing still runs first and consumes the
   // frame when a landmark/NPC fires, and its nearGate guards keep a
   // gate-zone press from firing an interaction instead of traveling.
   if(allowStreetTravel && confirmEdge && travel(i,presence,profiler)) { travelled=true; crossedGate=true; break; } // party travels together, at most once/tick
  }
  // Walker separation (gameplay/walker_separation.h): after every
  // present player has moved, nudge overlapping bodies apart so
  // walkers do not stack on one spot. Skipped on a travel tick:
  // travel just placed the party on its authored spawn grid.
  // step() already returned early while !exploring, and Session
  // routes menu/modal frames away from here, so fights and menus
  // never separate. The push re-clamps to the walk bounds and the
  // Market counter front, the same limits movement applies.
  unsigned movers=0;
  for(unsigned i=0;i<12;i++) if(walkers[i].x!=preMoveWalkers[i].x || walkers[i].z!=preMoveWalkers[i].z) movers|=1u<<i;
  const auto prePushWalkers=walkers;
  if(!travelled && separateWalkers(walkers,presence,movers)) {
   for(unsigned i=0;i<12;i++) {
    if((presence&(1u<<i))==0) continue;
    walkers[i].x=std::clamp(walkers[i].x,-kWalkBoundX,kWalkBoundX); walkers[i].z=std::clamp(walkers[i].z,-kWalkBoundZ,kWalkBoundZ);
    if(area==AreaId::Market && std::abs(walkers[i].x)<2.95f && walkers[i].z< -8.38f) {
     if(std::abs(prePushWalkers[i].x)<2.95f && prePushWalkers[i].z< -8.38f) walkers[i].x=prePushWalkers[i].x; // already inside the counter zone before the push: mirror movement, which freezes x there and lets z run to the bound
     else { const float penZ=-8.38f-walkers[i].z,penX=2.95f-std::abs(walkers[i].x); if(penZ<=penX) walkers[i].z=-8.38f; else walkers[i].x=walkers[i].x<0?-2.95f:2.95f; } // pushed in from outside: exit by the nearer edge, so the clamp never moves a walker farther than the push did
    }
   }
  }
  // Separation can push a walker into a prop; resolve again so no
  // walker ends a tick inside solid geometry.
  if(!travelled) for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) {
   resolvePropCollision(area,walkers[i].x,walkers[i].z,i);
   resolveDeepWater(area,prePushWalkers[i].x,prePushWalkers[i].z,walkers[i].x,walkers[i].z);
  }
  if(!travelled) refresh(presence,profiler);
 }
};
inline bool validWorld(const DistrictWorld& w) {
 const int area=static_cast<int>(w.area);
 if(area<0 || area>=kWorldAreas || (w.visited&~4095u)!=0 || (w.visited&1u)==0 || (w.visited&(1u<<static_cast<unsigned>(area)))==0 || (!w.exploring && area!=0)) return false;
 for(int i=0;i<kWorldAreas;i++) if(w.visits[static_cast<std::size_t>(i)]<0 || w.visits[static_cast<std::size_t>(i)]>100000 || (((w.visited&(1u<<static_cast<unsigned>(i)))!=0)!=(w.visits[static_cast<std::size_t>(i)]>0))) return false;
 for(const auto& p:w.walkers) if(!std::isfinite(p.x) || !std::isfinite(p.z) || std::abs(p.x)>kWalkBoundX || std::abs(p.z)>kWalkBoundZ) return false;
 for(const auto& s:w.scooters) if(!validScooter(s)) return false;
 if(w.inTechnocopia()) for(const auto& s:w.scooters) if(s.riding || s.coast) return false; // depth 6: coast indoors is as unreachable as riding indoors
 return true;
}
// Day 3 G5: the arrival line — the first area-specific line of the
// guide, as one derivation. worldText() calls this for each area's first
// line, and the arrival banner calls it for the area the party just
// entered, so the banner and the guide cannot disagree about what is
// here. Only Miss Ramen's door state changes its area's first line; every
// other first line is unconditional. Returns "" only for AreaId::Count.
inline std::string areaArrivalLine(AreaId area,bool missRamenEnterable,unsigned bossDiscovered=0) {
 switch(area) {
  case AreaId::Market: return "Worcester Public Market, Green Street food hall. Kuru Kuru Ramen Counter is the centre stall, first shop in the city; press Collect to open the counter. Other stalls shuttered. Smiley face here.";
  case AreaId::Canal: return "Blue paving marks the BURIED canal, not an existing open waterway. Return to Market for food/customer/cat.";
  case AreaId::PortlandStreet: return "Technocopia entrance (44 Portland Street): Press Confirm at the building to enter the lobby.";
  case AreaId::KelleySquare: return "Kelley Square: the square, the circle, the negotiations. A three-decker row marker stands here. The Stuggle Brother wanders here on afternoons. Listen for the shout.";
  case AreaId::WorcesterCommon: return "Burnside Fountain (Turtle Boy) stands at the Common. Press Confirm to examine it.";
  case AreaId::SouthbridgeStreet: return missRamenEnterable?"Miss Ramen (west): a 1948 lunch car, now serving ramen. Blue pillar, striped awning, elevated railroad behind it. The door stands open. Press Confirm to enter Miss Ramen.":"Miss Ramen (west): a 1948 lunch car, now serving ramen. Blue pillar, striped awning, elevated railroad behind it. Press Confirm to examine it.";
  case AreaId::NorwichStreet: return "Norwich Street: Dead City filmed here in May 2024 (8 Norwich Street, Norwich and Foster). No cars, just ramen and the occasional hungry shuffle.";
  case AreaId::QuinsigamondLake: return (bossDiscovered&(1u<<static_cast<unsigned>(BossId::BrineMatriarch)))!=0?"Quinsigamond Lake: four miles of still water between Worcester and Shrewsbury, rowed since 1857, a 2,000-meter course at Regatta Point. The shallows are the Matriarch's broth-testing platform.":"Quinsigamond Lake: four miles of still water between Worcester and Shrewsbury, rowed since 1857, a 2,000-meter course at Regatta Point.";
  case AreaId::TechnocopiaLobby: return "Lobby: reception, directory, elevator (right). Exit to Portland Street (left).";
  case AreaId::TechnocopiaResearch: return "Floor 6 research: programming, chemistry, electronics, fabrication, tasting. Elevator (right) returns to the lobby.";
  case AreaId::ShrewsburyStreet: return "Shrewsbury Street: Worcester's Restaurant Row! Visit the Tasting Hall (north-center) for a three-broth flight, or stroll with neighborhood pets.";
  case AreaId::ElmPark: return "Elm Park: one of the first public park land purchases in America (1854). Cross the red footbridge, try Yuzu-Shio at the kiosk, or pet the park's cats and dogs.";
  default: return "";
 }
}
inline std::string worldText(const DistrictWorld& w,unsigned presence,bool canalLiberated=false,bool portlandLiberated=false,bool commonLiberated=false,bool titanLiberated=false,bool truffleLiberated=false,bool kelleyLiberated=false,bool brothWalkerActive=false,bool missRamenEnterable=false,bool goldenRematchAvailable=false,bool goldenDefeated=false,bool convergenceAvailable=false,bool convergenceComplete=false,bool bettysEnterable=false,unsigned eggsFound=0,bool susanoGateOpen=false,bool susanoDefeated=false,bool railLiberated=false,bool brineLiberated=false,bool chalkLiberated=false,bool latticeLiberated=false,bool blizzardLiberated=false,bool orchardLiberated=false,bool chimneyLiberated=false,bool bellLiberated=false,bool archiveLiberated=false,bool brokerLiberated=false,bool lanternLiberated=false,unsigned bossDiscovered=0,bool susanoRetryLive=false) {
 if(!w.exploring) return "Triangle (Soy sauce binding) / EXPLORE DISTRICT: walk after a fight; opening/combat cannot be skipped.";
 if(!w.areaValid()) return ""; // district depth 6: a corrupt area indexed kAreas/visits out of bounds (UBSan); no district, no guide line, like the arrival banner
 // C2 spoiler gating (Boss decision 2026-11-13): an unbeaten boss challenge
 // line shows only once the boss is discovered (the map rule, one
 // derivation: BossRecord.discovered, passed as a bitmask). Undiscovered
 // spots show no line at all; beaten quiet-now lines are unchanged
 // (defeat implies discovery in production). Default 0 fails closed.
 const auto discovered=[bossDiscovered](BossId id) { return (bossDiscovered&(1u<<static_cast<unsigned>(id)))!=0; };
 // Batch P2, A4: the seal headings and the challenge-line
 // mid-sentence venue names below derive from the single-home
 // venue table (bossVenue / bossVenueHeading in the registry),
 // never from literals here, so the guide and the objective name
 // the same place. The quiet-line demonstrative prose (e.g.
 // "this machine shop is liberated") is pre-existing wording,
 // not table-derived. The pigs keep their literals: they have no
 // venue entry by design.
 std::string text;
 text.reserve(2048); // perf depth 2: guide body growth reallocations
 // D19 (hardware test 2026-12-11): the header said WALKING on the
 // scooter. It names the lead (lowest present) player's mode.
 { bool riding=false; for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) { riding=w.scooters[i].riding; break; }
   text+=riding?"RIDING | ":"WALKING | "; }
 text+=kAreas[static_cast<std::size_t>(w.area)].name; text+="\n";
 // H-F8: the landmark list is cut from the guide (no landmark-to-area
 // mapping exists, and the named landmarks cannot be visited); the
 // hand-authored schematic sentence (street links) stays, on the first
 // visit only (A33: the static block collapses after the first visit;
 // the ruling cuts the landmark list, it does not make the schematic
 // every-visit). Gates, POIs, and boss lines below are unaffected.
 if(w.visits[static_cast<std::size_t>(w.area)]<=1)
  text+="Hand-authored schematic: Green Street link, Harding Street buried Blackstone Canal trace, Kelley Square to the south, Southbridge Street farther south, Quinsigamond Lake to the east.\nCross-streets: Main Street joins Kelley Square to the Common; Green Street and Franklin Street join Southbridge Street to Portland Street.\nNot a navigation map.\nWoostah, the city of 7 Bowls, MA 01610 - every storefront sells ramen. Daily special: call 508-555-RAMN.\n";
 const auto& def=kAreas[static_cast<std::size_t>(w.area)];
 if(w.inTechnocopia()) { text+=areaArrivalLine(w.area,missRamenEnterable,bossDiscovered); text+="\n"; }
 else {
  // D7-4: an unvisited destination is never named in the guide,
  // mirroring the map's "??? (unvisited)" rule and the B11 gate
  // prompts; the gate direction is a presence fact and always named.
  // The "via" street clause stays: the street links are published in
  // the schematic sentence above and name no destination.
  const auto gateDestName=[&w](AreaId dest) -> const char* { return (w.visited&(1u<<static_cast<unsigned>(dest)))!=0?kAreas[static_cast<std::size_t>(dest)].name:"???"; };
  if(def.west!=AreaId::Count) { text+="West gate (left, stone arch): "; text+=gateDestName(def.west); text+=".\n"; }
  if(def.east!=AreaId::Count) { text+="East gate (right, stone arch): "; text+=gateDestName(def.east); text+=".\n"; }
  if(def.south!=AreaId::Count) { text+="South gate (bottom, stone arch): "; text+=gateDestName(def.south); text+=" via "; text+=def.southStreet; text+=".\n"; }
  if(def.north!=AreaId::Count) { text+="North gate (top, stone arch): "; text+=gateDestName(def.north); text+=" via "; text+=def.northStreet; text+=".\n"; }
  if(w.area==AreaId::Market) { text+=areaArrivalLine(w.area,missRamenEnterable,bossDiscovered); text+="\n"; }
  if(w.area==AreaId::Market) {
   if(goldenDefeated) text+="The Golden Chicken is beaten, but it returns for a rematch. Step inside the Kuru Kuru Ramen Counter and press Confirm to step inside, walk to the counter, and order The Four-Ajitama Bowl again.\n";
   else if(goldenRematchAvailable) text+="The Golden Chicken has returned to the Market.\nAll fourteen seals are collected.\nStep inside the Kuru Kuru Ramen Counter and press Confirm to step inside, walk to the counter, and order The Four-Ajitama Bowl for the final rematch.\n";
   text+="Green Hill Park (east): Worcester's largest park, almost 500 acres, Green family estate since 1754. Press Confirm to examine it.\n";
   // Historical Easter eggs (M7): bitmask follows kHistoricalEasterEggs
   // order (see gameplay/historical_easter_eggs.h): bit 0 smiley, 1 valentines.
   if((eggsFound&3u)==3u) text+="Plaques: the smiley and the valentine are in the field guide.\n";
   else {
    // H-F2: until a plaque is discovered (its easter-egg bit set by a
   // Square read at the marker, which shows the verified fact), the
   // guide names only the marker and the press, mirroring the
   // historical map's count-only rule; the fact itself lives in the
   // field guide once discovered.
   if((eggsFound&1u)==0) text+="Smiley plaque (center): a marker stands here. Press Confirm to read it.\n";
    if((eggsFound&2u)==0) text+="Valentine plaque (east): a marker stands here. Press Confirm to read it.\n";
   }
  }
  if(w.area==AreaId::Canal) { text+=areaArrivalLine(w.area,missRamenEnterable,bossDiscovered); text+="\n"; text+="Blackstone Canal trace (west): blue paving marks the buried canal, 1828-1848. Press Confirm to examine it.\n"; text+=canalLiberated?bossVenueHeading(BossId::KettleWarden)+" (east): quiet now. The Kettle Warden is beaten and this restaurant is liberated.\n":discovered(BossId::KettleWarden)?bossVenueHeading(BossId::KettleWarden)+" (east): the Kettle Warden enforces the three-ajitama rule here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.\n":""; text+=titanLiberated?"Broth lab (west): quiet now. The Tonkotsu Titan is beaten and this laboratory is liberated.\n":discovered(BossId::TonkotsuTitan)?"Broth lab (west): the Tonkotsu Titan stirs the underground laboratory here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.\n":""; text+=((eggsFound&32u)!=0)?"Plaques: the canal marker is in the field guide.\n":"Blackstone Canal marker: a marker stands here. Press Confirm to read it.\n"; }
  if(w.area==AreaId::PortlandStreet) { text+=areaArrivalLine(w.area,missRamenEnterable,bossDiscovered); text+="\n"; text+="Union Station (east): opened 1911, Watson & Huckel. Press Confirm to examine it.\n"; text+="Dead City filmed on Portland and Franklin in 2024, and hordes returned in December 2025. Sometimes a hungry resident shuffles by here, asking for broth.\n"; text+=portlandLiberated?bossVenueHeading(BossId::CensusHen)+" (west): quiet now. The Census Hen is beaten and this restaurant is liberated.\n":discovered(BossId::CensusHen)?bossVenueHeading(BossId::CensusHen)+" (west): the Census Hen audits every bowl here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.\n":""; text+=railLiberated?bossVenueHeading(BossId::RailConductor)+" (east south): quiet now. The Rail Conductor is beaten and this restaurant is liberated.\n":discovered(BossId::RailConductor)?bossVenueHeading(BossId::RailConductor)+" (east south): the Rail Conductor runs the timetable here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.\n":""; text+=((eggsFound&16u)!=0)?"Plaques: the mansion marker is in the field guide.\n":"Salisbury Mansion marker: a marker stands here. Press Confirm to read it.\n"; text+=lanternLiberated?bossVenueHeading(BossId::LanternFowl)+" (west): quiet now. The Lantern Fowl is beaten and the lantern is dark.\n":discovered(BossId::LanternFowl)?bossVenueHeading(BossId::LanternFowl)+" (west): the Lantern Fowl opens its eye in the "+std::string(bossVenue(BossId::LanternFowl))+" here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.\n":""; }
  if(w.area==AreaId::KelleySquare) { text+=areaArrivalLine(w.area,missRamenEnterable,bossDiscovered); text+="\n"; text+=kelleyLiberated?"Pork house (west): quiet now. The Chashu Emperor is beaten and this pork house is liberated.\n":discovered(BossId::ChashuEmperor)?"Pork house (west): the Chashu Emperor rules the pork house here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.\n":""; text+=((eggsFound&64u)!=0)?"Plaques: the three-decker row is in the field guide.\n":"Three-decker row: a marker stands here. Press Confirm to read it.\n"; text+=archiveLiberated?bossVenueHeading(BossId::ArchivistChick)+" (north-east): quiet now. The Archivist Chick is beaten and the record is closed.\n":discovered(BossId::ArchivistChick)?bossVenueHeading(BossId::ArchivistChick)+" (north-east): the Archivist Chick reads the record in the "+std::string(bossVenue(BossId::ArchivistChick))+" here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.\n":""; }
 // A8: while the Susano wipe retry is live the circle line keeps
 // the landmark description but drops its press clause: the press
 // arms or fires the retry, it never faces the choice again, and
 // the retry line at the guide head is the press instruction.
  if(w.area==AreaId::WorcesterCommon) { text+=areaArrivalLine(w.area,missRamenEnterable,bossDiscovered); text+="\n"; text+="City Hall steps (west): the Common has stood since 1669. Press Confirm to examine it.\n"; text+="Mechanics Hall (east): built 1857, home of the Hook Organ. Press Confirm to examine it.\n"; text+="Bancroft Tower (west): built 1900, a stone memorial to George Bancroft. Press Confirm to examine it.\n"; text+=commonLiberated?bossVenueHeading(BossId::Glassbeak)+" (east): quiet now. Glassbeak is beaten and this restaurant is liberated.\n":discovered(BossId::Glassbeak)?bossVenueHeading(BossId::Glassbeak)+" (east): Glassbeak refracts the Common here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.\n":""; text+=truffleLiberated?"Truffle house (west): quiet now. The Truffle Tyrant is beaten and this truffle house is liberated.\n":discovered(BossId::TruffleTyrant)?"Truffle house (west): the Truffle Tyrant holds court in the truffle house here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.\n":""; text+=chalkLiberated?bossVenueHeading(BossId::ChalkComb)+" (south): quiet now. The Chalk Comb is beaten and this lecture hall is liberated.\n":discovered(BossId::ChalkComb)?bossVenueHeading(BossId::ChalkComb)+" (south): the Chalk Comb divides by zero in the "+std::string(bossVenue(BossId::ChalkComb))+" here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.\n":""; text+=bellLiberated?bossVenueHeading(BossId::Bellringer)+" (south-west): quiet now. The Bellringer is beaten and the echo is still.\n":discovered(BossId::Bellringer)?bossVenueHeading(BossId::Bellringer)+" (south-west): the Bellringer returns every echo from the "+std::string(bossVenue(BossId::Bellringer))+" here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.\n":""; if(susanoDefeated) text+="Convergence circle (east): the Susano Chicken has fallen. The crownless bowl is claimed: every item in the game is yours to carry.\n"; else if(susanoGateOpen) text+=susanoRetryLive?"Convergence circle (east): the secret gate stands open where no gate was.\n":"Convergence circle (east): the secret gate stands open where no gate was. Press Confirm to face the choice.\n"; else if(convergenceComplete) text+="Convergence circle (east): fourteen seals rest here now. Limitless Ajitama is awake.\n"; else if(convergenceAvailable) text+="Convergence circle (east): fourteen seals, one bowl. Press Confirm to begin the Ramen Convergence.\n"; if((eggsFound&140u)==140u) text+="Plaques: every marker on the Common is in the field guide.\n"; else { if((eggsFound&4u)==0) text+="1850 convention marker: a marker stands here. Press Confirm to read it.\n"; if((eggsFound&8u)==0) text+="Burnside Fountain plaque: a marker stands here. Press Confirm to read it.\n"; if((eggsFound&128u)==0) text+="Elm Park marker: a marker stands here. Press Confirm to read it.\n"; } }
  if(w.area==AreaId::SouthbridgeStreet) { text+=areaArrivalLine(w.area,missRamenEnterable,bossDiscovered); text+="\n"; text+="Totality wall (center): geometric faces on the side wall of George's Coney Counter. Press Confirm to examine the wall.\n"; text+="Hurricane Betty's (east): the only storefront that does not sell ramen. Its sign reads SAVING THE WORLD ONE BOWL AT A TIME."; text+=bettysEnterable?" The door stands open. Press Confirm to step inside.\n":" Press Confirm to examine it.\n"; text+="Locals: June cooks at Miss Ramen, Rosa and Tomas are here, Eddie holds court at Betty's. Press Confirm to talk.\n"; text+=chimneyLiberated?bossVenueHeading(BossId::ChimneyRooster)+" (south): quiet now. The Chimney Rooster is beaten and the flue is clear.\n":discovered(BossId::ChimneyRooster)?bossVenueHeading(BossId::ChimneyRooster)+" (south): the Chimney Rooster fans the soot in the "+std::string(bossVenue(BossId::ChimneyRooster))+" here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.\n":""; }
  if(w.area==AreaId::NorwichStreet) { text+=areaArrivalLine(w.area,missRamenEnterable,bossDiscovered); text+="\n"; text+="American Antiquarian Society (north): founded 1812 by Isaiah Thomas, the first historical society in America with a national scope. Press Confirm to examine it.\n"; text+=latticeLiberated?bossVenueHeading(BossId::LatticeBantam)+" (south-east): quiet now. The Lattice Bantam is beaten and this machine shop is liberated.\n":discovered(BossId::LatticeBantam)?bossVenueHeading(BossId::LatticeBantam)+" (south-east): the Lattice Bantam checks the load path in the "+std::string(bossVenue(BossId::LatticeBantam))+" here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.\n":""; if(brothWalkerActive) text+="A hungry resident shuffles nearby, arms raised. Press Confirm to offer a bowl.\n"; }
  if(w.area==AreaId::QuinsigamondLake) { text+=areaArrivalLine(w.area,missRamenEnterable,bossDiscovered); text+="\n"; text+=brineLiberated?bossVenueHeading(BossId::BrineMatriarch)+" (east): open as Regatta Point Brine Shack. Press Confirm to order.\n":discovered(BossId::BrineMatriarch)?bossVenueHeading(BossId::BrineMatriarch)+" (east): the Brine Matriarch tests every bowl's salinity here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.\n":""; text+=orchardLiberated?bossVenueHeading(BossId::OrchardHen)+" (north): quiet now. The Orchard Hen is beaten and the scallions are safe.\n":discovered(BossId::OrchardHen)?bossVenueHeading(BossId::OrchardHen)+" (north): the Orchard Hen keeps the ledger in the "+std::string(bossVenue(BossId::OrchardHen))+" here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.\n":""; }
  if(w.area==AreaId::ShrewsburyStreet) { text+=areaArrivalLine(w.area,missRamenEnterable,bossDiscovered)+"\nRestaurant Row Tasting Hall (north-center): open for bowls and broth flights. Press Confirm to eat.\n"; text+=brokerLiberated?bossVenueHeading(BossId::BrothBroker)+" (south-east): quiet now. The Broth Broker is beaten and the chart is still.\n":discovered(BossId::BrothBroker)?bossVenueHeading(BossId::BrothBroker)+" (south-east): the Broth Broker sells broth futures on the "+std::string(bossVenue(BossId::BrothBroker))+" here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.\n":""; }
  if(w.area==AreaId::ElmPark) { text+=areaArrivalLine(w.area,missRamenEnterable,bossDiscovered)+"\nThe Footbridge (north-center): open for Yuzu-Shio bowls. Press Confirm to eat.\n"; text+=blizzardLiberated?bossVenueHeading(BossId::BlizzardBroody)+" (north): quiet now. The Blizzard Broody is beaten and this snowfield is liberated.\n":discovered(BossId::BlizzardBroody)?bossVenueHeading(BossId::BlizzardBroody)+" (north): the Blizzard Broody brings the whiteout in the "+std::string(bossVenue(BossId::BlizzardBroody))+" here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.\n":""; }
 }
 int presentCount=0; for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) ++presentCount;
 // Interiors depth 2026-12-09: Technocopia has no street gates and
 // scooters stay outside, so the footer teaches doors and the
 // elevator there instead of gate crossings.
 if(w.inTechnocopia()) text+="Left stick / lower-left touch: walk. Doors and the elevator open with Confirm. Scooters stay outside.\nPress Map to see the world map (no fast travel; walk or scooter).\nDetail: two detail slots follow the two closest chunks; adjacent areas stay loaded.";
 else text+=presentCount<=1
  ?"Left stick / lower-left touch: walk. Stand at a gate and press Confirm to cross.\nDodge/Circle: mount or dismount your scooter (2x walking speed, outdoors only; no cars in Worcester).\nPress Map to see the world map (no fast travel; walk or scooter).\nDetail: two detail slots follow the two closest chunks; adjacent areas stay loaded."
  :"Left stick / lower-left touch: walk. Stand at a gate and press Confirm to move the whole party.\nDodge/Circle: mount or dismount your scooter (2x walking speed, outdoors only; no cars in Worcester).\nPress Map to see the world map (no fast travel; walk or scooter).\nDetail: two detail slots follow the two closest chunks; adjacent areas stay loaded.";
 for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) { text+="\n"; w.appendGateLine(text,i); }
 return text;
}
inline std::string saveWorld(const DistrictWorld& w) {
 std::ostringstream s; s.imbue(std::locale::classic()); s<<std::setprecision(std::numeric_limits<float>::max_digits10);
 s<<(w.exploring?1:0)<<' '<<static_cast<int>(w.area)<<' '<<w.visited; for(int i=0;i<kWorldAreas;i++) s<<' '<<w.visits[static_cast<std::size_t>(i)]; for(const auto& p:w.walkers) s<<' '<<p.x<<' '<<p.z;
 for(int i=0;i<12;i++) s<<' '<<(w.scooters[static_cast<std::size_t>(i)].owned?1:0);
 const auto payload=s.str(); return "RTWORLD 8 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadWorld(const std::string& text,DistrictWorld& destination) {
 if(text.size()>1024) return false; const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic()); std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTWORLD" || version<1 || version>8) return false; h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic()); DistrictWorld w; int exploring{-1},area{-1};
 if(!(s>>exploring>>area>>w.visited) || exploring<0 || exploring>1 || area<0 || area>=kWorldAreas) return false;
 w.exploring=exploring==1; w.area=static_cast<AreaId>(area);
 w.visits.fill(0);
 if(version==1) {
  if(area>1) return false;
  if(!(s>>w.visits[0]>>w.visits[1])) return false;
 } else if(version==2 || version==3) {
  for(int i=0;i<7;i++) if(!(s>>w.visits[static_cast<std::size_t>(i)])) return false;
 } else if(version==4) {
  for(int i=0;i<8;i++) if(!(s>>w.visits[static_cast<std::size_t>(i)])) return false;
 } else if(version==5) {
  for(int i=0;i<9;i++) if(!(s>>w.visits[static_cast<std::size_t>(i)])) return false;
 } else if(version==6 || version==7) {
  for(int i=0;i<10;i++) if(!(s>>w.visits[static_cast<std::size_t>(i)])) return false;
 } else {
  for(int i=0;i<kWorldAreas;i++) if(!(s>>w.visits[static_cast<std::size_t>(i)])) return false;
 }
 if(version>=7) { for(auto& p:w.walkers) if(!(s>>p.x>>p.z)) return false; } else { for(int i=0;i<4;i++) if(!(s>>w.walkers[static_cast<std::size_t>(i)].x>>w.walkers[static_cast<std::size_t>(i)].z)) return false; }
 if(version>=3) {
  // Scooter ownership persists; riding and velocity are transient (a load
  // always starts dismounted, which is the safe default).
  for(int i=0;i<(version>=7?12:4);i++) { int owned{-1}; if(!(s>>owned) || owned<0 || owned>1) return false; w.scooters[static_cast<std::size_t>(i)].owned=owned==1; w.scooters[static_cast<std::size_t>(i)].riding=false; w.scooters[static_cast<std::size_t>(i)].vx=0; w.scooters[static_cast<std::size_t>(i)].vz=0; w.scooters[static_cast<std::size_t>(i)].coast=false; }
 } else {
  // v1/v2 saves predate scooters; scooters are owned from the opening.
  for(int i=0;i<12;i++) w.scooters[static_cast<std::size_t>(i)].owned=true;
 }
 s>>std::ws; if(!s.eof() || !validWorld(w)) return false;
 if(version==8 && saveWorld(w)!=text) return false; // district depth 6: canonical v8 payload, like RTCLOCK/RTWEATHER; legacy versions keep their shapes. A matching-hash non-canonical spelling (leading zeros, plus sign, extra spaces) loaded before.
 w.gateCooldown=30; w.requireRelease(); w.refresh(); destination=w; return true;
}
}
