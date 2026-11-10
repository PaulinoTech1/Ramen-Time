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
 const AreaId outdoors[]={AreaId::Market,AreaId::Canal,AreaId::KelleySquare,AreaId::WorcesterCommon,AreaId::PortlandStreet,AreaId::SouthbridgeStreet,AreaId::NorwichStreet,AreaId::QuinsigamondLake};
 for(int i=0;i<8;i++) for(int j=i+1;j<8;j++) {
  const auto a=districtLook(outdoors[i]),b=districtLook(outdoors[j]);
  require(std::fabs(a.groundR-b.groundR)+std::fabs(a.groundG-b.groundG)+std::fabs(a.groundB-b.groundB)>0.04f,"outdoor districts do not share a ground color");
 }
 // D7: the buried canal trace now lives in the Canal scene as a blue
 // stone inlay (flat, z=-2, x -3.5..3.5, y 0.005..0.015; see
 // canal_scene_tests.cpp), not in the district marks. No Canal mark
 // may overlap that inlay region.
 const auto canal=districtLook(AreaId::Canal);
 for(int i=0;i<canal.count;i++) {
  const auto& m=canal.marks[i];
  const float x0=m.x-m.sx/2.f, x1=m.x+m.sx/2.f;
  const float y0=m.y-m.sy/2.f, y1=m.y+m.sy/2.f;
  const float z0=m.z-m.sz/2.f, z1=m.z+m.sz/2.f;
  const bool hitsInlay=x1>-3.5f && x0<3.5f && y1>0.005f && y0<0.015f && z1>-2.125f && z0<-1.875f;
  require(!hitsInlay,"no Canal district mark overlaps the scene inlay");
 }
 const auto common=districtLook(AreaId::WorcesterCommon);
 require(common.groundG>common.groundR && common.groundG>common.groundB,"the Common reads as a green");
 bool commonTrace=false;
 for(int i=0;i<common.count;i++) if(common.marks[i].sz>4.f) commonTrace=true;
 require(!commonTrace,"the Common does not reuse the canal stripe");
 const auto lake=districtLook(AreaId::QuinsigamondLake);
 require(lake.groundR>canal.groundR && lake.count>0,"the lake shore is not the canal street");
 for(int i=0;i<10;i++) {
  const auto area=static_cast<AreaId>(i);
  const auto look=districtLook(area);
  require(look.groundR>0.05f && look.facadeR>0.05f,"every district has a ground and a shop front");
  for(int m=0;m<look.count;m++) require(!nearGate(area,look.marks[m]),"a landmark does not sit on a gate");
 }
 DistrictWorld market,commonWorld;
 market.area=AreaId::Market; market.exploring=true; market.refresh(1);
 commonWorld.area=AreaId::WorcesterCommon; commonWorld.exploring=true; commonWorld.refresh(1);
 require(std::fabs(market.details[0].props[0].r-commonWorld.details[0].props[0].r)>0.05f,"shop fronts change between the Market and the Common");
 std::cout<<"district-look checks="<<checks<<" PASS\n";
}
