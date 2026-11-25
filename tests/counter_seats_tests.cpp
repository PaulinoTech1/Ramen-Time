// Twelve counter seats (expansion Phase F, D9): the ramen counter seats
// all twelve diners. Slots 0-3 keep their exact authored seats, colors,
// and fullness geometry, so a 4-player counter is unchanged part for part
// except the player number glyph, which replaces the dot markers (the
// dots-to-numbers fix, Boss 2026-11-23); slots 4-11 extend the row
// symmetrically at the same 1.2 spacing. Colors are the twelve player
// colors (identical to playerColor in models.h). The snapshot diner
// globals stay four (the frozen 139-float JNI contract); the counter
// model reads meal state directly, so all twelve diners render without
// a contract change.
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
int dinerParts(int slot) { return 6+playerNumberPartCount(slot+1); } // body, head, 2 feet, number glyph, backdrop, fill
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
  require(buildCounterModel(r,15).parts.size()==55,"a 4-player counter still has 55 parts");
  require(buildCounterModel(r,4095).parts.size()==157,"a 12-player counter has 157 parts");
  for(int i=0;i<12;i++) {
   const auto m=buildCounterModel(r,1u<<static_cast<unsigned>(i));
   require(m.parts.size()==static_cast<std::size_t>(11+dinerParts(i)),"a lone diner adds exactly its own parts");
  }
  require(buildCounterModel(r,(1u<<0)|(1u<<11)).parts.size()==static_cast<std::size_t>(11+dinerParts(0)+dinerParts(11)),"absent slots add no parts");
 }
 // --- Triangle cost: 4-player unchanged, 12-player bounded ---
 {
  Restaurant r;
  // Triangle cost: the number glyphs cost 44 more boxes than the dots
  // (12 plates + segment deltas), 528 triangles; the bound moves
  // 1400 -> 2000 with the fix, same style as the D9 bound.
  require(modelTriangleCount(buildCounterModel(r,15))==660,"a 4-player counter is 660 triangles");
  const auto full=buildCounterModel(r,4095);
  require(modelTriangleCount(full)==1884,"a 12-player counter is 1884 triangles");
  require(modelTriangleCount(full)<=2000,"the 12-player counter stays inside its documented 2000-triangle bound");
 }
 // --- Body geometry and colors per seat ---
 {
  Restaurant r;
  for(int i=0;i<12;i++) {
   const auto m=buildCounterModel(r,1u<<static_cast<unsigned>(i));
   const auto& body=m.parts[11];
   require(near(centerX(body),kCounterSeatX[static_cast<std::size_t>(i)]),"each diner body sits at its seat");
   require(near(centerZ(body),-7.78f),"each diner body sits at the counter depth");
   float pr,pg,pb; playerColor(i,pr,pg,pb);
   require(near(body.r,pr) && near(body.g,pg) && near(body.b,pb),"each diner body uses its player color");
  }
  // All twelve body colors are pairwise distinct.
  for(int i=0;i<12;i++) for(int j=i+1;j<12;j++) {
   float ar,ag,ab,br,bg,bb; playerColor(i,ar,ag,ab); playerColor(j,br,bg,bb);
   require(ar!=br || ag!=bg || ab!=bb,"no two player colors collide");
  }
 }
 // --- Numbers: one glyph per diner, at 1.85 for every seat, no tiers ---
 {
  Restaurant r;
  for(int i=0;i<12;i++) {
   const auto m=buildCounterModel(r,1u<<static_cast<unsigned>(i));
   // Plate first (index 15: body 11, head 12, feet 13-14), then digits.
   const auto& plate=m.parts[15];
   require(plate.r==.12f && plate.g==.12f && plate.b==.12f,"the number plate is dark for contrast");
   require(near(centerY(plate),1.85f),"every diner number sits at the authored height, no tiers");
   require(near(centerX(plate),kCounterSeatX[static_cast<std::size_t>(i)]),"the number plate centers on the seat");
   float pr,pg,pb; playerColor(i,pr,pg,pb);
   bool digitInColor=false, whiteDot=false;
   for(int n=0;n<playerNumberPartCount(i+1);n++) {
    const auto& part=m.parts[static_cast<std::size_t>(15+n)];
    if(part.r==pr && part.g==pg && part.b==pb) digitInColor=true;
    if(part.r==1.f && part.g==1.f && part.b==1.f) whiteDot=true;
   }
   require(digitInColor,"the number digits carry the diner's colour");
   require(!whiteDot,"no white dot remains in a diner number glyph");
  }
  // Slots 0-3 keep the authored height exactly as before.
  const auto m=buildCounterModel(r,15);
  require(near(centerY(m.parts[15]),1.85f),"slot 0 numbers stay at the authored height");
 }
 // --- Fullness fill geometry is unchanged for old seats, shared by new ones ---
 {
  Restaurant r;
  auto hungry=r; hungry.diners[0].fullness=50;
  const auto h=buildCounterModel(hungry,1);
  require(near(widthX(h.parts[11+8]),.4f,0.05f),"a half-full slot-0 diner fill is half width");
  auto hungry11=r; hungry11.diners[11].fullness=50;
  const auto h11=buildCounterModel(hungry11,1u<<11);
  // Slot 11: body, head, 2 feet, 8 number parts, backdrop, then the fill at 11+13.
  require(near(widthX(h11.parts[11+13]),.4f,0.05f),"a half-full slot-11 diner fill is half width");
  require(near(centerX(h11.parts[11+13]),kCounterSeatX[11]-0.2f,0.05f),"the slot-11 fill anchors at the bar's left edge");
 }
 // --- Tray items appear for any seat ---
 {
  Restaurant r; r.diners[11].tray[0]=1;
  const auto m=buildCounterModel(r,1u<<11);
  require(m.parts.size()==static_cast<std::size_t>(11+dinerParts(11)+1),"a tray item adds a part for slot 11");
  require(near(centerZ(m.parts.back()),-8.78f),"the tray item sits on the counter");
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
