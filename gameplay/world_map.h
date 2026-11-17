// World map (Cinematic Combat and Visual Overhaul, M12-M14, Sections
// 30-32). The map is derived from the existing world, boss, and quest
// state; it is never a separate data source. Susano is hidden until
// legitimately discovered. There is no fast travel: the map is a view,
// and the route planner reports walking vs scooter times for the walk
// the player still has to make.
#pragma once
#include <array>
#include <cmath>
#include <queue>
#include <string>
#include <vector>
#include "boss_progress.h"
#include "boss_registry.h"
#include "historical_map.h"
#include "world.h"
namespace ramen {
// The map's single-interaction-owner rule (co-op): one player opens the
// map and owns it; only the owner's Map press (or Dodge) closes it.
// Other players' Map presses are ignored while it is open.
struct MapState { bool open{}; int owner{-1}; AreaId destination{AreaId::Count}; };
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
// A19: forced close (the owner disconnected, or a fight started). The
// destination survives, like closeMap, so reopening resumes it.
inline void forceCloseMap(MapState& m) { m.open=false; m.owner=-1; }
// The map graph: the outdoor chain plus the cross-streets (Historical
// Worcester M8: Main Street between Kelley Square and the Common, Green
// Street and Franklin Street between Southbridge Street and Portland
// Street) plus the Technocopia links (the lobby and research floor have
// no west/east gates; they are reached from Portland Street). Edge
// distances are in world units: 13 for a gate-to-gate outdoor edge
// (-6.5 to +6.5), 2 for the lobby/elevator. A cross-street edge is also
// 13: it is one street-length walk between districts, the same
// abstraction as a gate-to-gate edge.
inline constexpr float kMapEdgeOutdoor=13.f, kMapEdgeInterior=2.f;
inline bool mapEdge(AreaId a,AreaId b,float& distance) {
 if(a==b) return false;
 const auto& def=kAreas[static_cast<std::size_t>(a)];
 if(def.west==b || def.east==b) { distance=kMapEdgeOutdoor; return true; }
 if(def.south==b || def.north==b) { distance=kMapEdgeOutdoor; return true; }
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
 if(from==AreaId::Count || to==AreaId::Count) return 0;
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
inline std::string areaShortName(AreaId area) {
 if(area==AreaId::Count) return "";
 const std::string name=kAreas[static_cast<std::size_t>(area)].name;
 const auto cut=name.find(" - ");
 return cut==std::string::npos?name:name.substr(0,cut);
}
// Route planning (M14): BFS over the map graph. Walking is 0.04
// units/tick (2.4/s), a scooter is 0.08 (4.8/s, exactly 2x). The times
// are the walk the player still has to make; the map never teleports.
struct MapRoute { std::vector<AreaId> path{}; float distance{}; float walkSeconds{}; float scooterSeconds{}; };
inline MapRoute mapRoute(AreaId from,AreaId to,unsigned knownAreas=(1u<<static_cast<unsigned>(AreaId::Count))-1u) {
 MapRoute route;
 if(from==AreaId::Count || to==AreaId::Count) return route;
 if(from==to) { route.path.push_back(from); return route; }
 std::array<int,10> prev{}; prev.fill(-1);
 std::array<float,10> dist{}; dist.fill(0);
 std::queue<AreaId> q; q.push(from); prev[static_cast<std::size_t>(from)]=static_cast<int>(from);
 while(!q.empty()) {
  const auto cur=q.front(); q.pop();
  for(int i=0;i<10;i++) {
   const auto next=static_cast<AreaId>(i);
   if((knownAreas&(1u<<static_cast<unsigned>(i)))==0) continue;
   if(prev[static_cast<std::size_t>(next)]>=0) continue;
   float d=0; if(!mapEdge(cur,next,d)) continue;
   prev[static_cast<std::size_t>(next)]=static_cast<int>(cur);
   dist[static_cast<std::size_t>(next)]=dist[static_cast<std::size_t>(cur)]+d;
   q.push(next);
  }
 }
 if(prev[static_cast<std::size_t>(to)]<0) return route; // unreachable
 for(AreaId cur=to;;cur=static_cast<AreaId>(prev[static_cast<std::size_t>(cur)])) {
  route.path.insert(route.path.begin(),cur);
  if(cur==from) break;
 }
 route.distance=dist[static_cast<std::size_t>(to)];
 route.walkSeconds=route.distance/2.4f;
 route.scooterSeconds=route.distance/4.8f;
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
 if(target==AreaId::Count || target==from) return "";
 const auto route=mapRoute(from,target);
 if(route.path.size()<2) return "";
 const auto next=route.path[1];
 const auto& def=kAreas[static_cast<std::size_t>(from)];
 if(next==def.east) return "Take the east gate";
 if(next==def.west) return "Take the west gate";
 if(next==def.south) return std::string("Take the south gate via ")+(def.southStreet?def.southStreet:"");
 if(next==def.north) return std::string("Take the north gate via ")+(def.northStreet?def.northStreet:"");
 return "";
}
// Guidance venue + short area names (UX workstream 2, F2/F15): the
// shared display table for the NextSeal objective line. Venues are the
// worldText landmark labels (lowercase, no article): every venue here
// is the label the guide body already shows for the discovered boss,
// so the objective and the guide name the same place. Returns nullptr
// for bosses with no venue (Golden, pigs, Susano, Count): the NextSeal
// line only ever names regional chickens, and callers fall back to the
// district form when no venue exists. C2-safe: a venue names a place,
// never a boss.
inline const char* bossVenue(BossId id) {
 switch(id) {
  case BossId::KettleWarden: return "pressure house";
  case BossId::CensusHen: return "ledger office";
  case BossId::Glassbeak: return "glass garden";
  case BossId::RailConductor: return "Union Station platform";
  case BossId::BrineMatriarch: return "lake shallows";
  case BossId::ChalkComb: return "geometry hall";
  case BossId::LatticeBantam: return "machine shop";
  case BossId::BlizzardBroody: return "Elm Park snowfield";
  case BossId::OrchardHen: return "orchard";
  case BossId::ChimneyRooster: return "chimneyworks";
  case BossId::Bellringer: return "bell tower";
  case BossId::ArchivistChick: return "library stacks";
  case BossId::BrothBroker: return "trading floor";
  case BossId::LanternFowl: return "lantern house";
  default: return nullptr;
 }
}
// Short area names for the NextSeal objective line: kAreas names carry
// subtitles ("Portland Street - Union Station link, Technocopia") that
// do not fit a one-line objective. These are the bare names the
// objective lines already used as literals. Named guidanceAreaName,
// not areaShortName: the D1 areaShortName derives from kAreas and
// disagrees here (Canal is "Canal Ramen District" there, "Canal
// District" here, matching the district strings this compares
// against), so the two derivations stay separate on purpose.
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
  default: return "in Worcester";
 }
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
  case BossId::BlizzardBroody: return AreaId::WorcesterCommon;
  case BossId::OrchardHen: return AreaId::QuinsigamondLake;
  case BossId::ChimneyRooster: return AreaId::SouthbridgeStreet;
  case BossId::Bellringer: return AreaId::WorcesterCommon;
  case BossId::ArchivistChick: return AreaId::KelleySquare;
  case BossId::BrothBroker: return AreaId::Market;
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
// 2.50, closest out 3.10), so the strict test comparison agrees),
// verified against bossSpotPosition and kAreas; the
// world tests recompute every overlap from those same constants and
// assert this table matches exactly, so the table cannot drift from the
// triggers. The two near-misses are deliberately absent: the Archivist
// Chick sits 3.10 from Kelley Square's north gate and the Broth Broker
// 3.35 from the Market's east gate, so neither disc touches its gate.
// The Golden Chicken rematch is deliberately absent too, although its
// trigger sits 2.50 from the Market's west gate: the rematch opens only
// after all fourteen seals, so guarding would seal the direct
// Market-to-Portland link for the whole campaign behind a boss the party
// cannot challenge yet, and the prompt would name a victory the opening
// fight already earned (recordOpeningVictory records victoryCount, never
// defeated). When the rematch is available its branch routes before
// travel in the lens, which already covers the overlap. The Convergence
// circle is not a boss and guards nothing. Defeat state is party-wide
// (RTBOSS 1); no new save record exists for guards.
struct GateGuard { AreaId area; int side; BossId boss; };
inline constexpr std::array<GateGuard,9> kGateGuards{{
 {AreaId::Canal,1,BossId::KettleWarden},         // pressure house (5,-2), 2.50 from the east gate
 {AreaId::PortlandStreet,-1,BossId::CensusHen},  // ledger office (-5,2), 2.50 from the west gate
 {AreaId::WorcesterCommon,1,BossId::Glassbeak},  // glass garden (5,2), 2.50 from the east gate
 {AreaId::PortlandStreet,1,BossId::RailConductor}, // rail platform (5,2), 2.50 from the east gate
 {AreaId::WorcesterCommon,-2,BossId::ChalkComb}, // geometry hall (0,3), 0.80 from the south gate: full coverage
 {AreaId::PortlandStreet,-1,BossId::LanternFowl},// lantern house (-5,-2), 2.50 from the west gate: second guard
 {AreaId::KelleySquare,-1,BossId::ChashuEmperor},// pork house (-5,-2), 2.50 from the west gate
 {AreaId::Canal,-1,BossId::TonkotsuTitan},       // broth lab (-5,-2), 2.50 from the west gate
 {AreaId::WorcesterCommon,-1,BossId::TruffleTyrant}, // truffle house (-5,2), 2.50 from the west gate
}};
// The first living guard of a gate, in table order. Returns Count when
// the gate has no guard or every guard is beaten.
inline BossId livingGateGuard(AreaId area,int side,const BossProgress& progress) {
 for(const auto& g:kGateGuards) if(g.area==area && g.side==side && !progress.bosses[static_cast<std::size_t>(g.boss)].defeated) return g.boss;
 return BossId::Count;
}
// A quest marker for the text map (R1 M4 Change 2): the area it
// belongs under plus the pre-composed line content (shape, quest
// title, current objective, from gameplay/quest_markers.h). The map
// only places these lines; it never composes marker content, so the
// resolver stays the single home for quest target display. Markers
// are additive: boss lines render exactly as before, and a null
// marker list renders the map byte-identical to the no-marker form.
struct MapQuestMarker { AreaId area; std::string line; };
// The text map (M12): the areas west-to-east, the player's current area,
// the boss markers per area (a boss shows as its name once discovered,
// as "???" before, and as "beaten" once defeated), and the route to the
// destination when one is set. Susano never appears unless discovered.
// The historical section (Historical Worcester M15) lists discovered
// historical sites per visited district when a HistoricalMap is passed;
// callers without one get the map without it. Quest markers, when
// passed, render under their areas after the boss lines; markers for
// unvisited areas never print, because the area loop skips unvisited
// areas before reaching them.
inline std::string mapText(const DistrictWorld& world,const BossProgress& progress,AreaId destination=AreaId::Count,const HistoricalMap* hist=nullptr,const std::vector<MapQuestMarker>* questMarkers=nullptr) {
 std::string out="WORLD MAP (no fast travel; walk or scooter)\n";
 // F2: the seal count rides the map header, so the remaining set is
 // visible without opening the pause menu. The purpose sentence runs
 // only while seals remain: once all fourteen are collected the
 // rematch is already open and the instruction would be stale. No
 // boss names here (C2): discovered boss lines below already list
 // names per area.
 out+="Seals: "+std::to_string(sealCount(progress))+"/"+std::to_string(kSealCount);
 if(!allSealsCollected(progress)) out+=". Defeat the seal holders to open the final Golden Chicken rematch";
 out+=".\n";
 // The outdoor chain west to east, then the Technocopia interiors.
 static constexpr AreaId order[10]={AreaId::NorwichStreet,AreaId::WorcesterCommon,AreaId::PortlandStreet,AreaId::Market,AreaId::Canal,AreaId::KelleySquare,AreaId::SouthbridgeStreet,AreaId::QuinsigamondLake,AreaId::TechnocopiaLobby,AreaId::TechnocopiaResearch};
 for(const auto id:order) {
  const auto& def=kAreas[static_cast<std::size_t>(id)];
  const bool visited=(world.visited&(1u<<static_cast<unsigned>(id)))!=0;
  const bool current=world.area==id;
  out+=std::string(current?"> ":"  ") + (visited?def.name:"??? (unvisited)") + "\n";
  if(!visited) continue;
  for(int b=0;b<kBossCount;b++) {
   const auto bid=static_cast<BossId>(b);
   if(bossMapArea(bid)!=id) continue;
   const auto& rec=progress.bosses[static_cast<std::size_t>(b)];
   if(!rec.discovered) continue; // an undiscovered boss is hidden entirely; the map never leaks that one is there
   const auto& bdef=bossDef(bid);
   out+=std::string("    ") + bdef->displayName + (rec.defeated?" (beaten)":" (challenge)") + "\n";
  }
  if(questMarkers!=nullptr) for(const auto& m:*questMarkers) if(m.area==id) out+=std::string("    ")+m.line+"\n";
  if(id==AreaId::NorwichStreet) out+="    Filming location: Dead City (2024).\n";
  if(def.south!=AreaId::Count && (world.visited&(1u<<static_cast<unsigned>(def.south)))) out+=std::string("    Cross-street: ")+def.southStreet+" to "+kAreas[static_cast<std::size_t>(def.south)].name+".\n";
  if(def.north!=AreaId::Count && (world.visited&(1u<<static_cast<unsigned>(def.north)))) out+=std::string("    Cross-street: ")+def.northStreet+" to "+kAreas[static_cast<std::size_t>(def.north)].name+".\n";
 }
 if(progress.susanoDiscovered) out+="    The Susano Chicken (hidden arena; discovered)\n";
 if(hist!=nullptr) out+=historicalMapText(*hist,world);
 if(destination!=AreaId::Count && destination!=world.area) {
  const auto route=mapRoute(world.area,destination,world.visited);
  if(!route.path.empty()) {
   out+="Route to " + std::string(kAreas[static_cast<std::size_t>(destination)].name) + ": ";
   for(std::size_t i=0;i<route.path.size();i++) { if(i>0) out+=" -> "; out+=kAreas[static_cast<std::size_t>(route.path[i])].name; }
   out+=std::string(" | walk ") + std::to_string(static_cast<int>(std::round(route.walkSeconds))) + "s | scooter " + std::to_string(static_cast<int>(std::round(route.scooterSeconds))) + "s\n";
   // D1 (area-access audit): the route itself stays the direct BFS
   // path (mapRoute is a pure graph derivation and never strands the
   // player: every guard is beatable from its own gate's area), but
   // every guarded hop on it is annotated on its own line, so the map
   // no longer directs the player into a shut gate with no warning.
   // C2 spoiler gating, mirroring the gate prompt: a discovered guard
   // is named, an undiscovered one stays the generic form, and no
   // annotation ever reveals a second guard (D2 stays held). One line
   // per guarded hop keeps every line inside the map line cap.
   for(std::size_t i=0;i+1<route.path.size();i++) {
    const int side=mapHopSide(route.path[i],route.path[i+1]);
    if(side==0) continue;
    const auto guard=livingGateGuard(route.path[i],side,progress);
    if(guard==BossId::Count) continue;
    out+="Guarded gate: ";
    if(progress.bosses[static_cast<std::size_t>(guard)].discovered) out+="defeat the "+bossShortName(guard)+" first; it guards the "+std::string(gateSideWord(side))+" gate in "+areaShortName(route.path[i])+".\n";
    else out+="defeat the boss guarding the "+std::string(gateSideWord(side))+" gate in "+areaShortName(route.path[i])+" first.\n";
   }
  }
  // A19: an empty route is explained, not silent. An unvisited
  // destination is never named (the map shows "???" for it); a visited
  // but unreachable one is named, since the map already shows its name.
  // F8: for an unvisited destination the map now gives the first hop
  // from the full graph (the plain first-hop derivation), naming no
  // unvisited area.
  // Interiors have no street gate: the first hop there is the
  // elevator or the exit, from the full route's second node.
  else if((world.visited&(1u<<static_cast<unsigned>(destination)))==0) {
   std::string hop=firstHopGateText(world.area,destination);
   if(hop.empty() && world.inTechnocopia()) {
    const auto full=mapRoute(world.area,destination);
    if(full.path.size()>=2) {
     if(full.path[1]==AreaId::TechnocopiaLobby) hop="Take the elevator to the lobby";
     else if(full.path[1]==AreaId::TechnocopiaResearch) hop="Take the elevator to floor 6";
     else if(full.path[1]==AreaId::PortlandStreet) hop="Exit to Portland Street";
    }
   }
   out+="No route yet: that district is unvisited.";
   if(!hop.empty()) {
    if(hop[0]>='A' && hop[0]<='Z') hop[0]=static_cast<char>(hop[0]-'A'+'a');
    out+=" From here, "+hop+".";
   }
   out+="\n";
  }
  else out+="No route to "+std::string(kAreas[static_cast<std::size_t>(destination)].name)+".\n";
 }
 return out;
}
} // namespace ramen
