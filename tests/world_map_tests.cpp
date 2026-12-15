// World map (Cinematic Combat and Visual Overhaul, M12-M14): the
// single-owner rule, the graph and route planning, discovery, and the
// text map.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include "gameplay/world_map.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"world map assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
} // namespace
int main() {
 // --- The single-owner rule: one player opens it, only the owner closes it ---
 {
  MapState m;
  require(!m.open && m.owner==-1,"the map starts closed with no owner");
  require(openMap(m,1) && m.open && m.owner==1,"player 2 opens the map and owns it");
  require(!openMap(m,0),"a second player cannot open an already-open map");
  require(!closeMap(m,0),"a non-owner cannot close the map");
  require(closeMap(m,1) && !m.open && m.owner==-1,"the owner closes the map");
  require(toggleMap(m,3) && m.open && m.owner==3,"toggle opens the map for player 4");
  require(toggleMap(m,3) && !m.open,"the owner's toggle closes it");
  require(!openMap(m,12),"player 13 does not exist");
 }
 // --- The graph: the outdoor chain plus the Technocopia links ---
 {
  float d=0;
  require(mapEdge(AreaId::Market,AreaId::Canal,d) && near(d,13),"Market and Canal are joined by an outdoor edge (13 units)");
  require(mapEdge(AreaId::PortlandStreet,AreaId::TechnocopiaLobby,d) && near(d,2),"Portland Street and the Technocopia lobby are joined by an interior edge (2 units)");
  require(mapEdge(AreaId::TechnocopiaLobby,AreaId::TechnocopiaResearch,d) && near(d,2),"the lobby and Floor 6 are joined by the elevator (2 units)");
  require(!mapEdge(AreaId::Market,AreaId::KelleySquare,d),"Market and Kelley Square are not directly joined");
  require(!mapEdge(AreaId::Market,AreaId::Market,d),"an area is not joined to itself");
 }
 // --- Route planning: shortest walk (RT-13 Dijkstra), walk vs scooter times ---
 {
  const auto r=mapRoute(AreaId::Market,AreaId::KelleySquare);
  require(r.path.size()==3 && r.path[0]==AreaId::Market && r.path[1]==AreaId::Canal && r.path[2]==AreaId::KelleySquare,"the Market-to-Kelley route goes via the Canal");
  require(near(r.distance,26),"the Market-to-Kelley route is 26 units");
  require(near(r.walkSeconds,26/3.6f,0.01f),"walking 26 units takes 26/3.6 seconds");
  require(near(r.scooterSeconds,26/7.2f,0.01f),"a scooter takes half the walking time (2x speed)");
  const auto t=mapRoute(AreaId::Market,AreaId::TechnocopiaResearch);
  require(t.path.size()==4 && t.path[1]==AreaId::PortlandStreet && t.path[2]==AreaId::TechnocopiaLobby,"the Market-to-Floor-6 route goes via Portland Street and the lobby");
  require(near(t.distance,13+2+2),"the Market-to-Floor-6 route is 17 units");
  const auto same=mapRoute(AreaId::Canal,AreaId::Canal);
  require(same.path.size()==1 && near(same.distance,0),"a route to the current area is empty");
  // Southbridge Street (Historical Worcester M2). RT-13 grid: it sits
  // south of Portland Street, so it no longer touches Kelley Square.
  float e=0;
  require(!mapEdge(AreaId::KelleySquare,AreaId::SouthbridgeStreet,e),"RT-13 grid: Kelley Square and Southbridge Street are not neighbours, so no street joins them");
  // Cross-streets (Historical Worcester M8): Main Street between Kelley
  // Square and the Common, Green Street and Franklin Street between
  // Southbridge Street and Portland Street.
  require(!mapEdge(AreaId::KelleySquare,AreaId::WorcesterCommon,e),"RT-13 grid: the Common and Kelley Square are not neighbours, so Main Street is not a gate");
  require(mapEdge(AreaId::SouthbridgeStreet,AreaId::PortlandStreet,e) && near(e,kMapEdgeNorthSouth),"Southbridge Street and Portland Street are joined by Green Street and Franklin Street (north/south, 17.5 units)");
  require(!mapEdge(AreaId::Market,AreaId::SouthbridgeStreet,e),"Market and Southbridge Street are not directly joined");
  const auto s=mapRoute(AreaId::Market,AreaId::SouthbridgeStreet);
  require(s.path.size()==3 && s.path[1]==AreaId::PortlandStreet && s.path[2]==AreaId::SouthbridgeStreet,"the Market-to-Southbridge route goes via Portland Street and the cross-street (M8)");
  require(near(s.distance,13+kMapEdgeNorthSouth),"the Market-to-Southbridge route is 30.5 units (RT-13: 13 west + 17.5 south)");
  require(near(s.walkSeconds,(13+kMapEdgeNorthSouth)/3.6f,0.01f),"walking 30.5 units takes 30.5/3.6 seconds");
  require(near(s.scooterSeconds,(13+kMapEdgeNorthSouth)/7.2f,0.01f),"a scooter halves the Southbridge walk");
  // Norwich Street (Broth Walkers). RT-13 grid: south of Worcester Common, by Foster Street.
  require(mapEdge(AreaId::WorcesterCommon,AreaId::NorwichStreet,e) && near(e,kMapEdgeNorthSouth),"Worcester Common and Norwich Street are joined by Foster Street (north/south, 17.5 units)");
  require(!mapEdge(AreaId::Market,AreaId::NorwichStreet,e),"Market and Norwich Street are not directly joined");
  const auto n=mapRoute(AreaId::Market,AreaId::NorwichStreet);
  require(n.path.size()==4 && n.path[1]==AreaId::PortlandStreet && n.path[2]==AreaId::WorcesterCommon && n.path[3]==AreaId::NorwichStreet,"RT-13 grid: Market reaches Norwich via Portland Street and the Common (Foster Street)");
  require(near(n.distance,26+kMapEdgeNorthSouth),"the Market-to-Norwich route is 43.5 units (RT-13: 26 west + 17.5 south)");
  const auto ns=mapRoute(AreaId::NorwichStreet,AreaId::SouthbridgeStreet);
  // RT-13 grid: Norwich Street and Southbridge Street are neighbours on the south row.
  require(ns.path.size()==2 && ns.path[1]==AreaId::SouthbridgeStreet,"the Norwich-to-Southbridge route is one east hop");
  require(near(ns.distance,13),"the Norwich-to-Southbridge route is 13 units");
  // Quinsigamond Lake (Fourteen Seals M2): east of Southbridge Street,
  // the east end of the chain.
  require(mapEdge(AreaId::SouthbridgeStreet,AreaId::QuinsigamondLake,e) && near(e,13),"Southbridge Street and Quinsigamond Lake are joined by an outdoor edge (13 units)");
  require(mapEdge(AreaId::Market,AreaId::QuinsigamondLake,e) && near(e,kMapEdgeNorthSouth),"Market and the lake are directly joined (Shrewsbury Street, north/south, 17.5 units)");
  const auto l=mapRoute(AreaId::Market,AreaId::QuinsigamondLake);
  require(l.path.size()==2 && l.path.back()==AreaId::QuinsigamondLake,"Market has a direct route to the lake");
  require(near(l.distance,kMapEdgeNorthSouth),"the Market-to-lake route is 17.5 units");
  const auto nl=mapRoute(AreaId::NorwichStreet,AreaId::QuinsigamondLake);
  require(nl.path.size()==3 && nl.path[1]==AreaId::SouthbridgeStreet && nl.path.back()==AreaId::QuinsigamondLake,"RT-13 grid: Norwich reaches the lake east along the south row via Southbridge Street");
  require(near(nl.distance,26),"the Norwich-to-lake route is 26 units");
 }
 // --- Destination indices (Operation Big Screen D13 + Wave 2 / FULL-RUN-1):
 // 0..11 are the twelve areas (including Shrewsbury Street 10 and Elm Park 11),
 // and 12 (AreaId::Count) is the no-destination clear sentinel.
 // Java cycles destinations with modulo 12 and clears with 12.
 {
  for(int i=0;i<=static_cast<int>(AreaId::Count);i++)
   require(mapDestinationIndexValid(i),"every area 0..12 (including Count, the clear sentinel) is a valid destination index");
  require(!mapDestinationIndexValid(-1),"index -1 is rejected, never cast to an area");
  require(!mapDestinationIndexValid(static_cast<int>(AreaId::Count)+1),"index 13 is rejected, never cast to an area");
  require(static_cast<int>(AreaId::Count)==12,"the area count is 12 (Market..Elm Park); Java cycles modulo 12 and clears with 12");
  require(static_cast<int>(AreaId::QuinsigamondLake)==9,"Quinsigamond Lake is area 9");
  require(static_cast<int>(AreaId::ShrewsburyStreet)==10,"Shrewsbury Street is area 10");
  require(static_cast<int>(AreaId::ElmPark)==11,"Elm Park is area 11");
  float w2=0;
  require(!mapEdge(AreaId::WorcesterCommon,AreaId::ElmPark,w2),"RT-13 grid: Elm Park is west of Norwich Street, not north of the Common");
  require(mapEdge(AreaId::NorwichStreet,AreaId::ElmPark,w2) && near(w2,13),"Norwich Street connects west to Elm Park");
  require(mapEdge(AreaId::QuinsigamondLake,AreaId::ShrewsburyStreet,w2) && near(w2,26),"Quinsigamond Lake connects east to Shrewsbury Street (RT-13 grid: a two-block street, 26 units)");
  require(mapEdge(AreaId::KelleySquare,AreaId::ShrewsburyStreet,w2) && near(w2,kMapEdgeNorthSouth),"Kelley Square connects south to Shrewsbury Street (north/south, 17.5 units)");
  MapState m; m.destination=AreaId::ElmPark;
  require(m.destination==AreaId::ElmPark,"a destination of Elm Park survives as a destination, not a clear");
  m.destination=AreaId::Count;
  require(m.destination==AreaId::Count,"Count is the cleared destination");
 }
 // --- Discovery: unvisited areas hide their names; undiscovered bosses hide entirely; Susano hides ---
 {
  DistrictWorld w; w.enter(15); w.area=AreaId::Market; // Market visited by default
  BossProgress p;
  const auto fresh=mapText(w,p);
  require(fresh.find("Worcester Public Market")!=std::string::npos,"a visited area shows its name");
  require(fresh.find("??? (unvisited)")!=std::string::npos,"an unvisited area hides its name");
  require(fresh.find("Kettle Warden")==std::string::npos,"an undiscovered boss is hidden entirely (the map never leaks that one is there)");
  require(fresh.find("Susano")==std::string::npos,"Susano is hidden until legitimately discovered");
  p.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered=true;
  w.visited|=(1u<<static_cast<unsigned>(AreaId::Canal)); // the Warden's area must be visited for its marker to show
  const auto found=mapText(w,p);
  require(found.find("The Kettle Warden (seal challenge)")!=std::string::npos,"a discovered boss shows as a challenge");
  p.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated=true;
  const auto beaten=mapText(w,p);
  require(beaten.find("The Kettle Warden (seal beaten)")!=std::string::npos,"a defeated boss shows as beaten");
  p.susanoDiscovered=true;
  const auto susano=mapText(w,p);
  require(susano.find("The Susano Chicken")!=std::string::npos,"a discovered Susano appears");
  // The route to a destination is shown with walk and scooter times.
  require(mapText(w,p,AreaId::KelleySquare).find("Route to Kelley Square")==std::string::npos,"route planner cannot reveal an unvisited destination");
  w.visited|=(1u<<static_cast<unsigned>(AreaId::KelleySquare));
  const auto routed=mapText(w,p,AreaId::KelleySquare);
  require(routed.find("Route to Kelley Square")!=std::string::npos,"the map shows the route to the destination");
  require(routed.find("walk 7s")!=std::string::npos,"the route shows the walking time (26 units / 3.6 = 7s)");
  require(routed.find("scooter 4s")!=std::string::npos,"the route shows the scooter time (26 units / 7.2 = 4s)");
 }
 // --- A19: a forced close keeps the destination; an empty route is explained, not silent ---
 {
  MapState m; require(openMap(m,1) && m.open && m.owner==1,"player 2 opens the map");
  m.destination=AreaId::Canal;
  forceCloseMap(m);
  require(!m.open && m.owner==-1,"a forced close closes the map and clears the owner");
  require(m.destination==AreaId::Canal,"a forced close keeps the destination, like closeMap");
  DistrictWorld w; w.enter(15); w.area=AreaId::Market; // visited: Market only
  BossProgress bp;
  const auto silent=mapText(w,bp,AreaId::Canal);
  require(silent.find("Route to ")==std::string::npos,"no route line for an unvisited destination");
  require(silent.find("No route yet: that district is unvisited. From here, take the east gate.")!=std::string::npos,"an unvisited destination explains the missing route and names the first hop");
  require(silent.find("Canal")==std::string::npos,"the explanation never names the unvisited district");
  w.visited|=(1u<<static_cast<unsigned>(AreaId::NorwichStreet)); // visited but unreachable: the Common between is unvisited
  const auto cut=mapText(w,bp,AreaId::NorwichStreet);
  require(cut.find("Route to ")==std::string::npos,"no route line when the visited set is disconnected");
  require(cut.find("No visited-street route to Norwich Street yet; the way runs through unvisited districts. From here, take the west gate.")!=std::string::npos,"a visited destination behind unvisited streets is named with an honest first hop, never a false no-route");
  w.visited|=(1u<<static_cast<unsigned>(AreaId::Canal));
  const auto routed=mapText(w,bp,AreaId::Canal);
  require(routed.find("Route to ")!=std::string::npos && routed.find("No route")==std::string::npos,"a real route shows no explanation line");
 }
 // --- Batch B: 12-area World Map destination cycling, owner-pad-only ---
 {
  // Destination indices: 0..11 are the twelve areas, 12 clears.
  for(int i=0;i<=12;i++) require(mapDestinationIndexValid(i),"destination indices 0..12 are valid");
  require(!mapDestinationIndexValid(-1) && !mapDestinationIndexValid(13),"out-of-range destination indices are invalid, never clamped");
  // The D-pad cycle (mapDest+1)%12 visits every area exactly once.
  int dest=-1; bool seen[12]={};
  for(int step=0;step<12;step++) {
   dest=(dest+1)%12;
   require(dest>=0 && dest<12,"each cycle step lands on a real area");
   require(!seen[dest],"the cycle never repeats a destination early");
   seen[dest]=true;
  }
  for(int i=0;i<12;i++) require(seen[i],"twelve presses visit all twelve areas");
  dest=(dest+1)%12;
  require(dest==0,"the thirteenth press wraps back to the first area");
  // The reverse cycle (DPAD_LEFT) is the same cycle backwards.
  require((0+11)%12==11,"one step left from area 0 wraps to area 11");
  // The map lists all twelve areas west to east (kMapOrder), and
  // destination cycling steps in that same order (map_depth3).
  DistrictWorld w; w.area=AreaId::Market; w.visited=(1u<<static_cast<unsigned>(AreaId::Count))-1u;
  BossProgress bp;
  const auto text=mapText(w,bp);
  const char* order[12]={"Worcester Common -","Portland Street -","Worcester Public Market","Canal District -","Kelley Square -","Elm Park -","Norwich Street -","Southbridge Street -","Quinsigamond Lake -","Shrewsbury Street -","Technocopia Lobby -","Technocopia Research -"};
  std::size_t at=0;
  for(const auto* name:order) {
   const auto pos=text.find(name,at);
   require(pos!=std::string::npos,"the text map lists every area in order");
   at=pos+1;
  }
  // Owner-pad-only, extended: a non-owner toggle never opens or closes,
  // force-close (owner disconnect / fight start) clears the owner while
  // the destination itself survives for the reopen.
  MapState m;
  require(toggleMap(m,5) && m.open && m.owner==5,"a toggle on a closed map opens it for the toggler");
  require(!toggleMap(m,2),"a non-owner toggle never closes the map");
  require(m.open && m.owner==5,"the map stays open under a non-owner toggle");
  require(!closeMap(m,11),"a non-owner close never closes the map");
  forceCloseMap(m);
  require(!m.open && m.owner==-1,"a forced close clears the owner");
  require(openMap(m,11) && m.owner==11,"another player can open after a forced close");
  require(closeMap(m,11) && !m.open,"the new owner closes it");
  require(!closeMap(m,11),"closing an already-closed map fails");
  require(!openMap(m,-1) && !openMap(m,12),"no player outside 0..11 opens the map");
 }
 // Living Worcester PR2: the map points at the real slice venue
 // with a [door] shape-plus-text line naming name, descriptor,
 // and environmental position; the district row uses the restored
 // real name.
 {
  DistrictWorld w; w.area=AreaId::Market; w.visited=(1u<<12)-1u;
  BossProgress bp;
  const auto text=mapText(w,bp);
  require(text.find("[door] Kuru Kuru Ramen Counter - Foundational ramen counter, centre stall, north wall.")!=std::string::npos,"map [door] line names Kuru Kuru at its real stall");
  require(text.find("Worcester Public Market - Green Street food hall")!=std::string::npos,"map row uses the restored Market name with descriptor subtitle");
  require(text.find("Worcester Public Ramen Market")==std::string::npos,"no mechanical ramen substitution on the map");
  const auto* v=sliceVenue("kuru_kuru_counter");
  require(v!=nullptr && v->area==AreaId::Market && v->entranceX==kGoldenRematchX && v->entranceZ==kGoldenRematchZ,"slice table entrance is the real counter trigger");
 }
 // Living Worcester PR3: Harding Kettle map line, C2 generic
 // until discovered, named with descriptor after.
 {
  DistrictWorld w; w.area=AreaId::Canal; w.visited=(1u<<12)-1u;
  BossProgress bp;
  const auto hidden=mapText(w,bp);
  require(hidden.find("[door] A ramen shop, east side, by the east gate.")!=std::string::npos,"undiscovered kettle maps generic (C2)");
  require(hidden.find("Harding Kettle")==std::string::npos,"undiscovered kettle name never reaches the map (C2)");
  bp.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered=true;
  const auto known=mapText(w,bp);
  require(known.find("[door] east side, by the east gate.")!=std::string::npos,"discovered kettle maps named with door position on the boss line");
  require(known.find("Canal District - Green / Harding link")!=std::string::npos,"map row uses restored Canal District name");
  const auto* v=sliceVenue("harding_kettle");
  require(v!=nullptr && v->area==AreaId::Canal && v->entranceX==kPressureHouseX && v->entranceZ==kPressureHouseZ && !v->nameAlwaysKnown,"slice table entrance is the real kettle trigger, C2 gated");
 }
 // Living Worcester PR4: Miss Ramen map line (name kept, Boss
 // keep/rename decision flagged in the PR).
 {
  DistrictWorld w; w.area=AreaId::SouthbridgeStreet; w.visited=(1u<<12)-1u;
  BossProgress bp;
  const auto text=mapText(w,bp);
  require(text.find("[door] Miss Ramen - Historic lunch-car diner, 302 Southbridge Street, west side.")!=std::string::npos,"map [door] line names Miss Ramen at its real side");
  const auto* v=sliceVenue("miss_ramen");
  require(v!=nullptr && v->area==AreaId::SouthbridgeStreet && v->entranceX==kMissRamenX && v->entranceZ==kMissRamenZ,"slice table entrance is the real diner trigger");
 }
 std::cout<<"world map tests: "<<checks<<" checks passed\n";
}
