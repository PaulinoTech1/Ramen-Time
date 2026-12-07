#pragma once
// Renderer R5 (forgemorph): GPU keyframe playback for the Ramen Forge boss
// assets (gameplay/forge_bosses/). A Forge pose is a blend of two baked
// keyframes, so instead of decoding ~7-10k vertices on the CPU and streaming
// them every frame (~300 KiB/frame), the renderer keeps each keyframe
// resident on the GPU and the vertex shader runs the same blend.
//
// This header is the host-testable half: the raw-data view of one asset
// (pointers into the generated header's own arrays, filled by the hand-written
// glue in each *_tu.cpp), the keyframe selection, the per-keyframe GPU
// packing, and forgeMorphBlend, the CPU statement of the shader math. The
// generated decode() computes
//   q = qa*(1-w) + qb*w;  p = q*scale + center;
//   n = na*(1-w) + nb*w;  n = |n| > 1e-6 ? n/|n| : (0,1,0)
// on the int16 positions and int8 normals; forgeMorphBlend and the shader
// (app/src/main/cpp/gfx.h, FORGE_MORPH) run exactly that on the same
// integers, so the GPU path draws the CPU pose, not an approximation of it.
// tests/forge_morph_tests.cpp holds all 25 assets to that.
#include <cmath>
#include <cstddef>
#include <cstdint>
#include "mesh.h"
namespace ramen {
// The generated ForgeClip without its id/name strings (selection only).
struct ForgeMorphClip { float duration; bool loop; int first; int frames; };
// One generated part: its index list into the unique vertices plus the part
// colour and material the generated pose function passes to ModelPart.
struct ForgeMorphPart { const unsigned short* idx; std::size_t count; float r,g,b,roughness,metalness; int textureSlot; };
struct ForgeMorphAsset {
 int unique{}, frames{};
 float center[3]{}, scale[3]{};
 const short* pos{};          // [frames][unique][3] quantized positions
 const signed char* nrm{};    // [frames][unique][3] quantized normals
 const float* uv{};           // [unique][2]
 const unsigned char* shade{};// [unique]
 const ForgeMorphClip* clips{}; int clipCount{};
 const ForgeMorphPart* parts{}; int partCount{};
 std::size_t engineVertices{}; // sum of part index counts (the pose's vertex count)
};
// One vertex of one keyframe as the GPU stores it: the raw quantized
// position and normal, read as floats (GL_SHORT/GL_BYTE, not normalized).
struct ForgeMorphKeyVertex { std::int16_t qx,qy,qz,pad; std::int8_t nx,ny,nz,pad2; };
static_assert(sizeof(ForgeMorphKeyVertex)==12,"12 B per keyframe vertex (gfx.h attribute layout)");
inline constexpr std::size_t kForgeMorphKeyStride=sizeof(ForgeMorphKeyVertex);
inline constexpr std::size_t kForgeMorphNormalOffset=8;

// The generated pose functions' keyframe selection, verbatim (every asset
// shares it; forge_morph_tests checks the result against the real poses).
inline void forgeMorphKeyframes(const ForgeMorphAsset& asset,int clip,float seconds,int& fa,int& fb,float& w) {
 const ForgeMorphClip& c=asset.clips[clip<0?0:(clip>=asset.clipCount?asset.clipCount-1:clip)];
 int a=0,b=0; w=0.f;
 if(c.loop) { float u=std::fmod(seconds,c.duration); if(u<0.f) u=u+c.duration; const float fp=(u/c.duration)*static_cast<float>(c.frames); a=static_cast<int>(std::floor(fp)); w=fp-static_cast<float>(a); a%=c.frames; b=(a+1)%c.frames; }
 else { const float u=seconds<0.f?0.f:(seconds>c.duration?c.duration:seconds); const float fp=(u/c.duration)*static_cast<float>(c.frames-1); a=static_cast<int>(std::floor(fp)); if(a>c.frames-1) a=c.frames-1; w=fp-static_cast<float>(a); b=a+1<c.frames?a+1:c.frames-1; }
 fa=c.first+a; fb=c.first+b;
}
// Packs keyframe `frame` in engine-vertex order (parts in order, each part's
// index list in order): exactly asset.engineVertices entries.
inline void forgeMorphPackKeyframe(const ForgeMorphAsset& asset,int frame,ForgeMorphKeyVertex* out) {
 std::size_t at=0;
 const std::size_t base=static_cast<std::size_t>(frame)*static_cast<std::size_t>(asset.unique);
 for(int pi=0;pi<asset.partCount;pi++) {
  const ForgeMorphPart& part=asset.parts[pi];
  for(std::size_t i=0;i<part.count;i++) {
   const std::size_t u=base+part.idx[i];
   const short* p=asset.pos+u*3; const signed char* n=asset.nrm+u*3;
   out[at++]=ForgeMorphKeyVertex{p[0],p[1],p[2],0,n[0],n[1],n[2],0};
  }
 }
}
// The shader's blend on the CPU (same operations, same order as decode()):
// position before placement, unit normal.
inline void forgeMorphBlend(const ForgeMorphAsset& asset,const ForgeMorphKeyVertex& va,const ForgeMorphKeyVertex& vb,float w,float out[3],float normal[3]) {
 const float one=1.f-w;
 const std::int16_t qa[3]={va.qx,va.qy,va.qz}, qb[3]={vb.qx,vb.qy,vb.qz};
 const std::int8_t na[3]={va.nx,va.ny,va.nz}, nb[3]={vb.nx,vb.ny,vb.nz};
 float nr[3];
 for(int k=0;k<3;k++) {
  const float q=static_cast<float>(qa[k])*one+static_cast<float>(qb[k])*w; const float s=q*asset.scale[k]; out[k]=s+asset.center[k];
  const float a=static_cast<float>(na[k])*one; const float b=static_cast<float>(nb[k])*w; nr[k]=a+b;
 }
 const float x2=nr[0]*nr[0]; const float y2=nr[1]*nr[1]; const float z2=nr[2]*nr[2]; const float sum=x2+y2+z2; float len=std::sqrt(sum);
 if(!(len>1e-6f)) { nr[0]=0.f; nr[1]=1.f; nr[2]=0.f; len=1.f; }
 for(int k=0;k<3;k++) normal[k]=nr[k]/len;
}
// The frame-independent attributes (part colour/material, per-vertex uv and
// shade) as an ordinary local-space Model in engine-vertex order; geometry is
// keyframe 0 at weight 0. The GPU base buffer is this model packed once; the
// shader replaces its position and normal with the blended keyframes.
inline Model forgeMorphBaseModel(const ForgeMorphAsset& asset) {
 Model m; m.parts.reserve(static_cast<std::size_t>(asset.partCount));
 for(int pi=0;pi<asset.partCount;pi++) {
  const ForgeMorphPart& part=asset.parts[pi];
  Mesh mesh; mesh.vertices.reserve(part.count);
  for(std::size_t i=0;i<part.count;i++) {
   const int u=part.idx[i];
   const short* p=asset.pos+static_cast<std::size_t>(u)*3; const signed char* n=asset.nrm+static_cast<std::size_t>(u)*3;
   const ForgeMorphKeyVertex kv{p[0],p[1],p[2],0,n[0],n[1],n[2],0};
   float xyz[3],nn[3]; forgeMorphBlend(asset,kv,kv,0.f,xyz,nn);
   mesh.vertices.push_back(MeshVertex{xyz[0],xyz[1],xyz[2],nn[0],nn[1],nn[2],static_cast<float>(asset.shade[u])/255.f,asset.uv[u*2],asset.uv[u*2+1]});
  }
  m.parts.push_back(ModelPart{std::move(mesh),part.r,part.g,part.b,part.roughness,part.metalness,part.textureSlot});
 }
 return m;
}
// applyHitFlash's sanitizer (material_kit.h): NaN or out-of-range reads as no flash.
inline float forgeMorphFlash(float hitFlash) {
 if(!std::isfinite(hitFlash)) return 0.f;
 return hitFlash<0.f?0.f:(hitFlash>1.f?1.f:hitFlash);
}
} // namespace ramen
