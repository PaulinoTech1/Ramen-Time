// Procedural mesh pipeline (Cinematic Combat and Visual Overhaul, M6):
// the mesh builders, transforms, and bounds. This is a documented
// placeholder for the art pass, not a finished art pass: every mesh is
// generated in code from primitives, never loaded from an asset.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "gameplay/mesh.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"mesh assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
} // namespace
int main() {
 // --- A box mesh is 36 vertices with the current box() shades ---
 {
  const auto m=boxMesh(1,1,1);
  require(m.vertices.size()==36,"a box mesh has 36 vertices (12 triangles)");
  require(validMesh(m),"a box mesh is valid (triangle count, unit normals, shade range)");
  const auto b=meshBounds(m);
  require(near(b.minX,-1) && near(b.maxX,1) && near(b.minY,-1) && near(b.maxY,1) && near(b.minZ,-1) && near(b.maxZ,1),"a unit box mesh spans -1..1 on every axis");
  // The stored shade is 1 everywhere (a material multiplier); the M10
  // light model provides the per-face variation, and it must land the six
  // faces within 0.1 of the old fixed box() shades.
  require(m.vertices[0].shade==1.f && m.vertices[18].shade==1.f,"a box mesh stores shade 1 (the light provides the variation)");
  require(near(litShade(0,0,-1),kBoxFaceShades[0],0.1f) && near(litShade(0,0,1),kBoxFaceShades[1],0.1f) && near(litShade(0,-1,0),kBoxFaceShades[2],0.1f) && near(litShade(0,1,0),kBoxFaceShades[3],0.1f) && near(litShade(1,0,0),kBoxFaceShades[4],0.1f) && near(litShade(-1,0,0),kBoxFaceShades[5],0.1f),"the light model lands the six box faces within 0.1 of the old fixed shades");
  // The normals match the faces (face 0 is all z=-1, face 1 all z=+1,
  // face 2 all y=-1, face 3 all y=+1, face 4 all x=+1, face 5 all x=-1).
  require(near(m.vertices[0].nz,-1) && near(m.vertices[6].nz,1) && near(m.vertices[12].ny,-1) && near(m.vertices[18].ny,1) && near(m.vertices[24].nx,1) && near(m.vertices[30].nx,-1),"a box mesh has the correct face normals");
 }
 // --- A sphere mesh: vertex count, bounds, radial normals ---
 {
  const auto m=sphereMesh(2,8,12);
  require(m.vertices.size()==12*(6*8-6),"a sphere mesh has lon*(6*lat-6) vertices (pole fans, no degenerate pole triangles)");
  require(validMesh(m),"a sphere mesh is valid");
  const auto b=meshBounds(m);
  require(near(b.minX,-2,0.05f) && near(b.maxX,2,0.05f) && near(b.minY,-2,0.05f) && near(b.maxY,2,0.05f),"a radius-2 sphere mesh spans -2..2");
  // A vertex's normal is its radial direction (unit length, same sign as the position).
  const auto& v=m.vertices[10];
  require(near(v.nx,v.x/2.f,0.01f) && near(v.ny,v.y/2.f,0.01f) && near(v.nz,v.z/2.f,0.01f),"a sphere vertex normal is its radial direction");
 }
 // --- A cylinder mesh: vertex count, bounds, caps ---
 {
  const auto m=cylinderMesh(1,2,12);
  require(m.vertices.size()==12*12,"a cylinder mesh has segments*12 vertices");
  require(validMesh(m),"a cylinder mesh is valid");
  const auto b=meshBounds(m);
  require(near(b.minY,-1) && near(b.maxY,1) && near(b.minX,-1,0.05f) && near(b.maxX,1,0.05f),"a radius-1 height-2 cylinder mesh has the right bounds");
 }
 // --- A cone mesh: vertex count, bounds, apex ---
 {
  const auto m=coneMesh(1,2,12);
  require(m.vertices.size()==12*6,"a cone mesh has segments*6 vertices");
  require(validMesh(m),"a cone mesh is valid");
  const auto b=meshBounds(m);
  require(near(b.minY,-1) && near(b.maxY,1),"a cone mesh spans its height");
  bool apex=false;
  for(const auto& v:m.vertices) if(near(v.x,0) && near(v.y,1) && near(v.z,0)) apex=true;
  require(apex,"a cone mesh has an apex vertex at +h/2");
 }
 // --- Transforms: translate, rotate about Y, scale ---
 {
  const auto m=transformMesh(boxMesh(1,1,1),2,0,-3,0,1);
  const auto b=meshBounds(m);
  require(near(b.minX,1) && near(b.maxX,3) && near(b.minZ,-4) && near(b.maxZ,-2),"a translated box mesh moves its bounds");
  const auto s=transformMesh(boxMesh(1,1,1),0,0,0,0,2);
  const auto sb=meshBounds(s);
  require(near(sb.minX,-2) && near(sb.maxX,2),"a scaled box mesh scales its bounds");
  // A 90-degree Y rotation swaps x and z (a non-cube box proves it).
  const auto r=transformMesh(boxMesh(2,1,1),0,0,0,1.5707963f,1);
  const auto rb=meshBounds(r);
  require(near(rb.minX,-1,0.01f) && near(rb.maxX,1,0.01f) && near(rb.minZ,-2,0.01f) && near(rb.maxZ,2,0.01f),"a 90-degree Y rotation swaps a box mesh's x and z extents");
  // The normal rotates with the mesh (a +x face becomes a -z face).
  require(near(r.vertices[24].nz,-1,0.01f) && near(r.vertices[24].nx,0,0.01f),"a rotated box mesh rotates its normals");
 }
 // --- Merge and model bounds ---
 {
  const auto m=mergeMeshes(boxMesh(1,1,1),boxMesh(1,1,1));
  require(m.vertices.size()==72,"merged meshes concatenate their vertices");
  Model model; model.parts.push_back(ModelPart{boxMesh(1,1,1),1,0,0});
  model.parts.push_back(ModelPart{transformMesh(boxMesh(1,1,1),5,0,0,0,1),0,1,0});
  const auto b=modelBounds(model);
  require(near(b.minX,-1) && near(b.maxX,6),"a model's bounds cover all its parts");
 }
 // --- The light model: smooth shading on a sphere, bounded ---
 {
  // The top of a sphere is brighter than its side (the light comes from above).
  require(litShade(0,1,0)>litShade(1,0,0),"the light shades a sphere's top brighter than its side");
  require(litShade(0,1,0)>litShade(0,-1,0),"the light shades a sphere's top brighter than its bottom");
  require(near(litShade(0,0,0),0.6f),"a zero normal shades at ambient (degenerate, never produced by a builder)");
  // The shade is always in [0,1].
  require(litShade(1,1,1)>=0.f && litShade(1,1,1)<=1.f,"the light shade is bounded");
  require(litShade(0,1,0)<=1.f,"the brightest face never exceeds 1");
 }
 std::cout<<"mesh tests: "<<checks<<" checks passed\n";
}
