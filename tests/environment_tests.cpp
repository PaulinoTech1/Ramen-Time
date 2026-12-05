// Environment models (Cinematic Combat and Visual Overhaul, M9): the
// market hall and the ramen counter, reproduced part for part from the
// current box() compositions.
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>
#include "gameplay/environment.h"
#include "gameplay/visuals.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"environment assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
// --- R1 residency helpers (Market hall Layer A / Layer B split) ---
// Layer A is buildMarketHallStaticModel(): weather-independent shell
// plus dressing. Layer B is buildMarketHallWeatherModel(wet, tileWet):
// weather surfaces only. Part identity is exact: same vertex stream,
// same colour, same material. The builders are deterministic, so a
// detail part carried into Layer A matches marketDress() bit for bit.
bool partIdentical(const ModelPart& a,const ModelPart& b) {
 if(a.r!=b.r || a.g!=b.g || a.b!=b.b || a.roughness!=b.roughness || a.metalness!=b.metalness || a.textureSlot!=b.textureSlot) return false;
 if(a.mesh.vertices.size()!=b.mesh.vertices.size()) return false;
 for(std::size_t i=0;i<a.mesh.vertices.size();i++) {
  const auto& x=a.mesh.vertices[i]; const auto& y=b.mesh.vertices[i];
  if(x.x!=y.x || x.y!=y.y || x.z!=y.z || x.nx!=y.nx || x.ny!=y.ny || x.nz!=y.nz || x.shade!=y.shade || x.u!=y.u || x.v!=y.v) return false;
 }
 return true;
}
bool modelStreamIdentical(const Model& a,const Model& b) {
 if(a.parts.size()!=b.parts.size()) return false;
 for(std::size_t i=0;i<a.parts.size();i++) if(!partIdentical(a.parts[i],b.parts[i])) return false;
 return true;
}
// Multiset subset: every part of needle occurs in haystack, each
// haystack part matched at most once. Returns the matched count.
std::size_t matchedParts(const Model& needle,const Model& haystack) {
 std::vector<bool> used(haystack.parts.size(),false);
 std::size_t matched=0;
 for(const auto& part:needle.parts) {
  for(std::size_t i=0;i<haystack.parts.size();i++) {
   if(!used[i] && partIdentical(part,haystack.parts[i])) { used[i]=true; ++matched; break; }
  }
 }
 return matched;
}
std::size_t vertexCountOf(const Model& m) {
 std::size_t n=0; for(const auto& part:m.parts) n+=part.mesh.vertices.size(); return n;
}
// Single call site for the weather-layer contract, so the tile
// argument shape has one home in this suite.
Model weatherLayer(float wet) {
 std::array<float,kMarketHallTiles.size()> tiles{}; tiles.fill(wet);
 return buildMarketHallWeatherModel(wet,tiles);
}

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
  // R1 composition: Layer A (111 parts: floor + back wall + 2 side walls + 5 stalls x 5 parts + the center-stall Kuru Kuru logo plaque + 81 dress) + Layer B dry tiles (33) = 144.
  require(m.parts.size()==144,"a dry market hall has 144 parts");
  const auto b=modelBounds(m);
  require(near(b.minX,-11.15f) && near(b.maxX,11.15f) && near(b.minZ,-11.44f) && near(b.maxZ,10.78f),"the market hall floor spans the arena");
  // The five stalls sit at x = -8, -4, 0, 4, 8.
  int stalls=0; for(const auto& p:m.parts) { const auto pb=meshBounds(p.mesh); if(near(pb.minY,0) && near(pb.maxY,1.3f,0.05f) && near(pb.minZ,-11.08f,0.05f)) stalls++; }
  require(stalls==5,"the market hall has five stall counters");
  // Wet: Layer A (111) + Layer B wet (33 tiles + 1 sheen + 3 puddles) = 148 parts, and the sheen darkens with wetness.
  const auto w=buildMarketHallModel(0.5f,dry);
  require(w.parts.size()==148,"a wet market hall adds the sheen and three puddles");
  require(w.parts[111].r<0.25f,"the wet sheen is darker than the dry floor");
  // A wet tile is darker than a dry one.
  std::array<float,kMarketHallTiles.size()> wetTiles{}; wetTiles.fill(0); wetTiles[0]=1;
  const auto wt=buildMarketHallModel(0,wetTiles);
  require(wt.parts[111].r<0.31f,"a wet tile is darker than a dry tile");
  require(wt.parts[111].roughness<m.parts[111].roughness,"a wet tile reflects a sharper highlight");
  require(wt.parts[111].textureSlot==static_cast<int>(AtlasTile::Ceramic),"wet tiles keep their ceramic pattern");
 }
 {
  const auto displays=buildMarketDisplayModel();
  const auto bounds=modelBounds(displays);
  require(bounds.minZ>=-11.f && bounds.maxZ<-9.28f,"stall displays stay beyond the walking space");
  require(modelPartsValid(displays) && vertexCountOf(displays)<=3600,"resident displays have valid meshes and a bounded triangle count");
  const auto arrival=buildMarketArrivalModel();
  require(modelPartsValid(arrival) && vertexCountOf(arrival)<=2880,"the opening facade and skyline stay within 960 triangles");
 }
 // --- R1 residency: Layer A carries all 81 detail parts, weather-free ---
 {
  const auto dress=marketDress();
  require(dress.parts.size()==81,"marketDress has 81 detail parts (1 beam + 5 stalls x 16)");
  require(vertexCountOf(dress)==2916,"the 81 detail parts hold 2916 vertices");
  const auto layerA=buildMarketHallStaticModel();
  require(!layerA.parts.empty(),"Layer A is not empty");
  require(matchedParts(dress,layerA)==81,"Layer A contains all 81 marketDress detail parts");
  require(modelStreamIdentical(layerA,buildMarketHallStaticModel()),"Layer A build is deterministic and weather-independent");
  // Layer B is weather surfaces only: no detail part leaks into it.
  const auto layerBWet=weatherLayer(0.5f);
  require(matchedParts(dress,layerBWet)==0,"Layer B contains no marketDress detail part");
  require(!modelStreamIdentical(weatherLayer(0.f),layerBWet),"Layer B changes between dry and wet");
 }
 // --- R1 residency replay: dry -> damp -> wet -> dry keeps every detail ---
 {
  const auto dress=marketDress();
  const auto layerABefore=buildMarketHallStaticModel();
  const float replay[4]={0.f,0.25f,0.5f,0.f};
  for(float wet:replay) {
   const auto composed=mergeModels(buildMarketHallStaticModel(),weatherLayer(wet));
   require(matchedParts(dress,composed)==81,"all 81 detail parts are present in every replay state");
   require(matchedParts(layerABefore,composed)==layerABefore.parts.size(),"the whole Layer A is present in every replay state");
  }
  const auto layerAAfter=buildMarketHallStaticModel();
  require(modelStreamIdentical(layerABefore,layerAAfter),"the Layer A triangle stream is identical before and after a weather cycle");
  require(vertexCountOf(layerABefore)==vertexCountOf(layerAAfter),"the Layer A vertex count is unchanged by a weather cycle");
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
