// Map depth pass 5: corrupt-state fail-closed. A corrupt AreaId
// (past Count, negative) must never index kAreas, shift the visited
// mask, or read as a reachable destination on any map surface: text,
// spoken, schematic counts/markers, route planners. Valid-state
// destination agreement and unvisited secrecy pinned over all pairs.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include "gameplay/session.h"
#include "gameplay/voice_text.h"
#include "gameplay/world_map.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"map depth5 assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool has(const std::string& s,const std::string& sub) { return s.find(sub)!=std::string::npos; }
} // namespace
int main() {
 const unsigned allVisited=(1u<<12)-1u;
 const AreaId bad=static_cast<AreaId>(99);
 const AreaId neg=static_cast<AreaId>(-3);
 // --- Schematic marker geometry: corrupt slot/count stay on block ---
 for(int slot=-3;slot<=6;slot++) for(int count=-2;count<=6;count++) {
  const auto m=mapBossMarker(slot,count,false,false);
  require(std::isfinite(m.dx) && m.dx>=-0.68f && m.dx<=0.68f,"boss marker dx stays on its block");
 }
 // --- Corrupt areas fail closed on every derivation ---
 for(const AreaId corrupt:{bad,neg,AreaId::Count}) {
  float d=-1;
  require(!mapEdge(corrupt,AreaId::Canal,d),"mapEdge corrupt origin no edge");
  require(!mapEdge(AreaId::Market,corrupt,d),"mapEdge corrupt target no edge");
  require(mapHopSide(corrupt,AreaId::Canal)==0,"mapHopSide corrupt origin no side");
  require(mapHopSide(AreaId::Market,corrupt)==0,"mapHopSide corrupt target no side");
  require(areaShortName(corrupt).empty(),"corrupt area has no short name");
  require(mapRoute(corrupt,AreaId::Canal).path.empty(),"mapRoute corrupt origin unreachable");
  require(mapRoute(AreaId::Market,corrupt).path.empty(),"mapRoute corrupt destination unreachable");
  BossProgress p;
  require(objectiveRoute(corrupt,AreaId::Canal,p).path.empty(),"objectiveRoute corrupt origin unreachable");
  require(objectiveRoute(AreaId::Market,corrupt,p).path.empty(),"objectiveRoute corrupt destination unreachable");
  require(firstHopGateText(corrupt,AreaId::Canal).empty(),"first hop corrupt origin silent");
  require(firstHopGateText(AreaId::Market,corrupt).empty(),"first hop corrupt destination silent");
  require(mapSchematicBossCount(corrupt,p,allVisited)==0,"schematic corrupt district draws no boss markers");
 }
 // --- Text map: corrupt destination or current area states nothing ---
 {
  DistrictWorld w; w.area=AreaId::Market; w.visited=allVisited; BossProgress p;
  const std::string t=mapText(w,p,bad);
  require(!has(t,"Route to") && !has(t,"Destination:") && !has(t,"No route") && !has(t,"No visited-street"),"corrupt destination silent in text map");
  w.area=bad;
  const std::string t2=mapText(w,p,AreaId::Canal);
  require(!has(t2,"Route to") && !has(t2,"No visited-street") && !has(t2,"\n> "),"corrupt current area claims no position or route");
  const std::string t3=mapText(w,p,bad);
  require(!has(t3,"(you are here)"),"corrupt destination at corrupt area is not here");
 }
 // --- Spoken map: a corrupt manual destination is no manual destination ---
 // Guidance depth 5: mapDestinationEffective falls back to the
 // objective default, so the spoken map reads exactly as with no pick
 // (never an out-of-range route).
 {
  Session s; s.world.area=AreaId::Market; s.world.visited=allVisited;
  const std::string unset=voiceMapText(s);
  s.map.destination=bad;
  const std::string v=voiceMapText(s);
  require(v==unset,"corrupt destination speaks as no destination");
 }
 // --- Destination agreement: every pair routes to its destination ---
 for(int from=0;from<12;from++) for(int to=0;to<12;to++) {
  DistrictWorld w; w.area=static_cast<AreaId>(from); w.visited=allVisited; BossProgress p;
  const std::string t=mapText(w,p,static_cast<AreaId>(to));
  if(from==to) require(has(t,"Destination: "+areaShortName(static_cast<AreaId>(to))+" (you are here)."),"same-area destination stated");
  else {
   require(has(t,"Route to "+areaShortName(static_cast<AreaId>(to))+":"),"route names its destination");
   const auto r=mapRoute(static_cast<AreaId>(from),static_cast<AreaId>(to));
   require(!r.path.empty() && r.path.front()==static_cast<AreaId>(from) && r.path.back()==static_cast<AreaId>(to),"route endpoints agree");
  }
 }
 // --- Unvisited secrecy: destination and bosses never named ---
 for(int to=0;to<12;to++) {
  if(static_cast<AreaId>(to)==AreaId::Market) continue;
  DistrictWorld w; w.area=AreaId::Market; w.visited=1u<<static_cast<unsigned>(AreaId::Market);
  BossProgress p; // every boss discovered in record, districts unvisited
  for(int b=0;b<kBossCount;b++) p.bosses[static_cast<std::size_t>(b)].discovered=true;
  const std::string t=mapText(w,p,static_cast<AreaId>(to));
  // The first-hop street may share the district's name (Shrewsbury
  // Street the street vs the district, pinned by guidance_fixes);
  // strip that clause, then the destination name must be absent.
  std::string stripped=t; const std::string via="via "+areaShortName(static_cast<AreaId>(to));
  if(auto at=stripped.find(via);at!=std::string::npos) stripped.erase(at,via.size());
  require(!has(stripped,areaShortName(static_cast<AreaId>(to))),"unvisited destination never named");
  require(has(t,"No route yet: that district is unvisited."),"unvisited destination explained without naming");
  require(mapSchematicBossCount(static_cast<AreaId>(to),p,w.visited)==0,"unvisited schematic block leaks no boss count");
 }
 std::cout<<"map_depth5 "<<checks<<" checks\n";
 return 0;
}
