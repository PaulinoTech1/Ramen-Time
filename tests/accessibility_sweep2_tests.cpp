// Accessibility sweep 2 (2026-12-09): overhead status bars must be
// distinguishable by position and shape, never by colour alone.
// The charge bar (white fill) and the revive bar (pale green fill)
// shared one height, so a player charging while channeling a revive
// drew both bars in the same place: they occluded each other and the
// only distinction was fill colour and a 0.05 width difference. Boss
// has red-green colour-vision limitations; position must carry it.
// The revive bar now stacks above the charge bar, below the poison
// marker, in both player builders, resident and per-frame alike.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "gameplay/models.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"accessibility_sweep2 assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
float centreY(const Mesh& mesh) { const auto b=meshBounds(mesh); return (b.minY+b.maxY)/2; }
float spanX(const Mesh& mesh) { const auto b=meshBounds(mesh); return b.maxX-b.minX; }
Player alivePlayer() {
 Player p; p.present=true; p.connected=true; p.x=0; p.z=3.5f; p.health=100; p.facingX=0; p.facingZ=-1; return p;
}
// The two progress-bar tracks in a model: dark backdrops above the
// number glyph band, identified by track width (charge 0.7, revive
// 0.8 in mesh span). Returns their centre heights.
void barHeights(const Model& m,float& chargeY,float& reviveY) {
 chargeY=-1; reviveY=-1;
 for(const auto& part:m.parts) {
  if(!(part.r==.12f && part.g==.12f && part.b==.12f)) continue;
  const float y=centreY(part.mesh), w=spanX(part.mesh);
  if(y<2.0f) continue; // health backdrop and number plate sit lower
  if(std::fabs(w-.7f)<0.01f) chargeY=y;
  if(std::fabs(w-.8f)<0.01f) reviveY=y;
 }
}
void audit(const Model& m,const char* what) {
 float chargeY,reviveY; barHeights(m,chargeY,reviveY);
 require(chargeY>0,what);
 require(reviveY>0,what);
 require(reviveY>chargeY+0.08f,"revive bar stacks clear above the charge bar, position carries the distinction");
 require(reviveY<2.36f,"revive bar stays below the poison marker band at 2.4");
}
} // namespace
int main() {
 auto both=alivePlayer(); both.charging=true; both.chargeTime=.5f; both.reviveTicks=45;
 audit(buildPlayerModel(0,both,0,true),"anime builder draws both bar tracks");
 audit(buildLegacyPlayerModel(0,both,0,true),"legacy builder draws both bar tracks");
 audit(buildPlayerModel(0,both,0,true,false,0,true),"resident anime builder draws both bar tracks");
 audit(buildLegacyPlayerModel(0,both,0,true,true),"resident legacy builder draws both bar tracks");
 // Each bar alone keeps its stacked height, so the position meaning
 // never changes with which bars happen to be showing.
 auto chargeOnly=alivePlayer(); chargeOnly.charging=true; chargeOnly.chargeTime=.5f;
 auto reviveOnly=alivePlayer(); reviveOnly.reviveTicks=45;
 float cY,rY,cY2,rY2;
 barHeights(buildPlayerModel(0,chargeOnly,0,true),cY,rY);
 barHeights(buildPlayerModel(0,reviveOnly,0,true),cY2,rY2);
 require(cY>0 && rY2>cY+0.08f,"solo bars keep the same stacked heights as the pair");
 std::cout<<"accessibility_sweep2: "<<checks<<" checks pass\n";
 return 0;
}
