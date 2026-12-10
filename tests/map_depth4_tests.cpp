// Map depth pass 4: map honesty. Controls name the owner (only the
// owner's pad cycles or closes), the Golden rematch does not read as
// challengeable before fourteen seals, the Susano line is not indented
// under the last district, schematic boss markers never draw on an
// unvisited block, and the schematic shapes are legended in text.
#include <cstdlib>
#include <iostream>
#include <string>
#include "gameplay/world_map.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"map depth4 assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool has(const std::string& s,const std::string& sub) { return s.find(sub)!=std::string::npos; }
} // namespace
int main() {
 const unsigned allVisited=(1u<<12)-1u;
 // --- Controls: only the owner cycles or closes, legend says so ---
 {
  DistrictWorld w; w.area=AreaId::Market; w.visited=allVisited; BossProgress p;
  const std::string t=mapText(w,p);
  require(has(t,"Owner D-pad left/right: pick visited destination."),"legend names owner cycling");
  require(has(t,"Owner Map/Dodge: close."),"legend names owner close");
  require(has(t,"Schematic: cube you; frame destination; spike challenge; slab beaten; post site."),"schematic shapes legended");
 }
 // --- Golden rematch: locked before fourteen seals, challenge after ---
 {
  DistrictWorld w; w.area=AreaId::Market; w.visited=allVisited; BossProgress p;
  p.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].discovered=true;
  std::string t=mapText(w,p);
  require(has(t,"The Golden Chicken (rematch; opens at 14 seals)"),"rematch locked state named");
  require(!has(t,"(rematch challenge)"),"rematch not challengeable before seals");
  for(int b=0;b<kBossCount;b++) {
   const auto& def=bossDef(static_cast<BossId>(b));
   if(def->seal[0]!=0) { p.bosses[static_cast<std::size_t>(b)].discovered=true; p.bosses[static_cast<std::size_t>(b)].defeated=true; }
  }
  require(allSealsCollected(p),"fourteen seals collected in fixture");
  t=mapText(w,p);
  require(has(t,"The Golden Chicken (rematch challenge)"),"rematch challengeable at fourteen seals");
  p.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].defeated=true;
  t=mapText(w,p);
  require(has(t,"The Golden Chicken (rematch beaten)"),"rematch beaten state kept");
 }
 // --- Susano line stands alone, not under the last district ---
 {
  DistrictWorld w; w.area=AreaId::Market; w.visited=(1u<<(unsigned)AreaId::Market); BossProgress p;
  p.susanoDiscovered=true;
  const std::string t=mapText(w,p);
  require(has(t,"\nThe Susano Chicken (hidden arena; discovered)\n"),"Susano line at column zero");
  require(!has(t,"    The Susano Chicken"),"Susano not indented under a district");
 }
 // --- Schematic markers: unvisited blocks draw no boss markers ---
 {
  BossProgress p;
  for(int b=0;b<kBossCount;b++) p.bosses[static_cast<std::size_t>(b)].discovered=true;
  const unsigned marketOnly=(1u<<(unsigned)AreaId::Market);
  require(mapSchematicBossCount(AreaId::WorcesterCommon,p,marketOnly)==0,"unvisited district draws no boss markers");
  require(mapSchematicBossCount(AreaId::Market,p,marketOnly)==1,"visited district draws its discovered boss");
  require(mapSchematicBossCount(AreaId::WorcesterCommon,p,allVisited)==4,"all visited Common draws four");
  BossProgress none;
  require(mapSchematicBossCount(AreaId::WorcesterCommon,none,allVisited)==0,"undiscovered bosses draw nothing");
 }
 // --- Party position: one current district, destination here stated ---
 {
  DistrictWorld w; w.area=AreaId::Canal; w.visited=allVisited; BossProgress p;
  const std::string t=mapText(w,p,AreaId::Canal);
  require(has(t,"> Canal"),"current district marked");
  require(has(t,"(destination: you are here)"),"destination here marked in list");
 }
 std::cout<<"map_depth4: "<<checks<<" checks passed\n";
 return 0;
}
