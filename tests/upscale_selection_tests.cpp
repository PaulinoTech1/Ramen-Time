#include "gameplay/upscale/frame_bundle.h"
#include "gameplay/upscale/base_filter.h"
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <span>
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"upscale selection assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen::upscale;
bool near(float a,float b,float eps=1e-5f) { return std::fabs(a-b)<=eps; }
Manifest model(std::uint32_t mask) {
 Manifest m; m.name="m"; m.build="b"; m.inputMask=mask; m.inputWidth=1496; m.inputHeight=672; m.outputWidth=2992; m.outputHeight=1344; m.outputKind=OutputKind::Residual;
 return m;
}
} // namespace
int main() {
 const std::uint32_t colour=slotBit(Slot::Colour),depth=slotBit(Slot::Depth);
 const Manifest a=model(colour),b=model(colour|depth);
 // --- Bundle satisfaction ---
 require(bundleSatisfies(colour,a) && !bundleSatisfies(colour,b),"a model asking for an unfilled slot is not satisfied");
 require(bundleSatisfies(colour|depth,a) && bundleSatisfies(colour|depth,b),"extra filled slots are fine");
 // --- Model selection ---
 {
  const std::array<Manifest,2> models{b,a};
  require(selectModel(models,{2992,1344},colour)==1,"the first satisfiable model matching the surface is chosen");
  require(selectModel(models,{2992,1344},colour|depth)==0,"order decides when several match");
  require(selectModel(models,{1344,2992},colour)==-1,"a surface no model targets selects nothing");
  require(selectModel(std::span<const Manifest>{},{2992,1344},colour)==-1,"no models selects nothing");
 }
 // --- Internal resolution ---
 require(internalSize(Mode::Off,{2992,1344},&a,true)==Size{2992,1344},"off renders at surface size");
 require(internalSize(Mode::GpuOnly,{2992,1344},nullptr,false)==Size{1496,672},"gpu-only halves the surface");
 require(internalSize(Mode::GpuOnly,{1345,2993},nullptr,false)==Size{673,1497},"odd surfaces round up");
 require(internalSize(Mode::GpuOnly,{1,1},nullptr,false)==Size{1,1},"a one-pixel surface stays one pixel");
 require(internalSize(Mode::GpuOnly,{0,-5},nullptr,false)==Size{1,1},"a degenerate surface never yields zero");
 require(internalSize(Mode::Off,{0,0},nullptr,false)==Size{1,1},"a degenerate surface never yields zero when off");
 require(internalSize(Mode::GpuOnly,{2992,1344},&a,false)==Size{1496,672},"gpu-only uses the matched model's input size");
 require(internalSize(Mode::GpuPlusModel,{2992,1344},&a,true)==Size{1496,672},"model mode uses the model's input size");
 require(internalSize(Mode::GpuPlusModel,{2992,1344},&a,false)==Size{2992,1344},"model mode without a ready backend is native resolution");
 require(internalSize(Mode::GpuPlusModel,{2992,1344},nullptr,true)==Size{2992,1344},"model mode without a matching model is native resolution");
 // --- Frame bundle defaults ---
 {
  const FrameBundle bundle{};
  require(bundle.filled==0 && bundle.frameIndex==0 && bundle.jitterX==0 && bundle.jitterY==0,"a default bundle has nothing filled");
  for(auto t:bundle.textures) require(t==0,"unfilled slots carry no texture");
 }
 // --- Base filter: the one definition of the base upscale ---
 {
  const std::array<float,2> row{0.f,1.f};
  require(near(bilinearSample(row,{2,1},{4,1},0,0),0.f) && near(bilinearSample(row,{2,1},{4,1},1,0),.25f) && near(bilinearSample(row,{2,1},{4,1},2,0),.75f) && near(bilinearSample(row,{2,1},{4,1},3,0),1.f),"2x bilinear of [0,1] is [0,.25,.75,1]");
  const std::array<float,2> column{0.f,1.f};
  require(near(bilinearSample(column,{1,2},{1,4},0,1),.25f) && near(bilinearSample(column,{1,2},{1,4},0,2),.75f),"the vertical axis filters the same way");
  const std::array<float,4> flat{.5f,.5f,.5f,.5f};
  for(int y=0;y<4;y++) for(int x=0;x<4;x++) require(near(bilinearSample(flat,{2,2},{4,4},x,y),.5f),"a constant image stays constant");
  const std::array<float,4> quad{0,1,2,3};
  require(near(bilinearSample(quad,{2,2},{2,2},0,0),0.f) && near(bilinearSample(quad,{2,2},{2,2},1,0),1.f) && near(bilinearSample(quad,{2,2},{2,2},0,1),2.f) && near(bilinearSample(quad,{2,2},{2,2},1,1),3.f),"scale 1 reproduces the source");
  require(near(bilinearSample(quad,{2,2},{4,4},1,1),.75f),"both axes blend together");
  require(near(bilinearSample(quad,{2,2},{4,4},-3,9),bilinearSample(quad,{2,2},{4,4},0,3)),"destination indices outside the image clamp to the edge");
  require(near(bilinearSample(std::span<const float>{},{0,0},{4,4},1,1),0.f) && near(bilinearSample(row,{2,2},{4,4},1,1),0.f),"an empty or undersized source yields zero rather than reading out of bounds");
 }
 std::cout<<"upscale selection tests passed: "<<checks<<" checks\n";
 return 0;
}
