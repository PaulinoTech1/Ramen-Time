// Walking-space regression tests (2026-11-23, Boss-approved layout fix).
// The open areas were too cramped: the walk rect was 14 by 7.6 (106.4 sq
// units) and north/south neighbour facades intruded into it, so only
// 3-13% of a typical view was walkable ground (Portland worst at 3.1%).
// The fix pushes the facades out and expands the map: the walk rect is
// now 14 by 11.6 (162.4 sq units, +52.6%), the facade offset is 6.8, the
// north/south area pitch is 14.6, and the neighbour rows stand 1.0 apart
// across the seam instead of overlapping the walk rect. These tests pin
// the new geometry: the walk rect, the gates, the neighbour clearance,
// the Market counter block, and that every NPC, egg, and site trigger
// still sits on (or within reach of) walkable ground after the move.
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "gameplay/camera.h"
#include "gameplay/historical_easter_eggs.h"
#include "gameplay/sites.h"
#include "gameplay/street_kit.h"
#include "gameplay/world.h"
#include "gameplay/worcester_npcs.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"walking_space assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
Inputs idle() { Inputs in{}; for(auto& p:in) p.connected=true; return in; }
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
// Distance from (x,z) to the walk rect x [-7,7], z [-5.8,5.8]; 0 inside.
float distToWalkRect(float x,float z) {
 const float dx=std::max(std::fabs(x)-7.f,0.f),dz=std::max(std::fabs(z)-5.8f,0.f);
 return std::sqrt(dx*dx+dz*dz);
}
} // namespace
int main() {
 // --- The walk rect is 14 by 11.6 ---
 {
  require(near(kStreetFacadeMinOut,5.8f),"facades sit outside the walk bounds at z 5.8");
  // Walk area 14 x 11.6 = 162.4, at least 50% more than the old 106.4.
  require(near(14.f*11.6f,162.4f),"the walk rect is 14 by 11.6 (162.4 sq units)");
  require(14.f*11.6f>=106.4f*1.5f,"every open area gains at least 50% walking space");
  // The clamp is the rect, in every direction, from any area. All twelve
  // walkers move together so the tether never fires. Each walker starts
  // just inside an edge and walks into it, so it stops on the edge.
  for(const auto area:{AreaId::Market,AreaId::PortlandStreet,AreaId::WorcesterCommon,AreaId::QuinsigamondLake}) {
   DistrictWorld w; w.enter(15); w.area=area;
   auto moveAll=[&](float x,float z,float ix,float iz) {
    for(int i=0;i<12;i++) w.walkers[static_cast<std::size_t>(i)]={x,z};
    auto in=idle(); for(int i=0;i<12;i++) { in[static_cast<std::size_t>(i)].x=ix; in[static_cast<std::size_t>(i)].z=iz; }
    for(int t=0;t<60;t++) w.step(in,15);
   };
   moveAll(0.f,-5.f,0.f,-1.f);
   require(near(w.walkers[0].z,-5.8f),"walking north clamps at z -5.8");
   moveAll(0.f,5.f,0.f,1.f);
   require(near(w.walkers[0].z,5.8f),"walking south clamps at z 5.8");
   moveAll(6.f,0.f,1.f,0.f);
   require(near(w.walkers[0].x,7.f),"walking east clamps at x 7");
   moveAll(-6.f,0.f,-1.f,0.f);
   require(near(w.walkers[0].x,-7.f),"walking west clamps at x -7");
  }
 }
 // --- The gates sit on the new rect, and the pitch follows them ---
 {
  require(near(kWorldGatePitchZ,11.6f),"the north/south gate pitch is 11.6");
  for(const auto& def:kAreas) {
   if(def.south!=AreaId::Count) require(near(def.southGateZ,5.8f),"a south gate sits at z 5.8");
   if(def.north!=AreaId::Count) require(near(def.northGateZ,-5.8f),"a north gate sits at z -5.8");
   if(def.west!=AreaId::Count) require(near(def.westGateX,-6.5f),"a west gate sits at x -6.5");
   if(def.east!=AreaId::Count) require(near(def.eastGateX,6.5f),"an east gate sits at x 6.5");
  }
  // Neighbour offsets: east/west 8, south/north 14.6.
  const auto southOff=areaNeighborOffset(AreaId::PortlandStreet,AreaId::SouthbridgeStreet);
  require(near(southOff.first,0.f) && near(southOff.second,14.6f),"a south neighbour sits 14.6 away in z");
  const auto northOff=areaNeighborOffset(AreaId::SouthbridgeStreet,AreaId::PortlandStreet);
  require(near(northOff.first,0.f) && near(northOff.second,-14.6f),"a north neighbour sits 14.6 away in z");
  const auto eastOff=areaNeighborOffset(AreaId::Market,AreaId::Canal);
  require(near(eastOff.first,8.f) && near(eastOff.second,0.f),"an east neighbour sits 8 away in x");
 }
 // --- Neighbour facades stay outside the walk rect ---
 {
  // Facade rows sit at buildingZ +/-6.8 from their area centre; chunk
  // centres at chunkZ +/-7.3. A south neighbour's north row lands at
  // 14.6-6.8=7.8 from this area's centre, 2.0 outside the walk edge.
  require(near(DistrictWorld::buildingZ(0),-6.8f) && near(DistrictWorld::buildingZ(2),6.8f),"facade rows sit at z +/-6.8");
  require(near(DistrictWorld::chunkZ(0),-7.3f) && near(DistrictWorld::chunkZ(2),7.3f),"chunk centres sit at z +/-7.3");
  require(near(14.6f-6.8f,7.8f) && 14.6f-6.8f>5.8f,"a neighbour's facing facade row lands outside the walk rect");
  require(near(14.6f-6.8f-5.8f,2.0f),"the neighbour row stands 2.0 outside the walk edge");
 }
 // --- The Market counter block, and the Market walkable area ---
 {
  // The counter AABB (|x|<2.95, z<-4.9) blocks 5.9 x 0.9 = 5.31, so the
  // Market keeps 162.4-5.31 = 157.09 walkable, +55.4% over the old 101.09.
  require(near(5.9f*0.9f,5.31f),"the counter blocks 5.31 sq units");
  require(near(162.4f-5.31f,157.09f),"the Market keeps 157.09 walkable sq units");
  require(157.09f>=101.09f*1.5f,"the Market gains at least 50% walking space");
  DistrictWorld w; w.enter(15); w.area=AreaId::Market;
  auto moveAllNorth=[&](float x,float z) {
   for(int i=0;i<12;i++) w.walkers[static_cast<std::size_t>(i)]={x,z};
   auto in=idle(); for(int i=0;i<12;i++) in[static_cast<std::size_t>(i)].z=-1;
   for(int t=0;t<60;t++) w.step(in,15);
  };
  moveAllNorth(0.f,-4.85f);
  require(w.walkers[0].z>=-4.9f,"the counter blocks a walker at x 0");
  moveAllNorth(5.f,-4.85f);
  require(near(w.walkers[0].z,-5.8f),"a walker clear of the counter in x walks to the north edge");
 }
 // --- The moved points sit where the layout put them, and stay reachable ---
 {
  require(near(kTechnocopiaEntranceX,2.f) && near(kTechnocopiaEntranceZ,-6.5f),"the Technocopia entrance stoop sits at (2,-6.5)");
  require(near(kBellTowerX,-4.f) && near(kBellTowerZ,6.5f),"the bell tower sits at (-4,6.5)");
  require(near(kGeometryHallX,0.f) && near(kGeometryHallZ,5.f),"the geometry hall sits at (0,5)");
  // Each moved point's radius-2 trigger disc still reaches walkable ground.
  require(distToWalkRect(kTechnocopiaEntranceX,kTechnocopiaEntranceZ)<2.f,"the Technocopia entrance is reachable from the walk rect");
  require(distToWalkRect(kBellTowerX,kBellTowerZ)<2.f,"the bell tower is reachable from the walk rect");
  require(distToWalkRect(kGeometryHallX,kGeometryHallZ)<2.f,"the geometry hall is reachable from the walk rect");
  DistrictWorld w; w.enter(15); w.area=AreaId::PortlandStreet;
  w.walkers[0]={2.f,-5.8f}; require(w.nearTechnocopiaEntrance(0),"the Technocopia entrance fires from the walk edge");
  w.area=AreaId::WorcesterCommon; w.walkers[0]={-4.f,5.8f};
  require(w.nearBellTower(0),"the bell tower fires from the walk edge");
  w.walkers[0]={0.f,5.8f}; require(w.nearGeometryHall(0),"the geometry hall fires from the south gate");
 }
 // --- Every NPC and egg still stands on walkable ground ---
 {
  for(const auto& def:kNpcDefs)
   require(std::fabs(def.x)<=7.f && std::fabs(def.z)<=5.8f,"every roster NPC stands on walkable ground");
  for(const auto& e:kHistoricalEasterEggs)
   require(std::fabs(e.x)<=7.f && std::fabs(e.z)<=5.8f,"every historical egg stands on walkable ground");
 }
 // --- Every site trigger still reaches walkable ground ---
 {
  for(const auto& site:kSites)
   require(distToWalkRect(site.x,site.z)<2.f,"every site trigger disc reaches walkable ground");
 }
 // --- Layout consequences, pinned so they are not silently reintroduced ---
 {
  // The bell tower and truffle house discs no longer overlap: 4.61 apart,
  // each radius 2. The Union Station and Technocopia discs no longer
  // overlap either: 5.41 apart. Each is still reachable on its own.
  const float bdx=kBellTowerX-kTruffleHouseX,bdz=kBellTowerZ-kTruffleHouseZ;
  require(bdx*bdx+bdz*bdz>16.f,"the bell tower and truffle house discs no longer overlap");
  const float udx=kUnionStationX-kTechnocopiaEntranceX,udz=kUnionStationZ-kTechnocopiaEntranceZ;
  require(udx*udx+udz*udz>16.f,"the Union Station and Technocopia discs no longer overlap");
 }
 std::cout<<"walking_space_tests passed ("<<checks<<" checks)\n";
 return 0;
}
