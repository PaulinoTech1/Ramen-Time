#include "gameplay/world.h"
#include <cmath>
#include <iostream>
using namespace ramen;
static int checks{};
static void require(bool ok,const char* why){++checks;if(!ok){std::cerr<<why<<"\n";std::exit(1);}}
static bool nearGate(AreaId area,const DistrictMark& mark) {
 const auto& def=kAreas[static_cast<std::size_t>(area)];
 auto close=[&](float x,float z){ float dx=mark.x-x,dz=mark.z-z; return dx*dx+dz*dz<1.f; };
 if(def.west!=AreaId::Count && close(def.westGateX,0.f)) return true;
 if(def.east!=AreaId::Count && close(def.eastGateX,0.f)) return true;
 if(def.south!=AreaId::Count && close(0.f,def.southGateZ)) return true;
 if(def.north!=AreaId::Count && close(0.f,def.northGateZ)) return true;
 return false;
}
int main() {
 const AreaId outdoors[]={AreaId::Market,AreaId::Canal,AreaId::KelleySquare,AreaId::WorcesterCommon,AreaId::PortlandStreet,AreaId::SouthbridgeStreet,AreaId::NorwichStreet,AreaId::QuinsigamondLake,AreaId::ShrewsburyStreet,AreaId::ElmPark};
 for(int i=0;i<10;i++) for(int j=i+1;j<10;j++) {
  const auto a=districtLook(outdoors[i]),b=districtLook(outdoors[j]);
  require(std::fabs(a.groundR-b.groundR)+std::fabs(a.groundG-b.groundG)+std::fabs(a.groundB-b.groundB)>0.04f,"outdoor districts do not share a ground color");
  require(std::fabs(a.facadeR-b.facadeR)+std::fabs(a.facadeG-b.facadeG)+std::fabs(a.facadeB-b.facadeB)>0.04f,"outdoor districts do not share a facade color");
 }
 // D7: the buried canal trace now lives in the Canal scene as a blue
 // stone inlay (flat, z=-2, x -3.5..3.5, y 0.005..0.015; see
 // canal_scene_tests.cpp), not in the district marks. No Canal mark
 // may overlap that inlay region.
 const auto canal=districtLook(AreaId::Canal);
 for(int i=0;i<canal.count;i++) {
  const auto& m=canal.marks[i];
  // DistrictMark extents are half extents (box() semantics); the
  // depth-2 audit found this check halving them again, understating
  // every footprint it was meant to keep off the inlay.
  const float x0=m.x-m.sx, x1=m.x+m.sx;
  const float y0=m.y-m.sy, y1=m.y+m.sy;
  const float z0=m.z-m.sz, z1=m.z+m.sz;
  const bool hitsInlay=x1>-3.5f && x0<3.5f && y1>0.005f && y0<0.015f && z1>-2.125f && z0<-1.875f;
  require(!hitsInlay,"no Canal district mark overlaps the scene inlay");
 }
 const auto common=districtLook(AreaId::WorcesterCommon);
 require(common.groundG>common.groundR && common.groundG>common.groundB,"the Common reads as a green");
 // Batch C SC4: the weakest districts gain identity. The Market had
 // zero marks, the Canal one; both now carry handcrafted composition.
 const auto marketLook=districtLook(AreaId::Market);
 require(marketLook.count==4,"the Market carries four identity marks");
 bool marketYellow=false;
 for(int i=0;i<marketLook.count;i++) {
  const auto& m=marketLook.marks[i];
  if(m.r>0.8f && m.g>0.6f && m.b<0.3f) marketYellow=true;
  // No low mark intrudes on the counter footprint (|x|<2.95, z<-8.38):
  // the valance hangs above it (bottom y 2.05), the rest sit south.
  if(m.y-m.sy<1.5f) {
   const float x0=m.x-m.sx, x1=m.x+m.sx, z0=m.z-m.sz;
   require(!(x1>-2.95f && x0<2.95f && z0<-8.38f),"no low Market mark sits inside the counter footprint");
  }
 }
 require(marketYellow,"the Market carries a yellow identity mark");
 require(canal.count==4,"the Canal carries four marks (the D7 strip plus three)");
 int graniteCurbs=0; bool towpath=false;
 for(int i=0;i<canal.count;i++) {
  const auto& m=canal.marks[i];
  if(m.r==0.5f && m.g==0.5f && m.b==0.52f && (m.z==9.13f || m.z==-9.13f)) graniteCurbs++;
  if(m.r==0.62f && m.g==0.48f && m.z==-2.8f) towpath=true;
 }
 require(graniteCurbs==2,"the Canal carries a granite curb on each long edge");
 require(towpath,"the Canal carries the tan towpath strip north of the inlay");
 bool commonTrace=false;
 for(int i=0;i<common.count;i++) if(common.marks[i].sz>4.f) commonTrace=true;
 require(!commonTrace,"the Common does not reuse the canal stripe");
 const auto lake=districtLook(AreaId::QuinsigamondLake);
 require(lake.groundR>canal.groundR && lake.count>0,"the lake shore is not the canal street");
 // All twelve areas. A flat ground mark (top at most 0.1, a curb or a
 // painted strip) may run across a gate: the Canal's south granite curb
 // crosses the Foster Street gate added with the open-world gates
 // (4607abd), and a crossing opens over a curb as it does over a
 // sidewalk. Anything taller must stay off every gate.
 for(int i=0;i<static_cast<int>(kAreas.size());i++) {
  const auto area=static_cast<AreaId>(i);
  const auto look=districtLook(area);
  require(look.groundR>0.05f && look.facadeR>0.05f,"every district has a ground and a shop front");
  for(int m=0;m<look.count;m++) {
   const auto& mark=look.marks[m];
   if(mark.y+mark.sy<=0.1f) continue;
   require(!nearGate(area,mark),"a landmark does not sit on a gate");
  }
 }
 DistrictWorld market,commonWorld;
 market.area=AreaId::Market; market.exploring=true; market.refresh(1);
 commonWorld.area=AreaId::WorcesterCommon; commonWorld.exploring=true; commonWorld.refresh(1);
 require(std::fabs(market.details[0].props[0].r-commonWorld.details[0].props[0].r)>0.05f,"shop fronts change between the Market and the Common");
 std::cout<<"district-look checks="<<checks<<" PASS\n";
}
