#pragma once
#include <GLES3/gl3.h>
#include <android/log.h>
#include <array>
#include <limits>
#include <string>
#include <utility>
#include "gameplay/visuals.h"
#include "gameplay/tensor_g5_engine.h"
#include "gameplay/procedural_textures.h"
#include "stream.h"
#include "gameplay/actor_pose.h"
#include "gameplay/camera.h"
#include "gameplay/egg_scatter.h"
#include "gameplay/shadow_map.h"
#include "gameplay/render_cache.h"
#include "gameplay/boss_resident.h" // renderer R4: the GPU-resident Golden Chicken
#include "gameplay/forge_boss_models.h" // renderer R5: Forge boss GPU keyframe playback
#include "gameplay/backface_cull.h" // debug.ramen.cull_backfaces: winding fix + two-sided open parts
#include "gameplay/indexed_static.h" // RT-11 (B): lossless static indexing, debug.ramen.indexed_static (default OFF)
#include "renderer_v5/v5_gles3_shaders.h" // renderer V5: range-reduced grout + NaN-safe CVX-Bias hoist
namespace ramen {
#ifdef GL_COPY_READ_BUFFER
inline constexpr GLenum kGlCopyReadBuffer=GL_COPY_READ_BUFFER,kGlCopyWriteBuffer=GL_COPY_WRITE_BUFFER;
#else
inline constexpr GLenum kGlCopyReadBuffer=0x8F36,kGlCopyWriteBuffer=0x8F37; // host fake GL headers
#endif
// Renderer R3: the seat-batch command kind. It is not a cache kind (no slot
// behind it); kind 94 (kKindNpcLast+1) is left for renderer R4's boss slot.
inline constexpr int kKindSeatBatch=kKindNpcLast+2;
// Renderer R4: the Golden Chicken's cache slot, one past the NPC slots; its
// kind is the one R3 left free.
inline constexpr unsigned kBossCacheIndex=unsigned(kRenderCacheTotalSlots);
inline constexpr int kKindBoss=kKindCacheBase+int(kBossCacheIndex);
static_assert(kKindBoss==kKindNpcLast+1 && kKindBoss<kKindSeatBatch,"the boss kind sits between the NPC kinds and the seat batch");
// Renderer R5 (forgemorph): a Forge boss drawn by GPU keyframe playback. Like
// the seat batch it is not a cache kind (no slot behind it).
inline constexpr int kKindForgeMorph=kKindSeatBatch+1;
// Each arrow color has its own immutable cache slot. Skip the seat and morph command kinds.
inline constexpr int kKindWayfindingArrowBase=kKindForgeMorph+1;
inline constexpr unsigned kWayfindingArrowCacheBase=static_cast<unsigned>(cacheIndexForKind(kKindWayfindingArrowBase));
inline constexpr bool isWayfindingArrowKind(int kind) {
 return kind>=kKindWayfindingArrowBase && kind<kKindWayfindingArrowBase+3;
}
// ES 3.0 core only. No compute/NN dependency or screen-space pass.
// One directional shadow map (AAA lighting, Phase 1A): a depth-only
// replay of the queued stream commands; see gameplay/shadow_map.h.
struct GpuScene {
 static constexpr std::size_t capacity=8190; // whole triangles; GPU vertices are 32 B CompactLitVertex
 VertexStream* stream{};bool residentActors{};
 bool coalesce=true; // renderer R2: merge adjacent same-kind dynamic draws (debug.ramen.coalesce=0: off)
 // Renderer R3 (seatdraw): the actor slots (players) packed into one buffer
 // and drawn as one command per run of adjacent seat draws, the shader
 // picking each vertex's pose by gl_VertexID. copyBuffer is
 // glCopyBufferSubData, supplied by native.cpp; while it is null (host
 // tests) or seatDraw is false, every seat draws the old way from its own
 // slot. Each slot keeps its own VBO as the source of truth; the packed
 // buffer is orphaned and refilled by GPU-side copies when any slot changes.
 using CopyBufferFn=void(*)(GLenum,GLenum,GLintptr,GLintptr,GLsizeiptr);
 CopyBufferFn copyBuffer{};
 bool seatDraw{},seatReady{},seatDirty{true};
 GLuint seatVao{},seatVbo{};
 std::array<GLint,kRenderCacheActorSlots> seatStart{};
 std::array<GLsizei,kRenderCacheActorSlots> seatCount{};
 struct SeatBatch { unsigned mask{}; int last{-1}; std::array<float,kRenderCacheActorSlots*9> pose{}; }; // per slot: x, z, bob, fx, fz, bar health, bar charge, bar revive, breath lift
 std::array<SeatBatch,16> seatBatches{}; std::size_t seatBatchCount{};
 struct SeatLocations { GLint batch{-1}; std::array<GLint,kRenderCacheActorSlots> actor{},facing{},start{},bars{},breath{}; };
 SeatLocations seatLocations[2]{}; // 0: lit, 1: depth
 bool seatWanted() const { return seatDraw && copyBuffer && residentActors && stream; }
 // Renderer R4 (bossresident): the Golden Chicken drawn from a cache slot
 // and posed by the shader (gameplay/boss_resident.h). Requested by
 // native.cpp (debug.ramen.bossresident); live only when bossReady.
 bool bossResident{},bossReady{};
 // Renderer V5 (hardware-validated Rounds 1-5): NaN-safe vertex-hoisted CVX-Bias
 // & range-reduced analytic grout I(x), controlled by debug.ramen.v5_* switches.
 bool v5CvxBias{},v5GroutRangeReduced{};
 struct BossLocations { GLint a{-1},b{-1},c{-1}; std::array<GLint,6> flame{}; };
 BossLocations bossLocations[2]{}; // 0: lit, 1: depth
 std::array<BossPose,8> bossPoses{}; std::size_t bossPoseCount{};
 bool bossWanted() const { return bossResident && residentActors && stream; }
 // Renderer R5 (forgemorph): a Forge boss (gameplay/forge_morph.h) drawn
 // from GPU-resident keyframes blended by the vertex shader, instead of
 // ~7-10k CPU-decoded vertices streamed every frame (~300 KiB/frame).
 // Requested by native.cpp (debug.ramen.forgemorph); live only when
 // morphReady. Each keyframe has its own buffer, specified whole with
 // glBufferData on first use for the current asset, so no upload ever
 // rewrites storage a queued or in-flight draw reads. The base buffer
 // holds the frame-independent attributes (colour, uv, material).
 bool forgeMorphWanted{},morphReady{};
 struct MorphLocations { GLint a{-1},b{-1},scale{-1},center{-1}; };
 MorphLocations morphLocations[2]{}; // 0: lit, 1: depth
 GLuint morphVao{},morphBaseVbo{}; GLsizei morphCount{}; int morphAsset{-1}; const ForgeMorphAsset* morphData{}; bool morphQueued{};
 std::vector<GLuint> morphKeys; std::vector<int> morphKeyAsset; std::vector<ForgeMorphKeyVertex> morphStaging;
 bool morphWanted() const { return forgeMorphWanted && stream; }
 GLuint lit{},eggs{},vao{},vbo{},hallVao{},hallVbo{},eggVao{},eggMeshVbo{},eggInstances{},albedoAtlas{};bool hasAtlas{};GLuint logoTex{};bool hasLogo{};
 // Kuru Kuru logo texture (GL_TEXTURE2, uploadLogo): the Java side
 // uploads the decoded logo; hasLogo false renders the plaque in
 // the fallback sign red. Reset in initialize() like the atlas.
 // Directional shadow map (Phase 1A): depth program, depth texture +
 // FBO, the fitted light matrix for this frame. shadowReady is true
 // only once the map has rendered this frame; shadowFailed latches a
 // creation/compile failure so the game keeps today's rendering.
 GLuint depth{};GLuint shadowTex{},shadowFbo{};ShadowMatrix shadowMatrix=shadowIdentity();bool shadowReady{},shadowFailed{};
 struct DepthLocations { GLint shadowMatrix,actor,facing,bars,breath; };
 DepthLocations depthLocations{};
 struct Locations { GLint cam,projection,indoor,shadow,actor,facing,atlas,texturesOn,shadowMatrix,shadowMap,shadowOn,logoTex,logoOn,bars,breath; };
 Locations locations[2]{};
 GLsizei hallCount{},eggCount{};
 float lastEggProgress=std::numeric_limits<float>::quiet_NaN();
 std::array<LitVertex,capacity> scratch{};
 // Frame-scoped staging for the 32 B GPU format. One heap block, reset each
 // frame: dynamic draws never allocate a std::vector. The CPU scratch above
 // stays LitVertex so brace-initialized shadows and the warmup triangle keep
 // exact authoring floats until compactFromLit quantizes them at upload.
 g5::LinearArena frameArena{capacity * sizeof(g5::CompactLitVertex) + 256};
 using GpuVertex = g5::CompactLitVertex;
 static GpuVertex compactOf(const LitVertex& v) noexcept {
  return g5::compactFromLit(v.x,v.y,v.z,v.nx,v.ny,v.nz,v.r,v.g,v.b,v.shade,v.u,v.v,v.texSlot,v.roughness,v.metalness);
 }
 static GpuVertex compactOf(const MeshVertex& v,float r,float g,float b,float shade,float tile,float rough,float metal) noexcept {
  return g5::compactFromLit(v.x,v.y,v.z,v.nx,v.ny,v.nz,r,g,b,shade,v.u,v.v,tile,rough,metal);
 }
 std::size_t draws{},uploadBytes{};
 // R1 Market hall residency accounting (host batch 2026-12-03).
 // Cumulative per GL context, unlike uploadBytes which native.cpp
 // zeroes every frame: these counters survive frames and reset only
 // in initialize(), when a fresh context invalidates every upload.
 // Layer A is the weather-independent hall shell plus dressing,
 // uploaded through hall() (or completed by prefetchHall()). Layer B
 // is the weather surfaces, uploaded through cached() on the hall
 // weather slot (or completed by cachedPrefetch() on that slot).
 // Counting only: no draw order, revision, or buffer behavior
 // changes here.
 static constexpr unsigned kHallWeatherCacheIndex=1; // render_cache.h: static slot 1 is the wet hall
 std::size_t hallLayerAUploadCount{},hallLayerAUploadBytes{};
 std::size_t hallLayerBUploadCount{},hallLayerBUploadBytes{},hallLastLayerBBytes{};
 void noteHallLayerAUpload(std::size_t bytes) { ++hallLayerAUploadCount; hallLayerAUploadBytes+=bytes; }
 void noteHallLayerBUpload(std::size_t bytes) { ++hallLayerBUploadCount; hallLayerBUploadBytes+=bytes; hallLastLayerBBytes=bytes; }
 std::size_t hallLayerAUploads() const { return hallLayerAUploadCount; }
 std::size_t hallLayerABytes() const { return hallLayerAUploadBytes; }
 std::size_t hallLayerBUploads() const { return hallLayerBUploadCount; }
 std::size_t hallLayerBBytes() const { return hallLayerBUploadBytes; }
 std::size_t hallLayerBLastBytes() const { return hallLastLayerBBytes; }
 void resetHallUploadAccounting() { hallLayerAUploadCount=hallLayerAUploadBytes=hallLayerBUploadCount=hallLayerBUploadBytes=hallLastLayerBBytes=0; }
 struct StaticSlot {GLuint vao{},vbo{};GLsizei count{};unsigned long long revision{};bool valid{},queued{};
  bool cullable{},pendingCullable{}; // packed by preparedForCulling (debug.ramen.cull_backfaces)
  // Chunked prefetch state (transition residency): the alternate
  // VAO/VBO pair receives glBufferSubData chunks across frames and
  // swaps in only when complete and the slot is not queued.
  GLuint altVao{},altVbo{};unsigned long long pendingRevision{};int pendingUploaded{},pendingTotal{};bool pendingValid{};std::vector<GpuVertex> pendingPacked;
  // RT-11 (B): index buffers (VAO-bound), set only when indexedStatic indexed this slot.
  GLuint ibo{},altIbo{};bool indexed{},pendingIndexed{};int pendingIndexCount{};std::vector<std::uint32_t> pendingIndices;};
 GLuint hallAltVao{},hallAltVbo{};int hallPendingUploaded{},hallPendingTotal{};bool hallPendingValid{};std::vector<GpuVertex> hallPendingPacked;
 // Back-face culling (debug.ramen.cull_backfaces, off by default). When on,
 // static uploads go through preparedForCulling (gameplay/backface_cull.h)
 // and the lit pass culls back faces of the slots that were prepared. The
 // shadow depth pass and the per-frame dynamic stream never cull.
 bool cullBackfaces{false};
 bool indexedStatic=false; // RT-11 (B): debug.ramen.indexed_static=1 stores non-actor static caches indexed (lossless); default OFF
 GLuint hallIbo{},hallAltIbo{};bool hallIndexed{},hallPendingIndexed{};std::vector<std::uint32_t> hallPendingIndices;
 bool hallCullable{},hallPendingCullable{},seatCullable{};
 bool cullableKind(int kind) const {
  if(!cullBackfaces) return false;
  if(kind==kKindHall) return hallCullable;
  if(kind==kKindSeatBatch) return seatCullable;
  if(kind<kKindCacheBase||kind==kKindEggs||kind>kKindBoss) return false;
  const int index=cacheIndexForKind(kind);
  return index>=0 && index<int(caches.size()) && caches[size_t(index)].cullable;
 }
 std::array<StaticSlot,kWayfindingArrowCacheBase+3> caches{};bool eggQueued{}; // through the three wayfinding-arrow slots (local WIP)
 // Also the start of the GL frame cache's frame (renderer R1, gl_stats.h
 // GlState::beginFrame): every GameActivity frame calls this before any
 // uniform, texture, blend or depth-mask call.
 void beginFrame() {frameArena.reset();for(auto& cache:caches) cache.queued=false;eggQueued=false;seatBatchCount=0;bossPoseCount=0;morphQueued=false;glState.beginFrame();}
 CameraFrame camera{}; float aspect{1},halfHeight{6.4f}; bool indoor{};
 using Compiler=GLuint(*)(GLenum,const char*);
 // CompactLitVertex attribute layout. Location 4 stays free for the egg
 // instance stream (a separate buffer, divisor 1). Offsets match the
 // static_asserts on CompactLitVertex.
 static void bindCompactAttribs(GLintptr base) {
  const GLsizei stride=static_cast<GLsizei>(sizeof(GpuVertex));
  const auto at=[&](GLuint index,GLint size,GLenum type,GLboolean norm,GLintptr offset) {
   glVertexAttribPointer(index,size,type,norm,stride,reinterpret_cast<const void*>(base+offset));
   glEnableVertexAttribArray(index);
   glVertexAttribDivisor(index,0);
  };
  at(0,3,GL_FLOAT,GL_FALSE,0);
  at(1,2,GL_SHORT,GL_TRUE,12);
  at(2,4,GL_UNSIGNED_BYTE,GL_TRUE,16);
  at(3,2,GL_UNSIGNED_SHORT,GL_TRUE,20);
  at(5,1,GL_BYTE,GL_FALSE,24);
  at(6,2,GL_UNSIGNED_BYTE,GL_TRUE,25);
  at(7,1,GL_UNSIGNED_BYTE,GL_FALSE,27);
 }
 static void attributes() {
  bindCompactAttribs(0);
  glDisableVertexAttribArray(4);
  glVertexAttribDivisor(4,0);
 }
 // Renderers R3/R4: a shader variant the driver will not build must not cost
 // the whole renderer (initialize() failing sends the game to the original GL
 // path). Drop the variants, log it, and let initialize() start over without them.
 bool dropVariants() {
  if(!seatWanted()&&!bossWanted()&&!morphWanted()&&!v5CvxBias&&!v5GroutRangeReduced) return false;
  seatDraw=false; bossResident=false; forgeMorphWanted=false; v5CvxBias=false; v5GroutRangeReduced=false;
  if(lit) { glDeleteProgram(lit); lit=0; }
  if(eggs) { glDeleteProgram(eggs); eggs=0; }
  __android_log_print(ANDROID_LOG_ERROR,"RamenGfx","renderer R3/R4/R5/V5 shader variants failed to build; continuing without them");
  return true;
 }
 bool initialize(Compiler shader) {
  // Handles are context-owned; a fresh context never reuses old numeric IDs.
  caches={}; resetHallUploadAccounting();
  morphReady=false; morphVao=morphBaseVbo=0; morphCount=0; morphAsset=-1; morphData=nullptr; morphQueued=false; morphKeys.clear(); morphKeyAsset.clear();
  if(shadowFbo) { glDeleteFramebuffers(1,&shadowFbo); shadowFbo=0; }
  if(shadowTex) { glDeleteTextures(1,&shadowTex); shadowTex=0; }
  shadowReady=false; shadowFailed=false; depth=0;
  hallCount=0; hallAltVao=0; hallAltVbo=0; hallIbo=0; hallAltIbo=0; hallIndexed=false; hallPendingIndexed=false; hallPendingUploaded=0; hallPendingTotal=0; hallPendingValid=false; hallPendingPacked.clear(); hallPendingIndices.clear(); hallCullable=false; hallPendingCullable=false; seatCullable=false; lit=0; eggs=0; lastEggProgress=std::numeric_limits<float>::quiet_NaN();
  const std::string body=R"GLSL(
layout(location=0) in vec3 p;
layout(location=1) in vec2 octN;
layout(location=2) in vec4 baseShade;
layout(location=3) in vec2 uvPacked;
#ifdef EGGS
layout(location=4) in vec3 instancePosition;
#else
layout(location=5) in float atlasTile;
layout(location=6) in vec2 roughMetal;
layout(location=7) in float poseFlags;
#endif
#ifdef FORGE_MORPH
// Renderer R5 (forgemorph): the two keyframes of a Forge boss pose, raw
// quantized position (GL_SHORT) and normal (GL_BYTE), not normalized
// (gameplay/forge_morph.h ForgeMorphKeyVertex). Locations 8-11 are enabled
// only in the morph VAO; morphB.x gates every use, so other draws never
// read them.
layout(location=8) in vec3 morphQA;
layout(location=9) in vec3 morphNA;
layout(location=10) in vec3 morphQB;
layout(location=11) in vec3 morphNB;
uniform vec4 morphA; // placement x, y, z; keyframe weight
uniform vec2 morphB; // x: 1 for a Forge morph draw, 0 otherwise; y: hit flash (sanitized)
uniform vec3 morphScale; // the asset's dequantization (kScale)
uniform vec3 morphCenter; // and offset (kCenter)
#endif
highp vec3 decodeOctSnorm16(highp vec2 e) {
 highp vec3 n=vec3(e,1.-abs(e.x)-abs(e.y));
 if(n.z<0.) n.xy=(vec2(1.)-abs(e.yx))*vec2(e.x>=0.?1.:-1.,e.y>=0.?1.:-1.);
 return normalize(n);
}
uniform vec4 cam; // pan x/z, tilt y/z
uniform vec3 projection; // offset y, reciprocal half width/height
uniform float indoor;
uniform float shadow;
uniform mat4 shadowMatrix; // light-space fit for this frame (shadow_map.h)
#ifdef RESIDENT_ACTORS
uniform vec3 actor;
uniform vec2 facing;
#ifdef SEAT_BATCH
// Renderer R3 (seatdraw): one draw covers a run of packed actor slots;
// each vertex takes its slot's pose from these arrays. seatStart is the
// first vertex of each slot in the packed buffer, non-decreasing.
uniform float seatBatch;
uniform vec3 seatActor[12];
uniform vec2 seatFacing[12];
uniform vec3 seatBars[12];
uniform float seatBreath[12];
uniform int seatStart[12];
#endif
uniform vec3 bars; // resident bar fractions: health, charge, revive (tags 17-19)
uniform float breath; // idle breath lift: upper-body y only (tags 1, 5, 6), never limb swing
#ifdef RESIDENT_BOSS
// Renderer R4 (bossresident): the Golden Chicken built once per visual state
// at the origin facing +z (tick 0, no flash); tags 7-16 pose it here. The
// layout is boss_resident.h's BossPose.
uniform vec4 bossA; // world x, world z, cos yaw, sin yaw
uniform vec4 bossB; // body lift, outer-wing flap, leg lift, hit flash
uniform vec4 bossC; // x: flame lift
uniform vec3 bossFlame[6]; // flame sway/bob since the canonical build, local space
#endif
#endif
out vec3 ambientColor; // unshadowed light: ambient + lantern pools + rim
out vec3 directColor; // sun band + specular: scaled by the shadow factor in the fragment shader
out vec3 world;
out float floorMask;
out float alpha;
out vec2 vUv;
out vec3 vMaterial;
out vec4 shadowCoord;
out float shadowNdl;
#ifdef V5_CVX_BIAS_HOIST
out float vCvxBias;
#endif
void main() {
 vec3 pos=p, normal=decodeOctSnorm16(octN), albedo=baseShade.rgb;
 float materialShade=baseShade.a;
#ifdef FORGE_MORPH
 // The generated Forge decode() (and forgeMorphBlend) on the same integers,
 // in the same order: blend, dequantize, place; blend the raw normals, then
 // normalize with the same degenerate fallback; applyHitFlash on the colour.
 if(morphB.x>.5) {
  float morphOne=1.-morphA.w;
  pos=(morphQA*morphOne+morphQB*morphA.w)*morphScale+morphCenter+morphA.xyz;
  vec3 morphN=morphNA*morphOne+morphNB*morphA.w;
  float morphLen=length(morphN);
  normal=morphLen>1e-6?morphN/morphLen:vec3(0.,1.,0.);
  albedo=min(vec3(1.),albedo+morphB.y*(1.-albedo)*.8);
 }
#endif
#ifndef EGGS
 vec2 uv=uvPacked*4.;
 vec3 material=vec3(atlasTile,roughMetal);
#endif
 #ifdef RESIDENT_ACTORS
 #ifdef SEAT_BATCH
 vec3 seatPose=actor; vec2 seatTurn=facing; vec3 seatBar=bars; float seatBreathLift=breath;
 if(seatBatch>.5) { int s=0; for(int k=1;k<12;k++) if(gl_VertexID>=seatStart[k]) s=k; seatPose=seatActor[s]; seatTurn=seatFacing[s]; seatBar=seatBars[s]; seatBreathLift=seatBreath[s]; }
 #define actor seatPose
 #define facing seatTurn
 #define bars seatBar
 #define breath seatBreathLift
 #endif
 // Pose tag is CompactLitVertex::flags (actorShade's old negative encoding
 // does not fit in UNORM8). Tag 1 bobs and rotates with facing; tag 2 is
 // the held egg; tags 3/4 swing the legs; tags 5/6 swing the arms and bob.
#ifdef EGGS
 int tag=0;
#else
 int tag=int(poseFlags+.5);
#endif
 #ifdef RESIDENT_BOSS
 if(tag>=7&&tag<=16) { // 7 rigid+flash, 8 rigid, 9 wing flap+flash, 10 leg+flash, 11-16 flame 0-5 (boss_resident.h); 17-19 are the player bar fills below
  if(tag>=11) pos+=bossFlame[tag-11];
  if(tag==9) pos.y+=bossB.y;
  float brx=pos.x*bossA.z+pos.z*bossA.w, brz=-pos.x*bossA.w+pos.z*bossA.z;
  pos.x=brx+bossA.x; pos.z=brz+bossA.y;
  float bnx=normal.x*bossA.z+normal.z*bossA.w, bnz=-normal.x*bossA.w+normal.z*bossA.z;
  normal.x=bnx; normal.z=bnz;
  pos.y+=tag==10?bossB.z:tag>=11?bossC.x:bossB.x;
  if(tag==7||tag==9||tag==10) albedo=min(vec3(1.),albedo+bossB.w*(1.-albedo)*.8);
 } else {
 #endif
 if(tag==17) pos.x*=bars.x;
 else if(tag==18) pos.x*=bars.y;
 else if(tag==19) pos.x*=bars.z;
 if(tag==3) pos.z+=4.*actor.z;
 else if(tag==4) pos.z-=4.*actor.z;
 else if(tag==5) pos.z-=3.*actor.z;
 else if(tag==6) pos.z+=3.*actor.z;
 // Street gait uses actor.z for stride and the unused bar channels for
 // left/right foot lift and body scale. The depth pass runs this too.
 if(tag==21||tag==22) {
  float hip=.72*bars.z;
  float lift=tag==21?bars.x:bars.y, swing=tag==21?actor.z:-actor.z;
  float weight=clamp(1.-pos.y/hip,0.,1.);
  pos.yz+=weight*vec2(lift,swing);
  if(weight>0.&&weight<1.) {
   normal.y=(normal.y+swing/hip*normal.z)/(1.-lift/hip);
   normal=normalize(normal);
  }
 } else if(tag==23||tag==24) {
  float shoulder=1.12*bars.z, angle=(tag==23?1.:-1.)*actor.z*1.7;
  float c=cos(angle),s=sin(angle);
  mat2 turn=mat2(c,s,-s,c);
  pos.yz=turn*(pos.yz-vec2(shoulder,0.))+vec2(shoulder,0.);
  normal.yz=turn*normal.yz;
 }
 if(tag==1||(tag>=3&&tag<=6)||(tag>=20&&tag<=24)) {
  float fl=length(facing);
  if(fl>.001) {
   float c=facing.y/fl, s=facing.x/fl;
   float rx=pos.x*c+pos.z*s, rz=-pos.x*s+pos.z*c;
   pos.x=rx; pos.z=rz;
   float nrx=normal.x*c+normal.z*s, nrz=-normal.x*s+normal.z*c;
   normal.x=nrx; normal.z=nrz;
  }
 }
 pos.xz+=actor.xy;
 if(tag==1||tag==5||tag==6) pos.y+=actor.z+breath;
 if(tag==20||tag==23||tag==24) pos.y+=(bars.x+bars.y)*.24+breath;
 if(tag==2) pos.xz+=facing*.6;
 #ifdef RESIDENT_BOSS
 }
 #endif
 #ifdef SEAT_BATCH
 #undef actor
 #undef facing
 #undef bars
 #undef breath
 #endif
 #endif
#ifdef EGGS
 pos=p*vec3(.075,.11,.075)+instancePosition;
 normal=normalize(normal/vec3(.075,.11,.075));
 albedo=vec3(.92,.68,.32); // kEggPickup (gameplay/atmosphere.h): keep in sync; the CPU egg boxes use the constant.
 vUv=vec2(0.); vMaterial=vec3(-1.,.85,0.);
#else
 vUv=uv; vMaterial=material;
#endif
 world=pos;
 shadowCoord=shadowMatrix*vec4(pos,1.);
#ifdef SHADOW_DEPTH
 // Depth-only variant: position only, no lighting. The pose/tag
 // transform above still runs, so posed models cast posed shadows.
 gl_Position=shadowCoord;
 shadowNdl=0.; ambientColor=vec3(0.); directColor=vec3(0.); floorMask=0.; alpha=1.;
#ifdef V5_CVX_BIAS_HOIST
 vCvxBias=0.;
#endif
#else
 gl_Position=vec4((pos.x-cam.x)*projection.y,
  (pos.y*cam.z-(pos.z-cam.y)*cam.w+projection.x)*projection.z,
  (-(pos.z-cam.y)*cam.z-pos.y*cam.w)/20.,1.);
 vec3 lightDir=normalize(SHADOW_SUN_DIR);
 float ndl=max(0.,dot(normal,lightDir));
 float band=.30+.31*smoothstep(.22,.35,ndl)+.39*smoothstep(.57,.72,ndl);
 vec3 sky=mix(vec3(.25,.34,.49),vec3(.35,.31,.28),indoor);
 vec3 bounce=mix(vec3(.20,.22,.33),vec3(.29,.22,.20),indoor);
 vec3 ambient=mix(bounce,sky,clamp(normal.y*.5+.5,0.,1.));
 vec3 direct=mix(vec3(.82,.77,.65),vec3(.91,.73,.48),indoor)*band;
 // Three broad vertex-lit warm pools approximate the existing lanterns.
 for(int i=0;i<3;i++) {
  vec3 d=pos-vec3(float(i-1)*6.,2.8,-4.8);
  float pool=max(0.,1.-dot(d,d)/24.);
  ambient+=vec3(.25,.12,.043)*pool*pool*indoor;
 }
 vec3 viewDir=normalize(vec3(0.,cam.w,cam.z));
 float rim=1.-max(0.,dot(normal,viewDir));
 float edgeLight=smoothstep(.62,.94,rim)*smoothstep(-.12,.72,normal.y);
 ambient+=mix(vec3(.075,.12,.20),vec3(.18,.11,.065),indoor)*edgeLight;
 // PBR-lite: dielectric diffuse plus a small Blinn-Phong specular from
 // roughness/metalness. The view direction is derived from the tilt
 // uniforms: depth decreases toward the camera along (0, tiltZ, tiltY).
 // For the old flat default (roughness .85, metalness 0) the added
 // specular is at most about .011, so existing geometry keeps its look.
 vec3 halfDir=normalize(lightDir+viewDir);
 float roughness=clamp(vMaterial.y,0.,1.);
 float metalness=clamp(vMaterial.z,0.,1.);
 vec3 f0=mix(vec3(.04),albedo,metalness);
 float shininess=mix(64.,4.,roughness);
 float spec=pow(max(dot(normal,halfDir),0.),shininess)*(.15+.85*(1.-roughness));
 vec3 specular=f0*spec;
 // Cheap contact AO: low, non-horizontal surfaces darken toward the
 // ground. Floors (normal.y near 1) and high surfaces are untouched.
 // This is a fake term, not occlusion: it grounds models whether or
 // not the shadow map is active.
 float ao=1.;
 if(normal.y<.9) ao=mix(.7,1.,clamp(pos.y/.5,0.,1.));
 // Split so the fragment shader can shadow the sun part only:
 // ambientColor + directColor with no shadow equals the old litColor.
 ambientColor=albedo*ambient*(1.-metalness)*ao*materialShade;
 directColor=(albedo*direct*(1.-metalness)*ao+specular)*materialShade;
 floorMask=step(.9,normal.y)*step(-.05,pos.y)*step(pos.y,.06);
 alpha=1.;
 if(shadow>.5) { ambientColor=vec3(.045,.035,.03); directColor=vec3(0.); alpha=materialShade; floorMask=0.; }
 shadowNdl=ndl;
#ifdef V5_CVX_BIAS_HOIST
 highp float cvxT2=1.+SHADOW_BIAS_TAN_CAP*SHADOW_BIAS_TAN_CAP;
 highp float cvxCStar=inversesqrt(cvxT2);
 highp float cvxSlope=-(cvxT2/cvxCStar)/SHADOW_BIAS_TAN_CAP;
 highp float cvxC=clamp(ndl,-1.,1.);
 highp float cvxF=(cvxC<cvxCStar)?(SHADOW_BIAS_TAN_CAP+cvxSlope*(cvxC-cvxCStar)):(sqrt(max(0.,1.-cvxC*cvxC))/cvxC);
 vCvxBias=SHADOW_BIAS_BASE+SHADOW_BIAS_SLOPE*cvxF+0.00001;
#endif
#endif
})GLSL";
  const std::string fsBody=R"GLSL(
in vec3 ambientColor; in vec3 directColor; in vec3 world; in float floorMask; in float alpha;
in vec2 vUv; in vec3 vMaterial;
in vec4 shadowCoord; in float shadowNdl;
uniform sampler2D albedoAtlas;
uniform float texturesOn;
uniform sampler2D logoTex;
uniform float logoOn;
uniform sampler2D shadowMap;
uniform float shadowOn;
out vec4 color;
void main() {
 vec3 texAlbedo=vec3(1.);
 // Kuru Kuru logo plaque (slot 16): sampled from the logo texture,
 // BEFORE the atlas lookup (16 would wrap to tile 0 via mod()).
 // The fallback is the exact legacy sign red from
 // buildShowcaseStallSign, so a missing logo renders the sign as today.
 if(vMaterial.x==16.) texAlbedo=logoOn>.5?texture(logoTex,vUv).rgb:vec3(0.55,0.12,0.10);
 else if(vMaterial.x>=0. && texturesOn>.5) {
  vec2 tileXY=vec2(mod(vMaterial.x,4.),floor(vMaterial.x/4.));
  texAlbedo=texture(albedoAtlas,(tileXY+mix(vec2(.5/64.),vec2(63.5/64.),clamp(vUv,0.,1.)))*.25).rgb;
 }
 vec2 tile=world.xz*.5;
 vec2 edge=abs(fract(tile+.5)-.5);
 vec2 aa=max(fwidth(tile),vec2(.001));
 vec2 seams=smoothstep(vec2(.485)-aa,vec2(.495),edge);
 float grout=max(seams.x,seams.y)*floorMask;
 // Directional shadow map (Phase 1A): centered 2x2 PCF against the
 // depth texture, slope-scaled bias, floor keeps shadowed areas
 // readable. Outside the frustum the fragment is fully lit.
 float shadowFactor=1.;
 if(shadowOn>.5) {
  vec3 sc=shadowCoord.xyz/shadowCoord.w*.5+.5;
  if(all(greaterThanEqual(sc,vec3(0.)))&&all(lessThanEqual(sc,vec3(1.)))) {
   float bc=clamp(shadowNdl,0.,1.); float bias=SHADOW_BIAS_BASE+SHADOW_BIAS_SLOPE*min(sqrt(max(0.,1.-bc*bc))/max(bc,.001),SHADOW_BIAS_TAN_CAP);
   float o=SHADOW_TEXEL*SHADOW_PCF_RADIUS;
   float lit=0.;
   lit+=step(sc.z-bias,texture(shadowMap,sc.xy+vec2(-o,-o)).r);
   lit+=step(sc.z-bias,texture(shadowMap,sc.xy+vec2(o,-o)).r);
   lit+=step(sc.z-bias,texture(shadowMap,sc.xy+vec2(-o,o)).r);
   lit+=step(sc.z-bias,texture(shadowMap,sc.xy+vec2(o,o)).r);
   shadowFactor=mix(SHADOW_FLOOR,1.,lit*.25);
  }
 }
 vec3 lit=ambientColor+directColor*shadowFactor;
 color=vec4(clamp(lit*texAlbedo*(1.-.16*grout),0.,1.),alpha);
})GLSL";
  const std::string fs=(v5CvxBias||v5GroutRangeReduced)
   ? ramen::v5::buildGles3LitFragmentShader(v5CvxBias,v5GroutRangeReduced)
   : ("#version 300 es\nprecision mediump float;\n"+shadowShaderDefines()+fsBody);
  for(int kind=0;kind<2;kind++) {
   std::string vs="#version 300 es\n"; if(kind) vs+="#define EGGS\n"; if(residentActors) vs+="#define RESIDENT_ACTORS\n"; if(!kind&&seatWanted()) vs+="#define SEAT_BATCH\n"; if(!kind&&bossWanted()) vs+="#define RESIDENT_BOSS\n"; if(!kind&&morphWanted()) vs+="#define FORGE_MORPH\n"; if(v5CvxBias) vs+="#define V5_CVX_BIAS_HOIST\n"; vs+=shadowShaderDefines(); vs+=body;
   GLuint v=shader(GL_VERTEX_SHADER,vs.c_str()),f=shader(GL_FRAGMENT_SHADER,fs.c_str());
   if(!v || !f) { if(v) glDeleteShader(v); if(f) glDeleteShader(f); return dropVariants()&&initialize(shader); }
   GLuint prog=glCreateProgram(); if(!prog) { glDeleteShader(v); glDeleteShader(f); return dropVariants()&&initialize(shader); } glAttachShader(prog,v); glAttachShader(prog,f); glLinkProgram(prog); glDeleteShader(v); glDeleteShader(f);
   GLint ok=0; glGetProgramiv(prog,GL_LINK_STATUS,&ok);
   if(!ok) { char msg[1024]{}; glGetProgramInfoLog(prog,1024,nullptr,msg); __android_log_print(ANDROID_LOG_ERROR,"RamenGfx","%s",msg); glDeleteProgram(prog); return dropVariants()&&initialize(shader); }
   if(kind) eggs=prog; else lit=prog;
   if(!kind) seatLocations[0]=seatWanted()?seatLocationsFor(prog):SeatLocations{};
   if(!kind) bossLocations[0]=bossWanted()?bossLocationsFor(prog):BossLocations{};
   if(!kind) morphLocations[0]=morphWanted()?morphLocationsFor(prog):MorphLocations{};
   locations[kind]={glGetUniformLocation(prog,"cam"),glGetUniformLocation(prog,"projection"),glGetUniformLocation(prog,"indoor"),glGetUniformLocation(prog,"shadow"),glGetUniformLocation(prog,"actor"),glGetUniformLocation(prog,"facing"),glGetUniformLocation(prog,"albedoAtlas"),glGetUniformLocation(prog,"texturesOn"),glGetUniformLocation(prog,"shadowMatrix"),glGetUniformLocation(prog,"shadowMap"),glGetUniformLocation(prog,"shadowOn"),glGetUniformLocation(prog,"logoTex"),glGetUniformLocation(prog,"logoOn"),glGetUniformLocation(prog,"bars"),glGetUniformLocation(prog,"breath")};
  }
  // Depth-only program: the same vertex body with SHADOW_DEPTH, so
  // posed models cast posed shadows. A compile/link failure disables
  // shadows only; the game keeps rendering without them.
  depth=0; depthLocations={};
  {
   std::string dvs="#version 300 es\n#define SHADOW_DEPTH\n"; if(residentActors) dvs+="#define RESIDENT_ACTORS\n"; if(seatWanted()) dvs+="#define SEAT_BATCH\n"; if(bossWanted()) dvs+="#define RESIDENT_BOSS\n"; if(morphWanted()) dvs+="#define FORGE_MORPH\n"; dvs+=shadowShaderDefines(); dvs+=body;
   const char* dfs="#version 300 es\nprecision mediump float;\nvoid main(){}\n";
   GLuint v=shader(GL_VERTEX_SHADER,dvs.c_str()),f=shader(GL_FRAGMENT_SHADER,dfs);
   if(v && f) {
    GLuint prog=glCreateProgram(); if(prog) { glAttachShader(prog,v); glAttachShader(prog,f); glLinkProgram(prog); glDeleteShader(v); glDeleteShader(f);
    GLint ok=0; glGetProgramiv(prog,GL_LINK_STATUS,&ok);
    if(ok) { depth=prog; depthLocations={glGetUniformLocation(prog,"shadowMatrix"),glGetUniformLocation(prog,"actor"),glGetUniformLocation(prog,"facing"),glGetUniformLocation(prog,"bars"),glGetUniformLocation(prog,"breath")}; seatLocations[1]=seatWanted()?seatLocationsFor(prog):SeatLocations{}; bossLocations[1]=bossWanted()?bossLocationsFor(prog):BossLocations{}; morphLocations[1]=morphWanted()?morphLocationsFor(prog):MorphLocations{}; }
    else { char msg[1024]{}; glGetProgramInfoLog(prog,1024,nullptr,msg); __android_log_print(ANDROID_LOG_ERROR,"RamenGfx","%s",msg); glDeleteProgram(prog); } } else { glDeleteShader(v); glDeleteShader(f); }
   } else { if(v) glDeleteShader(v); if(f) glDeleteShader(f); }
   if(!depth&&dropVariants()) return initialize(shader); // a failed variant must not cost the shadows
   if(!depth) shadowFailed=true;
  }
  // Procedural albedo atlas, generated in code (no asset files). A failed
  // upload leaves hasAtlas false and every part renders flat, as before.
  if(logoTex) { glDeleteTextures(1,&logoTex); logoTex=0; }
  hasLogo=false; // context loss forgets GL names; the Java side re-uploads from cache in onSurfaceCreated.
  if(albedoAtlas) { glDeleteTextures(1,&albedoAtlas); albedoAtlas=0; }
  hasAtlas=false;
  {
   const auto atlas=buildAlbedoAtlas();
   glGenTextures(1,&albedoAtlas);
   glBindTexture(GL_TEXTURE_2D,albedoAtlas);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
   glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,atlas.width,atlas.height,0,GL_RGBA,GL_UNSIGNED_BYTE,atlas.rgba.data());
   glGenerateMipmap(GL_TEXTURE_2D);
   hasAtlas=glGetError()==GL_NO_ERROR;
   if(!hasAtlas) { glDeleteTextures(1,&albedoAtlas); albedoAtlas=0; }
  }
  glGenVertexArrays(1,&vao); glBindVertexArray(vao); glGenBuffers(1,&vbo); glBindBuffer(GL_ARRAY_BUFFER,vbo);
  glBufferData(GL_ARRAY_BUFFER,sizeof(scratch),nullptr,GL_DYNAMIC_DRAW); attributes();
  glGenVertexArrays(1,&hallVao); glGenBuffers(1,&hallVbo);
  glGenVertexArrays(1,&eggVao); glBindVertexArray(eggVao); glGenBuffers(1,&eggMeshVbo); glBindBuffer(GL_ARRAY_BUFFER,eggMeshVbo);
  const auto mesh=sphereMesh(1,4,8); eggCount=static_cast<GLsizei>(mesh.vertices.size());
  std::vector<GpuVertex> packed; packed.reserve(mesh.vertices.size());
  for(const auto& v:mesh.vertices) packed.push_back(compactOf(litVertex(v,1,1,1)));
  glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(packed.size()*sizeof(GpuVertex)),packed.data(),GL_STATIC_DRAW); attributes();
  glGenBuffers(1,&eggInstances); glBindBuffer(GL_ARRAY_BUFFER,eggInstances);
  glBufferData(GL_ARRAY_BUFFER,kDecorativeEggs*3*sizeof(float),nullptr,GL_DYNAMIC_DRAW);
  glVertexAttribPointer(4,3,GL_FLOAT,GL_FALSE,3*sizeof(float),nullptr); glEnableVertexAttribArray(4); glVertexAttribDivisor(4,1);
  // Renderer R3: the packed seat buffer and its VAO (LitVertex layout). Any
  // missing uniform keeps seatReady false: every seat then draws the old way.
  seatReady=false; seatDirty=true; seatStart={}; seatCount={}; seatBatchCount=0; seatVao=seatVbo=0;
  if(seatWanted() && seatLocationsValid(seatLocations[0]) && (!depth||seatLocationsValid(seatLocations[1]))) {
   glGenVertexArrays(1,&seatVao); glBindVertexArray(seatVao); glGenBuffers(1,&seatVbo); glBindBuffer(GL_ARRAY_BUFFER,seatVbo);
   glBufferData(GL_ARRAY_BUFFER,sizeof(GpuVertex),nullptr,GL_DYNAMIC_DRAW); attributes();
   seatReady=seatVao!=0 && seatVbo!=0;
  }
  // Renderer R4: any missing boss uniform keeps bossReady false (per-frame chicken).
  bossPoseCount=0;
  bossReady=bossWanted() && bossLocationsValid(bossLocations[0]) && (!depth||bossLocationsValid(bossLocations[1]));
  // Renderer R5: any missing morph uniform keeps morphReady false (CPU-posed Forge boss).
  morphReady=morphWanted() && morphLocationsValid(morphLocations[0]) && (!depth||morphLocationsValid(morphLocations[1]));
  // Some mobile drivers defer pipeline preparation until the first draw.
  // Warm all three paths before gameplay starts, on one backbuffer pixel.
  // This is the sole explicit finish; the live frame path never waits on it.
  GLint viewport[4]; glGetIntegerv(GL_VIEWPORT,viewport);
  const bool depthWasOn=glIsEnabled(GL_DEPTH_TEST)==GL_TRUE;
  glViewport(0,0,1,1); glDisable(GL_DEPTH_TEST);
  scratch[0]={-20,-20,0,0,1,0,1,1,1,1,0,0,-1,.85f,0};
  scratch[1]={20,-20,0,0,1,0,1,1,1,1,0,0,-1,.85f,0};
  scratch[2]={0,20,0,0,1,0,1,1,1,1,0,0,-1,.85f,0};
  auto savedStream=stream;stream=nullptr;dynamicDraw(3);dynamicDraw(3,true);stream=savedStream;
  const float origin[3]={0,0,0}; uniforms(eggs);
  glBindVertexArray(eggVao); glBindBuffer(GL_ARRAY_BUFFER,eggInstances);
  glBufferSubData(GL_ARRAY_BUFFER,0,sizeof(origin),origin);
  glDrawArraysInstanced(GL_TRIANGLES,0,eggCount,1);
  // Depth path warm: create the shadow map now (not on the first
  // shadow frame) and draw the warm triangle through the depth
  // program into it, so neither FBO creation nor the depth
  // pipeline's first use lands inside a gameplay frame.
  if(depth && ensureShadowMap()) {
   GLint boundFbo=0; glGetIntegerv(GL_FRAMEBUFFER_BINDING,&boundFbo);
   glBindFramebuffer(GL_FRAMEBUFFER,shadowFbo);
   glViewport(0,0,kShadowMapSize,kShadowMapSize);
   glDepthMask(GL_TRUE);
   uniformsDepth(); glBindVertexArray(vao);
   glDrawArrays(GL_TRIANGLES,0,3);
   glBindFramebuffer(GL_FRAMEBUFFER,boundFbo);
   glViewport(0,0,1,1);
  }
  glFinish();
  glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);
  if(depthWasOn) glEnable(GL_DEPTH_TEST);
  draws=uploadBytes=0;
  return glGetError()==GL_NO_ERROR;
 }
 // Kuru Kuru logo texture upload (additive JNI uploadLogoTexture):
 // GL-thread-only, like initialize()/resize(); no arenaMutex (that
 // guards session state, not GL state). Uploads opaque RGBA with
 // mipmaps, CLAMP_TO_EDGE (the plaque samples the full 0..1 quad).
 // Failure leaves hasLogo false and the plaque renders the fallback
 // sign red. The caller validates the byte length (4*w*h).
 bool uploadLogo(const unsigned char* rgba,int w,int h) {
  if(logoTex) { glDeleteTextures(1,&logoTex); logoTex=0; }
  hasLogo=false;
  if(!rgba || w<1 || h<1 || w>1024 || h>1024 || (w&(w-1))!=0 || (h&(h-1))!=0) return false;
  glGenTextures(1,&logoTex);
  glBindTexture(GL_TEXTURE_2D,logoTex);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
  glGenerateMipmap(GL_TEXTURE_2D);
  hasLogo=glGetError()==GL_NO_ERROR;
  if(!hasLogo) { glDeleteTextures(1,&logoTex); logoTex=0; }
  return hasLogo;
 }
 void uniforms(GLuint prog,bool shadow=false,bool resetPose=true) {
  glUseProgram(prog); const auto& loc=locations[prog==eggs?1:0];
  glUniform4f(loc.cam,camera.panX,camera.panZ,camera.tiltY,camera.tiltZ);
  glUniform3f(loc.projection,camera.offsetY,1.f/(halfHeight*aspect),1.f/halfHeight);
  glUniform1f(loc.indoor,indoor?1.f:0.f);
  glUniform1f(loc.shadow,shadow?1.f:0.f);
  // RT-11 (E8): a posed draw sets actor/facing/bars/breath right after this
  // call, so resetting them first only doubled the driver uniform calls.
  if(resetPose) {glUniform3f(loc.actor,0,0,0);glUniform2f(loc.facing,0,0); if(loc.bars>=0) glUniform3f(loc.bars,1,1,1); if(loc.breath>=0) glUniform1f(loc.breath,0.f);}
  if(seatReady&&prog==lit) glUniform1f(seatLocations[0].batch,0.f);
  if(morphReady&&prog==lit) glUniform2f(morphLocations[0].b,0.f,0.f); // R5: only a morph command turns the keyframe blend on
  if(loc.atlas>=0) { glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D,albedoAtlas); glUniform1i(loc.atlas,0); }
  if(loc.texturesOn>=0) glUniform1f(loc.texturesOn,hasAtlas?1.f:0.f);
  if(loc.shadowMatrix>=0) glUniformMatrix4fv(loc.shadowMatrix,1,GL_FALSE,shadowMatrix.m);
  if(loc.shadowMap>=0) { glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D,shadowReady?shadowTex:0); glUniform1i(loc.shadowMap,1); glActiveTexture(GL_TEXTURE0); }
  if(loc.logoTex>=0) { glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D,logoTex); glUniform1i(loc.logoTex,2); glActiveTexture(GL_TEXTURE0); }
  if(loc.logoOn>=0) glUniform1f(loc.logoOn,hasLogo?1.f:0.f);
  // RT-11 (E3): contact blobs zero directColor in the vertex shader, so their
  // shadowFactor is multiplied by 0; skip the 4 shadow-map taps for them.
  // Output is bit-identical (ambient + 0 * shadowFactor).
  if(loc.shadowOn>=0) glUniform1f(loc.shadowOn,(shadowReady&&!shadow)?1.f:0.f);
 }
 void dynamicDraw(std::size_t count,bool shadow=false) {
  if(!count) return;
  GpuVertex* staged=frameArena.allocate<GpuVertex>(count);
  if(!staged) { frameArena.reset(); staged=frameArena.allocate<GpuVertex>(count); }
  if(!staged) return;
  for(std::size_t i=0;i<count;++i) staged[i]=compactOf(scratch[i]);
  glStats.group=shadow?Shadows:Models;
  const auto bytes=static_cast<GLsizeiptr>(count*sizeof(GpuVertex));
  if(!stream) {uniforms(lit,shadow); glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,vbo);}
  if(stream) {
   auto offset=stream->upload(staged,bytes);
   const int kind=shadow?kKindShadowBlob:kKindDynamic;
   if(!(coalesce&&stream->extendLast(issue,this,kind,offset,static_cast<GLsizei>(count),static_cast<GLsizeiptr>(sizeof(GpuVertex))))) stream->queue(issue,this,offset,static_cast<GLsizei>(count),kind);
   ++draws;uploadBytes+=static_cast<std::size_t>(bytes);return;
  } else glBufferSubData(GL_ARRAY_BUFFER,0,bytes,staged);
  glDrawArrays(GL_TRIANGLES,0,static_cast<GLsizei>(count)); ++draws; uploadBytes+=static_cast<std::size_t>(bytes);
 }
 void model(const Model& m) {
  std::size_t at=0;
  for(const auto& part:m.parts) {
   const float pr=part.r, pg=part.g, pb=part.b;
   const float texSlot=static_cast<float>(part.textureSlot);
   const float rough=part.roughness, metal=part.metalness;
   for(const auto& v:part.mesh.vertices) {
    scratch[at++]={v.x,v.y,v.z,v.nx,v.ny,v.nz,pr,pg,pb,v.shade,v.u,v.v,texSlot,rough,metal};
    if(at==capacity) { dynamicDraw(at); at=0; }
   }
  }
  dynamicDraw(at);
 }
 // Pack a static model for a cache slot, applying the actor tag
 // rule for actor slots. Shared by cached() and cachedPrefetch()
 // so the two upload paths can never pack differently.
 std::vector<GpuVertex> packStaticModel(const Model& m,unsigned index,bool living=false,bool* cullable=nullptr) {
  if(cullable) *cullable=false;
  if(cullBackfaces) {
   // Prepared parts can grow (open parts gain a reversed twin). If that
   // passes the slot bound, the slot keeps the unprepared mesh and is
   // simply drawn without culling.
   Model prepared=preparedForCulling(m);
   std::size_t grown=0; for(const auto& part:prepared.parts) grown+=part.mesh.vertices.size();
   if(grown<=65536) { if(cullable) *cullable=true; return packStaticParts(prepared,index,living); }
  }
  return packStaticParts(m,index,living);
 }
 std::vector<GpuVertex> packStaticParts(const Model& m,unsigned index,bool living) {
  std::size_t total=0;
  for(const auto& part:m.parts) {
   total+=part.mesh.vertices.size();
   if(total>65536) throw std::runtime_error("Static model exceeds bounded cache");
  }
  std::vector<GpuVertex> packed;
  packed.reserve(total);
  const bool actorSlot=isActorCacheIndex(index);
  const bool anime=actorSlot && usesAnimeFigure(int(index)-kRenderCacheStaticSlots);
  for(size_t pi=0;pi<m.parts.size();pi++) {
   const auto& part=m.parts[pi];
   const int tag=actorSlot?actorTagForPart(part,pi,living,anime):isWayfindingArrowKind(kindForCacheIndex(index))?part.poseTag:0;
   const float pr=part.r, pg=part.g, pb=part.b;
   const float texSlot=static_cast<float>(part.textureSlot);
   const float rough=part.roughness, metal=part.metalness;
   for(const auto& v:part.mesh.vertices) {
    const float vertexShade=actorShade(v.shade,tag);
    packed.push_back(compactOf(v,pr,pg,pb,vertexShade,texSlot,rough,metal));
   }
  }
  return packed;
 }
 // Layer A hall packing, shared by hall() and prefetchHall(). Prepared for
 // culling when the switch is on (the hall is uploaded once, so the edge
 // check runs once).
 std::vector<GpuVertex> packHallModel(const Model& source,bool& cullable) {
  cullable=false;
  Model prepared;
  const Model* m=&source;
  if(cullBackfaces) { prepared=preparedForCulling(source); m=&prepared; cullable=true; }
  std::size_t total=0;
  for(const auto& part:m->parts) total+=part.mesh.vertices.size();
  std::vector<GpuVertex> packed;
  packed.reserve(total);
  for(const auto& part:m->parts) {
   const float pr=part.r, pg=part.g, pb=part.b;
   const float texSlot=static_cast<float>(part.textureSlot);
   const float rough=part.roughness, metal=part.metalness;
   for(const auto& v:part.mesh.vertices) packed.push_back(compactOf(v,pr,pg,pb,v.shade,texSlot,rough,metal));
  }
  return packed;
 }
 // RT-11 (B): indexed static geometry, debug.ramen.indexed_static (default OFF).
 // Uploads a packed static triangle list into the VAO bound by the caller. When
 // the switch is on and allowIndex is true, identical 32-byte vertices are stored
 // once and a 32-bit index buffer (bound to this VAO) lists every original vertex
 // in order, so the draw expands to the same bytes. Actor slots pass
 // allowIndex=false: prepareSeats() copies their VBO ranges by vertex count and
 // the seat shader picks poses by gl_VertexID.
 void uploadStaticGeometry(const std::vector<GpuVertex>& packed,GLuint& ibo,bool& indexed,bool allowIndex,GLsizei& drawCount) {
  indexed=false;
  if(indexedStatic&&allowIndex&&!packed.empty()) {
   std::vector<GpuVertex> unique; std::vector<std::uint32_t> indices;
   buildStaticIndex(packed,unique,indices);
   if(!ibo) glGenBuffers(1,&ibo);
   glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ibo);
   glBufferData(GL_ELEMENT_ARRAY_BUFFER,static_cast<GLsizeiptr>(indices.size()*sizeof(std::uint32_t)),indices.data(),GL_STATIC_DRAW);
   glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(unique.size()*sizeof(GpuVertex)),unique.data(),GL_STATIC_DRAW);
   indexed=true; drawCount=static_cast<GLsizei>(indices.size());
   return;
  }
  if(ibo) glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,0); // a VAO that was indexed before must drop its index buffer
  glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(packed.size()*sizeof(GpuVertex)),packed.data(),GL_STATIC_DRAW);
  drawCount=static_cast<GLsizei>(packed.size());
 }
 // Draws a bound static VAO: indexed slots use their VAO's index buffer.
 static void drawStaticRange(bool indexed,GLsizei count) {
  if(indexed) glDrawElementsInstanced(GL_TRIANGLES,count,GL_UNSIGNED_INT,nullptr,1); else glDrawArrays(GL_TRIANGLES,0,count);
 }
 bool kindIndexed(int kind) const {
  if(!indexedStatic) return false;
  if(kind==kKindHall) return hallIndexed;
  if(kind==kKindDynamic||kind==kKindShadowBlob||kind==kKindEggs||kind==kKindSeatBatch||kind==kKindForgeMorph) return false;
  const int index=cacheIndexForKind(kind);
  return index>=0&&index<int(caches.size())&&caches[size_t(index)].indexed;
 }
 void hall(const Model& m) {
  if(!hallCount) {
   const std::vector<GpuVertex> packed=packHallModel(m,hallCullable);
   glBindVertexArray(hallVao); glBindBuffer(GL_ARRAY_BUFFER,hallVbo);
   uploadStaticGeometry(packed,hallIbo,hallIndexed,true,hallCount); attributes();
   uploadBytes+=packed.size()*sizeof(GpuVertex); noteHallLayerAUpload(packed.size()*sizeof(GpuVertex));
   hallPendingValid=false; hallPendingPacked.clear();
  }
  glStats.group=StaticWorld;
  if(stream) stream->queue(issue,this,0,hallCount,kKindHall); else {uniforms(lit); glBindVertexArray(hallVao); drawStaticRange(indexedStatic&&hallIndexed,hallCount);} ++draws;
 }
 // True when slot `index` already holds `revision`, so a caller can skip building the model it would pass to cached().
 bool cacheCurrent(unsigned index,unsigned long long revision) const { const auto& cache=caches.at(index); return !cacheNeedsUpload(cache.valid,cache.revision,revision); }
 void cached(const Model& m,unsigned index,unsigned long long revision,float x=0,float z=0,float bob=0,float fx=0,float fz=0,bool living=false,GLintptr payload=0,float barHealth=1,float barCharge=1,float barRevive=1,float breathLift=0) {
  auto& cache=caches.at(index);
  if(cacheNeedsUpload(cache.valid,cache.revision,revision)) {
   if(stream&&cache.queued) stream->drain();cache.queued=false;
   // An immediate upload supersedes any chunked prefetch: a stale
   // pending swap must never overwrite the newer revision.
   cache.pendingValid=false;cache.pendingPacked.clear();
   bool cullable=false;
   const std::vector<GpuVertex> packed=packStaticModel(m,index,living,&cullable);
   if(!cache.vao) {glGenVertexArrays(1,&cache.vao);glGenBuffers(1,&cache.vbo);}
   glBindVertexArray(cache.vao);glBindBuffer(GL_ARRAY_BUFFER,cache.vbo);
    uploadStaticGeometry(packed,cache.ibo,cache.indexed,!isActorCacheIndex(index),cache.count);attributes();
   if(glGetError()!=GL_NO_ERROR) throw std::runtime_error("Static GPU model upload failed");
   cache.revision=revision;cache.valid=true;cache.cullable=cullable;
   uploadBytes+=packed.size()*sizeof(GpuVertex); if(index==kHallWeatherCacheIndex) noteHallLayerBUpload(packed.size()*sizeof(GpuVertex));
   if(isActorCacheIndex(index)) seatDirty=true;
  } else if(cache.pendingValid && cache.pendingRevision==revision) { cache.pendingValid=false;cache.pendingPacked.clear(); }
  glStats.group=isActorCacheIndex(index)?Models:StaticWorld;
  if(stream&&seatReady&&isActorCacheIndex(index)&&queueSeat(index-unsigned(kRenderCacheStaticSlots),x,z,bob,fx,fz,barHealth,barCharge,barRevive,breathLift)) {cache.queued=true;++draws;return;}
  if(stream) {stream->queue(issue,this,payload,cache.count,kindForCacheIndex(index),x,z,bob,fx,fz,barHealth,barCharge,barRevive,breathLift);cache.queued=true;}else {uniforms(lit); if(locations[0].bars>=0) glUniform3f(locations[0].bars,barHealth,barCharge,barRevive); if(locations[0].breath>=0) glUniform1f(locations[0].breath,breathLift); glBindVertexArray(cache.vao);drawStaticRange(cache.indexed,cache.count);} ++draws;
 }
 // Chunked prefetch (transition residency): upload at most
 // chunkVerts of `revision` into the slot's alternate VBO and swap
 // it in when complete. Returns true when the slot holds
 // `revision`. The swap never runs under a queued draw: callers
 // drive prefetch before queueing draws against the slot, and a
 // queued slot defers the swap to a later call. The alternate
 // buffer is allocated once per pending revision; each call moves
 // at most chunkVerts through glBufferSubData, so no crossing
 // frame pays a full glBufferData realloc for a prefetched model.
 bool cachedPrefetch(const Model& m,unsigned index,unsigned long long revision,int chunkVerts) {
  auto& cache=caches.at(index);
  if(!cacheNeedsUpload(cache.valid,cache.revision,revision)) { cache.pendingValid=false;cache.pendingPacked.clear(); return true; }
  if(cache.queued) return false;
  if(chunkVerts<=0) return false;
  if(!cache.pendingValid || cache.pendingRevision!=revision) {
   cache.pendingPacked=packStaticModel(m,index,false,&cache.pendingCullable);
    cache.pendingIndexed=indexedStatic&&!isActorCacheIndex(index)&&!cache.pendingPacked.empty();
    if(cache.pendingIndexed) { std::vector<GpuVertex> unique; buildStaticIndex(cache.pendingPacked,unique,cache.pendingIndices); cache.pendingIndexCount=static_cast<int>(cache.pendingPacked.size()); cache.pendingPacked=std::move(unique); } else cache.pendingIndices.clear();
   cache.pendingTotal=static_cast<int>(cache.pendingPacked.size());cache.pendingUploaded=0;cache.pendingRevision=revision;cache.pendingValid=true;
   if(!cache.altVao) {glGenVertexArrays(1,&cache.altVao);glGenBuffers(1,&cache.altVbo);}
    if(cache.pendingIndexed) { if(!cache.altIbo) glGenBuffers(1,&cache.altIbo); glBindVertexArray(cache.altVao); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,cache.altIbo); glBufferData(GL_ELEMENT_ARRAY_BUFFER,static_cast<GLsizeiptr>(cache.pendingIndices.size()*sizeof(std::uint32_t)),cache.pendingIndices.data(),GL_STATIC_DRAW); } else if(cache.altIbo) { glBindVertexArray(cache.altVao); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,0); }
   glBindVertexArray(cache.altVao);glBindBuffer(GL_ARRAY_BUFFER,cache.altVbo);
   glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(std::max(1,cache.pendingTotal))*static_cast<GLsizeiptr>(sizeof(GpuVertex)),nullptr,GL_STATIC_DRAW);attributes();
   if(glGetError()!=GL_NO_ERROR) throw std::runtime_error("Static GPU prefetch allocation failed");
  }
  const int left=cache.pendingTotal-cache.pendingUploaded;
  const int n=left<chunkVerts?left:chunkVerts;
  if(n>0) {
   glBindVertexArray(cache.altVao);glBindBuffer(GL_ARRAY_BUFFER,cache.altVbo);
   glBufferSubData(GL_ARRAY_BUFFER,static_cast<GLintptr>(cache.pendingUploaded)*static_cast<GLintptr>(sizeof(GpuVertex)),static_cast<GLsizeiptr>(n)*static_cast<GLsizeiptr>(sizeof(GpuVertex)),cache.pendingPacked.data()+cache.pendingUploaded);
   if(glGetError()!=GL_NO_ERROR) throw std::runtime_error("Static GPU prefetch upload failed");
   cache.pendingUploaded+=n;uploadBytes+=static_cast<std::size_t>(n)*sizeof(GpuVertex);
  }
  if(cache.pendingUploaded>=cache.pendingTotal) {
   std::swap(cache.vao,cache.altVao);std::swap(cache.vbo,cache.altVbo);std::swap(cache.ibo,cache.altIbo);cache.indexed=cache.pendingIndexed;
   cache.count=static_cast<GLsizei>(cache.pendingIndexed?cache.pendingIndexCount:cache.pendingTotal);cache.revision=cache.pendingRevision;cache.valid=true;cache.cullable=cache.pendingCullable;
   if(index==kHallWeatherCacheIndex) noteHallLayerBUpload(static_cast<std::size_t>(cache.pendingTotal)*sizeof(GpuVertex));
   cache.pendingValid=false;cache.pendingPacked.clear();
   if(isActorCacheIndex(index)) seatDirty=true;
   return true;
  }
  return false;
 }
 // Layer A hall prefetch: the same chunked pattern for the hall VAO,
 // so the first Market entry does not pay the full Layer A upload.
 // hall() completes immediately if entered before this finishes.
 bool prefetchHall(const Model& m,int chunkVerts) {
  if(hallCount) { hallPendingValid=false;hallPendingPacked.clear(); return true; }
  if(chunkVerts<=0) return false;
  if(!hallPendingValid) {
   hallPendingPacked=packHallModel(m,hallPendingCullable);
   hallPendingIndexed=indexedStatic&&!hallPendingPacked.empty();
   if(hallPendingIndexed) { std::vector<GpuVertex> unique; buildStaticIndex(hallPendingPacked,unique,hallPendingIndices); hallPendingPacked=std::move(unique); } else hallPendingIndices.clear();
   hallPendingTotal=static_cast<int>(hallPendingPacked.size());hallPendingUploaded=0;hallPendingValid=true;
   if(!hallAltVao) {glGenVertexArrays(1,&hallAltVao);glGenBuffers(1,&hallAltVbo);}
   if(hallPendingIndexed) { if(!hallAltIbo) glGenBuffers(1,&hallAltIbo); glBindVertexArray(hallAltVao); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,hallAltIbo); glBufferData(GL_ELEMENT_ARRAY_BUFFER,static_cast<GLsizeiptr>(hallPendingIndices.size()*sizeof(std::uint32_t)),hallPendingIndices.data(),GL_STATIC_DRAW); } else if(hallAltIbo) { glBindVertexArray(hallAltVao); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,0); }
   glBindVertexArray(hallAltVao);glBindBuffer(GL_ARRAY_BUFFER,hallAltVbo);
   glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(std::max(1,hallPendingTotal))*static_cast<GLsizeiptr>(sizeof(GpuVertex)),nullptr,GL_STATIC_DRAW);attributes();
   if(glGetError()!=GL_NO_ERROR) throw std::runtime_error("Hall prefetch allocation failed");
  }
  const int left=hallPendingTotal-hallPendingUploaded;
  const int n=left<chunkVerts?left:chunkVerts;
  if(n>0) {
   glBindVertexArray(hallAltVao);glBindBuffer(GL_ARRAY_BUFFER,hallAltVbo);
   glBufferSubData(GL_ARRAY_BUFFER,static_cast<GLintptr>(hallPendingUploaded)*static_cast<GLintptr>(sizeof(GpuVertex)),static_cast<GLsizeiptr>(n)*static_cast<GLsizeiptr>(sizeof(GpuVertex)),hallPendingPacked.data()+hallPendingUploaded);
   if(glGetError()!=GL_NO_ERROR) throw std::runtime_error("Hall prefetch upload failed");
   hallPendingUploaded+=n;uploadBytes+=static_cast<std::size_t>(n)*sizeof(GpuVertex);
  }
  if(hallPendingUploaded>=hallPendingTotal) {
   std::swap(hallVao,hallAltVao);std::swap(hallVbo,hallAltVbo);std::swap(hallIbo,hallAltIbo);hallIndexed=hallPendingIndexed;
   hallCount=static_cast<GLsizei>(hallPendingIndexed?hallPendingIndices.size():static_cast<std::size_t>(hallPendingTotal)); hallCullable=hallPendingCullable; noteHallLayerAUpload(static_cast<std::size_t>(hallPendingTotal)*sizeof(GpuVertex));
   hallPendingValid=false;hallPendingPacked.clear();
   return true;
  }
  return false;
 }
 static SeatLocations seatLocationsFor(GLuint prog) {
  SeatLocations s; s.batch=glGetUniformLocation(prog,"seatBatch");
  for(int k=0;k<kRenderCacheActorSlots;k++) {
   const std::string i="["+std::to_string(k)+"]";
   s.actor[size_t(k)]=glGetUniformLocation(prog,("seatActor"+i).c_str());
   s.facing[size_t(k)]=glGetUniformLocation(prog,("seatFacing"+i).c_str());
   s.start[size_t(k)]=glGetUniformLocation(prog,("seatStart"+i).c_str());
   s.bars[size_t(k)]=glGetUniformLocation(prog,("seatBars"+i).c_str());
   s.breath[size_t(k)]=glGetUniformLocation(prog,("seatBreath"+i).c_str());
  }
  return s;
 }
 // seatStart[0] is never read by the shader (its lookup starts at 1), so a
 // driver may drop it; every other location must exist.
 static bool seatLocationsValid(const SeatLocations& s) {
  if(s.batch<0) return false;
  for(int k=0;k<kRenderCacheActorSlots;k++) if(s.actor[size_t(k)]<0||s.facing[size_t(k)]<0||s.bars[size_t(k)]<0||s.breath[size_t(k)]<0||(k&&s.start[size_t(k)]<0)) return false;
  return true;
 }
 // Joins the last queued command when it is a seat batch of this scene whose
 // last slot is lower, so a batch always draws in queue order; otherwise
 // opens a new batch. False when the per-frame record table is full: the
 // caller then queues the seat the old way.
 bool queueSeat(unsigned slot,float x,float z,float bob,float fx,float fz,float barHealth=1,float barCharge=1,float barRevive=1,float breathLift=0) {
  SeatBatch* b=nullptr;
  if(stream->commandCount) {
   const auto& last=stream->commands[stream->commandCount-1];
   if(last.run==issue&&last.owner==this&&last.kind==kKindSeatBatch&&seatBatches[size_t(last.offset)].last<int(slot)) b=&seatBatches[size_t(last.offset)];
  }
  if(!b) {
   if(seatBatchCount==seatBatches.size()) return false;
   const std::size_t at=seatBatchCount++; b=&seatBatches[at]; *b=SeatBatch{};
   stream->queue(issue,this,GLintptr(at),0,kKindSeatBatch);
  }
  b->mask|=1u<<slot; b->last=int(slot);
  const float p[9]={x,z,bob,fx,fz,barHealth,barCharge,barRevive,breathLift};
  for(std::size_t i=0;i<9;i++) b->pose[slot*9+i]=p[i];
  return true;
 }
 // Packs every valid actor slot, in slot order, into seatVbo: orphan (no
 // in-flight frame is touched), then GPU-side copies from each slot's own
 // VBO. Runs once before the shadow pass (prepareDraws, from native.cpp),
 // and from a seat draw if a mid-frame drain reaches one first.
 void prepareSeats() {
  if(!seatReady||!seatDirty) return;
  GLsizeiptr total=0;
  for(int k=0;k<kRenderCacheActorSlots;k++) { const auto& c=caches[actorCacheIndex(unsigned(k))]; if(c.valid) total+=c.count; }
  glBindBuffer(kGlCopyWriteBuffer,seatVbo);
  glBufferData(kGlCopyWriteBuffer,std::max<GLsizeiptr>(1,total)*GLsizeiptr(sizeof(GpuVertex)),nullptr,GL_DYNAMIC_DRAW);
  GLint at=0;
  seatCullable=cullBackfaces;
  for(int k=0;k<kRenderCacheActorSlots;k++) {
   const auto& c=caches[actorCacheIndex(unsigned(k))];
   if(c.valid&&!c.cullable) seatCullable=false;
   seatStart[size_t(k)]=at; seatCount[size_t(k)]=c.valid?c.count:0;
   if(!seatCount[size_t(k)]) continue;
   glBindBuffer(kGlCopyReadBuffer,c.vbo);
   copyBuffer(kGlCopyReadBuffer,kGlCopyWriteBuffer,0,GLintptr(at)*GLintptr(sizeof(GpuVertex)),GLsizeiptr(c.count)*GLsizeiptr(sizeof(GpuVertex)));
   at+=c.count;
  }
  // An empty slot takes the next packed slot's start, so the shader's
  // "highest start <= gl_VertexID" lookup never lands on it.
  GLint next=at;
  for(int k=kRenderCacheActorSlots-1;k>=0;k--) { if(seatCount[size_t(k)]) next=seatStart[size_t(k)]; else seatStart[size_t(k)]=next; }
  seatDirty=false;
 }
 void prepareDraws() { prepareSeats(); }
 // One seat batch: the pose arrays, then one draw per run of packed slots
 // that are all in the batch (one draw when every present seat is in it).
 void drawSeats(const VertexStream::Command& c,const SeatLocations& loc) {
  prepareSeats();
  const auto& b=seatBatches[size_t(c.offset)];
  glUniform1f(loc.batch,1.f);
  for(int k=0;k<kRenderCacheActorSlots;k++) {
   glUniform1i(loc.start[size_t(k)],seatStart[size_t(k)]);
   if(!(b.mask&(1u<<k))) continue;
   const float* p=&b.pose[size_t(k)*9];
   glUniform3f(loc.actor[size_t(k)],p[0],p[1],p[2]); glUniform2f(loc.facing[size_t(k)],p[3],p[4]); glUniform3f(loc.bars[size_t(k)],p[5],p[6],p[7]); glUniform1f(loc.breath[size_t(k)],p[8]);
  }
  glBindVertexArray(seatVao);
  GLint runStart=0; GLsizei runCount=0;
  for(int k=0;k<kRenderCacheActorSlots;k++) {
   const GLsizei n=seatCount[size_t(k)];
   if(!n) continue;
   if(b.mask&(1u<<k)) { if(!runCount) runStart=seatStart[size_t(k)]; runCount+=n; }
   else if(runCount) { glDrawArrays(GL_TRIANGLES,runStart,runCount); runCount=0; }
  }
  if(runCount) glDrawArrays(GL_TRIANGLES,runStart,runCount);
 }
 static MorphLocations morphLocationsFor(GLuint prog) {
  return MorphLocations{glGetUniformLocation(prog,"morphA"),glGetUniformLocation(prog,"morphB"),glGetUniformLocation(prog,"morphScale"),glGetUniformLocation(prog,"morphCenter")};
 }
 static bool morphLocationsValid(const MorphLocations& m) { return m.a>=0&&m.b>=0&&m.scale>=0&&m.center>=0; }
 // Renderer R5: queues one Forge boss frame (forgeBossFrame) for GPU keyframe
 // playback. A new asset re-specifies the base buffer (draining any queued
 // morph first); keyframes upload once each, on first use for that asset.
 // False (nothing queued) when R5 is not ready or the frame is malformed:
 // the caller then draws forgeBossModel as before.
 bool forgeMorph(const ForgeBossFrame& f) {
  if(!morphReady||!stream||!f.data||f.asset<0) return false;
  const ForgeMorphAsset& a=*f.data;
  if(f.fa<0||f.fa>=a.frames||f.fb<0||f.fb>=a.frames||a.engineVertices==0) return false;
  if(morphAsset!=f.asset||morphData!=f.data) {
   if(morphQueued) stream->drain();
   morphQueued=false; morphAsset=-1; morphData=nullptr;
   const Model base=forgeMorphBaseModel(a);
   std::vector<GpuVertex> packed; packed.reserve(a.engineVertices);
   for(const auto& part:base.parts) {
    const float texSlot=static_cast<float>(part.textureSlot);
    for(const auto& v:part.mesh.vertices) packed.push_back(compactOf(v,part.r,part.g,part.b,v.shade,texSlot,part.roughness,part.metalness));
   }
   if(!morphVao) { glGenVertexArrays(1,&morphVao); glGenBuffers(1,&morphBaseVbo); }
   glBindVertexArray(morphVao); glBindBuffer(GL_ARRAY_BUFFER,morphBaseVbo);
   glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(packed.size()*sizeof(GpuVertex)),packed.data(),GL_STATIC_DRAW); attributes();
   for(GLuint loc=8;loc<12;loc++) { glEnableVertexAttribArray(loc); glVertexAttribDivisor(loc,0); }
   if(glGetError()!=GL_NO_ERROR) return false;
   uploadBytes+=packed.size()*sizeof(GpuVertex);
   morphCount=static_cast<GLsizei>(packed.size()); morphAsset=f.asset; morphData=&a;
   if(morphKeys.size()<static_cast<std::size_t>(a.frames)) {
    const std::size_t had=morphKeys.size();
    morphKeys.resize(static_cast<std::size_t>(a.frames)); morphKeyAsset.resize(static_cast<std::size_t>(a.frames),-1);
    glGenBuffers(static_cast<GLsizei>(morphKeys.size()-had),morphKeys.data()+had);
   }
  }
  if(!loadMorphKey(f.fa)||!loadMorphKey(f.fb)) return false;
  glStats.group=Models;
  stream->queue(issue,this,0,morphCount,kKindForgeMorph,f.x,f.y,f.z,f.w,f.flash,static_cast<float>(f.fa),static_cast<float>(f.fb),1.f,0.f);
  morphQueued=true; ++draws;
  return true;
 }
 // One keyframe of the current asset, uploaded whole into its own buffer the
 // first time it is needed; a buffer still holding another asset's keyframe
 // is re-specified (glBufferData orphans, so in-flight frames keep theirs).
 bool loadMorphKey(int frame) { if(!morphData||frame<0||frame>=morphData->frames) return false;
  const auto at=static_cast<std::size_t>(frame); if(at>=morphKeys.size()||at>=morphKeyAsset.size()||!morphKeys[at]) return false;
  if(morphKeyAsset[at]==morphAsset) return true;
  morphStaging.resize(morphData->engineVertices);
  forgeMorphPackKeyframe(*morphData,frame,morphStaging.data());
  const auto bytes=static_cast<GLsizeiptr>(morphStaging.size()*sizeof(ForgeMorphKeyVertex));
  glBindBuffer(GL_ARRAY_BUFFER,morphKeys[at]);
  glBufferData(GL_ARRAY_BUFFER,bytes,morphStaging.data(),GL_STATIC_DRAW);
  if(glGetError()!=GL_NO_ERROR) { morphKeyAsset[at]=-1; return false; }
  morphKeyAsset[at]=morphAsset; uploadBytes+=static_cast<std::size_t>(bytes);
  return true;
 }
 static void bindMorphKey(GLuint loc,GLuint buffer) {
  glBindBuffer(GL_ARRAY_BUFFER,buffer);
  glVertexAttribPointer(loc,3,GL_SHORT,GL_FALSE,static_cast<GLsizei>(kForgeMorphKeyStride),nullptr);
  glVertexAttribPointer(loc+1,3,GL_BYTE,GL_FALSE,static_cast<GLsizei>(kForgeMorphKeyStride),reinterpret_cast<const void*>(kForgeMorphNormalOffset));
 }
 // One morph command (colour or depth program already in use): payload is
 // placement r/g/b, weight a, flash d, keyframes e/f (queued by forgeMorph).
 void drawMorph(const VertexStream::Command& c,const MorphLocations& loc) { if(!morphData||!morphVao||!morphReady) return; const int fa=static_cast<int>(c.e),fb=static_cast<int>(c.f); if(fa<0||fb<0||fa>=morphData->frames||fb>=morphData->frames) return; const auto ia=static_cast<std::size_t>(fa),ib=static_cast<std::size_t>(fb); if(ia>=morphKeys.size()||ib>=morphKeys.size()||!morphKeys[ia]||!morphKeys[ib]) return;
  glUniform4f(loc.a,c.r,c.g,c.b,c.a); glUniform2f(loc.b,1.f,c.d);
  glUniform3f(loc.scale,morphData->scale[0],morphData->scale[1],morphData->scale[2]);
  glUniform3f(loc.center,morphData->center[0],morphData->center[1],morphData->center[2]);
  glBindVertexArray(morphVao);
  bindMorphKey(8,morphKeys[ia]);
  bindMorphKey(10,morphKeys[ib]);
  glDrawArrays(GL_TRIANGLES,0,c.count);
 }
 static BossLocations bossLocationsFor(GLuint prog) {
  BossLocations b{glGetUniformLocation(prog,"bossA"),glGetUniformLocation(prog,"bossB"),glGetUniformLocation(prog,"bossC"),{}};
  for(int f=0;f<6;f++) b.flame[size_t(f)]=glGetUniformLocation(prog,("bossFlame["+std::to_string(f)+"]").c_str());
  return b;
 }
 static bool bossLocationsValid(const BossLocations& b) {
  if(b.a<0||b.b<0||b.c<0) return false;
  for(auto l:b.flame) if(l<0) return false;
  return true;
 }
 // Queues the tagged canonical chicken (boss_resident.h) with this frame's
 // pose. The slot uploads only when `revision` changes (a new visual state);
 // false when the per-frame pose table is full (the caller then draws the
 // per-frame model).
 bool residentBoss(const Model& tagged,unsigned long long revision,const BossPose& pose) {
  if(!bossReady||!stream||bossPoseCount==bossPoses.size()) return false;
  const std::size_t at=bossPoseCount++;
  bossPoses[at]=pose;
  cached(tagged,kBossCacheIndex,revision,0,0,0,0,0,false,GLintptr(at));
  return true;
 }
 void bossUniforms(const VertexStream::Command& c,const BossLocations& loc) const {
  const auto& p=bossPoses[size_t(c.offset)];
  glUniform4f(loc.a,p.a[0],p.a[1],p.a[2],p.a[3]);
  glUniform4f(loc.b,p.b[0],p.b[1],p.b[2],p.b[3]);
  glUniform4f(loc.c,p.c[0],p.c[1],p.c[2],p.c[3]);
  for(std::size_t f=0;f<6;f++) glUniform3f(loc.flame[f],p.flame[f*3],p.flame[f*3+1],p.flame[f*3+2]);
 }
 void scatter(float progress) {
  uniforms(eggs); glBindVertexArray(eggVao);
  if(progress!=lastEggProgress) {
   if(stream&&eggQueued) stream->drain();eggQueued=false;
   std::array<float,kDecorativeEggs*3> positions{};
   for(int i=0;i<kDecorativeEggs;i++) { const auto p=scatterEgg(i,progress); positions[i*3]=p.x; positions[i*3+1]=p.y; positions[i*3+2]=p.z; }
   glBindBuffer(GL_ARRAY_BUFFER,eggInstances); glBufferSubData(GL_ARRAY_BUFFER,0,sizeof(positions),positions.data());
   uploadBytes+=sizeof(positions); lastEggProgress=progress;
  }
  glStats.group=Eggs;
  if(stream) {stream->queue(issue,this,0,eggCount,kKindEggs);eggQueued=true;}else glDrawArraysInstanced(GL_TRIANGLES,0,eggCount,kDecorativeEggs); ++draws;
 }
 // Lazily creates the depth texture + FBO. Any failure latches
 // shadowFailed: the game renders exactly as before, with contact
 // quads carrying the grounding. The framebuffer binding is restored.
 bool ensureShadowMap() {
  if(shadowTex) return true;
  if(shadowFailed || !depth) return false;
  GLint bound=0; glGetIntegerv(GL_FRAMEBUFFER_BINDING,&bound);
  glGenTextures(1,&shadowTex);
  glBindTexture(GL_TEXTURE_2D,shadowTex);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT16,kShadowMapSize,kShadowMapSize,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_SHORT,nullptr);
  glGenFramebuffers(1,&shadowFbo);
  glBindFramebuffer(GL_FRAMEBUFFER,shadowFbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,shadowTex,0);
  // Depth-only FBO (Grok G-021): this FBO has no color attachment,
  // so the draw and read buffers are GL_NONE, which declares there
  // is no color buffer to draw or read. Leaving the default
  // COLOR_ATTACHMENT0 selected with an empty attachment point is
  // not guaranteed on all drivers (errors or discarded output).
  // The state belongs to this FBO; the restored binding is unaffected.
  const GLenum noColor=GL_NONE;
  glDrawBuffers(1,&noColor);
  glReadBuffer(GL_NONE);
  const bool ok=glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE && glGetError()==GL_NO_ERROR;
  glBindFramebuffer(GL_FRAMEBUFFER,bound);
  if(!ok) { glDeleteFramebuffers(1,&shadowFbo); shadowFbo=0; glDeleteTextures(1,&shadowTex); shadowTex=0; shadowFailed=true; return false; }
  return true;
 }
 void uniformsDepth(bool resetPose=true) {
  glUseProgram(depth);
  glUniformMatrix4fv(depthLocations.shadowMatrix,1,GL_FALSE,shadowMatrix.m);
  if(resetPose) {glUniform3f(depthLocations.actor,0,0,0); glUniform2f(depthLocations.facing,0,0); if(depthLocations.bars>=0) glUniform3f(depthLocations.bars,1,1,1); if(depthLocations.breath>=0) glUniform1f(depthLocations.breath,0.f);}
  if(seatReady) glUniform1f(seatLocations[1].batch,0.f);
  if(morphReady) glUniform2f(morphLocations[1].b,0.f,0.f);
 }
 // Depth-only twin of issue(): same bindings, depth program, no
 // textures, no blending. Contact blobs (kind 1) and eggs (kind 27)
 // do not cast. Posed cached models (kinds 5-16) and district slots
 // (kinds 17-26) carry their actor uniforms so their shadows match
 // their poses and offsets.
 static void issueDepth(void* owner,const VertexStream::Command& c) {
  if(c.kind==kKindShadowBlob || c.kind==kKindEggs) return;
  glStats.group=ShadowDepth; // R0: depth draws count in their own group
  auto& g=*static_cast<GpuScene*>(owner);
  const bool posed=isActorKind(c.kind)||isDistrictKind(c.kind)||isNpcKind(c.kind)||isWayfindingArrowKind(c.kind);
  g.uniformsDepth(!posed); // RT-11 (E8): posed draws set their pose below
  if(c.kind==kKindSeatBatch) {g.drawSeats(c,g.seatLocations[1]);return;}
  if(c.kind==kKindForgeMorph) {g.drawMorph(c,g.morphLocations[1]);return;} // R5: posed Forge boss casts its posed shadow
  if(c.kind==kKindBoss) g.bossUniforms(c,g.bossLocations[1]);
  if(posed) {glUniform3f(g.depthLocations.actor,c.r,c.g,c.b);glUniform2f(g.depthLocations.facing,c.a,c.d); if(g.depthLocations.bars>=0) glUniform3f(g.depthLocations.bars,c.e,c.f,c.h); if(g.depthLocations.breath>=0) glUniform1f(g.depthLocations.breath,c.i);}
  if(c.kind==kKindDynamic) {
   glBindVertexArray(g.vao);glBindBuffer(GL_ARRAY_BUFFER,g.stream->buffers[g.stream->current]);
   bindCompactAttribs(c.offset);
  } else glBindVertexArray(c.kind==kKindHall?g.hallVao:g.caches[size_t(cacheIndexForKind(c.kind))].vao);
  drawStaticRange(g.kindIndexed(c.kind),c.count);
 }
 static void issue(void* owner,const VertexStream::Command& c) {
  auto& g=*static_cast<GpuScene*>(owner);
  glStats.group=c.kind==kKindEggs?Eggs:c.kind==kKindShadowBlob?Shadows:((c.kind>=kKindHall&&c.kind<kKindActorBase)||isDistrictKind(c.kind))?StaticWorld:Models;
  glDisable(GL_BLEND);glDepthMask(GL_TRUE);
  if(c.kind==kKindEggs) {g.uniforms(g.eggs);glBindVertexArray(g.eggVao);glDrawArraysInstanced(GL_TRIANGLES,0,c.count,kDecorativeEggs);return;}
  const bool posed=isActorKind(c.kind)||isDistrictKind(c.kind)||isNpcKind(c.kind)||isWayfindingArrowKind(c.kind);
  g.uniforms(g.lit,c.kind==kKindShadowBlob,!posed); // RT-11 (E8): posed draws set their pose below
  // debug.ramen.cull_backfaces: culling is on only around a draw whose
  // geometry was prepared (closed parts wound CCW-outward, open parts
  // two-sided), and is switched back off after it, so every other draw in
  // the frame (overlays, boxes, blits, the depth pass) sees the old state.
  const bool cull=g.cullableKind(c.kind);
  if(cull) glEnable(GL_CULL_FACE);
  if(c.kind==kKindSeatBatch) {g.drawSeats(c,g.seatLocations[0]);if(cull) glDisable(GL_CULL_FACE);return;}
  if(c.kind==kKindForgeMorph) {g.drawMorph(c,g.morphLocations[0]);return;}
  if(c.kind==kKindBoss) g.bossUniforms(c,g.bossLocations[0]);
  if(posed) {glUniform3f(g.locations[0].actor,c.r,c.g,c.b);glUniform2f(g.locations[0].facing,c.a,c.d); if(g.locations[0].bars>=0) glUniform3f(g.locations[0].bars,c.e,c.f,c.h); if(g.locations[0].breath>=0) glUniform1f(g.locations[0].breath,c.i);}
  if(c.kind==kKindDynamic||c.kind==kKindShadowBlob) {
   glBindVertexArray(g.vao);glBindBuffer(GL_ARRAY_BUFFER,g.stream->buffers[g.stream->current]);
   bindCompactAttribs(c.offset);
   if(c.kind==kKindShadowBlob) {glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);}
  } else glBindVertexArray(c.kind==kKindHall?g.hallVao:g.caches[size_t(cacheIndexForKind(c.kind))].vao);
  drawStaticRange(g.kindIndexed(c.kind),c.count);glDepthMask(GL_TRUE);glDisable(GL_BLEND);
  if(cull) glDisable(GL_CULL_FACE);
 }
 void shadow(float x,float z,float rx,float rz,float opacity=.22f) {
  constexpr int segments=20;
  struct ShadowLut { std::array<float,segments+1> c{}, s{}; };
  static const ShadowLut lut=[]{
   ShadowLut t;
   for(int i=0;i<=segments;i++) {
    const float a=float(i)*6.2831853f/segments;
    t.c[static_cast<std::size_t>(i)]=std::cos(a);
    t.s[static_cast<std::size_t>(i)]=std::sin(a);
   }
   return t;
  }();
  for(int i=0;i<segments;i++) {
   const std::size_t idx=static_cast<std::size_t>(i);
   scratch[i*3]={x,.035f,z,0,1,0,1,1,1,opacity,0,0,-1,.85f,0};
   scratch[i*3+1]={x+lut.c[idx]*rx,.035f,z+lut.s[idx]*rz,0,1,0,1,1,1,0,0,0,-1,.85f,0};
   scratch[i*3+2]={x+lut.c[idx+1]*rx,.035f,z+lut.s[idx+1]*rz,0,1,0,1,1,1,0,0,0,-1,.85f,0};
  }
  if(!stream) {glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);}
  dynamicDraw(segments*3,true);
  if(!stream) {glDepthMask(GL_TRUE); glDisable(GL_BLEND);}
 }
};
} // namespace ramen
