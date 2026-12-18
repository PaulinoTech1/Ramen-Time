// World map (Cinematic Combat and Visual Overhaul, M12-M14, Sections
// 30-32). The map is derived from the existing world, boss, and quest
// state; it is never a separate data source. Susano is hidden until
// legitimately discovered. There is no fast travel: the map is a view,
// and the route planner reports walking vs scooter times for the walk
// the player still has to make.
#pragma once
#include <array>
#include <cmath>
#include <algorithm>
#include <string>
#include <string_view>
#include <vector>
#include "boss_progress.h"
#include "boss_registry.h"
#include "historical_map.h"
#include "world.h"
#include "living_worcester.h"
namespace ramen {
// The map's single-interaction-owner rule (co-op): one player opens the
// map and owns it; only the owner's Map press (or Dodge) closes it.
// Other players' Map presses are ignored while it is open.
struct MapState { bool open{}; int owner{-1}; AreaId destination{AreaId::Count}; };
// Map depth 5: a corrupt AreaId (past Count or negative) fails closed
// on every map derivation instead of indexing kAreas or shifting the
// visited mask. Count itself is the no-area sentinel, also invalid here.
inline bool mapAreaValid(AreaId id) { const int a=static_cast<int>(id); return a>=0 && a<kWorldAreas; }
// The map order (RT-13 grid): the outdoor districts row by row, north
// row first, each row west to east, then the Technocopia interiors. One home for the text map rows and destination cycling,
// so cycling steps through districts in the order the map shows them
// (numeric AreaId order jumps Market -> Canal -> Kelley -> Common ->
// Portland -> lobby, which reads as random against the schematic).
inline constexpr std::array<AreaId,12> kMapOrder{{AreaId::WorcesterCommon,AreaId::PortlandStreet,AreaId::Market,AreaId::Canal,AreaId::KelleySquare,AreaId::ElmPark,AreaId::NorwichStreet,AreaId::SouthbridgeStreet,AreaId::QuinsigamondLake,AreaId::ShrewsburyStreet,AreaId::TechnocopiaLobby,AreaId::TechnocopiaResearch}};
// A map destination index from Java: 0..9 are the ten areas, 10 is
// AreaId::Count (clear the destination). The JNI used to accept only
// 0..9, so "clear" (9) set the destination to Quinsigamond Lake after
// M2 made the lake AreaId 9, and the D-pad cycled %9 so the lake could
// never be chosen (Operation Big Screen D13). Out-of-range indices are
// invalid and are ignored by the caller, never clamped to an area.
inline bool mapDestinationIndexValid(int area) { return area>=0 && area<=(int)AreaId::Count; }
inline bool openMap(MapState& m,int player) {
 if(m.open || player<0 || player>11) return false;
 m.open=true; m.owner=player; return true;
}
inline bool closeMap(MapState& m,int player) {
 if(!m.open || m.owner!=player) return false;
 m.open=false; m.owner=-1; return true;
}
inline bool toggleMap(MapState& m,int player) {
 if(m.open) return closeMap(m,player);
 return openMap(m,player);
}
// Cycle through visited districts only, in map order. Input from
// another player cannot change the owner's manual destination.
inline bool cycleMapDestination(MapState& map,int player,AreaId start,unsigned visited,int direction) {
 if(!map.open || map.owner!=player || (direction!=1 && direction!=-1)) return false;
 constexpr int count=static_cast<int>(kMapOrder.size());
 int index=-1;
 for(int i=0;i<count;i++) if(kMapOrder[static_cast<std::size_t>(i)]==start) index=i;
 if(index<0) index=direction>0?count-1:0;
 for(int step=0;step<count;++step) {
  index=(index+direction+count)%count;
  const AreaId next=kMapOrder[static_cast<std::size_t>(index)];
  if((visited&(1u<<static_cast<unsigned>(next)))==0) continue;
  map.destination=next;
  return true;
 }
 return false;
}
// A19: forced close (the owner disconnected, or a fight started). The
// destination survives, like closeMap, so reopening resumes it.
inline void forceCloseMap(MapState& m) { m.open=false; m.owner=-1; }
// The map graph: the outdoor chain plus the cross-streets (Historical
// Worcester M8: Main Street between Kelley Square and the Common, Green
// Street and Franklin Street between Southbridge Street and Portland
// Street) plus the Technocopia links (the lobby and research floor have
// no west/east gates; they are reached from Portland Street). Edge
// distances are in world units: 13 for a gate-to-gate outdoor edge,
// 2 for the lobby/elevator. A cross-street edge is also 13: it is one
// street-length walk between districts, the same abstraction as a
// gate-to-gate edge. The 13 is the route-time abstraction, not the
// literal camera gate pitch.
inline constexpr float kMapEdgeOutdoor=13.f, kMapEdgeInterior=2.f;
// RT-13 (Boss 2026-12-14, route times by real length): an area floor is
// 16 wide west-to-east but 21.56 deep north-to-south (world.h tile
// pitch), so a north/south crossing is 21.56/16 times as long as a
// west/east one. North/south edges cost 13 * 21.56/16 = 17.5175.
inline constexpr float kMapEdgeNorthSouth=kMapEdgeOutdoor*21.56f/16.f;
inline bool mapEdge(AreaId a,AreaId b,float& distance) {
 if(!mapAreaValid(a) || !mapAreaValid(b) || a==b) return false;
 const auto& def=kAreas[static_cast<std::size_t>(a)];
 // RT-13 grid: a street costs its length in blocks; the one connector
 // street (Quinsigamond Lake to Shrewsbury Street) spans two blocks.
 if(def.west==b || def.east==b) { distance=kMapEdgeOutdoor*static_cast<float>(gridStreetBlocks(a,b)); return true; }
 if(def.south==b || def.north==b) { distance=kMapEdgeNorthSouth*static_cast<float>(gridStreetBlocks(a,b)); return true; }
 if((a==AreaId::PortlandStreet && b==AreaId::TechnocopiaLobby) || (a==AreaId::TechnocopiaLobby && b==AreaId::PortlandStreet)) { distance=kMapEdgeInterior; return true; }
 if((a==AreaId::TechnocopiaLobby && b==AreaId::TechnocopiaResearch) || (a==AreaId::TechnocopiaResearch && b==AreaId::TechnocopiaLobby)) { distance=kMapEdgeInterior; return true; }
 return false;
}
// The gate-side word for a gateSide code (-1 west, +1 east, -2 south,
// +2 north), shared by the objective direction and the map route
// annotation so the two surfaces cannot disagree about a gate's name.
inline const char* gateSideWord(int side) { return side==-1?"west":side==1?"east":side==-2?"south":side==2?"north":""; }
// The gate side of one map hop (from -> to), in gateSide codes, or 0
// when the hop is not a street gate (the Technocopia links). Derived
// from kAreas, the same table travel() reads, so a hop's side and the
// gate the party would walk through are the same side.
inline int mapHopSide(AreaId from,AreaId to) {
 if(!mapAreaValid(from) || !mapAreaValid(to)) return 0;
 const auto& def=kAreas[static_cast<std::size_t>(from)];
 if(to==def.west) return -1;
 if(to==def.east) return 1;
 if(to==def.south) return -2;
 if(to==def.north) return 2;
 return 0;
}
// The short district name: the kAreas name up to " - " ("Worcester
// Common - Burnside Fountain and Turtle Boy" -> "Worcester Common").
// The objective and map annotations name the district the party stands
// in; the full kAreas name carries the street description and would
// bloat a direction line. Derived from kAreas, never a second table,
// so it cannot drift from the area names.
// Perf depth 3: view form for per-frame derivations (guide, map).
// kAreas names are string literals, so the view stays valid forever
// and composing a line from it allocates only the result.
inline std::string_view areaShortNameView(AreaId area) {
 if(!mapAreaValid(area)) return "";
 const std::string_view name=kAreas[static_cast<std::size_t>(area)].name;
 const auto cut=name.find(" - ");
 return cut==std::string_view::npos?name:name.substr(0,cut);
}
inline std::string areaShortName(AreaId area) {
 return std::string(areaShortNameView(area));
}
// The street clause of a north/south gate in a direction line. The
// Market's south gate runs down Shrewsbury Street to Quinsigamond Lake,
// but Shrewsbury Street is also a district, east of the lake: "go to
// Shrewsbury Street. Take the south gate via Shrewsbury Street" sent a
// player through the Market's south gate expecting that district. When
// the street shares another district's name, the clause also names
// where the gate leads ("via Shrewsbury Street to Quinsigamond Lake").
// The map's first-hop line keeps unvisited areas unnamed (the ??? rule,
// map_depth5), so it passes nameNext=false and says which one it means
// instead: "via Shrewsbury Street (the road, not the district)".
inline std::string gateStreetClause(const char* street,AreaId next,bool nameNext=true) {
 if(street==nullptr || street[0]==0) return "";
 std::string out=" via "; out+=street;
 for(int a=0;a<static_cast<int>(AreaId::Count);++a) {
  const auto area=static_cast<AreaId>(a);
  if(area==next || areaShortNameView(area)!=street) continue;
  if(!nameNext) { out+=" (the road, not the district)"; break; }
  out+=" to ";
  if(next==AreaId::Market) out+="the Market"; else out+=areaShortNameView(next);
  break;
 }
 return out;
}
// Route planning (M14): BFS over the map graph. Walking is 0.04
// units/tick (2.4/s), a scooter is 0.08 (4.8/s, exactly 2x). The times
// are the walk the player still has to make; the map never teleports.
struct MapRoute { std::vector<AreaId> path{}; float distance{}; float walkSeconds{}; float scooterSeconds{}; };
// RT-13: Dijkstra by distance (was BFS by hop count). With equal edge
// costs the two agree; with the longer north/south edges the route and
// its times follow the shortest walk, not the fewest gates. Ties keep
// the lowest area index, so the result is deterministic.
inline MapRoute mapRoute(AreaId from,AreaId to,unsigned knownAreas=(1u<<static_cast<unsigned>(AreaId::Count))-1u) {
 MapRoute route;
 if(!mapAreaValid(from) || !mapAreaValid(to)) return route;
 if(from==to) { route.path.push_back(from); return route; }
 std::array<int,kWorldAreas> prev{}; prev.fill(-1);
 std::array<float,kWorldAreas> dist{}; dist.fill(std::numeric_limits<float>::infinity());
 std::array<bool,kWorldAreas> done{}; done.fill(false);
 dist[static_cast<std::size_t>(from)]=0.f; prev[static_cast<std::size_t>(from)]=static_cast<int>(from);
 for(;;) {
  int cur=-1;
  for(int i=0;i<kWorldAreas;i++) if(!done[static_cast<std::size_t>(i)] && std::isfinite(dist[static_cast<std::size_t>(i)]) && (cur<0 || dist[static_cast<std::size_t>(i)]<dist[static_cast<std::size_t>(cur)])) cur=i;
  if(cur<0) break;
  done[static_cast<std::size_t>(cur)]=true;
  if(cur==static_cast<int>(to)) break;
  for(int i=0;i<kWorldAreas;i++) {
   const auto next=static_cast<AreaId>(i);
   if((knownAreas&(1u<<static_cast<unsigned>(i)))==0) continue;
   if(done[static_cast<std::size_t>(i)]) continue;
   float d=0; if(!mapEdge(static_cast<AreaId>(cur),next,d)) continue;
   const float nd=dist[static_cast<std::size_t>(cur)]+d;
   if(nd<dist[static_cast<std::size_t>(i)]) { dist[static_cast<std::size_t>(i)]=nd; prev[static_cast<std::size_t>(i)]=cur; }
  }
 }
 if(prev[static_cast<std::size_t>(to)]<0) return route; // unreachable
 route.path.reserve(kWorldAreas);
 for(AreaId cur=to;;cur=static_cast<AreaId>(prev[static_cast<std::size_t>(cur)])) {
  route.path.push_back(cur);
  if(cur==from) break;
 }
 std::reverse(route.path.begin(),route.path.end());
 route.distance=dist[static_cast<std::size_t>(to)];
 route.walkSeconds=route.distance/(kWalkSpeedPerTick*60.f);
 route.scooterSeconds=route.distance/(kScooterSpeedPerTick*60.f);
 return route;
}
// First-hop gate wording from one area toward another over the full
// graph, or "" when already there, unreachable, or the origin has no
// street gate (the Technocopia interiors). Session::directionClause
// (the Technocopia path) and the map's unvisited-destination line share
// this derivation, so the two surfaces cannot disagree about the hop.
// firstGateDirection is guard-aware (D1) and intentionally separate.
// Guard behavior is NOT here: F3 (guard-aware routing) lives in the
// areas batch and composes with whatever this returns.
inline std::string firstHopGateText(AreaId from,AreaId target) {
 if(!mapAreaValid(from) || !mapAreaValid(target) || target==from) return "";
 const auto route=mapRoute(from,target);
 if(route.path.size()<2) return "";
 const auto next=route.path[1];
 const auto& def=kAreas[static_cast<std::size_t>(from)];
 if(next==def.east) return "Take the east gate";
 if(next==def.west) return "Take the west gate";
 if(next==def.south) return "Take the south gate"+gateStreetClause(def.southStreet,next,false);
 if(next==def.north) return "Take the north gate"+gateStreetClause(def.northStreet,next,false);
 return "";
}
// Guidance venue labels live in the registry (bossVenue /
// bossVenueHeading in boss_registry.h, the single home since Batch
// P2, A4); the short area names below stay here with the map.
// Short area names for the NextSeal objective line: kAreas names carry
// subtitles ("Portland Street - Union Station link, Technocopia") that
// do not fit a one-line objective. These are the bare names the
// objective lines already used as literals. Named guidanceAreaName,
// not areaShortName: the D1 areaShortName derives from kAreas and
// used to disagree for Canal; Living Worcester PR3 restored the
// real "Canal District" in kAreas, so the derivations now agree
// there too. They stay separate because objective lines want the
// bare name without the kAreas subtitle.
inline const char* guidanceAreaName(AreaId id) {
 switch(id) {
  case AreaId::Market: return "the Market";
  case AreaId::Canal: return "Canal District";
  case AreaId::KelleySquare: return "Kelley Square";
  case AreaId::WorcesterCommon: return "Worcester Common";
  case AreaId::PortlandStreet: return "Portland Street";
  case AreaId::TechnocopiaLobby: return "Technocopia Lobby";
  case AreaId::TechnocopiaResearch: return "Technocopia Research";
  case AreaId::SouthbridgeStreet: return "Southbridge Street";
  case AreaId::NorwichStreet: return "Norwich Street";
  case AreaId::QuinsigamondLake: return "Quinsigamond Lake";
  case AreaId::ShrewsburyStreet: return "Shrewsbury Street";
  case AreaId::ElmPark: return "Elm Park";
  default: return "Worcester";
 }
}
// The area as a prepositional phrase ("on Portland Street", "in the
// Market"): one preposition does not fit every area, so the phrase is
// tabled with the name instead of composed.
inline const char* areaShortPhrase(AreaId id) {
 switch(id) {
  case AreaId::Market: return "in the Market";
  case AreaId::Canal: return "in the Canal District";
  case AreaId::KelleySquare: return "at Kelley Square";
  case AreaId::WorcesterCommon: return "on Worcester Common";
  case AreaId::PortlandStreet: return "on Portland Street";
  case AreaId::TechnocopiaLobby: return "in the Technocopia lobby";
  case AreaId::TechnocopiaResearch: return "on the Technocopia research floor";
  case AreaId::SouthbridgeStreet: return "on Southbridge Street";
  case AreaId::NorwichStreet: return "on Norwich Street";
  case AreaId::QuinsigamondLake: return "at Quinsigamond Lake";
  case AreaId::ShrewsburyStreet: return "on Shrewsbury Street";
  case AreaId::ElmPark: return "in Elm Park";
  default: return "in Worcester";
 }
}
// The area phrase without its preposition, for "go to ..." and "travel
// to ...": "in the Canal District" -> "the Canal District", "on Portland
// Street" -> "Portland Street".
inline std::string areaPhraseObject(std::string_view phrase) {
 const auto sp=phrase.find(' ');
 return std::string(sp==std::string_view::npos?phrase:phrase.substr(sp+1));
}
// Which area a boss's arena is in (M13). Only the seven built bosses have
// a map area; the other regional chickens' districts (Clark, WPI, and the
// rest) are not in the 10-area world yet, so they are undiscovered on the
// map until their areas exist. The pigs are in the areas their worldText
// names (Canal broth lab, Kelley pork house, Common truffle house).
inline AreaId bossMapArea(BossId id) {
 switch(id) {
  case BossId::KettleWarden: return AreaId::Canal;
  case BossId::CensusHen: return AreaId::PortlandStreet;
  case BossId::Glassbeak: return AreaId::WorcesterCommon;
  case BossId::RailConductor: return AreaId::PortlandStreet;
  case BossId::BrineMatriarch: return AreaId::QuinsigamondLake;
  case BossId::ChalkComb: return AreaId::WorcesterCommon;
  case BossId::LatticeBantam: return AreaId::NorwichStreet;
  case BossId::BlizzardBroody: return AreaId::ElmPark;
  case BossId::OrchardHen: return AreaId::QuinsigamondLake;
  case BossId::ChimneyRooster: return AreaId::SouthbridgeStreet;
  case BossId::Bellringer: return AreaId::WorcesterCommon;
  case BossId::ArchivistChick: return AreaId::KelleySquare;
  case BossId::BrothBroker: return AreaId::ShrewsburyStreet;
  case BossId::LanternFowl: return AreaId::PortlandStreet;
  case BossId::GoldenChicken: return AreaId::Market;
  case BossId::ChashuEmperor: return AreaId::KelleySquare;
  case BossId::TonkotsuTitan: return AreaId::Canal;
  case BossId::TruffleTyrant: return AreaId::WorcesterCommon;
  default: return AreaId::Count;
 }
}
// Day 3 G11: the trigger centre for a boss spot, for the 3D floor disc
// and for the host tests that pin the disc to the trigger. One entry per
// boss with a world trigger: the seventeen regional fight spots plus the
// Golden Chicken rematch spot in the Market. The Susano Chicken has no
// world trigger (hidden arena) and returns false, as does Count. The
// positions are the same k* constants the near* trigger checks in
// DistrictWorld use, so the disc and the trigger cannot drift apart;
// the tests assert every table position lies inside its own trigger.
inline bool bossSpotPosition(BossId id,float& x,float& z) {
 switch(id) {
  case BossId::KettleWarden: x=kPressureHouseX; z=kPressureHouseZ; return true;
  case BossId::CensusHen: x=kLedgerOfficeX; z=kLedgerOfficeZ; return true;
  case BossId::Glassbeak: x=kGlassGardenX; z=kGlassGardenZ; return true;
  case BossId::RailConductor: x=kRailPlatformX; z=kRailPlatformZ; return true;
  case BossId::BrineMatriarch: x=kLakeShallowsX; z=kLakeShallowsZ; return true;
  case BossId::ChalkComb: x=kGeometryHallX; z=kGeometryHallZ; return true;
  case BossId::LatticeBantam: x=kMachineShopX; z=kMachineShopZ; return true;
  case BossId::BlizzardBroody: x=kElmParkX; z=kElmParkZ; return true;
  case BossId::OrchardHen: x=kOrchardX; z=kOrchardZ; return true;
  case BossId::ChimneyRooster: x=kChimneyworksX; z=kChimneyworksZ; return true;
  case BossId::Bellringer: x=kBellTowerX; z=kBellTowerZ; return true;
  case BossId::ArchivistChick: x=kLibraryStacksX; z=kLibraryStacksZ; return true;
  case BossId::BrothBroker: x=kTradingFloorX; z=kTradingFloorZ; return true;
  case BossId::LanternFowl: x=kLanternHouseX; z=kLanternHouseZ; return true;
  case BossId::GoldenChicken: x=kGoldenRematchX; z=kGoldenRematchZ; return true;
  case BossId::ChashuEmperor: x=kPorkHouseX; z=kPorkHouseZ; return true;
  case BossId::TonkotsuTitan: x=kBrothLabX; z=kBrothLabZ; return true;
  case BossId::TruffleTyrant: x=kTruffleHouseX; z=kTruffleHouseZ; return true;
  default: return false;
 }
}
// Gate guards (Boss directive 2026-11-11): a boss whose trigger overlaps
// a street gate GUARDS that gate, and the party cannot travel through it
// until the guard is defeated. This table is the single source of truth:
// one entry per (area, gate side, guarding boss), in BossId order, so the
// first living guard of a gate is the lowest-id one (the Census Hen
// names before the Lantern Fowl at Portland Street's west gate, which
// has two guards). Sides use the gateSide codes: -1 west, +1 east,
// -2 south, +2 north. The entries are the boss/gate circle overlaps
// (trigger radius 2 + gate radius 1, so overlap iff the centres are
// 3.0 or less apart: the triggers are inclusive, so discs touching at
// exactly 3.0 overlap too. No pair sits on the boundary (closest in
// 0.30, closest out 3.16), so the strict test comparison agrees),
// verified against bossSpotPosition and kAreas; the
// world tests recompute every overlap from those same constants and
// assert this table matches exactly, so the table cannot drift from the
// triggers. The near-misses are deliberately absent: the Broth Broker
// sits 3.16 from the Market's east gate and the Archivist Chick 4.24
// from Kelley Square's east gate (6.51 from its north gate), so no
// near-miss disc touches its gate.
// The Golden Chicken rematch is deliberately absent too, although its
// trigger sits 2.24 from the Market's west gate: the rematch opens only
// after all fourteen seals, so guarding would seal the direct
// Market-to-Portland link for the whole campaign behind a boss the party
// cannot challenge yet, and the prompt would name a victory the opening
// fight already earned (recordOpeningVictory records victoryCount, never
// defeated). When the rematch is available its branch routes before
// travel in the lens, which already covers the overlap. The Convergence
// circle is not a boss and guards nothing. Defeat state is party-wide
// (RTBOSS 1); no new save record exists for guards.
struct GateGuard { AreaId area; int side; BossId boss; };
inline constexpr std::array<GateGuard,8> kGateGuards{{
 {AreaId::Canal,1,BossId::KettleWarden},         // pressure house (5,-2), 2.24 from the east gate
 {AreaId::PortlandStreet,-1,BossId::CensusHen},  // ledger office (-5,2), 2.24 from the west gate
 {AreaId::WorcesterCommon,1,BossId::Glassbeak},  // glass garden (5,2), 2.24 from the east gate
 {AreaId::PortlandStreet,1,BossId::RailConductor}, // rail platform (5,2), 2.24 from the east gate
 {AreaId::WorcesterCommon,-2,BossId::ChalkComb}, // geometry hall (0,8.48), 0.30 from the south gate: full coverage (RT-13 grid: the south gate is Foster Street to Norwich Street)
 {AreaId::PortlandStreet,-1,BossId::LanternFowl},// lantern house (-5,-2), 2.24 from the west gate: second guard
 {AreaId::KelleySquare,-1,BossId::ChashuEmperor},// pork house (-5,-2), 2.24 from the west gate
 {AreaId::Canal,-1,BossId::TonkotsuTitan},       // broth lab (-5,-2), 2.24 from the west gate
 // RT-13 grid: the Truffle Tyrant no longer guards a gate. The Common
 // has no west gate on the grid (Norwich Street is south of it, by
 // Foster Street), so the truffle house (-5,2) is a venue only.
}};
// The first living guard of a gate, in table order. Returns Count when
// the gate has no guard or every guard is beaten.
inline bool isPortlandMarketReturn(AreaId area,int side) { return area==AreaId::PortlandStreet && side==1; }
inline BossId livingGateGuard(AreaId area,int side,const BossProgress& progress,bool openRecoveryReturn=false) {
 if(openRecoveryReturn && isPortlandMarketReturn(area,side)) return BossId::Count;
 for(const auto& g:kGateGuards) if(g.area==area && g.side==side && !progress.bosses[static_cast<std::size_t>(g.boss)].defeated) return g.boss;
 return BossId::Count;
}
// Wayfinding (Grok 53347e11, re-based onto live head): the gate-side
// helpers gateSideWord, mapHopSide, and areaShortName already live
// above (D1 batch), so only the routing planner and the arrow
// constants are new here. The two surfaces (objective direction and
// map route) share these, so they cannot disagree about a hop.
// Early-game ground arrow: visible from the start through the
// post-first-loss errand and the first seal, then it turns off.
// A single constant: hide once sealCount is at least this many.
inline constexpr int kWayfindingArrowSealLimit=kSealCount; // Keep the 3D ground direction arrow active through all 14 seals for intuitive navigation
// Hide only inside the radius-1 gate trigger: at 1.5 the arrow vanished
// half a unit before the prompt zone, leaving the last stretch to a
// gate unguided when text was hidden.
inline constexpr float kWayfindingArrowHideRange=0.9f;
// Origin-side and arrival-side living guards for one map hop. A
// Technocopia link has no street gate and therefore no guard.
inline BossId hopOriginGuard(AreaId from,AreaId to,const BossProgress& progress,bool openRecoveryReturn=false) {
 const int side=mapHopSide(from,to);
 return side==0?BossId::Count:livingGateGuard(from,side,progress,openRecoveryReturn);
}
inline BossId hopArrivalGuard(AreaId from,AreaId to,const BossProgress& progress,bool openRecoveryReturn=false) {
 const int side=mapHopSide(from,to);
 return side==0?BossId::Count:livingGateGuard(to,-side,progress,openRecoveryReturn);
}
// Guard-aware route toward the current objective. Prefers a walkable
// path that does not pass through a shut origin-side boss gate.
// If the objective is only reachable through a guard, the
// path includes that hop and firstOriginGuard names the requirement.
// firstArrivalGuard names a boss waiting just inside the first hop
// (Market east into the Canal Titan, Kelley north into the Chalk Comb).
// mapRoute itself stays a pure graph BFS; this is the hint planner.
// NOTE (re-base): this reroutes where the recorded D1 decision
// (DECISIONS.md, Boss 2026-11-16) said name-don't-reroute; the
// wayfinding patch (Grok 53347e11) implements the reroute, and this
// batch applies the patch as instructed. D1 OVERTURNED (Boss,
// 2026-11-19 ~07:50 EST, option (a)): the reroute stands; see the
// DECISIONS draft in the wayfinding scratch dir for the full overturn list.
struct ObjectiveRoute {
 std::vector<AreaId> path{};
 float distance{};
 float walkSeconds{};
 float scooterSeconds{};
 bool usesGuardedHop{};
 BossId firstOriginGuard{BossId::Count};
 BossId firstArrivalGuard{BossId::Count};
};
// B10 (Boss ruling 2026-11-21, option (c)): avoidHop is the one
// first-hop area a caller wants a route WITHOUT, so the guidance can
// name a second route when the first hop is guarded. The exclusion
// applies only to the edge out of `from` (the root is popped once:
// prev[from] is set, so it is never re-queued), never to the area
// itself, which the route may still reach by the long way round.
// Default Count means no exclusion: every existing caller reads the
// same route as before.
inline ObjectiveRoute objectiveRoute(AreaId from,AreaId to,const BossProgress& progress,unsigned knownAreas=(1u<<static_cast<unsigned>(AreaId::Count))-1u,AreaId avoidHop=AreaId::Count,bool openRecoveryReturn=false) {
 ObjectiveRoute route;
 // RT-13: Dijkstra by distance, like mapRoute, so the objective route
 // and the map route agree on the shortest walk once north/south
 // edges are longer than west/east ones.
 auto search=[&](bool allowGuarded)->bool {
  route=ObjectiveRoute{};
  if(!mapAreaValid(from) || !mapAreaValid(to)) return false;
  if(from==to) { route.path.push_back(from); return true; }
  std::array<int,kWorldAreas> prev{}; prev.fill(-1);
  std::array<float,kWorldAreas> dist{}; dist.fill(std::numeric_limits<float>::infinity());
  std::array<bool,kWorldAreas> done{}; done.fill(false);
  dist[static_cast<std::size_t>(from)]=0.f; prev[static_cast<std::size_t>(from)]=static_cast<int>(from);
  for(;;) {
   int cur=-1;
   for(int i=0;i<kWorldAreas;i++) if(!done[static_cast<std::size_t>(i)] && std::isfinite(dist[static_cast<std::size_t>(i)]) && (cur<0 || dist[static_cast<std::size_t>(i)]<dist[static_cast<std::size_t>(cur)])) cur=i;
   if(cur<0) break;
   done[static_cast<std::size_t>(cur)]=true;
   if(cur==static_cast<int>(to)) break;
   for(int i=0;i<kWorldAreas;i++) {
    const auto next=static_cast<AreaId>(i);
    if((knownAreas&(1u<<static_cast<unsigned>(i)))==0) continue;
    if(done[static_cast<std::size_t>(i)]) continue;
    float d=0; if(!mapEdge(static_cast<AreaId>(cur),next,d)) continue;
    if(avoidHop!=AreaId::Count && cur==static_cast<int>(from) && next==avoidHop) continue;
    if(hopOriginGuard(static_cast<AreaId>(cur),next,progress,openRecoveryReturn)!=BossId::Count && !allowGuarded) continue;
    const float nd=dist[static_cast<std::size_t>(cur)]+d;
    if(nd<dist[static_cast<std::size_t>(i)]) { dist[static_cast<std::size_t>(i)]=nd; prev[static_cast<std::size_t>(i)]=cur; }
   }
  }
  if(prev[static_cast<std::size_t>(to)]<0) return false;
  route.path.reserve(kWorldAreas);
  for(AreaId cur=to;;cur=static_cast<AreaId>(prev[static_cast<std::size_t>(cur)])) {
   route.path.push_back(cur);
   if(cur==from) break;
  }
  std::reverse(route.path.begin(),route.path.end());
  route.distance=dist[static_cast<std::size_t>(to)];
  route.walkSeconds=route.distance/(kWalkSpeedPerTick*60.f);
  route.scooterSeconds=route.distance/(kScooterSpeedPerTick*60.f);
  return true;
 };
 if(!search(false)) search(true);
 if(route.path.size()>=2) {
  route.firstOriginGuard=hopOriginGuard(route.path[0],route.path[1],progress,openRecoveryReturn);
  route.firstArrivalGuard=hopArrivalGuard(route.path[0],route.path[1],progress,openRecoveryReturn);
  route.usesGuardedHop=false;
  for(std::size_t i=0;i+1<route.path.size();i++)
   if(hopOriginGuard(route.path[i],route.path[i+1],progress,openRecoveryReturn)!=BossId::Count)
    route.usesGuardedHop=true;
 }
 return route;
}
// Locked areas (Boss request 2026-12-11: "let the player know if there
// is an area they have not unlocked yet"). An area is locked when every
// walk there, from where the party stands or from the Market (Collect
// always takes the party home), crosses a gate a living boss still
// guards on the origin side (the gates travel() refuses). The search
// minimises guarded crossings, so the gate it names is the next one
// that opens the way: beat that guard and the area is either open or
// one guard closer. Arrival-side guards (a boss waiting just inside)
// never lock: the party can still cross. Technocopia links carry no
// gate and never lock. With the current kGateGuards every district
// has an unguarded way round, so no row reads locked today; the
// per-gate "Locked gate" lines carry what is shut. Pure function of
// the graph and boss progress.
struct AreaLock {
 bool locked{};
 BossId guard{BossId::Count}; // living guard of the first gate to open
 AreaId gateArea{AreaId::Count}; // district that gate stands in
 int side{}; // gateSide code of that gate in gateArea
};
inline AreaLock areaLock(AreaId from,AreaId target,const BossProgress& progress,bool openRecoveryReturn=false) {
 AreaLock out;
 if(!mapAreaValid(from) || !mapAreaValid(target) || from==target) return out;
 constexpr int kUnreached=1<<20;
 std::array<int,kWorldAreas> cost{}; cost.fill(kUnreached);
 std::array<int,kWorldAreas> prev{}; prev.fill(-1);
 std::array<bool,kWorldAreas> done{};
 cost[static_cast<std::size_t>(from)]=0;
 cost[static_cast<std::size_t>(AreaId::Market)]=0; // Collect: home is always free
 if(target==AreaId::Market) return out;
 // Dijkstra over twelve nodes, edge cost 1 for a guarded crossing and
 // 0 otherwise; O(n^2) on fixed arrays, no allocation.
 for(int round=0;round<kWorldAreas;round++) {
  int cur=-1;
  for(int i=0;i<kWorldAreas;i++)
   if(!done[static_cast<std::size_t>(i)] && cost[static_cast<std::size_t>(i)]<kUnreached && (cur<0 || cost[static_cast<std::size_t>(i)]<cost[static_cast<std::size_t>(cur)])) cur=i;
  if(cur<0) break;
  done[static_cast<std::size_t>(cur)]=true;
  for(int i=0;i<kWorldAreas;i++) {
   float d=0.f;
   if(done[static_cast<std::size_t>(i)] || !mapEdge(static_cast<AreaId>(cur),static_cast<AreaId>(i),d)) continue;
   const int step=hopOriginGuard(static_cast<AreaId>(cur),static_cast<AreaId>(i),progress,openRecoveryReturn)!=BossId::Count?1:0;
   if(cost[static_cast<std::size_t>(cur)]+step<cost[static_cast<std::size_t>(i)]) {
    cost[static_cast<std::size_t>(i)]=cost[static_cast<std::size_t>(cur)]+step;
    prev[static_cast<std::size_t>(i)]=cur;
   }
  }
 }
 const int total=cost[static_cast<std::size_t>(target)];
 if(total==0 || total>=kUnreached) return out;
 out.locked=true;
 // Walk back to the first guarded crossing out of the start.
 int at=static_cast<int>(target);
 while(prev[static_cast<std::size_t>(at)]>=0) {
  const int p=prev[static_cast<std::size_t>(at)];
  const auto guard=hopOriginGuard(static_cast<AreaId>(p),static_cast<AreaId>(at),progress,openRecoveryReturn);
  if(guard!=BossId::Count) {
   out.guard=guard; out.gateArea=static_cast<AreaId>(p);
   out.side=mapHopSide(static_cast<AreaId>(p),static_cast<AreaId>(at));
  }
  at=p;
 }
 return out;
}
// The map row's lock reason. The gate is named only when it stands in
// a visited district (an unvisited one stays unnamed, like every ???
// row); the guard follows the C2 rule (discovered named, otherwise
// generic), exactly as the gate prompt does.
inline std::string areaLockReason(const AreaLock& lock,const BossProgress& progress,unsigned visited) {
 if(!lock.locked) return "";
 const bool gateKnown=mapAreaValid(lock.gateArea) && (visited&(1u<<static_cast<unsigned>(lock.gateArea)))!=0;
 if(!gateKnown || lock.guard==BossId::Count) return "a boss guards the way";
 std::string out="defeat the ";
 if(progress.bosses[static_cast<std::size_t>(lock.guard)].discovered) out+=bossShortNameView(lock.guard);
 else out+="boss";
 out+=" at the "; out+=gateSideWord(lock.side); out+=" gate in "; out+=areaShortNameView(lock.gateArea);
 return out;
}
// A quest marker for the text map (R1 M4 Change 2): the area it
// belongs under plus the pre-composed line content (shape, quest
// title, current objective, from gameplay/quest_markers.h). The map
// only places these lines; it never composes marker content, so the
// resolver stays the single home for quest target display. Markers
// are additive: boss lines render exactly as before, and a null
// marker list renders the map byte-identical to the no-marker form.
struct MapQuestMarker { AreaId area; std::string line; };
// Schematic geometry (map legibility batch, 2026-12-09): the 3D map
// schematic's layout and marker shapes live here, host-tested, so the
// native draw cannot drift from the text map and no marker meaning
// rides on hue alone.
struct MapSchematicPos { float x; float z; };
// RT-13 grid: each district block sits at its kAreaGrid position (2.4
// apart west-to-east, 2.2 north-to-south), so the 3D map shows north and
// south as well as west and east. The Technocopia spur rises north of
// Portland Street, where no district stands.
inline constexpr float kMapSchematicPitchX=2.4f,kMapSchematicPitchZ=2.2f;
inline MapSchematicPos mapSchematicPos(AreaId id) {
 if(!mapAreaValid(id)) return {0.f,0.f};
 const auto& g=kAreaGrid[static_cast<std::size_t>(id)];
 const float x=(static_cast<float>(g.x)-2.5f)*kMapSchematicPitchX;
 if(id==AreaId::TechnocopiaLobby) return {x,-2.9f};
 if(id==AreaId::TechnocopiaResearch) return {x,-4.4f};
 return {x,-0.9f+static_cast<float>(g.z)*kMapSchematicPitchZ};
}
// A marker box relative to its district block centre (dx/dz offsets,
// absolute y, half-extents, matching the native box() convention).
struct MapMarkerBox { float dx; float y; float dz; float halfX; float halfY; float halfZ; };
// District block: unvisited is short, visited taller, current
// tallest, so state reads by height with colour redundant.
inline MapMarkerBox mapAreaBlock(bool visited,bool current) {
 if(current) return {0.f,0.5f,0.f,0.68f,0.45f,0.72f};
 if(visited) return {0.f,0.25f,0.f,0.68f,0.45f,0.72f};
 return {0.f,0.22f,0.f,0.68f,0.22f,0.72f};
}
// The player is a cube floating clear above the current block; the
// destination is a flat frame wider than the block, a rim around its
// base. The two never intersect, even at the current district.
inline MapMarkerBox mapPlayerMarker() { return {0.f,1.25f,0.f,0.28f,0.28f,0.28f}; }
inline MapMarkerBox mapDestinationMarker() { return {0.f,0.06f,0.f,0.86f,0.06f,0.90f}; }
// Boss markers along the block's front edge, one slot per discovered
// boss in the district (slot/count over discovered bosses only, so
// an undiscovered boss leaves no gap that would leak its existence).
// A challenge is a tall spike, a beaten boss a flat slab: shape and
// height carry it, never red versus green alone. At most four
// bosses share a district (Worcester Common), and four slots fit.
inline MapMarkerBox mapBossMarker(int slot,int count,bool defeated,bool current) {
 const float top=current?0.95f:0.70f;
 const int slots=std::clamp(count,1,4); // at most four bosses share a district; corrupt counts stay on the block
 const int at=std::clamp(slot,0,slots-1);
 const float dx=(static_cast<float>(at)-static_cast<float>(slots-1)/2.f)*0.34f;
 if(defeated) return {dx,top+0.08f,0.52f,0.15f,0.08f,0.15f};
 return {dx,top+0.34f,0.52f,0.13f,0.34f,0.13f};
}
// How many boss markers the schematic draws on one district block:
// discovered bosses in a visited district only. A discovered record
// in an unvisited district (inconsistent save) draws nothing, the
// text map's rule, so the schematic never leaks a boss count onto a
// ??? block.
inline int mapSchematicBossCount(AreaId id,const BossProgress& progress,unsigned visited) {
 if(!mapAreaValid(id) || (visited&(1u<<static_cast<unsigned>(id)))==0) return 0;
 int n=0;
 for(int b=0;b<kBossCount;b++) if(bossMapArea(static_cast<BossId>(b))==id && progress.bosses[static_cast<std::size_t>(b)].discovered) n++;
 return n;
}
// A discovered historical site is a post at the block's back-left
// corner, clear of the boss row on the front edge.
inline MapMarkerBox mapHistoricalMarker(bool current) {
 const float top=current?0.95f:0.70f;
 return {-0.48f,top+0.30f,-0.48f,0.10f,0.30f,0.10f};
}
// Cross-street links for the schematic: the north/south joins,
// each once, drawn only when both ends are visited, the text map's
// rule, so the schematic never reveals a shortcut to an unvisited
// district. The native draw renders them dotted, distinct from the
// solid chain rail by pattern.
struct MapCrossLink { AreaId a; AreaId b; };
inline std::vector<MapCrossLink> mapCrossStreetLinks(unsigned visited) {
 std::vector<MapCrossLink> links;
 for(int i=0;i<kWorldAreas;i++) {
  const auto id=static_cast<AreaId>(i);
  const auto south=kAreas[static_cast<std::size_t>(i)].south;
  if(south==AreaId::Count) continue;
  if((visited&(1u<<static_cast<unsigned>(id)))==0) continue;
  if((visited&(1u<<static_cast<unsigned>(south)))==0) continue;
  links.push_back({id,south});
 }
 return links;
}
// RT-13 grid: the west/east streets, each once (from the west end),
// drawn only when both ends are visited, like the cross-streets. They
// replace the old always-on chain rail, so the schematic never shows a
// street to an unvisited district. Solid, unlike the dotted
// north/south links: pattern, not colour, tells them apart.
inline std::vector<MapCrossLink> mapWestEastLinks(unsigned visited) {
 std::vector<MapCrossLink> links;
 for(int i=0;i<kWorldAreas;i++) {
  const auto id=static_cast<AreaId>(i);
  const auto east=kAreas[static_cast<std::size_t>(i)].east;
  if(east==AreaId::Count) continue;
  if((visited&(1u<<static_cast<unsigned>(id)))==0) continue;
  if((visited&(1u<<static_cast<unsigned>(east)))==0) continue;
  links.push_back({id,east});
 }
 return links;
}
// The text map (M12): the areas row by row (RT-13 grid order), the player's current area,
// the boss markers per area (a boss shows as its name once discovered,
// as "???" before, and as "beaten" once defeated), and the route to the
// destination when one is set. Susano never appears unless discovered.
// The historical section (Historical Worcester M15) lists discovered
// historical sites per visited district when a HistoricalMap is passed;
// callers without one get the map without it. Quest markers, when
// passed, render under their areas after the boss lines; markers for
// unvisited areas never print, because the area loop skips unvisited
// areas before reaching them.
inline std::string mapText(const DistrictWorld& world,const BossProgress& progress,AreaId destination=AreaId::Count,const HistoricalMap* hist=nullptr,const std::vector<MapQuestMarker>* questMarkers=nullptr,int kaedamaTier=0,const char* kaedamaTitle=nullptr,bool susanoGateAvailable=false,bool openRecoveryReturn=false) {
 // Guidance depth 5: a corrupt destination is no destination; the
 // route section indexed the area table and shifted the visited
 // mask with it.
 if(static_cast<int>(destination)<0 || static_cast<int>(destination)>=kWorldAreas) destination=AreaId::Count;
 std::string out; out.reserve(1024); out="WORLD MAP (no fast travel; walk or scooter)\n";
 // A Kaedama cycle names itself in the header: seals and boss lines
 // reset with the cycle while discovery carries over, so without the
 // cycle line the map reads as a fresh campaign that somehow knows
 // every boss. The caller passes the tier and its heat title (the
 // single home is kaedama_cycle.h; this header stays light).
 if(kaedamaTier>0 && kaedamaTitle!=nullptr) out+="Kaedama cycle: "+std::string(kaedamaTitle)+" (Heat tier "+std::to_string(kaedamaTier)+").\n";
 // F2: the seal count rides the map header, so the remaining set is
 // visible without opening the pause menu. The purpose sentence runs
 // only while seals remain: once all fourteen are collected the
 // rematch is already open and the instruction would be stale. No
 // boss names here (C2): discovered boss lines below already list
 // names per area.
 out+="Seals: "+std::to_string(sealCount(progress))+"/"+std::to_string(kSealCount);
 if(!allSealsCollected(progress)) out+=". Defeat the seal holders to open the final Golden Chicken rematch";
 out+=".\n";
 // Exploration count (Boss 2026-12-11, unlocked areas): how many of
 // the map rows the party has reached, so ??? rows read as places
 // still to find rather than blanks.
 {
  int explored=0;
  for(const auto id:kMapOrder) if((world.visited&(1u<<static_cast<unsigned>(id)))!=0) ++explored;
  out+="Explored: "+std::to_string(explored)+"/"+std::to_string(static_cast<int>(kMapOrder.size()))+" areas";
  if(explored<static_cast<int>(kMapOrder.size())) out+="; ??? rows are still to find";
  out+=".\n";
 }
 // Map depth 2: the legend and controls ride the map itself, so no
 // marker needs colour or prior knowledge to read. Boss kinds are
 // named in the boss lines below; the legend states what they mean
 // for planning (seal progress vs optional vs the final rematch).
 out+="Legend: > you are here. (destination) mark. [ACTIVE] pick. [door] restaurant entrance.\n";
 out+="Bosses: (seal) counts to 14; (optional) no seal; (rematch) final.\n";
 out+="Schematic: cube you; frame destination; spike challenge; slab beaten; post site.\n";
 // Only the map owner's pad cycles or closes (single-interaction-owner
 // rule); the legend names the owner so a party member's ignored
 // presses do not read as a broken map.
 out+="Owner D-pad left/right: pick visited destination. Owner Map/Dodge: close.\n";
 // The grid rows north to south, each west to east, then the Technocopia interiors:
 // kMapOrder, shared with the schematic so the surfaces cannot drift.
 for(const auto id:kMapOrder) {
  const auto& def=kAreas[static_cast<std::size_t>(id)];
  const bool visited=(world.visited&(1u<<static_cast<unsigned>(id)))!=0;
  const bool current=world.area==id;
  out+=current?"> ":"  ";
  if(visited) out+=def.name;
  else {
   // Locked rows say so and name what opens them (areaLock): an
   // unvisited row the party can already walk to stays "unvisited".
   const auto lock=areaLock(world.area,id,progress,openRecoveryReturn);
   if(lock.locked) { out+="??? (locked: "; out+=areaLockReason(lock,progress,world.visited); out+=")"; }
   else out+="??? (unvisited)";
  }
  // The plotted destination is marked in the list itself, not only in
  // the route line below. An unvisited destination is never marked:
  // the mark would leak which ??? row it is.
  if(visited && destination==id) out+=current?" (destination: you are here)":" (destination)";
  // Locked gates (Boss 2026-12-11: "let the player know if there is an
  // area they have not unlocked yet"): a visited district names the
  // gates a living guard still holds shut, on its own row, so the map
  // shows what is not open yet without adding lines (the map keeps its
  // line budget). The guard's own line below names the gate it holds
  // once that boss is discovered (C2: an undiscovered guard stays
  // unnamed; the gate prompt explains it on approach). Same derivation
  // as the gate prompt and travel block: livingGateGuard.
  if(visited) {
   int sides[4]={}; int n=0;
   for(const int side:{-1,1,-2,2}) {
    const auto dest=side==-1?def.west:side==1?def.east:side==-2?def.south:def.north;
    if(dest!=AreaId::Count && livingGateGuard(id,side,progress,openRecoveryReturn)!=BossId::Count) sides[n++]=side;
   }
   if(n>0) {
    out+=" (locked: ";
    for(int k=0;k<n;k++) { if(k>0) out+=k+1==n?" and ":", "; out+=gateSideWord(sides[k]); }
    out+=n==1?" gate)":" gates)";
   }
  }
  out+="\n";
  if(!visited) continue;
  for(int b=0;b<kBossCount;b++) {
   const auto bid=static_cast<BossId>(b);
   if(bossMapArea(bid)!=id) continue;
   const auto& rec=progress.bosses[static_cast<std::size_t>(b)];
   if(!rec.discovered) continue; // an undiscovered boss is hidden entirely; the map never leaks that one is there
   const auto& bdef=bossDef(bid);
   // Kind plus state, from the registry tier: a seal holder, an
   // optional pig, and the Golden rematch plan differently, so the
   // line says which it is instead of a bare challenge/beaten.
   const char* kind=bdef->seal[0]!=0?"seal":(bid==BossId::GoldenChicken?"rematch":"optional");
   // The rematch opens only at fourteen seals; before that the line
   // states the lock instead of "challenge", which read as available
   // from the opening loss onward.
   const bool rematchLocked=bid==BossId::GoldenChicken && !rec.defeated && !allSealsCollected(progress);
   out+="    "; out+=bdef->displayName; out+=" ("; out+=kind; out+=rec.defeated?" beaten)":rematchLocked?"; opens at 14 seals)":" challenge)";
   // Locked gates (Boss 2026-12-11): a living guard names the gate it
   // holds shut, so the row's "locked" suffix reads with its key. After
   // the bracket, so the kind/state bracket reads exactly as before.
   if(!rec.defeated) for(const auto& g:kGateGuards) if(g.boss==bid && !(openRecoveryReturn && isPortlandMarketReturn(g.area,g.side))) { out+=" - "; out+=gateSideWord(g.side); out+=" gate"; }
   // Living Worcester Phase C: the venue's [door] marker rides the
   // discovered boss line (environmental position; the venue name
   // itself rides the prompt and guide),
   // so every venue is marked at its real place without growing
   // the map by a line per venue (text-dominance budget).
   if(const auto* v=venueForBoss(bid)) { out+=" [door] "; out+=v->mapWhere; out+="."; }
   out+="\n";
  }
  if(questMarkers!=nullptr) for(const auto& m:*questMarkers) if(m.area==id) { out+="    "; out+=m.line; out+="\n"; }
  // Living Worcester venue registry (Phase C): [door] lines for
  // the venues no boss line carries: non-boss restaurants, the
  // always-known home counter while the Golden Chicken is
  // undiscovered, and undiscovered boss venues in the district
  // the party stands in (generic, C2: the entrance is visible
  // here, the name is not). Discovered boss venues carry their
  // [door] marker on the boss line above. Shape plus text, never
  // colour alone; the hidden counter never prints here.
  for(const auto& v:kVenueRegistry) if(v.area==id) {
   const bool bossKnown=v.boss!=BossId::Count &&
    (progress.bosses[static_cast<std::size_t>(v.boss)].discovered ||
     progress.bosses[static_cast<std::size_t>(v.boss)].defeated);
   if(bossKnown) continue; // [door] marker rides the boss line
   if(v.boss!=BossId::Count && !v.nameAlwaysKnown && id!=world.area) continue;
   out+="    [door] ";
   if(v.nameAlwaysKnown || v.boss==BossId::Count) { out+=v.name; out+=" - "; out+=v.descriptor; }
   else out+="A ramen shop";
   out+=", "; out+=v.mapWhere; out+=".\n";
  }
  if(id==AreaId::NorwichStreet) out+="    Filming location: Dead City (2024).\n";
  // List each cross-street from both visited ends so either district names its exit.
  if(def.south!=AreaId::Count && (world.visited&(1u<<static_cast<unsigned>(def.south)))) { out+="    Cross-street: south on "; out+=def.southStreet; out+=" to "; out+=kAreas[static_cast<std::size_t>(def.south)].name; out+=".\n"; }
  if(def.north!=AreaId::Count && (world.visited&(1u<<static_cast<unsigned>(def.north)))) { out+="    Cross-street: north on "; out+=def.northStreet; out+=" to "; out+=kAreas[static_cast<std::size_t>(def.north)].name; out+=".\n"; }
 }
 // The Susano line states its state like every boss line: discovered,
 // gate open while the current campaign permits entry, beaten after the fall
 // (a Kaedama cycle resets defeated, so the line follows the cycle).
 // Column zero: the hidden arena is in no district, and the indented
 // form read as a sub-line of the last district row above it.
 if(progress.susanoDiscovered) { out+="The Susano Chicken (hidden arena; "; out+=progress.susanoDefeated?"beaten":susanoGateAvailable?"gate open":"discovered"; out+=")\n"; }
 if(hist!=nullptr) out+=historicalMapText(*hist,world);
 // A destination at the current district is stated, not silent:
 // cycling the destination onto the district the party stands in
 // (or the objective default resolving here) otherwise changed
 // nothing in the text. The current district is visited by
 // definition, so naming it leaks nothing.
 if(mapAreaValid(destination) && destination==world.area)
  { out+="Destination: "; out+=areaShortNameView(destination); out+=" (you are here).\n"; }
 if(mapAreaValid(destination) && mapAreaValid(world.area) && destination!=world.area) {
  const auto route=objectiveRoute(world.area,destination,progress,world.visited,AreaId::Count,openRecoveryReturn);
  if(!route.path.empty()) {
   out+="Route to "; out+=areaShortNameView(destination); out+=": ";
   for(std::size_t i=0;i<route.path.size();i++) { if(i>0) out+=" -> "; out+=areaShortNameView(route.path[i]); }
   out+=std::string(" | walk ") + std::to_string(static_cast<int>(std::round(route.walkSeconds))) + "s | scooter " + std::to_string(static_cast<int>(std::round(route.scooterSeconds))) + "s\n";
   // Explain when allowing unvisited streets changes the first hop.
   const auto guideRoute=objectiveRoute(world.area,destination,progress,(1u<<kWorldAreas)-1u,AreaId::Count,openRecoveryReturn);
   if(route.path.size()>=2 && guideRoute.path.size()>=2 && route.path[1]!=guideRoute.path[1]) {
    const int side=mapHopSide(world.area,guideRoute.path[1]);
    if(side!=0) out+="The route above uses visited districts. A route allowing unvisited districts starts at the "+std::string(gateSideWord(side))+" gate.\n";
   }
   // Wayfinding (re-base): the route itself is now guard-aware
   // (objectiveRoute prefers an unguarded path; mapRoute stays the
   // pure graph BFS for the first-hop
   // derivation and the unvisited-destination line), and every
   // guarded hop on it is annotated on its own line, so the map no
   // longer directs the player into a shut gate with no warning.
   // C2 spoiler gating, mirroring the gate prompt: a discovered guard
   // is named, an undiscovered one stays the generic form, and no
   // annotation ever reveals a second guard (D2 stays held). One line
   // per guarded hop keeps every line inside the map line cap.
   for(std::size_t i=0;i+1<route.path.size();i++) {
    const auto guard=hopOriginGuard(route.path[i],route.path[i+1],progress,openRecoveryReturn);
    if(guard==BossId::Count) continue;
    const int side=mapHopSide(route.path[i],route.path[i+1]);
    out+="Guarded gate: ";
    // Pigs depth 2: a pig guard reads optional on the map too,
    // discovered or not (the clause names no boss, C2-safe).
    const char* pigClause=bossIsOptionalPig(guard)?kOptionalPigClause:"";
    if(progress.bosses[static_cast<std::size_t>(guard)].discovered) { out+="defeat the "; out+=bossShortNameView(guard); out+=" first; it guards the "; out+=gateSideWord(side); out+=" gate in "; out+=areaShortNameView(route.path[i]); out+="."; out+=pigClause; out+="\n"; }
    else { out+="defeat the boss guarding the "; out+=gateSideWord(side); out+=" gate in "; out+=areaShortNameView(route.path[i]); out+=" first."; out+=pigClause; out+="\n"; }
   }
   // Arrival warning (finishability batch, Boss 2026-12-09): the old
   // pocket warning keyed on an area whose every exit was guarded,
   // which never occurs on the twelve-area map, so it never fired.
   // It now keys on the arrival guard: a living boss holding the far
   // side of the first gate, waiting just inside the next district.
   if(route.firstArrivalGuard!=BossId::Count)
    out+="A boss waits just inside the next district."+std::string(bossIsOptionalPig(route.firstArrivalGuard)?kOptionalPigClause:"")+" Press Square to return to the Market if you need to leave.\n";
  }
  // A19: an empty route is explained, not silent. An unvisited
  // destination is never named (the map shows "???" for it); a visited
  // one is named, since the map already shows its name, but "No route"
  // would be false when the full graph reaches it through unvisited
  // streets: the visited-only planner found nothing, the walk still
  // exists. Both cases give the first hop from the full graph (the
  // plain first-hop derivation), naming no unvisited area.
  // Interiors have no street gate: the first hop there is the
  // elevator or the exit, from the full route's second node.
  else {
   std::string hop=firstHopGateText(world.area,destination);
   if(hop.empty() && world.inTechnocopia()) {
    const auto full=mapRoute(world.area,destination);
    if(full.path.size()>=2) {
     if(full.path[1]==AreaId::TechnocopiaLobby) hop="Take the elevator to the lobby";
     else if(full.path[1]==AreaId::TechnocopiaResearch) hop="Take the elevator to floor 6";
     else if(full.path[1]==AreaId::PortlandStreet) hop="Exit to Portland Street";
    }
   }
   if((world.visited&(1u<<static_cast<unsigned>(destination)))==0) out+="No route yet: that district is unvisited.";
   else { out+="No visited-street route to "; out+=areaShortNameView(destination); out+=" yet; the way runs through unvisited districts."; }
   if(!hop.empty()) {
    if(hop[0]>='A' && hop[0]<='Z') hop[0]=static_cast<char>(hop[0]-'A'+'a');
    out+=" From here, "+hop+".";
   }
   out+="\n";
  }
 }
 return out;
}
} // namespace ramen
