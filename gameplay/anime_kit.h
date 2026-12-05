// Anime Worcester shared art vocabulary (Stage B). Hand-authored
// procedural geometry through the existing Mesh/Model representation:
// no converter, no asset files, no runtime dependency. Every builder
// is a pure function of its inputs (local space, deterministic, no
// save change, no cars), following the material-kit pattern. The
// representation already supports custom triangle geometry with
// correct normals, UVs, and per-part materials (see the Stage A
// audit); Stage B proves the art direction with one character
// (June, slot 0) before Stage E coordinates a converter with
// Ramen Forge. Stage E (2026-11-14) consolidates this header as
// the ONE shared vocabulary home for the three shipped
// prototypes (June figure, Golden Phase 1, Market showcase):
// generic builders unprefixed, figure builders anime-prefixed,
// environment builders in scenes/market_showcase.h reusing the
// generic builders here. No converter is built in the game
// repo; Ramen Forge is the pipeline, coordinated through
// docs/art/RAMEN_FORGE_COORDINATION.md. Provenance: all geometry here is original, authored
// in code for this game; no copied or proprietary art.
// Conventions (style guide section 11): Y-up, front +z, base y=0,
// models authored in LOCAL space and placed with transformMesh.
// validMesh must hold for every mesh these builders emit.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "arena.h"
#include "mesh.h"
namespace ramen {
// --- Material families (style guide section 4) ---
// Per-part roughness/metalness. Skin is mostly diffuse with a
// restrained specular; hair carries one controlled highlight band;
// fabric is matte; metal is sharp.
inline constexpr float kAnimeSkinRough=0.75f;
inline constexpr float kAnimeHairRough=0.5f;
inline constexpr float kAnimeFabricRough=0.9f;
inline constexpr float kAnimeMetalRough=0.35f;
inline constexpr float kAnimeMetalMetal=0.8f;
// June's hair colour (Stage B choice, revisable on device evidence):
// dark warm brown, distinct from the skin, the blue headband, and
// Wren's purple hair. Recorded here, not guessed per call site.
inline constexpr float kJuneHairR[3]={0.28f,0.18f,0.12f};
// --- Generic sculpted-geometry builders ---
struct LathePoint { float y{}; float radius{}; };
// Surface of revolution about the Y axis through the profile points
// (bottom to top), with an elliptical cross-section (xScale, zScale).
// Normals follow the profile slope, corrected for the elliptical
// scale, so shading is smooth, not faceted. A full revolution with a
// nonzero endpoint radius is closed with a cap fan; a partial
// revolution (a0..a1) stays open, for cloth panels and hair bands
// whose edges tuck or read as cloth. Degenerate pole rings (radius
// 0) emit fans, never degenerate triangles.
// Leaf builders that construct vertices directly (latheMesh,
// arcStripMesh, flatStarMesh, flatSunMesh) count one primitive and
// their vertices into meshBuildCounters, the same contract as the
// mesh.h builders; transforms and merges never count. Composed
// builders are covered transitively through their leaves.
inline Mesh latheMesh(const std::vector<LathePoint>& profile,int segments,float xScale=1.f,float zScale=1.f,float a0=0.f,float a1=6.2831853f) {
 Mesh m;
 if(profile.size()<2 || segments<3) return m;
 const float pi=3.14159265f;
 const bool full=std::abs((a1-a0)-2.f*pi)<0.001f;
 auto ringPoint=[&](const LathePoint& p,float theta,float nx,float ny,float nz,float u,float v) {
  return MeshVertex{p.radius*std::cos(theta)*xScale,p.y,p.radius*std::sin(theta)*zScale,nx,ny,nz,1.f,u,v};
 };
 // Per-profile-point normals from the profile slope: the tangent in
 // (radius, y) space is (dr, dy); the outward normal is (dy, -dr),
 // normalized, then mapped to 3D and corrected for the elliptical
 // scale by the inverse-scale rule, renormalized.
 std::vector<std::array<float,2>> slope(profile.size());
 for(std::size_t i=0;i<profile.size();i++) {
  const std::size_t a=i==0?0:i-1, b=i+1>=profile.size()?profile.size()-1:i+1;
  const float dr=profile[b].radius-profile[a].radius, dy=profile[b].y-profile[a].y;
  const float len=std::sqrt(dr*dr+dy*dy);
  slope[i]={len>1e-6f?dy/len:1.f,len>1e-6f?-dr/len:0.f}; // (radial, y)
 }
 auto normalAt=[&](std::size_t i,float theta) {
  const float nr=slope[i][0], ny=slope[i][1];
  float nx=nr*std::cos(theta)/xScale, nz=nr*std::sin(theta)/zScale;
  const float len=std::sqrt(nx*nx+ny*ny+nz*nz);
  if(len<1e-6f) return std::array<float,3>{0.f,1.f,0.f};
  return std::array<float,3>{nx/len,ny/len,nz/len};
 };
 for(std::size_t i=0;i+1<profile.size();i++) {
  const LathePoint& pa=profile[i]; const LathePoint& pb=profile[i+1];
  const float va=static_cast<float>(i)/static_cast<float>(profile.size()-1);
  const float vb=static_cast<float>(i+1)/static_cast<float>(profile.size()-1);
  for(int j=0;j<segments;j++) {
   const float t0=a0+(a1-a0)*static_cast<float>(j)/static_cast<float>(segments);
   const float t1=a0+(a1-a0)*static_cast<float>(j+1)/static_cast<float>(segments);
   const float u0=static_cast<float>(j)/static_cast<float>(segments), u1=static_cast<float>(j+1)/static_cast<float>(segments);
   const auto na0=normalAt(i,t0), na1=normalAt(i,t1), nb0=normalAt(i+1,t0), nb1=normalAt(i+1,t1);
   if(pa.radius<=0.0001f && pb.radius<=0.0001f) continue;
   if(pa.radius<=0.0001f) {
    // Lower pole fan: pole point, then the upper ring.
    const auto pole=ringPoint(pa,t0,0.f,-1.f,0.f,(u0+u1)/2,va);
    m.vertices.insert(m.vertices.end(),{pole,
     ringPoint(pb,t1,nb1[0],nb1[1],nb1[2],u1,vb),ringPoint(pb,t0,nb0[0],nb0[1],nb0[2],u0,vb)});
   } else if(pb.radius<=0.0001f) {
    const auto pole=ringPoint(pb,t0,0.f,1.f,0.f,(u0+u1)/2,vb);
    m.vertices.insert(m.vertices.end(),{pole,
     ringPoint(pa,t0,na0[0],na0[1],na0[2],u0,va),ringPoint(pa,t1,na1[0],na1[1],na1[2],u1,va)});
   } else {
    const auto a=ringPoint(pa,t0,na0[0],na0[1],na0[2],u0,va), b=ringPoint(pa,t1,na1[0],na1[1],na1[2],u1,va);
    const auto c=ringPoint(pb,t0,nb0[0],nb0[1],nb0[2],u0,vb), d=ringPoint(pb,t1,nb1[0],nb1[1],nb1[2],u1,vb);
    m.vertices.insert(m.vertices.end(),{a,b,c,b,d,c});
   }
  }
 }
 if(full) {
  // Cap fans for open ends: a centre vertex plus a ring fan.
  for(int end=0;end<2;end++) {
   const std::size_t i=end==0?0:profile.size()-1;
   const LathePoint& p=profile[i];
   if(p.radius<=0.0001f) continue;
   const float ny=end==0?-1.f:1.f;
   const float v=static_cast<float>(i)/static_cast<float>(profile.size()-1);
   for(int j=0;j<segments;j++) {
    const float t0=a0+(a1-a0)*static_cast<float>(j)/static_cast<float>(segments);
    const float t1=a0+(a1-a0)*static_cast<float>(j+1)/static_cast<float>(segments);
    const MeshVertex centre{0.f,p.y,0.f,0.f,ny,0.f,1.f,.5f,v};
    const auto a=ringPoint(p,t0,0.f,ny,0.f,(std::cos(t0)+1.f)/2,(std::sin(t0)+1.f)/2);
    const auto b=ringPoint(p,t1,0.f,ny,0.f,(std::cos(t1)+1.f)/2,(std::sin(t1)+1.f)/2);
    if(end==0) m.vertices.insert(m.vertices.end(),{centre,b,a});
    else m.vertices.insert(m.vertices.end(),{centre,a,b});
   }
  }
 }
 ++meshBuildCounters.primitives; meshBuildCounters.vertices+=m.vertices.size();
 return m;
}
// Ellipsoid: a UV sphere scaled per axis, with normals corrected by
// the inverse-scale rule and renormalized, so the lighting stays
// correct under non-uniform scale.
inline Mesh ellipsoidMesh(float rx,float ry,float rz,int latSegments=6,int lonSegments=8) {
 Mesh m=sphereMesh(1.f,latSegments,lonSegments);
 for(auto& v:m.vertices) {
  v.x*=rx; v.y*=ry; v.z*=rz;
  const float nx=v.nx/rx, ny=v.ny/ry, nz=v.nz/rz;
  const float len=std::sqrt(nx*nx+ny*ny+nz*nz);
  v.nx=nx/len; v.ny=ny/len; v.nz=nz/len;
 }
 return m;
}
// A flat strip following an elliptical arc in the XY plane, facing
// +z, with a front and a back face (robust whether or not culling is
// enabled). Used for brows, mouths, and eye crescents. rotZ rotates
// the arc in its plane (brow slant); width is the radial thickness;
// depth is the z thickness.
inline Mesh arcStripMesh(float cx,float cy,float z,float rx,float ry,float a0,float a1,int segments,float width,float depth,float rotZ=0.f) {
 Mesh m;
 if(segments<1) return m;
 const float cr=std::cos(rotZ), sr=std::sin(rotZ);
 auto pt=[&](float t,float inset,float zz,float nx,float ny,float nz,float u,float v) {
  const float ex=(rx-inset)*std::cos(t), ey=(ry-inset)*std::sin(t);
  return MeshVertex{cx+ex*cr-ey*sr,cy+ex*sr+ey*cr,zz,nx,ny,nz,1.f,u,v};
 };
 for(int j=0;j<segments;j++) {
  const float t0=a0+(a1-a0)*static_cast<float>(j)/static_cast<float>(segments);
  const float t1=a0+(a1-a0)*static_cast<float>(j+1)/static_cast<float>(segments);
  const float u0=static_cast<float>(j)/static_cast<float>(segments), u1=static_cast<float>(j+1)/static_cast<float>(segments);
  const float zf=z+depth/2, zb=z-depth/2;
  const auto f00=pt(t0,0,zf,0,0,1,u0,0), f01=pt(t0,width,zf,0,0,1,u0,1);
  const auto f10=pt(t1,0,zf,0,0,1,u1,0), f11=pt(t1,width,zf,0,0,1,u1,1);
  const auto b00=pt(t0,0,zb,0,0,-1,u0,0), b01=pt(t0,width,zb,0,0,-1,u0,1);
  const auto b10=pt(t1,0,zb,0,0,-1,u1,0), b11=pt(t1,width,zb,0,0,-1,u1,1);
  m.vertices.insert(m.vertices.end(),{f00,f10,f01,f10,f11,f01,b00,b01,b10,b10,b01,b11});
 }
 ++meshBuildCounters.primitives; meshBuildCounters.vertices+=m.vertices.size();
 return m;
}
// Rotation about the X or Z axis (transformMesh only rotates about
// Y). Positions and normals rotate together; used to pose lathed
// limbs about their shoulder pivot.
inline Mesh rotateMeshX(const Mesh& m,float angle) {
 Mesh out=m;
 const float c=std::cos(angle), s=std::sin(angle);
 for(auto& v:out.vertices) {
  const float y=v.y*c-v.z*s, z=v.y*s+v.z*c;
  const float ny=v.ny*c-v.nz*s, nz=v.ny*s+v.nz*c;
  v.y=y; v.z=z; v.ny=ny; v.nz=nz;
 }
 return out;
}
inline Mesh rotateMeshZ(const Mesh& m,float angle) {
 Mesh out=m;
 const float c=std::cos(angle), s=std::sin(angle);
 for(auto& v:out.vertices) {
  const float x=v.x*c-v.y*s, y=v.x*s+v.y*c;
  const float nx=v.nx*c-v.ny*s, ny=v.nx*s+v.ny*c;
  v.x=x; v.y=y; v.nx=nx; v.ny=ny;
 }
 return out;
}
// Rotate about a pivot in the XY plane (shoulder/elbow posing).
inline Mesh pivotRotateZ(const Mesh& m,float px,float py,float angle) {
 Mesh out=m;
 for(auto& v:out.vertices) { v.x-=px; v.y-=py; }
 out=rotateMeshZ(out,angle);
 for(auto& v:out.vertices) { v.x+=px; v.y+=py; }
 return out;
}
// Non-uniform scale (Stage F silhouette variants): positions scale
// per axis, normals follow the inverse-scale rule and renormalize,
// exactly as ellipsoidMesh does. The identity scale returns the
// mesh untouched, so the standard variant is byte-identical to an
// unscaled build. Only rigid marks scale this way (hair, headwear,
// back items, symbol reliefs): parts with baked pose offsets
// (legs, arms) scale their geometry-defining coordinates inside
// their builders, so pose offsets stay unscaled and the
// shader-tag equivalence holds.
inline Mesh scaleMesh(const Mesh& m,float sx,float sy,float sz) {
 if(sx==1.f && sy==1.f && sz==1.f) return m;
 Mesh out=m;
 for(auto& v:out.vertices) {
  v.x*=sx; v.y*=sy; v.z*=sz;
  const float nx=v.nx/sx, ny=v.ny/sy, nz=v.nz/sz;
  const float len=std::sqrt(nx*nx+ny*ny+nz*nz);
  if(len<1e-6f) { v.nx=0.f; v.ny=1.f; v.nz=0.f; }
  else { v.nx=nx/len; v.ny=ny/len; v.nz=nz/len; }
 }
 return out;
}
// A feather vane: a tapered, pointed-oval flat form, base at y=0,
// tip at y=len, width along x, thin in z. A lathe with an elliptical
// cross-section, so the vane has a rounded shaft end and a pointed
// tip. Callers rotate it into wing fans and tail plumes (Stage C
// Golden Phase 1; Stage F regional bosses reuse it). A 4-point
// profile at 5 segments is 90 vertices plus the base cap.
inline Mesh featherMesh(float len,float wid,float thick,int segments=5) {
 const float hw=wid/2;
 return latheMesh({{0.f,0.04f},{len*0.18f,hw},{len*0.55f,hw},{len,0.f}},segments,1.f,thick/wid);
}
// --- Figure vocabulary (style guide sections 2-3, 6) ---
// All figure builders work in LOCAL space: the figure stands at the
// origin, front +z, base y=0, total height about 1.6 (the existing
// figure height, preserved so collision, camera fit, and trigger
// geometry do not move). Proportions: 5 head-heights. Head height
// 0.32, shoulder width about 0.36, legs 45% of height, torso 30%.
// Head-local builders (head, face, hair, headband) centre the head
// at the origin; the figure builder translates them to the head
// centre (kAnimeHeadY).
inline constexpr float kAnimeFigureHeight=1.6f;
inline constexpr float kAnimeHeadHeight=0.32f;
inline constexpr float kAnimeHeadY=1.40f; // head centre in figure space
inline constexpr float kAnimeHeadZ=0.01f;
// Head: a shaped lathe, not a sphere. The profile runs neck, jaw,
// cheeks (widest), brow, cranium, crown: a recognizable facial
// structure with a tapered jaw. The nose hint is a small form
// merged into the head part (same skin material). No ears in Stage
// B: at gameplay distance they do not read, and the hair masses
// cover the sides. width scales x/z, headY scales the head's own
// height (tall variant only); the defaults reproduce June exactly.
inline Mesh animeHeadMesh(float width=1.f,float headY=1.f) {
 const float h=kAnimeHeadHeight/2; // 0.16: head-local half height
 Mesh m=latheMesh({{(-h-0.02f)*headY,0.05f*width},{(-h+0.02f)*headY,0.10f*width},{(-h+0.06f)*headY,0.135f*width},{0.0f,0.155f*width},{0.04f*headY,0.15f*width},{0.08f*headY,0.135f*width},{0.12f*headY,0.09f*width},{h*headY,0.0f}},10,1.f,0.92f);
 // Nose hint: a minimal form on the face centre line, proud of the
 // surface by a hair, so the face reads as a face, not a mask.
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.016f*width,0.024f*headY,0.014f*width,4,6),0.f,-0.035f*headY,0.128f*width,0));
 return m;
}
// Expressions, bounded set (style guide section 3). The mechanism
// is facial-component geometry in the single dark face part: eyes,
// brows, and mouth are shaped pieces whose geometry changes with
// the expression. No facial rig, no new part, no texture swap.
enum class FaceExpression { Neutral, Happy, Determined, Hurt };
// One eye: a dark crescent (an arc strip with a gap at the upper
// outer side) plus a small pupil low in the crescent. The gap and
// the skin showing through the crescent are the highlight mark:
// the eye is shaped, not a flat dot. mirror flips the gap side.
// width/headY scale the eye with the head it sits on.
inline Mesh animeEyeMesh(float cx,float cy,float cz,bool mirror,float width=1.f,float headY=1.f) {
 const float pi=3.14159265f;
 // Crescent: 270 degrees of arc, gap centred on the upper outer
 // side (45 degrees for the left eye, mirrored for the right).
 const float gapCentre=mirror?pi*0.25f:pi*0.75f;
 const float a0=gapCentre+pi*0.25f, a1=gapCentre+pi*1.75f;
 Mesh m=arcStripMesh(cx,cy,cz,0.026f*width,0.034f*headY,a0,a1,5,0.012f*width,0.02f*width);
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.011f*width,0.016f*headY,0.006f*width,3,4),cx,cy-0.008f*headY,cz+0.002f*width,0));
 return m;
}
// The face: two eyes, two brows, one mouth, all in head-local
// space, placed on the head's front surface (the head lathe's
// front z at each feature height, embedded 0.002 so nothing
// floats or z-fights). Brow slant and mouth curvature carry the
// expression; the eyes change shape for Happy (closed arcs).
// width/headY scale the features with the head (the surface
// ellipsoid scales with them, so features stay registered); the
// defaults reproduce June's exact face.
inline Mesh animeFaceMesh(FaceExpression expr,float width=1.f,float headY=1.f) {
 Mesh m;
 const float eyeY=0.005f*headY, browY=0.055f*headY, mouthY=-0.075f*headY;
 const float eyeX=0.062f*width;
 // Front surface z of the head lathe at each feature height
 // (ellipsoid approximation of the profile: rx 0.155, rz 0.143).
 auto surfZ=[&](float x,float y) {
  const float rx=0.155f*width, rz=0.1426f*width, ry=0.16f*headY;
  const float q=1.f-(x*x)/(rx*rx)-(y*y)/(ry*ry);
  return q>0.f?rz*std::sqrt(q):0.05f*width;
 };
 if(expr==FaceExpression::Happy) {
  // Closed happy eyes: upward arcs. Brows raised arcs. Wide smile.
  const float pi=3.14159265f;
  m=mergeMeshes(m,arcStripMesh(-eyeX,eyeY,surfZ(-eyeX,eyeY)-0.004f*width,0.03f*width,0.024f*headY,pi*0.15f,pi*0.85f,4,0.011f*width,0.02f*width));
  m=mergeMeshes(m,arcStripMesh(eyeX,eyeY,surfZ(eyeX,eyeY)-0.004f*width,0.03f*width,0.024f*headY,pi*0.15f,pi*0.85f,4,0.011f*width,0.02f*width));
  m=mergeMeshes(m,arcStripMesh(-eyeX,browY+0.012f*headY,surfZ(-eyeX,browY)-0.004f*width,0.034f*width,0.02f*headY,pi*0.2f,pi*0.8f,3,0.009f*width,0.02f*width));
  m=mergeMeshes(m,arcStripMesh(eyeX,browY+0.012f*headY,surfZ(eyeX,browY)-0.004f*width,0.034f*width,0.02f*headY,pi*0.2f,pi*0.8f,3,0.009f*width,0.02f*width));
  m=mergeMeshes(m,arcStripMesh(0.f,mouthY+0.018f*headY,surfZ(0.f,mouthY)-0.004f*width,0.045f*width,0.032f*headY,pi*1.1f,pi*1.9f,5,0.011f*width,0.02f*width));
  return m;
 }
 // Eyes: crescent + pupil for Neutral, Determined, Hurt.
 m=mergeMeshes(m,animeEyeMesh(-eyeX,eyeY,surfZ(-eyeX,eyeY)-0.004f*width,false,width,headY));
 m=mergeMeshes(m,animeEyeMesh(eyeX,eyeY,surfZ(eyeX,eyeY)-0.004f*width,true,width,headY));
 const float pi=3.14159265f;
 if(expr==FaceExpression::Determined) {
  // Brows slant down toward the centre: the Determined signal.
  // rotZ negative on the left brow, positive on the right, so the
  // inner ends drop. Mouth: a short firm bar.
  m=mergeMeshes(m,arcStripMesh(-eyeX,browY,surfZ(-eyeX,browY)-0.004f*width,0.034f*width,0.016f*headY,pi*0.15f,pi*0.85f,3,0.01f*width,0.02f*width,-0.38f));
  m=mergeMeshes(m,arcStripMesh(eyeX,browY,surfZ(eyeX,browY)-0.004f*width,0.034f*width,0.016f*headY,pi*0.15f,pi*0.85f,3,0.01f*width,0.02f*width,0.38f));
  m=mergeMeshes(m,arcStripMesh(0.f,mouthY,surfZ(0.f,mouthY)-0.004f*width,0.03f*width,0.012f*headY,pi*0.05f,pi*0.95f,3,0.009f*width,0.02f*width));
 } else if(expr==FaceExpression::Hurt) {
  // Brows slant up toward the centre (worried); mouth a small
  // downturned arc (frown: the arc opens downward).
  m=mergeMeshes(m,arcStripMesh(-eyeX,browY,surfZ(-eyeX,browY)-0.004f*width,0.034f*width,0.016f*headY,pi*0.15f,pi*0.85f,3,0.01f*width,0.02f*width,0.38f));
  m=mergeMeshes(m,arcStripMesh(eyeX,browY,surfZ(eyeX,browY)-0.004f*width,0.034f*width,0.016f*headY,pi*0.15f,pi*0.85f,3,0.01f*width,0.02f*width,-0.38f));
  m=mergeMeshes(m,arcStripMesh(0.f,mouthY-0.012f*headY,surfZ(0.f,mouthY)-0.004f*width,0.028f*width,0.02f*headY,pi*0.1f,pi*0.9f,4,0.009f*width,0.02f*width));
 } else {
  // Neutral: level brows, small straight mouth.
  m=mergeMeshes(m,arcStripMesh(-eyeX,browY,surfZ(-eyeX,browY)-0.004f*width,0.034f*width,0.016f*headY,pi*0.15f,pi*0.85f,3,0.01f*width,0.02f*width));
  m=mergeMeshes(m,arcStripMesh(eyeX,browY,surfZ(eyeX,browY)-0.004f*width,0.034f*width,0.016f*headY,pi*0.15f,pi*0.85f,3,0.01f*width,0.02f*width));
  m=mergeMeshes(m,arcStripMesh(0.f,mouthY,surfZ(0.f,mouthY)-0.004f*width,0.026f*width,0.012f*headY,pi*1.15f,pi*1.85f,3,0.009f*width,0.02f*width));
 }
 return m;
}
// Hair, sectioned (style guide section 3): bangs, sides, back, and
// crown as distinct shaped masses, in head-local space. The back
// mass hangs below the head, so June reads from behind; the side
// locks frame the face; the bangs band stops above the brows so
// expressions stay visible. The headband (a separate part) sits
// over the top of the bangs.
inline Mesh animeHairMesh() {
 const float pi=3.14159265f;
 Mesh m;
 // Crown cap: covers the top and back of the head.
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.165f,0.15f,0.15f,5,8),0.f,0.045f,-0.02f,0));
 // Back mass: a curtain hanging below the head to the shoulders.
 // Profile bottom-to-top so the pole fan closes the tip downward.
 m=mergeMeshes(m,transformMesh(latheMesh({{-0.36f,0.0f},{-0.33f,0.05f},{-0.24f,0.12f},{-0.12f,0.145f},{0.0f,0.13f}},8,1.f,0.7f),0.f,0.02f,-0.075f,0));
 // Side locks: two masses framing the face, ending below the jaw.
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.045f,0.11f,0.05f,4,6),-0.135f,-0.06f,0.01f,0));
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.045f,0.11f,0.05f,4,6),0.135f,-0.06f,0.01f,0));
 // Bangs: a partial-lathe band across the forehead, front only
 // (theta 20..160 degrees, centred on +z), stopping above the
 // brows. Slightly proud of the head surface.
 m=mergeMeshes(m,latheMesh({{0.07f,0.158f},{0.10f,0.163f},{0.13f,0.15f}},8,1.f,0.92f,pi*0.11f,pi*0.89f));
 return m;
}
// Torso: a tapered lathe, figure-local (y 0.68..1.22). Shoulders
// wide, waist narrow, hips flaring: a shaped torso, not a box.
// Elliptical: wider than deep. 8 segments (Stage F: trimmed from
// 10 to fit the decided 5000-vertex player budget; the profile is
// unchanged, so the silhouette and waist/shoulder landmarks hold).
// width scales the profile radii, bodyY the profile heights.
inline Mesh animeTorsoMesh(float width=1.f,float bodyY=1.f) {
 return latheMesh({{0.68f*bodyY,0.15f*width},{0.78f*bodyY,0.125f*width},{0.88f*bodyY,0.115f*width},{0.98f*bodyY,0.13f*width},{1.08f*bodyY,0.15f*width},{1.16f*bodyY,0.165f*width},{1.20f*bodyY,0.12f*width},{1.22f*bodyY,0.06f*width}},8,1.05f,0.78f);
}
// One leg (thigh + shin lathe, figure-local) plus a shaped shoe:
// an elongated ellipsoid toe with a heel block, so the footwear
// reads as a distinct shape from the leg. side is -1 (left) or +1
// (right); swing/lunge are the pose offsets, applied as z shifts
// exactly as the legacy builder does, so the shader tags reproduce
// the walk. width/bodyY scale the geometry only: swing, lunge,
// and legDrop stay unscaled, so the pose reads identically for
// every silhouette variant.
inline Mesh animeLegMesh(float side,float swing,float lunge,float legDrop,float width=1.f,float bodyY=1.f) {
 Mesh m=transformMesh(latheMesh({{0.06f*bodyY,0.045f*width},{0.30f*bodyY,0.055f*width},{0.48f*bodyY,0.07f*width},{0.68f*bodyY,0.075f*width},{0.72f*bodyY,0.05f*width}},8,1.f,0.9f),side*0.085f*width,-legDrop,swing+lunge,0);
 // Shoe: toe ellipsoid pointing forward, heel at the back. The shoe
 // stays planted on the floor in every state (centre 0.04*bodyY, half
 // height 0.04*bodyY, bottom exactly 0): the legacy foot never takes
 // the dodge drop, only the thigh and shin do, and the anime shoe
 // must keep the same contract or the dodge sinks it below the floor
 // (Stage G: the shoe dipped to -0.04 in every slot while dodging).
 for(auto& v:m.vertices) v.v=.27f+.69f*v.v;
 Mesh shoe=transformMesh(ellipsoidMesh(0.055f*width,0.04f*bodyY,0.10f*width,4,6),side*0.085f*width,0.04f*bodyY,swing+lunge+0.03f,0);
 for(auto& v:shoe.vertices) {
  v.v=.03f+.20f*std::clamp(v.y/(.08f*bodyY),0.f,1.f);
  v.shade*=.80f+.20f*std::max(0.f,v.ny);
 }
 m=mergeMeshes(m,shoe);
 return m;
}
// One arm: a tapered lathe from shoulder to wrist plus a shaped
// hand (a mitten/paddle ellipsoid with a thumb hint), posed by
// state. The arm is built hanging at the side, then rotated about
// the shoulder pivot: raised while charging, out to the sides
// while dodging. swing is the walk z shift, applied after the
// rotation, exactly as the legacy builder does. width/bodyY scale
// the geometry and the shoulder pivot only: swing, yOff, and zOff
// stay unscaled, so the pose reads identically for every variant.
// Guard (play-test 2026-11-16): both forearms swing forward and in, so
// the hands cross in front of the face, a brace that reads from the
// top-down camera. Charge and dodge poses win if they overlap.
inline Mesh animeArmMesh(float side,float swing,float yOff,float zOff,bool charging,bool dodging,float width=1.f,float bodyY=1.f,bool guarding=false) {
 const float shoulderX=side*0.20f*width, shoulderY=1.12f*bodyY;
 Mesh m=transformMesh(latheMesh({{0.66f*bodyY,0.032f*width},{0.85f*bodyY,0.04f*width},{1.02f*bodyY,0.048f*width},{1.12f*bodyY,0.05f*width}},8),shoulderX,0.f,0.f,0);
 // Hand: a flattened paddle with a thumb bump on the inner side.
 Mesh hand=transformMesh(ellipsoidMesh(0.042f*width,0.06f*bodyY,0.028f*width,4,6),shoulderX,0.60f*bodyY,0.01f*width,0);
 hand=mergeMeshes(hand,transformMesh(ellipsoidMesh(0.014f*width,0.028f*bodyY,0.014f*width,3,4),shoulderX-side*0.04f*width,0.62f*bodyY,0.02f*width,0));
 m=mergeMeshes(m,hand);
 if(charging) m=pivotRotateZ(m,shoulderX,shoulderY,side*2.1f); // raised to head height, matching the legacy charge pose read
 else if(dodging) m=pivotRotateZ(m,shoulderX,shoulderY,side*1.35f); // out to the side, just below horizontal
 else if(guarding) {
  m=pivotRotateZ(m,shoulderX,shoulderY,-side*0.38f); // in toward the centre line
  for(auto& v:m.vertices) v.y-=shoulderY;
  m=rotateMeshX(m,-1.9f); // forward and a little above horizontal: hands meet in front of the face
  for(auto& v:m.vertices) v.y+=shoulderY;
 }
 m=transformMesh(m,0.f,yOff,zOff+swing,0);
 return m;
}
// --- Symbol reliefs (Stage F) ---
// Each template's symbol as a small geometric mark on the apron
// chest, readable without colour (style guide section 6). Reliefs
// are built centred on the origin, facing +z, about 0.09 across,
// base at z 0 extending proud in +z; the apron builder scales and
// places them. Symbol ids match kProfileSymbols order.
inline Mesh flatStarMesh(float radius,float inner,float depth) {
 Mesh m;
 const float pi=3.14159265f;
 auto pt=[&](int k,float z,float nz) {
  const float a=pi*0.5f+static_cast<float>(k)*pi/5.f;
  const float r=(k%2==0)?radius:inner;
  const float x=r*std::cos(a), y=r*std::sin(a);
  return MeshVertex{x,y,z,0.f,0.f,nz,1.f,(x/radius+1.f)/2,(y/radius+1.f)/2};
 };
 for(int k=0;k<10;k++) {
  const int n=(k+1)%10;
  m.vertices.insert(m.vertices.end(),{MeshVertex{0.f,0.f,depth,0.f,0.f,1.f,1.f,.5f,.5f},pt(k,depth,1.f),pt(n,depth,1.f)});
  m.vertices.insert(m.vertices.end(),{MeshVertex{0.f,0.f,0.f,0.f,0.f,-1.f,1.f,.5f,.5f},pt(n,0.f,-1.f),pt(k,0.f,-1.f)});
 }
 ++meshBuildCounters.primitives; meshBuildCounters.vertices+=m.vertices.size();
 return m;
}
inline Mesh flatSunMesh(float discR,float rayR,float depth) {
 Mesh m;
 const float pi=3.14159265f;
 auto discPt=[&](float a,float z,float nz) {
  return MeshVertex{discR*std::cos(a),discR*std::sin(a),z,0.f,0.f,nz,1.f,(std::cos(a)+1.f)/2,(std::sin(a)+1.f)/2};
 };
 for(int k=0;k<8;k++) {
  const float a0=2.f*pi*static_cast<float>(k)/8.f, a1=2.f*pi*static_cast<float>(k+1)/8.f;
  m.vertices.insert(m.vertices.end(),{MeshVertex{0.f,0.f,depth,0.f,0.f,1.f,1.f,.5f,.5f},discPt(a0,depth,1.f),discPt(a1,depth,1.f)});
  m.vertices.insert(m.vertices.end(),{MeshVertex{0.f,0.f,0.f,0.f,0.f,-1.f,1.f,.5f,.5f},discPt(a1,0.f,-1.f),discPt(a0,0.f,-1.f)});
 }
 for(int k=0;k<8;k++) {
  const float a=2.f*pi*(static_cast<float>(k)+0.5f)/8.f, w=0.07f;
  const float rb=discR+0.002f;
  auto rayPt=[&](float r,float ang,float z,float nz) {
   return MeshVertex{r*std::cos(ang),r*std::sin(ang),z,0.f,0.f,nz,1.f,(r*std::cos(ang)/rayR+1.f)/2,(r*std::sin(ang)/rayR+1.f)/2};
  };
  m.vertices.insert(m.vertices.end(),{rayPt(rb,a-w,depth,1.f),rayPt(rayR,a,depth,1.f),rayPt(rb,a+w,depth,1.f)});
  m.vertices.insert(m.vertices.end(),{rayPt(rb,a-w,0.f,-1.f),rayPt(rb,a+w,0.f,-1.f),rayPt(rayR,a,0.f,-1.f)});
 }
 ++meshBuildCounters.primitives; meshBuildCounters.vertices+=m.vertices.size();
 return m;
}
// One template's symbol relief. Symbol ids match kProfileSymbols:
// 0 bowl, 1 moon, 2 feather, 3 star, 4 lantern, 5 wave, 6 flame,
// 7 leaf, 8 sun, 9 spoon, 10 egg, 11 chopsticks. Out-of-range ids
// read as the bowl, so a bad symbol never yields a blank apron.
inline Mesh animeSymbolReliefMesh(int symbol) {
 const float pi=3.14159265f;
 switch(symbol) {
  case 1: // Moon: a thick crescent arc.
   return arcStripMesh(0.f,0.f,0.008f,0.042f,0.042f,pi*0.25f,pi*1.75f,5,0.016f,0.016f);
  case 2: { // Feather: a small vane, tilted, flattened in z so
   // the fat shaft-end ring sits on the apron surface, not
   // through it.
   Mesh m=scaleMesh(rotateMeshZ(featherMesh(0.085f,0.03f,0.008f,5),0.3f),1.f,1.f,0.4f);
   return transformMesh(m,0.f,-0.0425f,0.0045f,0);
  }
  case 3: return flatStarMesh(0.045f,0.019f,0.012f);
  case 4: { // Lantern: a small cage with a handle arc, flattened in z.
   Mesh m=latheMesh({{0.0f,0.02f},{0.025f,0.04f},{0.05f,0.02f}},4);
   m=mergeMeshes(m,arcStripMesh(0.f,0.045f,0.f,0.018f,0.014f,pi*0.1f,pi*0.9f,2,0.006f,0.008f));
   return transformMesh(scaleMesh(m,1.f,1.f,0.35f),0.f,-0.025f,0.014f,0);
  }
  case 5: { // Wave: two stacked wave arcs.
   Mesh m=arcStripMesh(0.f,-0.016f,0.008f,0.04f,0.02f,pi*1.1f,pi*1.9f,3,0.01f,0.016f);
   m=mergeMeshes(m,arcStripMesh(0.f,0.016f,0.008f,0.04f,0.02f,pi*1.1f,pi*1.9f,3,0.01f,0.016f));
   return m;
  }
  case 6: { // Flame: a vane swept upward, tilted, flattened in z
   // like the feather relief.
   Mesh m=scaleMesh(rotateMeshZ(featherMesh(0.085f,0.032f,0.008f,5),0.25f),1.f,1.f,0.4f);
   return transformMesh(m,0.f,-0.0425f,0.0045f,0);
  }
  case 7: { // Leaf: a broad vane with a stem, flattened in z.
   Mesh m=transformMesh(scaleMesh(rotateMeshZ(featherMesh(0.075f,0.04f,0.006f,5),-0.3f),1.f,1.f,0.4f),0.f,-0.03f,0.0025f,0);
   m=mergeMeshes(m,transformMesh(boxMesh(0.008f,0.02f,0.004f),0.012f,-0.045f,0.004f,0));
   return m;
  }
  case 8: return flatSunMesh(0.022f,0.045f,0.012f);
  case 9: { // Spoon: a small handle and bowl, flattened in z.
   Mesh m=latheMesh({{-0.04f,0.006f},{0.01f,0.008f}},4);
   m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.02f,0.028f,0.01f,3,4),0.f,0.028f,0.f,0));
   return transformMesh(scaleMesh(m,1.f,1.f,0.5f),0.f,-0.005f,0.005f,0);
  }
  case 10: // Egg: a small flattened egg.
   return transformMesh(scaleMesh(ellipsoidMesh(0.028f,0.038f,0.018f,4,6),1.f,1.f,0.6f),0.f,0.f,0.011f,0);
  case 11: { // Chopsticks: two thin crossed sticks.
   Mesh m=rotateMeshZ(cylinderMesh(0.006f,0.09f,4),0.25f);
   m=mergeMeshes(m,transformMesh(rotateMeshZ(cylinderMesh(0.006f,0.09f,4),-0.25f),0.012f,0.f,0.f,0));
   return transformMesh(m,-0.006f,0.f,0.006f,0);
  }
  default: // Bowl: June's relief, unchanged.
   return rotateMeshX(latheMesh({{0.0f,0.0f},{0.012f,0.035f},{0.03f,0.045f}},6),1.5708f);
 }
}
// Apron: a flared front panel wrapping the torso front (a partial
// lathe, theta 35..145 degrees, centred on +z), proud of the torso
// surface, with a waist tie at the back and the template's symbol
// relief on the chest (style guide section 6): a geometric mark
// readable without colour. Figure-local; the caller applies the
// pose offsets. symbol/width/bodyY default to June's apron.
inline Mesh animeApronMesh(int symbol=0,float width=1.f,float bodyY=1.f) {
 const float pi=3.14159265f;
 // The profile stays proud of the torso surface at every height
 // (torso radii 0.115..0.165 at the same heights), flaring at the
 // bottom, so the panel never sinks into the torso.
 Mesh m=latheMesh({{0.70f*bodyY,0.165f*width},{0.82f*bodyY,0.145f*width},{0.94f*bodyY,0.15f*width},{1.06f*bodyY,0.165f*width},{1.14f*bodyY,0.175f*width}},8,1.05f,0.78f,pi*0.19f,pi*0.81f);
 // Symbol relief: the template's mark on the chest, base embedded
 // in the apron, rim proud of it.
 const auto fabricVertices=m.vertices.size();
 m=mergeMeshes(m,transformMesh(scaleMesh(animeSymbolReliefMesh(symbol),width,width,width),0.f,1.0f*bodyY,0.12f*width,0));
 // Waist tie: a band around the back at the waist plus a knot.
 m=mergeMeshes(m,latheMesh({{0.84f*bodyY,0.128f*width},{0.88f*bodyY,0.128f*width}},8,1.05f,0.78f,pi*1.05f,pi*1.95f));
 m=mergeMeshes(m,transformMesh(boxMesh(0.03f*width,0.025f*bodyY,0.02f*width),0.f,0.86f*bodyY,-0.115f*width,0));
 for(std::size_t i=fabricVertices;i<m.vertices.size();++i) { m.vertices[i].u=.5f; m.vertices[i].v=.84f; }
 return m;
}
// Headband: a band around the head, head-local, sitting proud of
// the hair, with a knot and two tails at the back. June's anchor,
// kept from the legacy model and sculpted. Band lathe 10 segments
// (Stage F: trimmed from 12 to fit the decided 5000-vertex player
// budget; the band profile is unchanged, so the fit around the
// head holds).
inline Mesh animeHeadbandMesh() {
 Mesh m=latheMesh({{0.10f,0.168f},{0.145f,0.168f}},10,1.f,0.92f);
 // Knot + tails at the back.
 m=mergeMeshes(m,transformMesh(boxMesh(0.035f,0.03f,0.02f),0.f,0.125f,-0.155f,0));
 m=mergeMeshes(m,transformMesh(latheMesh({{-0.09f,0.0f},{-0.05f,0.014f},{0.0f,0.018f}},6),-0.03f,0.11f,-0.16f,0));
 m=mergeMeshes(m,transformMesh(latheMesh({{-0.09f,0.0f},{-0.05f,0.014f},{0.0f,0.018f}},6),0.03f,0.11f,-0.16f,0));
 return m;
}
// Tasting spoon: June's back item, kept from the legacy model and
// sculpted: a tapered handle and a flattened bowl, metal material.
// Figure-local; the caller applies the pose offsets.
inline Mesh animeSpoonMesh() {
 Mesh m=transformMesh(latheMesh({{-0.09f,0.012f},{0.09f,0.018f}},6),0.f,0.85f,-0.11f,0);
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.045f,0.055f,0.02f,4,6),0.f,0.98f,-0.11f,0));
 return m;
}
// --- Per-template identity (Stage F) ---
// Silhouette variants from kCharacterTemplates (0 standard, 1 tall,
// 2 broad, 3 compact). bodyY scales the body (torso, legs, arms,
// apron, head placement); width scales x/z; headY scales the head's
// own height (tall only: compact keeps the 0.32 head on a shorter
// body, 4.5 head-heights). Out-of-range variants read as standard,
// so a bad variant never yields a broken figure.
inline void animeSilhouetteScales(int variant,float& bodyY,float& width,float& headY) {
 switch(variant) {
  case 1: bodyY=1.08f; width=0.94f; headY=1.08f; break;
  case 2: bodyY=1.0f; width=1.20f; headY=1.0f; break;
  case 3: bodyY=0.90f; width=1.0f; headY=1.0f; break;
  default: bodyY=1.0f; width=1.0f; headY=1.0f; break;
 }
}
// Hair styles, head-local, unit size (the figure builder scales
// them with the head). Slot 0 keeps animeHairMesh exactly; each
// other slot gets a distinct silhouette: crop, ponytail, spikes,
// bun, waves, flame-swept, bob, flowing, puffs, low bun, topknot.
inline Mesh animeHairCropMesh() { // Theo: short crop, side-swept fringe.
 const float pi=3.14159265f;
 Mesh m=transformMesh(ellipsoidMesh(0.158f,0.14f,0.145f,4,6),0.f,0.05f,-0.015f,0);
 m=mergeMeshes(m,latheMesh({{0.06f,0.15f},{0.09f,0.155f},{0.12f,0.145f}},6,1.f,0.92f,pi*0.05f,pi*0.55f));
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.10f,0.08f,0.08f,3,4),0.f,-0.02f,-0.09f,0));
 return m;
}
inline Mesh animeHairPonytailMesh() { // Wren: crown, side locks, long tail.
 Mesh m=transformMesh(ellipsoidMesh(0.162f,0.148f,0.148f,4,6),0.f,0.045f,-0.02f,0);
 m=mergeMeshes(m,transformMesh(latheMesh({{-0.42f,0.0f},{-0.38f,0.045f},{-0.28f,0.06f},{-0.14f,0.07f},{-0.02f,0.06f}},6,1.f,0.8f),0.f,0.02f,-0.13f,0));
 m=mergeMeshes(m,transformMesh(cylinderMesh(0.075f,0.03f,6),0.f,0.f,-0.13f,0));
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.045f,0.11f,0.05f,3,4),-0.13f,-0.05f,0.01f,0));
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.045f,0.11f,0.05f,3,4),0.13f,-0.05f,0.01f,0));
 return m;
}
inline Mesh animeHairSpikesMesh() { // Sol: messy spikes over a crown.
 Mesh m=transformMesh(ellipsoidMesh(0.155f,0.135f,0.14f,4,6),0.f,0.05f,-0.01f,0);
 auto spike=[&](float x,float y,float z,float rx,float rz) {
  return transformMesh(rotateMeshX(rotateMeshZ(coneMesh(0.035f,0.10f,4),rz),rx),x,y,z,0);
 };
 m=mergeMeshes(m,spike(0.f,0.19f,-0.01f,0.f,0.f));
 m=mergeMeshes(m,spike(-0.07f,0.15f,0.08f,0.35f,0.2f));
 m=mergeMeshes(m,spike(0.05f,0.16f,0.06f,0.25f,-0.25f));
 m=mergeMeshes(m,spike(0.02f,0.15f,-0.10f,-0.35f,0.1f));
 m=mergeMeshes(m,spike(-0.13f,0.12f,0.f,0.f,0.35f));
 m=mergeMeshes(m,spike(0.13f,0.12f,-0.02f,-0.1f,-0.35f));
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.04f,0.08f,0.04f,3,4),-0.135f,-0.04f,0.01f,0));
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.04f,0.08f,0.04f,3,4),0.135f,-0.04f,0.01f,0));
 return m;
}
inline Mesh animeHairBunMesh() { // Noor: crown, braided bun, loose strands.
 Mesh m=transformMesh(ellipsoidMesh(0.162f,0.148f,0.148f,4,6),0.f,0.045f,-0.02f,0);
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.09f,0.09f,0.09f,4,6),0.f,0.10f,-0.13f,0));
 m=mergeMeshes(m,transformMesh(latheMesh({{-0.14f,0.0f},{-0.10f,0.012f},{-0.02f,0.016f},{0.02f,0.012f}},4),-0.13f,-0.02f,0.02f,0));
 m=mergeMeshes(m,transformMesh(latheMesh({{-0.14f,0.0f},{-0.10f,0.012f},{-0.02f,0.016f},{0.02f,0.012f}},4),0.13f,-0.02f,0.02f,0));
 return m;
}
inline Mesh animeHairWavesMesh() { // Pax: wavy shoulder-length masses.
 Mesh m=transformMesh(ellipsoidMesh(0.162f,0.148f,0.148f,4,6),0.f,0.045f,-0.02f,0);
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.06f,0.13f,0.06f,4,6),-0.14f,-0.04f,0.f,0));
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.06f,0.13f,0.06f,4,6),0.14f,-0.04f,0.f,0));
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.13f,0.16f,0.09f,4,6),0.f,-0.08f,-0.10f,0));
 return m;
}
inline Mesh animeHairFlameMesh() { // Ember: flame-swept upward masses.
 Mesh m=transformMesh(ellipsoidMesh(0.158f,0.14f,0.145f,4,6),0.f,0.05f,-0.015f,0);
 m=mergeMeshes(m,transformMesh(rotateMeshX(featherMesh(0.16f,0.05f,0.02f,4),-0.4f),0.f,0.12f,0.f,0));
 m=mergeMeshes(m,transformMesh(rotateMeshZ(rotateMeshX(featherMesh(0.16f,0.05f,0.02f,4),-0.5f),0.3f),-0.07f,0.10f,0.f,0));
 m=mergeMeshes(m,transformMesh(rotateMeshZ(rotateMeshX(featherMesh(0.16f,0.05f,0.02f,4),-0.5f),-0.3f),0.07f,0.10f,0.f,0));
 m=mergeMeshes(m,transformMesh(rotateMeshX(featherMesh(0.08f,0.03f,0.015f,4),0.3f),0.05f,0.10f,0.10f,0));
 return m;
}
inline Mesh animeHairBobMesh() { // Nori: straight bob, blunt curtain, bangs.
 const float pi=3.14159265f;
 Mesh m=transformMesh(ellipsoidMesh(0.162f,0.148f,0.148f,4,6),0.f,0.045f,-0.02f,0);
 m=mergeMeshes(m,latheMesh({{-0.16f,0.02f},{-0.12f,0.12f},{-0.02f,0.15f},{0.08f,0.14f}},8,1.f,0.92f,pi*0.75f,pi*2.25f));
 m=mergeMeshes(m,latheMesh({{0.06f,0.15f},{0.09f,0.158f},{0.12f,0.148f}},8,1.f,0.92f,pi*0.15f,pi*0.85f));
 return m;
}
inline Mesh animeHairFlowingMesh() { // Ciel: long flowing curtain, centre part.
 const float pi=3.14159265f;
 Mesh m=transformMesh(ellipsoidMesh(0.162f,0.148f,0.148f,4,6),0.f,0.045f,-0.02f,0);
 m=mergeMeshes(m,transformMesh(latheMesh({{-0.44f,0.0f},{-0.40f,0.06f},{-0.26f,0.13f},{-0.10f,0.15f},{0.02f,0.13f}},5,1.f,0.7f),0.f,0.02f,-0.075f,0));
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.045f,0.12f,0.05f,3,4),-0.135f,-0.06f,0.01f,0));
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.045f,0.12f,0.05f,3,4),0.135f,-0.06f,0.01f,0));
 m=mergeMeshes(m,latheMesh({{0.06f,0.15f},{0.09f,0.158f},{0.12f,0.148f}},5,1.f,0.92f,pi*0.11f,pi*0.45f));
 m=mergeMeshes(m,latheMesh({{0.06f,0.15f},{0.09f,0.158f},{0.12f,0.148f}},5,1.f,0.92f,pi*0.55f,pi*0.89f));
 return m;
}
inline Mesh animeHairPuffsMesh() { // Lou: curly puffs around a crown.
 Mesh m=transformMesh(ellipsoidMesh(0.158f,0.14f,0.145f,4,6),0.f,0.05f,-0.015f,0);
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.07f,0.07f,0.07f,3,4),0.f,0.17f,0.f,0));
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.07f,0.07f,0.07f,3,4),-0.11f,0.10f,0.07f,0));
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.07f,0.07f,0.07f,3,4),0.11f,0.10f,0.07f,0));
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.07f,0.07f,0.07f,3,4),-0.10f,0.08f,-0.09f,0));
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.07f,0.07f,0.07f,3,4),0.10f,0.08f,-0.09f,0));
 return m;
}
inline Mesh animeHairLowBunMesh() { // Inez: smooth cap, low bun, side sweeps.
 Mesh m=transformMesh(ellipsoidMesh(0.16f,0.145f,0.145f,4,6),0.f,0.045f,-0.015f,0);
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.085f,0.085f,0.085f,4,6),0.f,-0.06f,-0.135f,0));
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.05f,0.09f,0.05f,3,4),-0.135f,-0.02f,0.01f,0));
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.05f,0.09f,0.05f,3,4),0.135f,-0.02f,0.01f,0));
 return m;
}
inline Mesh animeHairTopknotMesh() { // Reed: topknot, short sides.
 Mesh m=transformMesh(ellipsoidMesh(0.158f,0.14f,0.145f,4,6),0.f,0.05f,-0.015f,0);
 m=mergeMeshes(m,transformMesh(latheMesh({{0.0f,0.05f},{0.05f,0.055f},{0.09f,0.02f}},6),0.f,0.14f,-0.01f,0));
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.05f,0.08f,0.05f,3,4),-0.135f,-0.02f,0.01f,0));
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.05f,0.08f,0.05f,3,4),0.135f,-0.02f,0.01f,0));
 return m;
}
inline Mesh animeHairMeshFor(int slot) {
 switch(slot) {
  case 1: return animeHairCropMesh();
  case 2: return animeHairPonytailMesh();
  case 3: return animeHairSpikesMesh();
  case 4: return animeHairBunMesh();
  case 5: return animeHairWavesMesh();
  case 6: return animeHairFlameMesh();
  case 7: return animeHairBobMesh();
  case 8: return animeHairFlowingMesh();
  case 9: return animeHairPuffsMesh();
  case 10: return animeHairLowBunMesh();
  case 11: return animeHairTopknotMesh();
  default: return animeHairMesh(); // June, slot 0 (and the defensive default)
 }
}
// Headwear, head-local, unit size (the figure builder scales them
// with the head). Slot 0 keeps animeHeadbandMesh exactly. Each
// other slot gets a distinct piece; several carry the template's
// symbol (feather clip, flame clip, leaf pin, spoon pin, sun
// circlet), so identity survives even when the figure is small.
inline Mesh animeCapMesh() { // Theo: sculpted cap with a brim.
 Mesh m=latheMesh({{0.06f,0.10f},{0.12f,0.155f},{0.17f,0.12f}},8);
 m=mergeMeshes(m,transformMesh(boxMesh(0.10f,0.01f,0.07f),0.f,0.075f,0.19f,0));
 return m;
}
inline Mesh animeFeatherClipMesh() { // Wren: feather hair clip.
 Mesh m=transformMesh(rotateMeshZ(featherMesh(0.09f,0.028f,0.008f,4),-0.5f),0.13f,0.08f,0.03f,0);
 m=mergeMeshes(m,transformMesh(boxMesh(0.02f,0.015f,0.05f),0.13f,0.06f,0.03f,0));
 return m;
}
inline Mesh animeBandanaMesh() { // Sol: wide band, knot, one tail.
 Mesh m=latheMesh({{0.08f,0.168f},{0.16f,0.168f}},8);
 m=mergeMeshes(m,transformMesh(boxMesh(0.05f,0.04f,0.03f),0.f,0.14f,-0.155f,0));
 m=mergeMeshes(m,transformMesh(latheMesh({{-0.08f,0.0f},{-0.04f,0.02f},{0.0f,0.025f}},4),0.f,0.10f,-0.16f,0));
 return m;
}
inline Mesh animeCircletMesh() { // Noor: thin band, mini lantern at the temple.
 Mesh m=latheMesh({{0.10f,0.166f},{0.125f,0.166f}},8);
 m=mergeMeshes(m,transformMesh(latheMesh({{0.0f,0.015f},{0.02f,0.03f},{0.04f,0.015f}},4),0.15f,0.05f,0.03f,0));
 return m;
}
inline Mesh animeGaugeBandMesh() { // Pax: band with a round gauge at the front.
 const float pi=3.14159265f;
 Mesh m=latheMesh({{0.10f,0.166f},{0.135f,0.166f}},8);
 m=mergeMeshes(m,transformMesh(rotateMeshX(cylinderMesh(0.05f,0.02f,4),pi/2),0.f,0.115f,0.155f,0));
 m=mergeMeshes(m,transformMesh(boxMesh(0.008f,0.03f,0.008f),0.f,0.115f,0.168f,0));
 return m;
}
inline Mesh animeFlameClipMesh() { // Ember: flame clip at the side.
 Mesh m=transformMesh(rotateMeshZ(featherMesh(0.08f,0.03f,0.01f,4),0.5f),-0.13f,0.09f,0.02f,0);
 m=mergeMeshes(m,transformMesh(boxMesh(0.02f,0.015f,0.05f),-0.13f,0.07f,0.02f,0));
 return m;
}
inline Mesh animeLeafPinMesh() { // Nori: leaf pin at the side.
 Mesh m=transformMesh(rotateMeshZ(featherMesh(0.07f,0.035f,0.006f,4),-0.4f),0.135f,0.07f,0.03f,0);
 m=mergeMeshes(m,transformMesh(boxMesh(0.015f,0.03f,0.015f),0.135f,0.05f,0.03f,0));
 return m;
}
inline Mesh animeSunCircletMesh() { // Ciel: thin band, sun disc at the forehead.
 Mesh m=latheMesh({{0.10f,0.166f},{0.125f,0.166f}},8);
 m=mergeMeshes(m,transformMesh(flatSunMesh(0.02f,0.04f,0.01f),0.f,0.115f,0.155f,0));
 return m;
}
inline Mesh animeSpoonPinMesh() { // Lou: tiny spoon pin at the side.
 Mesh m=latheMesh({{-0.035f,0.006f},{0.01f,0.008f}},4);
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.018f,0.024f,0.01f,3,4),0.f,0.026f,0.f,0));
 return transformMesh(rotateMeshZ(m,0.4f),0.135f,0.07f,0.03f,0);
}
inline Mesh animeEggBarretteMesh() { // Inez: egg barrette at the side.
 Mesh m=transformMesh(ellipsoidMesh(0.035f,0.045f,0.025f,3,4),-0.10f,0.12f,0.06f,0);
 m=mergeMeshes(m,transformMesh(boxMesh(0.05f,0.012f,0.03f),-0.10f,0.10f,0.05f,0));
 return m;
}
inline Mesh animeChopstickPinsMesh() { // Reed: two crossed pins through the topknot.
 Mesh m=transformMesh(rotateMeshX(rotateMeshZ(cylinderMesh(0.008f,0.16f,4),0.5f),0.2f),0.02f,0.16f,-0.01f,0);
 m=mergeMeshes(m,transformMesh(rotateMeshX(rotateMeshZ(cylinderMesh(0.008f,0.16f,4),-0.35f),-0.15f),-0.02f,0.16f,-0.01f,0));
 return m;
}
inline Mesh animeHeadwearMeshFor(int slot) {
 switch(slot) {
  case 1: return animeCapMesh();
  case 2: return animeFeatherClipMesh();
  case 3: return animeBandanaMesh();
  case 4: return animeCircletMesh();
  case 5: return animeGaugeBandMesh();
  case 6: return animeFlameClipMesh();
  case 7: return animeLeafPinMesh();
  case 8: return animeSunCircletMesh();
  case 9: return animeSpoonPinMesh();
  case 10: return animeEggBarretteMesh();
  case 11: return animeChopstickPinsMesh();
  default: return animeHeadbandMesh(); // June, slot 0 (and the defensive default)
 }
}
// Back items, figure-local, unit size (the figure builder scales
// them with the body). Slot 0 keeps animeSpoonMesh exactly. Each
// other slot gets a distinct rear-view identity; the lantern,
// thermometer, fan, spyglass, star board, and basket carry the
// template's role or symbol.
inline Mesh animeTowelMesh() { // Theo: draped towel over the back.
 const float pi=3.14159265f;
 Mesh m=latheMesh({{0.78f,0.155f},{0.88f,0.16f},{0.98f,0.15f}},6,1.f,0.9f,pi*1.05f,pi*1.95f);
 m=mergeMeshes(m,transformMesh(boxMesh(0.08f,0.03f,0.02f),0.f,0.97f,-0.13f,0));
 return m;
}
inline Mesh animeNotebookMesh() { // Wren: closed notebook with a spine.
 Mesh m=transformMesh(boxMesh(0.09f,0.12f,0.015f),0.f,0.88f,-0.155f,0);
 m=mergeMeshes(m,transformMesh(boxMesh(0.08f,0.11f,0.02f),0.f,0.88f,-0.15f,0));
 m=mergeMeshes(m,transformMesh(cylinderMesh(0.015f,0.12f,4),-0.085f,0.88f,-0.15f,0));
 return m;
}
inline Mesh animeLadleMesh() { // Sol: sculpted ladle, handle and bowl.
 Mesh m=transformMesh(latheMesh({{-0.09f,0.012f},{0.09f,0.016f}},6),0.f,0.85f,-0.15f,0);
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.06f,0.055f,0.03f,4,6),0.f,0.97f,-0.15f,0));
 return m;
}
inline Mesh animeLanternMesh() { // Noor: hanging lantern, cage, core, handle.
 const float pi=3.14159265f;
 Mesh m=transformMesh(latheMesh({{0.0f,0.05f},{0.06f,0.09f},{0.12f,0.05f}},6),0.f,0.78f,-0.17f,0);
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.05f,0.06f,0.05f,3,4),0.f,0.84f,-0.17f,0));
 m=mergeMeshes(m,arcStripMesh(0.f,0.92f,-0.17f,0.05f,0.04f,pi*0.1f,pi*0.9f,3,0.012f,0.012f));
 return m;
}
inline Mesh animeThermometerMesh() { // Pax: broth thermometer, stem, bulb, dial.
 const float pi=3.14159265f;
 Mesh m=transformMesh(rotateMeshZ(cylinderMesh(0.015f,0.30f,6),0.25f),0.05f,0.85f,-0.16f,0);
 m=mergeMeshes(m,transformMesh(sphereMesh(0.04f,3,4),0.013f,0.70f,-0.16f,0));
 m=mergeMeshes(m,transformMesh(rotateMeshX(cylinderMesh(0.035f,0.015f,4),pi/2),0.087f,1.0f,-0.15f,0));
 return m;
}
inline Mesh animeFanMesh() { // Ember: folded fan, three ribs, handle.
 Mesh m=pivotRotateZ(arcStripMesh(0.f,0.80f,-0.16f,0.09f,0.07f,3.14159265f*0.15f,3.14159265f*0.85f,3,0.02f,0.01f),0.f,0.80f,-0.25f);
 m=mergeMeshes(m,arcStripMesh(0.f,0.80f,-0.16f,0.09f,0.07f,3.14159265f*0.15f,3.14159265f*0.85f,3,0.02f,0.01f));
 m=mergeMeshes(m,pivotRotateZ(arcStripMesh(0.f,0.80f,-0.16f,0.09f,0.07f,3.14159265f*0.15f,3.14159265f*0.85f,3,0.02f,0.01f),0.f,0.80f,0.25f));
 m=mergeMeshes(m,transformMesh(boxMesh(0.02f,0.08f,0.02f),0.f,0.78f,-0.16f,0));
 return m;
}
inline Mesh animeClipboardMesh() { // Nori: grading clipboard, paper, pencil.
 Mesh m=transformMesh(boxMesh(0.11f,0.14f,0.015f),0.f,0.88f,-0.155f,0);
 m=mergeMeshes(m,transformMesh(boxMesh(0.09f,0.12f,0.018f),0.f,0.87f,-0.148f,0));
 m=mergeMeshes(m,transformMesh(boxMesh(0.04f,0.02f,0.02f),0.f,0.955f,-0.15f,0));
 m=mergeMeshes(m,transformMesh(rotateMeshZ(cylinderMesh(0.008f,0.10f,4),0.15f),0.06f,0.88f,-0.15f,0));
 return m;
}
inline Mesh animeSpyglassMesh() { // Ciel: spyglass, two tubes, eyepiece.
 Mesh m=transformMesh(rotateMeshZ(cylinderMesh(0.035f,0.16f,6),0.5f),0.f,0.88f,-0.16f,0);
 m=mergeMeshes(m,transformMesh(rotateMeshZ(cylinderMesh(0.024f,0.12f,6),0.5f),-0.058f,0.985f,-0.16f,0));
 m=mergeMeshes(m,transformMesh(boxMesh(0.03f,0.03f,0.03f),0.058f,0.775f,-0.16f,0));
 return m;
}
inline Mesh animeStarBoardMesh() { // Lou: review board with a star, facing back.
 const float pi=3.14159265f;
 Mesh m=transformMesh(boxMesh(0.12f,0.12f,0.02f),0.f,0.88f,-0.155f,0);
 m=mergeMeshes(m,transformMesh(flatStarMesh(0.04f,0.017f,0.01f),0.f,0.88f,-0.16f,pi));
 return m;
}
inline Mesh animeBasketMesh() { // Inez: basket with two eggs, handle arc.
 const float pi=3.14159265f;
 Mesh m=transformMesh(latheMesh({{0.0f,0.05f},{0.04f,0.10f},{0.09f,0.12f}},6),0.f,0.72f,-0.16f,0);
 m=mergeMeshes(m,arcStripMesh(0.f,0.81f,-0.16f,0.09f,0.07f,pi*0.15f,pi*0.85f,3,0.012f,0.012f));
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.035f,0.045f,0.035f,3,4),-0.045f,0.83f,-0.16f,0));
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.035f,0.045f,0.035f,3,4),0.045f,0.83f,-0.16f,0));
 return m;
}
inline Mesh animeChopstickCaseMesh() { // Reed: chopstick case, cap, tie band.
 Mesh m=transformMesh(rotateMeshZ(boxMesh(0.035f,0.20f,0.035f),0.3f),0.03f,0.86f,-0.16f,0);
 m=mergeMeshes(m,transformMesh(rotateMeshZ(cylinderMesh(0.024f,0.05f,4),0.3f),0.f,0.95f,-0.16f,0));
 m=mergeMeshes(m,transformMesh(rotateMeshZ(boxMesh(0.04f,0.02f,0.04f),0.3f),0.03f,0.86f,-0.16f,0));
 return m;
}
inline Mesh animeBackItemMeshFor(int slot) {
 switch(slot) {
  case 1: return animeTowelMesh();
  case 2: return animeNotebookMesh();
  case 3: return animeLadleMesh();
  case 4: return animeLanternMesh();
  case 5: return animeThermometerMesh();
  case 6: return animeFanMesh();
  case 7: return animeClipboardMesh();
  case 8: return animeSpyglassMesh();
  case 9: return animeStarBoardMesh();
  case 10: return animeBasketMesh();
  case 11: return animeChopstickCaseMesh();
  default: return animeSpoonMesh(); // June, slot 0 (and the defensive default)
 }
}
// --- NPC figure vocabulary (Anime Worcester Stage F) ---
// The roster NPCs, Southbridge NPCs, Market regular, Kuru Kuru
// cook, and 38 walk-up speakers restyle through the NPC figure
// system (style guide section 13): the same part order, colours,
// facing, height scaling, and idle bob as the legacy NPC builder,
// sculpted with the shared vocabulary. Headwear and hair builders
// are head-local (placed at kAnimeHeadY); front and back items
// are figure-local. The NpcLook table carries no hair-style field
// (section 13 keeps the looks-table structure), so all Hair
// headwear shares one sectioned silhouette, distinguished by the
// look's hair colour and the (headwear, front, back) triple.
// Sectioned NPC hair: crown, back curtain, side locks, bangs.
// Shorter than June's curtain (to the neck, not the shoulders);
// the same sectioned read, none of the single-sphere-cap reject.
inline Mesh animeNpcHairMesh() {
 const float pi=3.14159265f;
 Mesh m=transformMesh(ellipsoidMesh(0.165f,0.15f,0.15f,4,6),0.f,0.045f,-0.02f,0);
 m=mergeMeshes(m,transformMesh(latheMesh({{-0.30f,0.0f},{-0.27f,0.05f},{-0.18f,0.11f},{-0.08f,0.135f},{0.0f,0.12f}},6,1.f,0.7f),0.f,0.02f,-0.07f,0));
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.045f,0.09f,0.05f,3,4),-0.135f,-0.05f,0.01f,0));
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.045f,0.09f,0.05f,3,4),0.135f,-0.05f,0.01f,0));
 m=mergeMeshes(m,latheMesh({{0.07f,0.158f},{0.10f,0.163f},{0.13f,0.15f}},6,1.f,0.92f,pi*0.11f,pi*0.89f));
 return m;
}
// Flat cap: a low dome with a short brim, head-local.
inline Mesh animeFlatCapMesh() {
 Mesh m=latheMesh({{0.08f,0.14f},{0.13f,0.16f},{0.16f,0.10f},{0.17f,0.0f}},8);
 m=mergeMeshes(m,transformMesh(boxMesh(0.09f,0.008f,0.06f),0.f,0.08f,0.20f,0));
 return m;
}
// Wide-brim hat: a flat disc brim with a low crown, head-local.
inline Mesh animeWideBrimMesh() {
 Mesh m=latheMesh({{0.09f,0.22f},{0.11f,0.22f}},10);
 m=mergeMeshes(m,latheMesh({{0.11f,0.12f},{0.19f,0.11f},{0.21f,0.0f}},8));
 return m;
}
// Chef hat: a band plus a tall slightly bulging crown, head-local.
// The crown top (head-local 0.38, figure 1.78) stays below the
// 2.0 speaker-height pin even at the tallest look height (1.06).
inline Mesh animeChefHatMesh() {
 Mesh m=latheMesh({{0.06f,0.165f},{0.13f,0.165f}},10);
 m=mergeMeshes(m,latheMesh({{0.12f,0.15f},{0.20f,0.165f},{0.30f,0.17f},{0.36f,0.14f},{0.38f,0.0f}},10));
 return m;
}
// Hood: a shell open at the front so the sculpted face shows,
// plus a back drape to the shoulders. Head-local; the shell spans
// theta 160..380 degrees (the gap faces +z). Partial revolutions
// stay open, so no cap fan closes the face opening.
inline Mesh animeHoodMesh() {
 const float pi=3.14159265f;
 Mesh m=latheMesh({{-0.14f,0.10f},{-0.05f,0.17f},{0.05f,0.19f},{0.12f,0.16f},{0.18f,0.08f},{0.20f,0.0f}},8,1.f,0.95f,pi*0.89f,pi*2.11f);
 m=mergeMeshes(m,transformMesh(latheMesh({{-0.30f,0.0f},{-0.24f,0.08f},{-0.12f,0.14f},{0.0f,0.15f}},6,1.f,0.6f),0.f,-0.05f,-0.10f,0));
 return m;
}
// A plain band around the head, head-local: Geno's red headband
// (no knot or tails; the knotted headband is June's anchor).
inline Mesh animeBandMesh() {
 return latheMesh({{0.10f,0.168f},{0.145f,0.168f}},10,1.f,0.92f);
}
// NPC apron: the flared front panel and waist tie, WITHOUT a
// symbol relief (reliefs are template identity; NPC aprons are
// plain work aprons). The panel and tie profiles are shared with
// animeApronMesh; a profile change moves both. Figure-local.
inline Mesh animeNpcApronMesh() {
 const float pi=3.14159265f;
 Mesh m=latheMesh({{0.70f,0.165f},{0.82f,0.145f},{0.94f,0.15f},{1.06f,0.165f},{1.14f,0.175f}},8,1.05f,0.78f,pi*0.19f,pi*0.81f);
 m=mergeMeshes(m,latheMesh({{0.84f,0.128f},{0.88f,0.128f}},8,1.05f,0.78f,pi*1.05f,pi*1.95f));
 m=mergeMeshes(m,transformMesh(boxMesh(0.03f,0.025f,0.02f),0.f,0.86f,-0.115f,0));
 return m;
}
// Scarf: a ring around the neck and shoulders plus a drape strip
// hanging at the front, off-centre, with a knot. Figure-local.
inline Mesh animeScarfMesh() {
 Mesh m=latheMesh({{1.14f,0.17f},{1.22f,0.175f},{1.26f,0.15f}},8,1.05f,0.78f);
 m=mergeMeshes(m,transformMesh(boxMesh(0.045f,0.13f,0.018f),0.04f,1.00f,0.145f,0));
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.035f,0.03f,0.025f,3,4),0.04f,1.15f,0.15f,0));
 return m;
}
// Tie: a knot at the throat, a blade down the chest, and a
// pointed tip (a 45-degree box). Figure-local; the blade sits
// proud of the torso front along its length.
inline Mesh animeTieMesh() {
 Mesh m=transformMesh(ellipsoidMesh(0.035f,0.04f,0.025f,3,4),0.f,1.14f,0.12f,0);
 m=mergeMeshes(m,transformMesh(boxMesh(0.04f,0.18f,0.012f),0.f,0.95f,0.11f,0));
 m=mergeMeshes(m,transformMesh(rotateMeshZ(boxMesh(0.028f,0.028f,0.012f),3.14159265f*0.25f),0.f,0.84f,0.11f,0));
 return m;
}
// Satchel: a body at the hip, a flap, and a clasp. Figure-local.
inline Mesh animeSatchelMesh() {
 Mesh m=transformMesh(boxMesh(0.09f,0.11f,0.04f),0.20f,0.70f,0.f,0);
 m=mergeMeshes(m,transformMesh(boxMesh(0.095f,0.05f,0.01f),0.20f,0.75f,0.045f,0));
 m=mergeMeshes(m,transformMesh(boxMesh(0.02f,0.02f,0.01f),0.20f,0.72f,0.05f,0));
 return m;
}
// Cane: a grounded shaft plus a hook that rides the idle bob
// (the legacy split: the shaft never bobs, the hook does).
// Figure-local; yOff is the bob lift for the hook only.
inline Mesh animeCaneMesh(float yOff) {
 const float pi=3.14159265f;
 Mesh m=transformMesh(latheMesh({{0.0f,0.015f},{0.95f,0.015f}},6),0.30f,0.f,0.05f,0);
 m=mergeMeshes(m,arcStripMesh(0.25f,0.95f+yOff,0.05f,0.05f,0.05f,-pi*0.5f,0.f,3,0.015f,0.02f));
 return m;
}
// --- Expression derivation ---
// The expression is a pure function of the render-cache key inputs
// (Player state + showHealth + the victory flag), so the cached
// model can never go stale: every input that changes the face is
// in ActorKey. Priority: victory beats combat beats hurt beats
// neutral. After a victory the arena freezes player state, so a
// frozen mid-charge player still reads Happy, not Determined.
inline FaceExpression playerExpression(const Player& p,bool showHealth,bool bossDefeated) {
 (void)showHealth; // Reserved: exploration-only expressions, if a later stage adds one.
 if(p.health<=0) return FaceExpression::Neutral; // downed models have no face
 if(bossDefeated) return FaceExpression::Happy;
 if(p.charging || p.dodgeTime>0 || p.guarding) return FaceExpression::Determined;
 if(p.health<35) return FaceExpression::Hurt;
 return FaceExpression::Neutral;
}
// --- Idle breathing (Stage E) ---
// Why the breath rides the cache key, not the shader tags: the
// Stage B verdict stands (DECISIONS.md, Stage B entry). The
// single shade channel carries the pose tags, and actor.z drives
// BOTH the bob and the limb swing, so no tag value can lift the
// chest without swinging the legs. The breath therefore follows
// the expression pattern exactly: a caller-computed step enters
// ActorKey (element 11), the cached model rebuilds when the step
// changes, and the builder deforms the upper body by the step.
// The step is QUANTIZED (15 ticks per step, 16 steps over a
// 240-tick breath), so the cache rebuilds at most 4 times per
// second for one idle actor: this is not walk phase in the key
// (render-budgets.md section 5 forbids per-tick rebuilds), and
// charging already rebuilds every tick. The deformation is a
// pure y lift of the upper-body parts through the existing yOff
// channel in buildAnimePlayerModel: torso, head, arms, apron,
// face, headband, spoon, and hair rise together by up to
// kBreathLift; legs, egg, health, and markers never move, so the
// figure stays grounded and readable. Amplitude matches the NPC
// idle bob (npc_models.h, 0.01); the cycle is slower (4 s) so
// the breath reads as breathing, not shimmer.
// The gate is evaluated by the CALLER (drawPlayer) on the real
// player: the cached build sees actorBase (zeroed velocity), so
// the builder must never re-derive the gate from velocity. The
// builder is a pure function of its inputs plus the step, and
// step 0 is exactly neutral (lift 0), so a non-breathing build
// is byte-identical with or without the step.
inline constexpr int kBreathCycleTicks=240;
inline constexpr int kBreathSteps=16;
inline constexpr float kBreathLift=0.01f;
inline int breathStepFor(const Player& p,int ticks,bool animeFigure,bool reducedMotion=false) {
 if(!animeFigure || reducedMotion) return 0;
 if(p.health<=0) return 0;
 if(p.vx!=0.f || p.vz!=0.f) return 0; // moving: the walk pose owns the body
 if(p.charging || p.dodgeTime>0.f || p.guarding) return 0; // combat poses own the body
 const int cycle=ticks%kBreathCycleTicks;
 const int norm=cycle<0?cycle+kBreathCycleTicks:cycle;
 return norm/(kBreathCycleTicks/kBreathSteps);
}
inline float breathLift(int step) {
 if(step<=0 || step>=kBreathSteps) return 0.f; // neutral, or out of range reads as no lift
 const float pi=3.14159265f;
 return kBreathLift*(1.f-std::cos(2.f*pi*static_cast<float>(step)/static_cast<float>(kBreathSteps)))*0.5f;
}
// --- Fallback validation ---
// The shared core every sculpted-model validator uses (Stage E
// consolidation): every part present and a valid mesh. The three
// validators (animeFigureValid, goldenPhase1Valid, showcaseValid)
// each ran this identical loop; the helper is the single copy,
// and each validator keeps its own part-count, bounds, and
// budget checks around it, so no accept/reject behaviour moves.
inline bool modelPartsValid(const Model& m) {
 for(const auto& part:m.parts) {
  if(part.mesh.vertices.empty()) return false;
  if(!validMesh(part.mesh)) return false;
 }
 return true;
}
// The anime figure validates before it reaches the renderer: every
// part a valid mesh, the expected core layout, finite sane bounds.
// A failed validation falls back to the legacy builder, so June
// can never render blank or crash the frame on a bad mesh.
inline constexpr std::size_t kAnimeFigureCoreParts=12;
inline bool animeFigureValid(const Model& m) {
 if(m.parts.size()<kAnimeFigureCoreParts) return false;
 if(!modelPartsValid(m)) return false;
 const auto b=modelBounds(m);
 if(!std::isfinite(b.minX) || !std::isfinite(b.maxX) || !std::isfinite(b.minY) || !std::isfinite(b.maxY)) return false;
 if(b.maxY-b.minY<1.0f || b.maxY-b.minY>3.0f) return false; // a figure, not a speck or a mountain
 if(b.minY<-0.01f) return false; // never below the floor (Stage G: matches every boss validator)
 if(b.maxX-b.minX<0.2f || b.maxX-b.minX>2.0f) return false;
 return true;
}
} // namespace ramen
