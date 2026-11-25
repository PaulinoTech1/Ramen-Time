// Technocopia scene tests (visual re-haul, Sprint B, P1, worker w14).
// The lobby and floor 6 interiors: both scenes build, triangle and part
// counts stay inside the 03-scene-contract.md budgets, the frozen
// trigger coordinates from gameplay/world.h are unchanged, trigger
// paths stay clear of props, sight-line heights are respected, and no
// prop sits inside a radius-2 trigger.
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#include "../gameplay/scenes/technocopia_scene.h"
#include "../gameplay/world.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"technocopia_scene assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
bool modelIdentical(const Model& a,const Model& b) {
 if(a.parts.size()!=b.parts.size()) return false;
 for(std::size_t i=0;i<a.parts.size();i++) {
  if(a.parts[i].mesh.vertices.size()!=b.parts[i].mesh.vertices.size()) return false;
  for(std::size_t k=0;k<a.parts[i].mesh.vertices.size();k++) {
   const auto& x=a.parts[i].mesh.vertices[k]; const auto& y=b.parts[i].mesh.vertices[k];
   if(x.x!=y.x || x.y!=y.y || x.z!=y.z || x.u!=y.u || x.v!=y.v) return false;
  }
 }
 return true;
}
float centreX(const Mesh& mesh) { const auto b=meshBounds(mesh); return (b.minX+b.maxX)/2; }
float centreZ(const Mesh& mesh) { const auto b=meshBounds(mesh); return (b.minZ+b.maxZ)/2; }
bool hasPartAt(const Model& m,float cx,float cz) {
 for(const auto& p:m.parts) if(near(centreX(p.mesh),cx) && near(centreZ(p.mesh),cz)) return true;
 return false;
}
// Every tabletop prop in a station model: a part whose base rests on
// the bench top (minY about 1.0) inside the bench footprint must rise
// at most 0.25 above it. The shelf and pegboard sit behind the bench
// back edge, so their centres fall outside the footprint band.
void checkTabletopProps(const Model& m,const char* what) {
 for(const auto& p:m.parts) {
  const auto b=meshBounds(p.mesh);
  const float cz=centreZ(p.mesh);
  if(b.minY>=0.99f && cz>=-3.4f && cz<=-2.6f) require(b.maxY<=1.251f,what);
 }
}
// Every overhead part in a scene model (minY above 2.0) must clear 2.3.
void checkOverhead(const Model& m,const char* what) {
 for(const auto& p:m.parts) {
  const auto b=meshBounds(p.mesh);
  if(b.minY>2.f) require(b.minY>=2.3f-0.001f,what);
 }
}
} // namespace
int main() {
 // --- Frozen triggers, asserted against gameplay/world.h behaviour ---
 {
  // The lobby and research floor have no street gates in world.h.
  const auto& lobbyDef=kAreas[static_cast<std::size_t>(AreaId::TechnocopiaLobby)];
  const auto& floorDef=kAreas[static_cast<std::size_t>(AreaId::TechnocopiaResearch)];
  require(lobbyDef.west==AreaId::Count && lobbyDef.east==AreaId::Count && lobbyDef.south==AreaId::Count && lobbyDef.north==AreaId::Count,"the lobby has no street gates");
  require(floorDef.west==AreaId::Count && floorDef.east==AreaId::Count && floorDef.south==AreaId::Count && floorDef.north==AreaId::Count,"floor 6 has no street gates");
  // Entering the lobby spawns the party on the left; the elevator
  // spawns the party on the right in the destination area.
  DistrictWorld w;
  w.exploring=true; w.area=AreaId::PortlandStreet;
  require(w.scooters[0].mount(true),"a scooter mounts outdoors before entry");
  require(w.enterTechnocopiaLobby(1),"entering the lobby from Portland Street works");
  require(w.area==AreaId::TechnocopiaLobby,"entry lands in the lobby");
  require(near(w.walkers[0].x,-5.f) && near(w.walkers[0].z,-0.6f),"entry spawns the party at x = -5");
  require(near(kTechnocopiaLobbyExitX,w.walkers[0].x) && near(kTechnocopiaLobbyExitZ,w.walkers[0].z,0.61f),"the frozen lobby exit matches the world.h entry spawn");
  require(!w.scooters[0].riding,"scooters auto-dismount on entry; no scooter geometry indoors");
  require(w.takeElevator(1),"the elevator runs from the lobby");
  require(w.area==AreaId::TechnocopiaResearch,"the elevator lands on floor 6");
  require(near(w.walkers[0].x,5.f) && near(w.walkers[0].z,-0.6f),"the elevator spawns the party at x = 5");
  require(near(kTechnocopiaLobbyElevatorX,w.walkers[0].x) && near(kTechnocopiaFloor6ElevatorX,w.walkers[0].x),"the frozen elevator matches the world.h elevator spawn on both floors");
  require(w.takeElevator(1),"the elevator returns from floor 6");
  require(w.area==AreaId::TechnocopiaLobby && near(w.walkers[0].x,5.f),"the return elevator spawns the party at x = 5 in the lobby");
  require(w.exitTechnocopia(1),"exiting the lobby works");
  require(w.area==AreaId::PortlandStreet,"the exit returns to Portland Street");
  require(validWorld(w),"the world stays valid across the lobby and elevator trips");
  // A riding scooter indoors is invalid: validWorld rejects it.
  DistrictWorld indoor;
  indoor.exploring=true; indoor.area=AreaId::TechnocopiaLobby; indoor.visited|=(1u<<5u); indoor.visits[5]=1;
  indoor.scooters[0].riding=true;
  require(!validWorld(indoor),"riding a scooter inside Technocopia is invalid");
  require(near(kTechnocopiaTriggerRadius,2.f),"the trigger radius is the world.h radius 2");
 }
 // --- Both scenes build, are valid, and are deterministic ---
 {
  const auto lobby=buildTechnocopiaLobbyModel();
  const auto floor6=buildTechnocopiaFloor6Model(true);
  require(!lobby.parts.empty() && !floor6.parts.empty(),"both Technocopia scenes build");
  require(modelMeshesValid(lobby),"the lobby model meshes are valid");
  require(modelMeshesValid(floor6),"the floor 6 model meshes are valid");
  require(modelIdentical(lobby,buildTechnocopiaLobbyModel()),"the lobby model is deterministic");
  require(modelIdentical(floor6,buildTechnocopiaFloor6Model(true)),"the floor 6 model is deterministic");
  for(const auto& part:lobby.parts) require(part.textureSlot>=-1 && part.textureSlot<8,"lobby texture slots stay in the atlas");
  for(const auto& part:floor6.parts) require(part.textureSlot>=-1 && part.textureSlot<8,"floor 6 texture slots stay in the atlas");
  // Both scenes stay inside the interior shell (walls at x +/-8.15,
  // z +/-6.4, top at 4.0).
  const auto lb=modelBounds(lobby), fb=modelBounds(floor6);
  require(lb.minX>=-8.15f && lb.maxX<=8.15f && lb.minZ>=-9.58f && lb.maxZ<=9.58f && lb.maxY<=4.05f,"the lobby stays inside its shell");
  require(fb.minX>=-8.15f && fb.maxX<=8.15f && fb.minZ>=-9.58f && fb.maxZ<=9.58f && fb.maxY<=4.05f,"floor 6 stays inside its shell");
  // Recognition anchors: elevator shaft, dark stair-core door, and
  // reception table in the lobby; elevator shaft on floor 6.
  require(hasPartAt(lobby,6.6f,0.f),"the lobby shows the elevator shaft on the right");
  require(hasPartAt(lobby,-7.8f,-2.5f),"the lobby shows the dark stair-core door");
  require(hasPartAt(lobby,0.f,-2.6f),"the lobby shows the reception table");
  require(hasPartAt(floor6,6.6f,0.f),"floor 6 shows the elevator shaft on the right");
 }
 // --- Budgets: lobby, five reusable props, stations, floor 6 total ---
 {
  const auto lobby=buildTechnocopiaLobbyModel();
  require(modelTriangleCount(lobby)<=kTechnocopiaLobbyBudget,"the lobby shell, door kit, and elevator stay under 1,800 triangles");
  require(lobby.parts.size()==51,"the lobby model has 51 parts");
  require(modelTriangleCount(lobby)==612,"the lobby model has 612 triangles");
  std::size_t propTris=0;
  const std::size_t propParts[5]={1,2,2,3,3};
  const std::size_t propTrisExpect[5]={12,24,24,36,36};
  for(int i=0;i<5;i++) {
   const auto prop=buildTechnocopiaLobbyProp(static_cast<LobbyProp>(i));
   require(prop.parts.size()==propParts[i],"each reusable lobby prop has its designed part count");
   require(modelTriangleCount(prop)==propTrisExpect[i],"each reusable lobby prop has its designed triangle count");
   require(modelMeshesValid(prop),"each reusable lobby prop is valid");
   propTris+=modelTriangleCount(prop);
  }
  require(propTris<=kTechnocopiaLobbyPropsBudget,"the five reusable interior props total under 300 triangles");
  require(propTris==132,"the five reusable interior props total 132 triangles");
  const std::size_t highParts[5]={12,11,11,21,15};
  const std::size_t highTris[5]={144,132,144,320,180};
  for(int i=0;i<5;i++) {
   const auto low=buildResearchStationModel(static_cast<ResearchStation>(i),false);
   const auto high=buildResearchStationModel(static_cast<ResearchStation>(i),true);
   require(modelTriangleCount(low)<=kTechnocopiaStationBudget,"a low-detail station stays under 800 triangles");
   require(modelTriangleCount(high)<=kTechnocopiaStationBudget,"a high-detail station stays under 800 triangles");
   require(low.parts.size()==5 && modelTriangleCount(low)==60,"a low-detail station has 5 parts and 60 triangles");
   require(high.parts.size()==highParts[i],"a high-detail station has its designed part count");
   require(modelTriangleCount(high)==highTris[i],"a high-detail station has its designed triangle count");
   require(modelTriangleCount(low)<modelTriangleCount(high),"the high variant adds geometry over the low variant");
   require(modelMeshesValid(low) && modelMeshesValid(high),"both station variants are valid");
   require(modelIdentical(high,buildResearchStationModel(static_cast<ResearchStation>(i),true)),"a station model is deterministic");
  }
  const auto floor6=buildTechnocopiaFloor6Model(true);
  require(modelTriangleCount(floor6)<=kTechnocopiaFloor6Budget,"floor 6 stays under 3,000 triangles cached");
  require(floor6.parts.size()==116,"the floor 6 model has 116 parts");
  require(modelTriangleCount(floor6)==1472,"the floor 6 model has 1,472 triangles");
  const auto floor6Low=buildTechnocopiaFloor6Model(false);
  require(modelTriangleCount(floor6Low)<modelTriangleCount(floor6),"the low-detail floor 6 is lighter than the high-detail floor");
 }
 // --- Station layout: five distinct benches inside the walk bounds ---
 {
  for(int i=0;i<5;i++) {
   require(kTechnocopiaStationNames[i]!=nullptr && *kTechnocopiaStationNames[i]!='\0',"every station has a name");
   require(std::fabs(kTechnocopiaStationX[i])+0.9f<=7.f,"every station bench stays inside the walk bounds");
   if(i>0) require(kTechnocopiaStationX[i]>kTechnocopiaStationX[i-1],"station benches run west to east in contract order");
  }
  require(near(kTechnocopiaStationZ,-3.f),"every station bench sits at z = -3");
  require(near(kTechnocopiaPhPanelX,kTechnocopiaStationX[static_cast<std::size_t>(ResearchStation::Broth)]),"the pH panel is on the broth bench");
  require(near(kTechnocopiaRatioPanelX,kTechnocopiaStationX[static_cast<std::size_t>(ResearchStation::Notebook)]),"the ratio panel is on the notebook bench");
  // The frozen mini-games are untouched: pH target 6.0 to 6.5, ratio
  // success at 70, and the measurement carries its uncertainty in text.
  require(near(PhMiniGame::kTargetMin,6.f) && near(PhMiniGame::kTargetMax,6.5f),"the pH target range is unchanged");
  require(kRatioSuccessThreshold==70,"the ratio success threshold is unchanged");
  PhMiniGame ph; ph.generate(1);
  require(ph.measure(ph.correctIndex).find("+/-")!=std::string::npos,"a pH measurement is a number with uncertainty, never a hue");
 }
 // --- No prop sits inside a radius-2 trigger ---
 {
  float lobbyMin=100.f;
  for(const auto& p:kTechnocopiaLobbyPlacements) {
   lobbyMin=std::min(lobbyMin,technocopiaRectDistance(kTechnocopiaLobbyExitX,kTechnocopiaLobbyExitZ,p));
   lobbyMin=std::min(lobbyMin,technocopiaRectDistance(kTechnocopiaLobbyElevatorX,kTechnocopiaLobbyElevatorZ,p));
  }
  lobbyMin=std::min(lobbyMin,technocopiaRectDistance(kTechnocopiaLobbyExitX,kTechnocopiaLobbyExitZ,kTechnocopiaBulletinPlacement));
  lobbyMin=std::min(lobbyMin,technocopiaRectDistance(kTechnocopiaLobbyElevatorX,kTechnocopiaLobbyElevatorZ,kTechnocopiaBulletinPlacement));
  require(lobbyMin>=2.f,"no lobby prop sits inside a radius-2 trigger");
  require(lobbyMin>=2.5f,"the closest lobby prop clears its trigger by 2.5");
  float floorMin=100.f;
  for(const auto& p:kTechnocopiaFloor6Placements)
   floorMin=std::min(floorMin,technocopiaRectDistance(kTechnocopiaFloor6ElevatorX,kTechnocopiaFloor6ElevatorZ,p));
  require(floorMin>=2.f,"no floor 6 prop sits inside a radius-2 trigger");
  require(floorMin>=2.3f,"the closest floor 6 prop clears the elevator trigger by 2.3");
 }
 // --- Both enter/exit and elevator trigger paths stay clear ---
 {
  for(const auto& p:kTechnocopiaLobbyPlacements) {
   require(!technocopiaIntersectsCorridor(p,kTechnocopiaEntryCorridorMinX,kTechnocopiaEntryCorridorMaxX,kTechnocopiaCorridorHalfZ),"no lobby prop blocks the entry corridor");
   require(!technocopiaIntersectsCorridor(p,kTechnocopiaElevatorCorridorMinX,kTechnocopiaElevatorCorridorMaxX,kTechnocopiaCorridorHalfZ),"no lobby prop blocks the elevator corridor");
  }
  require(!technocopiaIntersectsCorridor(kTechnocopiaBulletinPlacement,kTechnocopiaEntryCorridorMinX,kTechnocopiaEntryCorridorMaxX,kTechnocopiaCorridorHalfZ),"the bulletin board blocks no corridor");
  require(!technocopiaIntersectsCorridor(kTechnocopiaBulletinPlacement,kTechnocopiaElevatorCorridorMinX,kTechnocopiaElevatorCorridorMaxX,kTechnocopiaCorridorHalfZ),"the bulletin board blocks no corridor");
  for(const auto& p:kTechnocopiaFloor6Placements)
   require(!technocopiaIntersectsCorridor(p,kTechnocopiaElevatorCorridorMinX,kTechnocopiaElevatorCorridorMaxX,kTechnocopiaCorridorHalfZ),"no floor 6 prop blocks the elevator corridor");
  // The east-west lane at z in [-1, 1] is clear across the whole floor.
  for(const auto& p:kTechnocopiaLobbyPlacements)
   require(p.z+p.halfZ<-1.f || p.z-p.halfZ>1.f,"no lobby prop stands in the east-west lane");
  require(kTechnocopiaBulletinPlacement.z-kTechnocopiaBulletinPlacement.halfZ>1.f,"the bulletin board stands clear of the east-west lane");
  for(const auto& p:kTechnocopiaFloor6Placements)
   require(p.z+p.halfZ<-1.f || p.z-p.halfZ>1.f,"no floor 6 prop stands in the east-west lane");
  // The floor 6 aisle between the bench fronts and the south columns
  // is at least 2.4 wide.
  const float benchFront=kTechnocopiaStationZ+0.4f;
  float nearestSouthFace=100.f;
  for(const auto& p:kTechnocopiaFloor6Placements) if(p.z>0) nearestSouthFace=std::min(nearestSouthFace,p.z-p.halfZ);
  require(nearestSouthFace-benchFront>=kTechnocopiaAisleMinWidth,"the floor 6 aisle is at least 2.4 wide");
  require(near(nearestSouthFace-benchFront,4.35f),"the floor 6 aisle measures 4.35 wide");
 }
 // --- Sight lines: bench tops, tabletop props, overhead ducts ---
 {
  for(int i=0;i<5;i++) {
   const auto high=buildResearchStationModel(static_cast<ResearchStation>(i),true);
   const auto low=buildResearchStationModel(static_cast<ResearchStation>(i),false);
   bool benchTop=false;
   for(const auto& p:high.parts) {
    const auto b=meshBounds(p.mesh);
    if(near(b.minY,0.9f) && near(b.maxY,1.f) && near(centreX(p.mesh),kTechnocopiaStationX[i]) && near(centreZ(p.mesh),kTechnocopiaStationZ)) benchTop=true;
   }
   require(benchTop,"every station has a bench top at 0.95 high");
   require(near(kTechnocopiaBenchTopY,0.95f),"the bench top height is inside the contract 0.9 to 1.0 band");
   checkTabletopProps(high,"a high-detail tabletop prop rises at most 0.25 above its bench");
   checkTabletopProps(low,"a low-detail tabletop prop rises at most 0.25 above its bench");
  }
  checkOverhead(buildTechnocopiaLobbyModel(),"every lobby overhead part clears 2.3 above the floor");
  checkOverhead(buildTechnocopiaFloor6Model(true),"every floor 6 overhead part clears 2.3 above the floor");
  // The cable tray and ducts sit overhead, never in the walk space.
  const auto floor6=buildTechnocopiaFloor6Model(true);
  require(hasPartAt(floor6,0.f,-1.f),"the overhead cable tray runs above the workfloor");
  require(hasPartAt(floor6,-3.f,1.5f) && hasPartAt(floor6,3.f,1.5f),"overhead ducts run above the workfloor");
 }
 // --- Colour coding never relies on hue alone: pH kit and ratio panel ---
 {
  const auto broth=buildResearchStationModel(ResearchStation::Broth,true);
  // Three pH vials at z = -3.3 with distinct heights: 1.12, 1.15, 1.18.
  std::vector<float> vialTops;
  for(const auto& p:broth.parts) {
   const auto b=meshBounds(p.mesh);
   if(near(centreZ(p.mesh),-3.3f) && centreX(p.mesh)>=2.2f && centreX(p.mesh)<=2.7f && near(b.minY,1.f)) vialTops.push_back(b.maxY);
  }
  require(vialTops.size()==3,"the pH kit has three sample vials");
  require(near(vialTops[0],1.12f) && near(vialTops[1],1.15f) && near(vialTops[2],1.18f),"the three vials have distinct heights, a pattern as well as a colour");
  // Five tick strips beside the vials.
  int ticks=0;
  for(const auto& p:broth.parts) {
   const auto b=meshBounds(p.mesh);
   if(near(centreZ(p.mesh),-3.15f) && centreX(p.mesh)>=2.2f && centreX(p.mesh)<=2.9f && b.minY>=0.99f && b.maxY<=1.02f) ticks++;
  }
  require(ticks==5,"the pH kit carries a five-tick scale strip");
  // The pressure pot carries a gauge.
  require(hasPartAt(broth,3.3f,-2.76f),"the pressure-rated pot carries a gauge");
  // Four tick strips on the notebook ratio panel.
  const auto notebook=buildResearchStationModel(ResearchStation::Notebook,true);
  int ratioTicks=0;
  for(const auto& p:notebook.parts) {
   const auto b=meshBounds(p.mesh);
   if(near(centreZ(p.mesh),-3.15f) && centreX(p.mesh)>=6.1f && centreX(p.mesh)<=6.65f && b.minY>=1.02f && b.maxY<=1.03f) ratioTicks++;
  }
  require(ratioTicks==4,"the ratio panel carries four tick strips");
  // The cooling station carries a gauge too.
  const auto cooling=buildResearchStationModel(ResearchStation::Cooling,true);
  require(hasPartAt(cooling,0.05f,-2.85f),"the cooling station carries a gauge");
 }
 std::cout<<"technocopia_scene tests: "<<checks<<" checks passed\n";
}
