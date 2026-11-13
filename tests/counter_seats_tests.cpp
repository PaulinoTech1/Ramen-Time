// Twelve counter seats (expansion Phase F, D9): the ramen counter seats
// all twelve diners. Slots 0-3 keep their exact authored seats, colors,
// markers, and fullness geometry, so a 4-player counter is unchanged
// part for part; slots 4-11 extend the row symmetrically at the same
// 1.2 spacing. Colors are the twelve player colors (identical to
// playerColor in models.h). The snapshot diner globals stay four (the
// frozen 139-float JNI contract); the counter model reads meal state
// directly, so all twelve diners render without a contract change.
#include "gameplay/environment.h"
#include "gameplay/material_kit.h"
#include "gameplay/models.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"counter_seats assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
float centerX(const ModelPart& p) { const auto b=meshBounds(p.mesh); return (b.minX+b.maxX)*0.5f; }
float centerY(const ModelPart& p) { const auto b=meshBounds(p.mesh); return (b.minY+b.maxY)*0.5f; }
float centerZ(const ModelPart& p) { const auto b=meshBounds(p.mesh); return (b.minZ+b.maxZ)*0.5f; }
float widthX(const ModelPart& p) { const auto b=meshBounds(p.mesh); return b.maxX-b.minX; }
int dinerParts(int slot) { return 7+(slot%4); } // body, head, 2 feet, (slot%4)+1 markers, backdrop, fill
} // namespace
int main() {
 // --- Seat positions: slots 0-3 exact, slots 4-11 symmetric at 1.2 ---
 {
  require(kCounterSeatX.size()==12,"twelve counter seats are defined");
  require(kCounterSeatX[0]==-1.8f && kCounterSeatX[1]==-0.6f && kCounterSeatX[2]==0.6f && kCounterSeatX[3]==1.8f,"slots 0-3 keep their exact authored seats");
  require(kCounterSeatX[4]==-3.0f && kCounterSeatX[5]==3.0f && kCounterSeatX[6]==-4.2f && kCounterSeatX[7]==4.2f,"slots 4-7 extend the row symmetrically");
  require(kCounterSeatX[8]==-5.4f && kCounterSeatX[9]==5.4f && kCounterSeatX[10]==-6.6f && kCounterSeatX[11]==6.6f,"slots 8-11 extend the row symmetrically");
  for(int i=0;i<12;i++) for(int j=i+1;j<12;j++) require(kCounterSeatX[static_cast<std::size_t>(i)]!=kCounterSeatX[static_cast<std::size_t>(j)],"no two seats share a position");
 }
 // --- Part counts: 4-player unchanged, 12-player linear ---
 {
  Restaurant r;
  require(buildCounterModel(r,0).parts.size()==11,"an empty counter has 11 parts");
  require(buildCounterModel(r,15).parts.size()==45,"a 4-player counter still has 45 parts");
  require(buildCounterModel(r,4095).parts.size()==113,"a 12-player counter has 113 parts");
  for(int i=0;i<12;i++) {
   const auto m=buildCounterModel(r,1u<<static_cast<unsigned>(i));
   require(m.parts.size()==static_cast<std::size_t>(11+dinerParts(i)),"a lone diner adds exactly its own parts");
  }
  require(buildCounterModel(r,(1u<<0)|(1u<<11)).parts.size()==static_cast<std::size_t>(11+dinerParts(0)+dinerParts(11)),"absent slots add no parts");
 }
 // --- Triangle cost: 4-player unchanged, 12-player bounded ---
 {
  Restaurant r;
  require(modelTriangleCount(buildCounterModel(r,15))==540,"a 4-player counter is still 540 triangles");
  const auto full=buildCounterModel(r,4095);
  require(modelTriangleCount(full)==1356,"a 12-player counter is 1356 triangles");
  require(modelTriangleCount(full)<=1400,"the 12-player counter stays inside its documented 1400-triangle bound");
 }
 // --- Body geometry and colors per seat ---
 {
  Restaurant r;
  for(int i=0;i<12;i++) {
   const auto m=buildCounterModel(r,1u<<static_cast<unsigned>(i));
   const auto& body=m.parts[11];
   require(near(centerX(body),kCounterSeatX[static_cast<std::size_t>(i)]),"each diner body sits at its seat");
   require(near(centerZ(body),-2.3f),"each diner body sits at the counter depth");
   float pr,pg,pb; playerColor(i,pr,pg,pb);
   require(near(body.r,pr) && near(body.g,pg) && near(body.b,pb),"each diner body uses its player color");
  }
  // All twelve body colors are pairwise distinct.
  for(int i=0;i<12;i++) for(int j=i+1;j<12;j++) {
   float ar,ag,ab,br,bg,bb; playerColor(i,ar,ag,ab); playerColor(j,br,bg,bb);
   require(ar!=br || ag!=bg || ab!=bb,"no two player colors collide");
  }
 }
 // --- Markers: (slot%4)+1 dots in tiers of four ---
 {
  Restaurant r;
  for(int i=0;i<12;i++) {
   const auto m=buildCounterModel(r,1u<<static_cast<unsigned>(i));
   const int dots=(i%4)+1;
   const float tierY=1.85f+0.16f*static_cast<float>(i/4);
   for(int n=0;n<dots;n++) {
    const auto& marker=m.parts[static_cast<std::size_t>(15+n)];
    require(marker.r==1.f && marker.g==1.f && marker.b==1.f,"markers are white");
    require(near(centerY(marker),tierY),"markers sit at their tier height");
   }
   const auto& first=m.parts[15];
   const auto& last=m.parts[static_cast<std::size_t>(15+dots-1)];
   require(near(centerX(first)+centerX(last),2.f*kCounterSeatX[static_cast<std::size_t>(i)]),"markers center on the seat");
  }
  // Slots 0-3 keep tier 0 exactly as before.
  const auto m=buildCounterModel(r,15);
  require(near(centerY(m.parts[15]),1.85f),"slot 0 markers stay at the authored height");
 }
 // --- Fullness fill geometry is unchanged for old seats, shared by new ones ---
 {
  Restaurant r;
  auto hungry=r; hungry.diners[0].fullness=50;
  const auto h=buildCounterModel(hungry,1);
  require(near(widthX(h.parts[11+6]),.4f,0.05f),"a half-full slot-0 diner fill is half width");
  auto hungry11=r; hungry11.diners[11].fullness=50;
  const auto h11=buildCounterModel(hungry11,1u<<11);
  // Slot 11: body, head, 2 feet, 4 markers, backdrop, then the fill at 11+9.
  require(near(widthX(h11.parts[11+9]),.4f,0.05f),"a half-full slot-11 diner fill is half width");
  require(near(centerX(h11.parts[11+9]),kCounterSeatX[11]-0.2f,0.05f),"the slot-11 fill anchors at the bar's left edge");
 }
 // --- Tray items appear for any seat ---
 {
  Restaurant r; r.diners[11].tray[0]=1;
  const auto m=buildCounterModel(r,1u<<11);
  require(m.parts.size()==static_cast<std::size_t>(11+dinerParts(11)+1),"a tray item adds a part for slot 11");
  require(near(centerZ(m.parts.back()),-3.3f),"the tray item sits on the counter");
 }
 // --- The counter body spans every seat ---
 {
  Restaurant r;
  const auto m=buildCounterModel(r,0);
  const auto body=meshBounds(m.parts[0].mesh);
  const auto top=meshBounds(m.parts[1].mesh);
  require(near(body.minX,-6.9f) && near(body.maxX,6.9f),"the counter body spans the twelve seats");
  require(near(top.minX,-7.05f) && near(top.maxX,7.05f),"the counter top spans the twelve seats");
  require(6.6f+0.27f<=6.9f,"the outermost seat plus body half-width fits inside the counter body");
 }
 std::cout<<"counter seats tests: "<<checks<<" checks passed\n";
}
