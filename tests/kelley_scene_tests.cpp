// Kelley Square scene tests (visual re-haul, Sprint B, stream 9, P1).
// The scene builds on the new pipeline, stays inside the contract
// budgets, keeps every frozen Kelley Square coordinate unchanged, keeps
// the north gate path and the central cut-through clear, and keeps
// every upright prop out of the radius-2 triggers and off the gate
// plates. Graphics only: no save-format or gameplay change is made
// here, so the frozen checks assert against gameplay/world.h and
// gameplay/worcester_npcs.h constants, never against copied literals.
#include "../gameplay/scenes/kelley_scene.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"kelley_scene assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
float dist(float x1,float z1,float x2,float z2) { const float dx=x1-x2,dz=z1-z2; return std::sqrt(dx*dx+dz*dz); }
bool overlaps(float minA,float maxA,float minB,float maxB) { return maxA>=minB && maxB>=minA; }
// A part overlaps a rectangle in XZ and rises above the flat limit.
bool tallOverlap(const ModelPart& p,float minX,float maxX,float minZ,float maxZ,float flatLimit) {
  const auto b=meshBounds(p.mesh);
  if(b.maxY<=flatLimit) return false;
  return overlaps(b.minX,b.maxX,minX,maxX) && overlaps(b.minZ,b.maxZ,minZ,maxZ);
}
} // namespace
int main() {
  // --- The scene builds, deterministically, with valid meshes ---
  const auto peanut=buildKelleyPeanutModel();
  const auto shops=buildKelleyShopfrontModel();
  const auto decker=buildKelleyThreeDeckerModel();
  const auto scene=buildKelleySceneModel();
  require(!peanut.parts.empty() && !shops.parts.empty() && !decker.parts.empty() && !scene.parts.empty(),"all four Kelley models build with parts");
  require(modelMeshesValid(peanut) && modelMeshesValid(shops) && modelMeshesValid(decker) && modelMeshesValid(scene),"every Kelley mesh is valid (triangle count, unit normals, shade and UV range)");
  require(modelTriangleCount(buildKelleyPeanutModel())==modelTriangleCount(peanut),"the peanut model is deterministic");
  require(modelTriangleCount(buildKelleyShopfrontModel())==modelTriangleCount(shops),"the shopfront model is deterministic");
  require(modelTriangleCount(buildKelleyThreeDeckerModel())==modelTriangleCount(decker),"the three-decker model is deterministic");
  require(modelTriangleCount(buildKelleySceneModel())==modelTriangleCount(scene),"the combined scene model is deterministic");
  std::cout<<"kelley peanut triangles: "<<modelTriangleCount(peanut)<<" parts: "<<peanut.parts.size()<<"\n";
  std::cout<<"kelley shopfront triangles: "<<modelTriangleCount(shops)<<" parts: "<<shops.parts.size()<<"\n";
  std::cout<<"kelley three-decker triangles: "<<modelTriangleCount(decker)<<" parts: "<<decker.parts.size()<<"\n";
  std::cout<<"kelley scene triangles: "<<modelTriangleCount(scene)<<" parts: "<<scene.parts.size()<<"\n";
  // --- Budgets (03-scene-contract.md section 3) ---
  require(modelTriangleCount(peanut)<=kKelleyPeanutBudget,"peanut floor and island kit is under 1,500 triangles");
  require(modelTriangleCount(shops)<=kKelleyShopfrontBudget,"perimeter shopfronts are under 2,000 triangles");
  require(modelTriangleCount(decker)<=kKelleyThreeDeckerBudget,"three-decker background silhouette is under 300 triangles");
  require(modelTriangleCount(scene)<=kKelleySceneBudget,"combined Kelley scene is under 3,800 triangles");
  require(modelTriangleCount(scene)==modelTriangleCount(peanut)+modelTriangleCount(shops)+modelTriangleCount(decker),"the combined scene is exactly peanut plus shopfronts plus three-decker");
  // --- Bounds: peanut stays in the plaza, shops on the sidewalks, decker behind the north row ---
  {
    const auto pb=modelBounds(peanut);
    require(pb.minX>=-7.f && pb.maxX<=7.f && pb.minZ>=-9.28f && pb.maxZ<=9.28f,"the peanut kit stays inside the walk bounds");
    require(pb.minY>=-0.02f && pb.maxY<=0.85f,"the peanut kit is low ground kit, at most 0.85 high at a grass tuft");
    const auto sb=modelBounds(shops);
    require(sb.minZ<=-4.9f && sb.maxZ>=4.9f,"the shopfronts span both sidewalk strips");
    require(sb.maxY<=3.3f,"the shopfronts top out at the highway sign gantry, 3.25 high");
    const auto db=modelBounds(buildKelleyThreeDeckerPlaced());
    require(db.minZ<=-5.1f && db.maxZ<=-5.0f,"the three-decker sits behind the north shop row, background only");
    require(db.maxY>2.5f,"the three-decker rises above the two-story shops");
    require(db.minX>=4.f && db.maxX<=7.5f,"the three-decker sits on the north-east background");
  }
  // --- The peanut reads as two islands with a waist ---
  {
    const auto pb=modelBounds(peanut);
    require(pb.minX<=-4.f && pb.maxX>=4.f,"the peanut spans west to east across the plaza");
    // Two granite island walls, one west and one east of the cut-through.
    int walls=0;
    for(const auto& p:peanut.parts) {
      const auto b=meshBounds(p.mesh);
      if(near(b.minY,0.f) && near(b.maxY,0.35f,0.01f) && near(b.maxX-b.minX,3.2f,0.05f)) walls++;
    }
    require(walls==2,"the peanut has two granite island walls, west and east");
    // A flat waist strip joins them at the centre.
    bool waist=false;
    for(const auto& p:peanut.parts) {
      const auto b=meshBounds(p.mesh);
      if(near(b.minY,0.f) && near(b.maxY,0.04f,0.01f) && near((b.minX+b.maxX)/2,0.f,0.05f) && near((b.minZ+b.maxZ)/2,0.f,0.05f)) waist=true;
    }
    require(waist,"a flat paver waist strip joins the islands at the centre");
  }
  // --- Frozen gameplay: coordinates asserted against world.h, not literals ---
  require(near(kKelleyPorkHouseX,kPorkHouseX) && near(kKelleyPorkHouseZ,kPorkHouseZ),"the pork house stays at the world.h Chashu Emperor spot (-5,-2)");
  require(near(kKelleyLibraryX,kLibraryStacksX) && near(kKelleyLibraryZ,kLibraryStacksZ),"the library stacks stay at the world.h Archivist Chick spot (3,-3)");
  {
    const auto& anaBen=npcDef(NpcId::EstablishedCouple);
    require(anaBen.area==AreaId::KelleySquare,"Ana and Ben live in Kelley Square");
    require(near(anaBen.x,kKelleyAnaBenX) && near(anaBen.z,kKelleyAnaBenZ),"Ana and Ben stay at (0,0)");
    require(anaBen.startHour==12 && anaBen.endHour==18,"Ana and Ben keep their 12:00 to 18:00 hours");
  }
  {
    const auto& def=kAreas[static_cast<std::size_t>(AreaId::KelleySquare)];
    require(def.west==AreaId::Canal && def.east==AreaId::SouthbridgeStreet,"Kelley Square keeps its west and east gates");
    require(near(def.westGateX,kKelleyWestGateX) && near(def.eastGateX,kKelleyEastGateX),"the west and east gates stay at x +/-6");
    require(def.north==AreaId::WorcesterCommon && near(def.northGateZ,kKelleyNorthGateZ),"the north gate stays at z=-8.78 to the Common");
    require(def.northStreet!=nullptr && std::string(def.northStreet)=="Main Street","the north gate stays on Main Street");
    require(def.south==AreaId::ShrewsburyStreet && near(def.southGateZ,kKelleySouthGateZ),"the south gate sits at z=8.78 to Shrewsbury Street");
    require(def.southStreet!=nullptr && std::string(def.southStreet)=="Grafton Street","the south gate is on Grafton Street");
  }
  // The trigger functions still fire at the frozen spots.
  {
    DistrictWorld w;
    w.exploring=true; w.area=AreaId::KelleySquare;
    w.walkers[0]={kPorkHouseX,kPorkHouseZ};
    require(w.nearPorkHouse(0),"standing at the pork house is near the pork house");
    require(!w.nearLibraryStacks(0),"standing at the pork house is not near the library stacks");
    w.walkers[0]={kLibraryStacksX,kLibraryStacksZ};
    require(w.nearLibraryStacks(0),"standing at the library stacks is near the library stacks");
    require(!w.nearPorkHouse(0),"standing at the library stacks is not near the pork house");
    w.walkers[0]={kKelleyAnaBenX,kKelleyAnaBenZ};
    require(!w.nearPorkHouse(0) && !w.nearLibraryStacks(0),"standing with Ana and Ben is near neither boss trigger");
    w.walkers[0]={kKelleyNorthGateX,kKelleyNorthGateZ};
    require(w.gateSide(0)==2,"standing at the north gate reads as the north gate");
    w.walkers[0]={kKelleySouthGateX,kKelleySouthGateZ};
    require(w.gateSide(0)==-2,"standing at the south gate reads as the south gate");
    w.walkers[0]={kKelleyWestGateX,0.f};
    require(w.gateSide(0)==-1,"standing at the west gate reads as the west gate");
    w.walkers[0]={kKelleyEastGateX,0.f};
    require(w.gateSide(0)==1,"standing at the east gate reads as the east gate");
  }
  // Stuggle Brother waypoints stay outside radius 2 of the origin, per
  // stuggle_brother.h, so his afternoon wander never enters the peanut
  // centre or the cut-through.
  for(int i=0;i<8;i++) {
    const float wx=StuggleBrother::kWaypoints[i][0],wz=StuggleBrother::kWaypoints[i][1];
    require(dist(wx,wz,0.f,0.f)>=2.f,"every Stuggle Brother waypoint stays outside radius 2 of the origin");
    require(std::fabs(wx)<=6.5f && std::fabs(wz)<=3.5f,"every Stuggle Brother waypoint stays inside his wander bounds");
  }
  // --- The north gate path stays clear ---
  // Gate approach: no part taller than a flat paver overlaps the
  // corridor x [-0.9,0.9], z [-9.28,-7.48] in any of the three models.
  // The corridor's north edge is inset 0.01: the north-row awnings end
  // exactly on the walk edge (-9.28), the same 0.25 overhang past the
  // facade face as on the base, where float rounding put the awning
  // just outside the corridor; the inset keeps that boundary touch
  // from counting as a block, and any real intrusion still fails.
  for(const auto* model:{&peanut,&shops,&scene}) {
    for(const auto& p:model->parts)
      require(!tallOverlap(p,-kKelleyCutThroughHalfWidth,kKelleyCutThroughHalfWidth,-9.27f,-7.48f,kKelleyFlatMaxHeight+0.01f),"no tall part blocks the north gate approach corridor");
  }
  // The south gate (Grafton Street) gets the mirrored corridor,
  // x [-0.9,0.9], z [7.48,9.27].
  for(const auto* model:{&peanut,&shops,&scene}) {
    for(const auto& p:model->parts)
      require(!tallOverlap(p,-kKelleyCutThroughHalfWidth,kKelleyCutThroughHalfWidth,7.48f,9.27f,kKelleyFlatMaxHeight+0.01f),"no tall part blocks the south gate approach corridor");
  }
  // Central lane: no tall part is centred in x [-0.6,0.6], z [-0.6,0.6],
  // so Ana and Ben at (0,0) and the cut-through stay open.
  for(const auto* model:{&peanut,&shops,&scene}) {
    for(const auto& p:model->parts) {
      const auto b=meshBounds(p.mesh);
      if(b.maxY<=kKelleyFlatMaxHeight+0.01f) continue;
      const float cx=(b.minX+b.maxX)/2,cz=(b.minZ+b.maxZ)/2;
      require(!(std::fabs(cx)<=0.6f && std::fabs(cz)<=0.6f),"no tall part is centred in the central cut-through lane");
    }
  }
  // The peanut island kit is low: no island part rises above 0.85.
  for(const auto& p:peanut.parts) {
    const auto b=meshBounds(p.mesh);
    require(b.maxY<=0.85f,"no peanut part rises above 0.85");
  }
  // --- Upright props clear every radius-2 trigger and every gate plate ---
  require(kKelleyUprightProps.size()==9,"nine upright props are audited");
  for(const auto& prop:kKelleyUprightProps) {
    require(prop.height>0.5f,"every audited prop is an upright prop, taller than the low island kit");
    for(const auto& point:kKelleyFrozenPoints)
      require(kelleyPropPointDistance(prop,point[0],point[1])>=2.f,"an upright prop stays at least 2.0 from a frozen trigger or NPC point");
    for(const auto& gate:kKelleyGatePlates)
      require(kelleyPropGateDistance(prop,gate)>=0.3f,"an upright prop stays at least 0.3 from a gate plate");
    require(std::fabs(prop.z)>=4.f,"every upright prop sits on a sidewalk strip outside the walk bounds");
  }
  // Spot checks on the audited distances, so a broken helper cannot pass
  // silently: the north crates are 7.57 from the pork house, the scooter
  // rack is 9.69 from the east gate centre.
  require(near(kelleyPropPointDistance(kKelleyUprightProps[0],kPorkHouseX,kPorkHouseZ),7.57f,0.05f),"the north crates sit 7.57 from the pork house");
  require(near(dist(kKelleyUprightProps[2].x,kKelleyUprightProps[2].z,kKelleyEastGateX,0.f),9.69f,0.05f),"the scooter rack sits 9.69 from the east gate");
  // No cars: the scene is built only from kit and mesh primitives, and
  // the kit builder inventory names no vehicle (asserted in the
  // render-cost harness); here assert the scene has no part taller
  // than a shopfront gantry and no part wider than a facade, so no
  // vehicle-scale mass was smuggled in.
  {
    const auto b=modelBounds(scene);
    require(b.maxY<=3.5f,"the whole scene tops out below 3.5, no vehicle-scale mass");
    require(b.maxX-b.minX<=14.5f && b.maxZ-b.minZ<=22.46f,"the whole scene stays inside the plaza plus sidewalk strips");
  }
  std::cout<<"kelley_scene tests: "<<checks<<" checks passed\n";
}
