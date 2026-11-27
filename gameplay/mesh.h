// Procedural mesh pipeline (Cinematic Combat and Visual Overhaul, M6,
// Sections 17-20). This is a DOCUMENTED PLACEHOLDER for the art pass,
// not a finished art pass: every mesh is generated in code from
// primitives (box, sphere, cylinder, cone), never loaded from an asset,
// so the game stays offline-first and ~5 MB. The renderer (native.cpp)
// draws a Mesh through the same oblique projection and camera frame as
// box(); a boxMesh drawn via drawMesh looks identical to box().
// A vertex carries a normal (for the M10 lighting model) and a shade.
// M6 sets the shade per face, matching the current fixed box() shades,
// so existing geometry is unchanged; M10 replaces the shade with a
// light-model computation from the normal.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
namespace ramen {
struct MeshVertex {
 float x{}, y{}, z{}; // position in model space
 float nx{}, ny{}, nz{}; // unit normal (for lighting, M10)
 float shade{1.f}; // per-vertex brightness multiplier (M6: per face; M10: from the light)
 float u{}, v{}; // texture coordinates, 0..1 across each primitive face (PBR-lite)
};
struct Mesh {
 std::vector<MeshVertex> vertices{}; // triangle list: 3 vertices per triangle
};
struct MeshBounds { float minX{}, minY{}, minZ{}, maxX{}, maxY{}, maxZ{}; };
inline MeshBounds meshBounds(const Mesh& m) {
 MeshBounds b;
 if(m.vertices.empty()) return b;
 b.minX=b.maxX=m.vertices[0].x; b.minY=b.maxY=m.vertices[0].y; b.minZ=b.maxZ=m.vertices[0].z;
 for(const auto& v:m.vertices) {
  b.minX=std::min(b.minX,v.x); b.maxX=std::max(b.maxX,v.x);
  b.minY=std::min(b.minY,v.y); b.maxY=std::max(b.maxY,v.y);
  b.minZ=std::min(b.minZ,v.z); b.maxZ=std::max(b.maxZ,v.z);
 }
 return b;
}
inline bool validMesh(const Mesh& m) {
 if(m.vertices.size()%3!=0) return false;
 for(const auto& v:m.vertices) {
  const float len=std::sqrt(v.nx*v.nx+v.ny*v.ny+v.nz*v.nz);
  if(!(len>0.99f && len<1.01f)) return false; // normals are unit length
  if(!(v.shade>=0.f && v.shade<=1.f)) return false;
  if(!(v.u>=-0.0001f && v.u<=1.0001f && v.v>=-0.0001f && v.v<=1.0001f)) return false; // UVs stay in 0..1
  if(!std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z)) return false;
 }
 return true;
}
// A directional light plus ambient (M10). The shade of a vertex is the
// light model applied to its normal, not a stored per-face constant:
// shade = ambient + diffuse * max(0, dot(normal, toLight)). The default
// light comes from above, slightly from +x and +z, tuned so the six
// axis-aligned box faces land within 0.1 of the old fixed box() shades
// (top 1.0, +z 0.85, +x 0.75, -z 0.7, -x 0.65, -y 0.6): the look is
// preserved, and curved surfaces (spheres) now shade smoothly instead
// of flat. The vertex's stored shade is a material multiplier (1 for
// every builder today); drawMesh multiplies it by the light.
struct DirectionalLight { float dx{}, dy{1}, dz{}; float ambient{0.6f}, diffuse{0.4f}; };
inline constexpr DirectionalLight kDefaultLight{0.25f,1.f,0.75f,0.6f,0.4f};
inline float litShade(float nx,float ny,float nz,const DirectionalLight& light=kDefaultLight) {
 const float len=std::sqrt(light.dx*light.dx+light.dy*light.dy+light.dz*light.dz);
 const float d=std::max(0.f,(nx*light.dx+ny*light.dy+nz*light.dz)/len);
 return std::clamp(light.ambient+light.diffuse*d,0.f,1.f);
}
// The old box() face shades, in the faces[] order native.cpp used
// (top, bottom, front, back, left, right pairs). Kept as the reference
// for the lighting test: the M10 light model must land the six faces
// within 0.1 of these, so the look is preserved when the stored shades
// are replaced by the light.
inline constexpr std::array<float,6> kBoxFaceShades{{0.7f,0.85f,0.6f,1.f,0.75f,0.65f}};
// Mesh-construction counters (25-NPC mesh caching). Every primitive
// builder below counts one construction and the vertices it generated;
// transformMesh/mergeMeshes do NOT count (they move existing vertices,
// they do not build geometry). Host tests read these to measure mesh
// constructions per frame before vs after caching; the counters change
// no geometry and never affect the determinism checksum.
struct MeshBuildCounters { unsigned long long primitives{}; unsigned long long vertices{}; };
// thread_local: model builders may run on JobPool workers (gameplay/job_pool.h); each
// thread counts its own builds. The GL thread and every host test read their own thread.
inline thread_local MeshBuildCounters meshBuildCounters;
inline void meshBuildCountersReset() { meshBuildCounters={}; }
// A unit box centred at the origin, half-size hs per axis. 36 vertices
// (12 triangles), face normals. The shade is 1 everywhere (a material
// multiplier); the M10 light model provides the per-face variation.
inline Mesh boxMesh(float hx,float hy,float hz) {
 static constexpr int faces[]={0,1,2,0,2,3,4,6,5,4,7,6,0,4,5,0,5,1,3,2,6,3,6,7,1,5,6,1,6,2,0,3,7,0,7,4};
 static constexpr float corners[8][3]={{-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}};
 // Face normals for the 6 faces in the faces[] order: -z, +z, -y, +y,
 // +x, -x (verified against the corner coordinates: face 0 is all z=-1,
 // face 1 all z=+1, face 2 all y=-1, face 3 all y=+1, face 4 all x=+1,
 // face 5 all x=-1).
 static constexpr float normals[6][3]={{0,0,-1},{0,0,1},{0,-1,0},{0,1,0},{1,0,0},{-1,0,0}};
 Mesh m;
 for(int i=0;i<36;i++) {
  const auto& c=corners[faces[i]];
  const int face=i/6;
  // Planar UVs, 0..1 across each face (-z/+z: u=x, v=y; -y/+y: u=x, v=z;
  // +x/-x: u=z, v=y). One atlas tile maps to one face.
  float u=0, v=0;
  if(face<2) { u=(c[0]+1)/2; v=(c[1]+1)/2; }
  else if(face<4) { u=(c[0]+1)/2; v=(c[2]+1)/2; }
  else { u=(c[2]+1)/2; v=(c[1]+1)/2; }
  m.vertices.push_back(MeshVertex{c[0]*hx,c[1]*hy,c[2]*hz,normals[face][0],normals[face][1],normals[face][2],1.f,u,v});
 }
 ++meshBuildCounters.primitives; meshBuildCounters.vertices+=m.vertices.size();
 return m;
}
// A UV sphere (lat/long), radius r, latSegments x lonSegments quads.
// Vertex count = lonSegments * (6 * latSegments - 6): the two pole
// bands are fans of lonSegments triangles each, the middle bands are
// quads. The naive quad grid emitted one degenerate (zero-area)
// triangle per pole segment; the fans emit exactly the triangles the
// grid rasterized, in the same order with the same per-segment pole
// UVs, so the rendered surface is unchanged and only the wasted pole
// vertices are gone (4x6: 144 -> 108, 6x8: 288 -> 240, 8x12: 576 ->
// 504). Normals are the radial direction; the shade is flat 1 (M10
// shades it from the normal). latSegments >= 2 (every caller).
inline Mesh sphereMesh(float r,int latSegments=8,int lonSegments=12) {
 Mesh m;
 const float pi=3.14159265f;
 auto pt=[&](int la,int lo) {
  const float t=pi*static_cast<float>(la)/static_cast<float>(latSegments);
  const float p=2.f*pi*static_cast<float>(lo)/static_cast<float>(lonSegments);
  const float x=std::sin(t)*std::cos(p), y=std::cos(t), z=std::sin(t)*std::sin(p);
  return MeshVertex{x*r,y*r,z*r,x,y,z,1.f,p/(2.f*pi),t/pi};
 };
 for(int lo=0;lo<lonSegments;lo++) {
  const auto b=pt(0,lo+1), d=pt(1,lo+1), c=pt(1,lo);
  m.vertices.insert(m.vertices.end(),{b,d,c});
 }
 for(int la=1;la<latSegments-1;la++) {
  for(int lo=0;lo<lonSegments;lo++) {
   const auto a=pt(la,lo), b=pt(la,lo+1), c=pt(la+1,lo), d=pt(la+1,lo+1);
   m.vertices.insert(m.vertices.end(),{a,b,c,b,d,c});
  }
 }
 for(int lo=0;lo<lonSegments;lo++) {
  const auto a=pt(latSegments-1,lo), b=pt(latSegments-1,lo+1), c=pt(latSegments,lo);
  m.vertices.insert(m.vertices.end(),{a,b,c});
 }
 ++meshBuildCounters.primitives; meshBuildCounters.vertices+=m.vertices.size();
 return m;
}
// A cylinder along Y, radius r, height h, segments sides. Caps included.
// Vertex count = segments * 12 (2 side triangles + 1 top cap + 1 bottom
// cap = 4 triangles = 12 vertices per segment).
inline Mesh cylinderMesh(float r,float h,int segments=12) {
 Mesh m;
 const float pi=3.14159265f;
 for(int i=0;i<segments;i++) {
  const float a0=2.f*pi*static_cast<float>(i)/static_cast<float>(segments);
  const float a1=2.f*pi*static_cast<float>(i+1)/static_cast<float>(segments);
  const float x0=std::cos(a0)*r, z0=std::sin(a0)*r, x1=std::cos(a1)*r, z1=std::sin(a1)*r;
  const float nx0=std::cos(a0), nz0=std::sin(a0), nx1=std::cos(a1), nz1=std::sin(a1);
  const float y0=-h/2, y1=h/2;
  // Side: u wraps 0..1 around the cylinder, v runs 0..1 up its height.
  // Caps: planar UVs from the disc position, 0..1 across the cap.
  const float ua0=a0/(2.f*pi), ua1=a1/(2.f*pi);
  const float pu0=(nx0+1)/2, pv0=(nz0+1)/2, pu1=(nx1+1)/2, pv1=(nz1+1)/2;
  m.vertices.insert(m.vertices.end(),{
   MeshVertex{x0,y0,z0,nx0,0,nz0,1.f,ua0,0},MeshVertex{x1,y0,z1,nx1,0,nz1,1.f,ua1,0},MeshVertex{x0,y1,z0,nx0,0,nz0,1.f,ua0,1},
   MeshVertex{x1,y0,z1,nx1,0,nz1,1.f,ua1,0},MeshVertex{x1,y1,z1,nx1,0,nz1,1.f,ua1,1},MeshVertex{x0,y1,z0,nx0,0,nz0,1.f,ua0,1},
   // Top cap (normal +y), bottom cap (normal -y). The light darkens the
   // bottom cap; no stored shade is needed.
   MeshVertex{0,y1,0,0,1,0,1.f,.5f,.5f},MeshVertex{x0,y1,z0,0,1,0,1.f,pu0,pv0},MeshVertex{x1,y1,z1,0,1,0,1.f,pu1,pv1},
   MeshVertex{0,y0,0,0,-1,0,1.f,.5f,.5f},MeshVertex{x1,y0,z1,0,-1,0,1.f,pu1,pv1},MeshVertex{x0,y0,z0,0,-1,0,1.f,pu0,pv0}});
 }
 ++meshBuildCounters.primitives; meshBuildCounters.vertices+=m.vertices.size();
 return m;
}
// A cone along Y, base radius r, height h, apex at +h/2. Segments sides.
// Vertex count = segments * 6 (1 side triangle + 1 base triangle = 2
// triangles = 6 vertices per segment).
inline Mesh coneMesh(float r,float h,int segments=12) {
 Mesh m;
 const float pi=3.14159265f;
 const float slope=r/h; // the side normal tilts outward by atan(slope)
 const float inv=1.f/std::sqrt(1.f+slope*slope);
 for(int i=0;i<segments;i++) {
  const float a0=2.f*pi*static_cast<float>(i)/static_cast<float>(segments);
  const float a1=2.f*pi*static_cast<float>(i+1)/static_cast<float>(segments);
  const float x0=std::cos(a0)*r, z0=std::sin(a0)*r, x1=std::cos(a1)*r, z1=std::sin(a1)*r;
  const float nx0=std::cos(a0)*inv, nz0=std::sin(a0)*inv, ny=slope*inv;
  const float nx1=std::cos(a1)*inv, nz1=std::sin(a1)*inv;
  const float y0=-h/2, y1=h/2;
  // Side: u wraps 0..1 around the cone, v runs 0..1 up its height; the
  // apex takes the mid u of its segment. Base: planar UVs like a cap.
  const float ua0=a0/(2.f*pi), ua1=a1/(2.f*pi), uam=(ua0+ua1)/2;
  const float pu0=(std::cos(a0)+1)/2, pv0=(std::sin(a0)+1)/2, pu1=(std::cos(a1)+1)/2, pv1=(std::sin(a1)+1)/2;
  m.vertices.insert(m.vertices.end(),{
   MeshVertex{x0,y0,z0,nx0,ny,nz0,1.f,ua0,0},MeshVertex{x1,y0,z1,nx1,ny,nz1,1.f,ua1,0},MeshVertex{0,y1,0,0,1,0,1.f,uam,1},
   MeshVertex{0,y0,0,0,-1,0,1.f,.5f,.5f},MeshVertex{x1,y0,z1,0,-1,0,1.f,pu1,pv1},MeshVertex{x0,y0,z0,0,-1,0,1.f,pu0,pv0}});
 }
 ++meshBuildCounters.primitives; meshBuildCounters.vertices+=m.vertices.size();
 return m;
}
// Translate, rotate about Y (radians), then scale (uniform). Rotation is
// applied before translation; the normal rotates with the mesh.
inline Mesh transformMesh(const Mesh& m,float tx,float ty,float tz,float rotY,float scale=1.f) {
 Mesh out=m;
 const float c=std::cos(rotY), s=std::sin(rotY);
 for(auto& v:out.vertices) {
  const float x=v.x*scale, y=v.y*scale, z=v.z*scale;
  v.x=x*c+z*s+tx; v.y=y+ty; v.z=-x*s+z*c+tz;
  const float nx=v.nx*c+v.nz*s, nz=-v.nx*s+v.nz*c;
  v.nx=nx; v.nz=nz;
 }
 return out;
}
inline Mesh mergeMeshes(const Mesh& a,const Mesh& b) {
 Mesh out=a;
 out.vertices.insert(out.vertices.end(),b.vertices.begin(),b.vertices.end());
 return out;
}
// A Model is a list of mesh parts, each with its own colour and material.
// Material params (PBR-lite): roughness 0..1 (0 glossy, 1 matte),
// metalness 0..1 (0 dielectric, 1 metal), textureSlot -1 for flat colour
// or an atlas tile index (procedural_textures.h), or kLogoTextureSlot
// for the Kuru Kuru logo texture. Defaults reproduce the
// old flat-colour look exactly: no texture, rough dielectric. Existing
// builders keep working unchanged; only the kit opts parts into textures.
struct ModelPart { Mesh mesh; float r{}, g{}, b{}; float roughness{0.85f}, metalness{0.f}; int textureSlot{-1}; int poseTag{0}; };
// Sentinel textureSlot for the Kuru Kuru logo texture (GL_TEXTURE2, see
// uploadLogoTexture in gfx.h): NOT an atlas tile. The fragment shader
// branches on this value BEFORE the atlas lookup (16 would otherwise
// wrap to tile 0 via mod()). Forge must never emit this slot
// (docs/art/RAMEN_FORGE_COORDINATION.md). Only the center-stall logo
// plaque uses it; every other part stays -1 or 0..7.
inline constexpr int kLogoTextureSlot=16;
struct Model { std::vector<ModelPart> parts{}; };
inline Model mergeModels(const Model& a,const Model& b) {
 Model out=a;
 out.parts.insert(out.parts.end(),b.parts.begin(),b.parts.end());
 return out;
}
// Hit flash (Batch B/A6): mix every part colour toward white by the
// flash amount, the same 80% mix buildChickenModel applies per part.
// Sanitized to [0,1]; NaN or out-of-range input reads as no flash.
// Regional builders call this at the end with their hitFlash parameter
// (default 0, so existing callers and tests are unchanged); the Golden
// builder keeps its own flash lambda, which excludes eyes and flames.
inline void applyHitFlash(Model& m,float hitFlash) {
 if(!std::isfinite(hitFlash)) hitFlash=0.f;
 hitFlash=std::clamp(hitFlash,0.f,1.f);
 if(hitFlash<=0.f) return;
 for(auto& p:m.parts) {
  p.r=std::min(1.f,p.r+hitFlash*(1.f-p.r)*.8f);
  p.g=std::min(1.f,p.g+hitFlash*(1.f-p.g)*.8f);
  p.b=std::min(1.f,p.b+hitFlash*(1.f-p.b)*.8f);
 }
}
inline MeshBounds modelBounds(const Model& m) {
 MeshBounds b; bool first=true;
 for(const auto& p:m.parts) {
  const auto pb=meshBounds(p.mesh);
  if(p.mesh.vertices.empty()) continue;
  if(first) { b=pb; first=false; continue; }
  b.minX=std::min(b.minX,pb.minX); b.maxX=std::max(b.maxX,pb.maxX);
  b.minY=std::min(b.minY,pb.minY); b.maxY=std::max(b.maxY,pb.maxY);
  b.minZ=std::min(b.minZ,pb.minZ); b.maxZ=std::max(b.maxZ,pb.maxZ);
 }
 return b;
}
} // namespace ramen
