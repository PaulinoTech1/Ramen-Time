// Environment models (Cinematic Combat and Visual Overhaul, M9): the
// market hall and the ramen counter, reproduced part for part from the
// current box() compositions.
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "gameplay/environment.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"environment assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
} // namespace
int main() {
 // --- The tile list is the 24 loop tiles, in loop order ---
 {
  require(kMarketHallTiles.size()==33,"the market hall has 33 checker tiles");
  require(kMarketHallTiles[0][0]==-10 && kMarketHallTiles[0][1]==-5,"the first tile is (-10,-5)");
  require(kMarketHallTiles.back()[0]==10 && kMarketHallTiles.back()[1]==3,"the last tile is (10,3)");
  for(const auto& t:kMarketHallTiles) require(((t[0]+10)/2+(t[1]+5)/2)%2==0,"every listed tile satisfies the loop's parity rule");
 }
 // --- The market hall: dry and wet part counts, bounds, stalls ---
 {
  std::array<float,kMarketHallTiles.size()> dry{}; dry.fill(0);
  const auto m=buildMarketHallModel(0,dry);
  // floor + 33 tiles + back wall + 2 side walls + 5 stalls x 5 parts + the center-stall Kuru Kuru logo plaque = 63 (Stage F: the sculpted awning adds a valance part per stall).
  require(m.parts.size()==63,"a dry market hall has 63 parts");
  const auto b=modelBounds(m);
  require(near(b.minX,-11.15f) && near(b.maxX,11.15f) && near(b.minZ,-11.43f) && near(b.maxZ,10.78f),"the market hall floor spans the arena");
  // The five stalls sit at x = -8, -4, 0, 4, 8.
  int stalls=0; for(const auto& p:m.parts) { const auto pb=meshBounds(p.mesh); if(near(pb.minY,0) && near(pb.maxY,1.3f,0.05f) && near(pb.minZ,-11.08f,0.05f)) stalls++; }
  require(stalls==5,"the market hall has five stall counters");
  // Wet: +1 sheen + 3 puddles = 67 parts, and the sheen darkens with wetness.
  const auto w=buildMarketHallModel(0.5f,dry);
  require(w.parts.size()==67,"a wet market hall adds the sheen and three puddles");
  require(w.parts[1].r<0.25f,"the wet sheen is darker than the dry floor");
  // A wet tile is darker than a dry one.
  std::array<float,kMarketHallTiles.size()> wetTiles{}; wetTiles.fill(0); wetTiles[0]=1;
  const auto wt=buildMarketHallModel(0,wetTiles);
  require(wt.parts[1].r<0.31f,"a wet tile is darker than a dry tile");
 }
 // --- The counter: no diners, then a full party ---
 {
  Restaurant r;
  const auto empty=buildCounterModel(r,0);
  // counter body + top + menu board + 5 menu items + ticket machine x3 = 11.
  require(empty.parts.size()==11,"an empty counter has 11 parts");
  const auto full=buildCounterModel(r,15);
  // 11 + diners (6+numberParts each: body, head, 2 feet, number glyph,
  // fullness backdrop + fill) = 11 + 9+12+12+11 = 55.
  require(full.parts.size()==55,"a full counter has 55 parts");
  // The fullness fill narrows with fullness (diner 0's fill is part 11+8).
  auto hungry=r; hungry.diners[0].fullness=50;
  const auto h=buildCounterModel(hungry,1);
  const auto hb=meshBounds(h.parts[11+8].mesh);
  require(near(hb.maxX-hb.minX,.4f,0.05f),"a half-full diner's fullness fill is half width");
  // A tray item appears on the counter when the diner has one.
  auto fed=r; fed.diners[0].tray[0]=1;
  const auto f=buildCounterModel(fed,1);
  require(f.parts.size()==11+9+1,"a tray item adds a part");
 }
 std::cout<<"environment tests: "<<checks<<" checks passed\n";
}
