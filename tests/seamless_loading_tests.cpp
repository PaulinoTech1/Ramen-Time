#include "gameplay/world.h"
#include <cstdlib>
#include <iostream>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"seamless loading assertion failed: "<<message<<"\n"; std::exit(1); } }
using Inputs=std::array<ramen::Input,12>;
Inputs idle() { Inputs in{}; for(auto& p:in) p.connected=true; return in; }
constexpr unsigned kAll=4095u; // all 12 players present
int loadedIn(const ramen::DistrictWorld& w,ramen::AreaId area) {
 int n=0; const int base=static_cast<int>(area)*4;
 for(int k=0;k<4;k++) if(w.lod[static_cast<std::size_t>(base+k)]!=ramen::WorldLod::Unloaded) n++;
 return n;
}
bool allUnloaded(const ramen::DistrictWorld& w,ramen::AreaId area) { return loadedIn(w,area)==0; }
float worldDistance(const ramen::DistrictWorld& w,int id,float focusX,float focusZ) {
 const auto areaOf=static_cast<ramen::AreaId>(id/4);
 const auto off=areaOf==w.area?std::pair<float,float>{0.f,0.f}:ramen::areaNeighborOffset(w.area,areaOf);
 const float dx=ramen::DistrictWorld::chunkX(id)+off.first-focusX,dz=ramen::DistrictWorld::chunkZ(id)+off.second-focusZ;
 return dx*dx+dz*dz;
}
// The two closest loaded chunks, recomputed independently of refresh():
// nearest first, ties to the current area, then to the lower chunk id.
std::array<int,2> expectedTwoClosest(const ramen::DistrictWorld& w) {
 float focusX=0,focusZ=0; int count=0;
 for(unsigned i=0;i<12;i++) if((kAll&(1u<<i))!=0) { focusX+=w.walkers[i].x; focusZ+=w.walkers[i].z; ++count; }
 focusX/=static_cast<float>(count); focusZ/=static_cast<float>(count);
 std::array<int,20> loaded{}; int n=0;
 for(int id=0;id<ramen::kWorldChunks;id++) if(w.lod[static_cast<std::size_t>(id)]!=ramen::WorldLod::Unloaded) loaded[static_cast<std::size_t>(n++)]=id;
 auto before=[&](int a,int b) {
  const float da=worldDistance(w,a,focusX,focusZ),db=worldDistance(w,b,focusX,focusZ);
  if(da!=db) return da<db;
  const bool aCurrent=a/4==static_cast<int>(w.area),bCurrent=b/4==static_cast<int>(w.area);
  if(aCurrent!=bCurrent) return aCurrent;
  return a<b;
 };
 for(int i=1;i<n;i++) for(int j=i;j>0 && before(loaded[static_cast<std::size_t>(j)],loaded[static_cast<std::size_t>(j-1)]);j--) std::swap(loaded[static_cast<std::size_t>(j)],loaded[static_cast<std::size_t>(j-1)]);
 return {{loaded[0],loaded[1]}};
}
// Steer the whole present party to the gate and return on area change
// (auto-travel) or on exact-center arrival (press-to-travel): the D1/D2
// helper conflicts are fixed from the start, so this suite passes both
// before and after the S1 step lands.
void walkToGate(ramen::DistrictWorld& w,unsigned player=0,int side=1) {
 const auto start=w.area;
 for(int t=0;t<500;t++) {
  if(w.area!=start) return;
  const auto& def=ramen::kAreas[static_cast<std::size_t>(w.area)];
  const float gx=side<0?def.westGateX:def.eastGateX;
  if(w.gateSide(player)==side && w.gateCooldown==0) return; // in the gate trigger zone (travel's own rule): separated bodies cannot share the exact gate centre
  auto in=idle();
  for(unsigned i=0;i<12;i++) if((kAll&(1u<<i))!=0) { const auto& q=w.walkers[i]; in[i].x=std::clamp((gx-q.x)/.04f,-1.f,1.f); in[i].z=std::clamp(-q.z/.04f,-1.f,1.f); }
  w.step(in,kAll);
 }
 require(false,"gate reachable at walking speed");
}
void cross(ramen::DistrictWorld& w,unsigned player=0) { w.step(idle(),kAll); auto in=idle(); in[player].interact=true; w.step(in,kAll); w.step(idle(),kAll); }
}
int main() {
 using namespace ramen;
 require(kDetailSlots==2,"exactly two procedural detail slots, unchanged");
 require(kWorldChunks==48 && kChunksPerArea==4,"forty-eight chunks, four per area (12 areas; stale 40 pin fixed in the 2026-12-08 gate audit)");
 // Adjacent areas tile edge-to-edge on the 16x21.56 district floor
 // (half-extents 8, 10.78, the box drawDistrict lays down).
 require(areaNeighborOffset(AreaId::Market,AreaId::Canal)==std::pair<float,float>{16.f,0.f} && areaNeighborOffset(AreaId::Market,AreaId::PortlandStreet)==std::pair<float,float>{-16.f,0.f} && areaNeighborOffset(AreaId::NorwichStreet,AreaId::WorcesterCommon)==std::pair<float,float>{0.f,-21.56f} && areaNeighborOffset(AreaId::WorcesterCommon,AreaId::NorwichStreet)==std::pair<float,float>{0.f,21.56f} && areaNeighborOffset(AreaId::Market,AreaId::Market)==std::pair<float,float>{0.f,0.f} && areaNeighborOffset(AreaId::Market,AreaId::KelleySquare)==std::pair<float,float>{0.f,0.f},"neighbour offsets are east/west 16, south/north 21.56, self and non-neighbour zero");
 // Permanent seam regression (2026-11-28 walking-seam z-fight): every
 // neighbour floor rect must tile edge-to-edge with the current floor:
 // touching edges allowed, positive-area overlap never, so coplanar
 // floor tops cannot z-fight. The tiling-axis offset is exactly twice
 // the floor half-extent on that axis.
 {
  constexpr float kFloorHalfX=8.f,kFloorHalfZ=10.78f;
  for(const auto& def:kAreas) {
   const AreaId neighbours[4]={def.west,def.east,def.south,def.north};
   for(const auto neighbour:neighbours) {
    if(neighbour==AreaId::Count) continue;
    const auto off=areaNeighborOffset(def.id,neighbour);
    const float overlapX=2.f*kFloorHalfX-std::abs(off.first);
    const float overlapZ=2.f*kFloorHalfZ-std::abs(off.second);
    require(!(overlapX>0.f && overlapZ>0.f),"neighbour floor rects never overlap with positive area");
    if(neighbour==def.west || neighbour==def.east) require(std::abs(off.first)==2.f*kFloorHalfX && off.second==0.f,"east/west offset is exactly twice the floor half-extent");
    if(neighbour==def.south || neighbour==def.north) require(std::abs(off.second)==2.f*kFloorHalfZ && off.first==0.f,"south/north offset is exactly twice the floor half-extent");
   }
  }
 }
 DistrictWorld w; w.enter(kAll);
 // In the Market, both neighbours load; two hops away stays unloaded.
 require(loadedIn(w,AreaId::Market)==3,"the current area keeps three loaded chunks");
 require(loadedIn(w,AreaId::Canal)==4 && loadedIn(w,AreaId::PortlandStreet)==4 && loadedIn(w,AreaId::QuinsigamondLake)==4,"all three adjacent areas load all four chunks");
 require(allUnloaded(w,AreaId::KelleySquare) && allUnloaded(w,AreaId::WorcesterCommon) && allUnloaded(w,AreaId::NorwichStreet) && allUnloaded(w,AreaId::SouthbridgeStreet) && allUnloaded(w,AreaId::TechnocopiaLobby) && allUnloaded(w,AreaId::TechnocopiaResearch),"areas two hops away and the interiors stay unloaded from the Market");
 // The nearest chunk of a neighbour earns Mid when it beats the current
 // area's Low chunk: the party at the east gate (6,0) sees Canal chunk 4
 // at Mid, while Portland's nearest chunks sit farther than the Low
 // chunk and stay Low. The current area still holds exactly one High
 // and one Mid.
 {
  for(auto& p:w.walkers) p={6.f,0.f}; w.refresh(kAll);
  int high=0,mid=0; for(int id=0;id<4;id++) { high+=w.lod[static_cast<std::size_t>(id)]==WorldLod::High; mid+=w.lod[static_cast<std::size_t>(id)]==WorldLod::Mid; }
  require(high==1 && mid==1,"one High and one Mid in the current area at the east gate");
  require(w.lod[4]==WorldLod::Mid,"the Canal chunk nearest the east gate earns Mid");
  require(w.lod[6]==WorldLod::Low,"only the nearest chunk of a neighbour earns Mid");
  require(w.lod[17]==WorldLod::Low && w.lod[19]==WorldLod::Low,"the Portland chunks nearest the party sit farther than the Low chunk, so they stay Low");
 }
 // Leaving an area does not immediately unload it: walk east to the Canal
 // and the Market stays loaded behind the party, while Portland Street,
 // now two hops away, unloads and Kelley Square loads.
 {
  for(auto& p:w.walkers) p={0.f,0.f}; w.refresh(kAll);
  walkToGate(w); cross(w); require(w.area==AreaId::Canal,"input-driven travel to the Canal");
  require(loadedIn(w,AreaId::Market)==4,"the previous area stays loaded while adjacent");
  require(loadedIn(w,AreaId::KelleySquare)==4,"the new eastern neighbour loads");
  require(allUnloaded(w,AreaId::PortlandStreet) && allUnloaded(w,AreaId::WorcesterCommon),"the street two hops west unloads after the crossing");
  require(allUnloaded(w,AreaId::NorwichStreet),"RT-13 grid: the Canal has no south neighbour, so Norwich Street stays unloaded");
 }
 // LOD assignment is deterministic: same positions, same lod array and
 // same detail slots, across two worlds and across a repeated refresh.
 {
  DistrictWorld a,b; a.enter(kAll); b.enter(kAll);
  for(auto* target:{&a,&b}) { for(auto& p:target->walkers) p={-3.f,1.5f}; target->refresh(kAll); }
  for(int id=0;id<kWorldChunks;id++) require(a.lod[static_cast<std::size_t>(id)]==b.lod[static_cast<std::size_t>(id)],"same positions give the same lod array in both worlds");
  require(a.details[0].chunk==b.details[0].chunk && a.details[1].chunk==b.details[1].chunk,"same positions give the same detail slots in both worlds");
  const auto before=a.lod; a.refresh(kAll);
  for(int id=0;id<kWorldChunks;id++) require(a.lod[static_cast<std::size_t>(id)]==before[static_cast<std::size_t>(id)],"a repeated refresh with no movement changes nothing");
 }
 // Exactly two detail slots follow the two closest chunks overall, even
 // across the seam: the party at the Market's north-east corner (6.5,3)
 // has Lake chunk 37 (south neighbour, across the cross-street seam)
 // as its second-closest chunk, at Mid. (Pin updated in the
 // 2026-12-08 gate audit: the old Canal chunk 6 pin predates the
 // Market-Lake gate; the two-closest rule above it still holds.)
 {
  DistrictWorld d; d.enter(kAll);
  for(auto& p:d.walkers) p={6.5f,3.f}; d.refresh(kAll);
  const auto closest=expectedTwoClosest(d);
  require(d.details[0].chunk==closest[0] && d.details[1].chunk==closest[1],"the detail slots follow the two closest loaded chunks overall");
  require(d.details[0].chunk==3 && d.details[1].chunk==37,"at the north-east corner the second-closest chunk is across the seam in the Lake");
  require(d.details[0].lod==WorldLod::High && d.details[0].count==8,"the closest chunk is the High chunk with full detail");
  require(d.details[1].lod==WorldLod::Mid && d.details[1].count==2,"the second-closest chunk is Mid with reduced detail");
 }
 // Entering Technocopia unloads the street areas as before: interiors
 // have no neighbours, so only the lobby loads, and the elevator swaps
 // the lobby for the research floor.
 {
  DistrictWorld t; t.enter(kAll);
  walkToGate(t,0,-1); cross(t,0); require(t.area==AreaId::PortlandStreet,"Market returns west to Portland Street");
  require(t.enterTechnocopiaLobby(kAll),"entering the lobby from Portland Street works");
  require(loadedIn(t,AreaId::TechnocopiaLobby)==3,"the lobby keeps three loaded chunks");
  require(allUnloaded(t,AreaId::PortlandStreet) && allUnloaded(t,AreaId::Market) && allUnloaded(t,AreaId::WorcesterCommon) && allUnloaded(t,AreaId::Canal),"entering the lobby unloads every street area");
  require(allUnloaded(t,AreaId::TechnocopiaResearch),"the research floor stays unloaded from the lobby");
  require(t.takeElevator(kAll),"the elevator reaches the research floor");
  require(loadedIn(t,AreaId::TechnocopiaResearch)==3,"the research floor keeps three loaded chunks");
  require(allUnloaded(t,AreaId::TechnocopiaLobby),"the elevator unloads the lobby behind the party");
 }
 std::cout<<"seamless loading checks="<<checks<<" PASS; detail slots=2, neighbour pitch 16x21.56, interiors unloaded\n";
}
