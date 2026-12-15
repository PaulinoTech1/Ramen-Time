// District visual depth pass 2 (2026-12-10): the neighbour vista
// draws adjacent districts side by side, so adjacency is where the
// palette read matters most. Pins: every adjacent pair separates by
// ground and facade value, and by luminance-plus-blue so the seam
// never relies on red-vs-green hue alone; Elm Park pond water is
// solid while the footbridge lane stays crossable; every solid
// district mark in all twelve areas has collider coverage (the
// footbridge deck is the one walkable-by-design exemption).
#include "gameplay/world.h"
#include <cmath>
#include <iostream>
using namespace ramen;
static int checks{};
static void require(bool ok,const char* why){++checks;if(!ok){std::cerr<<"district-visual-depth2 assertion failed: "<<why<<"\n";std::exit(1);}}
static float lum(float r,float g,float b){return 0.299f*r+0.587f*g+0.114f*b;}
static float l1(float ar,float ag,float ab,float br,float bg,float bb){
 return std::fabs(ar-br)+std::fabs(ag-bg)+std::fabs(ab-bb);
}
static float rgSafe(float ar,float ag,float ab,float br,float bg,float bb){
 return std::fabs(lum(ar,ag,ab)-lum(br,bg,bb))+std::fabs(ab-bb);
}
int main() {
 int adjacentPairs=0;
 for(int i=0;i<12;i++) {
  const auto& def=kAreas[static_cast<std::size_t>(i)];
  const AreaId neighbours[4]={def.west,def.east,def.south,def.north};
  for(const AreaId other:neighbours) {
   if(other==AreaId::Count||static_cast<int>(other)<i) continue;
   adjacentPairs++;
   const auto a=districtLook(static_cast<AreaId>(i)),b=districtLook(other);
   require(l1(a.groundR,a.groundG,a.groundB,b.groundR,b.groundG,b.groundB)>=0.10f,
           "adjacent districts separate by ground value");
   require(l1(a.facadeR,a.facadeG,a.facadeB,b.facadeR,b.facadeG,b.facadeB)>=0.14f,
           "adjacent districts separate by facade value");
   require(rgSafe(a.groundR,a.groundG,a.groundB,b.groundR,b.groundG,b.groundB)>=0.04f,
           "adjacent grounds separate without red-green hue");
   require(rgSafe(a.facadeR,a.facadeG,a.facadeB,b.facadeR,b.facadeG,b.facadeB)>=0.04f,
           "adjacent facades separate without red-green hue");
  }
 }
 require(adjacentPairs==12,"twelve adjacent district pairs audited (RT-13 grid)");
 // Elm Park ponds: water surface marks at (+-3.2,1.8). The pond
 // centres must be physically imposed; the footbridge lane along
 // z=1.8 between the ponds must stay crossable.
 auto blocked=[&](float x,float z){
  for(const auto& c:kPropColliders)
   if(c.area==AreaId::ElmPark&&std::hypot(x-c.x,z-c.z)<=c.r+0.32f) return true;
  return false;
 };
 require(blocked(3.2f,1.8f),"east Elm Park pond centre is solid water, not walkable");
 require(blocked(-3.2f,1.8f),"west Elm Park pond centre is solid water, not walkable");
 require(blocked(3.2f,0.7f),"east pond north shallows are solid");
 require(blocked(-3.2f,2.9f),"west pond south shallows are solid");
 for(const float bx:{-1.4f,-0.7f,0.f,0.7f,1.4f})
  require(!blocked(bx,1.8f),"the red footbridge lane stays crossable");
 // Solid district marks, all twelve areas: a mark rising above
 // 0.35 with its base below head height and a nontrivial footprint
 // is furniture; it needs a collider, except the footbridge deck.
 int solidMarks=0;
 for(int i=0;i<12;i++) {
  const auto area=static_cast<AreaId>(i);
  const auto look=districtLook(area);
  for(int m=0;m<look.count;m++) {
   const auto& mark=look.marks[static_cast<std::size_t>(m)];
   const bool solid=mark.y+mark.sy>0.35f&&mark.y-mark.sy<1.2f&&mark.sx>0.1f&&mark.sz>0.1f;
   if(!solid) continue;
   if(area==AreaId::ElmPark&&std::fabs(mark.x)<0.1f&&std::fabs(mark.z-1.8f)<0.1f) continue;
   solidMarks++;
   bool covered=false;
   for(const auto& c:kPropColliders)
    if(c.area==area&&std::fabs(c.x-mark.x)<=mark.sx+c.r&&std::fabs(c.z-mark.z)<=mark.sz+c.r) covered=true;
   require(covered,"every solid district mark has collider coverage");
  }
 }
 // District visual depth 3 removed the never-drawn Technocopia
 // marks (scene shells own the interiors), dropping the solid
 // count from 10 to 7; the floor follows the audited set.
 require(solidMarks>=7,"solid district marks audited across all twelve areas");
 std::cout<<"district-visual-depth2 checks="<<checks<<" adjacentPairs="<<adjacentPairs
          <<" solidMarks="<<solidMarks<<" PASS\n";
}
