// Box batcher (Pixel lag fix, 2026-11-08). The renderer used to issue one
// glUniform3f + glBufferSubData + glDrawArrays per box(); in the Phoenix
// phase the attack telegraphs spike to ~250 boxes in a frame and each
// upload stalls the pipeline. This batches boxes by color: one flush (one
// upload + one draw) per color group, so a 32-box ring costs one draw call
// instead of 32. The shader keeps a single `tint` uniform, so the batch
// is grouped by color and flushes on a color change, when full, or on
// demand (before a drawModel/drawEggScatter/drawRain call, which share the
// VBO and change the uniform, and at the end of the frame).
// Pure C++ (no GL): the flush is a caller-supplied C callback that
// receives the vertices (4 floats each: x, y, z, shade) and the color.
// Capacity is in vertices; the renderer passes the VBO capacity
// (kDecorativeEggs*36 = 8640) so a flush never overflows the buffer.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include "camera.h"
namespace ramen {
inline constexpr std::size_t kBoxBatchMaxVertices=8640; // 240 boxes, the VBO capacity
using BoxFlushFn=void(*)(const float* vertices,std::size_t vertexCount,float r,float g,float b,void* ctx);
template<std::size_t MaxVertices=kBoxBatchMaxVertices>
struct BoxBatch {
 BoxFlushFn flushFn{};
 void* ctx{};
 std::array<float,MaxVertices*4> vertices{};
 std::size_t count{}; // vertices pending (multiple of 36)
 float r{},g{},b{};
 bool hasColor{};
 BoxBatch()=default;
 BoxBatch(BoxFlushFn fn,void* c):flushFn(fn),ctx(c) {}
 std::size_t pendingVertices() const { return count; }
 // Append one box (identical vertex math to the old box() in native.cpp).
 // Flushes first when the color changes or the box would overflow.
 void addBox(float x,float y,float z,float sx,float sy,float sz,float cr,float cg,float cb,const CameraFrame& frame,float aspect,float viewHalfHeight=0) {
  if(hasColor && (cr!=r || cg!=g || cb!=b)) flush();
  if(count+36>MaxVertices) flush();
  if(!hasColor) { r=cr; g=cg; b=cb; hasColor=true; }
  constexpr int faces[]={0,1,2,0,2,3,4,6,5,4,7,6,0,4,5,0,5,1,3,2,6,3,6,7,1,5,6,1,6,2,0,3,7,0,7,4};
  constexpr float corners[8][3]={{-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}};
  constexpr float shades[]={.7f,.85f,.6f,1.f,.75f,.65f};
  const float halfZ=viewHalfHeight>0?viewHalfHeight:std::max(6.4f,9.f/aspect)/frame.zoom;
  for(int i=0;i<36;++i) {
   const auto& c=corners[faces[i]];
   const float wx=x+c[0]*sx,wy=y+c[1]*sy,wz=z+c[2]*sz;
   const std::size_t j=(count+static_cast<std::size_t>(i))*4;
   vertices[j]=(wx-frame.panX)/(halfZ*aspect);
   vertices[j+1]=(wy*frame.tiltY-(wz-frame.panZ)*frame.tiltZ+frame.offsetY)/halfZ;
   vertices[j+2]=(-(wz-frame.panZ)*frame.tiltY-wy*frame.tiltZ)/20;
   vertices[j+3]=shades[i/6];
  }
  count+=36;
 }
 void flush() {
  if(count==0 || flushFn==nullptr) { count=0; hasColor=false; return; }
  flushFn(vertices.data(),count,r,g,b,ctx);
  count=0; hasColor=false;
 }
};
} // namespace ramen
