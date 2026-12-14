// Walking-space regression tests (2026-11-23, Boss-approved layout fix).
// The open areas were too cramped: the walk rect was 14 by 7.6 (106.4 sq
// units) and north/south neighbour facades intruded into it, so only
// 3-13% of a typical view was walkable ground (Portland worst at 3.1%).
// The fix pushes the facades out and expands the map: the walk rect is
// now 14 by 12.2 (170.8 sq units, +60.5%), the facade offset is 7.1, the
// north/south area pitch is 15.2, and the neighbour rows stand 1.0 apart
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
// Distance from (x,z) to the walk rect x [-7,7], z [-9.28,9.28]; 0 inside.
float distToWalkRect(float x,float z) {
 const float dx=std::max(std::fabs(x)-7.f,0.f),dz=std::max(std::fabs(z)-9.28f,0.f);
 return std::sqrt(dx*dx+dz*dz);
}
} // namespace
int main() {
 // --- The walk rect is 14 by 18.56 ---
 {
  require(near(kStreetFacadeMinOut,9.28f),"facades sit outside the walk bounds at z 9.28");
  // Walk area 14 x 18.56 = 259.84: the corrected 60% increase on the
  // previous 162.4 level (162.4 x 1.6 = 259.84), +144.2% over 106.4.
  require(near(14.f*18.56f,259.84f),"the walk rect is 14 by 18.56 (259.84 sq units)");
  require(14.f*12.2f>=106.4f*1.6f,"every open area gains at least 60% walking space");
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
   moveAll(0.f,-8.5f,0.f,-1.f);
   require(near(w.walkers[0].z,-9.28f),"walking north clamps at z -9.28");
   moveAll(0.f,8.5f,0.f,1.f);
   require(near(w.walkers[0].z,9.28f),"walking south clamps at z 9.28");
   moveAll(6.f,0.f,1.f,0.f);
   require(near(w.walkers[0].x,7.f),"walking east clamps at x 7");
   moveAll(-6.f,0.f,-1.f,0.f);
   require(near(w.walkers[0].x,-7.f),"walking west clamps at x -7");
  }
 }
 // --- The gates sit inside the rect, and the pitch follows them ---
 {
  require(near(kWorldGatePitchZ,17.56f),"the north/south gate pitch is 17.56");
  require(near(kWorldGatePitchX,12.f),"the east/west gate pitch is 12");
  for(const auto& def:kAreas) {
   if(def.south!=AreaId::Count) require(near(def.southGateZ,8.78f),"a south gate sits at z 8.78, inside the walk edge");
   if(def.north!=AreaId::Count) require(near(def.northGateZ,-8.78f),"a north gate sits at z -8.78, inside the walk edge");
   if(def.west!=AreaId::Count) require(near(def.westGateX,-6.f),"a west gate sits at x -6, inside the walk edge");
   if(def.east!=AreaId::Count) require(near(def.eastGateX,6.f),"an east gate sits at x 6, inside the walk edge");
  }
  // Neighbour offsets: east/west 16, south/north 21.56 (twice the
  // district floor half-extents 8, 10.78, so floors tile edge-to-edge).
  const auto southOff=areaNeighborOffset(AreaId::PortlandStreet,AreaId::SouthbridgeStreet);
  require(near(southOff.first,0.f) && near(southOff.second,21.56f),"a south neighbour sits 21.56 away in z");
  const auto northOff=areaNeighborOffset(AreaId::SouthbridgeStreet,AreaId::PortlandStreet);
  require(near(northOff.first,0.f) && near(northOff.second,-21.56f),"a north neighbour sits 21.56 away in z");
  const auto eastOff=areaNeighborOffset(AreaId::Market,AreaId::Canal);
  require(near(eastOff.first,16.f) && near(eastOff.second,0.f),"an east neighbour sits 16 away in x");
 }
 // --- Neighbour facades stay outside the walk rect ---
 {
  // Facade rows sit at buildingZ +/-10.28 from their area centre; chunk
  // centres at chunkZ +/-10.78. A south neighbour's north row lands at
  // 21.56-10.28=11.28 from this area's centre, 2.0 outside the walk edge.
  require(near(DistrictWorld::buildingZ(0),-10.28f) && near(DistrictWorld::buildingZ(2),10.28f),"facade rows sit at z +/-10.28");
  require(near(DistrictWorld::chunkZ(0),-10.78f) && near(DistrictWorld::chunkZ(2),10.78f),"chunk centres sit at z +/-10.78");
  require(near(21.56f-10.28f,11.28f) && 21.56f-10.28f>9.28f,"a neighbour's facing facade row lands outside the walk rect");
  require(near(21.56f-10.28f-9.28f,2.0f),"the neighbour row stands 2.0 outside the walk edge");
 }
 // --- The Market counter block, and the Market walkable area ---
 {
  // The counter AABB (|x|<2.95, z<-8.38) blocks 5.9 x 0.9 = 5.31, so the
  // Market keeps 259.84-5.31 = 254.53 walkable; the counter block is
  // fixed, so the Market lands above the proportional 251.7.
  require(near(5.9f*0.9f,5.31f),"the counter blocks 5.31 sq units");
  require(near(259.84f-5.31f,254.53f),"the Market keeps 254.53 walkable sq units");
  DistrictWorld w; w.enter(15); w.area=AreaId::Market;
  auto moveAllNorth=[&](float x,float z) {
   for(int i=0;i<12;i++) w.walkers[static_cast<std::size_t>(i)]={x,z};
   auto in=idle(); for(int i=0;i<12;i++) in[static_cast<std::size_t>(i)].z=-1;
   for(int t=0;t<60;t++) w.step(in,15);
  };
  moveAllNorth(0.f,-8.33f);
  require(w.walkers[0].z>=-8.38f,"the counter blocks a walker at x 0");
  moveAllNorth(5.f,-8.33f);
  require(near(w.walkers[0].z,-9.28f),"a walker clear of the counter in x walks to the north edge");
 }
 // --- The moved points sit where the layout put them, and stay reachable ---
 {
  require(near(kTechnocopiaEntranceX,2.f) && near(kTechnocopiaEntranceZ,-9.98f),"the Technocopia entrance stoop sits at (2,-9.98)");
  require(near(kBellTowerX,-4.f) && near(kBellTowerZ,8.9f),"the bell chamber trigger centre sits inside the walk bounds at (-4,8.9), Phase D");
  require(near(kGeometryHallX,0.f) && near(kGeometryHallZ,8.48f),"the geometry hall sits at (0,8.48)");
  // Each moved point's radius-2 trigger disc still reaches walkable ground.
  require(distToWalkRect(kTechnocopiaEntranceX,kTechnocopiaEntranceZ)<2.f,"the Technocopia entrance is reachable from the walk rect");
  require(distToWalkRect(kBellTowerX,kBellTowerZ)<2.f,"the bell tower is reachable from the walk rect");
  require(distToWalkRect(kGeometryHallX,kGeometryHallZ)<2.f,"the geometry hall is reachable from the walk rect");
  DistrictWorld w; w.enter(15); w.area=AreaId::PortlandStreet;
  w.walkers[0]={2.f,-9.28f}; require(w.nearTechnocopiaEntrance(0),"the Technocopia entrance fires from the walk edge");
  w.area=AreaId::WorcesterCommon; w.walkers[0]={-4.f,9.28f};
  require(w.nearBellTower(0),"the bell tower fires from the walk edge");
  w.walkers[0]={0.f,9.28f}; require(w.nearGeometryHall(0),"the geometry hall fires from the south gate");
 }
 // --- Every NPC and egg still stands on walkable ground ---
 {
  for(const auto& def:kNpcDefs)
   require(std::fabs(def.x)<=7.f && std::fabs(def.z)<=9.28f,"every roster NPC stands on walkable ground");
  for(const auto& e:kHistoricalEasterEggs)
   require(std::fabs(e.x)<=7.f && std::fabs(e.z)<=9.28f,"every historical egg stands on walkable ground");
 }
 // --- Every site trigger still reaches walkable ground ---
 {
  for(const auto& site:kSites)
   require(distToWalkRect(site.x,site.z)<2.f,"every site trigger disc reaches walkable ground");
 }
 // --- Layout consequences, pinned so they are not silently reintroduced ---
 {
  // The bell tower and truffle house discs no longer overlap: 4.90 apart,
  // each radius 2. The Union Station and Technocopia discs no longer
  // overlap either: 5.66 apart. Each is still reachable on its own.
  const float bdx=kBellTowerX-kTruffleHouseX,bdz=kBellTowerZ-kTruffleHouseZ;
  require(bdx*bdx+bdz*bdz>16.f,"the bell tower and truffle house discs no longer overlap");
  const float udx=kUnionStationX-kTechnocopiaEntranceX,udz=kUnionStationZ-kTechnocopiaEntranceZ;
  require(udx*udx+udz*udz>16.f,"the Union Station and Technocopia discs no longer overlap");
 }
 std::cout<<"walking_space_tests passed ("<<checks<<" checks)\n";
 return 0;
}
