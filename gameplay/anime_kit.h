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
// cover the sides.
inline Mesh animeHeadMesh() {
 const float h=kAnimeHeadHeight/2; // 0.16: head-local half height
 Mesh m=latheMesh({{-h-0.02f,0.05f},{-h+0.02f,0.10f},{-h+0.06f,0.135f},{0.0f,0.155f},{0.04f,0.15f},{0.08f,0.135f},{0.12f,0.09f},{h,0.0f}},10,1.f,0.92f);
 // Nose hint: a minimal form on the face centre line, proud of the
 // surface by a hair, so the face reads as a face, not a mask.
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.016f,0.024f,0.014f,4,6),0.f,-0.035f,0.128f,0));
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
inline Mesh animeEyeMesh(float cx,float cy,float cz,bool mirror) {
 const float pi=3.14159265f;
 // Crescent: 270 degrees of arc, gap centred on the upper outer
 // side (45 degrees for the left eye, mirrored for the right).
 const float gapCentre=mirror?pi*0.25f:pi*0.75f;
 const float a0=gapCentre+pi*0.25f, a1=gapCentre+pi*1.75f;
 Mesh m=arcStripMesh(cx,cy,cz,0.026f,0.034f,a0,a1,5,0.012f,0.02f);
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.011f,0.016f,0.006f,3,4),cx,cy-0.008f,cz+0.002f,0));
 return m;
}
// The face: two eyes, two brows, one mouth, all in head-local
// space, placed on the head's front surface (the head lathe's
// front z at each feature height, embedded 0.002 so nothing
// floats or z-fights). Brow slant and mouth curvature carry the
// expression; the eyes change shape for Happy (closed arcs).
inline Mesh animeFaceMesh(FaceExpression expr) {
 Mesh m;
 const float eyeY=0.005f, browY=0.055f, mouthY=-0.075f;
 const float eyeX=0.062f;
 // Front surface z of the head lathe at each feature height
 // (ellipsoid approximation of the profile: rx 0.155, rz 0.143).
 auto surfZ=[&](float x,float y) {
  const float rx=0.155f, rz=0.1426f, ry=0.16f;
  const float q=1.f-(x*x)/(rx*rx)-(y*y)/(ry*ry);
  return q>0.f?rz*std::sqrt(q):0.05f;
 };
 if(expr==FaceExpression::Happy) {
  // Closed happy eyes: upward arcs. Brows raised arcs. Wide smile.
  const float pi=3.14159265f;
  m=mergeMeshes(m,arcStripMesh(-eyeX,eyeY,surfZ(-eyeX,eyeY)-0.004f,0.03f,0.024f,pi*0.15f,pi*0.85f,4,0.011f,0.02f));
  m=mergeMeshes(m,arcStripMesh(eyeX,eyeY,surfZ(eyeX,eyeY)-0.004f,0.03f,0.024f,pi*0.15f,pi*0.85f,4,0.011f,0.02f));
  m=mergeMeshes(m,arcStripMesh(-eyeX,browY+0.012f,surfZ(-eyeX,browY)-0.004f,0.034f,0.02f,pi*0.2f,pi*0.8f,3,0.009f,0.02f));
  m=mergeMeshes(m,arcStripMesh(eyeX,browY+0.012f,surfZ(eyeX,browY)-0.004f,0.034f,0.02f,pi*0.2f,pi*0.8f,3,0.009f,0.02f));
  m=mergeMeshes(m,arcStripMesh(0.f,mouthY+0.018f,surfZ(0.f,mouthY)-0.004f,0.045f,0.032f,pi*1.1f,pi*1.9f,5,0.011f,0.02f));
  return m;
 }
 // Eyes: crescent + pupil for Neutral, Determined, Hurt.
 m=mergeMeshes(m,animeEyeMesh(-eyeX,eyeY,surfZ(-eyeX,eyeY)-0.004f,false));
 m=mergeMeshes(m,animeEyeMesh(eyeX,eyeY,surfZ(eyeX,eyeY)-0.004f,true));
 const float pi=3.14159265f;
 if(expr==FaceExpression::Determined) {
  // Brows slant down toward the centre: the Determined signal.
  // rotZ negative on the left brow, positive on the right, so the
  // inner ends drop. Mouth: a short firm bar.
  m=mergeMeshes(m,arcStripMesh(-eyeX,browY,surfZ(-eyeX,browY)-0.004f,0.034f,0.016f,pi*0.15f,pi*0.85f,3,0.01f,0.02f,-0.38f));
  m=mergeMeshes(m,arcStripMesh(eyeX,browY,surfZ(eyeX,browY)-0.004f,0.034f,0.016f,pi*0.15f,pi*0.85f,3,0.01f,0.02f,0.38f));
  m=mergeMeshes(m,arcStripMesh(0.f,mouthY,surfZ(0.f,mouthY)-0.004f,0.03f,0.012f,pi*0.05f,pi*0.95f,3,0.009f,0.02f));
 } else if(expr==FaceExpression::Hurt) {
  // Brows slant up toward the centre (worried); mouth a small
  // downturned arc (frown: the arc opens downward).
  m=mergeMeshes(m,arcStripMesh(-eyeX,browY,surfZ(-eyeX,browY)-0.004f,0.034f,0.016f,pi*0.15f,pi*0.85f,3,0.01f,0.02f,0.38f));
  m=mergeMeshes(m,arcStripMesh(eyeX,browY,surfZ(eyeX,browY)-0.004f,0.034f,0.016f,pi*0.15f,pi*0.85f,3,0.01f,0.02f,-0.38f));
  m=mergeMeshes(m,arcStripMesh(0.f,mouthY-0.012f,surfZ(0.f,mouthY)-0.004f,0.028f,0.02f,pi*0.1f,pi*0.9f,4,0.009f,0.02f));
 } else {
  // Neutral: level brows, small straight mouth.
  m=mergeMeshes(m,arcStripMesh(-eyeX,browY,surfZ(-eyeX,browY)-0.004f,0.034f,0.016f,pi*0.15f,pi*0.85f,3,0.01f,0.02f));
  m=mergeMeshes(m,arcStripMesh(eyeX,browY,surfZ(eyeX,browY)-0.004f,0.034f,0.016f,pi*0.15f,pi*0.85f,3,0.01f,0.02f));
  m=mergeMeshes(m,arcStripMesh(0.f,mouthY,surfZ(0.f,mouthY)-0.004f,0.026f,0.012f,pi*1.15f,pi*1.85f,3,0.009f,0.02f));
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
inline Mesh animeTorsoMesh() {
 return latheMesh({{0.68f,0.15f},{0.78f,0.125f},{0.88f,0.115f},{0.98f,0.13f},{1.08f,0.15f},{1.16f,0.165f},{1.20f,0.12f},{1.22f,0.06f}},8,1.05f,0.78f);
}
// One leg (thigh + shin lathe, figure-local) plus a shaped shoe:
// an elongated ellipsoid toe with a heel block, so the footwear
// reads as a distinct shape from the leg. side is -1 (left) or +1
// (right); swing/lunge are the pose offsets, applied as z shifts
// exactly as the legacy builder does, so the shader tags reproduce
// the walk.
inline Mesh animeLegMesh(float side,float swing,float lunge,float legDrop) {
 Mesh m=transformMesh(latheMesh({{0.06f,0.045f},{0.30f,0.055f},{0.48f,0.07f},{0.68f,0.075f},{0.72f,0.05f}},8,1.f,0.9f),side*0.085f,-legDrop,swing+lunge,0);
 // Shoe: toe ellipsoid pointing forward, heel at the back.
 m=mergeMeshes(m,transformMesh(ellipsoidMesh(0.055f,0.04f,0.10f,4,6),side*0.085f,0.04f-legDrop,swing+lunge+0.03f,0));
 return m;
}
// One arm: a tapered lathe from shoulder to wrist plus a shaped
// hand (a mitten/paddle ellipsoid with a thumb hint), posed by
// state. The arm is built hanging at the side, then rotated about
// the shoulder pivot: raised while charging, out to the sides
// while dodging. swing is the walk z shift, applied after the
// rotation, exactly as the legacy builder does.
inline Mesh animeArmMesh(float side,float swing,float yOff,float zOff,bool charging,bool dodging) {
 const float shoulderX=side*0.20f, shoulderY=1.12f;
 Mesh m=transformMesh(latheMesh({{0.66f,0.032f},{0.85f,0.04f},{1.02f,0.048f},{1.12f,0.05f}},8),shoulderX,0.f,0.f,0);
 // Hand: a flattened paddle with a thumb bump on the inner side.
 Mesh hand=transformMesh(ellipsoidMesh(0.042f,0.06f,0.028f,4,6),shoulderX,0.60f,0.01f,0);
 hand=mergeMeshes(hand,transformMesh(ellipsoidMesh(0.014f,0.028f,0.014f,3,4),shoulderX-side*0.04f,0.62f,0.02f,0));
 m=mergeMeshes(m,hand);
 if(charging) m=pivotRotateZ(m,shoulderX,shoulderY,side*2.1f); // raised to head height, matching the legacy charge pose read
 else if(dodging) m=pivotRotateZ(m,shoulderX,shoulderY,side*1.35f); // out to the side, just below horizontal
 m=transformMesh(m,0.f,yOff,zOff+swing,0);
 return m;
}
// Apron: a flared front panel wrapping the torso front (a partial
// lathe, theta 35..145 degrees, centred on +z), proud of the torso
// surface, with a waist tie at the back and a bowl relief on the
// chest: June's symbol (bowl) as a geometric mark on the apron,
// readable without colour. Figure-local; the caller applies the
// pose offsets.
inline Mesh animeApronMesh() {
 const float pi=3.14159265f;
 // The profile stays proud of the torso surface at every height
 // (torso radii 0.115..0.165 at the same heights), flaring at the
 // bottom, so the panel never sinks into the torso.
 Mesh m=latheMesh({{0.70f,0.165f},{0.82f,0.145f},{0.94f,0.15f},{1.06f,0.165f},{1.14f,0.175f}},8,1.05f,0.78f,pi*0.19f,pi*0.81f);
 // Bowl relief: a small bowl on the chest, rotated to face +z, base
 // embedded in the apron, rim proud of it.
 m=mergeMeshes(m,transformMesh(rotateMeshX(latheMesh({{0.0f,0.0f},{0.012f,0.035f},{0.03f,0.045f}},6),1.5708f),0.f,1.0f,0.12f,0));
 // Waist tie: a band around the back at the waist plus a knot.
 m=mergeMeshes(m,latheMesh({{0.84f,0.128f},{0.88f,0.128f}},8,1.05f,0.78f,pi*1.05f,pi*1.95f));
 m=mergeMeshes(m,transformMesh(boxMesh(0.03f,0.025f,0.02f),0.f,0.86f,-0.115f,0));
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
 if(p.charging || p.dodgeTime>0) return FaceExpression::Determined;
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
 if(p.charging || p.dodgeTime>0.f) return 0; // combat poses own the body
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
 if(b.maxX-b.minX<0.2f || b.maxX-b.minX>2.0f) return false;
 return true;
}
} // namespace ramen
