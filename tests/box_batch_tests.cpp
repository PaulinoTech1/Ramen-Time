// Box batcher (Pixel lag fix, 2026-11-08). The renderer used to issue one
// glUniform3f + glBufferSubData + glDrawArrays per box(); in the Phoenix
// phase the attack telegraphs spike to ~250 boxes in a frame and each
// upload stalls the pipeline. The batcher groups boxes by color and flushes
// as one upload + one draw per color group, so a 32-box ring costs one draw
// call instead of 32. The shader keeps a single `tint` uniform, so the
// batch flushes on a color change, when full (240 boxes = the VBO
// capacity), or on demand. This suite host-tests the batcher (pure C++,
// no GL): grouping, color-change flush, capacity flush, exact vertex math
// against box(), and the 32-box ring collapsing to one flush.
#include <cmath>
#include <iostream>
#include <vector>
#include "../gameplay/box_batch.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static std::vector<std::size_t> g_flushVerts;
static std::vector<std::array<float,3>> g_flushColors;
static void recordFlush(const float*,std::size_t n,float r,float g,float b,void*) {
 g_flushVerts.push_back(n); g_flushColors.push_back({r,g,b});
}
static const CameraFrame kFrame{}; // gameplay frame
static constexpr float kAspect=1.6f;
int main() {
 // Same color batches into one flush.
 {
  g_flushVerts.clear(); g_flushColors.clear();
  BoxBatch<> batch(recordFlush,nullptr);
  batch.addBox(0,0,0,1,1,1,1,0,0,kFrame,kAspect);
  batch.addBox(1,0,0,1,1,1,1,0,0,kFrame,kAspect);
  batch.addBox(2,0,0,1,1,1,1,0,0,kFrame,kAspect);
  require(batch.pendingVertices()==108,"same-color pending = 3 boxes x 36 verts");
  batch.flush();
  require(g_flushVerts.size()==1,"same-color = 1 flush");
  require(g_flushVerts.size()==1 && g_flushVerts[0]==108,"flush carries 108 vertices");
  require(g_flushColors.size()==1 && g_flushColors[0][0]==1.f && g_flushColors[0][1]==0.f,"flush color is the box color");
 }
 // A color change flushes the first group.
 {
  g_flushVerts.clear(); g_flushColors.clear();
  BoxBatch<> batch(recordFlush,nullptr);
  batch.addBox(0,0,0,1,1,1,1,0,0,kFrame,kAspect);
  batch.addBox(0,0,0,1,1,1,0,1,0,kFrame,kAspect);
  require(g_flushVerts.size()==1 && g_flushVerts[0]==36,"color change flushes the first group");
  batch.flush();
  require(g_flushVerts.size()==2 && g_flushVerts[1]==36,"second group flushes at end");
 }
 // Capacity flush (2-box capacity).
 {
  g_flushVerts.clear(); g_flushColors.clear();
  BoxBatch<72> batch(recordFlush,nullptr);
  batch.addBox(0,0,0,1,1,1,1,0,0,kFrame,kAspect);
  batch.addBox(0,0,0,1,1,1,1,0,0,kFrame,kAspect);
  batch.addBox(0,0,0,1,1,1,1,0,0,kFrame,kAspect);
  require(g_flushVerts.size()==1 && g_flushVerts[0]==72,"capacity flush at 2 boxes");
  require(batch.pendingVertices()==36,"third box pending after capacity flush");
  batch.flush();
  require(g_flushVerts.size()==2,"final flush after capacity");
 }
 // Vertex math matches box(): the first vertex is corner faces[0]=0 ->
 // (-1,-1,-1), shade shades[0]=.7.
 {
  struct Cap { float v[4]{}; };
  static Cap cap;
  auto copyFirst=[](const float* v,std::size_t,float,float,float,void*) { cap.v[0]=v[0]; cap.v[1]=v[1]; cap.v[2]=v[2]; cap.v[3]=v[3]; };
  const float halfZ=std::max(6.4f,9.f/kAspect)/kFrame.zoom;
  const float ex=(-1.f-kFrame.panX)/(halfZ*kAspect);
  const float ey=((-1.f)*kFrame.tiltY-((-1.f)-kFrame.panZ)*kFrame.tiltZ+kFrame.offsetY)/halfZ;
  const float ez=(-((-1.f)-kFrame.panZ)*kFrame.tiltY-(-1.f)*kFrame.tiltZ)/20;
  BoxBatch<> batch(copyFirst,nullptr);
  batch.addBox(0,0,0,1,1,1,1,0,0,kFrame,kAspect);
  batch.flush();
  const float eps=1e-6f;
  require(std::fabs(cap.v[0]-ex)<eps && std::fabs(cap.v[1]-ey)<eps && std::fabs(cap.v[2]-ez)<eps && std::fabs(cap.v[3]-0.7f)<eps,"first vertex matches box() math");
 }
 // A 32-box ring (one color) is one flush.
 {
  g_flushVerts.clear(); g_flushColors.clear();
  BoxBatch<> batch(recordFlush,nullptr);
  for(int i=0;i<32;i++) batch.addBox(0,0,0,.075f,.04f,.075f,.08f,.02f,.1f,kFrame,kAspect);
  batch.flush();
  require(g_flushVerts.size()==1 && g_flushVerts[0]==32*36,"32-box ring = 1 flush, 1152 verts");
 }
 // Flushing an empty batch is a no-op (no spurious draw).
 {
  g_flushVerts.clear();
  BoxBatch<> batch(recordFlush,nullptr);
  batch.flush();
  require(g_flushVerts.empty(),"empty flush draws nothing");
 }
 std::cout<<"box_batch: "<<checks<<" checks passed\n";
 return 0;
}
