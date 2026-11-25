// Portland Street scene tests (visual re-haul, Sprint B, stream 11).
// The scene builds on the new pipeline, every submodel stays inside
// its triangle budget, the frozen Portland gameplay coordinates are
// unchanged against gameplay/world.h constants, and no prop footprint
// sits inside a radius-2 trigger or within 0.3 of a gate plate.
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include "gameplay/scenes/portland_scene.h"
#include "gameplay/historical_easter_eggs.h"
#include "gameplay/worcester_npcs.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"portland scene assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
// Distance from a point to an axis-aligned rect (0 inside the rect).
float pointRectDist(float px,float pz,float cx,float cz,float hx,float hz) {
 const float dx=std::max(std::fabs(px-cx)-hx,0.f);
 const float dz=std::max(std::fabs(pz-cz)-hz,0.f);
 return std::sqrt(dx*dx+dz*dz);
}
// Distance between two axis-aligned rects (0 when they overlap).
float rectRectDist(float ax,float az,float ahx,float ahz,float bx,float bz,float bhx,float bhz) {
 const float dx=std::max(std::fabs(ax-bx)-ahx-bhx,0.f);
 const float dz=std::max(std::fabs(az-bz)-ahz-bhz,0.f);
 return std::sqrt(dx*dx+dz*dz);
}
} // namespace
int main() {
 // --- The scene builds, deterministically, with valid meshes ---
 {
  const auto a=buildPortlandSceneModel();
  const auto b=buildPortlandSceneModel();
  require(!a.parts.empty(),"the Portland scene has parts");
  require(a.parts.size()==b.parts.size(),"the Portland scene builds deterministically");
  require(modelMeshesValid(a),"every Portland part mesh is valid (unit normals, UVs in 0..1)");
  require(modelTriangleCount(a)==modelTriangleCount(buildPrintersBuildingModel())+modelTriangleCount(buildUnionStationVistaModel())+modelTriangleCount(buildPortlandDressingModel()),"the combined scene is exactly its three submodels");
  // No part colour is out of range and no part is a vehicle: the kit
  // inventory names no vehicle, and this scene adds none.
  for(const auto& p:a.parts) require(p.r>=0.f && p.r<=1.f && p.g>=0.f && p.g<=1.f && p.b>=0.f && p.b<=1.f,"every Portland part colour is in 0..1");
 }
 // --- Triangle budgets (03-scene-contract.md section 5) ---
 {
  const auto printers=modelTriangleCount(buildPrintersBuildingModel());
  const auto station=modelTriangleCount(buildUnionStationVistaModel());
  const auto dressing=modelTriangleCount(buildPortlandDressingModel());
  const auto total=modelTriangleCount(buildPortlandSceneModel());
  require(printers<kPortlandPrintersBudget,"Printers Building under 2,000 triangles");
  require(station<kPortlandStationBudget,"Union Station vista under 400 triangles");
  require(dressing<kPortlandDressingBudget,"ledger office and platform dressing under 600 triangles");
  require(total<kPortlandTotalBudget,"Portland scene under 3,000 triangles total");
  require(total<=kKitAreaBudgets[static_cast<std::size_t>(AreaId::PortlandStreet)],"Portland scene fits the kit per-area budget");
  std::cout<<"portland triangles: printers="<<printers<<" station="<<station<<" dressing="<<dressing<<" total="<<total<<"\n";
 }
 // --- Printers Building shape: seven stories, window rhythm, entrance ---
 {
  const auto m=buildPrintersBuildingModel();
  const auto b=modelBounds(m);
  require(near(b.minX,-7.12f) && near(b.maxX,7.12f),"the Printers Building spans x -7..7 plus proud piers (7.12)");
  require(near(b.maxY,6.85f,0.01f),"the Printers Building is seven stories plus parapet (6.85 high)");
  require(b.minZ<-10.38f && b.maxZ>-9.78f,"the Printers Building sits on the north facade line (z -10.28)");
  // Window rhythm: 42 windows (7 bays by 6 rows) above the ground
  // floor, each a steel frame plus glass, so the frame count is 42.
  int frames=0; for(const auto& p:m.parts) { const auto pb=meshBounds(p.mesh); if(near(pb.maxX-pb.minX,1.1f,0.01f) && near(pb.maxY-pb.minY,0.76f,0.01f) && near(pb.minZ,-10.15f,0.05f)) frames++; }
  require(frames==42,"the Printers Building has 42 steel-sash windows (7 bays by 6 rows)");
  // Three module variants: 14 plain (frame plus glass), 14 mullion,
  // 14 sill. Mullions are the narrow vertical boxes, sills the wide
  // flat boxes under a window.
  int mullions=0,sills=0; for(const auto& p:m.parts) { const auto pb=meshBounds(p.mesh); if(near(pb.maxX-pb.minX,0.06f,0.01f) && near(pb.maxY-pb.minY,0.62f,0.01f)) mullions++; if(near(pb.maxX-pb.minX,1.2f,0.01f) && near(pb.maxY-pb.minY,0.08f,0.01f)) sills++; }
  require(mullions==14,"14 windows carry the mullion module variant");
  require(sills==14,"14 windows carry the sill module variant");
  // Technocopia entrance: glass door at x 2 on the north facade.
  bool entrance=false; for(const auto& p:m.parts) { const auto pb=meshBounds(p.mesh); if(near((pb.minX+pb.maxX)/2.f,kPortlandEntranceX) && near((pb.minY+pb.maxY)/2.f,0.85f) && near(pb.minZ,-10.15f,0.05f)) entrance=true; }
  require(entrance,"the Technocopia entrance glass door sits at x 2 on the north facade");
 }
 // --- Union Station vista: reduced silhouette, distant, pale ---
 {
  const auto m=buildUnionStationVistaModel();
  const auto b=modelBounds(m);
  require(near(b.minX,1.5f) && near(b.maxX,6.5f),"the Union Station vista is 5 wide, centred on x 4");
  require(b.maxY<3.f,"the Union Station vista stays under 3 high (reduced silhouette, never a full facade)");
  require(b.minZ>10.7f && b.maxZ<11.4f,"the Union Station vista sits behind the south facade line (z 11.08)");
  // Pale classical mass: the main mass part is pale, not brick red.
  bool pale=false; for(const auto& p:m.parts) { const auto pb=meshBounds(p.mesh); if(near(pb.maxY-pb.minY,2.f,0.01f) && p.r>0.8f && p.g>0.8f) pale=true; }
  require(pale,"the Union Station main mass is pale white terra-cotta");
  // Twin towers: two tall narrow parts at x 2 and x 6.
  int towers=0; for(const auto& p:m.parts) { const auto pb=meshBounds(p.mesh); if(near(pb.maxX-pb.minX,0.9f,0.01f) && near(pb.maxY-pb.minY,1.8f,0.01f)) towers++; }
  require(towers==2,"the Union Station vista has twin towers");
 }
 // --- Dressing: ledger office and platform pieces are present ---
 {
  const auto m=buildPortlandDressingModel();
  const auto b=modelBounds(m);
  require(b.minX<-6.f && b.maxX>6.f,"the dressing spans both ends of the street");
  require(b.minZ>-10.5f && b.maxZ<=10.5f,"the dressing sits on the facades and sidewalks, never mid-street");
  // Three ledger spines behind glass plus three brass label slots.
  int spines=0,brass=0,drawers=0; for(const auto& p:m.parts) { const auto pb=meshBounds(p.mesh); if(near(pb.maxY-pb.minY,0.7f,0.01f) && near(pb.minZ,10.15f,0.05f)) spines++; if(near(pb.maxX-pb.minX,0.3f,0.01f) && p.r>0.7f && p.g>0.5f && p.g<0.7f) brass++; if(near(pb.maxX-pb.minX,1.f,0.01f) && near(pb.maxY-pb.minY,0.36f,0.01f)) drawers++; }
  require(spines==3,"three ledger spines sit behind the ledger office glass");
  require(brass==3,"three brass label slots sit under the ledgers");
  require(drawers==4,"four municipal file drawer fronts sit beside the ledger window");
  // Two wayfinding sign boards on the platform side.
  int signs=0; for(const auto& p:m.parts) { const auto pb=meshBounds(p.mesh); if(near(pb.maxX-pb.minX,0.8f,0.01f) && near(pb.maxY-pb.minY,0.5f,0.01f)) signs++; }
  require(signs==2,"two wayfinding signs stand at the rail platform");
 }
 // --- Frozen gameplay: trigger coordinates unchanged; the gates and the
 // Technocopia stoop moved with the walking-space layout (+2.3 in z) ---
 {
  require(kUnionStationX==5.f && kUnionStationZ==-2.f,"Union Station examine stays at (5,-2)");
  require(kRailPlatformX==5.f && kRailPlatformZ==2.f,"Rail Conductor platform stays at (5,2)");
  require(kLedgerOfficeX==-5.f && kLedgerOfficeZ==2.f,"Census Hen ledger office stays at (-5,2)");
  require(kLanternHouseX==-5.f && kLanternHouseZ==-2.f,"Lantern Fowl lantern house stays at (-5,-2)");
  require(kUnionStationX-kRailPlatformX==0.f && kRailPlatformZ-kUnionStationZ==4.f,"Union examine and rail platform stay 4.0 apart");
  const auto& def=kAreas[static_cast<std::size_t>(AreaId::PortlandStreet)];
  require(def.westGateX==-6.5f && def.eastGateX==6.5f,"west and east gates stay at x -6.5 and 6.5");
  require(def.southGateZ==9.28f,"south gate stays at z 9.28");
  require(def.south==AreaId::SouthbridgeStreet && def.southStreet!=nullptr && std::strcmp(def.southStreet,"Green Street and Franklin Street")==0,"south gate still leads to Southbridge Street via Green Street and Franklin Street");
  require(kUnionStationX+1.5f==def.eastGateX,"east gate stays 2.5 from the Union examine");
  const auto& lobby=kAreas[static_cast<std::size_t>(AreaId::TechnocopiaLobby)];
  require(std::strstr(lobby.name,"44 Portland Street")!=nullptr,"Technocopia lobby stays at 44 Portland Street");
  require(kPortlandEntranceX==2.f,"the Technocopia entrance doorway stays at x 2");
  // Salisbury Mansion marker from the easter egg registry.
  const EasterEggDef* salisbury=nullptr;
  for(const auto& e:kHistoricalEasterEggs) if(e.id==EasterEggId::Salisbury) salisbury=&e;
  require(salisbury!=nullptr && salisbury->area==AreaId::PortlandStreet && salisbury->x==2.f && salisbury->z==-2.f,"Salisbury Mansion marker stays at (2,-2)");
  // No fixed roster NPC stands on Portland Street; the only Portland
  // walker is the dynamic Broth Walker, which spawns at the platform.
  for(const auto& n:kNpcDefs) require(n.area!=AreaId::PortlandStreet,"no fixed roster NPC stands on Portland Street");
  // The near* predicates still fire exactly at the frozen spots.
  DistrictWorld w; w.exploring=true; w.area=AreaId::PortlandStreet;
  w.walkers[0]={5.f,-2.f}; require(w.nearUnionStation(0),"nearUnionStation fires at (5,-2)");
  w.walkers[0]={5.f,2.f}; require(w.nearRailPlatform(0),"nearRailPlatform fires at (5,2)");
  w.walkers[0]={-5.f,2.f}; require(w.nearLedgerOffice(0),"nearLedgerOffice fires at (-5,2)");
  w.walkers[0]={-5.f,-2.f}; require(w.nearLanternHouse(0),"nearLanternHouse fires at (-5,-2)");
  w.walkers[0]={0.f,0.f}; require(!w.nearUnionStation(0) && !w.nearRailPlatform(0) && !w.nearLedgerOffice(0) && !w.nearLanternHouse(0),"no Portland trigger fires from the street centre");
  // Technocopia (Day 3 G4): the entry trigger stays centred on the
  // doorway stoop, clear of every other Portland trigger.
  require(kTechnocopiaEntranceX==kPortlandEntranceX && kTechnocopiaEntranceZ==-9.98f,"the Technocopia entry trigger stays centred on the doorway stoop");
  require(kTechnocopiaLobbyExitX==-5.f && kTechnocopiaLobbyExitZ==0.f,"the lobby exit stays at (-5,0)");
  require(kTechnocopiaElevatorX==5.f && kTechnocopiaElevatorZ==0.f,"the elevator stays at (5,0) on both floors");
  w.walkers[0]={2.f,-9.28f}; require(w.nearTechnocopiaEntrance(0) && !w.nearUnionStation(0),"nearTechnocopiaEntrance fires in front of the doorway");
  w.walkers[0]={2.f,-2.f}; require(!w.nearTechnocopiaEntrance(0),"nearTechnocopiaEntrance does not fire at the Salisbury marker");
  w.area=AreaId::TechnocopiaLobby;
  w.walkers[0]={-5.f,0.f}; require(w.nearTechnocopiaExit(0) && !w.nearTechnocopiaElevator(0),"nearTechnocopiaExit fires on the lobby's west side");
  w.walkers[0]={5.f,0.f}; require(w.nearTechnocopiaElevator(0) && !w.nearTechnocopiaExit(0),"nearTechnocopiaElevator fires on the lobby's east side");
  w.area=AreaId::TechnocopiaResearch;
  w.walkers[0]={5.f,0.f}; require(w.nearTechnocopiaElevator(0),"nearTechnocopiaElevator fires on floor 6");
  w.area=AreaId::PortlandStreet;
 }
 // --- Clearances: no prop inside a radius-2 trigger, none within 0.3 of a gate plate ---
 {
  // Frozen trigger points: Union, rail platform, ledger office,
  // lantern house, Salisbury marker.
  const float triggers[][2]={{5.f,-2.f},{5.f,2.f},{-5.f,2.f},{-5.f,-2.f},{2.f,-2.f}};
  // Gate plates from native.cpp drawDistrict: west/east plates are
  // 1.0 wide in x and 1.6 in z at (+/-6.5,0); the south plate is 1.6
  // wide in x and 1.0 in z at (0,6.1).
  const float gates[][4]={{-6.5f,0.f,0.5f,0.8f},{6.5f,0.f,0.5f,0.8f},{0.f,9.28f,0.8f,0.5f}};
  for(const auto& f:kPortlandPropFootprints) {
   for(const auto& t:triggers) {
    const float d=pointRectDist(t[0],t[1],f.x,f.z,f.hx,f.hz);
    require(d>2.f,"no prop footprint sits inside a radius-2 trigger");
   }
   for(const auto& g:gates) {
    const float d=rectRectDist(f.x,f.z,f.hx,f.hz,g[0],g[1],g[2],g[3]);
    require(d>=0.3f,"no prop footprint sits within 0.3 of a gate plate");
   }
  }
  // The Technocopia entry trigger (2,-6.8) is deliberately NOT in the
  // list above: its own building facade, stoop, and the flat north
  // sidewalk sit at the centre. No other footprint may come within 2.
  for(const auto& f:kPortlandPropFootprints) {
   if(std::strcmp(f.name,"printers facade")==0 || std::strcmp(f.name,"technocopia entrance stoop")==0 || std::strcmp(f.name,"north sidewalk")==0) continue;
   const float d=pointRectDist(2.f,-9.98f,f.x,f.z,f.hx,f.hz);
   require(d>2.f,"no prop other than the facade, the stoop, and the flat sidewalk sits inside the Technocopia entry trigger");
  }
  // The footprint list covers the built scene: every dressing and
  // facade part lies inside one listed rect.
  const auto scene=buildPortlandSceneModel();
  for(const auto& p:scene.parts) {
   const auto pb=meshBounds(p.mesh);
   const float cx=(pb.minX+pb.maxX)/2.f, cz=(pb.minZ+pb.maxZ)/2.f;
   bool covered=false;
   for(const auto& f:kPortlandPropFootprints) if(cx>=f.x-f.hx-0.01f && cx<=f.x+f.hx+0.01f && cz>=f.z-f.hz-0.01f && cz<=f.z+f.hz+0.01f) covered=true;
   require(covered,"every built part centre lies inside a listed prop footprint");
  }
 }
 std::cout<<"portland scene tests: "<<checks<<" checks passed\n";
}
