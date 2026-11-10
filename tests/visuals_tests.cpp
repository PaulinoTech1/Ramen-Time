#include "gameplay/visuals.h"
#include "gameplay/display_scaling.h"
#include <cstddef>
#include <cstdlib>
#include <iostream>
static int checks;
static void check(bool ok) { ++checks; if(!ok) { std::cerr<<"visual check "<<checks<<" failed\n"; std::exit(1); } }
int main() {
 using namespace ramen;
 check(sizeof(LitVertex)==15*sizeof(float));
 check(offsetof(LitVertex,nx)==3*sizeof(float) && offsetof(LitVertex,r)==6*sizeof(float) && offsetof(LitVertex,shade)==9*sizeof(float));
 check(offsetof(LitVertex,u)==10*sizeof(float) && offsetof(LitVertex,texSlot)==12*sizeof(float) && offsetof(LitVertex,metalness)==14*sizeof(float));
 const auto dress=marketDress(); check(!dress.parts.empty() && dress.parts.size()<160);
 std::size_t vertices=0;
 for(const auto& part:dress.parts) {
  check(validMesh(part.mesh));
  for(const auto& v:part.mesh.vertices) {
   // Added solids stay behind the market play floor; no visual obstacle in a new walking lane.
   check(v.z< -5.f);
   const auto packed=litVertex(v,part.r,part.g,part.b);
   check(packed.x==v.x && packed.y==v.y && packed.z==v.z && packed.nx==v.nx && packed.ny==v.ny && packed.nz==v.nz);
   check(packed.r>=0 && packed.r<=1 && packed.g>=0 && packed.g<=1 && packed.b>=0 && packed.b<=1);
   ++vertices;
  }
 }
 check(vertices*sizeof(LitVertex)<1024*1024);
 for(int h:{540,720,900}) {
  auto target=renderTargetSize(2404,1080,1,h); check(target.h==h);
  check(std::abs(target.w*1080-target.h*2404)<=1080);
 }
 check(renderTargetSize(2404,1080,0,900).h==720); // manual Performance never gets raised
 check(renderTargetSize(800,400,1,540).h==400); // never upscale a small window
 std::cout<<checks<<" visual/resource checks passed\n";
}
