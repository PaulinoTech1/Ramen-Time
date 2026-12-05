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
#include <cstring>
#include <iterator>
#include <vector>
#if defined(__ARM_NEON) || defined(__aarch64__)
#include <arm_neon.h>
#endif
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
 // Round 4: Precomputed compile-time unit box (36 verts = 1,296 B bulk memcpy + scale,
 // zero branches, zero UV divisions, zero push_back capacity checks; bit-identical).
 static constexpr auto kUnitBox=[]() {
  constexpr int faces[]={0,1,2,0,2,3,4,6,5,4,7,6,0,4,5,0,5,1,3,2,6,3,6,7,1,5,6,1,6,2,0,3,7,0,7,4};
  constexpr float corners[8][3]={{-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}};
  constexpr float normals[6][3]={{0,0,-1},{0,0,1},{0,-1,0},{0,1,0},{1,0,0},{-1,0,0}};
  std::array<MeshVertex,36> out{};
  for(int i=0;i<36;++i) {
   const auto& c=corners[faces[i]];
   const int face=i/6;
   float u=0, v=0;
   if(face<2) { u=(c[0]+1)/2; v=(c[1]+1)/2; }
   else if(face<4) { u=(c[0]+1)/2; v=(c[2]+1)/2; }
   else { u=(c[2]+1)/2; v=(c[1]+1)/2; }
   out[static_cast<std::size_t>(i)]=MeshVertex{c[0],c[1],c[2],normals[face][0],normals[face][1],normals[face][2],1.f,u,v};
  }
  return out;
 }();
 Mesh m;
 m.vertices.resize(36);
 MeshVertex* dst=m.vertices.data();
 std::memcpy(dst,kUnitBox.data(),sizeof(kUnitBox));
#if defined(__ARM_NEON) || defined(__aarch64__)
 // Round 5: 4-vertex unrolled NEON scale on [x,y,z,nx] * [hx,hy,hz,1.0] (leaves nx bit-exact!).
 const float sArr[4]={hx,hy,hz,1.f};
 const float32x4_t vS=vld1q_f32(sArr);
 for(int i=0;i<36;i+=4) {
  vst1q_f32(&dst[i].x,   vmulq_f32(vld1q_f32(&dst[i].x),   vS));
  vst1q_f32(&dst[i+1].x, vmulq_f32(vld1q_f32(&dst[i+1].x), vS));
  vst1q_f32(&dst[i+2].x, vmulq_f32(vld1q_f32(&dst[i+2].x), vS));
  vst1q_f32(&dst[i+3].x, vmulq_f32(vld1q_f32(&dst[i+3].x), vS));
 }
#else
 for(int i=0;i<36;++i) {
  dst[i].x*=hx; dst[i].y*=hy; dst[i].z*=hz;
 }
#endif
 ++meshBuildCounters.primitives; meshBuildCounters.vertices+=36;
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
 if(latSegments<2 || lonSegments<=0) { ++meshBuildCounters.primitives; return m; }
 const std::size_t total=static_cast<std::size_t>(lonSegments)*static_cast<std::size_t>(6*latSegments-6);
 m.vertices.resize(total);
 MeshVertex* dst=m.vertices.data();
 constexpr float pi=3.14159265f;
 const float invLat=1.f/static_cast<float>(latSegments);
 const float invLon=1.f/static_cast<float>(lonSegments);
 constexpr int kStackMax=64;
 float stackSinT[kStackMax+1], stackCosT[kStackMax+1], stackV[kStackMax+1];
 float stackSinP[kStackMax+1], stackCosP[kStackMax+1], stackU[kStackMax+1];
 std::vector<float> heapLat, heapLon;
 float* sinT=stackSinT; float* cosT=stackCosT; float* vCoord=stackV;
 float* sinP=stackSinP; float* cosP=stackCosP; float* uCoord=stackU;
 if(latSegments>kStackMax) {
  const std::size_t n=static_cast<std::size_t>(latSegments+1);
  heapLat.resize(n*3); sinT=heapLat.data(); cosT=sinT+n; vCoord=cosT+n;
 }
 if(lonSegments>kStackMax) {
  const std::size_t n=static_cast<std::size_t>(lonSegments+1);
  heapLon.resize(n*3); sinP=heapLon.data(); cosP=sinP+n; uCoord=cosP+n;
 }
 for(int la=0;la<=latSegments;la++) {
  const float frac=static_cast<float>(la)*invLat;
  const float t=pi*frac;
  sinT[la]=std::sin(t); cosT[la]=std::cos(t); vCoord[la]=frac;
 }
 for(int lo=0;lo<=lonSegments;lo++) {
  const float frac=static_cast<float>(lo)*invLon;
  const float p=2.f*pi*frac;
  sinP[lo]=std::sin(p); cosP[lo]=std::cos(p); uCoord[lo]=frac;
 }
 auto pt=[&](int la,int lo) -> MeshVertex {
  const float x=sinT[la]*cosP[lo], y=cosT[la], z=sinT[la]*sinP[lo];
  return MeshVertex{x*r,y*r,z*r,x,y,z,1.f,uCoord[lo],vCoord[la]};
 };
 for(int lo=0;lo<lonSegments;lo++) {
  *dst++=pt(0,lo+1);
  *dst++=pt(1,lo+1);
  *dst++=pt(1,lo);
 }
 for(int la=1;la<latSegments-1;la++) {
  for(int lo=0;lo<lonSegments;lo++) {
   const auto a=pt(la,lo), b=pt(la,lo+1), c=pt(la+1,lo), d=pt(la+1,lo+1);
   *dst++=a; *dst++=b; *dst++=c;
   *dst++=b; *dst++=d; *dst++=c;
  }
 }
 for(int lo=0;lo<lonSegments;lo++) {
  *dst++=pt(latSegments-1,lo);
  *dst++=pt(latSegments-1,lo+1);
  *dst++=pt(latSegments,lo);
 }
 ++meshBuildCounters.primitives; meshBuildCounters.vertices+=total;
 return m;
}
// A cylinder along Y, radius r, height h, segments sides. Caps included.
// Vertex count = segments * 12 (2 side triangles + 1 top cap + 1 bottom
// cap = 4 triangles = 12 vertices per segment).
inline Mesh cylinderMesh(float r,float h,int segments=12) {
 Mesh m;
 if(segments<=0) { ++meshBuildCounters.primitives; return m; }
 const std::size_t total=static_cast<std::size_t>(segments)*12;
 m.vertices.resize(total);
 MeshVertex* dst=m.vertices.data();
 constexpr float pi=3.14159265f;
 constexpr float invTwoPi=1.f/(2.f*pi);
 const float y0=-h*0.5f, y1=h*0.5f;
 const float step=2.f*pi/static_cast<float>(segments);
 float a0=0.f, nx0=1.f, nz0=0.f;
 for(int i=0;i<segments;i++) {
  const float a1=step*static_cast<float>(i+1);
  const float nx1=std::cos(a1), nz1=std::sin(a1);
  const float x0=nx0*r, z0=nz0*r, x1=nx1*r, z1=nz1*r;
  const float ua0=a0*invTwoPi, ua1=a1*invTwoPi;
  const float pu0=(nx0+1)*0.5f, pv0=(nz0+1)*0.5f, pu1=(nx1+1)*0.5f, pv1=(nz1+1)*0.5f;
  *dst++=MeshVertex{x0,y0,z0,nx0,0,nz0,1.f,ua0,0};
  *dst++=MeshVertex{x1,y0,z1,nx1,0,nz1,1.f,ua1,0};
  *dst++=MeshVertex{x0,y1,z0,nx0,0,nz0,1.f,ua0,1};
  *dst++=MeshVertex{x1,y0,z1,nx1,0,nz1,1.f,ua1,0};
  *dst++=MeshVertex{x1,y1,z1,nx1,0,nz1,1.f,ua1,1};
  *dst++=MeshVertex{x0,y1,z0,nx0,0,nz0,1.f,ua0,1};
  *dst++=MeshVertex{0,y1,0,0,1,0,1.f,.5f,.5f};
  *dst++=MeshVertex{x0,y1,z0,0,1,0,1.f,pu0,pv0};
  *dst++=MeshVertex{x1,y1,z1,0,1,0,1.f,pu1,pv1};
  *dst++=MeshVertex{0,y0,0,0,-1,0,1.f,.5f,.5f};
  *dst++=MeshVertex{x1,y0,z1,0,-1,0,1.f,pu1,pv1};
  *dst++=MeshVertex{x0,y0,z0,0,-1,0,1.f,pu0,pv0};
  a0=a1; nx0=nx1; nz0=nz1;
 }
 ++meshBuildCounters.primitives; meshBuildCounters.vertices+=total;
 return m;
}
// A cone along Y, base radius r, height h, apex at +h/2. Segments sides.
// Vertex count = segments * 6 (1 side triangle + 1 base triangle = 2
// triangles = 6 vertices per segment).
inline Mesh coneMesh(float r,float h,int segments=12) {
 Mesh m;
 if(segments<=0) { ++meshBuildCounters.primitives; return m; }
 const std::size_t total=static_cast<std::size_t>(segments)*6;
 m.vertices.resize(total);
 MeshVertex* dst=m.vertices.data();
 constexpr float pi=3.14159265f;
 constexpr float invTwoPi=1.f/(2.f*pi);
 const float slope=r/h; // the side normal tilts outward by atan(slope)
 const float inv=1.f/std::sqrt(1.f+slope*slope);
 const float ny=slope*inv;
 const float y0=-h*0.5f, y1=h*0.5f;
 const float step=2.f*pi/static_cast<float>(segments);
 float a0=0.f, c0=1.f, s0=0.f;
 for(int i=0;i<segments;i++) {
  const float a1=step*static_cast<float>(i+1);
  const float c1=std::cos(a1), s1=std::sin(a1);
  const float x0=c0*r, z0=s0*r, x1=c1*r, z1=s1*r;
  const float nx0=c0*inv, nz0=s0*inv;
  const float nx1=c1*inv, nz1=s1*inv;
  const float ua0=a0*invTwoPi, ua1=a1*invTwoPi, uam=(ua0+ua1)*0.5f;
  const float pu0=(c0+1)*0.5f, pv0=(s0+1)*0.5f, pu1=(c1+1)*0.5f, pv1=(s1+1)*0.5f;
  *dst++=MeshVertex{x0,y0,z0,nx0,ny,nz0,1.f,ua0,0};
  *dst++=MeshVertex{x1,y0,z1,nx1,ny,nz1,1.f,ua1,0};
  *dst++=MeshVertex{0,y1,0,0,1,0,1.f,uam,1};
  *dst++=MeshVertex{0,y0,0,0,-1,0,1.f,.5f,.5f};
  *dst++=MeshVertex{x1,y0,z1,0,-1,0,1.f,pu1,pv1};
  *dst++=MeshVertex{x0,y0,z0,0,-1,0,1.f,pu0,pv0};
  a0=a1; c0=c1; s0=s1;
 }
 ++meshBuildCounters.primitives; meshBuildCounters.vertices+=total;
 return m;
}
// Translate, rotate about Y (radians), then scale (uniform). Rotation is
// applied before translation; the normal rotates with the mesh.
inline void transformMeshInPlace(Mesh& m,float tx,float ty,float tz,float c,float s,float scale,bool rotated) {
 if(!rotated) {
  if(scale==1.f) {
   for(auto& v:m.vertices) { v.x+=tx; v.y+=ty; v.z+=tz; }
  } else {
   for(auto& v:m.vertices) { v.x=v.x*scale+tx; v.y=v.y*scale+ty; v.z=v.z*scale+tz; }
  }
  return;
 }
 MeshVertex* verts=m.vertices.data();
 const std::size_t count=m.vertices.size();
 std::size_t i=0;
#if defined(__ARM_NEON) || defined(__aarch64__)
 const float scaleArr[2]={scale,1.f};
 const float txArr[2]={tx,0.f};
 const float tyArr[2]={ty,0.f};
 const float tzArr[2]={tz,0.f};
 const float32x2_t vScale=vld1_f32(scaleArr);
 const float32x2_t vTx=vld1_f32(txArr);
 const float32x2_t vTy=vld1_f32(tyArr);
 const float32x2_t vTz=vld1_f32(tzArr);
 const float32x2_t vc=vdup_n_f32(c);
 const float32x2_t vs=vdup_n_f32(s);
 for(;i+4<=count;i+=4) {
  if(i+16<count) asm volatile("prfm pstl1keep, [%0]" :: "r"(verts+i+16));
  float32x2x3_t a=vld3_f32(&verts[i].x);
  float32x2x3_t b=vld3_f32(&verts[i+1].x);
  float32x2x3_t c2=vld3_f32(&verts[i+2].x);
  float32x2x3_t d=vld3_f32(&verts[i+3].x);
  auto rot=[&](float32x2x3_t& v) {
   const float32x2_t x=vmul_f32(v.val[0],vScale), y=vfma_f32(vTy,v.val[1],vScale), z=vmul_f32(v.val[2],vScale);
   v.val[0]=vfma_f32(vfma_f32(vTx,x,vc),z,vs); v.val[1]=y; v.val[2]=vfms_f32(vfma_f32(vTz,z,vc),x,vs);
  };
  rot(a); rot(b); rot(c2); rot(d);
  vst3_f32(&verts[i].x,a);
  vst3_f32(&verts[i+1].x,b);
  vst3_f32(&verts[i+2].x,c2);
  vst3_f32(&verts[i+3].x,d);
 }
#endif
 for(;i<count;++i) {
  auto& v=verts[i];
  const float x=v.x*scale, y=v.y*scale, z=v.z*scale;
  v.x=x*c+z*s+tx; v.y=y+ty; v.z=-x*s+z*c+tz;
  const float nx=v.nx*c+v.nz*s, nz=-v.nx*s+v.nz*c;
  v.nx=nx; v.nz=nz;
 }
}
inline Mesh transformMesh(const Mesh& m,float tx,float ty,float tz,float rotY,float scale=1.f) {
 Mesh out=m;
 const bool rotated=(rotY!=0.f);
 transformMeshInPlace(out,tx,ty,tz,rotated?std::cos(rotY):1.f,rotated?std::sin(rotY):0.f,scale,rotated);
 return out;
}
inline Mesh transformMesh(Mesh&& m,float tx,float ty,float tz,float rotY,float scale=1.f) {
 const bool rotated=(rotY!=0.f);
 transformMeshInPlace(m,tx,ty,tz,rotated?std::cos(rotY):1.f,rotated?std::sin(rotY):0.f,scale,rotated);
 return std::move(m);
}
inline Mesh mergeMeshes(const Mesh& a,const Mesh& b) {
 Mesh out;
 out.vertices.reserve(a.vertices.size()+b.vertices.size());
 out.vertices.insert(out.vertices.end(),a.vertices.begin(),a.vertices.end());
 out.vertices.insert(out.vertices.end(),b.vertices.begin(),b.vertices.end());
 return out;
}
inline Mesh mergeMeshes(Mesh&& a,const Mesh& b) {
 a.vertices.reserve(a.vertices.size()+b.vertices.size());
 a.vertices.insert(a.vertices.end(),b.vertices.begin(),b.vertices.end());
 return std::move(a);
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
 Model out;
 out.parts.reserve(a.parts.size()+b.parts.size());
 out.parts.insert(out.parts.end(),a.parts.begin(),a.parts.end());
 out.parts.insert(out.parts.end(),b.parts.begin(),b.parts.end());
 return out;
}
inline Model mergeModels(Model&& a,const Model& b) {
 a.parts.reserve(a.parts.size()+b.parts.size());
 a.parts.insert(a.parts.end(),b.parts.begin(),b.parts.end());
 return std::move(a);
}
inline Model mergeModels(Model&& a,Model&& b) {
 a.parts.reserve(a.parts.size()+b.parts.size());
 a.parts.insert(a.parts.end(),std::make_move_iterator(b.parts.begin()),std::make_move_iterator(b.parts.end()));
 return std::move(a);
}
inline Model mergeModels(const Model& a,Model&& b) {
 Model out;
 out.parts.reserve(a.parts.size()+b.parts.size());
 out.parts.insert(out.parts.end(),a.parts.begin(),a.parts.end());
 out.parts.insert(out.parts.end(),std::make_move_iterator(b.parts.begin()),std::make_move_iterator(b.parts.end()));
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
