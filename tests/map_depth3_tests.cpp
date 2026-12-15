// Map depth pass 3: map under every state. Destination cycling follows
// the map's west-to-east order (not numeric AreaId order), a visited
// destination behind unvisited streets gets an honest first hop instead
// of a false "No route", the Susano line states discovered / gate open /
// beaten, and a Kaedama cycle names itself in the header.
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#include "gameplay/world_map.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"map depth3 assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool has(const std::string& s,const std::string& sub) { return s.find(sub)!=std::string::npos; }
} // namespace
int main() {
 const unsigned allVisited=(1u<<12)-1u;
 // --- Cycling follows the map order, both directions, visited only ---
 {
  static constexpr AreaId order[12]={AreaId::WorcesterCommon,AreaId::PortlandStreet,AreaId::Market,AreaId::Canal,AreaId::KelleySquare,AreaId::ElmPark,AreaId::NorwichStreet,AreaId::SouthbridgeStreet,AreaId::QuinsigamondLake,AreaId::ShrewsburyStreet,AreaId::TechnocopiaLobby,AreaId::TechnocopiaResearch}; // RT-13 grid: north row, then south row, each west to east
  MapState m; require(openMap(m,0),"owner opens");
  AreaId cur=AreaId::Market;
  // Forward from Market (RT-13 grid order): Canal, Kelley, Elm, Norwich,
  // Southbridge, Lake, Shrewsbury, Lobby, Research, Common, Portland, Market.
  const AreaId fwd[12]={AreaId::Canal,AreaId::KelleySquare,AreaId::ElmPark,AreaId::NorwichStreet,AreaId::SouthbridgeStreet,AreaId::QuinsigamondLake,AreaId::ShrewsburyStreet,AreaId::TechnocopiaLobby,AreaId::TechnocopiaResearch,AreaId::WorcesterCommon,AreaId::PortlandStreet,AreaId::Market};
  for(int i=0;i<12;i++) {
   require(cycleMapDestination(m,0,cur,allVisited,1),"forward cycle succeeds");
   require(m.destination==fwd[i],"forward cycle follows map order");
   cur=m.destination;
  }
  for(int i=0;i<12;i++) {
   require(cycleMapDestination(m,0,cur,allVisited,-1),"backward cycle succeeds");
   cur=m.destination;
  }
  require(cur==AreaId::Market,"backward cycle returns to Market after 12 steps");
  // Backward from Market is Portland Street, its map-order neighbour.
  require(cycleMapDestination(m,0,AreaId::Market,allVisited,-1) && m.destination==AreaId::PortlandStreet,"backward from Market is Portland Street");
  // Visited-only: unvisited districts are skipped in map order.
  const unsigned sparse=(1u<<(unsigned)AreaId::Market)|(1u<<(unsigned)AreaId::KelleySquare)|(1u<<(unsigned)AreaId::ElmPark);
  require(cycleMapDestination(m,0,AreaId::Market,sparse,1) && m.destination==AreaId::KelleySquare,"sparse forward skips unvisited Canal");
  require(cycleMapDestination(m,0,AreaId::KelleySquare,sparse,1) && m.destination==AreaId::ElmPark,"sparse forward reaches Elm Park on the south row");
  require(cycleMapDestination(m,0,AreaId::ElmPark,sparse,-1) && m.destination==AreaId::KelleySquare,"sparse backward wraps back");
  // Non-owner and bad direction still refused; order table is the map order.
  require(!cycleMapDestination(m,1,AreaId::Market,allVisited,1),"non-owner cannot cycle");
  require(!cycleMapDestination(m,0,AreaId::Market,allVisited,0),"zero direction refused");
  for(int i=0;i<12;i++) require(kMapOrder[i]==order[i],"kMapOrder is the row-by-row map order");
 }
 // --- Visited destination behind unvisited streets: honest first hop ---
 {
  DistrictWorld w; w.area=AreaId::Market;
  w.visited=(1u<<(unsigned)AreaId::Market)|(1u<<(unsigned)AreaId::KelleySquare);
  BossProgress p;
  const std::string t=mapText(w,p,AreaId::KelleySquare);
  require(!has(t,"No route to"),"visited destination never reads as no route");
  require(has(t,"Kelley Square"),"visited destination is named");
  require(has(t,"east gate"),"first hop gate is named");
  require(!has(t,"Canal"),"unvisited intermediate district is never named");
 }
 {
  // Same from a Technocopia interior toward a visited outdoor district
  // with the connecting streets unvisited.
  DistrictWorld w; w.area=AreaId::TechnocopiaResearch;
  w.visited=(1u<<(unsigned)AreaId::TechnocopiaResearch)|(1u<<(unsigned)AreaId::Market);
  BossProgress p;
  const std::string t=mapText(w,p,AreaId::Market);
  require(!has(t,"No route to"),"interior visited destination never reads as no route");
  require(has(t,"elevator"),"interior first hop names the elevator");
 }
 // --- Susano line states discovered / gate open / beaten ---
 {
  DistrictWorld w; w.area=AreaId::Market; w.visited=allVisited; BossProgress p;
  require(!has(mapText(w,p),"Susano"),"undiscovered Susano never appears");
  p.susanoDiscovered=true;
  std::string t=mapText(w,p);
  require(has(t,"The Susano Chicken (hidden arena; discovered)"),"discovered Susano line");
  require(!has(t,"hidden arena; beaten"),"discovered Susano is not beaten");
  p.susanoChallengeUnlocked=true;
  t=mapText(w,p);
  require(has(t,"hidden arena; discovered"),"prior challenge unlock does not reopen the gate after a reset");
  t=mapText(w,p,AreaId::Count,nullptr,nullptr,0,nullptr,true);
  require(has(t,"The Susano Chicken (hidden arena; gate open)"),"unlocked Susano names the open gate");
  p.susanoDefeated=true;
  t=mapText(w,p);
  require(has(t,"The Susano Chicken (hidden arena; beaten)"),"defeated Susano reads beaten");
 }
 // --- Kaedama cycle names itself in the header; tier 0 unchanged ---
 {
  DistrictWorld w; w.area=AreaId::Market; w.visited=allVisited; BossProgress p;
  for(int b=0;b<kBossCount;b++) p.bosses[b].discovered=true;
  p.susanoDiscovered=true; p.susanoChallengeUnlocked=true;
  const std::string plain=mapText(w,p);
  require(!has(plain,"Kaedama"),"first cycle header names no Kaedama");
  const std::string cycle=mapText(w,p,AreaId::Count,nullptr,nullptr,1,"Second Helping");
  require(has(cycle,"Kaedama cycle: Second Helping (Heat tier 1)"),"Kaedama header names cycle and tier");
  require(has(cycle,"Seals: 0/14"),"Kaedama seals reset reads on the map");
  const std::string deep=mapText(w,p,AreaId::Count,nullptr,nullptr,3,"Woostah Heat");
  require(has(deep,"Kaedama cycle: Woostah Heat (Heat tier 3)"),"deep Kaedama tier named");
 }
 // --- Completion: every boss beaten, Susano beaten, no stale purpose ---
 {
  DistrictWorld w; w.area=AreaId::Market; w.visited=allVisited; BossProgress p;
  for(int b=0;b<kBossCount;b++) { p.bosses[b].discovered=true; p.bosses[b].defeated=true; }
  p.susanoDiscovered=true; p.susanoChallengeUnlocked=true; p.susanoDefeated=true;
  const std::string t=mapText(w,p);
  require(has(t,"Seals: 14/14."),"completion seal count");
  require(!has(t,"Defeat the seal holders"),"completion drops the stale purpose sentence");
  require(!has(t,"(challenge)"),"completion has no challenge lines");
  require(has(t,"The Susano Chicken (hidden arena; beaten)"),"completion Susano beaten");
 }
 // --- Quest pick marker in a visited area still rides the map ---
 {
  DistrictWorld w; w.area=AreaId::Market; w.visited=allVisited; BossProgress p;
  std::vector<MapQuestMarker> markers{{AreaId::Canal,"<> Some Quest: do thing [ACTIVE]"}};
  const std::string t=mapText(w,p,AreaId::Canal,nullptr,&markers);
  require(has(t,"[ACTIVE]"),"active quest marker prints");
  require(has(t,"Route to Canal"),"route to the picked quest district prints");
 }
 std::cout<<"map_depth3: "<<checks<<" checks passed\n";
 return 0;
}
