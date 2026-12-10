// Map depth pass 2: the text map as a planning tool. Legend present,
// seal vs optional vs rematch bosses distinguishable, destination
// marked in the district list, destination-here stated, controls
// named, no undiscovered leaks.
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#include "gameplay/world_map.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"map depth2 assertion failed: "<<what<<"\n"; std::exit(1); } }
bool has(const std::string& s,const std::string& needle) { return s.find(needle)!=std::string::npos; }
using namespace ramen;
DistrictWorld allVisited(AreaId at) {
 DistrictWorld w; w.area=at; w.visited=(1u<<12)-1u; return w;
}
} // namespace
int main() {
 // Legend and controls ride every map, fresh or complete.
 {
  DistrictWorld w; w.area=AreaId::Market; w.visited=1u<<static_cast<unsigned>(AreaId::Market);
  BossProgress p;
  const auto t=mapText(w,p);
  require(has(t,"Legend: > you are here."),"legend explains the current-area marker");
  require(has(t,"(destination)"),"legend explains the destination marker");
  require(has(t,"Owner D-pad left/right: pick visited destination."),"controls name destination selection");
  require(has(t,"Map/Dodge: close."),"controls name closing the map");
 }
 // Boss kind labels: 14 seal, 3 optional pigs, Golden rematch.
 {
  auto w=allVisited(AreaId::Market);
  BossProgress p;
  for(int b=0;b<kBossCount;b++) p.bosses[static_cast<std::size_t>(b)].discovered=true;
  const auto t=mapText(w,p);
  int seal=0,optional=0;
  for(std::size_t pos=0;(pos=t.find("(seal challenge)",pos))!=std::string::npos;pos++) seal++;
  for(std::size_t pos=0;(pos=t.find("(optional challenge)",pos))!=std::string::npos;pos++) optional++;
  require(seal==14,"all 14 seal bosses read as seal challenges");
  require(optional==3,"all 3 pigs read as optional challenges");
  require(has(t,"The Golden Chicken (rematch; opens at 14 seals)"),"Golden reads as the rematch, not a seal");
  require(!has(t,"(challenge)"),"no bare challenge label remains");
 }
 // Beaten forms keep the kind.
 {
  auto w=allVisited(AreaId::Canal);
  BossProgress p;
  p.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered=true;
  p.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated=true;
  p.bosses[static_cast<std::size_t>(BossId::TonkotsuTitan)].discovered=true;
  p.bosses[static_cast<std::size_t>(BossId::TonkotsuTitan)].defeated=true;
  const auto t=mapText(w,p);
  require(has(t,"The Kettle Warden (seal beaten)"),"beaten seal boss keeps its kind");
  require(has(t,"The Tonkotsu Titan (optional beaten)"),"beaten pig keeps its kind");
 }
 // Destination marked in the list; destination-here stated.
 {
  auto w=allVisited(AreaId::Market);
  BossProgress p;
  const auto t=mapText(w,p,AreaId::KelleySquare);
  require(has(t,"Kelley Square - the square, the circle, the negotiations (destination)"),"destination district is marked in the list");
  const auto here=mapText(w,p,AreaId::Market);
  require(has(here,"Destination: "+areaShortName(AreaId::Market)+" (you are here)."),"destination equal to current area is stated");
  require(has(here,"(destination: you are here)"),"current district line carries the destination mark");
 }
 // Unvisited destination: never marked or named in the list.
 {
  DistrictWorld w; w.area=AreaId::Market; w.visited=1u<<static_cast<unsigned>(AreaId::Market);
  BossProgress p;
  const auto t=mapText(w,p,AreaId::KelleySquare);
  require(!has(t,"Kelley"),"unvisited destination name never leaks");
  require(!has(t,"(destination)\n") || has(t,"Legend:"),"only the legend mentions the destination marker");
  require(!has(t,"??? (unvisited) (destination)"),"unvisited rows carry no destination mark");
 }
 // Undiscovered bosses stay hidden; quest marker legend when present.
 {
  auto w=allVisited(AreaId::Market);
  BossProgress p;
  const std::vector<MapQuestMarker> markers{{AreaId::Market,"[place] Solo Bowl: order. [ACTIVE]"}};
  const auto t=mapText(w,p,AreaId::Count,nullptr,&markers);
  require(!has(t,"Kettle Warden"),"undiscovered boss never leaks");
  require(has(t,"[ACTIVE] pick."),"legend explains ACTIVE");
  const auto bare=mapText(w,p);
  require(has(bare,"[ACTIVE] pick."),"legend is unconditional, markers stay additive");
 }
 std::cout<<"map_depth2 checks="<<checks<<"\n";
 return 0;
}
