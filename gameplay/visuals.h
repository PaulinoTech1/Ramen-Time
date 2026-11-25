#pragma once
#include "mesh.h"
#include <vector>
namespace ramen {
// GPU vertex layout: position, normal, authored color, material brightness,
// texture coordinates, and PBR-lite material (texture slot, roughness,
// metalness). 15 floats, 60 bytes. Simulation, collision, character
// definitions and narrative never depend on it.
struct LitVertex { float x,y,z,nx,ny,nz,r,g,b,shade,u,v,texSlot,roughness,metalness; };
inline LitVertex litVertex(const MeshVertex& v,float r,float g,float b) {
 return {v.x,v.y,v.z,v.nx,v.ny,v.nz,r,g,b,v.shade,v.u,v.v,-1.f,0.85f,0.f};
}
inline LitVertex litVertex(const MeshVertex& v,const ModelPart& part) {
 return {v.x,v.y,v.z,v.nx,v.ny,v.nz,part.r,part.g,part.b,v.shade,v.u,v.v,
  static_cast<float>(part.textureSlot),part.roughness,part.metalness};
}
inline Model marketDress() {
 Model m;
 auto add=[&](float x,float y,float z,float sx,float sy,float sz,float r,float g,float b) {
  m.parts.push_back({transformMesh(boxMesh(sx,sy,sz),x,y,z,0),r,g,b});
 };
 // Decorative joinery stays behind the existing stall fronts; no new obstacles.
 add(0,4.15f,-11.28f,11,.13f,.16f,.25f,.13f,.075f);
 for(int x=-8;x<=8;x+=4) {
  const float cx=static_cast<float>(x);
  for(int side=-1;side<=1;side+=2) {
   add(cx+static_cast<float>(side)*1.68f,1.8f,-11.23f,.065f,1.8f,.09f,.34f,.19f,.1f);
   add(cx+static_cast<float>(side)*1.68f,.14f,-11.12f,.085f,.14f,.13f,.72f,.49f,.22f);
  }
  add(cx,2.93f,-10.62f,1.75f,.045f,.055f,.91f,.64f,.27f);
  add(cx,2.08f,-10.62f,1.75f,.035f,.055f,.22f,.105f,.065f);
  for(int i=-3;i<=3;i++) add(cx+static_cast<float>(i)*.42f,1.27f,-10.63f,.014f,.38f,.035f,.19f,.095f,.05f);
  // Lantern cap, collar and suspension, using the existing lamp positions.
  add(cx,3.81f,-10.78f,.22f,.035f,.22f,.19f,.11f,.065f);
  add(cx,3.19f,-10.78f,.19f,.035f,.19f,.19f,.11f,.065f);
  add(cx,4.f,-10.78f,.015f,.15f,.015f,.2f,.18f,.14f);
 }
 return m;
}
} // namespace ramen
