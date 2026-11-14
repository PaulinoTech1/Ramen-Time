// Feel Alive A20/A21: boss floor discs and telegraph rings must differ
// by shape, never hue alone. The draw sites keep the colors as redundant
// coding; these helpers own the geometry, and the tests pin it.
#include <iostream>
#include <cmath>
#include "../gameplay/boss_disc.h"
#include "../gameplay/telegraph_ring.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool covers(const BossDiscBox& b,float x,float z) {
 return x>=b.dx-b.hx && x<=b.dx+b.hx && z>=b.dz-b.hz && z<=b.dz+b.hz;
}
int main() {
 // --- A20: the challengeable disc is one filled plate ---
 {
  const auto disc=bossDiscBoxes(false);
  require(disc.count==1,"a challengeable spot draws one box");
  const auto& b=disc.boxes[0];
  require(b.dx==0.f && b.dz==0.f && b.hx==.6f && b.hz==.6f,"the plate is centred with a 1.2x1.2 footprint");
  require(covers(b,0.f,0.f),"the filled plate covers the spot centre");
  require(covers(b,.59f,.59f) && covers(b,-.59f,-.59f),"the filled plate covers its corners");
  require(!covers(b,.61f,0.f) && !covers(b,0.f,.61f),"the filled plate ends at its footprint");
 }
 // --- A20: the beaten disc is a hollow frame, same outer footprint ---
 {
  const auto disc=bossDiscBoxes(true);
  require(disc.count==4,"a beaten spot draws four bars");
  float minX=1.f,maxX=-1.f,minZ=1.f,maxZ=-1.f,area=0.f;
  for(int i=0;i<disc.count;i++) {
   const auto& b=disc.boxes[static_cast<std::size_t>(i)];
   minX=std::min(minX,b.dx-b.hx); maxX=std::max(maxX,b.dx+b.hx);
   minZ=std::min(minZ,b.dz-b.hz); maxZ=std::max(maxZ,b.dz+b.hz);
   area+=(2.f*b.hx)*(2.f*b.hz);
   require(!covers(b,0.f,0.f),"no frame bar covers the spot centre");
   require(b.dx-b.hx>=-.6f && b.dx+b.hx<=.6f && b.dz-b.hz>=-.6f && b.dz+b.hz<=.6f,"every bar stays inside the footprint");
  }
  require(minX==-.6f && maxX==.6f && minZ==-.6f && maxZ==.6f,"the frame spans the same 1.2x1.2 footprint");
  require(std::abs(area-.8f)<1e-6f,"the frame covers less area than the filled plate (0.8 vs 1.44)");
  // The hollow centre is empty at every sampled interior point.
  for(float x=-.39f;x<=.39f;x+=.13f) for(float z=-.39f;z<=.39f;z+=.13f) {
   bool covered=false;
   for(int i=0;i<disc.count;i++) covered=covered||covers(disc.boxes[static_cast<std::size_t>(i)],x,z);
   require(!covered,"the 0.8x0.8 centre stays hollow");
  }
  // The border is solid: the midpoints of all four edges are covered.
  bool top=false,bottom=false,left=false,right=false;
  for(int i=0;i<disc.count;i++) {
   const auto& b=disc.boxes[static_cast<std::size_t>(i)];
   top=top||covers(b,0.f,-.55f); bottom=bottom||covers(b,0.f,.55f);
   left=left||covers(b,-.55f,0.f); right=right||covers(b,.55f,0.f);
  }
  require(top && bottom && left && right,"all four frame edges are solid");
 }
 // --- A21: telegraph/execute ring counts and radii ---
 {
  const auto idle=stateRings(false,false);
  require(idle.count==0,"no ring when neither telegraphing nor executing");
  const auto tele=stateRings(true,false);
  require(tele.count==1 && tele.radii[0]==1.5f,"telegraphing draws one ring at the established radius");
  const auto exec=stateRings(false,true);
  require(exec.count==2,"executing draws two rings");
  require(exec.radii[0]==1.5f && exec.radii[1]==1.0f,"the executing rings are the outer radius plus a distinct inner ring");
  require(exec.radii[1]<exec.radii[0],"the inner ring is strictly inside the outer ring");
  const auto both=stateRings(true,true);
  require(both.count==2 && both.radii[0]==1.5f && both.radii[1]==1.0f,"executing wins when both flags are set");
 }
 std::cout<<"boss_disc_tests: "<<checks<<" checks passed\n";
 return 0;
}
