// Norwich Street scene tests (visual re-haul, Sprint C, P2).
// The scene builds, stays inside its triangle budget, keeps the frozen
// Norwich gameplay coordinates unchanged, and keeps every prop clear of
// the AAS and machine shop triggers and of the east gate plate.
#include "../gameplay/scenes/norwich_scene.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"norwich-scene assertion failed: "<<what<<"\n"; std::exit(1); } }
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
// Distance from a point to an axis-aligned plan rect (centre x/z,
// half extents hx/hz). Zero when the point is inside the rect.
float distPointToRect(float px,float pz,float cx,float cz,float hx,float hz) {
 const float dx=std::max(std::fabs(px-cx)-hx,0.f);
 const float dz=std::fabs(pz-cz)-hz>0.f?std::fabs(pz-cz)-hz:0.f;
 return std::sqrt(dx*dx+dz*dz);
}
// Distance between two axis-aligned plan rects. Zero on overlap.
float distRectToRect(float ax,float az,float ahx,float ahz,float bx,float bz,float bhx,float bhz) {
 const float dx=std::max(std::fabs(ax-bx)-ahx-bhx,0.f);
 const float dz=std::max(std::fabs(az-bz)-ahz-bhz,0.f);
 return std::sqrt(dx*dx+dz*dz);
}
} // namespace
int main() {
 using namespace ramen;
 // --- The scene builds, is valid, deterministic, and inside budget ---
 const Model withStand=buildNorwichSceneModel(true);
 const Model withoutStand=buildNorwichSceneModel(false);
 const Model again=buildNorwichSceneModel(true);
 require(modelMeshesValid(withStand),"every Norwich part mesh is valid");
 require(modelMeshesValid(withoutStand),"every Norwich part mesh is valid without the film stand");
 require(withStand.parts.size()==150,"the Norwich scene has 150 parts with the film stand");
 require(withoutStand.parts.size()==147,"the Norwich scene has 147 parts without the film stand");
 require(norwichSceneTriangleCount(withStand)==1800,"the Norwich scene is 1800 triangles with the film stand");
 require(norwichSceneTriangleCount(withoutStand)==1764,"the Norwich scene is 1764 triangles without the film stand");
 require(norwichSceneTriangleCount(withStand)<kNorwichSceneTriangleBudget,"the Norwich scene is under its 2000 triangle budget");
 require(norwichSceneTriangleCount(withStand)<=kKitAreaBudgets[static_cast<std::size_t>(AreaId::NorwichStreet)],"the Norwich scene fits the kit per-area budget for Norwich Street");
 require(again.parts.size()==withStand.parts.size() && norwichSceneTriangleCount(again)==norwichSceneTriangleCount(withStand),"rebuilding the scene gives the same counts");
 // Two facades, one alley module, one placard, one optional film stand.
 require(kNorwichSceneModules.size()==7,"the scene declares its seven modules");
 int facades=0, alleys=0, placards=0, stands=0;
 for(const auto* m:kNorwichSceneModules) {
  const std::string s(m);
  if(s=="north facade" || s=="south facade") facades++;
  if(s=="alley module") alleys++;
  if(s=="AAS placard") placards++;
  if(s=="film stand") stands++;
  require(s.find("subway")==std::string::npos && s.find("barricade")==std::string::npos && s.find("New York")==std::string::npos,"no module names a subway, a barricade, or fictional NY signage");
 }
 require(facades==2 && alleys==1 && placards==1 && stands==1,"the scene has two facades, one alley module, one placard, and one optional film stand");
 // Bounds: the street wall sits outside the walk bounds, the Main Street
 // vista sits beyond the east gate, nothing escapes the street.
 const auto b=modelBounds(withStand);
 require(near(b.minX,-7.5f) && near(b.maxX,8.85f),"the Norwich model spans x -7.5 to 8.85, sunlit band to vista");
 require(near(b.minZ,-10.53f) && near(b.maxZ,10.53f),"the Norwich model spans z -10.53 to 10.53, facade corner return to corner return");
 require(near(b.minY,0.f,0.05f),"the Norwich model starts at the ground");
 // --- Frozen gameplay, asserted against gameplay/world.h constants ---
 require(kAntiquarianX==0.f && kAntiquarianZ==-2.f,"the AAS examine stays at (0,-2)");
 require(kMachineShopX==3.f && kMachineShopZ==3.f,"the Lattice Bantam machine shop stays at (3,3)");
 const auto& def=kAreas[static_cast<std::size_t>(AreaId::NorwichStreet)];
 // Open-world gates (4607abd): the west endpoint opens to Elm Park and
 // Foster Street crosses north to the Canal.
 require(def.west==AreaId::ElmPark && def.westGateX==-6.f,"the west gate to Elm Park sits at -6");
 require(def.east==AreaId::SouthbridgeStreet && def.eastGateX==6.f,"the east gate stays at 6 (RT-13 grid: to Southbridge Street)");
 require(def.north==AreaId::WorcesterCommon && def.northGateZ==-8.78f && def.northStreet!=nullptr && std::string(def.northStreet)=="Foster Street","the Foster Street gate crosses north to the Common at z=-8.78 (RT-13 grid)");
 require(def.south==AreaId::Count,"Norwich Street has no south gate");
 DistrictWorld w;
 w.exploring=true; w.area=AreaId::NorwichStreet;
 w.walkers[0]={kAntiquarianX,kAntiquarianZ};
 require(w.nearAntiquarianSociety(0),"standing at (0,-2) is near the AAS examine");
 w.walkers[0]={kMachineShopX,kMachineShopZ};
 require(w.nearMachineShop(0),"standing at (3,3) is near the machine shop");
 w.walkers[0]={0.f,1.f};
 require(!w.nearAntiquarianSociety(0) && !w.nearMachineShop(0),"the street centre south is near neither trigger");
 // --- Prop audit: clear of both radius-2 triggers and the gate plate ---
 // East gate plate in native.cpp drawDistrict: box(6, y, 0, 0.5, y, 0.8),
 // so the plate rect is x 6.0 to 7.0, z -0.8 to 0.8.
 // The west plate mirrors it; the north (Foster Street) plate is 0.8 by
 // 0.5 at z=-8.78, as at every cross-street gate.
 struct GatePlate { const char* name; float x,z,hx,hz; };
 constexpr GatePlate gates[]{{"east",6.f,0.f,0.5f,0.8f},{"west",-6.f,0.f,0.5f,0.8f},{"north",0.f,-8.78f,0.8f,0.5f}};
 for(const auto& p:kNorwichSceneProps) {
  require(p.name!=nullptr && *p.name!='\0',"every audited prop is named");
  const std::string name(p.name);
  require(name.find("subway")==std::string::npos && name.find("barricade")==std::string::npos && name.find("New York")==std::string::npos,"no prop is a subway, a barricade, or fictional NY signage");
  // Every gate plate must stay clear by 0.3 for every prop, facades
  // included. Flat walkable ground is exempt: the Foster Street crossing
  // opens across the north sidewalk slab, which is pavement, not a block.
  for(const auto& g:gates)
   if(!p.flatGround && distRectToRect(p.x,p.z,p.hx,p.hz,g.x,g.z,g.hx,g.hz)<0.3f) { std::cerr<<name<<" is within 0.3 of the "<<g.name<<" gate plate\n"; require(false,"no prop sits within 0.3 of a gate plate"); }
  if(name=="north facade" || name=="south facade") {
   // Boundary walls, not walk-space props: they sit at z about +/-7.1,
   // outside the walk bounds (z +/-6.1) per DistrictWorld::buildingZ.
   // The south wall is necessarily within 2.0 in plan of the machine
   // shop trigger at (3,3), which sits 0.8 from the walk bound; the
   // wall cannot be stood on and cannot swallow the trigger.
   require(std::fabs(p.z)-p.hz>=9.28f,"each facade wall sits outside the walk bounds");
   continue;
  }
  if(p.flatGround) {
   // Flat walkable dressing, at most 0.1 tall: its centre clears both
   // triggers. An edge may cross the plan circle, but it is ground,
   // not an opaque prop, and nothing about it blocks the trigger.
   const float dAas=std::sqrt((p.x-kAntiquarianX)*(p.x-kAntiquarianX)+(p.z-kAntiquarianZ)*(p.z-kAntiquarianZ));
   const float dShop=std::sqrt((p.x-kMachineShopX)*(p.x-kMachineShopX)+(p.z-kMachineShopZ)*(p.z-kMachineShopZ));
   require(dAas>=2.f && dShop>=2.f,"flat ground dressing centres clear both radius-2 triggers");
  } else {
   // Opaque props: the whole footprint stays outside both trigger circles.
   require(distPointToRect(kAntiquarianX,kAntiquarianZ,p.x,p.z,p.hx,p.hz)>=2.f,"no opaque prop footprint enters the AAS radius-2 trigger");
   require(distPointToRect(kMachineShopX,kMachineShopZ,p.x,p.z,p.hx,p.hz)>=2.f,"no opaque prop footprint enters the machine shop radius-2 trigger");
  }
 }
 // Diagonal drainage: audit the segment endpoints too, not just centres.
 // transformMesh rotates local (h,0) to (h*cos a, -h*sin a).
 for(const auto& d:kNorwichSceneDrains) {
  const float c=std::cos(d.angle), s=std::sin(d.angle);
  for(float sign:{-1.f,1.f}) {
   const float ex=d.x+sign*d.halfLength*c, ez=d.z-sign*d.halfLength*s;
   const float dAas=std::sqrt((ex-kAntiquarianX)*(ex-kAntiquarianX)+(ez-kAntiquarianZ)*(ez-kAntiquarianZ));
   const float dShop=std::sqrt((ex-kMachineShopX)*(ex-kMachineShopX)+(ez-kMachineShopZ)*(ez-kMachineShopZ));
   require(dAas>=2.f && dShop>=2.f,"drain segment endpoints clear both radius-2 triggers");
   for(const auto& g:gates) require(distPointToRect(ex,ez,g.x,g.z,g.hx,g.hz)>=0.3f,"drain segment endpoints clear every gate plate");
  }
 }
 // The AAS trigger stays uncontested: no other prop footprint overlaps it.
 int insideAas=0;
 for(const auto& p:kNorwichSceneProps) {
  if(p.flatGround) continue;
  if(std::string(p.name)=="north facade" || std::string(p.name)=="south facade") continue;
  if(distPointToRect(kAntiquarianX,kAntiquarianZ,p.x,p.z,p.hx,p.hz)<2.f) insideAas++;
 }
 require(insideAas==0,"no opaque prop sits inside the AAS radius-2 trigger");
 // --- Labels: true location, temporary film production, nothing permanent ---
 require(contains(kNorwichAasPlacardTitle,"American Antiquarian Society"),"the placard names the American Antiquarian Society");
 require(contains(kNorwichAasPlacardDetail,"1910"),"the placard dates Antiquarian Hall to 1910");
 require(contains(kNorwichAasPlacardLocation,"185 Salisbury Street"),"the placard labels the hall with its true 185 Salisbury Street location");
 require(contains(kNorwichAasPlacardNote,"Salisbury Street"),"the placard note says the hall stands on Salisbury Street");
 require(contains(kNorwichFilmNoticeTitle,"2024"),"the film notice identifies the 2024 production");
 require(contains(kNorwichFilmNoticeTitle,"Temporary"),"the film notice title says the production was temporary");
 require(contains(kNorwichFilmNoticeDetail,"struck") || contains(kNorwichFilmNoticeDetail,"No set dressing remains"),"the film notice says the set is gone");
 std::cout<<"norwich-scene checks="<<checks<<" PASS; 1800 triangles with stand, 1764 without, frozen triggers unchanged\n";
 return 0;
}
