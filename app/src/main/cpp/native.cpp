#include <jni.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#if defined(RAMEN_BUILD_VULKAN_V5)
#include <memory>
#include <android/native_window_jni.h>
#include "app/src/main/cpp/renderer_v5/vk_renderer_v5.h"
#endif
#include "gameplay/simulation.h"
#include "gameplay/jni_contract.h" // frame packet sizes: the Java arrays must match (see docs/phase-d-native-expansion.md)
#include "gameplay/arena.h"
#include "gameplay/boss_registry.h"
#include "gameplay/display_scaling.h"
#include "gameplay/telemetry.h" // Passive telemetry recorder (validation P4): ring + record schema, no sampling of its own.
#include <array>
#include <map>
#include <mutex>
#include <string>
#include <utility>
#include <vector>
#include "gameplay/checkpoint.h"
#include "gameplay/opening.h"
#include "gameplay/session.h"
#include "gameplay/hunger_mark.h" // Starving player: the H over the head (drawn in drawPlayer/vkDrawPlayer)
#include "gameplay/opening_arena_blocks.h" // composed racks/lanterns + pad outlines, opening fight only (Boss photo 2026-12-10)
#include "gameplay/gate_arch.h" // stone gate arch material + stay-lock barrier (Boss photos 2026-12-10)
#include "gameplay/qa_lab.h" // RAMEN QA LAB checks (validation P5): scratch-state replay/codec checks, additive JNI only.
#include "gameplay/voice_text.h" // Voice milestone (C4): speakableText() derivation, refreshed once per frame below
#include "gameplay/cutaway.h" // world navigation 2026-11-16: buildings in front of a player drop to stubs
#include "gameplay/transition_residency.h" // fix batch 0606: adjacent-area prefetch decisions
#include "gameplay/wayfinding_arrow_mesh.h"
#include "gameplay/save_migration.h"
#include "gameplay/draw_result.h" // drawModel(expression): no copy of an existing Model
#include "gameplay/egg_scatter.h"
#include "gameplay/farewell.h"
#include "gameplay/mesh.h"
#include "gameplay/models.h"
#include "gameplay/npc_models.h"
#include "gameplay/npc_mesh_cache.h"
#include "gameplay/npc_resident.h"
#include "gameplay/npc_lod.h"
#include "gameplay/box_batch.h"
#include "gameplay/environment.h"
#include "gameplay/bosses/regional_models_a.h"
#include "gameplay/bosses/regional_models_b.h"
#include "gameplay/bosses/regional_models_c.h"
#include "gameplay/bosses/susano_model.h"
#include "gameplay/boss_model_set.h"
#include "gameplay/forge_boss_models.h" // Forge boss visuals (visual only; procedural models stay the fallback)
#include "gameplay/job_pool.h"
#include "gameplay/player_rebuild.h" // RT-11 (A): parallel resident player rebuild
#include "gameplay/arena_props_model.h"
#include "gameplay/scenes/market_scene.h"
#include "gameplay/scenes/canal_scene.h"
#include "gameplay/material_kit.h"
#include "gameplay/campaign.h"
#include "gameplay/scenes/kelley_scene.h"
#include "gameplay/scenes/common_scene.h"
#include "gameplay/scenes/portland_scene.h"
#include "gameplay/scenes/southbridge_scene.h"
#include "gameplay/scenes/lake_scene.h"
#include "gameplay/scenes/technocopia_scene.h"
#include "gameplay/scenes/norwich_scene.h"
#include "gameplay/scenes/wave2_scenes.h"
#include "gameplay/scenes/market_interior.h"
#include "gameplay/vistas.h"
#include "gameplay/polish_kit.h"
#include "gameplay/pedestrians.h"
#include "gameplay/egg_scatter_policy.h"
#include "gameplay/boss_arenas.h"
#include "gameplay/boss_shops.h"
#include "gameplay/walkup_speakers.h"
#include "gameplay/crazy_npc_monologue.h"
#include "gameplay/story_npc_bodies.h"
#include "gameplay/pause_menu.h"
#include "gameplay/quest_markers.h" // R1 M4: quest marker lines for the map text JNI below
#include "gameplay/telegraph_ring.h"
#include "gameplay/atmosphere.h" // telegraph/egg colours (Batch N1, DEV-138): the ring and egg literals live here, not inline
#include "gameplay/boss_disc.h"
#include "upscale/gl_upscaler.h" // Upscaler milestone 1: scene target + base upscale (NullBackend only; no ML)
#include <bit>
#include "gl_stats.h"
#include "render_switches.h"
#include "renderer_v5/switches_v5.h" // renderer R-series fallback switches (debug.ramen.* properties)
#include "gpu_clock.h"
#include "gpu_timeline_android.h" // GPU completion timeline: per-pass fence times + EGL frame timestamps (profiling only)
#include "stream.h"
#include "boxes.h"
#include "gfx.h"
#include "fixture.h"
namespace {
ramen::Simulation simulation;
ramen::Arena makeArena() { return ramen::makeOpeningFight(); }
// Phase 9: one Session owns opening -> fight -> ramen counter flow (gameplay/session.h); guarded by arenaMutex.
ramen::Session session;
ramen::Profiler profiler; // Off by default, diagnostic-only, guarded by arenaMutex.
ramen::upscale::GlUpscaler upscaler; // Upscaler milestone 1: scene target + base upscale, guarded by arenaMutex like the rest of the session.
ramen::Arena& arena=session.arena;
std::mutex arenaMutex;
ramen::MarketOpening& opening=session.opening; // Phase 8: Worcester Public Market opening precedes the fight
ramen::Restaurant& meal=session.meal;        // Phase 9: ramen counter, food tray, hunger
ramen::ProfileScenario profileScenario(unsigned presence) {
 if(session.fortuneBlocking()) return ramen::ProfileScenario::Opening;
 if(!session.opening.fightReady()) return ramen::ProfileScenario::Opening;
 if(session.world.exploring) return ramen::ProfileScenario::Streaming;
 if(session.meal.counterOpen) return ramen::ProfileScenario::Counter;
 int players=0; for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) ++players;
 if(players==4 && !ramen::fightOver(session.arena)) return ramen::ProfileScenario::GoldenChickenFour;
 if(session.outdoors() && session.weather.raining()) return ramen::ProfileScenario::Rain;
 return players==4?ramen::ProfileScenario::FourPlayer:ramen::ProfileScenario::Courtyard;
}
GLuint program{},vao{},vbo{},rainVao{},rainVbo{};
GLint tint{};
ramen::GpuScene gpu;
// Vulkan wiring Batch A: the render backend is chosen once at surface
// creation (debug.ramen.vulkan_backend, GLES default). Vulkan state exists
// only in RAMEN_BUILD_VULKAN_V5 builds; the GLES path is unchanged.
enum class RenderBackend { Gles, Vulkan };
RenderBackend renderBackend=RenderBackend::Gles;
bool vulkanDead=false; // session latch: set on any Vulkan failure, GLES for the rest of the session
#if defined(RAMEN_BUILD_VULKAN_V5)
std::unique_ptr<ramen::v5::VkRendererV5> vkRenderer;
ANativeWindow* vkWindow=nullptr;
#endif
bool vulkanBackendWanted() {
#if defined(RAMEN_BUILD_VULKAN_V5)
 return !vulkanDead && ramen::v5::RendererV5Switches::loadFromProps().vulkanBackend;
#else
 return false;
#endif
}
bool vulkanBackendActive() { return renderBackend==RenderBackend::Vulkan && !vulkanDead; }
ramen::GpuClock gpuClock;
ramen::GpuTimeline gpuTimeline;
int gpuLoad=1; // GPU timeline load test: the probe scene pass runs this many times (gfxGpuLoad extra, probe launches only)
ramen::FrameStats frameStats;
ramen::TelemetryRing telemetryRing; // Passive telemetry (P4): off by default, guarded by arenaMutex like profiler.
// FrameStats window sink: stamps the live Profiler scenario and pushes
// the completed window into the ring. Runs inside frame(), under
// arenaMutex, once per 120 rendered frames.
void telemetryFrameSink(const ramen::FrameWindowSummary& summary,void* context) {
 auto* ring=static_cast<ramen::TelemetryRing*>(context);
 if(ring!=nullptr) ring->push(ramen::makeFrameWindowRecord(summary,profiler.scenario));
}
// Per-frame JNI strings (engine efficiency): a polled text getter called every frame
// would allocate a new Java String each call. cachedJString returns the previous
// String object while the text is unchanged, so steady frames allocate nothing.
struct CachedJString { std::mutex lock; std::string text; jstring global=nullptr; };
jstring cachedJString(JNIEnv* env,CachedJString& cache,const std::string& text) {
 std::lock_guard<std::mutex> guard(cache.lock);
 if(cache.global!=nullptr && cache.text==text) return static_cast<jstring>(env->NewLocalRef(cache.global));
 jstring fresh=env->NewStringUTF(text.c_str()); if(fresh==nullptr) return nullptr;
 if(cache.global!=nullptr) env->DeleteGlobalRef(cache.global);
 cache.global=static_cast<jstring>(env->NewGlobalRef(fresh)); cache.text=text;
 return fresh;
}
CachedJString tutorialCueCache;
CachedJString cinematicTextCache;
CachedJString openingTextCache;
CachedJString worldTextCache;
CachedJString restaurantTextCache;
CachedJString weatherTextCache;
CachedJString bossSuiteTextCache;
CachedJString voiceEventCache;
CachedJString regionalBossNameCache;
CachedJString exploreRefusalCache;
CachedJString counterRefusalCache;
CachedJString catRefusalCache;
CachedJString characterTextCache;
CachedJString questJournalTextCache;
CachedJString questJournalTargetsCache;
CachedJString mapTextCache;
CachedJString upscaleTextCache;
CachedJString profileTextCache;
// Re-arm the FrameStats sink after any frameStats={} reset. Callers
// hold arenaMutex, except initialize() which runs on the GL thread
// before any frame. The sink is live only while telemetry is enabled.
void refreshFrameStatsSink() {
 frameStats.sink=telemetryRing.isEnabled()?&telemetryFrameSink:nullptr;
 frameStats.sinkContext=&telemetryRing;
}
int graphicsMode=0;
ramen::VertexStream vertexStream;
// The scene target's bind and clear are deferred until the first color draw
// so the shadow pass, which runs once the frame's commands are queued, does
// not split the scene's render pass in two (a tile-based GPU would otherwise
// store the cleared target, render the shadow map, then load the target back).
struct SceneTarget { bool pending{}; bool bind{}; GLuint framebuffer{}; int w{},h{}; } sceneTarget;
void prepareSceneTarget() {
 if(!sceneTarget.pending) return;
 sceneTarget.pending=false;
 if(sceneTarget.bind) { glBindFramebuffer(GL_FRAMEBUFFER,sceneTarget.framebuffer); glViewport(0,0,sceneTarget.w,sceneTarget.h); }
 glClearColor(.025f,.035f,.055f,1); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
}
ramen::GpuBoxes gpuBoxes;
bool actorBatchOrder=false; // landed OFF pending Boss device screenshot approval (clustered-pixel check); debug.ramen.actorbatch=1 enables // renderer R2: the Golden Chicken seat loop draws pads, shadows, players as three runs (debug.ramen.actorbatch)
void legacyState() { if(graphicsMode>0) return; glUseProgram(program); glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,vbo); }
float aspect=1;
// Render scaling (DM-06 / D10): the window size, the quality preset
// (0 Performance, 1 Balanced, 2 Automatic), and the offscreen
// framebuffer used when the internal target is smaller than the
// window. The blit program presents the framebuffer to the screen.
// All of these are GL-context resources: initialize() rebuilds the
// programs and resets the framebuffer handles on every surface
// creation (a lost context reclaims the old objects with the EGL
// context). A missing blit program or an incomplete framebuffer falls
// back to direct rendering; the setting then has no effect.
int windowW{1},windowH{1};
int renderQuality{1};
int graphicsHeightCap{900};
int graphicsProbeScene{};
unsigned fixtureCycle{};double fixturePrevious{},fixtureAccumulator{};
// RAMEN QA LAB render probe (validation P5): capture state for one
// paused frame. Armed only by qaArmRenderProbe, itself called only
// from the Lab panel flow; the frame function fills the capture
// once and disarms itself. All fields are touched only under
// arenaMutex (the frame function holds it for its whole body).
bool qaRenderArmed{};
bool qaRenderCaptured{};
std::size_t qaRenderDraws{};
unsigned qaRenderGlError{};
GLuint blitProgram{},blitVao{},blitVbo{};
GLuint fbo{},fboTexture{},fboDepth{};
int fboW{},fboH{};
// Create (or reuse) the offscreen framebuffer at w x h, with a depth
// renderbuffer (the scene uses GL_DEPTH_TEST). Returns false when the
// framebuffer cannot be completed; the caller then renders directly.
bool ensureFbo(int w,int h) {
 if(w<=0 || h<=0) return false;
 if(fbo!=0 && fboW==w && fboH==h) return true;
 if(fbo!=0) { glDeleteFramebuffers(1,&fbo); fbo=0; }
 if(fboTexture!=0) { glDeleteTextures(1,&fboTexture); fboTexture=0; }
 if(fboDepth!=0) { glDeleteRenderbuffers(1,&fboDepth); fboDepth=0; }
 glGenFramebuffers(1,&fbo); glBindFramebuffer(GL_FRAMEBUFFER,fbo);
 glGenTextures(1,&fboTexture); glBindTexture(GL_TEXTURE_2D,fboTexture);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,fboTexture,0);
 glGenRenderbuffers(1,&fboDepth); glBindRenderbuffer(GL_RENDERBUFFER,fboDepth);
 glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,w,h);
 glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,fboDepth);
 const bool ok=glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
 if(!ok) { glDeleteFramebuffers(1,&fbo); fbo=0; glDeleteTextures(1,&fboTexture); fboTexture=0; glDeleteRenderbuffers(1,&fboDepth); fboDepth=0; glBindFramebuffer(GL_FRAMEBUFFER,0); return false; }
 fboW=w; fboH=h; return true;
}
ramen::CameraFrame currentCameraFrame{ramen::gameplayCameraFrame()};
bool marketProjection=false;
float viewHalfHeight() {
 const float base=marketProjection?ramen::marketViewHalfHeight(aspect):std::max(6.4f,9.f/aspect);
 return base/currentCameraFrame.zoom;
}
GLuint shader(GLenum type,const char* source) {
 GLuint s=glCreateShader(type); glShaderSource(s,1,&source,nullptr); glCompileShader(s);
 GLint ok=0; glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
 if(!ok) { char message[1024]; glGetShaderInfoLog(s,1024,nullptr,message); __android_log_print(ANDROID_LOG_ERROR,"RamenTime","%s",message); glDeleteShader(s); return 0; }
 return s;
}
void issueLegacy(void*,const ramen::VertexStream::Command& c) {
 ramen::glStats.group=c.kind==1?ramen::Rain:c.kind==2?ramen::Boxes:ramen::Guides;
 glDisable(GL_BLEND);glDepthMask(c.kind==1?GL_FALSE:GL_TRUE);glUseProgram(program);
 glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vertexStream.buffers[vertexStream.current]);
 glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,4*sizeof(float),reinterpret_cast<void*>(c.offset));
 glVertexAttribPointer(1,1,GL_FLOAT,GL_FALSE,4*sizeof(float),reinterpret_cast<void*>(c.offset+3*sizeof(float)));
 glUniform3f(tint,c.r,c.g,c.b);glDrawArrays(c.kind==1?GL_LINES:GL_TRIANGLES,0,c.count);glDepthMask(GL_TRUE);
}
void submitLegacy(const float* data,size_t count,float r,float g,float b,bool lines=false,bool boxes=false) {
 ramen::glStats.group=lines?ramen::Rain:boxes?ramen::Boxes:ramen::Guides;
 if(graphicsMode>0) {auto offset=vertexStream.upload(data,count*4*sizeof(float));vertexStream.queue(issueLegacy,nullptr,offset,static_cast<GLsizei>(count),lines?1:boxes?2:0,r,g,b);return;}
 glUseProgram(program);glBindVertexArray(lines?rainVao:vao);glBindBuffer(GL_ARRAY_BUFFER,lines?rainVbo:vbo);
 glUniform3f(tint,r,g,b);glBufferSubData(GL_ARRAY_BUFFER,0,count*4*sizeof(float),data);glDrawArrays(lines?GL_LINES:GL_TRIANGLES,0,static_cast<GLsizei>(count));
}
// Fixed oblique camera: world units in a bounded 16 by 12 metre arena.
// Box batching (Pixel lag fix): boxes accumulate by color and flush as one
// upload + one draw, instead of one draw call per box. The batch flushes on
// a color change, when full (240 boxes = the VBO capacity), or on demand
// before a drawModel/drawEggScatter/drawRain call (shared VBO) and at the end
// of the frame.
void flushBoxBatch(const float* vertices,std::size_t vertexCount,float r,float g,float b,void*) {
 submitLegacy(vertices,vertexCount,r,g,b,false,true);
}

ramen::BoxBatch<> boxBatch(flushBoxBatch,nullptr);
#if defined(RAMEN_BUILD_VULKAN_V5)
// Batch C: the shared draw helpers branch to these Vulkan mirrors when
// the Vulkan backend is active, so every scene function reuses the
// exact GLES derivations. Definitions sit in the Vulkan sections
// below; on the GLES path vulkanBackendActive() is false and the
// original bodies run unchanged.
void vkBox(float x,float y,float z,float sx,float sy,float sz,float r,float g,float b);
void vkModel(const ramen::Model& model);
bool vkDrawResidentNpc(const ramen::NpcMeshCacheEntry& entry,float x,float z,float bob);
void vkDrawPlayer(int index,const ramen::Player& player,int ticks,bool showHealth,bool bossDefeated=false,const ramen::WalkCycle* walk=nullptr,int maxHealth=100);
void drawEggPiles(float fill,int count);
void drawLockAndAim(const ramen::Arena& a,float bossX,float bossZ);
void drawChargeStacks(const ramen::Arena& a);
void drawThrownEggs(const ramen::Arena& a);
void drawMarketHall();
template<class Ring> void drawArenaProps(const ramen::Arena& a,Ring&& ring);
#endif
inline bool timingStatsActive() { return profiler.enabled || telemetryRing.isEnabled(); }
template<int N> struct CircleLut { std::array<float,static_cast<std::size_t>(N+1)> c{}, s{}; };
template<int N> const CircleLut<N>& circleLut() {
 static const CircleLut<N> lut=[]{
  CircleLut<N> t;
  for(int i=0;i<=N;++i) {
   const float a=static_cast<float>(i)*6.2831853f/static_cast<float>(N);
   t.c[static_cast<std::size_t>(i)]=std::cos(a);
   t.s[static_cast<std::size_t>(i)]=std::sin(a);
  }
  return t;
 }();
 return lut;
}
void flushBoxes() {
#if defined(RAMEN_BUILD_VULKAN_V5)
 if(vulkanBackendActive()) return; // Vulkan boxes submit immediately; nothing to flush
#endif
 if(graphicsMode>=2) {gpuBoxes.flush();legacyState();} else boxBatch.flush();
}
void box(float x,float y,float z,float sx,float sy,float sz,float r,float g,float b) {
#if defined(RAMEN_BUILD_VULKAN_V5)
 if(vulkanBackendActive()) { vkBox(x,y,z,sx,sy,sz,r,g,b); return; }
#endif
 const bool timed=timingStatsActive();
 const double t=timed?ramen::gfxNow():0.0;
 if(graphicsMode>=2) gpuBoxes.add({x,y,z,sx,sy,sz,r,g,b});
 else boxBatch.addBox(x,y,z,sx,sy,sz,r,g,b,currentCameraFrame,aspect,viewHalfHeight());
 if(timed) ramen::glStats.boxMs+=ramen::gfxNow()-t;
}
// One flat trajectory guide; extra co-op lanes do not add dozens of boxes.
void guide(float x,float z,float tx,float tz,float r,float g,float b) {
#if defined(RAMEN_BUILD_VULKAN_V5)
 if(vulkanBackendActive()) { // Batch D: guide strip as one yaw-rotated flat box (shader R maps local +x to (cos,-sin))
  const float dx=tx-x,dz=tz-z,length=std::hypot(dx,dz); if(length<.001f) return;
  vkRenderer->box({(x+tx)*.5f,.1f,(z+tz)*.5f,length,.02f,.12f,r,g,b},std::atan2(-dz,dx)); return;
 }
#endif
 const float dx=tx-x,dz=tz-z,length=std::hypot(dx,dz); if(length<.001f) return;
 const float sx=-dz/length*.06f,sz=dx/length*.06f;
 const float corners[4][2]={{x+sx,z+sz},{x-sx,z-sz},{tx-sx,tz-sz},{tx+sx,tz+sz}};
 constexpr int indices[]={0,1,2,0,2,3}; std::array<float,24> data{};
 const float halfZ=viewHalfHeight();
 for(int i=0;i<6;i++) {
  const float wx=corners[indices[i]][0],wz=corners[indices[i]][1],wy=.1f;
  data[i*4]=(wx-currentCameraFrame.panX)/(halfZ*aspect);
  data[i*4+1]=(wy*currentCameraFrame.tiltY-(wz-currentCameraFrame.panZ)*currentCameraFrame.tiltZ+currentCameraFrame.offsetY)/halfZ;
  data[i*4+2]=(-(wz-currentCameraFrame.panZ)*currentCameraFrame.tiltY-wy*currentCameraFrame.tiltZ)/20; data[i*4+3]=1.f;
 }
 flushBoxes(); submitLegacy(data.data(),6,r,g,b);
}
// Procedural mesh drawing (M6): a Mesh is projected through the same
// oblique projection and camera frame as box(), in chunks that fit the
// VBO (34,560 floats). The mesh is in world space; the model builders
// bake the entity's position into it with transformMesh.
// The engine worker pool (Living Arena, 4 cores): the GL thread plus 3 workers.
// Created on first use; see gameplay/job_pool.h for the determinism contract.
ramen::JobPool& jobPool() { static ramen::JobPool pool(3); return pool; }
void drawModel(const ramen::Model& model) {
#if defined(RAMEN_BUILD_VULKAN_V5)
 if(vulkanBackendActive()) { vkModel(model); return; }
#endif
 const bool timed=timingStatsActive();
 const double t=timed?ramen::gfxNow():0.0;
 flushBoxes(); gpu.model(model); legacyState();
 if(timed) ramen::glStats.packMs+=ramen::gfxNow()-t;
}
template<class Builder> void drawBuilt(Builder make) {
 const bool timed=timingStatsActive();
 const double t=timed?ramen::gfxNow():0.0;
 decltype(auto) model=make(); // a reference for an existing Model, a value for a built one
 if(timed) ramen::glStats.buildMs+=ramen::gfxNow()-t;
 drawModel(model);
}
// An existing Model is drawn in place, not copied (see gameplay/draw_result.h).
#define drawModel(expression) drawBuilt([&]()->ramen::DrawResult<decltype((expression))>{ return (expression); })
// NPCs and pedestrians at graphicsMode>=2: the figure's mesh lives in a
// GPU cache slot (one per npc_mesh_cache entry, uploaded when the
// entry's sequence changes) and each draw sends only position and bob
// as uniforms. Before this, every figure was posed on the CPU and
// uploaded every frame (974 KB per frame in the Canal district).
// A mesh the shader's tag encoding cannot carry returns false and the
// caller draws it the old way. Below mode 2 nothing changes.
bool drawResidentNpc(const ramen::NpcMeshCacheEntry& entry,float x,float z,float bob) {
#if defined(RAMEN_BUILD_VULKAN_V5)
 if(vulkanBackendActive()) return vkDrawResidentNpc(entry,x,z,bob);
#endif
 static std::array<unsigned long long,ramen::kNpcMeshCacheCapacity> unsafeSequence{};
 const std::size_t slot=ramen::npcMeshCacheSlot(entry);
 const unsigned index=ramen::npcCacheIndex(static_cast<unsigned>(slot));
 if(unsafeSequence.at(slot)==entry.sequence) return false;
 static const ramen::Model none;
 flushBoxes();
 if(gpu.cacheCurrent(index,entry.sequence)) gpu.cached(none,index,entry.sequence,x,z,bob);
 else {
  const double t=ramen::gfxNow(); const auto resident=ramen::npcResidentMesh(entry); ramen::glStats.buildMs+=ramen::gfxNow()-t;
  if(!resident.tagSafe) { unsafeSequence.at(slot)=entry.sequence; legacyState(); return false; }
  gpu.cached(resident.model,index,entry.sequence,x,z,bob);
 }
 legacyState();
 return true;
}
void drawNpc(float x,float z,const ramen::NpcLook& look,int ticks) {
 if(look.goldenAura) {
  // Staggered gold trails rise in two coils, narrowing at each end so
  // the individual loops can repeat without flashing across the model.
  constexpr int cycle=120,sparks=14;
  const int frame=ticks%cycle;
  for(int i=0;i<sparks;i++) {
   const float rise=static_cast<float>((frame+i*cycle/sparks)%cycle)/cycle;
   const float envelope=std::sin(3.14159265f*rise);
   const float angle=6.2831853f*rise+(i%2==0?0.f:3.14159265f);
   const float radius=.54f+.25f*envelope;
   const float width=.027f+.032f*envelope;
   box(x+std::cos(angle)*radius,.12f+2.55f*rise,z+std::sin(angle)*radius,
       width,.025f+.10f*envelope,width,1.f,.58f+.3f*envelope,.12f+.25f*envelope);
  }
 }
 if(graphicsMode>=2 && drawResidentNpc(ramen::npcMeshCacheEntryNpc(look),x,z,ramen::npcIdleBob(ticks)*look.height)) return;
 drawModel(ramen::cachedNpcModel(x,z,look,ticks));
}
void drawPedestrianCrowd(const ramen::PedestrianCrowd& crowd,int ticks) {
 if(graphicsMode<2) { drawModel(ramen::cachedPedestrianCrowdModel(crowd,ticks)); return; }
 for(int i=0;i<crowd.count;i++) {
  const auto& p=crowd.pedestrians[static_cast<std::size_t>(i)];
  const auto& look=crowd.looks[static_cast<std::size_t>(i)];
  if(!drawResidentNpc(ramen::npcMeshCacheEntryPedestrian(look),p.x,p.z,ramen::pedestrianBob(p,ticks))) drawModel(ramen::cachedPedestrianModel(p,look,ticks));
 }
}
void contactShadow(float x,float z,float rx,float rz,float opacity=.22f) {
#if defined(RAMEN_BUILD_VULKAN_V5)
 if(vulkanBackendActive()) { vkRenderer->contactShadow(x,z,rx,rz,opacity); return; }
#endif
 flushBoxes(); gpu.shadow(x,z,rx,rz,opacity); legacyState();
}
void drawEggScatter(float progress) {
#if defined(RAMEN_BUILD_VULKAN_V5)
 if(vulkanBackendActive()) { // Batch D: 240 decorative eggs as box instances at the shared scatterEgg positions
  for(int i=0;i<ramen::kDecorativeEggs;i++) { const auto e=ramen::scatterEgg(i,progress); vkBox(e.x,e.y,e.z,.1f,.14f,.1f,ramen::kEggPickup.r,ramen::kEggPickup.g,ramen::kEggPickup.b); }
  return;
 }
#endif
 flushBoxes(); gpu.scatter(progress); legacyState();
}
// RT-11 (A): GL player cache lives in ramen::PlayerRebuild (gameplay/player_rebuild.h,
// host-tested by player_rebuild_parallel). prefetchResidentPlayers() rebuilds stale
// slots on the JobPool before the player loops; drawPlayer then finds them current.
static ramen::PlayerRebuild playerRebuild;
bool parallelPlayers=ramen::rendererSwitch("parallel_players",true); // debug.ramen.parallel_players=0: serial
void prefetchResidentPlayers(const std::array<ramen::Player,12>& players,int ticks,bool showHealth,bool bossDefeated) {
 if(graphicsMode<2) return;
#if defined(RAMEN_BUILD_VULKAN_V5)
 if(vulkanBackendActive()) return;
#endif
 const auto t=ramen::gfxNow();
 const auto st=playerRebuild.prefetchResident(&jobPool(),parallelPlayers,players,showHealth,bossDefeated,[&](int i,const ramen::Player& p){ return ramen::breathStepFor(p,ticks,ramen::usesAnimeFigure(i),session.reducedMotion); });
 if(st.rebuilt) ramen::glStats.buildMs+=ramen::gfxNow()-t;
}
void drawPlayer(int index,const ramen::Player& player,int ticks,bool showHealth,bool bossDefeated=false,const ramen::WalkCycle* walk=nullptr,int maxHealth=100) {
#if defined(RAMEN_BUILD_VULKAN_V5)
 if(vulkanBackendActive()) { vkDrawPlayer(index,player,ticks,showHealth,bossDefeated,walk,maxHealth); return; }
#endif
 // Idle breathing (Stage E): one derivation, threaded to the cache key
 // and to both builders, so the key and the model can never disagree.
 // The gate reads the REAL player (velocity, combat state, reduced
 // motion); the cached build sees actorBase, so it must not re-derive.
 const int breathStep=walk&&walk->weight>0.f?0:ramen::breathStepFor(player,ticks,ramen::usesAnimeFigure(index),session.reducedMotion);
 const auto pose=walk?ramen::playerWalkPose(index,*walk,session.reducedMotion):ramen::WalkPose{};
 const bool hunger=index>=0&&index<12&&session.hungerMarkVisible(unsigned(index)); // H drawn exactly once, after whichever body path runs
 if(walk&&graphicsMode<2) {drawModel(ramen::posedWalkingPlayer(index,player,pose,ramen::breathLift(breathStep)));if(hunger) drawModel(ramen::buildHungerMark(player.x,player.z));return;}
 if(graphicsMode<2) {drawModel(ramen::buildPlayerModel(index,player,ticks,showHealth,bossDefeated,breathStep,false,maxHealth,session.arena.shopBuffKind));if(hunger) drawModel(ramen::buildHungerMark(player.x,player.z));return;} // low-detail path: the same builder, drawn per frame
 auto& entry=playerRebuild.entries.at(size_t(index));const auto key=ramen::actorKey(player,showHealth,bossDefeated,breathStep,walk!=nullptr);
 // Resident build: breath step 0 and full-width bar fills; the
 // breath lift rides its own uniform (upper-body y only, never
 // the limb swing actor.z drives) and the bar fractions ride the
 // bars uniform, so neither rebuilds the cached model.
 if(!entry.valid||entry.key!=key) {const auto t=ramen::gfxNow();entry.model=walk?ramen::walkingPlayerBase(index,player):ramen::buildPlayerModel(index,ramen::actorBase(player),0,showHealth,bossDefeated,0,true);ramen::glStats.buildMs+=ramen::gfxNow()-t;entry.key=key;entry.valid=true;++entry.revision;}
 const auto bars=walk?std::array<float,3>{pose.leftLift,pose.rightLift,pose.bodyScale}:ramen::actorBarFractions(player,maxHealth,session.arena.shopBuffKind);
 const float swing=walk?pose.swing:session.reducedMotion?0.f:ramen::actorBob(player,ticks);
 flushBoxes();gpu.cached(entry.model,ramen::actorCacheIndex(unsigned(index)),entry.revision,player.x,player.z,swing,player.facingX,player.facingZ,player.health>0,0,bars[0],bars[1],bars[2],ramen::breathLift(breathStep));legacyState();
 if(hunger) drawModel(ramen::buildHungerMark(player.x,player.z));
}
void drawWalker(int index,float x,float z,int ticks,const ramen::WalkCycle& walk) {
 ramen::Player player;
 player.connected=true; player.present=true; player.health=100;
 player.x=x; player.z=z; player.facingX=walk.facingX; player.facingZ=walk.facingZ;
 drawPlayer(index,player,ticks,false,false,&walk);
}
// Renderer R4 (bossresident): the Golden Chicken from a GPU-resident model,
// built once per visual state and posed by the shader (gameplay/boss_resident.h),
// instead of rebuilt and uploaded every frame. The first draw of each visual
// state self-checks the decomposition against this frame's real build; a
// state the check rejects, and anything the resident layout does not cover
// (the self-stun stars, an unknown phase), returns false and the caller draws
// the per-frame model as before. debug.ramen.bossresident=0 turns it off.
bool drawResidentChicken(const ramen::GoldenChicken& boss,int targetHealth,int ticks,float hitFlash,int maxHealth,int renderPhase,bool wingsRaised,float yOffset) {
 if(graphicsMode<2 || !gpu.bossReady || !ramen::bossResidentEligible(boss,renderPhase)) return false;
 struct Entry { int status{}; ramen::Model model; unsigned long long revision{}; }; // status: 0 untried, 1 resident, -1 per-frame
 static std::array<Entry,ramen::kBossResidentKeys> entries;
 static unsigned long long revisions=0;
 const auto key=ramen::bossResidentKey(boss,renderPhase,wingsRaised);
 auto& entry=entries.at(static_cast<std::size_t>(key.index()));
 const auto pose=ramen::bossResidentPose(boss,ticks,hitFlash,yOffset,renderPhase);
 if(entry.status==0) {
  const double t=ramen::gfxNow();
  const auto canonical=ramen::bossCanonicalModel(boss,targetHealth,maxHealth,renderPhase,wingsRaised);
  bool ok=canonical.parts.size()==ramen::bossResidentPartCount(renderPhase,boss.enraged);
  if(ok) { entry.model=ramen::bossTaggedModel(canonical,renderPhase); ok=ramen::bossResidentMatches(ramen::buildTransitionChickenModel(boss,targetHealth,ticks,hitFlash,maxHealth,renderPhase,wingsRaised,yOffset),entry.model,pose); }
  ramen::glStats.buildMs+=ramen::gfxNow()-t;
  entry.status=ok?1:-1; entry.revision=++revisions;
  if(!ok) { entry.model={}; __android_log_print(ANDROID_LOG_WARN,"RamenGfx","boss resident state %d failed its self-check; drawing it per frame",key.index()); }
 }
 if(entry.status<0) return false;
 flushBoxes(); const bool drawn=gpu.residentBoss(entry.model,entry.revision,pose); legacyState();
 return drawn;
}

// Living Arena drawing (gameplay/arena_props.h, arena_props_model.h). Presentation
// only: reads the authoritative Arena, never writes it. Prop models build on the
// JobPool (one slot per prop), then draw here in prop order.
struct PropEffect { float x{},z{}; int kind{}; int age{}; bool active{}; }; // kind 0..4: a prop's impact; 5: the Chicken's thrown prop landing
std::array<PropEffect,12> propEffects{};
float cameraPunch=0.f; // decays every frame; set by prop impacts
void spawnPropEffect(float x,float z,int kind) {
 auto* slot=&propEffects[0];
 for(auto& e:propEffects) { if(!e.active) { slot=&e; break; } if(e.age>slot->age) slot=&e; }
 *slot={x,z,kind,0,true};
 cameraPunch=std::max(cameraPunch,kind==5?.75f:1.f);
}
void applyCameraPunch(ramen::CameraFrame& frame) {
 static unsigned long long punchFrame=0; ++punchFrame;
 if(cameraPunch<.01f) { cameraPunch=0.f; return; }
 frame.offsetY+=cameraPunch*.16f*std::sin(static_cast<float>(punchFrame)*1.9f);
 frame.panX+=cameraPunch*.08f*std::sin(static_cast<float>(punchFrame)*2.7f);
 frame.zoom*=1.f+cameraPunch*.04f;
 cameraPunch*=.8f;
}
template<class Ring> void drawArenaProps(const ramen::Arena& a,Ring&& ring) {
 constexpr int K=ramen::kArenaPropMax;
 static std::array<ramen::PropPose,K> poses; static std::array<ramen::Model,K> models; static std::array<ramen::PropCue,K> cues;
 static std::array<ramen::PropState,K> lastState{}; static std::array<float,K*2> lastXZ{}; static std::array<int,K> lastKind{};
 static bool tracking=false; static decltype(a.ticks) lastTick=0;
 // The wake-up wave: a new fight, a restore, or a phase that reshapes the Market.
 static int lastLayout=-1; static decltype(a.ticks) wakeStart=0;
 if(a.ticks<lastTick || a.ticks-lastTick>120) tracking=false;
 if(!tracking || a.props.layoutPhase!=lastLayout) { wakeStart=a.ticks; lastLayout=a.props.layoutPhase; }
 const auto wakeSpan=static_cast<decltype(a.ticks)>(K*ramen::kPropWakeStagger+ramen::kPropWakeTicks);
 const int wakeAge=a.ticks-wakeStart<wakeSpan?static_cast<int>(a.ticks-wakeStart):-1;
 const bool timed=timingStatsActive();
 const double buildStart=timed?ramen::gfxNow():0.0;
 jobPool().parallelForGuided(K,[&](int k) { const auto s=static_cast<std::size_t>(k); ramen::buildPropSlot(a,k,poses[s],models[s],wakeAge,&cues[s]); },1,2);
 if(timed) ramen::glStats.buildMs+=ramen::gfxNow()-buildStart;
 // Impacts: a prop that just broke out of a move or a flight, or the Chicken's throw landing.
 // The tracker resyncs on a tick rewind or jump (a new fight, a restore) without effects.
 lastTick=a.ticks;
 for(int k=0;k<K;++k) {
  const auto& prop=a.props.props[static_cast<std::size_t>(k)];
  const auto was=lastState[static_cast<std::size_t>(k)];
  if(tracking && prop.state!=was) {
   const bool spent=prop.state==ramen::PropState::Broken && (was==ramen::PropState::InMove || was==ramen::PropState::Rolling || was==ramen::PropState::Flying);
   if(spent) spawnPropEffect(lastXZ[static_cast<std::size_t>(k*2)],lastXZ[static_cast<std::size_t>(k*2+1)],lastKind[static_cast<std::size_t>(k)]);
   if(was==ramen::PropState::BossFlight) spawnPropEffect(prop.x,prop.z,5);
  }
  lastState[static_cast<std::size_t>(k)]=prop.state; lastKind[static_cast<std::size_t>(k)]=static_cast<int>(prop.kind);
  const auto& pose=poses[static_cast<std::size_t>(k)];
  lastXZ[static_cast<std::size_t>(k*2)]=pose.visible?pose.x:prop.x; lastXZ[static_cast<std::size_t>(k*2+1)]=pose.visible?pose.z:prop.z;
 }
 tracking=true;
 for(int k=0;k<K;++k) {
  const auto& pose=poses[static_cast<std::size_t>(k)];
  if(!pose.visible) continue;
  contactShadow(pose.x,pose.z,.55f,.4f,.2f/(1.f+pose.y));
  drawModel(models[static_cast<std::size_t>(k)]);
 }
 const float pulse=.5f+.5f*std::sin(static_cast<float>(a.ticks)*.18f);
 // "This is usable" cues: the wave's gold ring and rising sparks, the gleam's
 // star glint, and the invitation ring that grows as a player comes into reach.
 for(int k=0;k<K;++k) {
  const auto& cue=cues[static_cast<std::size_t>(k)]; const auto& pose=poses[static_cast<std::size_t>(k)];
  if(!pose.visible) continue;
  const auto& prop=a.props.props[static_cast<std::size_t>(k)];
  const float top=ramen::propTopHeight(prop.kind)+pose.y;
  if(cue.wake>=0.f) {
   const float w=cue.wake;
   ring(prop.x,prop.z,.35f+.9f*w,1.f,.82f*(1.f-.4f*w),.22f*(1.f-w));
   for(int j=0;j<4;++j) {
    const float ang=static_cast<float>(j)*1.5708f+static_cast<float>(k);
    const float s=.07f*(1.f-w);
    box(pose.x+std::cos(ang)*.35f,top*.4f+w*1.6f,pose.z+std::sin(ang)*.35f,s,s,s,1.f,.88f,.35f);
   }
  }
  if(cue.gleam>0.f) { // a four-point star catching the light at the prop's top
   const float g=cue.gleam, y=top+.12f;
   box(pose.x,y,pose.z,.16f*g,.02f,.02f,1.f,.95f,.65f); box(pose.x,y,pose.z,.02f,.16f*g,.02f,1.f,.95f,.65f);
  }
  if(cue.invite>0.f && cue.invite<1.f) {
   const float v=cue.invite;
   ring(prop.x,prop.z,.3f+.45f*v,.25f+.75f*v,.2f+.62f*v,.05f+.15f*v);
  }
 }
 // The prompt: the prop a player can use right now lights up gold, with a marker over it.
 for(int i=0;i<12;++i) {
  const auto& p=a.players[static_cast<std::size_t>(i)];
  if(!p.present || !p.connected || p.health<=0 || a.props.moveProp[static_cast<std::size_t>(i)]>=0) continue;
  int best=-1; float bestD=0;
  for(int k=0;k<K;++k) {
   const auto& prop=a.props.props[static_cast<std::size_t>(k)];
   if(prop.state!=ramen::PropState::Idle && prop.state!=ramen::PropState::BossReach) continue;
   const float reach=ramen::kPropMoves[static_cast<std::size_t>(prop.kind)].reach;
   const float d=ramen::propDistance2(p.x,p.z,prop.x,prop.z);
   if(d<=reach*reach && (best<0 || d<bestD)) { best=k; bestD=d; }
  }
  if(best<0) continue;
  const auto& prop=a.props.props[static_cast<std::size_t>(best)];
  ring(prop.x,prop.z,.75f+.12f*pulse,1.f,.82f,.2f);
  ring(prop.x,prop.z,.55f,1.f,.95f,.6f);
  const float bob=2.25f+.12f*std::sin(static_cast<float>(a.ticks)*.15f);
  box(prop.x,bob,prop.z,.13f,.13f,.13f,1.f,.85f,.25f); box(prop.x,bob-.22f,prop.z,.05f,.08f,.05f,1.f,.85f,.25f);
 }
 // The Chicken's throw: the marked landing zone from the first tick of the reach; the inner ring closes as it comes.
 for(int k=0;k<K;++k) {
  const auto& prop=a.props.props[static_cast<std::size_t>(k)];
  if(prop.state!=ramen::PropState::BossReach && prop.state!=ramen::PropState::BossFlight) continue;
  const float total=static_cast<float>(ramen::kBossReachTicks+ramen::kBossFlightTicks);
  const float done=(prop.state==ramen::PropState::BossReach?static_cast<float>(prop.timer):static_cast<float>(ramen::kBossReachTicks+prop.timer))/total;
  ring(prop.tx,prop.tz,ramen::kBossLandingRadius,1.f,.18f,.12f);
  ring(prop.tx,prop.tz,std::max(.12f,ramen::kBossLandingRadius*(1.f-done)),1.f,.55f,.2f);
  box(prop.tx,.08f,prop.tz,.9f,.03f,.06f,1.f,.25f,.15f); box(prop.tx,.08f,prop.tz,.06f,.03f,.9f,1.f,.25f,.15f);
  if(prop.state==ramen::PropState::BossReach) ring(prop.x,prop.z,.85f,1.f,.25f*pulse,.1f); // what it is reaching for: grab it first to deny the throw
 }
 // Impact effects: expanding rings and flying chunks, colored per prop.
 static constexpr float effectColor[6][3]={{.85f,.6f,.22f},{.95f,.92f,.88f},{.4f,.24f,.12f},{1.f,.45f,.1f},{.45f,.4f,.36f},{1.f,.2f,.1f}};
 for(auto& e:propEffects) {
  if(!e.active) continue;
  const auto& c=effectColor[std::clamp(e.kind,0,5)];
  const float age=static_cast<float>(e.age);
  ring(e.x,e.z,.4f+age*.2f,c[0],c[1],c[2]);
  if(e.age<10) ring(e.x,e.z,.25f+age*.32f,1.f,1.f,.95f); // the first flash
  for(int j=0;j<8;++j) {
   const float ang=static_cast<float>(j)*.785398f+static_cast<float>(e.kind);
   const float dist=age*(.1f+.03f*static_cast<float>(j%3)), y=.3f+age*.16f-.011f*age*age;
   if(y<0.f) continue;
   const float s=.09f*(1.f-age/28.f);
   box(e.x+std::cos(ang)*dist,y,e.z+std::sin(ang)*dist,s,s,s,c[0],c[1],c[2]);
  }
  if(++e.age>=28) e.active=false;
 }
}
#if defined(RAMEN_BUILD_VULKAN_V5)
// Vulkan wiring Batch B: resident actors + boss residency + contact
// shadows on the Vulkan backend. Mirrors the GLES resident logic above
// (same cache keys, revisions, and boss self-check) with separate Vulkan
// cache state, so a mid-session Vulkan->GLES fallback never sees stale
// GLES revisions. GLES helpers above are untouched.
void vkBox(float x,float y,float z,float sx,float sy,float sz,float r,float g,float b) {
 vkRenderer->box({x,y,z,sx,sy,sz,r,g,b});
}
// Static-world model draw: zero the actor pose first (the vertex shader
// offsets every non-boss tag by actorPose.xy), matching the GLES
// drawModel world-space contract.
void vkModel(const ramen::Model& model) {
 vkRenderer->setActorPose(0.f,0.f,0.f,0.f,0.f,0.f);
 vkRenderer->model(model,ramen::v5::TagSource::StaticWorld);
}
// Batch C: NPC resident draw, mirroring drawResidentNpc with separate
// Vulkan unsafe-sequence state. Same slot index space, same sequence
// revision, same tagSafe fail-closed fallback to the per-frame model.
bool vkDrawResidentNpc(const ramen::NpcMeshCacheEntry& entry,float x,float z,float bob) {
 static std::array<unsigned long long,ramen::kNpcMeshCacheCapacity> unsafeSequence{};
 const std::size_t slot=ramen::npcMeshCacheSlot(entry);
 const unsigned index=ramen::npcCacheIndex(static_cast<unsigned>(slot));
 if(unsafeSequence.at(slot)==entry.sequence) return false;
 if(!vkRenderer->residentCurrent(index,entry.sequence)) {
  const auto resident=ramen::npcResidentMesh(entry);
  if(!resident.tagSafe) { unsafeSequence.at(slot)=entry.sequence; return false; }
  if(!vkRenderer->residentModel(index,entry.sequence,resident.model)) return false;
 }
 vkRenderer->setActorPose(x,z,bob,0.f,0.f,0.f);
 vkRenderer->drawResident(index);
 return true;
}
void vkDrawPlayer(int index,const ramen::Player& player,int ticks,bool showHealth,bool bossDefeated,const ramen::WalkCycle* walk,int maxHealth) {
 const bool hunger=index>=0&&index<12&&session.hungerMarkVisible(unsigned(index));
 const int breathStep=walk&&walk->weight>0.f?0:ramen::breathStepFor(player,ticks,ramen::usesAnimeFigure(index),session.reducedMotion);
 const auto pose=walk?ramen::playerWalkPose(index,*walk,session.reducedMotion):ramen::WalkPose{};
 if(graphicsMode<2) {
  vkModel(walk?ramen::posedWalkingPlayer(index,player,pose,ramen::breathLift(breathStep)):ramen::buildPlayerModel(index,player,session.reducedMotion?0:ticks,showHealth,bossDefeated,breathStep,false,maxHealth,session.arena.shopBuffKind));
  if(hunger) vkModel(ramen::buildHungerMark(player.x,player.z));
  return;
 }
 const auto bars=walk?std::array<float,3>{pose.leftLift,pose.rightLift,pose.bodyScale}:ramen::actorBarFractions(player,maxHealth,session.arena.shopBuffKind);
 vkRenderer->setActorPose(player.x,player.z,walk?pose.swing:session.reducedMotion?0.f:ramen::actorBob(player,ticks),ramen::breathLift(breathStep),player.facingX,player.facingZ,bars[0],bars[1],bars[2]);
 struct Cached {bool valid{};ramen::ActorKey key{};ramen::Model model;unsigned long long revision{};};
 static std::array<Cached,ramen::kRenderCacheActorSlots> cached;
 auto& entry=cached.at(size_t(index));const auto key=ramen::actorKey(player,showHealth,bossDefeated,breathStep,walk!=nullptr);
 if(!entry.valid||entry.key!=key) {entry.model=walk?ramen::walkingPlayerBase(index,player):ramen::buildPlayerModel(index,ramen::actorBase(player),0,showHealth,bossDefeated,0,true);entry.key=key;entry.valid=true;++entry.revision;}
 const unsigned slot=ramen::actorCacheIndex(unsigned(index));
 if(vkRenderer->residentModel(slot,entry.revision,entry.model,ramen::v5::TagSource::ResidentPlayer,player.health>0,ramen::usesAnimeFigure(index))) vkRenderer->drawResident(slot);
 else vkRenderer->model(entry.model,ramen::v5::TagSource::ResidentPlayer,player.health>0,ramen::usesAnimeFigure(index));
 if(hunger) vkModel(ramen::buildHungerMark(player.x,player.z));
}
bool vkDrawResidentChicken(const ramen::GoldenChicken& boss,int targetHealth,int ticks,float hitFlash,int maxHealth,int renderPhase,bool wingsRaised,float yOffset) {
 if(graphicsMode<2 || !ramen::bossResidentEligible(boss,renderPhase)) return false;
 struct Entry { int status{}; ramen::Model model; unsigned long long revision{}; };
 static std::array<Entry,ramen::kBossResidentKeys> entries;
 static unsigned long long revisions=0;
 const auto key=ramen::bossResidentKey(boss,renderPhase,wingsRaised);
 auto& entry=entries.at(static_cast<std::size_t>(key.index()));
 const auto pose=ramen::bossResidentPose(boss,ticks,hitFlash,yOffset,renderPhase);
 if(entry.status==0) {
  const auto canonical=ramen::bossCanonicalModel(boss,targetHealth,maxHealth,renderPhase,wingsRaised);
  bool ok=canonical.parts.size()==ramen::bossResidentPartCount(renderPhase,boss.enraged);
  if(ok) { entry.model=ramen::bossTaggedModel(canonical,renderPhase); ok=ramen::bossResidentMatches(ramen::buildTransitionChickenModel(boss,targetHealth,ticks,hitFlash,maxHealth,renderPhase,wingsRaised,yOffset),entry.model,pose); }
  entry.status=ok?1:-1; entry.revision=++revisions;
  if(!ok) entry.model={};
 }
 if(entry.status<0) return false;
 const unsigned slot=4096u+static_cast<unsigned>(key.index());
 if(!vkRenderer->residentModel(slot,entry.revision,entry.model,ramen::v5::TagSource::ResidentBoss,true,false,renderPhase)) return false;
 vkRenderer->setBossPose(pose);
 vkRenderer->drawResident(slot);
 return true;
}
float vkBossHitFlash(const ramen::Arena& arena,bool cutsceneActive) {
 static int prevDrawnHealth=-1; static decltype(arena.ticks) prevDrawnTick=0, hitTick=0; static bool haveHit=false;
 const auto nowTick=arena.ticks;
 if(prevDrawnHealth<0 || nowTick<prevDrawnTick || nowTick-prevDrawnTick>120 || arena.targetHealth>prevDrawnHealth) { prevDrawnHealth=arena.targetHealth; haveHit=false; hitTick=nowTick; }
 else if(arena.targetHealth<prevDrawnHealth) { hitTick=nowTick; haveHit=true; prevDrawnHealth=arena.targetHealth; }
 prevDrawnTick=nowTick;
 float hitFlash=0.f;
 if(haveHit && nowTick>=hitTick && nowTick-hitTick<10) hitFlash=1.f-static_cast<float>(nowTick-hitTick)/10.f;
 if(cutsceneActive) hitFlash=0.f;
 return hitFlash;
}
// Batch B Vulkan fight scene, completed in Batch C: R1 Market hall,
// egg piles, lock/aim + charge-stack box cues, thrown eggs, pads,
// contact shadows, resident players, resident boss. Egg scatter and
// arena props stay Batch D; the GLES scene chain below is untouched.
void vkDrawFightScene() {
 const ramen::ShadowFit fit=ramen::shadowFit(currentCameraFrame,aspect,viewHalfHeight(),ramen::kShadowMapSize);
 vkRenderer->setShadow(fit.matrix,fit.valid && graphicsMode>0);
 drawMarketHall(); // R1 residency under Vulkan (Batch C)
 drawEggPiles(1,ramen::Arena::kSupplyCount);
 constexpr float colors[12][3]={{.2f,.68f,.95f},{1,.52f,.18f},{.7f,.4f,.9f},{.3f,.82f,.5f},{.92f,.92f,.88f},{.05f,.55f,.55f},{.9f,.15f,.2f},{.12f,.42f,.28f},{.62f,.86f,1.f},{.9f,.3f,.6f},{.55f,.38f,.2f},{.6f,.9f,.25f}};
 for(int i=0;i<12;++i) {
  const auto& p=arena.players[i]; const auto& c=colors[i];
  // Opening fight only (Boss photo 2026-12-10): the solid pad
  // rectangles read as blue walk-through blocks, so each pad draws
  // as an outline + centre marker in the player colour.
  for (const auto& p : ramen::padOutlineParts(ramen::Arena::pad(i), ramen::Arena::padZ(i), c[0]*.6f, c[1]*.6f, c[2]*.6f))
   vkRenderer->box({p.x, p.y, p.z, p.hx, p.hy, p.hz, p.r, p.g, p.b});
  if(!p.present) continue;
  vkRenderer->contactShadow(p.x,p.z,.48f,.32f);
  vkDrawPlayer(i,p,arena.ticks,true,arena.boss.state==ramen::BossState::Defeated,nullptr,arena.build[i].maxHealth);
 }
 drawLockAndAim(arena,arena.boss.x,arena.boss.z); // box cues; box() branches to Vulkan
 drawChargeStacks(arena);
 drawThrownEggs(arena);
 // Batch D: Living Arena props. drawArenaProps draws through the
 // branched helpers (contactShadow/drawModel/box); the ring cue uses
 // flat boxes like the Vulkan lock rings above.
 auto ring=[](float x,float z,float radius,float r,float g,float b) {
  for(int k=0;k<24;k++) { const float angle=float(k)*6.2831853f/24; vkBox(x+std::cos(angle)*radius,.03f,z+std::sin(angle)*radius,.05f,.01f,.05f,r,g,b); }
 };
 if(arena.combat) drawArenaProps(arena,ring);
 const auto& boss=arena.boss;
 const bool cutsceneActive=session.transitionCutscene.active();
 const float cutsceneYOffset=cutsceneActive?session.transitionCutscene.renderYOffset():0.f;
 const float renderHeight=std::max(0.f,boss.height+cutsceneYOffset);
 if(arena.targetHealth>0 || cutsceneActive) {
  vkRenderer->contactShadow(boss.x,boss.z,1.1f,.7f,.28f/(1.f+renderHeight));
  const float hitFlash=vkBossHitFlash(arena,cutsceneActive);
  const int renderPhase=session.transitionCutscene.renderPhase(boss.phase);
  const bool wingsRaised=session.transitionCutscene.wingsRaised();
  if(!vkDrawResidentChicken(boss,arena.targetHealth,arena.ticks,hitFlash,arena.phaseMaxHealth,renderPhase,wingsRaised,cutsceneYOffset)) {
   vkRenderer->setActorPose(0.f,0.f,0.f,0.f,0.f,0.f);
   vkRenderer->model(ramen::buildTransitionChickenModel(boss,arena.targetHealth,arena.ticks,hitFlash,arena.phaseMaxHealth,renderPhase,wingsRaised,cutsceneYOffset),ramen::v5::TagSource::StaticWorld);
  }
 } else if(boss.ordinary) {
  const auto farewell=ramen::chickenFarewell(arena.ticks>=arena.defeatTick?arena.ticks-arena.defeatTick:0);
  if(!farewell.gone) {
   vkRenderer->setActorPose(0.f,0.f,0.f,0.f,0.f,0.f);
   vkRenderer->model(ramen::buildFarewellChickenModel(boss,farewell.white,farewell.rise,farewell.offset,static_cast<int>(arena.ticks)),ramen::v5::TagSource::StaticWorld);
  }
 } else vkRenderer->box({boss.x,.3f,boss.z,.8f,.3f,.65f,.85f,.56f,.12f});
}
#endif
// DualSense build 1: each locked player's ring under the boss (concentric,
// in the player's identity colour) and each aiming player's dotted line
// along their aim to aimLineEnd. Flat boxes only; drawn in every boss fight.
void drawLockAndAim(const ramen::Arena& a,float bossX,float bossZ) {
 int ordinal=0;
 for(int i=0;i<12;++i) {
  const auto& p=a.players[static_cast<std::size_t>(i)];
  if(!p.present || p.health<=0) continue;
  float r,g,b; ramen::playerColor(i,r,g,b);
  if(p.lockedOn) {
   const float radius=ramen::lockRingRadius(ordinal++);
   const auto& lut=circleLut<24>();
   for(int k=0;k<24;k++) { const std::size_t idx=static_cast<std::size_t>(k); box(bossX+lut.c[idx]*radius,.03f,bossZ+lut.s[idx]*radius,.05f,.01f,.05f,r,g,b); }
  }
  if(p.aiming) {
   const auto end=ramen::aimLineEnd(a,i);
   const float dx=end.first-p.x,dz=end.second-p.z,len=std::sqrt(dx*dx+dz*dz);
   if(len>1e-6f) {
    for(float t=ramen::kAimLineDotSpacing;t<=len;t+=ramen::kAimLineDotSpacing) box(p.x+dx/len*t,.03f,p.z+dz/len*t,ramen::kAimLineDot,.01f,ramen::kAimLineDot,r,g,b);
    box(end.first,.03f+ramen::kAimLineEndTickHeight/2,end.second,ramen::kAimLineDot,ramen::kAimLineEndTickHeight/2,ramen::kAimLineDot,r,g,b);
   }
  }
 }
}
// Charge-stack cue (Batch G): grouped chargers get two flat rings under
// each member (outer + inner, the stateRings executing shape) plus
// dotted connectors between members (the aim-line dot language).
// Group size is encoded by COUNT: 2 members = 1 connector, 3 = 3.
// Shape/count only, never hue alone: white, matching the charge box.
// Reads the same chargeStackGroups derivation as the bonus, so the cue
// and the bonus can never disagree. No cue timer: LOCKED immediately on
// qualification (a sanctioned option in the design), so the cue appears
// the tick the group qualifies and disappears the tick it dissolves.
// Static geometry only: identical under reduced motion. No-op when the
// flag is false (the derivation returns empty groups).
// Geometry lives in arena.h (kChargeStackCue*): the 2026-11-28 device
// session found the original 0.55/0.35 rings occluded by the grouped
// bodies and spawn-pad crates, so the outer ring clears the body
// footprint and four tick posts lift the cue above floor clutter.
void drawChargeStacks(const ramen::Arena& a) {
 const auto groups=ramen::chargeStackGroups(a);
 for(int i=0;i<12;++i) {
  if(groups.groupSize[static_cast<std::size_t>(i)]<2) continue;
  const auto& p=a.players[static_cast<std::size_t>(i)];
  const auto& lut=circleLut<24>();
  for(float radius : {ramen::kChargeStackCueOuterRadius,ramen::kChargeStackCueInnerRadius}) for(int k=0;k<24;k++) { const std::size_t idx=static_cast<std::size_t>(k); box(p.x+lut.c[idx]*radius,.03f,p.z+lut.s[idx]*radius,ramen::kChargeStackCueSegment,.01f,ramen::kChargeStackCueSegment,1.f,1.f,1.f); }
  static constexpr float kCard[4][2]={{1.f,0.f},{0.f,1.f},{-1.f,0.f},{0.f,-1.f}};
  for(int k=0;k<4;k++) { box(p.x+kCard[k][0]*ramen::kChargeStackCueOuterRadius,.03f+ramen::kChargeStackCueTickHeight/2,p.z+kCard[k][1]*ramen::kChargeStackCueOuterRadius,ramen::kChargeStackCueSegment,ramen::kChargeStackCueTickHeight/2,ramen::kChargeStackCueSegment,1.f,1.f,1.f); }
 }
 for(int i=0;i<12;++i) for(int j=i+1;j<12;++j) {
  if(groups.group[static_cast<std::size_t>(i)]==0 || groups.group[static_cast<std::size_t>(i)]!=groups.group[static_cast<std::size_t>(j)]) continue;
  const auto& pi=a.players[static_cast<std::size_t>(i)]; const auto& pj=a.players[static_cast<std::size_t>(j)];
  const float dx=pj.x-pi.x,dz=pj.z-pi.z,len=std::sqrt(dx*dx+dz*dz);
  if(len<1e-6f) continue;
  for(float t=ramen::kChargeStackCueDotSpacing;t<len;t+=ramen::kChargeStackCueDotSpacing) box(pi.x+dx/len*t,.03f,pi.z+dz/len*t,ramen::kChargeStackCueDot,.01f,ramen::kChargeStackCueDot,1.f,1.f,1.f);
 }
}
// Keys include exactly the inputs used by these visual builders; never save state.
// One place picks the builder for an area, so the cached path and the
// graphicsMode<2 fallback can never disagree about which model an area
// draws. Market returns an empty model: the hall owns the Market, and
// drawAreaScene() returns early there before this is ever called.
ramen::Model buildAreaSceneModel(ramen::AreaId area,float wet,bool highDetail) {
 switch(area) {
  case ramen::AreaId::Canal: return ramen::buildCanalSceneModel();
  case ramen::AreaId::KelleySquare: return ramen::buildKelleySceneModel();
  case ramen::AreaId::WorcesterCommon: return ramen::buildCommonSceneModel();
  case ramen::AreaId::PortlandStreet: return ramen::buildPortlandSceneModel();
  case ramen::AreaId::SouthbridgeStreet: return ramen::buildSouthbridgeScene();
  case ramen::AreaId::NorwichStreet: return ramen::buildNorwichSceneModel(true);
  case ramen::AreaId::QuinsigamondLake: return ramen::buildLakeSceneModel(wet);
  case ramen::AreaId::TechnocopiaLobby: return ramen::buildTechnocopiaLobbyModel();
  case ramen::AreaId::TechnocopiaResearch: return ramen::buildTechnocopiaFloor6Model(highDetail);
  // Wave 2 districts have their own scenes (wave2_scenes.h); their
  // ponds, footbridge, counter, and kiosk stay districtLook marks.
  case ramen::AreaId::ShrewsburyStreet: return ramen::buildShrewsburySceneModel();
  case ramen::AreaId::ElmPark: return ramen::buildElmParkSceneModel();
  case ramen::AreaId::Market: return ramen::Model{};
  case ramen::AreaId::Count: return ramen::Model{};
 }
 return ramen::Model{};
}
// Slot 0 belongs to the Market counter (drawCachedCounter) alone:
// the per-area scene moved to the district slots (transition
// residency below). The counter keeps its monotonic revision
// source so its rebuilds always re-upload.
unsigned long long nextSlot0Revision() {
 static unsigned long long revision=0;
 return ++revision;
}
// Rebuild key for a district scene: the area, and the lake wetness
// (the lake water colour keys on wet). Nothing else varies: the
// Common disc is drawn separately per frame, the film stand is
// always on, Technocopia detail is fixed true on the cached path.
struct AreaSceneKey {
 ramen::AreaId area=ramen::AreaId::Count;
 int wetMilli=0;
 bool operator==(const AreaSceneKey& o) const { return area==o.area && wetMilli==o.wetMilli; }
};
AreaSceneKey areaSceneKeyFor(ramen::AreaId area,float wet) {
 AreaSceneKey key;
 key.area=area;
 key.wetMilli=area==ramen::AreaId::QuinsigamondLake?ramen::quantizedWetnessKey(static_cast<int>(wet*1000.f))*ramen::kWetnessQuantumMilli:0;
 return key;
}
// Cutaway (world navigation design 2026-11-16, section 1): the present
// walkers' positions this frame, in the current area's local coordinates
// (the same space the scene builders use).
struct CutawayPlayers { std::array<float,12> x{},z{}; std::array<bool,12> present{}; };
CutawayPlayers cutawayPlayers(unsigned presence) {
 CutawayPlayers p;
 for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) { p.x[i]=session.world.walkers[i].x; p.z[i]=session.world.walkers[i].z; p.present[i]=true; }
 return p;
}
// Transition residency (fix batch 0606, loading): one district
// entry per area holds the CPU models for both GPU roles. The
// neighbor role is the low-detail scene merged with the vista; the
// current role is the composed cutaway model merged with the
// vista. The district GPU slot holds one role at a time under a
// single per-entry revision counter, so revision equality always
// means the same model. The prefetch driver (below the hall code)
// chunk-uploads the destination's current role during the gate
// approach, so the crossing frame itself uploads nothing; after a
// crossing the old area draws its resident current-role model at
// the neighbor offset while its neighbor role prefetches. The
// tag-0 guard stays fail-closed: a model that does not pack with
// shade > -1 falls back to per-frame drawModel for that role.
bool districtModelTagSafe(const ramen::Model& m) {
 for(const auto& part:m.parts) for(const auto& v:part.mesh.vertices) if(!(v.shade>-1.f)) return false;
 return true;
}
struct DistrictEntry {
 AreaSceneKey key; bool keyValid{};
 ramen::Model vista; bool vistaValid{};
 ramen::CutawaySplit split; ramen::CutawayState cutState; bool splitValid{};
 ramen::Model neighborModel; unsigned long long neighborRevision{}; bool neighborValid{}; bool neighborTagSafe{true};
 ramen::Model currentModel; unsigned long long currentRevision{}; std::uint64_t currentStubMask{}; bool currentValid{}; bool currentTagSafe{true};
 unsigned long long revision{};
 int gpuRole{}; // 0 none, 1 neighbor, 2 current
};
std::array<DistrictEntry,static_cast<std::size_t>(ramen::AreaId::Count)>& districtEntries() {
 static std::array<DistrictEntry,static_cast<std::size_t>(ramen::AreaId::Count)> entries;
 return entries;
}
DistrictEntry& districtEntry(ramen::AreaId area) { return districtEntries().at(static_cast<std::size_t>(area)); }
void ensureDistrictKey(DistrictEntry& entry,ramen::AreaId area,float wet) {
 const auto key=areaSceneKeyFor(area,wet);
 if(!entry.keyValid || !(key==entry.key)) { entry.key=key;entry.keyValid=true;entry.neighborValid=false;entry.currentValid=false;entry.splitValid=false; }
 if(!entry.vistaValid) { entry.vista=ramen::buildAreaVistaModel(area);entry.vistaValid=true; }
}
void ensureDistrictSplit(DistrictEntry& entry,ramen::AreaId area,float wet) {
 ensureDistrictKey(entry,area,wet);
 if(!entry.splitValid) {const auto t=ramen::gfxNow();entry.split=ramen::splitForCutaway(buildAreaSceneModel(area,wet,true));entry.cutState.reset(entry.split.groups.size());ramen::glStats.buildMs+=ramen::gfxNow()-t;entry.splitValid=true;entry.currentValid=false;}
}
void ensureNeighborModel(DistrictEntry& entry,ramen::AreaId area,float wet) {
 ensureDistrictKey(entry,area,wet);
 if(!entry.neighborValid) {const auto t=ramen::gfxNow();entry.neighborModel=ramen::mergeModels(buildAreaSceneModel(area,wet,false),entry.vista);ramen::glStats.buildMs+=ramen::gfxNow()-t;entry.neighborTagSafe=districtModelTagSafe(entry.neighborModel);entry.neighborRevision=++entry.revision;entry.neighborValid=true;}
}
void composeCurrentModel(DistrictEntry& entry,const std::vector<bool>& stubbed) {
 const auto t=ramen::gfxNow();entry.currentModel=ramen::mergeModels(ramen::composeCutaway(entry.split,stubbed),entry.vista);ramen::glStats.buildMs+=ramen::gfxNow()-t;
 entry.currentTagSafe=districtModelTagSafe(entry.currentModel);entry.currentStubMask=ramen::stubMask(stubbed);entry.currentRevision=++entry.revision;entry.currentValid=true;
}
// Draw the current area from its district slot. Returns true when
// the resident path handled the scene and its vista.
#if defined(RAMEN_BUILD_VULKAN_V5)
bool vkDrawCurrentDistrict(ramen::AreaId area,float wet,unsigned presence);
void vkDrawNeighborDistrict(ramen::AreaId area,float ox,float oz,float wet);
void vkDrawCachedCounter(const ramen::Restaurant& r,unsigned presence);
void vkDrawCachedMarketHall(float wet,const std::array<float,ramen::kMarketHallTiles.size()>& tileWet);
#endif
bool drawCurrentDistrict(ramen::AreaId area,float wet,unsigned presence) {
#if defined(RAMEN_BUILD_VULKAN_V5)
 if(vulkanBackendActive()) return vkDrawCurrentDistrict(area,wet,presence);
#endif
 auto& entry=districtEntry(area);
 ensureDistrictSplit(entry,area,wet);
 // Interiors keep their look (areaUsesCutaway): no presence, so nothing ever stubs there.
 const auto players=cutawayPlayers(ramen::areaUsesCutaway(area)?presence:0u);
 const bool changed=entry.cutState.step(entry.split.groups,players.x.data(),players.z.data(),players.present.data(),12);
 // Recompose (concatenate prebuilt full/stub parts) only when the stub set changes: never per frame.
 if(!entry.currentValid || changed || ramen::stubMask(entry.cutState.stubbed)!=entry.currentStubMask) composeCurrentModel(entry,entry.cutState.stubbed);
 if(!entry.currentTagSafe) {
  drawModel(ramen::composeCutaway(entry.split,entry.cutState.stubbed));
  if(!entry.vista.parts.empty()) drawModel(entry.vista);
  return true;
 }
 flushBoxes();gpu.cached(entry.currentModel,ramen::districtCacheIndex(static_cast<unsigned>(area)),entry.currentRevision,0.f,0.f);entry.gpuRole=2;legacyState();
 return true;
}
void drawNeighborDistrict(ramen::AreaId area,float ox,float oz,float wet) {
#if defined(RAMEN_BUILD_VULKAN_V5)
 if(vulkanBackendActive()) { vkDrawNeighborDistrict(area,ox,oz,wet); return; }
#endif
 auto& entry=districtEntry(area);
 ensureNeighborModel(entry,area,wet);
 const unsigned slot=ramen::districtCacheIndex(static_cast<unsigned>(area));
 if(!entry.neighborTagSafe) {
  drawModel(ramen::transformModel(buildAreaSceneModel(area,wet,false),ox,0.f,oz,0.f));
  if(!entry.vista.parts.empty()) drawModel(ramen::transformModel(entry.vista,ox,0.f,oz,0.f));
  return;
 }
 // Interim after a crossing: the slot still holds the current-role
 // model. Draw it resident at the neighbor offset while the
 // prefetch driver chunk-uploads the neighbor role.
 if(entry.gpuRole==2 && entry.currentValid && gpu.cacheCurrent(slot,entry.currentRevision)) {
  flushBoxes();gpu.cached(entry.currentModel,slot,entry.currentRevision,ox,oz);legacyState();
  return;
 }
 flushBoxes();gpu.cached(entry.neighborModel,slot,entry.neighborRevision,ox,oz);entry.gpuRole=1;legacyState();
}
// The single area-scene entry point. The cached path runs only at
// graphicsMode>=2; below mode 2 the same builder draws per frame with
// drawModel. Technocopia floor 6 uses the low-detail variant on the
// fallback path (852 tris vs 1472); the cached path uses high detail.
// Both paths apply the cutaway, so they never disagree.
bool drawAreaScene(unsigned presence) {
 const auto& world=session.world;
 if(world.area==ramen::AreaId::Market) return false;
 const float wet=static_cast<float>(session.localWeather().wetness)/1000.f;
 if(graphicsMode>=2) return drawCurrentDistrict(world.area,wet,presence);
 static AreaSceneKey oldKey; static bool valid=false;
 static ramen::CutawaySplit split; static ramen::CutawayState state;
 const AreaSceneKey key=areaSceneKeyFor(world.area,wet);
 if(!valid || !(key==oldKey)) { split=ramen::splitForCutaway(buildAreaSceneModel(world.area,wet,false)); state.reset(split.groups.size()); oldKey=key; valid=true; }
 const auto players=cutawayPlayers(ramen::areaUsesCutaway(world.area)?presence:0u);
 state.step(split.groups,players.x.data(),players.z.data(),players.present.data(),12);
 drawModel(ramen::composeCutaway(split,state.stubbed));
 return false;
}
// Adjacent-area scene (Stream 2): the same builder as the current
// area's fallback path, translated to the neighbour's world offset.
// At graphicsMode>=2 the district entry holds it (see the residency
// block above) and the vista rides in the same entry; below mode 2
// the scene draws per frame here and the vista draws per frame in
// drawDistrict, exactly as before. Market returns an empty model,
// same as drawAreaScene.
void drawAreaSceneAt(ramen::AreaId area,float ox,float oz,float wet) {
 if(area==ramen::AreaId::Market||area==ramen::AreaId::Count) return;
 if(graphicsMode>=2) {drawNeighborDistrict(area,ox,oz,wet);return;}
 drawModel(ramen::transformModel(buildAreaSceneModel(area,wet,false),ox,0.f,oz,0.f));
}
void drawCachedCounter(const ramen::Restaurant& r,unsigned presence) {
#if defined(RAMEN_BUILD_VULKAN_V5)
 if(vulkanBackendActive()) { vkDrawCachedCounter(r,presence); return; }
#endif
 static std::array<int,1+12*(1+ramen::kFoodCount)> old{};
 static ramen::Model model;static bool valid=false;static unsigned long long revision=0;
 std::array<int,1+12*(1+ramen::kFoodCount)> key{};key[0]=int(presence);size_t at=1;
 for(const auto& diner:r.diners) {key[at++]=diner.fullness;for(int item:diner.tray) key[at++]=item;}
 if(!valid||key!=old) {const auto t=ramen::gfxNow();model=ramen::mergeModels(ramen::mergeModels(ramen::buildCounterModel(r,presence),ramen::buildMarketCounterPropsModel()),ramen::buildMarketInteriorModel());ramen::glStats.buildMs+=ramen::gfxNow()-t;old=key;valid=true;revision=nextSlot0Revision();}
 flushBoxes();gpu.cached(model,0,revision);legacyState();
}
// Market static dressing: the w07 scene plus the w24 polish, merged once.
// R1 residency: Layer A is the weather-independent hall shell/dressing
// (buildMarketHallStaticModel, including marketDress) plus this scene and
// polish. It is drawn through gpu.hall(), whose hallCount is reset by
// GpuScene::initialize(), so Layer A uploads once per GL context and is not
// rebuilt or re-uploaded when weather changes. Layer B is only the weather
// surfaces and uses static slot 1; it is rebuilt only when the quantized
// wetness key changes. The weather layer is queued before Layer A to
// preserve the pre-R1 overlap order of floor tiles/puddles ahead of the
// scene/polish flat dressing; depth resolves the shell either way.
const ramen::Model& mergedMarketStatic() { static const ramen::Model merged=ramen::mergeModels(ramen::buildMarketSceneModel(),ramen::buildMarketPolishModel()); return merged; }
const ramen::Model& marketHallLayerA() {
 static const ramen::Model layerA=ramen::mergeModels(
  ramen::mergeModels(ramen::buildMarketHallStaticModel(),mergedMarketStatic()),ramen::buildMarketDisplayModel());
 return layerA;
}
// Weather-layer model + revision, shared by the draw and the prefetch
// driver so both name the same revision. Quantized rebuild key
// (weather.h): the weather layer rebuilds at most 51 times per
// wetness cycle instead of every tick.
std::pair<const ramen::Model*,unsigned long long> weatherHallModelFor(float wet,const std::array<float,ramen::kMarketHallTiles.size()>& tileWet) {
 const float qWet=ramen::quantizedWetnessValue(static_cast<int>(wet*1000.f));
 std::array<float,ramen::kMarketHallTiles.size()> qTiles{};
 for(std::size_t i=0;i<tileWet.size();i++) qTiles[i]=ramen::quantizedWetnessValue(static_cast<int>(tileWet[i]*1000.f));
 static std::array<float,ramen::kMarketHallTiles.size()> old{};static float oldWet=-1;
 static ramen::Model model;static bool valid=false;static unsigned long long revision=0;
 if(!valid||oldWet!=qWet||old!=qTiles) {const auto t=ramen::gfxNow();model=ramen::buildMarketHallWeatherModel(qWet,qTiles);ramen::glStats.buildMs+=ramen::gfxNow()-t;oldWet=qWet;old=qTiles;valid=true;++revision;}
 return {&model,revision};
}
void drawCachedMarketHall(float wet,const std::array<float,ramen::kMarketHallTiles.size()>& tileWet) {
#if defined(RAMEN_BUILD_VULKAN_V5)
 if(vulkanBackendActive()) { vkDrawCachedMarketHall(wet,tileWet); return; }
#endif
 const auto weatherHall=weatherHallModelFor(wet,tileWet);
 flushBoxes();gpu.cached(*weatherHall.first,1,weatherHall.second);gpu.hall(marketHallLayerA());legacyState();
}
std::array<float,ramen::kMarketHallTiles.size()> marketTileWet() {
 std::array<float,ramen::kMarketHallTiles.size()> tileWet{};
 for(std::size_t i=0;i<ramen::kMarketHallTiles.size();i++) tileWet[i]=session.localWeather().surfaceWetness(float(ramen::kMarketHallTiles[i][0]),float(ramen::kMarketHallTiles[i][1]));
 return tileWet;
}
void drawMarketHall() {
 const float wet=static_cast<float>(session.localWeather().wetness)/1000.f;
 const auto tileWet=marketTileWet();
 drawCachedMarketHall(wet,tileWet);
 // Complete-Game Phase 3.2: Visible Home-Base Evolution inside Kuru Kuru Market
 if (session.completeGameMode) {
  const int seals = ramen::countDefeatedSeals(session.bossProgress);
  if (seals >= 4) {
   // Act II liberated district banners above the counter stalls
   box(-3.6f, 2.55f, -4.7f, 0.38f, 0.28f, 0.04f, 0.92f, 0.26f, 0.22f);
   box(-1.2f, 2.55f, -4.7f, 0.38f, 0.28f, 0.04f, 0.24f, 0.68f, 0.88f);
   box( 1.2f, 2.55f, -4.7f, 0.38f, 0.28f, 0.04f, 0.96f, 0.74f, 0.22f);
   box( 3.6f, 2.55f, -4.7f, 0.38f, 0.28f, 0.04f, 0.32f, 0.82f, 0.46f);
  }
  if (seals >= 9) {
   // Act III warm glowing overhead market lanterns
   for (int k = -2; k <= 2; ++k) {
    box(static_cast<float>(k) * 1.9f, 2.85f, -3.2f, 0.16f, 0.22f, 0.16f, 1.00f, 0.78f, 0.32f);
   }
  }
  if (seals >= 14) {
   // Finale 14-Seal golden garland beam
   box(0.f, 3.05f, -4.75f, 4.4f, 0.06f, 0.05f, 0.99f, 0.86f, 0.28f);
  }
  if ((session.districtShopsTastedMask & ((1u << ramen::kDistrictShopCount) - 1u)) == ((1u << ramen::kDistrictShopCount) - 1u)) {
   // 508 Master Taster Golden Plaque behind counter
   box(2.3f, 1.65f, -4.85f, 0.34f, 0.24f, 0.04f, 0.98f, 0.82f, 0.22f);
  }
  if (session.quests.hasAchievement(ramen::kAchievementFifthBowl)) {
   // Crownless Bowl Golden Trophy on the honor shelf
   box(-2.3f, 1.45f, -4.65f, 0.22f, 0.16f, 0.22f, 1.00f, 0.88f, 0.30f);
  }
 }
}
// Prefetch driver (transition residency): one chunk per frame,
// destination current role first, then the Market hall, then stale
// neighbor roles. Runs before any district draw queues against the
// slots it touches, so a completed chunk swaps in the same frame.
void driveTransitionPrefetch(unsigned presence) {
#if defined(RAMEN_BUILD_VULKAN_V5)
 if(vulkanBackendActive()) { // Batch D: chunked prefetch parity. Same target order as GLES (destination current, hall, stale neighbors), one resident role uploaded per frame ahead of the draw that needs it.
  if(graphicsMode<2) return;
  const float wet=static_cast<float>(session.localWeather().wetness)/1000.f;
  const auto target=ramen::transitionPrefetchTarget(session.world,presence,session.bossProgress);
  if(target.area!=ramen::AreaId::Count && target.area!=ramen::AreaId::Market) {
   auto& entry=districtEntry(target.area);
   ensureDistrictSplit(entry,target.area,wet);
   const auto stubbed=ramen::arrivalStubbed(entry.split,entry.cutState,target.side,ramen::kAreas[static_cast<std::size_t>(target.area)],presence);
   if(!entry.currentValid || ramen::stubMask(stubbed)!=entry.currentStubMask) composeCurrentModel(entry,stubbed);
   const unsigned slot=ramen::districtCacheIndex(static_cast<unsigned>(target.area));
   if(entry.currentTagSafe && !vkRenderer->residentCurrent(slot,entry.currentRevision)) { vkRenderer->residentModel(slot,entry.currentRevision,entry.currentModel); return; }
  }
  if(target.area==ramen::AreaId::Market) {
   if(!vkRenderer->residentCurrent(ramen::v5::kVkHallLayerASlot,1)) { vkRenderer->residentModel(ramen::v5::kVkHallLayerASlot,1,marketHallLayerA()); return; }
   const auto tileWet=marketTileWet();
   const auto weatherHall=weatherHallModelFor(wet,tileWet);
   vkRenderer->residentModel(1,weatherHall.second,*weatherHall.first);
   return;
  }
  const auto& def=ramen::kAreas[static_cast<std::size_t>(session.world.area)];
  const ramen::AreaId neighbours[4]={def.west,def.east,def.south,def.north};
  for(const auto neighbour:neighbours) {
   if(neighbour==ramen::AreaId::Count || neighbour==ramen::AreaId::Market) continue;
   auto& entry=districtEntry(neighbour);
   ensureNeighborModel(entry,neighbour,wet);
   const unsigned slot=ramen::districtCacheIndex(static_cast<unsigned>(neighbour));
   if(entry.neighborTagSafe && !vkRenderer->residentCurrent(slot,entry.neighborRevision)) { vkRenderer->residentModel(slot,entry.neighborRevision,entry.neighborModel); return; }
  }
  return;
 }
#endif
 if(graphicsMode<2) return;
 const float wet=static_cast<float>(session.localWeather().wetness)/1000.f;
 const auto target=ramen::transitionPrefetchTarget(session.world,presence,session.bossProgress);
 if(target.area!=ramen::AreaId::Count && target.area!=ramen::AreaId::Market) {
  auto& entry=districtEntry(target.area);
  ensureDistrictSplit(entry,target.area,wet);
  const auto stubbed=ramen::arrivalStubbed(entry.split,entry.cutState,target.side,ramen::kAreas[static_cast<std::size_t>(target.area)],presence);
  if(!entry.currentValid || ramen::stubMask(stubbed)!=entry.currentStubMask) composeCurrentModel(entry,stubbed);
  const unsigned slot=ramen::districtCacheIndex(static_cast<unsigned>(target.area));
  if(entry.currentTagSafe && !gpu.cacheCurrent(slot,entry.currentRevision)) {
   if(gpu.cachedPrefetch(entry.currentModel,slot,entry.currentRevision,ramen::kTransitionPrefetchChunkVerts)) entry.gpuRole=2;
   return;
  }
 }
 if(target.area==ramen::AreaId::Market) {
  // R1 residency: warm Layer A into the hall VAO first, then the
  // current weather layer into slot 1. One chunk per frame total.
  if(!gpu.hallCount) { gpu.prefetchHall(marketHallLayerA(),ramen::kTransitionPrefetchChunkVerts); return; }
  const auto tileWet=marketTileWet();
  const auto weatherHall=weatherHallModelFor(wet,tileWet);
  gpu.cachedPrefetch(*weatherHall.first,1,weatherHall.second,ramen::kTransitionPrefetchChunkVerts);
  return; // one chunk per frame total: the hall prefetch is this frame's chunk (or already resident); stale neighbor roles wait for a later frame
 }
 const auto& def=ramen::kAreas[static_cast<std::size_t>(session.world.area)];
 const ramen::AreaId neighbours[4]={def.west,def.east,def.south,def.north};
 for(const auto neighbour:neighbours) {
  if(neighbour==ramen::AreaId::Count || neighbour==ramen::AreaId::Market) continue;
  auto& entry=districtEntry(neighbour);
  if(entry.gpuRole!=2) continue;
  ensureNeighborModel(entry,neighbour,wet);
  const unsigned slot=ramen::districtCacheIndex(static_cast<unsigned>(neighbour));
  if(entry.neighborTagSafe && !gpu.cacheCurrent(slot,entry.neighborRevision)) {
   if(gpu.cachedPrefetch(entry.neighborModel,slot,entry.neighborRevision,ramen::kTransitionPrefetchChunkVerts)) entry.gpuRole=1;
   return;
  }
 }
}
// The woman and fallen ramen exist only during this one main-story encounter.
void drawFortune() {
 drawMarketHall();
 const auto& f=session.fortune;
 const float throwProgress=f.page==0?std::clamp(static_cast<float>(f.lineTicks)/static_cast<float>(ramen::kOpeningMinLineTicks),0.f,1.f):1.f;
 const float departure=f.page==2?std::min(3.f,static_cast<float>(f.lineTicks)*.04f):0.f;
 box(0,.04f,-1.4f,1.8f,.02f,1.1f,.44f,.4f,.32f);
 box(1.f+departure,.8f,-2.3f,.3f,.6f,.25f,.42f,.24f,.55f);
 box(1.f+departure,1.6f,-2.3f,.22f,.22f,.22f,.8f,.65f,.53f);
 box(.6f+departure,1.05f,-2.1f,.28f,.1f,.22f,.68f,.22f,.12f);
 for(int i=0;i<12;i++) {
  const float x=(static_cast<float>(i%4)-1.5f)*.65f*throwProgress;
  const float z=-1.4f+(static_cast<float>(i/4)-1.f)*.45f*throwProgress;
  box(x,.1f+(1.f-throwProgress)*.9f,z,.15f,.025f,.035f,.95f,.76f,.36f);
 }
}
// Egg guarantee (Arena + Boss Combat Milestone Phase 1): count is the
// number of WORKING piles for the arena being drawn (8, or 12 in a wide
// arena). Drawing a pile that cannot refill is the decoy that trapped
// players; every drawn pile must refill. Callers pass the drawn arena's
// wideArena-derived count; the default keeps the wide opening scenes whole.
void drawEggPiles(float fill,int count=ramen::Arena::kSupplyCount) {
 for(int i=0;i<count;i++) {
  float sx=ramen::Arena::supplyX(i),sz=ramen::Arena::supplyZ(i);
  if(i>=4) box(sx,.03f,sz,.85f,.035f,.8f,.55f,.45f,.22f);
  for(int egg=0;egg<6;egg++) if(float(egg)<fill*6) box(sx+(float(egg%3)-1)*.28f,.22f+float(egg/3)*.16f,sz+(egg/3==0?-.18f:.18f),.1f,.14f,.1f,ramen::kEggPickup.r,ramen::kEggPickup.g,ramen::kEggPickup.b);
 }
}
// Thrown eggs in flight (tutorial rework, Boss 2026-11-24): every
// scene that steps an Arena draws its thrown eggs through this one
// helper, fed by the shared thrownEggDraws derivation. The tutorial
// scene once omitted the draw and thrown eggs were invisible there.
void drawThrownEggs(const ramen::Arena& a) {
 std::array<ramen::ThrownEggDraw,128> draws{};
 const int n=ramen::thrownEggDraws(a,draws);
 for(int i=0;i<n;i++) box(draws[static_cast<std::size_t>(i)].x,draws[static_cast<std::size_t>(i)].y,draws[static_cast<std::size_t>(i)].z,.11f,.15f,.11f,ramen::kEggPickup.r,ramen::kEggPickup.g,ramen::kEggPickup.b);
}
// Phase 8 opening scene: fictional ramen counter, the forced four-ajitama order, then the Golden Chicken drops in.
// Feel Alive Batch E: the moves-tutorial scene. The practice arena in
// the market hall: egg piles, the players on their pads, and the
// practice target at (0,-2) with a health bar. The target is a post
// with a top plate, shape-distinct from any boss. NOT host-compiled:
// NEEDS ANDROID BUILD + DEVICE CHECK.
void drawTutorial() {
 drawMarketHall();
 if (ramen::encounterUsesFloorEggScatter(ramen::EncounterKind::OpeningTutorial)) drawEggScatter(1);
 drawEggPiles(1);
 constexpr float colors[12][3]={{.2f,.68f,.95f},{1,.52f,.18f},{.7f,.4f,.9f},{.3f,.82f,.5f},{.92f,.92f,.88f},{.05f,.55f,.55f},{.9f,.15f,.2f},{.12f,.42f,.28f},{.62f,.86f,1.f},{.9f,.3f,.6f},{.55f,.38f,.2f},{.6f,.9f,.25f}};
 prefetchResidentPlayers(arena.players,arena.ticks,true,false);
 for(int i=0;i<12;++i) {
  const auto& p=arena.players[i]; const auto& c=colors[i];
  box(ramen::Arena::pad(i),.03f,ramen::Arena::padZ(i),.85f,.035f,.8f,c[0]*.6f,c[1]*.6f,c[2]*.6f);
  if(!p.present) continue;
  contactShadow(p.x,p.z,.48f,.32f);
  drawPlayer(i,p,arena.ticks,true,false,nullptr,arena.build[i].maxHealth);
 }
 drawChargeStacks(arena);
 // AAA Wave 2 Slice 6: moving practice target at live (arena.targetX, arena.targetZ),
 // or Ajitama Accuracy Challenge target when session.targetChallenge.active.
 const bool chalActive = session.targetChallenge.active;
 const float tx = chalActive ? session.targetChallenge.targetX : (arena.targetMoves ? arena.targetX : 0.f);
 const float tz = chalActive ? session.targetChallenge.targetZ : (arena.targetMoves ? arena.targetZ : -2.f);
 const bool hitFlash = arena.lastTargetHitTicks > 66 && arena.lastTargetHitPlayer >= 0 && arena.lastTargetHitPlayer < 12;
 const float wobbleX = hitFlash ? std::sin(static_cast<float>(arena.lastTargetHitTicks) * 1.3f) * 0.14f : 0.f;
 const float px = tx + wobbleX;
 const float* hitCol = (arena.lastTargetHitTicks > 0 && arena.lastTargetHitPlayer >= 0 && arena.lastTargetHitPlayer < 12)
  ? colors[arena.lastTargetHitPlayer] : nullptr;
 contactShadow(px,tz,.6f,.4f);
 box(px,.5f,tz,.18f,1.f,.18f,.4f,.28f,.16f);
 box(px,1.05f,tz,.8f,.12f,.8f, hitCol ? hitCol[0] : .85f, hitCol ? hitCol[1] : .6f, hitCol ? hitCol[2] : .25f);
 box(px,1.35f,tz,.5f,.5f,.5f, hitFlash ? 1.f : .9f, hitFlash ? .95f : .65f, hitFlash ? .65f : .15f);
 if (hitCol != nullptr) {
  box(px, 0.04f, tz, 1.05f, 0.025f, 1.05f, hitCol[0], hitCol[1], hitCol[2]);
  box(px + 0.42f, 1.68f, tz, 0.14f, 0.14f, 0.14f, hitCol[0], hitCol[1], hitCol[2]);
 }
 if (chalActive && session.targetChallenge.goldenWindow) {
  box(px, 0.05f, tz, 1.35f, 0.03f, 1.35f, 0.98f, 0.84f, 0.22f);
 }
 if (hitFlash) {
  const float sparkRise = static_cast<float>(90 - arena.lastTargetHitTicks) * 0.03f;
  box(px - 0.36f, 1.45f + sparkRise, tz + 0.12f, 0.10f, 0.10f, 0.10f, 1.0f, 0.92f, 0.35f);
  box(px + 0.36f, 1.55f + sparkRise, tz - 0.12f, 0.10f, 0.10f, 0.10f, 1.0f, 0.72f, 0.28f);
 }
 const float frac=std::clamp(float(arena.targetHealth)/100.f,0.f,1.f);
 box(px,2.1f,tz,2.f,.08f,.1f,.12f,.12f,.12f);
 if(frac>0) box(px-(1.f-frac),2.1f,tz,2.f*frac,.08f,.1f, hitCol ? hitCol[0] : .2f, hitCol ? hitCol[1] : .8f, hitCol ? hitCol[2] : .3f);
 drawThrownEggs(arena); // thrown eggs are visible in flight here, through the shared draw

}
void drawMarketArrival() {
 static const auto exterior=ramen::buildMarketArrivalModel();
 // Market uses the dedicated hall cache. Its district slot is free for the opening facade.
 constexpr auto slot=ramen::districtCacheIndex(static_cast<unsigned>(ramen::AreaId::Market));
#if defined(RAMEN_BUILD_VULKAN_V5)
 if(vulkanBackendActive()) {
  if(vkRenderer->residentModel(slot,1,exterior)) {
   vkRenderer->setActorPose(0.f,0.f,0.f,0.f,0.f,0.f);
   vkRenderer->drawResident(slot);
  } else (drawModel)(exterior);
  return;
 }
#endif
 if(graphicsMode>=2) { flushBoxes(); gpu.cached(exterior,slot,1); legacyState(); }
 else (drawModel)(exterior);
}
void drawOpening(const ramen::MarketOpening& o,unsigned presence);
// The Market front after a chicken loss (market_front.h): the opening's facade and walkers, with
// Chef Geno standing beside the doors.
void drawMarketFront(unsigned presence) {
 const auto& front=session.marketFront;
 drawOpening(front.walk,presence);
 // Green Street's side exits: a stone arch at each end, barred while a boss guards that route.
 for(int side:{-1,1}) {
  const float cx=side*ramen::kMarketFrontExitX,cz=ramen::kMarketFrontArchZ;
  const bool guarded=ramen::livingGateGuard(ramen::AreaId::Market,side,session.bossProgress)!=ramen::BossId::Count;
  const auto mat=ramen::gateArchDraw(false,guarded,false);
  box(cx,.025f,cz,.8f,.025f,1.4f,mat.plateR,mat.plateG,mat.plateB);
  box(cx,.8f,cz-1.35f,.14f,.8f,.14f,mat.postR,mat.postG,mat.postB);
  box(cx,.8f,cz+1.35f,.14f,.8f,.14f,mat.postR,mat.postG,mat.postB);
  box(cx,1.72f,cz,.16f,.14f,1.5f,mat.postR,mat.postG,mat.postB);
  for(int c=0;c<3;c++) box(cx-side*(.55f+.45f*c),.045f,cz,.16f,.03f,.5f-.13f*c,.95f,.92f,.8f);
  if(mat.barrier) { box(cx,1.f,cz,.12f,.12f,.9f,.25f,.25f,.28f); box(cx,.5f,cz,.12f,.5f,.12f,.25f,.25f,.28f); box(cx,.12f,cz,.12f,.12f,.9f,.25f,.25f,.28f); }
 }
 if(front.genoOutside) drawNpc(ramen::kMarketFrontGenoX,ramen::kMarketFrontGenoZ,ramen::npcLook(ramen::NpcId::Geno),front.walk.walkTicks);
}
void drawOpening(const ramen::MarketOpening& o,unsigned presence) {
 if(o.walking()) {
  const bool inside=o.stage==ramen::OpeningStage::InsideMarket;
  if(inside) drawMarketHall(); else drawMarketArrival();
  if(inside) {
   box(ramen::kMarketCounterBody.x,ramen::kMarketCounterBody.y,ramen::kMarketCounterBody.z,ramen::kMarketCounterBody.hx,ramen::kMarketCounterBody.hy,ramen::kMarketCounterBody.hz,.36f,.2f,.11f); box(ramen::kMarketCounterTop.x,ramen::kMarketCounterTop.y,ramen::kMarketCounterTop.z,ramen::kMarketCounterTop.hx,ramen::kMarketCounterTop.hy,ramen::kMarketCounterTop.hz,.82f,.66f,.42f);
   drawNpc(ramen::kMarketCookX,ramen::kMarketCookZ,ramen::npcLook(ramen::NpcId::Geno),o.walkTicks);
   for(float tx:{-8.f,-4.f,4.f,8.f}) for(float tz:{-1.f,1.f}) { box(tx,.5f,tz,.75f,.08f,.5f,.62f,.4f,.22f); box(tx,.22f,tz,.12f,.22f,.12f,.3f,.22f,.15f); }
   box(0,.04f,4.4f,1.2f,.025f,.2f,.3f,.78f,.8f);
  }
  for(unsigned i=0;i<12;i++) if(presence&(1u<<i)) contactShadow(o.walkers[i].x,o.walkers[i].z,.31f,.24f,.22f);
  for(unsigned i=0;i<12;i++) if(presence&(1u<<i)) drawWalker(static_cast<int>(i),o.walkers[i].x,o.walkers[i].z,o.walkTicks,o.walkCycles[i]);
  return;
 }
 drawMarketHall();
 const float progress=o.entranceProgress();
 box(ramen::kMarketCounterBody.x,ramen::kMarketCounterBody.y,ramen::kMarketCounterBody.z,ramen::kMarketCounterBody.hx,ramen::kMarketCounterBody.hy,ramen::kMarketCounterBody.hz,.36f,.2f,.11f); box(ramen::kMarketCounterTop.x,ramen::kMarketCounterTop.y,ramen::kMarketCounterTop.z,ramen::kMarketCounterTop.hx,ramen::kMarketCounterTop.hy,ramen::kMarketCounterTop.hz,.82f,.66f,.42f);
 box(0,2.25f,-9.63f,1.6f,.25f,.06f,.75f,.14f,.1f);
 drawNpc(ramen::kMarketCookX,ramen::kMarketCookZ,ramen::npcLook(ramen::NpcId::Geno),o.entranceTicks);
 box(0,1.27f,-8.93f,.38f,.1f,.32f,.65f,.15f,.1f);
 for(int k=0;k<o.ajitama;k++) {
  float ex=-.24f+.16f*float(k),ey=1.42f,ez=-8.93f;
  if(progress>.66f) { const float s=(progress-.66f)/.34f,a=float(k)*1.57f+.8f; ex+=std::cos(a)*5*s; ez+=std::sin(a)*2*s+4*s; ey=std::max(.15f,1.42f+2*s-3.3f*s*s); }
  box(ex,ey,ez,.08f,.07f,.08f,1,.78f,.25f);
 }
 const float retreat=std::clamp((progress-.2f)/.5f,0.f,1.f);
 for(int i=0;i<12;i++) {
  if((presence&(1u<<i))==0) continue;
  const float qx=-1.8f+1.2f*float(i%4),qz=-2.3f+1.2f*float(i/4);
  const float x=qx+(ramen::Arena::pad(i)-qx)*retreat,z=qz+(ramen::Arena::padZ(i)-qz)*retreat;
  ramen::WalkCycle walk;
  if(retreat>0.f) {
   const float dx=ramen::Arena::pad(i)-qx,dz=ramen::Arena::padZ(i)-qz;
   walk.step(dx*retreat,dz*retreat,true,.05f);
   walk.weight=std::clamp(12.f*std::min(retreat,1.f-retreat),0.f,1.f);
  }
  drawWalker(i,x,z,o.entranceTicks,walk);
 }
 if(progress>.33f) {
  // Anime Worcester Stage C: the entrance draws the same sculpted
  // Phase 1 model as the fight (no second chicken, no health bar).
  // The descent height drives the flap exactly like the fight
  // model's airborne flap, phased by the entrance ticks.
  const float d=std::min(1.f,(progress-.33f)/.34f),h=5.5f*(1-d)*(1-d);
  ramen::GoldenChicken visual; visual.phase=1; visual.x=0; visual.z=-2; visual.height=h;
  visual.directionX=0; visual.directionZ=1; visual.state=ramen::BossState::Flight;
  drawModel(ramen::buildChickenModel(visual,600,o.entranceTicks,0.f,false));
 }
 if(progress>.66f) { if(ramen::encounterUsesFloorEggScatter(ramen::EncounterKind::OpeningTutorial)) drawEggScatter((progress-.66f)/.34f); drawEggPiles((progress-.66f)/.34f); }
}
// Phase 9 ramen counter (KURU KURU RAMEN COUNTER): party at the counter, trays and fullness bars.
void drawCustomer() {
 // The single quest cat now uses persistent Phase 11 state; customer story owns its beats.
 const auto& n=session.story;
 if(n.visits==0) return;
 box(ramen::kMarketCustomerX,.65f,ramen::kMarketCustomerZ,.28f,.5f,.25f,.38f,.4f,.43f);
 box(ramen::kMarketCustomerX,1.3f,ramen::kMarketCustomerZ,.23f,.22f,.23f,.78f,.64f,.5f);
 box(4.1f,1.1f,-3.5f,.65f,.05f,.4f,.42f,.28f,.16f);
 box(4.1f,1.22f,-3.5f,.18f,.08f,.18f,.8f,.78f,.68f);
 if(n.catPresent()) {
  const float dx=session.cat.offsetX(session.catWeather(),n.active),dz=session.cat.offsetZ(session.catWeather(),n.active);
  box(4.7f,2.4f,-2.9f,.9f,.04f,.65f,.25f,.3f,.32f); // fictional warm-tile shelter canopy
  box(4.8f+dx,.23f,-2.7f+dz,.32f,.19f,.16f,.5f,.48f,.43f);
  box(4.55f+dx,.45f,-2.7f+dz,.15f,.15f,.15f,.55f,.52f,.47f);
  box(4.5f+dx,.64f,-2.8f+dz,.06f,.09f,.06f,.55f,.52f,.47f);
  box(4.5f+dx,.64f,-2.6f+dz,.06f,.09f,.06f,.55f,.52f,.47f);
  if(n.stage>=5) box(4.5f,.06f,-2.1f,.18f,.05f,.18f,.3f,.7f,.8f); // distinct fictional cat bowl
 }
}
void drawCounterSideQuestProps() {
 // 1. The Broth Orchestra: 4 counter instruments (Left Pot, Right Pot, Brass Lid, Wooden Ladle)
 if(session.storyQuests.broth.open()) {
  const auto& modal=session.storyQuests.broth;
  const auto& run=modal.run;
  const int nextN=run.active?run.nextNote():-1;
  const int targetPot=(nextN>=0 && nextN<ramen::kBrothNotes)?static_cast<int>(ramen::kBrothScore[static_cast<std::size_t>(nextN)]):-1;
  const float pulse=0.78f+0.22f*std::sin(static_cast<float>(run.tick)*0.28f);
  const bool flash=run.active && (run.tick-run.lastJudgeTick)<18;
  const bool goodHit=flash && (run.lastJudge==ramen::BrothJudge::Perfect || run.lastJudge==ramen::BrothJudge::Good);
  const bool badHit=flash && !goodHit && run.lastJudge!=ramen::BrothJudge::None;
  const float xs[4]={-1.65f,-0.55f,0.55f,1.65f};
  for(int p=0;p<4;p++) {
   const float px=xs[p], pz=-3.15f;
   const bool isTarget=(p==targetPot);
   const float lift=isTarget?0.05f*pulse:0.f;
   if(p==0 || p==1) { // Copper Left Pot & Iron Right Pot
    const float br=p==0?0.78f:0.38f, bg=p==0?0.44f:0.40f, bb=p==0?0.22f:0.45f;
    box(px,1.08f+lift,pz,0.26f,0.22f,0.24f,isTarget?0.98f*pulse:br,isTarget?0.80f*pulse:bg,isTarget?0.26f*pulse:bb);
    box(px,1.31f+lift,pz,0.29f,0.03f,0.27f,0.88f,0.82f,0.68f); // pot rim & broth
    const float steamY=1.42f+std::fmod(static_cast<float>(run.tick+p*17)*0.02f,0.45f);
    box(px,steamY,pz,0.09f,0.09f,0.09f,0.95f,0.96f,0.98f);
   } else if(p==2) { // Gleaming Brass Lid
    box(px,1.04f+lift,pz,0.28f,0.05f,0.26f,isTarget?1.0f:0.86f,isTarget?0.88f*pulse:0.70f,0.24f);
    box(px,1.14f+lift,pz,0.08f,0.06f,0.08f,0.94f,0.78f,0.30f);
   } else { // Carved Wooden Ladle on stand
    box(px,1.05f+lift,pz,0.06f,0.18f,0.06f,0.52f,0.34f,0.18f);
    box(px,1.24f+lift,pz+0.08f,0.14f,0.07f,0.14f,isTarget?0.98f*pulse:0.72f,isTarget?0.82f*pulse:0.50f,0.24f);
   }
   if(isTarget) { // Beat approach ring above the target instrument
    box(px,1.62f,pz,0.22f*pulse,0.04f,0.04f,1.0f,0.84f,0.25f);
   }
  }
  if(flash) {
   box(0.f,1.76f,-3.15f,1.85f,0.05f,0.05f,goodHit?0.28f:(badHit?0.92f:0.8f),goodHit?0.94f:(badHit?0.26f:0.8f),0.32f);
  }
 }
 // 2. The Perfect Pressure: 3D industrial pressure cooker, burner flame, and live quality gauge
 if(session.challenge.open) {
  const auto& c=session.challenge;
  const float cx=0.f, cz=-3.10f;
  const float flame=0.04f+0.025f*static_cast<float>(c.power);
  box(cx,0.92f,cz,0.34f,0.04f,0.32f,0.22f,0.22f,0.25f); // burner base
  box(cx,0.98f,cz,0.28f,flame,0.26f,0.98f,0.46f,0.12f);  // live burner flame (tracks heating power)
  box(cx,1.24f,cz,0.30f,0.24f,0.28f,0.74f,0.77f,0.82f);  // stainless cooker body
  box(cx,1.50f,cz,0.33f,0.04f,0.31f,0.56f,0.60f,0.65f);  // heavy locking lid
  box(cx,1.60f,cz,0.07f,0.08f,0.07f,0.88f,0.26f,0.20f);  // pressure regulator valve
  // Broth volume sight-glass window on front of cooker
  const float volFrac=static_cast<float>(c.volume-ramen::kVolumeMin)/static_cast<float>(ramen::kVolumeMax-ramen::kVolumeMin);
  box(cx,1.10f+0.12f*volFrac,cz+0.29f,0.10f,0.04f+0.12f*volFrac,0.015f,0.88f,0.66f,0.24f);
  // Vertical Quality / Pressure Gauge Tower beside cooker
  const int q=c.quality();
  const float qf=static_cast<float>(q)/100.f;
  const bool ok=q>=ramen::kPressureQualityThreshold;
  box(cx+0.62f,1.32f,cz,0.09f,0.38f,0.08f,0.18f,0.18f,0.20f); // gauge backing
  box(cx+0.62f,0.96f+0.36f*qf,cz+0.05f,0.07f,std::max(0.03f,0.36f*qf),0.03f,ok?0.25f:0.94f,ok?0.90f:0.42f,ok?0.42f:0.18f);
  box(cx+0.62f,0.96f+0.72f*0.70f,cz+0.07f,0.12f,0.015f,0.02f,1.0f,0.86f,0.32f); // 70% threshold tick mark
  // Remaining attempt lamps (3 lamps)
  for(int a=0;a<ramen::kPressureMaxAttempts;a++) {
   const bool alive=a<(ramen::kPressureMaxAttempts-c.attempts);
   box(cx-0.65f,1.10f+0.18f*static_cast<float>(a),cz+0.05f,0.06f,0.06f,0.06f,alive?0.30f:0.65f,alive?0.90f:0.18f,alive?0.45f:0.16f);
  }
 }
 // 3. The Great Ramen Debate: two debate lecterns + EXHIBIT A chicken diagram easel
 if(session.storyQuests.debate.open()) {
  const auto& d=session.storyQuests.debate;
  box(-1.35f,0.48f,-1.85f,0.26f,0.48f,0.20f,0.46f,0.30f,0.18f); // left lectern
  box(-1.35f,0.98f,-1.85f,0.32f,0.04f,0.24f,0.58f,0.38f,0.22f);
  box(1.35f,0.48f,-1.85f,0.26f,0.48f,0.20f,0.46f,0.30f,0.18f);  // right lectern
  box(1.35f,0.98f,-1.85f,0.32f,0.04f,0.24f,0.58f,0.38f,0.22f);
  // EXHIBIT A easel in center
  box(0.f,0.55f,-2.05f,0.04f,0.55f,0.04f,0.36f,0.26f,0.16f);
  box(0.f,1.08f,-2.00f,0.42f,0.30f,0.03f,0.94f,0.91f,0.82f); // poster board
  box(0.f,1.08f,-1.96f,0.16f,0.16f,0.02f,0.92f,0.68f,0.18f); // chicken diagram silhouette
  box(0.10f,1.20f,-1.95f,0.06f,0.05f,0.02f,0.88f,0.22f,0.18f); // comb
  for(int s=0;s<ramen::kDebateMaxCollapses;s++) {
   const bool struck=s<d.collapses;
   box(-0.22f+0.44f*static_cast<float>(s),1.46f,-2.00f,0.07f,0.07f,0.05f,struck?0.92f:0.28f,struck?0.22f:0.86f,0.24f);
  }
 }
}
void drawCounter(const ramen::Restaurant& r,unsigned presence) {
 drawMarketHall();
 for(unsigned i=0;i<4;i++) if(presence&(1u<<i)) contactShadow(-1.8f+1.2f*float(i),-2.3f,.5f,.36f);
 drawCustomer();
 if(graphicsMode>=2) drawCachedCounter(r,presence); else drawModel(ramen::mergeModels(ramen::mergeModels(ramen::buildCounterModel(r,presence),ramen::buildMarketCounterPropsModel()),ramen::buildMarketInteriorModel())); // M9: the counter model (counter, menu, diners, fullness, trays)
 drawCounterSideQuestProps();
}
}
namespace {
void drawMap() { // the world map schematic (M12 + RT-13 grid): 10 outdoor districts at their world-grid blocks (north up), plus Technocopia north of Portland Street. Layout and marker shapes come from gameplay/world_map.h (map legibility batch), host-tested so no meaning rides on hue alone.
 const auto& world=session.world; const auto& progress=session.bossProgress;
 box(0,-.22f,.4f,9.2f,.2f,5.6f,.25f,.27f,.29f);
 // RT-13 grid: west/east streets as solid bars between visited districts
 // (the Lake-Shrewsbury connector spans the empty block between), and the
 // Technocopia spur from Portland Street up to the lobby and floor 6.
 for(const auto& link:ramen::mapWestEastLinks(world.visited)) {
  const auto a=ramen::mapSchematicPos(link.a), b=ramen::mapSchematicPos(link.b);
  box((a.x+b.x)*.5f,.02f,a.z,(b.x-a.x)*.5f,.05f,.14f,.42f,.46f,.52f);
 }
 { const auto p=ramen::mapSchematicPos(ramen::AreaId::PortlandStreet), r=ramen::mapSchematicPos(ramen::AreaId::TechnocopiaResearch);
   box(p.x,.02f,(p.z+r.z)*.5f,.12f,.05f,(r.z-p.z)*.5f,.42f,.46f,.52f); } // runs north of Portland Street, where no district stands
 // Cross-streets as dotted links (pattern, not colour, distinguishes
 // them from the solid chain rail), drawn only when both ends are
 // visited, the text map's rule.
 for(const auto& link:ramen::mapCrossStreetLinks(world.visited)) {
  const auto a=ramen::mapSchematicPos(link.a), b=ramen::mapSchematicPos(link.b);
  for(int step=1;step<8;step++) {
   const float t=static_cast<float>(step)/8.f;
   box(a.x+(b.x-a.x)*t,.02f,a.z+(b.z-a.z)*t,.09f,.05f,.09f,.42f,.46f,.52f);
  }
 }
 for(const auto id:ramen::kMapOrder) {
  const auto pos=ramen::mapSchematicPos(id);
  const float x=pos.x, z=pos.z;
  const bool visited=(world.visited&(1u<<static_cast<unsigned>(id)))!=0; const bool current=world.area==id; const bool dest=session.mapDestinationEffective()==id; // Day 3 G3: the destination marker plots the effective destination (manual pick, or the objective default when none is picked)
  const auto block=ramen::mapAreaBlock(visited,current);
  box(x,block.y,z,block.halfX,block.halfY,block.halfZ,visited?.2f:.08f,visited?.68f:.1f,visited?.95f:.12f); // visited areas are blue and taller, unvisited dark and short; half-width 0.68 leaves crisp 0.24 gaps (no overlap)
  if(dest && visited) { const auto frame=ramen::mapDestinationMarker(); box(x+frame.dx,frame.y,z+frame.dz,frame.halfX,frame.halfY,frame.halfZ,1,.8f,.2f); } // H-F6: the destination is a gold frame around the block base, visited areas only (the text map withholds an unvisited destination's name)
  if(current) { const auto player=ramen::mapPlayerMarker(); box(x+player.dx,player.y,z+player.dz,player.halfX,player.halfY,player.halfZ,1,1,1); } // the player is a white cube above the current area, clear of the destination frame
  const int discoveredBosses=ramen::mapSchematicBossCount(id,progress,world.visited); // visited districts only: no boss count leaks onto a ??? block
  int bossSlot=0;
  for(int bidx=0;bidx<ramen::kBossCount;bidx++) { const auto bid=static_cast<ramen::BossId>(bidx); if(ramen::bossMapArea(bid)!=id) continue; const auto& rec=progress.bosses[static_cast<std::size_t>(bidx)]; if(!rec.discovered || !visited) continue; const auto marker=ramen::mapBossMarker(bossSlot++,discoveredBosses,rec.defeated,current); box(x+marker.dx,marker.y,z+marker.dz,marker.halfX,marker.halfY,marker.halfZ,rec.defeated?.3f:.9f,rec.defeated?.9f:.17f,.3f); } // a discovered boss is a front-edge marker: tall spike while it challenges, flat slab once beaten (shape, never red versus green alone); slots count discovered bosses only, so no gap leaks an undiscovered one
  if(visited && session.historicalMap.discoveredInArea(id)>0) { const auto marker=ramen::mapHistoricalMarker(current); box(x+marker.dx,marker.y,z+marker.dz,marker.halfX,marker.halfY,marker.halfZ,1,.75f,.2f); } // a discovered historical site is an amber post at the back-left corner (M15)
 }
}
void drawWayfindingArrow(unsigned presence) {
 if(!session.wayfindingArrowVisible()) return;
 float tx=0,tz=0;
 ramen::Session::WaypointIntent intent=ramen::Session::WaypointIntent::MainObjective;
 if(!session.wayfindingIntentWaypoint(presence,tx,tz,intent)) return;
 int lead=-1;
 for(int i=0;i<12;i++) if((presence&(1u<<static_cast<unsigned>(i)))!=0) { lead=i; break; }
 if(lead<0) return;
 const auto& p=session.world.walkers[static_cast<std::size_t>(lead)];
 const float dx=tx-p.x,dz=tz-p.z;
 const float len=std::sqrt(dx*dx+dz*dz);
 if(len<ramen::kWayfindingArrowHideRange) return;
 static const auto arrows=[] {
  std::array<ramen::Model,ramen::kWayfindingArrowColors.size()> models;
  for(std::size_t i=0;i<models.size();++i) models[i]=ramen::buildWayfindingArrowMesh(ramen::kWayfindingArrowColors[i]);
  return models;
 }();
 using Intent=ramen::Session::WaypointIntent;
 const unsigned color=intent==Intent::NearestShop?2u:intent==Intent::SideQuest?1u:0u;
 const auto& model=arrows[color];
 const unsigned slot=ramen::kWayfindingArrowCacheBase+color;
#if defined(RAMEN_BUILD_VULKAN_V5)
 if(vulkanBackendActive()) {
  if(vkRenderer->residentModel(slot,1,model)) {
   vkRenderer->setActorPose(p.x,p.z,0.f,0.f,dx,dz);
   vkRenderer->drawResident(slot,false); // The meshlet culler only translates its bounds.
   return;
  }
 } else
#endif
 if(gpu.stream && gpu.residentActors) {
  flushBoxes();
  gpu.cached(model,slot,1,p.x,p.z,0.f,dx,dz);
  legacyState();
  return;
 }
 drawModel(ramen::transformModel(model,p.x,0.f,p.z,std::atan2(dx,dz)));
}
void applyScooterSpeedZoom(ramen::CameraFrame& frame,unsigned presence) {
 static float scooterZoomFactor=1.0f;
 bool anyRiding=false;
 if(session.world.exploring && !session.world.inTechnocopia() && !session.reducedMotion) {
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && session.world.scooters[i].owned && session.world.scooters[i].riding) { anyRiding=true; break; } // depth 6: corrupt unowned ride gets no speed zoom
 }
 const float target=anyRiding?0.93f:1.0f;
 scooterZoomFactor+=(target-scooterZoomFactor)*0.10f;
 frame.zoom=std::clamp(frame.zoom*scooterZoomFactor,ramen::kCameraZoomMin,ramen::kCameraZoomMax);
}
void drawDistrict(unsigned presence) {
  const auto& world = session.world;
  const auto look = ramen::districtLook(world.area);
  const float wet = static_cast<float>(session.localWeather().wetness) / 1000.f;
  const int npcTicks = session.clock.minuteOfDay * 60 + session.clock.tickInMinute;
  // Feel Alive A11: walk-up speakers draw in both branches (outdoors
  // and Technocopia interiors), one articulated model per speaker in
  // the current area, at the spot-table position with its look.
  const auto drawWalkups = [&]() {
    for (int s = 0; s < ramen::kWalkupSpeakerCount; s++) {
      const auto& spot = ramen::kWalkupSpots[static_cast<std::size_t>(s)];
      if (spot.area != world.area) continue;
      const auto off = session.npcSeparationOffset(ramen::kSeparationWalkupBase + s);
      const auto look = ramen::walkupLook(s);
      const float dx = spot.x + off.dx, dz = spot.z + off.dz;
      // Culling tests the separation-offset draw position, never the
      // authored spot: offsets reach 0.5, past both cull margins.
      if (ramen::npcVisible(dx, dz, look.height, currentCameraFrame, aspect, marketProjection)) drawNpc(dx, dz, look, npcTicks);
    }
    // Crazy NPC (Boss 2026-12-14): Professor Anselm Crowe stands on
    // the Canal south walk, hooded, notebook in hand, visibly a
    // person to talk to before he is a rant to hear.
    if (world.area == ramen::kCrazyNpcArea) {
      const ramen::NpcLook crowe{0.32f,0.30f,0.38f, 0.75f,0.70f,0.62f, 0.85f,0.85f,0.85f, 1.02f,0.f,
        ramen::NpcHeadwear::Hood,ramen::NpcFront::Scarf,ramen::NpcBack::Notebook};
      if (ramen::npcVisible(ramen::kCrazyNpcX, ramen::kCrazyNpcZ, crowe.height, currentCameraFrame, aspect, marketProjection))
        drawNpc(ramen::kCrazyNpcX, ramen::kCrazyNpcZ, crowe, npcTicks);
    }
    // Egg preacher (Boss 2026-12-17): Brother Amos Tally stands on
    // the Kelley Square peanut islands after the opening four-egg
    // order has resolved, flat cap and notebook of napkin proofs,
    // visibly a person to talk to before he is a sermon to hear.
    if (world.area == ramen::kEggPreacherArea && session.eggPreacherPresent()) {
      const ramen::NpcLook tally{0.55f,0.42f,0.20f, 0.30f,0.28f,0.30f, 0.75f,0.62f,0.50f, 1.03f,0.f,
        ramen::NpcHeadwear::FlatCap,ramen::NpcFront::Tie,ramen::NpcBack::Notebook};
      if (ramen::npcVisible(ramen::kEggPreacherX, ramen::kEggPreacherZ, tally.height, currentCameraFrame, aspect, marketProjection))
        drawNpc(ramen::kEggPreacherX, ramen::kEggPreacherZ, tally, npcTicks);
    }
    // False flag (Boss 2026-12-17): Silas Vane stands on the Elm
    // Park east edge after the opening four-egg order has resolved,
    // wide brim and satchel of clippings, watching the skies over
    // the ponds, visibly a person to talk to before he is an
    // accusation to hear.
    if (world.area == ramen::kFalseFlagArea && session.falseFlagPresent()) {
      const ramen::NpcLook vane{0.22f,0.26f,0.34f, 0.62f,0.18f,0.16f, 0.30f,0.24f,0.18f, 1.01f,0.f,
        ramen::NpcHeadwear::WideBrim,ramen::NpcFront::Scarf,ramen::NpcBack::Satchel};
      if (ramen::npcVisible(ramen::kFalseFlagX, ramen::kFalseFlagZ, vane.height, currentCameraFrame, aspect, marketProjection))
        drawNpc(ramen::kFalseFlagX, ramen::kFalseFlagZ, vane, npcTicks);
    }
    // Visionary (Boss 2026-12-17): Vera Lumen stands on the
    // Worcester Common south lawn after the opening four-egg order
    // has resolved, headband and satchel of clippings about great
    // minds, visibly a person to talk to before she is praise to
    // hear.
    if (world.area == ramen::kVisionaryArea && session.visionaryPresent()) {
      const ramen::NpcLook lumen{0.72f,0.55f,0.16f, 0.88f,0.84f,0.78f, 0.45f,0.30f,0.20f, 1.00f,0.f,
        ramen::NpcHeadwear::Headband,ramen::NpcFront::Scarf,ramen::NpcBack::Satchel};
      if (ramen::npcVisible(ramen::kVisionaryX, ramen::kVisionaryZ, lumen.height, currentCameraFrame, aspect, marketProjection))
        drawNpc(ramen::kVisionaryX, ramen::kVisionaryZ, lumen, npcTicks);
    }
    // Four chickens (Boss 2026-12-17): Marty Vale stands on
    // Norwich Street after at least four chickens are defeated,
    // cap and satchel of street word, visibly a person to talk to
    // before he is a celebration to hear.
    if (world.area == ramen::kFourChickensArea && session.fourChickensPresent()) {
      const ramen::NpcLook vale{0.18f,0.48f,0.30f, 0.92f,0.72f,0.20f, 0.62f,0.44f,0.32f, 1.02f,0.f,
        ramen::NpcHeadwear::Cap,ramen::NpcFront::None,ramen::NpcBack::Satchel};
      if (ramen::npcVisible(ramen::kFourChickensX, ramen::kFourChickensZ, vale.height, currentCameraFrame, aspect, marketProjection))
        drawNpc(ramen::kFourChickensX, ramen::kFourChickensZ, vale, npcTicks);
    }
    // Four lives (Boss 2026-12-17): Odell Fenn stands on
    // Shrewsbury Street after at least four chickens are defeated,
    // flat cap and notebook of tallies, visibly a person to talk
    // to before he is arithmetic to hear.
    if (world.area == ramen::kFourLivesArea && session.fourLivesPresent()) {
      const ramen::NpcLook fenn{0.30f,0.36f,0.30f, 0.78f,0.72f,0.62f, 0.24f,0.20f,0.16f, 0.99f,0.f,
        ramen::NpcHeadwear::FlatCap,ramen::NpcFront::Tie,ramen::NpcBack::Notebook};
      if (ramen::npcVisible(ramen::kFourLivesX, ramen::kFourLivesZ, fenn.height, currentCameraFrame, aspect, marketProjection))
        drawNpc(ramen::kFourLivesX, ramen::kFourLivesZ, fenn, npcTicks);
    }
    // Ajitama or death (Boss 2026-12-17): Marisol Vega stands on
    // Portland Street after at least four chickens are defeated,
    // headband and ladle of the abundance demand, visibly a person
    // to talk to before she is a declaration to hear.
    if (world.area == ramen::kAjitamaOrDeathArea && session.ajitamaOrDeathPresent()) {
      const ramen::NpcLook vega{0.66f,0.14f,0.18f, 0.95f,0.78f,0.30f, 0.16f,0.10f,0.08f, 1.01f,0.f,
        ramen::NpcHeadwear::Headband,ramen::NpcFront::Apron,ramen::NpcBack::Ladle};
      if (ramen::npcVisible(ramen::kAjitamaOrDeathX, ramen::kAjitamaOrDeathZ, vega.height, currentCameraFrame, aspect, marketProjection))
        drawNpc(ramen::kAjitamaOrDeathX, ramen::kAjitamaOrDeathZ, vega, npcTicks);
    }
    // Eight chickens (Boss 2026-12-17): Walter Pruitt stands in
    // the Canal District after at least eight chickens are
    // defeated, flat cap and notebook of tallies, visibly a
    // person to talk to before he is a reckoning to hear.
    if (world.area == ramen::kEightChickensArea && session.eightChickensPresent()) {
      const ramen::NpcLook pruitt{0.30f,0.32f,0.36f, 0.78f,0.76f,0.70f, 0.40f,0.30f,0.24f, 0.99f,0.f,
        ramen::NpcHeadwear::FlatCap,ramen::NpcFront::None,ramen::NpcBack::Notebook};
      if (ramen::npcVisible(ramen::kEightChickensX, ramen::kEightChickensZ, pruitt.height, currentCameraFrame, aspect, marketProjection))
        drawNpc(ramen::kEightChickensX, ramen::kEightChickensZ, pruitt, npcTicks);
    }
    // Story-quest NPC bodies (Boss 2026-12-15, mandatory-spine
    // subset): the engineers, debate teams, mathematician, and
    // student stand at counter-adjacent Market tables, always
    // present as people in the hall. One figure per body (the
    // plural givers read as their table's speaker). Looks are
    // distinct by shape and item, never hue alone: cap+notebook,
    // scarf+satchel, flat cap+notebook, headband+satchel.
    if (world.area == ramen::AreaId::Market) {
      static constexpr std::array<ramen::NpcLook,ramen::kStoryNpcBodyCount> kBodyLooks{{
        {0.16f,0.42f,0.48f, 0.85f,0.88f,0.90f, 0.18f,0.14f,0.10f, 1.00f,0.f,
          ramen::NpcHeadwear::Cap,ramen::NpcFront::None,ramen::NpcBack::Notebook}, // engineers
        {0.48f,0.16f,0.22f, 0.92f,0.85f,0.60f, 0.30f,0.20f,0.12f, 1.01f,0.f,
          ramen::NpcHeadwear::Hair,ramen::NpcFront::Scarf,ramen::NpcBack::Satchel}, // debate teams
        {0.38f,0.28f,0.48f, 0.80f,0.78f,0.72f, 0.55f,0.52f,0.50f, 0.97f,0.f,
          ramen::NpcHeadwear::FlatCap,ramen::NpcFront::Tie,ramen::NpcBack::Notebook}, // mathematician
        {0.78f,0.58f,0.16f, 0.30f,0.45f,0.62f, 0.12f,0.10f,0.10f, 0.95f,0.f,
          ramen::NpcHeadwear::Headband,ramen::NpcFront::None,ramen::NpcBack::Satchel}, // student
      }};
      for (int b = 0; b < ramen::kStoryNpcBodyCount; b++) {
        const auto& body = ramen::kStoryNpcBodies[static_cast<std::size_t>(b)];
        const auto& look = kBodyLooks[static_cast<std::size_t>(b)];
        if (ramen::npcVisible(body.x, body.z, look.height, currentCameraFrame, aspect, marketProjection))
          drawNpc(body.x, body.z, look, npcTicks);
      }
    }
  };
  const bool technocopia = world.area == ramen::AreaId::TechnocopiaLobby ||
                           world.area == ramen::AreaId::TechnocopiaResearch;
  if (technocopia) {
    // w14: interiors draw ONLY the cached Technocopia model, plus the
    // walk-up speakers (A11, per-frame, like outdoors). The district
    // floor boxes, the canal trace, the Kelley marker, the Copper
    // Spoon table, the details loop, the LOD boxes, and both gate
    // blocks are all skipped indoors. This is safe only because the
    // lobby / floor-6 shells provide their own floor
    // (technocopiaDetail::addInteriorShell: cementitious floor box).
    // drawRain already returns early indoors, so no rain change.
    // LIVING-WORCESTER-2 Phase 1: draw players and crew companions indoors in
    // Technocopia Lobby & Research (contact shadows + articulated walkers) so
    // the player can see themselves navigating the elevator and Floor 6 lab.
    driveTransitionPrefetch(presence);
    drawAreaScene(presence);
    drawWalkups();
    // The pressure suit (pressure_suit.h): Marguerite's sewing bench in
    // the back-left corner of floor 6. The bench and the treadle machine
    // are always there; Marguerite sits at it 6 to 11 PM. During the
    // pressure test a gauge stands on the bench: a dark dial strip, the
    // green band for the current hold and the needle, driven by the same
    // needle function the press reads, so what you see is what counts.
    if (world.area == ramen::AreaId::TechnocopiaResearch &&
        ramen::npcVisible(ramen::kGearBenchX, ramen::kGearBenchZ, 1.4f, currentCameraFrame, aspect, marketProjection)) {
      const float bx = ramen::kGearBenchX, bz = ramen::kGearBenchZ;
      contactShadow(bx, bz, 0.52f, 0.30f);
      box(bx, 0.72f, bz, 0.50f, 0.03f, 0.28f, 0.58f, 0.44f, 0.30f);                    // bench top
      box(bx - 0.44f, 0.36f, bz, 0.03f, 0.36f, 0.24f, 0.40f, 0.30f, 0.20f);            // legs
      box(bx + 0.44f, 0.36f, bz, 0.03f, 0.36f, 0.24f, 0.40f, 0.30f, 0.20f);
      box(bx, 0.10f, bz - 0.10f, 0.24f, 0.02f, 0.10f, 0.22f, 0.22f, 0.24f);            // treadle
      box(bx - 0.12f, 0.86f, bz, 0.18f, 0.11f, 0.08f, 0.12f, 0.12f, 0.13f);            // machine body
      box(bx - 0.26f, 0.96f, bz, 0.04f, 0.08f, 0.08f, 0.12f, 0.12f, 0.13f);            // machine arm
      box(bx + 0.26f, 0.76f, bz + 0.06f, 0.12f, 0.02f, 0.12f, 0.70f, 0.66f, 0.56f);    // folded cloth
      if (session.gear.sewn) box(bx + 0.26f, 0.80f, bz + 0.06f, 0.10f, 0.02f, 0.10f, 0.42f, 0.46f, 0.36f); // a suit, folded
      if (session.gearTest.active) {
        const auto band = session.gearTest.band();
        const float gx = bx + 0.10f, gy = 1.14f, gz = bz - 0.16f, half = 0.42f;
        const auto at = [&](int v) { return gx - half + 2.f * half * static_cast<float>(v) / 100.f; };
        box(gx, gy - 0.20f, gz, 0.02f, 0.20f, 0.02f, 0.30f, 0.30f, 0.32f);              // gauge post
        box(gx, gy, gz, half + 0.03f, 0.07f, 0.012f, 0.10f, 0.10f, 0.11f);             // dial strip
        box((at(band.lo) + at(band.hi)) * 0.5f, gy, gz - 0.014f, (at(band.hi) - at(band.lo)) * 0.5f, 0.06f, 0.004f, 0.26f, 0.80f, 0.36f); // green
        box(at(session.gearTest.needle()), gy, gz - 0.022f, 0.012f, 0.085f, 0.004f, 0.96f, 0.30f, 0.22f); // needle
        for (int h = 0; h < ramen::kGearTestHits; ++h)                                    // holds so far
          box(gx - 0.10f + 0.10f * static_cast<float>(h), gy + 0.13f, gz, 0.03f, 0.03f, 0.01f,
              h < session.gearTest.hits ? 0.26f : 0.30f, h < session.gearTest.hits ? 0.80f : 0.30f, h < session.gearTest.hits ? 0.36f : 0.32f);
      }
      if (ramen::gearOpen(session.clock.hour()))
        drawNpc(ramen::kGearMargueriteX - 0.30f, ramen::kGearMargueriteZ + 0.10f, ramen::kGearMargueriteLook, npcTicks);
      else
        box(bx - 0.12f, 0.90f, bz, 0.22f, 0.16f, 0.12f, 0.76f, 0.74f, 0.70f);           // dust cover
    }
    for(unsigned i=0;i<12;i++) if(presence&(1u<<i)) {
      contactShadow(world.walkers[i].x,world.walkers[i].z,.31f,.24f,.22f);
    }
    for (int i = 0; i < 12; i++) if ((presence & (1u << i)) != 0) {
      const auto& p = world.walkers[static_cast<std::size_t>(i)];
      drawWalker(i,p.x,p.z,npcTicks,world.walkCycles[static_cast<std::size_t>(i)]);
      if (session.streetPets.playerIsPetting(i)) {
        const float bob = 0.08f * std::sin(static_cast<float>(npcTicks) * 0.28f);
        box(p.x + 0.28f, 1.32f + bob, p.z, 0.14f, 0.14f, 0.14f, 1.00f, 0.45f, 0.58f);
      }
    }
  } else {
    // Seamless neighbours (Stream 2): the current area plus each loaded
    // adjacent area, tiled edge-to-edge at areaNeighborOffset so the
    // street continues past the gate instead of ending in void. Only the
    // generic ground is drawn for a neighbour: its floor, scene, vista,
    // district marks, detail props and Low boxes, plus the neighbour's
    // return-gate arch across the seam. The Market/Canal dressing, the
    // Convergence disc, NPCs, pedestrians and players stay current-area
    // only, so no resident is ever duplicated onto the next street.
    driveTransitionPrefetch(presence);
    // Gate arch, one shape for every gate (gate audit 2026-12-08):
    // plate, posts, lintel, pale path continuing through, three
    // chevron steps pointing the way through, and the guarded
    // barrier when shut. Shape and position, never colour alone.
    // Drawn for the current area's gates and for each neighbour's
    // return gate across the seam, so a passage reads as a passage
    // from both sides before crossing, not only after.
    // Stone arch (Boss photos 2026-12-10): the old saturated cyan
    // (east/west) and amber (north/south) read as big flat placeholder
    // blocks. The arch is warm stone now (live lighter, idle dimmer),
    // the threshold slab pale stone, the chevrons the wayfinding cue.
    // A tour-locked gate draws the barrier bars too: the stay used to
    // leave an open-looking arch over a crossing that did nothing.
    const auto drawGateArch = [&](int side, float cx, float cz, bool live, bool guarded, bool stayLocked) {
      const bool cross = side == -2 || side == 2;
      const float dir = (side == -1 || side == 2) ? -1.f : 1.f;
      const auto mat = ramen::gateArchDraw(live, guarded, stayLocked);
      const float r = mat.postR, g = mat.postG, b = mat.postB;
      if (!cross) {
        box(cx, .025f, cz, .8f, .025f, 1.4f, mat.plateR, mat.plateG, mat.plateB);
        box(cx, .8f, cz - 1.35f, .14f, .8f, .14f, r, g, b);
        box(cx, .8f, cz + 1.35f, .14f, .8f, .14f, r, g, b);
        box(cx, 1.72f, cz, .16f, .14f, 1.5f, r, g, b); // lintel
        box(cx + dir * 1.7f, .02f, cz, 1.7f, .02f, .65f, .78f, .74f, .66f); // path beyond
        for (int c = 0; c < 3; c++)
          box(cx + dir * (.55f + .45f * c), .045f, cz, .16f, .03f, .5f - .13f * c, .95f, .92f, .8f); // chevrons
        if (mat.barrier) {
          box(cx, 1.f, cz, .12f, .12f, .9f, .25f, .25f, .28f);
          box(cx, .5f, cz, .12f, .5f, .12f, .25f, .25f, .28f);
          box(cx, .12f, cz, .12f, .12f, .9f, .25f, .25f, .28f);
        }
      } else {
        box(cx, .025f, cz, 1.4f, .025f, .8f, mat.plateR, mat.plateG, mat.plateB);
        box(cx - 1.35f, .8f, cz, .14f, .8f, .14f, r, g, b);
        box(cx + 1.35f, .8f, cz, .14f, .8f, .14f, r, g, b);
        box(cx, 1.72f, cz, 1.5f, .14f, .16f, r, g, b); // lintel
        box(cx, .02f, cz + dir * 1.7f, .65f, .02f, 1.7f, .78f, .74f, .66f); // path beyond
        for (int c = 0; c < 3; c++)
          box(cx, .045f, cz + dir * (.55f + .45f * c), .5f - .13f * c, .03f, .16f, .95f, .92f, .8f); // chevrons
        if (mat.barrier) {
          box(cx, 1.f, cz, side == -2 ? 1.3f : .9f, .12f, .12f, .25f, .25f, .28f);
          box(cx, .5f, cz, .12f, .5f, .12f, .25f, .25f, .28f);
          box(cx, .12f, cz, side == -2 ? 1.3f : .9f, .12f, .12f, .25f, .25f, .28f);
        }
      }
    };
    {
      const auto& areaDef = ramen::kAreas[static_cast<std::size_t>(world.area)];
      const ramen::AreaId neighbours[4] = {areaDef.west, areaDef.east, areaDef.south, areaDef.north};
      for (const auto neighbour : neighbours) {
        if (neighbour == ramen::AreaId::Count) continue;
        const int nbase = static_cast<int>(neighbour) * 4;
        bool loaded = false;
        for (int k = 0; k < 4; k++) if (world.lod[static_cast<std::size_t>(nbase + k)] != ramen::WorldLod::Unloaded) { loaded = true; break; }
        if (!loaded) continue;
        const auto off = ramen::areaNeighborOffset(world.area, neighbour);
        const float ox = off.first, oz = off.second;
        const auto nlook = ramen::districtLook(neighbour);
        box(ox, -.22f, oz, 8, .2f, 10.78f, nlook.groundR, nlook.groundG, nlook.groundB);
        box(ox, -.01f, 4.44f + oz, 8, .004f, 6.34f, nlook.groundR - .08f * wet, nlook.groundG - .06f * wet, nlook.groundB - .03f * wet);
        drawAreaSceneAt(neighbour, ox, oz, wet);
        // Engine Round 1: at graphicsMode>=2 the vista rides inside
        // the district cache entry drawn above (or the fail-closed
        // fallback inside drawNeighborDistrict); below mode 2 it
        // draws per frame here, exactly as before.
        if(graphicsMode<2) {
          const auto vista = ramen::buildAreaVistaModel(neighbour);
          if (!vista.parts.empty()) drawModel(ramen::transformModel(vista, ox, 0.f, oz, 0.f));
        }
        for (int m = 0; m < nlook.count; m++) {
          const auto& mark = nlook.marks[static_cast<std::size_t>(m)];
          box(mark.x + ox, mark.y, mark.z + oz, mark.sx, mark.sy, mark.sz, mark.r, mark.g, mark.b);
        }
        for (const auto& slot : world.details)
          if (slot.chunk / 4 == static_cast<int>(neighbour))
            for (int i = 0; i < slot.count; i++) {
              const auto& p = slot.props[static_cast<std::size_t>(i)];
              box(p.x + ox, p.y, p.z + oz, p.sx, p.sy, p.sz, p.r, p.g, p.b);
            }
        for (int id = nbase; id < nbase + 4; id++)
          if (world.lod[static_cast<std::size_t>(id)] == ramen::WorldLod::Low)
            box(ramen::DistrictWorld::chunkX(id) + ox, .9f, ramen::DistrictWorld::buildingZ(id) + oz, 2.1f, .9f, .7f, nlook.facadeR, nlook.facadeG, nlook.facadeB);
        // The neighbour's return gate, across the seam: the arch the
        // party will arrive under, barrier included when its guard
        // lives, so the passage reads from this side too.
        {
          const auto& ndef = ramen::kAreas[static_cast<std::size_t>(neighbour)];
          const int opp = neighbour == areaDef.west ? 1 : neighbour == areaDef.east ? -1 : neighbour == areaDef.south ? 2 : -2;
          const float gx = opp == -1 ? ndef.westGateX : opp == 1 ? ndef.eastGateX : 0.f;
          const float gz = opp == -2 ? ndef.southGateZ : opp == 2 ? ndef.northGateZ : 0.f;
          drawGateArch(opp, gx + ox, gz + oz, false,
                       ramen::livingGateGuard(neighbour, opp, session.bossProgress) != ramen::BossId::Count,
                       false); // entering is never stay-blocked
        }
      }
    }
    box(0, -.22f, 0, 8, .2f, 10.78f, look.groundR, look.groundG, look.groundB);
    box(0, -.01f, 4.44f, 8, .004f, 6.34f, look.groundR - .08f * wet, look.groundG - .06f * wet, look.groundB - .03f * wet);
    if (world.area == ramen::AreaId::QuinsigamondLake) {
      // w13 lake-first: intentionally empty. This branch
      // exists so the generic non-Market dressing below does NOT run on
      // the lake. Do not delete it as dead code and do not move the
      // Market if above it. The lake scene is drawn by the single
      // drawAreaScene() dispatch below.
    } else if (world.area == ramen::AreaId::Market) {
      // Original courtyard scale and customer/cat location, simplified walk-mode furniture.
      box(0, .3f, -11.28f, 8, .3f, .12f, .19f, .25f, .29f);
      box(ramen::kMarketCounterBody.x, ramen::kMarketCounterBody.y, ramen::kMarketCounterBody.z, ramen::kMarketCounterBody.hx, ramen::kMarketCounterBody.hy, ramen::kMarketCounterBody.hz, .36f, .2f, .11f);
      box(ramen::kMarketCounterTop.x, ramen::kMarketCounterTop.y, ramen::kMarketCounterTop.z, ramen::kMarketCounterTop.hx, ramen::kMarketCounterTop.hy, ramen::kMarketCounterTop.hz, .82f, .66f, .42f);
      drawCustomer();
    } else if (world.area == ramen::AreaId::Canal) {
      // Copper Spoon belongs to the Canal link only. Other districts keep their own landmarks.
      box(-3, .45f, 2.2f, 1.15f, .08f, .45f, .38f, .24f, .16f);
      box(-3, 1.9f, 2.5f, 1.45f, .08f, .9f, .35f, .28f, .22f);
      for (int person = 0; person < 2; person++) {
        const float x = -3.55f + 1.1f * static_cast<float>(person);
        box(x, .8f, 2.8f, .23f, .4f, .2f, person ? .6f : .2f, .28f, person ? .48f : .65f);
        box(x, 1.4f, 2.8f, .2f, .22f, .2f, .78f, .62f, .48f);
        box(x, .59f, 2.1f, .18f, .07f, .18f, .92f, .85f, .62f);
      }
      if (session.winter.progress.stage >= 3) {
        const auto& cat = session.winter.stray;
        const float x = -3.f + cat.offsetX(session.catWeather()), z = 3.1f + cat.offsetZ(session.catWeather());
        box(x, .22f, z, .24f, .18f, .15f, .6f, .55f, .45f);
        box(x + .2f, .43f, z, .14f, .14f, .13f, .6f, .55f, .45f);
        box(x + .15f, .6f, z, .04f, .07f, .07f, .6f, .55f, .45f);
        box(x + .27f, .6f, z, .04f, .07f, .07f, .6f, .55f, .45f);
      }
    }
    // Single per-area scene dispatch, before the details loop.
    // Covers Canal, Kelley, Common, Portland, Southbridge, Norwich,
    // and Lake; no-op in the Market. At graphicsMode>=2 the district
    // entry draws the current role (scene plus vista resident); the
    // separate vista draw below then runs only on the fallback path.
    const bool sceneResident = drawAreaScene(presence);
    // w16 vistas (e01 dedupe applied): after the scene, before the details loop.
    // Areas with no vista return an empty model and draw nothing.
    // Portland draws only the w11 Union Station vista (180 tris,
    // inside the Portland scene); the w16 Union copy was dropped at
    // integration (e01: duplicate, wrong side, plainer model).
    if (!sceneResident) {
      const auto vista = ramen::buildAreaVistaModel(world.area);
      if (!vista.parts.empty()) drawModel(vista);
    }
    // Per-area district marks (PR #3 districtLook). These replace the
    // old generic dressing (blue strip, canal trace, Kelley marker),
    // which drew the same landmarks in every area. The Canal keeps
    // only its tan south-edge strip here: the two blue canal-trace
    // marks were removed (D7 resolved) because the Canal scene inlay
    // now carries the buried canal trace, and the old marks overlapped
    // it at (0,-2) and (2.4,-2).
    for (int m = 0; m < look.count; m++) {
      const auto& mark = look.marks[static_cast<std::size_t>(m)];
      box(mark.x, mark.y, mark.z, mark.sx, mark.sy, mark.sz, mark.r, mark.g, mark.b);
    }
    // Area-edge representation (audit remainder, 2026-12-09): the
    // walk bounds read in-world (storefronts, canal/shore rail,
    // hedge, fence) with gaps only at gate mouths, instead of
    // invisible stops. Current area only; a neighbour's seam edge is
    // the same line from the other side and drawing both would
    // double it. Shape/height/repetition carry the read, never
    // colour alone. Box count pinned host-side (areaEdgeBoxCount).
    {
      const auto drawEdgeSegment = [&](const ramen::AreaEdgeSegment& s) {
        const bool alongZ = s.hz > s.hx;
        switch (s.kind) {
          case ramen::AreaEdgeKind::Storefront:
            box(s.x, 1.1f, s.z, s.hx, 1.1f, s.hz, look.facadeR, look.facadeG, look.facadeB);
            box(s.x, 2.28f, s.z, s.hx + 0.06f, 0.08f, s.hz + 0.06f, look.facadeR * 0.7f, look.facadeG * 0.7f, look.facadeB * 0.7f);
            break;
          case ramen::AreaEdgeKind::Hedge: {
            const auto pal = ramen::areaEdgePalette(s.kind);
            box(s.x, 0.45f, s.z, s.hx + 0.1f, 0.45f, s.hz + 0.1f, pal.bodyR, pal.bodyG, pal.bodyB);
            box(s.x, 0.95f, s.z, s.hx, 0.08f, s.hz, pal.topR, pal.topG, pal.topB);
            break;
          }
          case ramen::AreaEdgeKind::Fence:
          case ramen::AreaEdgeKind::CanalRail:
          case ramen::AreaEdgeKind::ShoreRail: {
            const auto pal = ramen::areaEdgePalette(s.kind);
            const float r = pal.bodyR;
            const float g = pal.bodyG;
            const float b = pal.bodyB;
            box(s.x, 0.72f, s.z, s.hx, 0.07f, s.hz, r, g, b); // top rail
            box(s.x, 0.36f, s.z, s.hx, 0.05f, s.hz, r, g, b); // mid rail
            const int posts = ramen::areaEdgePostCount(s);
            const float length = 2.f * (alongZ ? s.hz : s.hx);
            for (int p = 0; p < posts; p++) {
              const float off = posts > 1 ? -length / 2.f + length * float(p) / float(posts - 1) : 0.f;
              box(s.x + (alongZ ? 0.f : off), 0.45f, s.z + (alongZ ? off : 0.f),
                  0.09f, 0.45f, 0.09f, r * 0.85f, g * 0.85f, b * 0.85f);
            }
            break;
          }
        }
      };
      const auto edgeSegs = ramen::areaEdgeSegments(world.area);
      for (int s = 0; s < edgeSegs.count; s++)
        drawEdgeSegment(edgeSegs.segments[static_cast<std::size_t>(s)]);
      // Elm Park pond rims: deep water reads as edged water, with a
      // gap where the footbridge lands.
      if (world.area == ramen::AreaId::ElmPark) {
        const auto rim = ramen::pondRimSegments();
        for (int s = 0; s < rim.count; s++) {
          const auto& g = rim.segments[static_cast<std::size_t>(s)];
          box(g.x, 0.14f, g.z, g.hx, 0.14f, g.hz, ramen::kPondRimColor[0], ramen::kPondRimColor[1], ramen::kPondRimColor[2]);
        }
      }
    }
    // Detail props and Low boxes for the current area only: a neighbour's
    // slots and chunks are drawn at its offset in the block above, never
    // at area-local coordinates on top of this area.
    for (const auto& slot : world.details)
      if (slot.chunk / 4 == static_cast<int>(world.area))
        for (int i = 0; i < slot.count; i++) {
          const auto& p = slot.props[static_cast<std::size_t>(i)];
          box(p.x, p.y, p.z, p.sx, p.sy, p.sz, p.r, p.g, p.b);
        }
    for (int id = static_cast<int>(world.area) * 4; id < static_cast<int>(world.area) * 4 + ramen::kChunksPerArea; id++)
      if (world.lod[static_cast<std::size_t>(id)] == ramen::WorldLod::Low)
        box(ramen::DistrictWorld::chunkX(id), .9f, ramen::DistrictWorld::buildingZ(id), 2.1f, .9f, .7f, look.facadeR, look.facadeG, look.facadeB);
    // Every street gate when it exists; interiors have none. One
    // arch shape for all four sides (drawGateArch above), live
    // colour when any present player stands in the disc, barrier
    // when guarded: the same bits the travel block reads.
    {
      const auto& areaDef = ramen::kAreas[static_cast<std::size_t>(world.area)];
      const struct { int side; ramen::AreaId dest; float cx, cz; } gates[4] = {
        {-1, areaDef.west, areaDef.westGateX, 0.f}, {1, areaDef.east, areaDef.eastGateX, 0.f},
        {-2, areaDef.south, 0.f, areaDef.southGateZ}, {2, areaDef.north, 0.f, areaDef.northGateZ}};
      for (const auto& gt : gates) {
        if (gt.dest == ramen::AreaId::Count) continue;
        bool live = false;
        for (unsigned i = 0; i < 12; i++) if ((presence & (1u << i)) != 0 && world.gateSide(i) == gt.side) live = true;
        drawGateArch(gt.side, gt.cx, gt.cz, live, world.gateGuarded(gt.side), !session.stayInAreaReason().empty());
      }
    }
    // w10 one-slot alternative: the Convergence disc, after
    // the cross-street gates per the w10 anchor. Per-frame drawModel,
    // NOT cached: it is 264 tris, it appears only once the Convergence
    // is earned, and it must not consume a cache slot. Gate:
    // convergenceAvailable(...) (fourteen seals + Golden defeated +
    // Domain still locked) OR session.convergence.complete (the ritual
    // is done, so convergenceAvailable goes false but the disc stays).
    // Rejected: gating on complete alone, which would hide the disc
    // during the very ritual it marks. Rejected: the w10 two-slot
    // variant (models A/B in slots 0 and 1); the coordinator chose the
    // one-slot merged buildCommonSceneModel, and slot 1 is the wet hall.
    if (world.area == ramen::AreaId::WorcesterCommon &&
        (ramen::convergenceAvailable(session.bossProgress, session.domain) ||
         session.convergence.complete)) {
      static const ramen::Model disc = ramen::buildCommonConvergenceDisc(true);
      drawModel(disc);
    }
    // Day 3 G11: boss-spot floor discs. One flat disc at each trigger
    // centre in the current area. Feel Alive A20: the challengeable /
    // beaten distinction is SHAPE, never hue alone (red-green
    // color-vision limits): a challengeable spot is one filled plate,
    // a beaten spot is a hollow frame with the same 1.2x1.2 outer
    // footprint (bossDiscBoxes). The red/green colors stay as
    // redundant coding, so the two surfaces agree with the map. The
    // Golden rematch disc shows only while the rematch is available
    // and stays a filled plate: the rematch can always be fought
    // again. Positions come from bossSpotPosition, the same
    // constants the near* triggers use. C2 spoiler gating: undiscovered
    // spots show no disc (the map discovery gate); the guide gates its
    // challenge lines the same way. Same plate height as the gate
    // plates. NOT host-compiled: NEEDS ANDROID BUILD + DEVICE CHECK.
    // Boss shop counters (host-testing audit 2026-12-09): every boss
    // spot carries a counter collider at its centre (kPropColliders),
    // so the counter itself is drawn at every spot, discovered or
    // not: the shop building is visible, only the boss name/disc is
    // spoiler-gated. Without this, 12 spot colliders were invisible
    // walls. Counter body, top, corner posts, and awning: shape and
    // position, never colour alone. NOT host-compiled: NEEDS ANDROID
    // BUILD + DEVICE CHECK.
    for (int bidx = 0; bidx < ramen::kBossCount; bidx++) {
      const auto bid = static_cast<ramen::BossId>(bidx);
      const auto spotArea = bid == ramen::BossId::GoldenChicken ? ramen::AreaId::Market : ramen::bossMapArea(bid);
      if (spotArea != world.area) continue;
      float sx = 0, sz = 0;
      if (!ramen::bossSpotPosition(bid, sx, sz)) continue;
      box(sx, .3f, sz, .45f, .3f, .45f, .36f, .2f, .11f); // counter body
      box(sx, .65f, sz, .55f, .05f, .55f, .82f, .66f, .42f); // counter top
      for (float px : {-0.5f, 0.5f}) for (float pz : {-0.5f, 0.5f})
        box(sx + px, 1.1f, sz + pz, .05f, .55f, .05f, .25f, .16f, .1f); // awning posts
      box(sx, 1.7f, sz, .62f, .05f, .62f, .72f, .22f, .16f); // awning
    }
    // Living Worcester Phase D entrance frames: the visible door at
    // the functional trigger (posts, lintel, sign, menu board,
    // threshold, family accent) from the venue registry, drawn for
    // every venue without a scene-modelled entrance. Shape and
    // position, never colour alone; the building is visible before
    // discovery, only the name is spoiler-gated (C2). Citywide
    // since Phase D2. NOT host-compiled: NEEDS ANDROID BUILD +
    // DEVICE CHECK.
    {
      for (const auto& v : ramen::kVenueRegistry) {
        if (v.area != world.area) continue;
        const auto frame = ramen::venueEntranceBoxes(v);
        for (int i = 0; i < frame.count; i++) {
          const auto& b = frame.boxes[static_cast<std::size_t>(i)];
          box(b.x, b.y, b.z, b.hx, b.hy, b.hz, b.r, b.g, b.b);
        }
      }
    }
    for (int bidx = 0; bidx < ramen::kBossCount; bidx++) {
      const auto bid = static_cast<ramen::BossId>(bidx);
      const auto spotArea = bid == ramen::BossId::GoldenChicken ? ramen::AreaId::Market : ramen::bossMapArea(bid);
      if (spotArea != world.area) continue;
      float sx = 0, sz = 0;
      if (!ramen::bossSpotPosition(bid, sx, sz)) continue;
      if (bid == ramen::BossId::GoldenChicken && !ramen::goldenRematchAvailable(session.bossProgress)) continue;
      // C2: no disc for an undiscovered boss spot.
      if (bid != ramen::BossId::GoldenChicken && !session.bossProgress.bosses[static_cast<std::size_t>(bidx)].discovered) continue;
      const bool beaten = bid != ramen::BossId::GoldenChicken && session.bossProgress.bosses[static_cast<std::size_t>(bidx)].defeated;
      const auto disc = ramen::bossDiscBoxes(beaten);
      for (int d = 0; d < disc.count; d++) {
        const auto& b = disc.boxes[static_cast<std::size_t>(d)];
        box(sx + b.dx, .025f, sz + b.dz, 2.f * b.hx, .025f, 2.f * b.hz, beaten ? .3f : .9f, beaten ? .9f : .17f, .3f);
      }
    }
    // People who live in this district. The same porter is not copied onto every street.
    // Every NPC is an articulated model (npc_models.h) at the playable
    // character's detail level, not a flat box figure: tapered torso,
    // spherical head, legs, arms, apron or scarf or tie, headwear, and
    // a back item. Body colours are the old kResident / kLocal tints,
    // now carried in the look table.
    for (int i = 0; i < ramen::kNpcCount; i++) if (session.npcs.present(static_cast<ramen::NpcId>(i))) {
      const auto& def = ramen::npcDef(static_cast<ramen::NpcId>(i));
      const auto off = session.npcSeparationOffset(ramen::kSeparationRosterBase + i);
      if (static_cast<ramen::NpcId>(i) == ramen::NpcId::EstablishedCouple) {
        const auto anaLook = ramen::npcLook(static_cast<ramen::NpcId>(i));
        const auto benLook = ramen::couplePartnerLook();
        if (ramen::npcVisible(def.x - .35f + off.dx, def.z + off.dz, anaLook.height, currentCameraFrame, aspect, marketProjection)) drawNpc(def.x - .35f + off.dx, def.z + off.dz, anaLook, npcTicks);
        if (ramen::npcVisible(def.x + .35f + off.dx, def.z + off.dz, benLook.height, currentCameraFrame, aspect, marketProjection)) drawNpc(def.x + .35f + off.dx, def.z + off.dz, benLook, npcTicks);
      } else {
        const auto look = ramen::npcLook(static_cast<ramen::NpcId>(i));
        if (ramen::npcVisible(def.x + off.dx, def.z + off.dz, look.height, currentCameraFrame, aspect, marketProjection)) drawNpc(def.x + off.dx, def.z + off.dz, look, npcTicks);
      }
    }
    for (int i = 0; i < ramen::kSouthbridgeNpcCount; i++) if (session.southbridgeNpcs.present(static_cast<ramen::SouthbridgeNpcId>(i))) {
      const auto& def = ramen::southbridgeNpcDef(static_cast<ramen::SouthbridgeNpcId>(i));
      const auto off = session.npcSeparationOffset(ramen::kSeparationSouthbridgeBase + i);
      const auto look = ramen::southbridgeNpcLook(static_cast<ramen::SouthbridgeNpcId>(i));
      if (ramen::npcVisible(def.x + off.dx, def.z + off.dz, look.height, currentCameraFrame, aspect, marketProjection)) drawNpc(def.x + off.dx, def.z + off.dz, look, npcTicks);
    }
    // Feel Alive A11: walk-up speakers, always present (no schedule),
    // drawn from the same spot table the routing branch talks to.
    drawWalkups();
    // LIVING-WORCESTER-2 Phase 5: Wave 2 Elm Park & Shrewsbury Street residents
    for (int wi = 0; wi < ramen::kWave2ResidentCount; ++wi) {
      const auto& r = ramen::kWave2Residents[static_cast<std::size_t>(wi)];
      if (r.area != world.area) continue;
      if (ramen::npcVisible(r.x, r.z, r.look.height, currentCameraFrame, aspect, marketProjection)) {
        drawNpc(r.x, r.z, r.look, npcTicks);
      }
    }
    // City Pantry: each vendor's stall is always there (cart, awning
    // in the vendor's colour, a sign board); the vendor stands beside
    // it only while open (their hours, or the rain for Hollis), with a
    // lit lantern on the awning. Closed reads as an empty, unlit stall.
    for (int pv = 0; pv < ramen::kPantryVendorCount; ++pv) {
      const auto& v = ramen::kPantryVendors[static_cast<std::size_t>(pv)];
      if (v.area != world.area) continue;
      const bool open = session.pantryOpen(pv);
      const float cx = v.x + 0.85f, cz = v.z;
      if (!ramen::npcVisible(cx, cz, 1.4f, currentCameraFrame, aspect, marketProjection)) continue;
      contactShadow(cx, cz, .62f, .40f);
      box(cx, 0.36f, cz, 0.50f, 0.36f, 0.30f, 0.42f, 0.30f, 0.20f);                 // cart body
      box(cx - 0.44f, 0.78f, cz - 0.24f, 0.04f, 0.42f, 0.04f, 0.30f, 0.22f, 0.16f); // awning posts
      box(cx + 0.44f, 0.78f, cz - 0.24f, 0.04f, 0.42f, 0.04f, 0.30f, 0.22f, 0.16f);
      box(cx, 1.22f, cz, 0.60f, 0.05f, 0.40f, v.stallR, v.stallG, v.stallB);       // awning
      box(cx, 0.48f, cz + 0.31f, 0.30f, 0.14f, 0.01f, 0.86f, 0.82f, 0.70f);         // sign board
      if (open) {
        const float glow = 0.85f + 0.15f * std::sin(static_cast<float>(npcTicks) * 0.08f);
        box(cx + 0.50f, 1.08f, cz + 0.30f, 0.06f, 0.08f, 0.06f, 0.98f * glow, 0.78f * glow, 0.32f * glow);
        if (ramen::npcVisible(v.x, v.z, v.look.height, currentCameraFrame, aspect, marketProjection)) drawNpc(v.x, v.z, v.look, npcTicks);
        // The Last Noodle: 3D woven sample basket + golden noodle skeins + floating quest diamond when a sample is due here
        if (ramen::noodleSampleForVendor(session.quests, pv) >= 0) {
          const float bob = 0.08f * std::sin(static_cast<float>(npcTicks) * 0.12f);
          box(cx - 0.36f, 0.78f, cz + 0.18f, 0.16f, 0.07f, 0.14f, 0.68f, 0.50f, 0.28f); // bamboo sample basket
          box(cx - 0.36f, 0.87f, cz + 0.18f, 0.12f, 0.04f, 0.10f, 0.98f, 0.86f, 0.42f); // golden noodle skein
          box(cx - 0.36f, 1.68f + bob, cz + 0.18f, 0.09f, 0.13f, 0.09f, 1.0f, 0.82f * glow, 0.22f); // quest beacon
        }
      }
    }
    // The Sunday Hall (sunday_hall.h): Mo's folding table and sandwich
    // board are always on the sidewalk; on a Sunday from 9 to 4 Mo
    // stands behind the table, a string of bulbs is lit, and the five
    // junk boxes sit out on blankets. Low dressing, walk-through like
    // the pantry carts.
    if (world.area == ramen::AreaId::SouthbridgeStreet) {
      const bool hallOpen = session.sundayHallOpenNow();
      const float mx = ramen::kSundayHallMoX, mz = ramen::kSundayHallMoZ - 0.55f;
      if (ramen::npcVisible(mx, mz, 1.6f, currentCameraFrame, aspect, marketProjection)) {
        contactShadow(mx, mz, .60f, .34f);
        box(mx, 0.70f, mz, 0.62f, 0.03f, 0.30f, 0.62f, 0.56f, 0.46f);                 // folding table top
        box(mx - 0.54f, 0.34f, mz, 0.03f, 0.34f, 0.26f, 0.30f, 0.30f, 0.32f);         // table legs
        box(mx + 0.54f, 0.34f, mz, 0.03f, 0.34f, 0.26f, 0.30f, 0.30f, 0.32f);
        box(mx + 0.86f, 0.42f, mz + 0.62f, 0.24f, 0.42f, 0.04f, 0.18f, 0.20f, 0.20f);  // sandwich board (chalk)
        box(mx + 0.86f, 0.56f, mz + 0.67f, 0.18f, 0.20f, 0.005f, 0.86f, 0.86f, 0.80f); // chalk lettering
        if (hallOpen) {
          const float glow = 0.85f + 0.15f * std::sin(static_cast<float>(npcTicks) * 0.06f);
          for (int bl = 0; bl < 5; ++bl) box(mx - 0.60f + 0.30f * static_cast<float>(bl), 1.55f, mz - 0.20f, 0.04f, 0.05f, 0.04f, 0.98f * glow, 0.86f * glow, 0.50f * glow); // bulbs
          box(mx, 1.60f, mz - 0.20f, 0.66f, 0.01f, 0.01f, 0.16f, 0.16f, 0.16f);        // bulb wire
          box(mx - 0.30f, 0.78f, mz, 0.08f, 0.05f, 0.08f, 0.74f, 0.62f, 0.30f);        // brass on the table
          box(mx + 0.22f, 0.80f, mz, 0.12f, 0.07f, 0.06f, 0.34f, 0.52f, 0.56f);        // a tin box
          if (ramen::npcVisible(ramen::kSundayHallMoX, ramen::kSundayHallMoZ, ramen::kSundayHallMoLook.height, currentCameraFrame, aspect, marketProjection))
            drawNpc(ramen::kSundayHallMoX, ramen::kSundayHallMoZ - 0.95f, ramen::kSundayHallMoLook, npcTicks);
        }
      }
      if (hallOpen) {
        for (const auto& hb : ramen::kSundayHallBoxes) {
          if (!ramen::npcVisible(hb.x, hb.z, 0.6f, currentCameraFrame, aspect, marketProjection)) continue;
          box(hb.x, 0.012f, hb.z, 0.46f, 0.012f, 0.36f, 0.56f, 0.20f, 0.18f);         // blanket
          box(hb.x - 0.12f, 0.14f, hb.z - 0.06f, 0.22f, 0.14f, 0.16f, hb.r, hb.g, hb.b); // the box
          box(hb.x + 0.24f, 0.05f, hb.z + 0.14f, 0.08f, 0.04f, 0.06f, 0.82f, 0.78f, 0.60f); // spilled junk
          box(hb.x + 0.18f, 0.04f, hb.z - 0.16f, 0.05f, 0.03f, 0.10f, 0.50f, 0.56f, 0.62f);
        }
      }
    }
    // The Ramen That Never Arrived (unclaimed_bowl.h): only the next
    // sighting on the courier's trail stands in the world, with a lit
    // lamp in its hours.
    if (ramen::bowlQuestLive(session.quests)) {
      const int bs = ramen::bowlSightingsFound(session.quests);
      if (bs < ramen::kBowlSightingCount) {
        const auto& d = ramen::kBowlSightings[static_cast<std::size_t>(bs)];
        if (d.area == world.area && ramen::npcVisible(d.x, d.z, 1.6f, currentCameraFrame, aspect, marketProjection)) {
          const bool open = ramen::bowlSightingOpen(d, session.clock.hour());
          contactShadow(d.x, d.z, .55f, .36f);
          if (bs == 0) {          // a bus shelter: two posts, a roof, a timetable
            box(d.x - 0.55f, 0.70f, d.z, 0.05f, 0.70f, 0.05f, 0.30f, 0.32f, 0.36f);
            box(d.x + 0.55f, 0.70f, d.z, 0.05f, 0.70f, 0.05f, 0.30f, 0.32f, 0.36f);
            box(d.x, 1.44f, d.z, 0.66f, 0.04f, 0.34f, d.r, d.g, d.b);
            box(d.x, 0.36f, d.z, 0.50f, 0.04f, 0.16f, 0.42f, 0.30f, 0.18f);
            box(d.x - 0.40f, 1.00f, d.z - 0.20f, 0.14f, 0.20f, 0.02f, 0.92f, 0.90f, 0.82f);
          } else if (bs == 1) {   // a bench with two takeout bowls
            box(d.x, 0.40f, d.z, 0.60f, 0.04f, 0.20f, d.r, d.g, d.b);
            box(d.x - 0.52f, 0.20f, d.z, 0.04f, 0.20f, 0.18f, 0.24f, 0.24f, 0.26f);
            box(d.x + 0.52f, 0.20f, d.z, 0.04f, 0.20f, 0.18f, 0.24f, 0.24f, 0.26f);
            box(d.x - 0.15f, 0.52f, d.z, 0.10f, 0.08f, 0.10f, 0.94f, 0.92f, 0.88f);
            box(d.x - 0.15f, 0.66f, d.z, 0.10f, 0.06f, 0.10f, 0.86f, 0.30f, 0.24f);
          } else {                // a tall chalk tally board
            box(d.x, 1.00f, d.z, 0.70f, 0.60f, 0.06f, d.r, d.g, d.b);
            box(d.x, 0.20f, d.z, 0.06f, 0.20f, 0.06f, 0.36f, 0.26f, 0.16f);
            for (int k = 0; k < 4; ++k) box(d.x - 0.45f + 0.30f * static_cast<float>(k), 1.10f, d.z + 0.07f, 0.10f, 0.02f, 0.01f, 0.92f, 0.92f, 0.90f);
          }
          if (open && bs != 1) {
            const float glow = 0.85f + 0.15f * std::sin(static_cast<float>(npcTicks) * 0.08f);
            box(d.x + 0.60f, 1.30f, d.z + 0.20f, 0.06f, 0.08f, 0.06f, 0.98f * glow, 0.78f * glow, 0.32f * glow);
          }
        }
      }
    }
    // The Great Chicken Sit-In (chicken_sitin.h): the protesters' ring
    // in front of the Market's counter, with signs on sticks, and the chicken
    // in the middle on its egg. While the eggs roll: a chalk lane for
    // each egg in play, the egg itself (wobbling at the ring edge before
    // it rolls), and a splat at the counter where one cracked. The ending
    // leaves its trace: the chicken alone, or a bigger crowd and more
    // chickens. Everything here is low and walkable.
    if (world.area == ramen::AreaId::Market) {
      const auto& sit = session.sitIn;
      const auto scene = ramen::sitInScene(session.quests, world.visits[0], sit.active);
      const float cx = ramen::kSitInX, cz = ramen::kSitInZ;
      if ((scene.protesters || scene.chickens > 0) && ramen::npcVisible(cx, cz, 1.4f, currentCameraFrame, aspect, marketProjection)) {
        if (scene.protesters) {
          static constexpr float kShirts[5][3] = {{0.78f, 0.24f, 0.20f}, {0.20f, 0.42f, 0.70f}, {0.90f, 0.70f, 0.18f}, {0.22f, 0.56f, 0.32f}, {0.56f, 0.30f, 0.62f}};
          static constexpr float kSkins[4][3] = {{0.86f, 0.68f, 0.52f}, {0.55f, 0.38f, 0.26f}, {0.36f, 0.24f, 0.16f}, {0.92f, 0.78f, 0.64f}};
          const int seats = scene.extraCrowd ? 10 : 6;
          const float ring = scene.extraCrowd ? 1.35f : ramen::kSitInRingRadius;
          for (int k = 0; k < seats; ++k) {
            const float a = 6.2831853f * (static_cast<float>(k) + 0.5f) / static_cast<float>(seats) + 0.3f;
            const float px = cx + std::cos(a) * ring, pz = cz + std::sin(a) * ring;
            const auto& sh = kShirts[k % 5];
            const auto& sk = kSkins[k % 4];
            contactShadow(px, pz, .24f, .20f, .18f);
            box(px, 0.10f, pz, 0.17f, 0.10f, 0.15f, 0.22f, 0.22f, 0.26f);                       // crossed legs
            box(px, 0.34f, pz, 0.13f, 0.15f, 0.10f, sh[0], sh[1], sh[2]);                       // torso
            box(px, 0.58f, pz, 0.08f, 0.08f, 0.08f, sk[0], sk[1], sk[2]);                       // head
            if (k % 2 == 0) {                                                                   // a sign on a stick
              const float sx = px + std::cos(a) * 0.20f, sz = pz + std::sin(a) * 0.20f;
              box(sx, 0.62f, sz, 0.02f, 0.32f, 0.02f, 0.52f, 0.38f, 0.22f);
              box(sx, 1.02f, sz, 0.26f, 0.14f, 0.02f, 0.95f, 0.94f, 0.88f);
              box(sx, 1.07f, sz - 0.021f, 0.20f, 0.025f, 0.004f, sh[0] * 0.6f, sh[1] * 0.6f, sh[2] * 0.6f);
              box(sx - 0.04f, 0.99f, sz - 0.021f, 0.15f, 0.020f, 0.004f, 0.20f, 0.20f, 0.22f);
            }
          }
        }
        // Which way the chicken faces: at the egg it is about to roll.
        float fx = 1.f, fz = 0.f;
        if (sit.active) for (const auto& e : sit.eggs) if (e.state == ramen::SitInEggState::Wobble) { fx = e.dirX; fz = e.dirZ; break; }
        for (int c = 0; c < scene.chickens; ++c) {
          const float a = 1.1f + 2.0943951f * static_cast<float>(c);
          const float hx = c == 0 ? cx : cx + std::cos(a) * 2.0f;
          const float hz = c == 0 ? cz : cz + std::sin(a) * 1.6f;
          const float bob = 0.015f * std::sin(static_cast<float>(npcTicks) * 0.11f + static_cast<float>(c));
          contactShadow(hx, hz, .22f, .16f, .2f);
          box(hx - fx * 0.04f, 0.22f + bob, hz - fz * 0.04f, 0.16f, 0.13f, 0.13f, 0.95f, 0.93f, 0.86f); // body
          box(hx - fx * 0.18f, 0.30f + bob, hz - fz * 0.18f, 0.05f, 0.09f, 0.09f, 0.90f, 0.88f, 0.80f); // tail
          box(hx + fx * 0.13f, 0.42f + bob, hz + fz * 0.13f, 0.07f, 0.08f, 0.07f, 0.95f, 0.93f, 0.86f); // head
          box(hx + fx * 0.13f, 0.52f + bob, hz + fz * 0.13f, 0.04f, 0.03f, 0.04f, 0.86f, 0.16f, 0.14f); // comb
          box(hx + fx * 0.21f, 0.41f + bob, hz + fz * 0.21f, 0.03f, 0.02f, 0.03f, 0.96f, 0.62f, 0.14f); // beak
          box(hx, 0.05f, hz - 0.05f, 0.015f, 0.05f, 0.015f, 0.96f, 0.62f, 0.14f);
          box(hx, 0.05f, hz + 0.05f, 0.015f, 0.05f, 0.015f, 0.96f, 0.62f, 0.14f);
          if (!sit.active) box(hx - 0.10f, 0.06f, hz + 0.15f, 0.05f, 0.06f, 0.05f, 0.96f, 0.92f, 0.82f); // the egg nobody can place
        }
      }
      if (sit.active) {
        for (const auto& e : sit.eggs) {
          if (e.state == ramen::SitInEggState::Waiting || e.state == ramen::SitInEggState::Caught) continue;
          if (e.state == ramen::SitInEggState::Cracked) {
            const float ex = e.x(), ez = e.z();
            box(ex, 0.012f, ez, 0.15f, 0.006f, 0.10f, 0.96f, 0.80f, 0.22f);
            box(ex + 0.10f, 0.02f, ez + 0.06f, 0.04f, 0.015f, 0.03f, 0.96f, 0.93f, 0.84f);
            box(ex - 0.09f, 0.02f, ez - 0.05f, 0.03f, 0.015f, 0.04f, 0.96f, 0.93f, 0.84f);
            continue;
          }
          for (float d = ramen::kSitInCatchFrom; d < e.length; d += 0.35f)                   // the chalk lane
            box(cx + e.dirX * d, 0.012f, cz + e.dirZ * d, 0.05f, 0.006f, 0.05f, 0.92f, 0.92f, 0.86f);
          box(cx + e.dirX * e.length, 0.014f, cz + e.dirZ * e.length, 0.12f, 0.008f, 0.12f, 0.86f, 0.30f, 0.22f); // where it cracks
          const float wob = e.state == ramen::SitInEggState::Wobble ? 0.035f * std::sin(static_cast<float>(sit.ticks) * 0.7f) : 0.f;
          const float ex = e.x() + e.dirZ * wob, ez = e.z() - e.dirX * wob;
          contactShadow(ex, ez, .08f, .07f, .2f);
          box(ex, 0.07f, ez, 0.055f, 0.07f, 0.055f, 0.97f, 0.94f, 0.84f);
        }
      }
    }
    // The Alleyway Chairman (alley_chairman.h): the cat by the Market's
    // side door and the regulars' crate by the west wall. During the
    // approach the cat faces the door while it ignores you, flicks its
    // ears before it turns, and stares at the nearest player while it
    // looks; the saucer sits beside it once it is down. The ending
    // leaves its trace: the cat and its saucer, an empty saucer, or the
    // cat alone. Everything here is low and walkable.
    if (world.area == ramen::AreaId::Market) {
      const auto& run = session.chairman;
      const auto scene = ramen::chairmanScene(session.quests, world.visits[0], run);
      if (scene.regulars && ramen::npcVisible(ramen::kChairmanCrateX, ramen::kChairmanCrateZ, 1.2f, currentCameraFrame, aspect, marketProjection)) {
        const float kx = ramen::kChairmanCrateX, kz = ramen::kChairmanCrateZ;
        contactShadow(kx, kz, .40f, .30f, .2f);
        box(kx, 0.20f, kz, 0.30f, 0.20f, 0.22f, 0.56f, 0.42f, 0.26f);                           // the crate
        box(kx, 0.41f, kz, 0.31f, 0.012f, 0.23f, 0.46f, 0.34f, 0.20f);
        if (scene.regularsSaucers) for (int k = 0; k < 3; ++k)                                     // a stack of saucers
          box(kx + 0.08f, 0.43f + 0.018f * static_cast<float>(k), kz - 0.05f, 0.09f, 0.008f, 0.09f, 0.94f, 0.93f, 0.90f);
        static constexpr float kSeat[2][2] = {{-0.55f, 0.10f}, {0.55f, -0.05f}};
        static constexpr float kCoat[2][3] = {{0.32f, 0.36f, 0.30f}, {0.52f, 0.24f, 0.18f}};
        for (int k = 0; k < 2; ++k) {
          const float px = kx + kSeat[k][0], pz = kz + kSeat[k][1];
          contactShadow(px, pz, .22f, .18f, .18f);
          box(px, 0.16f, pz, 0.16f, 0.16f, 0.16f, 0.30f, 0.26f, 0.22f);                         // an upturned bucket
          box(px, 0.48f, pz, 0.14f, 0.17f, 0.11f, kCoat[k][0], kCoat[k][1], kCoat[k][2]);
          box(px, 0.73f, pz, 0.08f, 0.08f, 0.08f, k == 0 ? 0.80f : 0.46f, k == 0 ? 0.62f : 0.32f, k == 0 ? 0.48f : 0.22f);
        }
      }
      const auto& spot = ramen::kChairmanSpotDefs[static_cast<std::size_t>(scene.spot)];
      if ((scene.cat || scene.saucer) && ramen::npcVisible(spot.x, spot.z, 1.0f, currentCameraFrame, aspect, marketProjection)) {
        if (scene.saucer) {
          box(spot.x - 0.30f, 0.02f, spot.z - 0.22f, 0.11f, 0.015f, 0.11f, 0.94f, 0.93f, 0.90f);
          box(spot.x - 0.30f, 0.035f, spot.z - 0.22f, 0.08f, 0.004f, 0.08f, 0.64f, 0.42f, 0.18f); // broth
        }
        if (scene.cat) {
          // Facing: the door (north) while it ignores you, the nearest player while it looks.
          float fx = 0.f, fz = 1.f;
          if (run.active && run.watching()) {
            float best = 1e9f;
            for (unsigned i = 0; i < 12; ++i) {
              if ((presence & (1u << i)) == 0) continue;
              const float dx = world.walkers[i].x - spot.x, dz = world.walkers[i].z - spot.z, d2 = dx * dx + dz * dz;
              if (d2 < best && d2 > 1e-4f) { best = d2; const float l = std::sqrt(d2); fx = dx / l; fz = dz / l; }
            }
          }
          const bool twitch = run.active && run.phase == ramen::ChairmanPhase::Twitch;
          const float flick = twitch ? 0.025f * std::sin(static_cast<float>(run.phaseTicks) * 1.3f) : 0.f;
          const float cx = spot.x, cz = spot.z;
          contactShadow(cx, cz, .22f, .16f, .2f);
          box(cx - fx * 0.05f, 0.14f, cz - fz * 0.05f, 0.11f, 0.12f, 0.11f, 0.30f, 0.28f, 0.26f);              // seated body
          box(cx - fx * 0.17f + fz * 0.10f, 0.05f, cz - fz * 0.17f - fx * 0.10f, 0.04f, 0.03f, 0.10f, 0.30f, 0.28f, 0.26f); // tail around the feet
          box(cx + fx * 0.06f, 0.33f, cz + fz * 0.06f, 0.08f, 0.07f, 0.08f, 0.33f, 0.31f, 0.29f);              // head
          box(cx + fx * 0.06f + fz * 0.05f, 0.42f + flick, cz + fz * 0.06f - fx * 0.05f, 0.02f, 0.03f, 0.02f, 0.28f, 0.26f, 0.24f); // ears
          box(cx + fx * 0.06f - fz * 0.05f, 0.42f - flick, cz + fz * 0.06f + fx * 0.05f, 0.02f, 0.03f, 0.02f, 0.28f, 0.26f, 0.24f);
          box(cx + fx * 0.135f, 0.34f, cz + fz * 0.135f, 0.05f, 0.012f, 0.012f, 0.86f, 0.78f, 0.20f);         // the eyes
          box(cx + fx * 0.06f, 0.24f, cz + fz * 0.06f, 0.06f, 0.02f, 0.06f, 0.92f, 0.90f, 0.86f);              // a white bib
        }
      }
    }
    // The Topology of Rain (rain_survey.h): five downspouts along the
    // hall's awning edge, west to east, and the puddle under each one,
    // drawn to the spout's share of the water so the base rate is on
    // the ground. While the survey runs, the mathematician's call is a
    // chalk circle (his, often wrong) and the real spout swells and
    // drops its water (late, always right). Flat paint and overhead
    // pipes: nothing here blocks the walk.
    if (world.area == ramen::AreaId::Market && ramen::rainQuestLive(session.quests)) {
      const auto& run = session.rainSurvey;
      const int called = run.called(), swell = run.swelling();
      const float pulse = 0.80f + 0.20f * std::sin(static_cast<float>(npcTicks) * 0.25f);
      for (int k = 0; k < ramen::kRainSpoutCount; ++k) {
        const auto& sp = ramen::kRainSpouts[static_cast<std::size_t>(k)];
        const float x = sp.x, z = ramen::kRainSpoutZ;
        if (!ramen::npcVisible(x, z, 2.4f, currentCameraFrame, aspect, marketProjection)) continue;
        box(x, 2.30f, -1.45f, 0.06f, 0.20f, 0.06f, 0.46f, 0.48f, 0.50f);                    // the downspout
        box(x, 2.08f, -1.32f, 0.06f, 0.03f, 0.10f, 0.40f, 0.42f, 0.44f);                    // its elbow
        for (int n = 0; n <= k; ++n)                                                          // tally notches: spout 1..5
          box(x - 0.10f + 0.05f * static_cast<float>(n), 2.46f, -1.39f, 0.012f, 0.04f, 0.004f, 0.94f, 0.92f, 0.86f);
        const float r = 0.10f + 0.016f * static_cast<float>(sp.weight);                      // the old puddle
        box(x, 0.004f, z, r, 0.003f, r * 0.75f, 0.30f, 0.36f, 0.44f);
        if (k == called) {                                                                    // his chalk circle
          const float h = 0.42f, l = 0.03f, cr = 0.95f * pulse, cg = 0.86f * pulse, cb = 0.40f * pulse;
          box(x, 0.008f, z - h, h, 0.004f, l, cr, cg, cb); box(x, 0.008f, z + h, h, 0.004f, l, cr, cg, cb);
          box(x - h, 0.008f, z, l, 0.004f, h, cr, cg, cb); box(x + h, 0.008f, z, l, 0.004f, h, cr, cg, cb);
        }
        if (k == swell) {                                                                     // the water swelling, then falling
          const float a = run.swellAmount();
          const float fall = a > 0.75f ? (a - 0.75f) / 0.25f : 0.f;
          const float d = 0.03f + 0.05f * std::min(a / 0.75f, 1.f);
          box(x, 2.02f - 1.95f * fall * fall, -1.32f + 0.32f * fall, d, d * 1.2f, d, 0.62f, 0.80f, 0.96f);
          box(x, 0.006f, z, 0.30f + 0.15f * a, 0.004f, 0.30f + 0.15f * a, 0.42f, 0.62f, 0.86f); // where it will land
        }
      }
    }
    // The Great Ramen Debate (debate_floor.h): once a sound argument
    // earns the floor, the courtyard gets a chalk square, a podium mark
    // at its front, and the moderator's lamp. While the floor is held,
    // the lamp's pool glides across the square, the two opposing teams
    // stand at its sides (a raised arm is an objection winding up), and
    // their paper balls fly low across it. Flat paint and figures off
    // the walk lines: nothing here blocks the walk.
    if (world.area == ramen::AreaId::Market && (session.debateFloor.active || ramen::debateOnFloor(session.quests))) {
      const auto& run = session.debateFloor;
      const float pulse = 0.80f + 0.20f * std::sin(static_cast<float>(npcTicks) * 0.25f);
      const float cx = ramen::kFloorCx, cz = ramen::kFloorCz, hx = ramen::kFloorHx, hz = ramen::kFloorHz, l = 0.03f;
      box(cx, 0.005f, cz - hz, hx, 0.004f, l, 0.90f, 0.90f, 0.86f);                       // the chalk square
      box(cx, 0.005f, cz + hz, hx, 0.004f, l, 0.90f, 0.90f, 0.86f);
      box(cx - hx, 0.005f, cz, l, 0.004f, hz, 0.90f, 0.90f, 0.86f);
      box(cx + hx, 0.005f, cz, l, 0.004f, hz, 0.90f, 0.90f, 0.86f);
      {
        const float px = ramen::kPodiumX, pz = ramen::kPodiumZ, pr = ramen::kPodiumRadius * 0.8f;
        const float lit = run.active ? 0.70f : pulse;                                          // pulses while it waits for you
        box(px, 0.007f, pz, pr, 0.004f, pr * 0.6f, 0.62f * lit, 0.20f * lit, 0.16f * lit);     // the podium mark
        box(px, 0.45f, pz - 0.30f, 0.22f, 0.45f, 0.08f, 0.42f, 0.28f, 0.18f);                 // the lectern
        box(px, 0.92f, pz - 0.26f, 0.24f, 0.02f, 0.12f, 0.50f, 0.34f, 0.22f);                 // its slanted top
      }
      if (run.active) {
        const float r = ramen::kLightRadius;
        box(run.lightX, 0.009f, run.lightZ, r, 0.004f, r, 0.98f * pulse, 0.88f * pulse, 0.52f * pulse); // the lamp's pool
        box(run.lightX, 2.70f, run.lightZ, 0.10f, 0.06f, 0.10f, 0.98f, 0.90f, 0.60f);                   // the lamp itself
        for (int side = 0; side < 2; ++side) {
          const float tx = run.throwerX(side), tz = ramen::kThrowerZ;
          if (!ramen::npcVisible(tx, tz, 1.4f, currentCameraFrame, aspect, marketProjection)) continue;
          const bool winding = run.winding() && run.windupThrower == side;
          const float tr = side == 0 ? 0.30f : 0.62f, tg = side == 0 ? 0.42f : 0.30f, tb = side == 0 ? 0.70f : 0.28f;
          box(tx, 0.55f, tz, 0.16f, 0.55f, 0.12f, tr, tg, tb);                                 // team member
          box(tx, 1.24f, tz, 0.11f, 0.12f, 0.11f, 0.86f, 0.72f, 0.60f);                        // head
          const float inward = side == 0 ? 1.f : -1.f;
          if (winding) box(tx - 0.10f * inward, 1.45f, tz, 0.04f, 0.30f, 0.04f, tr, tg, tb);     // arm raised: an objection coming
          else box(tx + 0.20f * inward, 0.80f, tz, 0.04f, 0.22f, 0.04f, tr, tg, tb);
        }
        for (const auto& b : run.balls) {
          if (!b.live) continue;
          box(b.x, 0.85f, b.z, 0.09f, 0.09f, 0.09f, 0.96f, 0.96f, 0.92f);                      // a crumpled objection
        }
        for (int k = 0; k < ramen::kFloorPoints; ++k) {                                         // the speech, point by point, on the square's back edge
          const bool made = k < run.points;
          box(cx - hx + 0.30f + 0.47f * static_cast<float>(k), 0.008f, cz + hz + 0.18f, 0.14f, 0.004f, 0.06f,
              made ? 0.98f : 0.40f, made ? 0.80f : 0.40f, made ? 0.30f : 0.42f);
        }
      }
    }
    // The Medicinal Bowl (medicinal_trial.h): once the researcher's
    // brief is taken, the Market's south-east corner gets her trestle
    // table, its covered bowls, a mat in front of each and a chalk X to
    // start on. While the trial runs, the tare's lid lifts, the bowls
    // swing past each other on their arcs, her colleague points at a
    // bowl when the swapping stops, the mat you stand on lights as the
    // call locks, and the table's front edge keeps the score. Flat
    // paint, a table and figures off the walk lines: nothing here
    // blocks the walk.
    if (world.area == ramen::AreaId::Market && (session.medicinalTrial.active || (ramen::trialQuestLive(session.quests) && ramen::trialRunning(session.quests)))) {
      const auto& run = session.medicinalTrial;
      const float pulse = 0.80f + 0.20f * std::sin(static_cast<float>(npcTicks) * 0.25f);
      const int n = run.active ? run.bowls() : 3;
      const float tx = ramen::kTrialTableX, tz = ramen::kTrialTableZ;
      if (ramen::npcVisible(tx, tz, 1.2f, currentCameraFrame, aspect, marketProjection)) {
        contactShadow(tx, tz, 2.30f, 0.50f);
        box(tx, 0.70f, tz, 2.25f, 0.03f, 0.42f, 0.70f, 0.62f, 0.50f);                         // the trestle top
        box(tx - 1.95f, 0.35f, tz, 0.05f, 0.35f, 0.36f, 0.46f, 0.38f, 0.30f);                // trestles
        box(tx + 1.95f, 0.35f, tz, 0.05f, 0.35f, 0.36f, 0.46f, 0.38f, 0.30f);
        for (int k = 0; k < ramen::kTrialRounds; ++k) {                                       // the log, round by round, on the front edge
          const int r = run.active ? run.results[static_cast<std::size_t>(k)] : 0;
          box(tx - 1.25f + 0.50f * static_cast<float>(k), 0.70f, tz - 0.44f, 0.12f, 0.035f, 0.012f,
              r > 0 ? 0.36f : r < 0 ? 0.70f : 0.42f, r > 0 ? 0.82f : r < 0 ? 0.26f : 0.42f, r > 0 ? 0.40f : r < 0 ? 0.22f : 0.44f);
        }
        for (int id = 0; id < n; ++id) {
          float bx = 0.f, bz = 0.f;
          if (run.active) run.bowlPosition(id, bx, bz);
          else { bx = ramen::trialSlotX(id, n); bz = tz; }
          const bool open = run.active && run.lidUp(id);
          box(bx, 0.80f, bz, 0.17f, 0.07f, 0.17f, 0.90f, 0.88f, 0.84f);                      // the bowl
          if (open) {
            const bool tare = id == 0;
            box(bx, 0.875f, bz, 0.14f, 0.006f, 0.14f, tare ? 0.92f * pulse : 0.82f, tare ? 0.62f * pulse : 0.74f, tare ? 0.18f * pulse : 0.56f); // what is inside
            box(bx, 1.12f, bz, 0.18f, 0.02f, 0.18f, 0.66f, 0.68f, 0.70f);                    // the lid, lifted
          } else {
            box(bx, 0.90f, bz, 0.18f, 0.03f, 0.18f, 0.66f, 0.68f, 0.70f);                    // the lid
            box(bx, 0.95f, bz, 0.03f, 0.02f, 0.03f, 0.50f, 0.52f, 0.54f);                    // its knob
          }
        }
      }
      for (int m = 0; m < n; ++m) {                                                           // the mats
        const float mx = ramen::trialSlotX(m, n), r = ramen::kTrialMatRadius * 0.85f;
        const bool locking = run.active && run.phase == ramen::TrialPhase::Call && run.lockSlot == m;
        const float lock = locking ? 0.55f + 0.45f * static_cast<float>(run.lockTicks) / static_cast<float>(ramen::kTrialLockTicks) : 0.f;
        box(mx, 0.006f, ramen::kTrialMatZ, r, 0.004f, r * 0.7f,
            locking ? 0.96f * lock : 0.46f, locking ? 0.84f * lock : 0.42f, locking ? 0.40f * lock : 0.36f);
      }
      if (!run.active) {                                                                      // the chalk X, pulsing while it waits for you
        for (int d = -2; d <= 2; ++d) {
          const float o = 0.13f * static_cast<float>(d);
          box(ramen::kTrialStartX + o, 0.007f, ramen::kTrialStartZ + o, 0.05f, 0.004f, 0.05f, 0.92f * pulse, 0.92f * pulse, 0.88f * pulse);
          box(ramen::kTrialStartX + o, 0.007f, ramen::kTrialStartZ - o, 0.05f, 0.004f, 0.05f, 0.92f * pulse, 0.92f * pulse, 0.88f * pulse);
        }
      }
      {
        const float rx = ramen::kTrialResearcherX, rz = ramen::kTrialResearcherZ;             // the researcher, behind the table
        if (ramen::npcVisible(rx, rz, 1.4f, currentCameraFrame, aspect, marketProjection)) {
          box(rx, 0.55f, rz, 0.16f, 0.55f, 0.12f, 0.92f, 0.92f, 0.94f);                      // lab coat
          box(rx, 1.24f, rz, 0.11f, 0.12f, 0.11f, 0.62f, 0.46f, 0.36f);                      // head
          box(rx + 0.20f, 0.88f, rz - 0.12f, 0.12f, 0.02f, 0.09f, 0.94f, 0.92f, 0.80f);      // her log
        }
        const float cx = ramen::kTrialColleagueX, cz = ramen::kTrialColleagueZ;               // her colleague, at the east end
        if (ramen::npcVisible(cx, cz, 1.4f, currentCameraFrame, aspect, marketProjection)) {
          box(cx, 0.55f, cz, 0.16f, 0.55f, 0.12f, 0.36f, 0.30f, 0.52f);
          box(cx, 1.24f, cz, 0.11f, 0.12f, 0.11f, 0.86f, 0.70f, 0.58f);
          const bool pointing = run.active && run.phase == ramen::TrialPhase::Call && run.claim >= 0;
          if (pointing) box(cx - 0.30f, 1.02f, cz, 0.24f, 0.04f, 0.04f, 0.36f, 0.30f, 0.52f);  // arm out, at the table
          else box(cx - 0.18f, 0.80f, cz, 0.04f, 0.22f, 0.04f, 0.36f, 0.30f, 0.52f);
        }
        if (run.active && run.phase == ramen::TrialPhase::Call && run.claim >= 0) {           // the bowl he claims
          const float px = ramen::trialSlotX(run.claim, n);
          box(px, 1.42f + 0.05f * pulse, tz, 0.05f, 0.12f, 0.05f, 0.86f, 0.24f, 0.22f);
          box(px, 1.26f + 0.05f * pulse, tz, 0.10f, 0.03f, 0.10f, 0.86f, 0.24f, 0.22f);
        }
      }
    }
    // The Listening Bowl (listening_bowl.h): once the practitioner's
    // brief is taken, the Market's north-west corner gets the bench with
    // her and the regular on it, an empty stool beside it and a ring of
    // chalk dots for earshot. While he talks, a warm light over his head
    // means he is talking, the loud things walk in from the corners with
    // a pulsing marker over them, and the bench's front edge keeps the
    // ten parts of his week. Flat paint, a bench and figures off the
    // walk lines: nothing here blocks the walk.
    if (world.area == ramen::AreaId::Market && (session.listening.active || (ramen::listenQuestLive(session.quests) && ramen::listenSitting(session.quests)))) {
      const auto& run = session.listening;
      const float pulse = 0.80f + 0.20f * std::sin(static_cast<float>(npcTicks) * 0.25f);
      const float bx = ramen::kListenBenchX, bz = ramen::kListenBenchZ;
      if (ramen::npcVisible(bx, bz, 1.6f, currentCameraFrame, aspect, marketProjection)) {
        contactShadow(bx, bz, 0.95f, 0.32f);
        box(bx, 0.42f, bz, 0.90f, 0.04f, 0.26f, 0.52f, 0.38f, 0.24f);                         // the bench seat
        box(bx, 0.72f, bz - 0.24f, 0.90f, 0.20f, 0.03f, 0.48f, 0.35f, 0.22f);                 // its back
        box(bx - 0.80f, 0.20f, bz, 0.05f, 0.20f, 0.22f, 0.30f, 0.30f, 0.32f);                 // legs
        box(bx + 0.80f, 0.20f, bz, 0.05f, 0.20f, 0.22f, 0.30f, 0.30f, 0.32f);
        for (int k = 0; k < ramen::kListenParts; ++k) {                                       // his week, part by part, on the seat's front edge
          const int r = run.active ? run.results[static_cast<std::size_t>(k)] : 0;
          box(bx - 0.72f + 0.16f * static_cast<float>(k), 0.42f, bz + 0.27f, 0.05f, 0.03f, 0.01f,
              r > 0 ? 0.98f : r < 0 ? 0.34f : 0.46f, r > 0 ? 0.80f : r < 0 ? 0.32f : 0.44f, r > 0 ? 0.36f : r < 0 ? 0.34f : 0.42f);
        }
        const float rx = ramen::kListenRegularX, px = ramen::kListenPractitionerX;
        box(rx, 0.70f, bz, 0.16f, 0.26f, 0.12f, 0.36f, 0.42f, 0.30f);                         // the regular, sitting
        box(rx, 1.08f, bz, 0.11f, 0.12f, 0.11f, 0.78f, 0.62f, 0.50f);
        box(rx + 0.16f, 0.66f, bz + 0.10f, 0.04f, 0.05f, 0.04f, 0.92f, 0.90f, 0.86f);         // his tea
        box(px, 0.70f, bz, 0.16f, 0.26f, 0.12f, 0.70f, 0.46f, 0.52f);                         // the practitioner, sitting
        box(px, 1.08f, bz, 0.11f, 0.12f, 0.11f, 0.56f, 0.40f, 0.30f);
        const int part = run.active ? run.part() : -1;
        if (part >= 0 && run.drowned[static_cast<std::size_t>(part)] == 0)                    // he is talking
          box(rx, 1.38f + 0.04f * pulse, bz, 0.06f * pulse, 0.03f, 0.06f * pulse, 0.98f, 0.86f, 0.52f);
      }
      {
        const float sx = ramen::kListenStoolX, sz = ramen::kListenStoolZ;                      // the empty stool, glowing while it waits for you
        const float lit = run.active ? 0.70f : pulse;
        box(sx, 0.30f, sz, 0.18f, 0.03f, 0.18f, 0.66f * lit, 0.50f * lit, 0.30f * lit);
        box(sx, 0.14f, sz, 0.03f, 0.14f, 0.03f, 0.36f, 0.34f, 0.32f);
      }
      for (int d = 0; d < 20; ++d) {                                                          // earshot, in chalk dots
        const float a = 6.2831853f * static_cast<float>(d) / 20.f;
        const float ex = bx + ramen::kListenEarshot * std::cos(a), ez = bz + ramen::kListenEarshot * std::sin(a);
        const float c = run.active && run.inEarshot ? 0.92f : 0.70f;
        box(ex, 0.006f, ez, 0.04f, 0.004f, 0.04f, c, c, c * 0.94f);
      }
      if (run.active) {
        for (const auto& z : run.noises) {
          if (!z.live || !ramen::npcVisible(z.x, z.z, 1.4f, currentCameraFrame, aspect, marketProjection)) continue;
          float cr = 0.62f, cg = 0.30f, cb = 0.26f;                                            // vendor apron
          switch (z.kind) {
            case ramen::ListenNoiseKind::Speakerphone: cr = 0.26f; cg = 0.30f; cb = 0.40f; break;
            case ramen::ListenNoiseKind::Kid: cr = 0.92f; cg = 0.74f; cb = 0.20f; break;
            case ramen::ListenNoiseKind::Cart: cr = 0.40f; cg = 0.44f; cb = 0.46f; break;
            case ramen::ListenNoiseKind::Skeptic: cr = 0.50f; cg = 0.50f; cb = 0.52f; break;
            default: break;
          }
          const bool kid = z.kind == ramen::ListenNoiseKind::Kid, cart = z.kind == ramen::ListenNoiseKind::Cart;
          const float h = kid ? 0.70f : 1.f;
          contactShadow(z.x, z.z, 0.22f, 0.16f);
          if (cart) {
            box(z.x, 0.50f, z.z, 0.30f, 0.18f, 0.20f, cr, cg, cb);                             // the cart
            box(z.x - 0.22f, 0.10f, z.z + 0.16f, 0.08f, 0.08f, 0.03f, 0.16f, 0.16f, 0.18f);    // its loud wheel
          } else {
            box(z.x, 0.55f * h, z.z, 0.16f, 0.55f * h, 0.12f, cr, cg, cb);
            box(z.x, 1.24f * h, z.z, 0.11f, 0.12f, 0.11f, 0.84f, 0.68f, 0.56f);
          }
          if (!z.leaving) {                                                                    // the noise, pulsing over its head
            const float top = cart ? 1.05f : 1.50f * h;
            box(z.x, top + 0.06f * pulse, z.z, 0.04f, 0.10f * pulse, 0.04f, 0.96f, 0.36f, 0.24f);
            box(z.x - 0.12f, top + 0.04f * pulse, z.z, 0.03f, 0.06f * pulse, 0.03f, 0.96f, 0.36f, 0.24f);
            box(z.x + 0.12f, top + 0.04f * pulse, z.z, 0.03f, 0.06f * pulse, 0.03f, 0.96f, 0.36f, 0.24f);
          }
        }
      }
    }
    // The Unfinished Table (unfinished_table.h): once the cook's brief is
    // taken, the small table by the Market's front door gets him, the
    // two bowls and her empty chair, a stool at the end that glows while
    // it waits for you, and a spare chair for Dolores. While he sits, her
    // things glint where people kept them around the hall, the one you
    // carry rides over your head, each one he takes is set at her place,
    // and Dolores walks the south-east side until someone goes and gets
    // her. A table and figures off the walk lines: nothing here blocks
    // the walk.
    if (world.area == ramen::AreaId::Market && (session.unfinishedTable.active || (ramen::tableQuestLive(session.quests) && ramen::tableSitting(session.quests)))) {
      const auto& run = session.unfinishedTable;
      const float pulse = 0.80f + 0.20f * std::sin(static_cast<float>(npcTicks) * 0.12f);
      const float tx = ramen::kTableX, tz = ramen::kTableZ;
      const std::array<std::array<float, 3>, ramen::kTableThings> tint{{
        {{0.80f, 0.24f, 0.14f}},   // chili oil
        {{0.94f, 0.70f, 0.78f}},   // paper flower
        {{0.80f, 0.80f, 0.84f}},   // teaspoon
        {{0.90f, 0.88f, 0.80f}},   // crossword
        {{0.26f, 0.56f, 0.32f}},   // green umbrella
        {{0.96f, 0.96f, 0.92f}},   // napkin crane
      }};
      if (ramen::npcVisible(tx, tz, 1.8f, currentCameraFrame, aspect, marketProjection)) {
        contactShadow(tx, tz, 0.70f, 0.30f);
        box(tx, 0.72f, tz, 0.62f, 0.03f, 0.42f, 0.50f, 0.36f, 0.24f);                          // the table top
        box(tx, 0.36f, tz, 0.05f, 0.36f, 0.05f, 0.30f, 0.28f, 0.28f);                          // its post
        const float mx = ramen::kTableManX, hx = ramen::kTableHerX;
        box(mx, 0.66f, tz, 0.16f, 0.26f, 0.12f, 0.34f, 0.32f, 0.40f);                          // him, sitting
        box(mx, 1.04f, tz, 0.11f, 0.12f, 0.11f, 0.80f, 0.66f, 0.56f);
        box(mx, 1.16f, tz, 0.11f, 0.02f, 0.11f, 0.86f, 0.86f, 0.86f);                          // grey hair
        box(tx - 0.30f, 0.79f, tz, 0.09f, 0.04f, 0.09f, 0.92f, 0.90f, 0.86f);                  // his bowl
        box(tx + 0.30f, 0.79f, tz, 0.09f, 0.04f, 0.09f, 0.92f, 0.90f, 0.86f);                  // hers, untouched
        box(tx + 0.30f, 0.83f, tz, 0.07f, 0.01f, 0.07f, 0.80f, 0.58f, 0.30f);
        box(hx + 0.10f, 0.44f, tz, 0.16f, 0.03f, 0.16f, 0.46f, 0.34f, 0.22f);                  // her chair, empty
        box(hx + 0.24f, 0.74f, tz, 0.03f, 0.30f, 0.16f, 0.44f, 0.32f, 0.20f);
        int shown = 0;
        for (int k = 0; k < ramen::kTableThings; ++k) {                                       // her things, at her place
          if (!run.active || run.things[static_cast<std::size_t>(k)] != ramen::TableThingState::Placed) continue;
          const auto& c = tint[static_cast<std::size_t>(k)];
          const float ox = tx + 0.12f + 0.09f * static_cast<float>(shown % 3), oz = tz - 0.26f + 0.52f * static_cast<float>(shown / 3);
          box(ox, 0.79f, oz, 0.04f, 0.04f, 0.04f, c[0], c[1], c[2]);
          ++shown;
        }
        box(ramen::kTableFriendChairX, 0.44f, ramen::kTableFriendChairZ, 0.16f, 0.03f, 0.16f, 0.46f, 0.34f, 0.22f); // the spare chair
        box(ramen::kTableFriendChairX, 0.74f, ramen::kTableFriendChairZ + 0.14f, 0.16f, 0.30f, 0.03f, 0.44f, 0.32f, 0.20f);
      }
      {
        const float sx = ramen::kTableStoolX, sz = ramen::kTableStoolZ;                        // the stool, glowing while it waits for you
        const float lit = run.active ? 0.70f : pulse;
        box(sx, 0.30f, sz, 0.18f, 0.03f, 0.18f, 0.66f * lit, 0.50f * lit, 0.30f * lit);
        box(sx, 0.14f, sz, 0.03f, 0.14f, 0.03f, 0.36f, 0.34f, 0.32f);
      }
      if (run.active) {
        const int open = run.openThing();
        for (int k = 0; k < ramen::kTableThings; ++k) {                                       // her things, where people kept them
          if (!run.onSpot(k)) continue;
          const auto& d = ramen::kTableThingDefs[static_cast<std::size_t>(k)];
          if (!ramen::npcVisible(d.x, d.z, 0.8f, currentCameraFrame, aspect, marketProjection)) continue;
          const auto& c = tint[static_cast<std::size_t>(k)];
          box(d.x, 0.10f, d.z, 0.07f, 0.07f, 0.07f, c[0], c[1], c[2]);
          const float g = k == open ? pulse : 0.55f;                                           // a glint; brighter for the one he is remembering
          box(d.x, 0.32f + 0.05f * pulse, d.z, 0.025f, 0.025f * g, 0.025f, 0.98f * g, 0.90f * g, 0.62f * g);
        }
        for (unsigned i = 0; i < 12; ++i) {                                                    // the thing each player carries, over their head
          const int t = run.carrying[i];
          if ((presence & (1u << i)) == 0 || t < 0) continue;
          const auto& c = tint[static_cast<std::size_t>(t)];
          box(world.walkers[i].x, 2.05f, world.walkers[i].z, 0.07f, 0.07f, 0.07f, c[0], c[1], c[2]);
        }
        const float fx = run.friendX, fz = run.friendZ;                                        // Dolores
        if (ramen::npcVisible(fx, fz, 1.2f, currentCameraFrame, aspect, marketProjection)) {
          const bool seated = run.friendSeated();
          contactShadow(fx, fz, 0.22f, 0.16f);
          box(fx, seated ? 0.66f : 0.55f, fz, 0.16f, seated ? 0.26f : 0.55f, 0.12f, 0.46f, 0.30f, 0.44f);
          box(fx, seated ? 1.04f : 1.24f, fz, 0.11f, 0.12f, 0.11f, 0.74f, 0.58f, 0.46f);
          box(fx, seated ? 1.16f : 1.36f, fz, 0.11f, 0.02f, 0.11f, 0.90f, 0.90f, 0.92f);
          if (run.friendState == ramen::TableFriendState::Wandering)                           // a small lamp over her head until someone goes to her
            box(fx, 1.62f + 0.04f * pulse, fz, 0.03f, 0.03f, 0.03f, 0.80f * pulse, 0.70f * pulse, 0.92f * pulse);
        }
      }
    }
    // The Perfect Pressure (pressure_panel.h): once the cook's brief is
    // taken, the engineers' table stands in the middle of the hall with
    // the pressure cooker, the two engineers and the valve plate, which
    // glows while the table waits for you. During a batch the gauge over
    // the cooker fills from green through amber to red, the lid rattles
    // past 90, the valve plate lights while someone vents, steam rises,
    // and each player holding a tasting spoon shows it over their head.
    // The five panel stools around the hall glow until their sitter has
    // tasted. Nothing here blocks the walk.
    if (world.area == ramen::AreaId::Market && (session.pressurePanel.active || (ramen::panelQuestLive(session.quests) && ramen::panelRunning(session.quests)))) {
      const auto& run = session.pressurePanel;
      const float pulse = 0.80f + 0.20f * std::sin(static_cast<float>(npcTicks) * 0.12f);
      const float tx = ramen::kPanelTableX, tz = ramen::kPanelTableZ;
      if (ramen::npcVisible(tx, tz, 1.8f, currentCameraFrame, aspect, marketProjection)) {
        contactShadow(tx, tz, 0.60f, 0.40f);
        box(tx, 0.72f, tz, 0.55f, 0.03f, 0.35f, 0.70f, 0.72f, 0.74f);                          // a folding lab table
        box(tx, 0.36f, tz, 0.05f, 0.36f, 0.05f, 0.34f, 0.34f, 0.36f);
        const bool rattle = run.active && run.pressure >= ramen::kPanelWarn;
        const float shake = rattle ? 0.02f * std::sin(static_cast<float>(npcTicks) * 1.7f) : 0.0f;
        box(tx, 0.95f, tz, 0.16f, 0.20f, 0.16f, 0.62f, 0.64f, 0.66f);                          // the pressure cooker
        box(tx + shake, 1.18f, tz, 0.17f, 0.03f, 0.17f, 0.36f, 0.36f, 0.38f);                  // its lid
        box(tx + 0.35f, 0.80f, tz - 0.10f, 0.14f, 0.02f, 0.10f, 0.92f, 0.92f, 0.88f);          // the spreadsheet
        for (int e = 0; e < 2; ++e) {                                                          // the engineers, in lab coats
          const float ex = tx + (e == 0 ? -0.75f : 0.75f), ez = tz - 0.35f;
          contactShadow(ex, ez, 0.22f, 0.16f);
          box(ex, 0.55f, ez, 0.15f, 0.55f, 0.12f, 0.88f, 0.88f, 0.90f);
          box(ex, 1.24f, ez, 0.11f, 0.12f, 0.11f, e == 0 ? 0.48f : 0.76f, e == 0 ? 0.34f : 0.60f, e == 0 ? 0.24f : 0.48f);
        }
        if (run.active) {                                                                      // the gauge: a bar over the cooker
          const float p = std::clamp(run.pressure / ramen::kPanelBurst, 0.0f, 1.0f);
          const bool band = run.pressure >= ramen::kPanelBandLo && run.pressure <= ramen::kPanelBandHi;
          const float r = band ? 0.30f : run.pressure > ramen::kPanelBandHi ? 0.95f : 0.80f;
          const float g = band ? 0.85f : run.pressure > ramen::kPanelBandHi ? (rattle ? 0.20f : 0.60f) : 0.80f;
          box(tx, 1.62f, tz, 0.30f, 0.05f, 0.03f, 0.16f, 0.16f, 0.18f);
          box(tx - 0.30f + 0.30f * p, 1.62f, tz - 0.01f, 0.30f * p, 0.04f, 0.03f, r, g, 0.25f);
          if (!run.cooked) box(tx, 1.36f + 0.06f * pulse, tz, 0.03f, 0.08f, 0.03f, 0.90f * pulse, 0.90f * pulse, 0.90f * pulse); // steam
        }
      }
      {
        const bool venting = run.active && run.ventOpen;                                       // the valve plate
        const float lit = venting ? 1.0f : run.active ? 0.55f : pulse;
        box(ramen::kPanelValveX, 0.02f, ramen::kPanelValveZ, ramen::kPanelValveRadius * 0.8f, 0.02f, ramen::kPanelValveRadius * 0.8f, 0.42f * lit, 0.70f * lit, 0.86f * lit);
        if (venting) box(ramen::kPanelValveX, 1.40f + 0.10f * pulse, ramen::kPanelValveZ - 0.4f, 0.06f, 0.12f, 0.06f, 0.95f, 0.95f, 0.95f);
      }
      if (run.active) {
        for (std::size_t k = 0; k < ramen::kPanelSeats.size(); ++k) {                          // the panel, on their stools
          const auto& s = ramen::kPanelSeats[k];
          if (!ramen::npcVisible(s.x, s.z, 1.0f, currentCameraFrame, aspect, marketProjection)) continue;
          contactShadow(s.x, s.z, 0.22f, 0.16f);
          box(s.x, 0.30f, s.z, 0.14f, 0.30f, 0.14f, 0.40f, 0.30f, 0.22f);                      // a stool
          const float hue = 0.30f + 0.12f * static_cast<float>(k);
          box(s.x, 0.82f, s.z, 0.15f, 0.26f, 0.12f, hue, 0.46f, 0.70f - 0.08f * static_cast<float>(k));
          box(s.x, 1.20f, s.z, 0.11f, 0.12f, 0.11f, 0.74f, 0.58f, 0.46f);
          if (!run.tasted[k]) box(s.x, 1.58f + 0.04f * pulse, s.z, 0.03f, 0.03f, 0.03f, 0.40f * pulse, 0.80f * pulse, 0.90f * pulse); // waiting to taste
        }
        for (unsigned i = 0; i < 12; ++i) {                                                    // a tasting spoon over whoever holds one
          if ((presence & (1u << i)) == 0 || !run.spoon[i]) continue;
          const auto& w = world.walkers[i];
          box(w.x, 2.05f, w.z, 0.03f, 0.02f, 0.10f, 0.86f, 0.86f, 0.90f);
        }
      }
    }
    // The Fourth Chair (fourth_chair.h): once the cook's brief is taken,
    // the four-top by the counter's west end gets Ines, Bo and Pell, four
    // bowls (one steaming in front of the empty chair) and the teapot.
    // The empty chair glows while it waits for you. During the meal the
    // hot water urn at the counter's east end shows, the teapot rides
    // over whoever carries it (steaming once it is full), anyone who left
    // leaves an empty chair, and June stands by the front door, walks
    // after you, and sits in the fourth chair if she gets there.
    // Furniture off the walk lines: nothing here blocks the walk.
    if (world.area == ramen::AreaId::Market && (session.fourthChair.active || (ramen::chairQuestLive(session.quests) && ramen::chairSitting(session.quests)))) {
      const auto& run = session.fourthChair;
      const float pulse = 0.80f + 0.20f * std::sin(static_cast<float>(npcTicks) * 0.12f);
      const float tx = ramen::kChairTableX, tz = ramen::kChairTableZ, off = ramen::kChairSeatOff;
      const std::array<std::array<float, 2>, 3> seat{{{{tx - off, tz}}, {{tx, tz - off}}, {{tx, tz + off}}}};
      const std::array<std::array<float, 3>, 3> coat{{{{0.62f, 0.30f, 0.30f}}, {{0.26f, 0.40f, 0.30f}}, {{0.36f, 0.34f, 0.52f}}}}; // Ines, Bo, Pell
      if (ramen::npcVisible(tx, tz, 1.6f, currentCameraFrame, aspect, marketProjection)) {
        contactShadow(tx, tz, 0.55f, 0.55f);
        box(tx, 0.72f, tz, 0.48f, 0.03f, 0.48f, 0.42f, 0.32f, 0.22f);                          // the four-top
        box(tx, 0.36f, tz, 0.05f, 0.36f, 0.05f, 0.28f, 0.26f, 0.26f);
        for (std::size_t k = 0; k < 3; ++k) {
          const float sx = seat[k][0], sz = seat[k][1];
          box(sx, 0.44f, sz, 0.16f, 0.03f, 0.16f, 0.46f, 0.34f, 0.22f);                        // a chair
          const bool here = !run.active || run.present[k];
          if (here) {
            const auto& c = coat[k];
            box(sx, 0.66f, sz, 0.15f, 0.26f, 0.12f, c[0], c[1], c[2]);                         // a friend, sitting
            box(sx, 1.04f, sz, 0.11f, 0.12f, 0.11f, 0.78f, 0.62f, 0.50f);
          }
          box(tx + (sx - tx) * 0.45f, 0.79f, tz + (sz - tz) * 0.45f, 0.08f, 0.04f, 0.08f, 0.92f, 0.90f, 0.86f); // their bowls
        }
        box(tx + off * 0.45f, 0.79f, tz, 0.08f, 0.04f, 0.08f, 0.92f, 0.90f, 0.86f);            // the fourth bowl
        box(tx + off * 0.45f, 0.90f + 0.04f * pulse, tz, 0.02f, 0.05f, 0.02f, 0.90f * pulse, 0.90f * pulse, 0.90f * pulse); // still steaming
        if (!run.active || run.potState == ramen::PotState::OnTable)                          // the teapot
          box(tx - 0.10f, 0.82f, tz + 0.12f, 0.07f, 0.07f, 0.07f, 0.30f, 0.44f, 0.40f);
      }
      {
        const float ex = ramen::kChairEmptyX, ez = ramen::kChairEmptyZ;                        // the fourth chair, glowing while it waits for you
        const float lit = run.active ? 0.62f : pulse;
        box(ex, 0.44f, ez, 0.16f, 0.03f, 0.16f, 0.66f * lit, 0.50f * lit, 0.30f * lit);
        box(ex + 0.14f, 0.74f, ez, 0.03f, 0.30f, 0.16f, 0.60f * lit, 0.44f * lit, 0.26f * lit);
      }
      if (run.active) {
        const float ux = ramen::kChairUrnX, uz = ramen::kChairUrnZ;                            // the hot water urn
        if (ramen::npcVisible(ux, uz, 1.0f, currentCameraFrame, aspect, marketProjection)) {
          box(ux, 0.45f, uz, 0.22f, 0.45f, 0.22f, 0.66f, 0.66f, 0.70f);
          box(ux, 0.96f + 0.04f * pulse, uz, 0.03f, 0.06f, 0.03f, 0.92f * pulse, 0.92f * pulse, 0.92f * pulse);
        }
        if (run.potCarrier >= 0 && (presence & (1u << static_cast<unsigned>(run.potCarrier))) != 0) { // the teapot, over its carrier's head
          const auto& w = world.walkers[static_cast<std::size_t>(run.potCarrier)];
          box(w.x, 2.05f, w.z, 0.08f, 0.08f, 0.08f, 0.30f, 0.44f, 0.40f);
          if (run.potState == ramen::PotState::Full) box(w.x, 2.24f + 0.05f * pulse, w.z, 0.02f, 0.05f, 0.02f, 0.92f * pulse, 0.92f * pulse, 0.92f * pulse);
        }
        if (run.june != ramen::JuneState::Away) {                                              // June
          const float jx = run.juneX, jz = run.juneZ;
          const bool seated = run.juneSeated();
          if (ramen::npcVisible(jx, jz, 1.2f, currentCameraFrame, aspect, marketProjection) && !(run.june == ramen::JuneState::Gone && jz > ramen::kChairJuneZ + 1.2f)) {
            contactShadow(jx, jz, 0.22f, 0.16f);
            box(jx, seated ? 0.66f : 0.55f, jz, 0.15f, seated ? 0.26f : 0.55f, 0.12f, 0.80f, 0.66f, 0.30f); // a mustard coat
            box(jx, seated ? 1.04f : 1.24f, jz, 0.11f, 0.12f, 0.11f, 0.70f, 0.54f, 0.42f);
            if (run.june == ramen::JuneState::AtDoor || run.june == ramen::JuneState::Stopped || run.june == ramen::JuneState::Waiting) // a small lamp over her while she waits for you
              box(jx, 1.62f + 0.04f * pulse, jz, 0.03f, 0.03f, 0.03f, 0.86f * pulse, 0.74f * pulse, 0.40f * pulse);
          }
        }
      }
    }
    // The Impossible Order (impossible_order.h): once the cook's brief is
    // taken, his two-top in the Market's north half gets him, his folded
    // list and a stool across from him that glows while it waits for
    // you. While he reads, the heat lamp over the counter's pass and the
    // ice chest in the south-east corner light up, and his bowl rides
    // over the head of whoever carries it (or sits on his table), tinted
    // from ice blue to lamp red by how hot it is, steaming when hot and
    // frosted when frozen. Furniture off the walk lines: nothing here
    // blocks the walk.
    if (world.area == ramen::AreaId::Market && (session.tastingRun.active || (ramen::orderQuestLive(session.quests) && ramen::orderSitting(session.quests)))) {
      const auto& run = session.tastingRun;
      const float pulse = 0.80f + 0.20f * std::sin(static_cast<float>(npcTicks) * 0.12f);
      const float tx = ramen::kOrderTableX, tz = ramen::kOrderTableZ;
      const float heat = std::clamp(run.temp / 100.f, 0.f, 1.f);
      const float br = 0.30f + 0.66f * heat, bg = 0.46f + 0.30f * (1.f - std::abs(heat - 0.5f) * 2.f), bb = 0.96f - 0.70f * heat; // the bowl's tint
      if (ramen::npcVisible(tx, tz, 1.6f, currentCameraFrame, aspect, marketProjection)) {
        contactShadow(tx, tz, 0.50f, 0.40f);
        box(tx, 0.72f, tz, 0.42f, 0.03f, 0.42f, 0.40f, 0.30f, 0.22f);                          // the two-top
        box(tx, 0.36f, tz, 0.05f, 0.36f, 0.05f, 0.28f, 0.26f, 0.26f);
        const float mx = ramen::kOrderManX;
        box(mx, 0.66f, tz, 0.16f, 0.26f, 0.12f, 0.24f, 0.26f, 0.34f);                          // him, sitting, in a cardigan
        box(mx, 1.04f, tz, 0.11f, 0.12f, 0.11f, 0.78f, 0.62f, 0.50f);
        box(mx - 0.11f, 1.06f, tz, 0.01f, 0.03f, 0.09f, 0.20f, 0.20f, 0.22f);                  // his glasses
        box(tx + 0.18f, 0.76f, tz + 0.10f, 0.10f, 0.005f, 0.14f, 0.94f, 0.92f, 0.86f);          // the list, folded many times
        if (!run.active || run.carrier < 0) {                                                  // his bowl, on the table
          box(tx - 0.08f, 0.79f, tz, 0.09f, 0.04f, 0.09f, br, bg, bb);
        }
      }
      {
        const float sx = ramen::kOrderStoolX, sz = ramen::kOrderStoolZ;                        // the stool, glowing while it waits for you
        const float lit = run.active ? 0.70f : pulse;
        box(sx, 0.30f, sz, 0.18f, 0.03f, 0.18f, 0.66f * lit, 0.50f * lit, 0.30f * lit);
        box(sx, 0.14f, sz, 0.03f, 0.14f, 0.03f, 0.36f, 0.34f, 0.32f);
      }
      if (run.active) {
        const float lx = ramen::kOrderLampX, lz = ramen::kOrderLampZ;                          // the heat lamp over the pass
        if (ramen::npcVisible(lx, lz, 1.4f, currentCameraFrame, aspect, marketProjection)) {
          box(lx, 2.30f, lz, 0.30f, 0.06f, 0.20f, 0.30f, 0.28f, 0.26f);
          box(lx, 2.22f, lz, 0.24f, 0.02f, 0.14f, 0.98f * pulse, 0.46f * pulse, 0.16f * pulse);
          box(lx, 0.02f, lz, ramen::kOrderLampRadius * 0.7f, 0.005f, ramen::kOrderLampRadius * 0.7f, 0.50f * pulse, 0.22f * pulse, 0.08f * pulse); // its warm pool on the floor
        }
        const float ix = ramen::kOrderIceX, iz = ramen::kOrderIceZ;                            // the ice chest in the corner
        if (ramen::npcVisible(ix, iz, 1.4f, currentCameraFrame, aspect, marketProjection)) {
          contactShadow(ix, iz, 0.50f, 0.34f);
          box(ix, 0.30f, iz, 0.44f, 0.30f, 0.30f, 0.62f, 0.78f, 0.88f);
          box(ix, 0.62f, iz, 0.44f, 0.02f, 0.30f, 0.86f * pulse, 0.94f * pulse, 0.98f * pulse);
          box(ix, 0.02f, iz, ramen::kOrderIceRadius * 0.7f, 0.005f, ramen::kOrderIceRadius * 0.7f, 0.20f * pulse, 0.34f * pulse, 0.46f * pulse); // its cold pool on the floor
        }
        if (run.carrier >= 0 && (presence & (1u << static_cast<unsigned>(run.carrier))) != 0) { // his bowl, over its carrier's head
          const auto& w = world.walkers[static_cast<std::size_t>(run.carrier)];
          box(w.x, 2.05f, w.z, 0.10f, 0.05f, 0.10f, br, bg, bb);
          if (run.temp >= 78.f) box(w.x, 2.24f + 0.05f * pulse, w.z, 0.03f, 0.06f, 0.03f, 0.92f * pulse, 0.92f * pulse, 0.92f * pulse); // steam
          if (run.temp <= 12.f) box(w.x, 2.12f, w.z, 0.11f, 0.01f, 0.11f, 0.92f, 0.96f, 1.00f);  // frost
        }
      }
    }
    // Teddy's Pickup (pickup_court.h): the Canal court is always
    // painted (baseline, five rings) with a hoop past the north edge and
    // a ball rack at the edge of the court; Teddy stands at the top of
    // the key 5 to 10 PM.
    // While he calls, the called ring is lit so the target reads at a
    // glance, not only from the banner. Flat paint and overhead hoop:
    // nothing here blocks the walk.
    if (world.area == ramen::AreaId::Canal) {
      const auto& court = session.pickup;
      const int called = court.active ? court.target() : -1;
      const float pulse = 0.80f + 0.20f * std::sin(static_cast<float>(npcTicks) * 0.25f);
      box(-3.2f, 0.004f, -8.92f, 2.20f, 0.004f, 0.03f, 0.88f, 0.86f, 0.80f);           // baseline
      box(-3.2f, 0.004f, -8.10f, 0.50f, 0.004f, 0.82f, 0.46f, 0.20f, 0.18f);           // painted lane
      for (int r = 0; r < ramen::kPickupSpotCount; ++r) {
        const auto& ring = ramen::kPickupSpots[static_cast<std::size_t>(r)];
        const bool lit = r == called;
        const float cr = lit ? 0.98f * pulse : 0.86f, cg = lit ? 0.70f * pulse : 0.84f, cb = lit ? 0.22f * pulse : 0.78f;
        const float y = lit ? 0.008f : 0.006f, half = 0.40f, line = 0.035f;
        box(ring.x, y, ring.z - half, half, 0.004f, line, cr, cg, cb);
        box(ring.x, y, ring.z + half, half, 0.004f, line, cr, cg, cb);
        box(ring.x - half, y, ring.z, line, 0.004f, half, cr, cg, cb);
        box(ring.x + half, y, ring.z, line, 0.004f, half, cr, cg, cb);
      }
      if (ramen::npcVisible(-3.2f, -9.6f, 3.2f, currentCameraFrame, aspect, marketProjection)) {
        box(-3.2f, 1.50f, -9.80f, 0.06f, 1.50f, 0.06f, 0.30f, 0.32f, 0.34f);          // pole
        box(-3.2f, 2.78f, -9.62f, 0.50f, 0.32f, 0.03f, 0.86f, 0.86f, 0.84f);          // backboard
        box(-3.2f, 2.70f, -9.59f, 0.16f, 0.12f, 0.005f, 0.70f, 0.22f, 0.18f);         // backboard square
        box(-3.2f, 2.44f, -9.40f, 0.20f, 0.015f, 0.17f, 0.92f, 0.42f, 0.14f);         // rim
        box(-3.2f, 2.30f, -9.40f, 0.14f, 0.12f, 0.12f, 0.88f, 0.88f, 0.86f);          // net
      }
      const float rx = -2.10f, rz = -5.50f;
      if (ramen::npcVisible(rx, rz, 1.2f, currentCameraFrame, aspect, marketProjection)) {
        contactShadow(rx, rz, 0.34f, 0.22f);
        box(rx, 0.30f, rz, 0.30f, 0.02f, 0.16f, 0.34f, 0.36f, 0.38f);                 // rack shelf
        box(rx - 0.28f, 0.22f, rz, 0.02f, 0.22f, 0.14f, 0.34f, 0.36f, 0.38f);
        box(rx + 0.28f, 0.22f, rz, 0.02f, 0.22f, 0.14f, 0.34f, 0.36f, 0.38f);
        for (int b = 0; b < 3; ++b) box(rx - 0.16f + 0.16f * static_cast<float>(b), 0.40f, rz, 0.07f, 0.07f, 0.07f, 0.84f, 0.40f, 0.14f); // balls
        box(rx + 0.10f, 0.52f, rz + 0.17f, 0.12f, 0.08f, 0.004f, 0.92f, 0.90f, 0.82f);  // taped card
      }
      if (ramen::pickupOpen(session.clock.hour()) &&
          ramen::npcVisible(ramen::kPickupTeddyX - 0.55f, ramen::kPickupTeddyZ, ramen::kPickupTeddyLook.height, currentCameraFrame, aspect, marketProjection))
        drawNpc(ramen::kPickupTeddyX - 0.55f, ramen::kPickupTeddyZ, ramen::kPickupTeddyLook, npcTicks);
    }
    // The pressure suit's scraps (pressure_suit.h): small, odd things on
    // the ground until a press picks them up. Each sits on a pale patch
    // so it reads as something to look at, not as scenery.
    for (int g = 0; g < ramen::kGearScrapCount; ++g) {
      const auto& scrap = ramen::kGearScraps[static_cast<std::size_t>(g)];
      if (scrap.area != world.area || session.gear.scrapFound(g)) continue;
      if (!ramen::npcVisible(scrap.x, scrap.z, 0.6f, currentCameraFrame, aspect, marketProjection)) continue;
      contactShadow(scrap.x, scrap.z, 0.26f, 0.20f);
      const float glint = 0.88f + 0.12f * std::sin(static_cast<float>(npcTicks) * 0.07f + static_cast<float>(g));
      if (g == 0) {        // the football bladder, split
        box(scrap.x, 0.07f, scrap.z, 0.16f, 0.06f, 0.10f, 0.52f * glint, 0.30f * glint, 0.18f * glint);
        box(scrap.x + 0.02f, 0.13f, scrap.z, 0.10f, 0.006f, 0.012f, 0.86f, 0.80f, 0.70f); // the split seam
      } else if (g == 1) { // the donation bin with the girdle over its lip
        box(scrap.x, 0.40f, scrap.z - 0.18f, 0.26f, 0.40f, 0.16f, 0.30f, 0.44f, 0.36f);
        box(scrap.x, 0.70f, scrap.z - 0.02f, 0.16f, 0.10f, 0.03f, 0.86f * glint, 0.70f * glint, 0.62f * glint);
      } else {             // the tailor's scrap box, a brass zipper on top
        box(scrap.x, 0.16f, scrap.z, 0.22f, 0.16f, 0.16f, 0.62f, 0.50f, 0.34f);
        box(scrap.x, 0.33f, scrap.z, 0.18f, 0.008f, 0.018f, 0.92f * glint, 0.74f * glint, 0.30f * glint);
      }
    }
    // The Stolen Broth (stolen_broth_case.h): while the case is open,
    // the rival's cart, the supplier's crates and the bench box stand in
    // their districts until taken. The cart and the dock show a lit
    // lantern only in their hours.
    if (ramen::brothCaseLive(session.quests)) {
      const int hr = session.clock.hour();
      for (int be = 0; be < ramen::kBrothEvidenceCount; ++be) {
        const auto& d = ramen::kBrothEvidence[static_cast<std::size_t>(be)];
        if (d.area != world.area || ramen::brothEvidenceHeld(session.quests, be)) continue;
        if (!ramen::npcVisible(d.x, d.z, 1.3f, currentCameraFrame, aspect, marketProjection)) continue;
        const bool open = ramen::brothEvidenceOpen(d, hr);
        contactShadow(d.x, d.z, .55f, .36f);
        if (be == ramen::kRivalBroth) {        // a broth cart with a stockpot
          box(d.x, 0.36f, d.z, 0.48f, 0.36f, 0.30f, d.r, d.g, d.b);
          box(d.x, 0.86f, d.z, 0.20f, 0.14f, 0.20f, 0.62f, 0.62f, 0.66f);
          box(d.x, 1.18f, d.z, 0.56f, 0.04f, 0.38f, 0.28f, 0.22f, 0.18f);
        } else if (be == ramen::kSupplierBones) { // stacked crates on a dock
          box(d.x - 0.22f, 0.22f, d.z, 0.22f, 0.22f, 0.22f, 0.52f, 0.40f, 0.26f);
          box(d.x + 0.22f, 0.22f, d.z, 0.22f, 0.22f, 0.22f, 0.52f, 0.40f, 0.26f);
          box(d.x, 0.62f, d.z, 0.22f, 0.18f, 0.22f, d.r, d.g, d.b);
        } else {                                // a bench with a tin box under it
          box(d.x, 0.40f, d.z, 0.60f, 0.04f, 0.20f, 0.42f, 0.30f, 0.18f);
          box(d.x - 0.52f, 0.20f, d.z, 0.04f, 0.20f, 0.18f, 0.24f, 0.24f, 0.26f);
          box(d.x + 0.52f, 0.20f, d.z, 0.04f, 0.20f, 0.18f, 0.24f, 0.24f, 0.26f);
          box(d.x + 0.10f, 0.10f, d.z, 0.14f, 0.08f, 0.10f, d.r, d.g, d.b);
        }
        if (open && be != ramen::kEmployeeNotes) {
          const float glow = 0.85f + 0.15f * std::sin(static_cast<float>(npcTicks) * 0.08f);
          box(d.x + 0.45f, 1.05f, d.z + 0.25f, 0.06f, 0.08f, 0.06f, 0.98f * glow, 0.78f * glow, 0.32f * glow);
        }
      }
    }
    // The Recipe of Someone Who Is Gone (recipe_trail.h): while the
    // chef's search is on, each unfound trace of the dish stands in its
    // district with a slow glint above it, so a player who reached the
    // right street can spot it. Found traces are gone.
    if (ramen::recipeQuestLive(session.quests)) {
      const float glint = 0.70f + 0.30f * std::sin(static_cast<float>(npcTicks) * 0.06f);
      for (int rt = 0; rt < ramen::kRecipeTraceCount; ++rt) {
        const auto& t = ramen::kRecipeTraces[static_cast<std::size_t>(rt)];
        if (t.area != world.area || ramen::recipeTraceFound(session.quests, rt)) continue;
        if (!ramen::npcVisible(t.x, t.z, 1.2f, currentCameraFrame, aspect, marketProjection)) continue;
        contactShadow(t.x, t.z, .45f, .30f);
        if (rt == 0) {        // the ladle on a nail under the footbridge
          box(t.x, 0.80f, t.z, 0.06f, 0.80f, 0.06f, 0.36f, 0.28f, 0.20f);
          box(t.x + 0.10f, 1.05f, t.z + 0.07f, 0.02f, 0.22f, 0.02f, t.r, t.g, t.b);
          box(t.x + 0.10f, 0.80f, t.z + 0.07f, 0.09f, 0.05f, 0.09f, t.r, t.g, t.b);
        } else if (rt == 1) { // the menu board leaning in a doorway
          box(t.x, 0.52f, t.z, 0.42f, 0.50f, 0.03f, t.r, t.g, t.b);
          box(t.x, 0.70f, t.z + 0.04f, 0.30f, 0.04f, 0.01f, 0.86f, 0.84f, 0.78f);
          box(t.x, 0.52f, t.z + 0.04f, 0.18f, 0.03f, 0.01f, 0.92f, 0.92f, 0.90f);
        } else if (rt == 2) { // the noticeboard with the supper page
          box(t.x - 0.30f, 0.55f, t.z, 0.04f, 0.55f, 0.04f, 0.32f, 0.24f, 0.16f);
          box(t.x + 0.30f, 0.55f, t.z, 0.04f, 0.55f, 0.04f, 0.32f, 0.24f, 0.16f);
          box(t.x, 1.02f, t.z, 0.38f, 0.28f, 0.03f, 0.40f, 0.30f, 0.20f);
          box(t.x, 1.02f, t.z + 0.04f, 0.12f, 0.16f, 0.01f, t.r, t.g, t.b);
        } else {              // the old diner booth on the sidewalk
          box(t.x, 0.24f, t.z, 0.55f, 0.24f, 0.26f, t.r, t.g, t.b);
          box(t.x, 0.70f, t.z - 0.22f, 0.55f, 0.30f, 0.05f, t.r, t.g, t.b);
          box(t.x, 0.49f, t.z + 0.02f, 0.50f, 0.02f, 0.22f, 0.86f, 0.84f, 0.80f);
        }
        box(t.x, 1.75f, t.z, 0.05f * glint, 0.05f * glint, 0.05f * glint, 0.98f * glint, 0.92f * glint, 0.70f * glint);
      }
    }
    // Noodles in the Storm (storm_delivery.h): 3D delivery doorway beacons,
    // Market loading-dock umbrella rally ring, and thermal bowl heat gauges.
    if (session.stormRun.active) {
      const auto& sr = session.stormRun;
      const float pulse = 0.80f + 0.20f * std::sin(static_cast<float>(npcTicks) * 0.20f);
      const float bob = 0.09f * std::sin(static_cast<float>(npcTicks) * 0.14f);
      const float heatFrac = sr.budgetTicks > 0 ? std::clamp(static_cast<float>(sr.ticksLeft) / static_cast<float>(sr.budgetTicks), 0.f, 1.f) : 0.f;
      // 1. Rally spot at the Market loading dock (umbrella cluster + hold progress bar)
      if (sr.rallyPending() && world.area == ramen::kStormRallySpot.area) {
        const float rx = ramen::kStormRallySpot.x, rz = ramen::kStormRallySpot.z;
        const float holdFrac = std::clamp(static_cast<float>(sr.rallyTicks) / static_cast<float>(ramen::kStormRallyHoldTicks), 0.f, 1.f);
        const float h = 1.15f;
        box(rx, 0.010f, rz - h, h, 0.006f, 0.045f, 0.30f, 0.86f * pulse, 0.98f * pulse);
        box(rx, 0.010f, rz + h, h, 0.006f, 0.045f, 0.30f, 0.86f * pulse, 0.98f * pulse);
        box(rx - h, 0.010f, rz, 0.045f, 0.006f, h, 0.30f, 0.86f * pulse, 0.98f * pulse);
        box(rx + h, 0.010f, rz, 0.045f, 0.006f, h, 0.30f, 0.86f * pulse, 0.98f * pulse);
        // Neighbor umbrellas
        for (int u = 0; u < 3; ++u) {
          const float ux = rx - 0.55f + 0.55f * static_cast<float>(u), uz = rz - 0.35f + 0.22f * static_cast<float>(u % 2);
          box(ux, 0.52f, uz, 0.025f, 0.52f, 0.025f, 0.24f, 0.24f, 0.26f);
          box(ux, 1.06f, uz, 0.34f, 0.06f, 0.34f, u == 0 ? 0.90f : (u == 1 ? 0.24f : 0.96f), u == 1 ? 0.66f : 0.32f, u == 1 ? 0.88f : 0.20f);
        }
        if (holdFrac > 0.01f) {
          box(rx, 1.52f, rz, 0.65f, 0.05f, 0.05f, 0.16f, 0.18f, 0.22f);
          box(rx - 0.65f * (1.f - holdFrac), 1.52f, rz + 0.02f, 0.65f * holdFrac, 0.055f, 0.055f, 0.30f, 0.95f, 0.72f);
        }
      }
      // 2. Delivery doorway beacons in the current district
      for (int s = 0; s < ramen::kStormBowls; ++s) {
        const auto& st = sr.stops[static_cast<std::size_t>(s)];
        if (st.area != world.area) continue;
        const bool done = sr.delivered[static_cast<std::size_t>(s)];
        const float h = 0.95f;
        const float cr = done ? 0.32f : 1.0f * pulse, cg = done ? 0.90f : 0.72f * pulse, cb = done ? 0.48f : 0.20f;
        box(st.x, 0.010f, st.z - h, h, 0.006f, 0.045f, cr, cg, cb);
        box(st.x, 0.010f, st.z + h, h, 0.006f, 0.045f, cr, cg, cb);
        box(st.x - h, 0.010f, st.z, 0.045f, 0.006f, h, cr, cg, cb);
        box(st.x + h, 0.010f, st.z, 0.045f, 0.006f, h, cr, cg, cb);
        // Doorstep lantern post + hovering/settled ramen bowl
        box(st.x + 0.62f, 0.65f, st.z, 0.04f, 0.65f, 0.04f, 0.28f, 0.22f, 0.18f);
        box(st.x + 0.62f, 1.36f, st.z, 0.12f, 0.15f, 0.12f, cr, cg, cb);
        const float by = done ? 0.14f : (1.15f + bob);
        box(st.x, by, st.z, 0.22f, 0.10f, 0.22f, 0.86f, 0.26f, 0.18f); // lacquer ramen bowl
        box(st.x, by + 0.09f, st.z, 0.19f, 0.03f, 0.19f, 0.96f, 0.84f, 0.48f); // hot broth top
        if (!done) box(st.x, 1.75f + bob, st.z, 0.10f, 0.14f, 0.10f, 1.0f, 0.84f, 0.24f); // quest diamond
      }
      // 3. Thermal bowl heat indicator floating behind lead walker
      for (unsigned i = 0; i < 12; ++i) {
        if ((presence & (1u << i)) == 0 || session.companions.isCompanion(static_cast<int>(i))) continue;
        const float wx = world.walkers[i].x, wz = world.walkers[i].z;
        const float hr = 0.25f + 0.75f * heatFrac, hg = 0.45f + 0.35f * heatFrac, hb = 0.92f - 0.72f * heatFrac;
        for (int b = 0; b < ramen::kStormBowls; ++b) {
          if (sr.delivered[static_cast<std::size_t>(b)]) continue;
          const float bx = wx - 0.28f + 0.28f * static_cast<float>(b);
          box(bx, 1.92f, wz, 0.10f, 0.07f, 0.10f, hr, hg, hb);
        }
        box(wx, 2.10f, wz, 0.48f, 0.035f, 0.035f, 0.16f, 0.16f, 0.20f);
        box(wx - 0.48f * (1.f - heatFrac), 2.10f, wz + 0.01f, 0.48f * heatFrac, 0.04f, 0.04f, hr, hg, hb);
        break;
      }
    }
    // Fourth Egg Syndrome (fourth_egg_march.h): 3D marching activist crowd with
    // 4-ajitama picket signs, floating Spirit gauge, and venue speech podium.
    if (session.eggMarch.active) {
      const auto& em = session.eggMarch;
      const float pulse = 0.80f + 0.20f * std::sin(static_cast<float>(npcTicks) * 0.18f);
      const float spiritFrac = std::clamp(static_cast<float>(em.spirit) / static_cast<float>(ramen::kMarchSpiritMax), 0.f, 1.f);
      if (em.area == world.area && ramen::npcVisible(em.x, em.z, 2.2f, currentCameraFrame, aspect, marketProjection)) {
        const float offsets[4][2] = {{-0.42f, -0.35f}, {0.42f, -0.35f}, {-0.38f, 0.35f}, {0.38f, 0.35f}};
        for (int m = 0; m < 4; ++m) {
          const float mx = em.x + offsets[m][0], mz = em.z + offsets[m][1];
          const float stride = em.following ? 0.06f * std::sin(static_cast<float>(npcTicks) * 0.22f + static_cast<float>(m) * 1.4f) : 0.f;
          contactShadow(mx, mz, 0.28f, 0.22f);
          box(mx, 0.42f + std::abs(stride), mz, 0.17f, 0.36f, 0.14f, m % 2 == 0 ? 0.82f : 0.26f, m % 2 == 0 ? 0.34f : 0.56f, 0.24f); // activist coat
          box(mx, 0.92f + std::abs(stride), mz, 0.13f, 0.13f, 0.13f, 0.88f, 0.72f, 0.58f); // head
          // Wooden picket stick + FOUR EGGS placard
          box(mx + 0.22f, 0.95f + stride, mz, 0.025f, 0.55f, 0.025f, 0.48f, 0.34f, 0.20f);
          box(mx + 0.22f, 1.48f + stride, mz, 0.24f, 0.16f, 0.025f, 0.96f, 0.92f, 0.80f);
          // 4 golden ajitama dots on placard
          for (int e = 0; e < 4; ++e) {
            box(mx + 0.10f + 0.08f * static_cast<float>(e), 1.48f + stride, mz + 0.03f, 0.028f, 0.038f, 0.01f, 0.96f, 0.72f, 0.14f);
          }
        }
        // Overhead 3D Spirit Bar above the march
        const float sr = em.following ? 0.30f : 0.96f * pulse, sg = em.following ? 0.90f : 0.34f, sb = 0.36f;
        box(em.x, 1.98f, em.z, 0.72f, 0.05f, 0.05f, 0.16f, 0.16f, 0.20f);
        box(em.x - 0.72f * (1.f - spiritFrac), 1.98f, em.z + 0.02f, 0.72f * spiritFrac, 0.055f, 0.055f, sr, sg, sb);
      }
      // Venue speech ring & wooden podium when in the target district
      if (em.venue.area == world.area) {
        const float vx = em.venue.x, vz = em.venue.z, h = 1.45f;
        const float spFrac = std::clamp(static_cast<float>(em.speechTicks) / static_cast<float>(ramen::kSpeechTicks), 0.f, 1.f);
        box(vx, 0.010f, vz - h, h, 0.006f, 0.05f, 0.98f * pulse, 0.78f * pulse, 0.24f);
        box(vx, 0.010f, vz + h, h, 0.006f, 0.05f, 0.98f * pulse, 0.78f * pulse, 0.24f);
        box(vx - h, 0.010f, vz, 0.05f, 0.006f, h, 0.98f * pulse, 0.78f * pulse, 0.24f);
        box(vx + h, 0.010f, vz, 0.05f, 0.006f, h, 0.98f * pulse, 0.78f * pulse, 0.24f);
        box(vx, 0.32f, vz, 0.32f, 0.32f, 0.26f, 0.54f, 0.36f, 0.20f); // wooden soapbox podium
        box(vx, 1.85f, vz, 0.11f, 0.15f, 0.11f, 1.0f, 0.84f * pulse, 0.24f); // venue beacon
        if (spFrac > 0.01f) {
          box(vx, 2.15f, vz, 0.80f, 0.055f, 0.055f, 0.16f, 0.16f, 0.20f);
          box(vx - 0.80f * (1.f - spFrac), 2.15f, vz + 0.02f, 0.80f * spFrac, 0.06f, 0.06f, 0.32f, 0.96f, 0.54f);
        }
      }
    }
    // AAA Slice 3.1 + 3.2: Dusk glowing shop lanterns, diegetic street signs, waving ramen chefs & rising steam puffs
    {
      const int hr = session.clock.hour();
      const bool dusk = (hr >= 17 || hr < 6);
      if (dusk && (world.area == ramen::AreaId::Market || world.area == ramen::AreaId::Canal ||
                   world.area == ramen::AreaId::KelleySquare || world.area == ramen::AreaId::ShrewsburyStreet)) {
        const float glow = 0.85f + 0.15f * std::sin(static_cast<float>(npcTicks) * 0.08f);
        for (int li = -2; li <= 2; ++li) {
          const float lx = static_cast<float>(li) * 2.6f;
          box(lx, 2.35f, -7.8f, 0.16f, 0.22f, 0.16f, 0.98f * glow, (li % 2 == 0 ? 0.26f : 0.72f) * glow, 0.16f);
        }
      }
      // Diegetic street-sign posts at active cross-street links
      const auto& ad = ramen::kAreas[static_cast<std::size_t>(world.area)];
      if (ad.north != ramen::AreaId::Count) {
        box(1.35f, 0.85f, -8.35f, 0.05f, 0.85f, 0.05f, 0.22f, 0.24f, 0.26f);
        box(1.35f, 1.58f, -8.35f, 0.42f, 0.11f, 0.06f, 0.12f, 0.48f, 0.26f);
      }
      if (ad.south != ramen::AreaId::Count) {
        box(-1.35f, 0.85f, 8.35f, 0.05f, 0.85f, 0.05f, 0.22f, 0.24f, 0.26f);
        box(-1.35f, 1.58f, 8.35f, 0.42f, 0.11f, 0.06f, 0.12f, 0.48f, 0.26f);
      }
      // Lively open district ramen counters: waving chef + rising white steam puffs
      for (const auto& sh : ramen::kDistrictRamenShops) {
        if (sh.area != world.area) continue;
        if (sh.requiredBoss != ramen::BossId::Count &&
            !session.bossProgress.bosses[static_cast<std::size_t>(sh.requiredBoss)].defeated) continue;
        const float wave = std::sin(static_cast<float>(npcTicks) * 0.14f) * 0.14f;
        const float steamY = 1.25f + std::fmod(static_cast<float>(npcTicks) * 0.015f, 0.75f);
        box(sh.x, 0.55f, sh.z - 0.55f, 0.22f, 0.36f, 0.18f, 0.94f, 0.94f, 0.96f); // chef apron
        box(sh.x, 1.05f, sh.z - 0.55f, 0.16f, 0.16f, 0.16f, 0.90f, 0.76f, 0.64f); // chef head
        box(sh.x + 0.30f, 0.85f + wave, sh.z - 0.55f, 0.08f, 0.20f, 0.08f, 0.94f, 0.94f, 0.96f); // waving arm
        box(sh.x - 0.22f, steamY, sh.z - 0.25f, 0.12f, 0.12f, 0.12f, 0.94f, 0.96f, 0.98f); // rising steam puff
      }
    }
    // LIVING-WORCESTER-2 Phase 4: Painted Worcester WooBoxes & verified 508 heritage plaques
    for (const auto& wb : ramen::kWooBoxes) {
      if (wb.area != world.area) continue;
      const bool seen = (session.wooBoxes.foundMask & (1u << static_cast<unsigned>(wb.index))) != 0;
      contactShadow(wb.x, wb.z, 0.34f, 0.34f, 0.22f);
      box(wb.x, 0.08f, wb.z, 0.30f, 0.08f, 0.30f, 0.48f, 0.48f, 0.50f); // concrete base
      box(wb.x, 0.52f, wb.z, 0.25f, 0.38f, 0.25f, wb.colorR, wb.colorG, wb.colorB); // painted cabinet
      box(wb.x, 0.94f, wb.z, 0.27f, 0.04f, 0.27f, seen ? 0.96f : 0.72f, seen ? 0.82f : 0.74f, seen ? 0.24f : 0.78f); // cap
    }
    for (const auto& pq : ramen::kWave3Plaques) {
      if (pq.area != world.area) continue;
      contactShadow(pq.x, pq.z, 0.22f, 0.22f, 0.18f);
      box(pq.x, 0.36f, pq.z, 0.07f, 0.36f, 0.07f, 0.24f, 0.22f, 0.20f); // bronze post
      box(pq.x, 0.76f, pq.z, 0.24f, 0.14f, 0.05f, 0.82f, 0.68f, 0.36f); // heritage plaque
    }
    // Lived-in Worcester markers (worcester_markers.h): the art sits on
    // the walk bound (no collider needed); the read spot is a flat stone
    // set into the pavement, granite for a quiet place, bronze for a sign.
    for (const auto& wm : ramen::kWorcesterMarkers) {
      if (wm.area != world.area) continue;
      const auto art = ramen::markerArtBoxes(wm);
      for (int b = 0; b < art.count; ++b) {
        const auto& q = art.boxes[static_cast<std::size_t>(b)];
        box(q.x, q.y, q.z, q.hx, q.hy, q.hz, q.r, q.g, q.b);
      }
      const bool quietPlace = wm.kind == ramen::WorcesterMarkerKind::Quiet;
      box(wm.x, 0.015f, wm.z, 0.30f, 0.015f, 0.30f, quietPlace ? 0.22f : 0.66f, quietPlace ? 0.22f : 0.50f, quietPlace ? 0.24f : 0.26f);
    }
    // Neighborhood Worcester cats & dogs with walking paws, wagging tails, and petting hearts!
    for (int pi = 0; pi < session.streetPets.petCount(); pi++) {
      const auto& p = session.streetPets.pets[static_cast<std::size_t>(pi)];
      const bool isDog = (p.kind == ramen::PetKind::Dog);
      const float phase = std::isfinite(p.walkPhase) ? p.walkPhase : 0.f;
      const float stride = std::sin(phase) * (p.petAnimTicks > 0 ? 0.03f : 0.06f);
      const float bounce = p.petAnimTicks > 0 ? std::abs(std::sin(phase)) * 0.07f : std::abs(stride) * 0.35f;
      const float bodyY = (isDog ? 0.24f : 0.18f) + bounce;
      const float bodyLen = isDog ? 0.24f : 0.19f;
      const float bodyW = isDog ? 0.13f : 0.10f;
      const float bodyH = isDog ? 0.11f : 0.09f;
      const float facing = (p.dirX >= 0.f) ? 1.f : -1.f;
      contactShadow(p.x, p.z, bodyLen * 1.1f, bodyW * 1.1f, .18f);
      // Body & chest accent
      box(p.x, bodyY, p.z, bodyLen, bodyH, bodyW, p.coatR, p.coatG, p.coatB);
      box(p.x + facing * bodyLen * 0.45f, bodyY - 0.02f, p.z, bodyLen * 0.35f, bodyH * 0.7f, bodyW * 0.85f, p.accentR, p.accentG, p.accentB);
      // Head + snout/ears
      const float hx = p.x + facing * (bodyLen + 0.08f);
      const float hy = bodyY + (isDog ? 0.11f : 0.09f);
      box(hx, hy, p.z, isDog ? 0.11f : 0.09f, isDog ? 0.10f : 0.08f, isDog ? 0.10f : 0.08f, p.coatR, p.coatG, p.coatB);
      if (isDog) {
        box(hx + facing * 0.10f, hy - 0.02f, p.z, 0.06f, 0.05f, 0.06f, p.accentR, p.accentG, p.accentB); // dog snout
        box(hx - facing * 0.02f, hy + 0.02f, p.z - 0.09f, 0.04f, 0.07f, 0.03f, p.coatR * 0.7f, p.coatG * 0.7f, p.coatB * 0.7f); // floppy ear L
        box(hx - facing * 0.02f, hy + 0.02f, p.z + 0.09f, 0.04f, 0.07f, 0.03f, p.coatR * 0.7f, p.coatG * 0.7f, p.coatB * 0.7f); // floppy ear R
      } else {
        box(hx, hy + 0.09f, p.z - 0.05f, 0.03f, 0.05f, 0.025f, p.coatR, p.coatG, p.coatB); // pointed cat ear L
        box(hx, hy + 0.09f, p.z + 0.05f, 0.03f, 0.05f, 0.025f, p.coatR, p.coatG, p.coatB); // pointed cat ear R
      }
      // Four animated paws
      const float legH = isDog ? 0.12f : 0.09f;
      box(p.x + bodyLen * 0.55f + stride, legH * 0.5f, p.z - bodyW * 0.65f, 0.035f, legH * 0.5f, 0.035f, p.accentR, p.accentG, p.accentB);
      box(p.x + bodyLen * 0.55f - stride, legH * 0.5f, p.z + bodyW * 0.65f, 0.035f, legH * 0.5f, 0.035f, p.accentR, p.accentG, p.accentB);
      box(p.x - bodyLen * 0.55f - stride, legH * 0.5f, p.z - bodyW * 0.65f, 0.035f, legH * 0.5f, 0.035f, p.accentR, p.accentG, p.accentB);
      box(p.x - bodyLen * 0.55f + stride, legH * 0.5f, p.z + bodyW * 0.65f, 0.035f, legH * 0.5f, 0.035f, p.accentR, p.accentG, p.accentB);
      // Animated tail (wags rapidly when petted!)
      const float wag = std::sin(phase * (p.petAnimTicks > 0 ? 2.4f : 1.0f)) * (p.petAnimTicks > 0 ? 0.12f : 0.05f);
      box(p.x - facing * (bodyLen + 0.07f), bodyY + (isDog ? 0.09f : 0.15f), p.z + wag, 0.04f, isDog ? 0.08f : 0.13f, 0.035f, p.coatR, p.coatG, p.coatB);
      // Petting animation: floating warm pink/gold hearts rising above the pet!
      if (p.petAnimTicks > 0) {
        const float prog = 1.f - static_cast<float>(std::clamp(p.petAnimTicks, 0, ramen::kPetAnimDurationTicks)) / static_cast<float>(ramen::kPetAnimDurationTicks);
        const float heartY = bodyY + 0.45f + prog * 0.75f;
        box(p.x + std::sin(prog * 9.f) * 0.12f, heartY, p.z, 0.07f, 0.07f, 0.07f, 1.0f, 0.38f, 0.58f);
        box(p.x - std::sin(prog * 9.f) * 0.14f, heartY + 0.18f, p.z, 0.05f, 0.05f, 0.05f, 1.0f, 0.78f, 0.30f);
      }
    }
    // Market NPCs (PR #3): the Market regular as a person, not boxes,
    // plus the cook and the fortune panel. The old npcX box actors are
    // gone; the residents above cover the roster NPCs.
    const bool market = world.area == ramen::AreaId::Market;
    if (market) {
      const auto regOff = session.npcSeparationOffset(ramen::kSeparationMarketRegular);
      const auto cookOff = session.npcSeparationOffset(ramen::kSeparationMarketCook);
      const auto regLook = ramen::marketRegularLook();
      const auto cookLook = ramen::marketCookLook();
      if (ramen::npcVisible(ramen::kMarketRegularX + regOff.dx, ramen::kMarketRegularZ + regOff.dz, regLook.height, currentCameraFrame, aspect, marketProjection)) drawNpc(ramen::kMarketRegularX + regOff.dx, ramen::kMarketRegularZ + regOff.dz, regLook, npcTicks);
      box(ramen::kMarketRegularX + .4f + regOff.dx, .7f, ramen::kMarketRegularZ + regOff.dz, .2f, .08f, .2f, .8f, .58f, .2f);
      if (ramen::npcVisible(ramen::kMarketCookX + cookOff.dx, ramen::kMarketCookZ + cookOff.dz, cookLook.height, currentCameraFrame, aspect, marketProjection)) drawNpc(ramen::kMarketCookX + cookOff.dx, ramen::kMarketCookZ + cookOff.dz, cookLook, npcTicks);
      if (session.fortune.complete()) box(-5, .025f, 2, .65f, .02f, .5f, .48f, .46f, .42f);  // empty panel; the woman never returns
    }
    // City-life pedestrians (visual ambience only): the crowd is empty in
    // Technocopia interiors, so this draws nothing there. The separation
    // offsets apply at draw time without mutating or copying the crowd on
    // the resident path.
    if (graphicsMode >= 2) {
      const auto& peds = session.pedestrians;
      for (int i = 0; i < peds.count; i++) {
        const auto& p = peds.pedestrians[static_cast<std::size_t>(i)];
        const auto& pedLook = peds.looks[static_cast<std::size_t>(i)];
        const auto off = session.npcSeparationOffset(ramen::kSeparationPedestrianBase + i);
        if (!drawResidentNpc(ramen::npcMeshCacheEntryPedestrian(pedLook), p.x + off.dx, p.z + off.dz, ramen::pedestrianBob(p, npcTicks))) {
          auto shifted = p; shifted.x += off.dx; shifted.z += off.dz;
          drawModel(ramen::cachedPedestrianModel(shifted, pedLook, npcTicks));
        }
      }
    } else {
      auto crowd = session.pedestrians;
      for (int i = 0; i < crowd.count; i++) {
        const auto off = session.npcSeparationOffset(ramen::kSeparationPedestrianBase + i);
        crowd.pedestrians[static_cast<std::size_t>(i)].x += off.dx;
        crowd.pedestrians[static_cast<std::size_t>(i)].z += off.dz;
      }
      drawPedestrianCrowd(crowd, npcTicks);
    }
    // Early-game wayfinding arrow under the lead present player, drawn
    // before the bodies so it sits on the ground.
    drawWayfindingArrow(presence);
    for(unsigned i=0;i<12;i++) if(presence&(1u<<i)) {
      contactShadow(world.walkers[i].x,world.walkers[i].z,.31f,.24f,.22f);
    }
    // Players as full models in exploration (PR #3), using the re-haul
    // articulated model via drawPlayer.
    if (session.completeGameMode) {
      // Phase 4: Diegetic Ajitama Toss Carnival Booth (Market & Shrewsbury St)
      if (ramen::areaHasAjitamaBooth(world.area)) {
        const float bx = ramen::kAjitamaBoothX, bz = ramen::kAjitamaBoothZ;
        box(bx, 0.42f, bz, 0.65f, 0.42f, 0.38f, 0.72f, 0.20f, 0.18f);
        box(bx - 0.55f, 1.05f, bz, 0.06f, 0.65f, 0.06f, 0.46f, 0.30f, 0.18f);
        box(bx + 0.55f, 1.05f, bz, 0.06f, 0.65f, 0.06f, 0.46f, 0.30f, 0.18f);
        box(bx, 1.72f, bz, 0.72f, 0.12f, 0.44f, 0.96f, 0.76f, 0.22f);
        box(bx, 1.12f, bz + 0.05f, 0.18f, 0.22f, 0.10f, 1.00f, 0.92f, 0.52f);
      }
      // Phase 4: Diegetic Practice Rooster Sparring Mat (Market)
      if (ramen::areaHasSparringMat(world.area)) {
        const float sx = ramen::kSparringMatX, sz = ramen::kSparringMatZ;
        box(sx, 0.025f, sz, 0.95f, 0.02f, 0.95f, 0.76f, 0.64f, 0.36f);
        box(sx, 0.55f, sz - 0.35f, 0.10f, 0.55f, 0.10f, 0.48f, 0.32f, 0.18f);
        box(sx, 1.12f, sz - 0.35f, 0.24f, 0.22f, 0.20f, 0.90f, 0.34f, 0.18f);
      }
    }
    for (int i = 0; i < 12; i++) if ((presence & (1u << i)) != 0) {
      const auto& p = world.walkers[static_cast<std::size_t>(i)];
      drawWalker(i,p.x,p.z,npcTicks,world.walkCycles[static_cast<std::size_t>(i)]);
      // Phase 4: Golden Winner Crown over Ajitama Challenge champion
      if (session.targetChallengeCrownPlayer == i) {
        box(p.x, 1.68f, p.z, 0.15f, 0.08f, 0.15f, 1.00f, 0.86f, 0.20f);
      }
      // Phase 4: Floating Co-op Emote Speech Diamond
      const auto em = session.coopEmotes.active[static_cast<std::size_t>(i)];
      if (em != ramen::CoopEmoteKind::None) {
        const float eb = 0.06f * std::sin(static_cast<float>(npcTicks) * 0.24f);
        const float er = (em == ramen::CoopEmoteKind::RamenTime) ? 0.98f : ((em == ramen::CoopEmoteKind::NeedEggs) ? 0.96f : 0.32f);
        const float eg = (em == ramen::CoopEmoteKind::RamenTime) ? 0.80f : ((em == ramen::CoopEmoteKind::NeedEggs) ? 0.42f : 0.90f);
        const float ebl= (em == ramen::CoopEmoteKind::RamenTime) ? 0.24f : ((em == ramen::CoopEmoteKind::NeedEggs) ? 0.32f : 0.96f);
        box(p.x, 1.82f + eb, p.z, 0.13f, 0.13f, 0.13f, er, eg, ebl);
      }
      if (session.streetPets.playerIsPetting(i)) {
        const float bob = 0.08f * std::sin(static_cast<float>(npcTicks) * 0.28f);
        box(p.x + 0.28f, 1.32f + bob, p.z, 0.14f, 0.14f, 0.14f, 1.00f, 0.45f, 0.58f);
      }
      // AAA Slice 4.1: scooter wheel-kick dust puffs while riding
      // Depth 6: only a real outdoor owned ride kicks dust; a corrupt
      // indoor/unowned riding flag drew puffs inside Technocopia.
      if (world.scooters[static_cast<std::size_t>(i)].riding && world.scooters[static_cast<std::size_t>(i)].owned && !world.inTechnocopia()) {
        const float phase = std::fmod(static_cast<float>(npcTicks + i * 7) * 0.12f, 1.0f);
        const float sz = 0.10f + 0.10f * (1.0f - phase);
        box(p.x - 0.12f * phase, 0.08f + 0.16f * phase, p.z + 0.26f + 0.35f * phase, sz, sz * 0.6f, sz, 0.86f, 0.84f, 0.78f);
      }
    }
    // AAA Slice 4.2: compact off-screen co-op teammate indicator pips around lead player
    int leadPlayer = -1;
    for (int i = 0; i < 12; i++) if ((presence & (1u << i)) != 0) { leadPlayer = i; break; }
    if (leadPlayer >= 0) {
      const auto& lp = world.walkers[static_cast<std::size_t>(leadPlayer)];
      for (int i = 0; i < 12; i++) {
        if (i == leadPlayer || (presence & (1u << i)) == 0) continue;
        const auto& tp = world.walkers[static_cast<std::size_t>(i)];
        const float dx = tp.x - lp.x, dz = tp.z - lp.z;
        const float dist = std::sqrt(dx * dx + dz * dz);
        if (dist > 5.5f) {
          const float inv = 1.0f / dist;
          const float px = lp.x + dx * inv * 1.45f;
          const float pz = lp.z + dz * inv * 1.45f;
          box(px, 0.16f, pz, 0.16f, 0.06f, 0.16f, 0.32f, 0.88f, 0.96f);
        }
      }
    }
  }
}
void drawRain() {
 if(!session.outdoors() || session.weather.particleCount()==0) return;
#if defined(RAMEN_BUILD_VULKAN_V5)
 if(vulkanBackendActive()) { // Batch D: rain drops as thin boxes at the shared weather positions (GLES draws clip-space lines; box streaks are the Vulkan equivalent)
  for(int i=0;i<session.weather.particleCount();i++) { const auto d=session.weather.drop(i); vkBox(d.x,std::min(6.f,d.y+.09f),d.z,.02f,.18f,.02f,.42f,.62f,.82f); }
  return;
 }
#endif
 flushBoxes();
 const auto batch=ramen::rainBatch(session.weather,aspect);
 glDepthMask(GL_FALSE);submitLegacy(batch.vertices.data(),batch.count,.42f,.62f,.82f,true);glDepthMask(GL_TRUE);
 glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,vbo);
}

#if defined(RAMEN_BUILD_VULKAN_V5)
// Vulkan wiring Batch C: world scene parity. District residency, the
// Market counter slot, and the R1 hall layers mirror their GLES
// counterparts with the same CPU derivations (shared DistrictEntry
// models, weatherHallModelFor revisions, marketHallLayerA) and
// separate Vulkan GPU-role state, so a mid-session Vulkan->GLES
// fallback never sees stale GLES slot roles. Resident uploads happen
// on draw (no chunked prefetch yet); every resident draw falls back
// to the per-frame model() path when the arena cannot take it.
bool vkDrawCurrentDistrict(ramen::AreaId area,float wet,unsigned presence) {
 auto& entry=districtEntry(area);
 ensureDistrictSplit(entry,area,wet);
 const auto players=cutawayPlayers(ramen::areaUsesCutaway(area)?presence:0u);
 const bool changed=entry.cutState.step(entry.split.groups,players.x.data(),players.z.data(),players.present.data(),12);
 if(!entry.currentValid || changed || ramen::stubMask(entry.cutState.stubbed)!=entry.currentStubMask) composeCurrentModel(entry,entry.cutState.stubbed);
 if(!entry.currentTagSafe) {
  drawModel(ramen::composeCutaway(entry.split,entry.cutState.stubbed));
  if(!entry.vista.parts.empty()) drawModel(entry.vista);
  return true;
 }
 const unsigned slot=ramen::districtCacheIndex(static_cast<unsigned>(area));
 if(vkRenderer->residentModel(slot,entry.currentRevision,entry.currentModel)) {
  vkRenderer->setActorPose(0.f,0.f,0.f,0.f,0.f,0.f);
  vkRenderer->drawResident(slot);
 } else drawModel(entry.currentModel);
 return true;
}
void vkDrawNeighborDistrict(ramen::AreaId area,float ox,float oz,float wet) {
 auto& entry=districtEntry(area);
 ensureNeighborModel(entry,area,wet);
 const unsigned slot=ramen::districtCacheIndex(static_cast<unsigned>(area));
 if(!entry.neighborTagSafe) {
  drawModel(ramen::transformModel(buildAreaSceneModel(area,wet,false),ox,0.f,oz,0.f));
  if(!entry.vista.parts.empty()) drawModel(ramen::transformModel(entry.vista,ox,0.f,oz,0.f));
  return;
 }
 // Interim after a crossing: the slot still holds the current-role
 // model; draw it resident at the neighbor offset (same rule as GLES).
 if(entry.currentValid && vkRenderer->residentCurrent(slot,entry.currentRevision)) {
  vkRenderer->setActorPose(ox,oz,0.f,0.f,0.f,0.f);
  vkRenderer->drawResident(slot);
  return;
 }
 if(vkRenderer->residentModel(slot,entry.neighborRevision,entry.neighborModel)) {
  vkRenderer->setActorPose(ox,oz,0.f,0.f,0.f,0.f);
  vkRenderer->drawResident(slot);
 } else drawModel(ramen::transformModel(entry.neighborModel,ox,0.f,oz,0.f));
}
void vkDrawCachedCounter(const ramen::Restaurant& r,unsigned presence) {
 static std::array<int,1+12*(1+ramen::kFoodCount)> old{};
 static ramen::Model model;static bool valid=false;static unsigned long long revision=0;
 std::array<int,1+12*(1+ramen::kFoodCount)> key{};key[0]=int(presence);size_t at=1;
 for(const auto& diner:r.diners) {key[at++]=diner.fullness;for(int item:diner.tray) key[at++]=item;}
 if(!valid||key!=old) {model=ramen::mergeModels(ramen::mergeModels(ramen::buildCounterModel(r,presence),ramen::buildMarketCounterPropsModel()),ramen::buildMarketInteriorModel());old=key;valid=true;++revision;}
 if(vkRenderer->residentModel(0,revision,model)) {
  vkRenderer->setActorPose(0.f,0.f,0.f,0.f,0.f,0.f);
  vkRenderer->drawResident(0);
 } else drawModel(model);
}
// R1 residency under Vulkan: Layer B (weather surfaces, slot 1) draws
// before Layer A (hall shell/dressing incl. the 81 marketDress parts,
// dedicated slot), matching the GLES queue order. Layer A uploads
// once per VkRenderer lifetime (constant revision; an arena reset
// re-uploads on the next draw); Layer B re-uploads only when the
// quantized weather revision changes. Both draw the same Model
// objects as GLES, so part presence matches by construction.
void vkDrawCachedMarketHall(float wet,const std::array<float,ramen::kMarketHallTiles.size()>& tileWet) {
 const auto weatherHall=weatherHallModelFor(wet,tileWet);
 if(vkRenderer->residentModel(1,weatherHall.second,*weatherHall.first)) {
  vkRenderer->setActorPose(0.f,0.f,0.f,0.f,0.f,0.f);
  vkRenderer->drawResident(1);
 } else drawModel(*weatherHall.first);
 if(vkRenderer->residentModel(ramen::v5::kVkHallLayerASlot,1,marketHallLayerA())) {
  vkRenderer->setActorPose(0.f,0.f,0.f,0.f,0.f,0.f);
  vkRenderer->drawResident(ramen::v5::kVkHallLayerASlot);
 } else drawModel(marketHallLayerA());
}
#endif
}extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_MainActivity_initialize(JNIEnv*,jobject) {
 { std::lock_guard<std::mutex> lock(arenaMutex); session.setProgressionV2(true); session.setLiveCoopActions(true); session.setChickenPressure(true); /* hardened opening fight, Boss 2026-12-08 */ session.arena.combatJuiceEnabled=true; session.autoCrossOpenStreets=true; session.setCompleteGameMode(true); }
 ramen::glState.reset(graphicsMode>=2);
 ramen::glState.frameCache=ramen::glState.enabled && ramen::rendererSwitch("framecache",true); // R1; 0 = previous call sequence
 gpu.coalesce=ramen::rendererSwitch("coalesce",true); actorBatchOrder=ramen::rendererSwitch("actorbatch",false); // default OFF pending Boss screenshot; setprop debug.ramen.actorbatch=1 enables // R2
 __android_log_print(ANDROID_LOG_INFO,"RamenGfx","renderer switches: framecache=%d coalesce=%d actorbatch=%d",ramen::glState.frameCache?1:0,gpu.coalesce?1:0,actorBatchOrder?1:0);
 // Previous context resources are reclaimed with their EGL context.
 const char* vs="#version 300 es\nlayout(location=0) in vec3 p; layout(location=1) in float shade; out float brightness; void main(){brightness=shade; gl_Position=vec4(p,1.0);}";
 const char* fs="#version 300 es\nprecision mediump float; uniform vec3 tint; in float brightness; out vec4 color; void main(){color=vec4(tint*brightness,1.0);}";
 GLuint v=shader(GL_VERTEX_SHADER,vs),f=shader(GL_FRAGMENT_SHADER,fs);
 if(!v || !f) { if(v) glDeleteShader(v); if(f) glDeleteShader(f); return false; }
 program=glCreateProgram(); glAttachShader(program,v); glAttachShader(program,f); glLinkProgram(program); glDeleteShader(v); glDeleteShader(f);
 GLint ok; glGetProgramiv(program,GL_LINK_STATUS,&ok); if(!ok) return false;
 tint=glGetUniformLocation(program,"tint");
 glGenVertexArrays(1,&vao); glBindVertexArray(vao); glGenBuffers(1,&vbo); glBindBuffer(GL_ARRAY_BUFFER,vbo);
 glBufferData(GL_ARRAY_BUFFER,ramen::kDecorativeEggs*144*sizeof(float),nullptr,GL_DYNAMIC_DRAW);
 glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,4*sizeof(float),nullptr); glEnableVertexAttribArray(0);
 glVertexAttribPointer(1,1,GL_FLOAT,GL_FALSE,4*sizeof(float),reinterpret_cast<const void*>(3*sizeof(float))); glEnableVertexAttribArray(1); glEnable(GL_DEPTH_TEST);
 glGenVertexArrays(1,&rainVao); glBindVertexArray(rainVao); glGenBuffers(1,&rainVbo); glBindBuffer(GL_ARRAY_BUFFER,rainVbo);
 glBufferData(GL_ARRAY_BUFFER,ramen::kRainMax*8*sizeof(float),nullptr,GL_DYNAMIC_DRAW);
 glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,4*sizeof(float),nullptr); glEnableVertexAttribArray(0);
 glVertexAttribPointer(1,1,GL_FLOAT,GL_FALSE,4*sizeof(float),reinterpret_cast<const void*>(3*sizeof(float))); glEnableVertexAttribArray(1);
 vertexStream.enabled=graphicsMode>0;
 if(vertexStream.enabled) vertexStream.initialize(); vertexStream.beforeColorDraw=prepareSceneTarget;
 gpu.stream=vertexStream.enabled?&vertexStream:nullptr;gpu.residentActors=graphicsMode>=2;
 gpu.copyBuffer=&glCopyBufferSubData; gpu.seatDraw=ramen::rendererSwitch("seatdraw",true); // R3: one draw per run of seats
 gpu.bossResident=ramen::rendererSwitch("bossresident",true); // R4: the Golden Chicken posed on the GPU
 gpu.forgeMorphWanted=ramen::rendererSwitch("forgemorph",true); // R5: Forge bosses from GPU-resident keyframes
 gpu.cullBackfaces=ramen::rendererSwitch("cull_backfaces",false); gpu.indexedStatic=ramen::rendererSwitch("indexed_static",false); // RT-11 (B): lossless indexed static caches; default OFF // lit-pass back-face culling of prepared static meshes; off until A/B'd on the Pixel
 const auto v5sw=ramen::v5::RendererV5Switches::loadFromProps(); // V5: hardware-validated Rounds 1-5 upgrades
 gpu.v5CvxBias=v5sw.shadowCvxBias; gpu.v5GroutRangeReduced=v5sw.groutRangeReduced;
 gpuBoxes.v5CvxBias=v5sw.shadowCvxBias;
 if(!gpu.initialize(shader)) return false;
 __android_log_print(ANDROID_LOG_INFO,"RamenGfx","renderer switches: seatdraw=%d (ready=%d) bossresident=%d (ready=%d) forgemorph=%d (ready=%d) v5_cvx=%d v5_grout=%d cull_backfaces=%d",gpu.seatDraw?1:0,gpu.seatReady?1:0,gpu.bossResident?1:0,gpu.bossReady?1:0,gpu.forgeMorphWanted?1:0,gpu.morphReady?1:0,gpu.v5CvxBias?1:0,gpu.v5GroutRangeReduced?1:0,gpu.cullBackfaces?1:0);
 ramen::npcMeshCacheInvalidate(); // EGL context (re)created: the CPU-side NPC mesh cache restarts empty, matching the reset GPU state.
 if(graphicsMode>=2 && !gpuBoxes.initialize(shader,&vertexStream)) return false;
 gpuTimeline.initialize(); gpuClock.initialize(); frameStats={}; refreshFrameStatsSink(); // P4: initialize() resets FrameStats; re-arm the telemetry sink.
 __android_log_print(ANDROID_LOG_INFO,"RamenGfx","GL_EXT_disjoint_timer_query=%d; nonblocking ring=8 stride=4",gpuClock.supported?1:0);
 // The present blit (render scaling): a fullscreen triangle sampling
 // the offscreen framebuffer. A failure here is not fatal: the frame
 // function renders directly when blitProgram is 0.
 fbo=0; fboTexture=0; fboDepth=0; fboW=0; fboH=0; // a lost context reclaimed the old framebuffer
 {
  const char* bvs="#version 300 es\nlayout(location=0) in vec2 p; layout(location=1) in vec2 uv; out vec2 vUv; void main(){vUv=uv; gl_Position=vec4(p,0.0,1.0);}";
  const char* bfs="#version 300 es\nprecision mediump float; uniform sampler2D tex; in vec2 vUv; out vec4 color; void main(){color=texture(tex,vUv);}";
  GLuint bv=shader(GL_VERTEX_SHADER,bvs),bf=shader(GL_FRAGMENT_SHADER,bfs);
  if(bv && bf) {
   blitProgram=glCreateProgram(); glAttachShader(blitProgram,bv); glAttachShader(blitProgram,bf); glLinkProgram(blitProgram); glDeleteShader(bv); glDeleteShader(bf);
   GLint ok=0; glGetProgramiv(blitProgram,GL_LINK_STATUS,&ok);
   if(!ok) { glDeleteProgram(blitProgram); blitProgram=0; }
   else {
    glUseProgram(blitProgram); glUniform1i(glGetUniformLocation(blitProgram,"tex"),0);
    static const float tri[]={-1,-1,0,0, 3,-1,2,0, -1,3,0,2};
    glGenVertexArrays(1,&blitVao); glBindVertexArray(blitVao); glGenBuffers(1,&blitVbo); glBindBuffer(GL_ARRAY_BUFFER,blitVbo);
    glBufferData(GL_ARRAY_BUFFER,sizeof(tri),tri,GL_STATIC_DRAW);
    glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,4*sizeof(float),nullptr); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,4*sizeof(float),reinterpret_cast<const void*>(2*sizeof(float))); glEnableVertexAttribArray(1);
   }
  } else { if(bv) glDeleteShader(bv); if(bf) glDeleteShader(bf); blitProgram=0; }
 }
 // Legacy and blit pipeline warm: one masked draw each, so their
 // first gameplay use never pays backend preparation. The scene and
 // box paths warm inside their own initialize calls.
 {
  GLint viewport[4]; glGetIntegerv(GL_VIEWPORT,viewport);
  const bool depthWas=glIsEnabled(GL_DEPTH_TEST)==GL_TRUE;
  glViewport(0,0,1,1); glDisable(GL_DEPTH_TEST);
  glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE); glDepthMask(GL_FALSE);
  static const float warmTri[]={0,0,0,1, 0,0,0,1, 0,0,0,1};
  glUseProgram(program); glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,vbo);
  glBufferSubData(GL_ARRAY_BUFFER,0,sizeof(warmTri),warmTri);
  glDrawArrays(GL_TRIANGLES,0,3);
  if(blitProgram) { glUseProgram(blitProgram); glBindVertexArray(blitVao); glDrawArrays(GL_TRIANGLES,0,3); }
  glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE); glDepthMask(GL_TRUE);
  glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);
  if(depthWas) glEnable(GL_DEPTH_TEST);
 }
 legacyState();
 __android_log_print(ANDROID_LOG_INFO,"RamenGfx","GPU %s | %s | %s; ES3 instancing and vertex lighting active",glGetString(GL_VENDOR),glGetString(GL_RENDERER),glGetString(GL_VERSION));
 return glGetError()==GL_NO_ERROR;
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_MainActivity_resize(JNIEnv*,jobject,jint w,jint h) { glViewport(0,0,w,h); aspect=h>0?float(w)/float(h):1; windowW=w>0?w:1; windowH=h>0?h:1; session.setViewAspect(aspect); /* Phase F: the Session fits the party to this aspect; resize and frame share the GL thread, so no mutex. */ }
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_MainActivity_frame(JNIEnv*,jobject,jfloat x,jfloat z,jboolean fire,jint steps) {
 marketProjection=false;
 for(int i=0;i<std::clamp(int(steps),0,6);++i) simulation.step(x,z,fire && i==0);
 glClearColor(.04f,.07f,.1f,1); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT); glUseProgram(program); glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,vbo);
 box(0,-.2f,0,8,.2f,6,.22f,.25f,.28f);
 box(0,.02f,3,1,.03f,1,.8f,.7f,.4f);
 box(simulation.x,.6f,simulation.z,.3f,.6f,.3f,.2f,.65f,.9f);
 if(simulation.health>0) {
  box(0,1,-2,.8f,1,.6f,.9f,.65f,.15f); box(0,2,-2.2f,.4f,.5f,.4f,1,.75f,.2f);
  box(0,1.9f,-2.8f,.2f,.15f,.3f,1,.3f,.1f);
  box(0,3,-2,float(simulation.health)/100,.08f,.08f,.8f,.1f,.1f);
 }
 for(const auto& e:simulation.eggs) if(e.active) box(e.x,.5f+2*e.age-2*e.age*e.age,e.z,.12f,.16f,.12f,ramen::kEggPickup.r,ramen::kEggPickup.g,ramen::kEggPickup.b);
 flushBoxes(); // The last color group would otherwise render one frame late.
 return simulation.inventory*1000+simulation.health;
}

extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_initialize(JNIEnv* env,jobject object) try {
 if(!Java_com_ramentime_game_MainActivity_initialize(env,object)) return JNI_FALSE;
 return upscaler.initialize()?JNI_TRUE:JNI_FALSE; // Upscaler milestone 1: rebuilds every GL object; the mode survives context loss.
} catch(const std::exception& error) {__android_log_print(ANDROID_LOG_ERROR,"RamenGfx","initialization failure: %s",error.what());return JNI_FALSE;}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_resize(JNIEnv* env,jobject object,jint w,jint h) {
 if(vulkanBackendActive()) { aspect=h>0?float(w)/float(h):1; windowW=w>0?w:1; windowH=h>0?h:1; session.setViewAspect(aspect); return; } // Vulkan owns presentation; begin() recreates the swapchain on extent change
 Java_com_ramentime_game_MainActivity_resize(env,object,w,h);
 upscaler.resize({w,h}); // Upscaler milestone 1: reallocates the scene target; aspect stays computed from the surface size.
}
// Vulkan wiring Batch A (additive JNIs; the 156/139 frame contract is untouched).
// Java asks once before creating its surface: true means build the Vulkan
// SurfaceView path, false keeps the GLSurfaceView/EGL path byte-identical.
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_vulkanBackendSelected(JNIEnv*,jobject) { return vulkanBackendWanted()?JNI_TRUE:JNI_FALSE; }
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_vulkanBackendActive(JNIEnv*,jobject) { return vulkanBackendActive()?JNI_TRUE:JNI_FALSE; }
// Surface handoff: the Java Surface becomes the ANativeWindow the Vulkan
// swapchain presents to. Fail-closed: any init failure destroys partial
// Vulkan state, latches Vulkan dead for the session, and returns false so
// Java recreates the surface on GLES in the same surface-created callback.
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_vulkanSurfaceCreated(JNIEnv* env,jobject,jobject surface) {
#if defined(RAMEN_BUILD_VULKAN_V5)
 if(!vulkanBackendWanted() || surface==nullptr) return JNI_FALSE;
 ANativeWindow* window=ANativeWindow_fromSurface(env,surface);
 if(window==nullptr) { vulkanDead=true; return JNI_FALSE; }
 try {
  vkRenderer=std::make_unique<ramen::v5::VkRendererV5>();
  vkRenderer->initialize(window); // vkCheck throws stay inside this try; nothing crosses the JNI boundary
 } catch(const std::exception& error) {
  __android_log_print(ANDROID_LOG_ERROR,"RamenGfx","Vulkan init failure, falling back to GLES: %s",error.what());
  vkRenderer.reset(); ANativeWindow_release(window); vulkanDead=true; renderBackend=RenderBackend::Gles; return JNI_FALSE;
 } catch(...) {
  __android_log_print(ANDROID_LOG_ERROR,"RamenGfx","Vulkan init failure (unknown), falling back to GLES");
  vkRenderer.reset(); ANativeWindow_release(window); vulkanDead=true; renderBackend=RenderBackend::Gles; return JNI_FALSE;
 }
 vkWindow=window; renderBackend=RenderBackend::Vulkan;
 __android_log_print(ANDROID_LOG_INFO,"RamenGfx","Vulkan backend active: %s",vkRenderer->deviceName().c_str());
 return JNI_TRUE;
#else
 (void)env; (void)surface; return JNI_FALSE;
#endif
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_vulkanSurfaceDestroyed(JNIEnv*,jobject) {
#if defined(RAMEN_BUILD_VULKAN_V5)
 vkRenderer.reset(); // swapchain teardown runs before the window is released
 if(vkWindow!=nullptr) { ANativeWindow_release(vkWindow); vkWindow=nullptr; }
#endif
 renderBackend=RenderBackend::Gles; // no surface owns presentation until the next surface-created chooses again
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_resetArena(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); if(!session.fortuneBlocking()) arena=makeArena(); }
// Arena identity (Arena + Boss Combat Milestone Phase 2a): per-arena
// dressing from the existing box vocabulary, keyed to the registry
// district/arenaId. Floor plates sit below the pad strips (top y 0.02 vs
// strip bottom 0.0125: overlapping volumes, no coplanar faces); edge props
// stand outside the movement clamp (z<=-5 or |x|>=7.5) so they never imply
// collision or block a dodge. All dressing is STATIC (no pulsing, per Feel
// Alive A21). Shapes and arrangements differ per arena, never hue alone.
// Verified by code inspection + device evidence owed (native.cpp is never
// host-compiled, so no host render covers scene dressing).
void drawArenaDressing(ramen::BossId id) {
 switch(id) {
  case ramen::BossId::KettleWarden: // Canal District pressure house: iron plates, brick stack, pipe, canal strip.
   box(0,.01f,0,14,.02f,9.5f,.23f,.24f,.26f);
   box(0,.015f,0,.15f,.01f,9.5f,.1f,.1f,.11f); box(0,.015f,-1.5f,14,.01f,.12f,.1f,.1f,.11f); box(0,.015f,2.f,14,.01f,.12f,.1f,.1f,.11f);
   box(-5.5f,1.5f,-6.f,2.f,3.f,1.2f,.45f,.22f,.16f);
   box(2.f,2.2f,-6.f,6.f,.35f,.35f,.35f,.35f,.38f); box(4.5f,1.1f,-6.f,.35f,2.2f,.35f,.35f,.35f,.38f);
   box(0,.02f,-5.2f,14,.02f,.8f,.2f,.45f,.55f);
   break;
  case ramen::BossId::CensusHen: // Downtown ledger office: ledger grid, filing cabinets, desk.
   box(0,.01f,0,14,.02f,9.5f,.32f,.3f,.26f);
   box(-3.5f,.015f,0,.08f,.01f,9.5f,.2f,.19f,.16f); box(0,.015f,0,.08f,.01f,9.5f,.2f,.19f,.16f); box(3.5f,.015f,0,.08f,.01f,9.5f,.2f,.19f,.16f);
   box(0,.015f,-1.5f,14,.01f,.08f,.2f,.19f,.16f); box(0,.015f,2.f,14,.01f,.08f,.2f,.19f,.16f);
   box(-6.f,.9f,-6.f,1.6f,1.8f,1.f,.4f,.42f,.45f); box(-4.f,.9f,-6.f,1.6f,1.8f,1.f,.38f,.4f,.43f);
   box(3.f,.55f,-6.f,3.f,1.1f,1.2f,.4f,.3f,.2f); box(3.f,1.15f,-6.f,3.4f,.1f,1.4f,.5f,.38f,.25f);
   break;
  case ramen::BossId::Glassbeak: // Worcester Common glass garden: glass panes, shard columns.
   box(-3.5f,.01f,-1.f,6.5f,.02f,4.5f,.75f,.85f,.88f); box(3.5f,.01f,-1.f,6.5f,.02f,4.5f,.7f,.82f,.86f);
   box(-3.5f,.01f,3.25f,6.5f,.02f,3.5f,.78f,.87f,.9f); box(3.5f,.01f,3.25f,6.5f,.02f,3.5f,.72f,.83f,.87f);
   box(-7.5f,1.2f,-5.5f,.5f,2.4f,.5f,.8f,.9f,.92f); box(-6.3f,.8f,-6.f,.4f,1.6f,.4f,.75f,.87f,.9f);
   box(7.5f,1.5f,-5.5f,.5f,3.f,.5f,.8f,.9f,.92f); box(6.3f,.6f,-6.f,.4f,1.2f,.4f,.75f,.87f,.9f);
   box(0,1.f,-6.5f,.6f,2.f,.6f,.82f,.91f,.93f);
   break;
  case ramen::BossId::RailConductor: // Union Station platform: stripes, safety line, clock, bench.
   box(0,.01f,0,14,.02f,9.5f,.42f,.4f,.37f);
   box(0,.015f,-3.5f,14,.01f,.3f,.85f,.7f,.2f);
   box(0,.015f,-1.f,14,.01f,.15f,.3f,.29f,.27f); box(0,.015f,1.f,14,.01f,.15f,.3f,.29f,.27f); box(0,.015f,3.f,14,.01f,.15f,.3f,.29f,.27f);
   box(-6.f,1.2f,-6.f,.25f,2.4f,.25f,.2f,.2f,.22f); box(-6.f,2.6f,-6.f,.9f,.9f,.15f,.9f,.88f,.8f);
   box(4.f,.4f,-6.f,2.5f,.8f,.8f,.35f,.25f,.15f); box(4.f,.9f,-6.35f,2.5f,.7f,.15f,.35f,.25f,.15f);
   break;
  case ramen::BossId::BrineMatriarch: // Quinsigamond shallows: water sheet, sand bars, reeds, dock.
   box(0,.01f,0,14,.02f,9.5f,.25f,.5f,.55f);
   box(-4.f,.015f,1.f,3.f,.01f,2.f,.75f,.68f,.5f); box(4.f,.015f,-2.f,3.f,.01f,2.f,.75f,.68f,.5f);
   box(-8.f,.8f,-3.f,.12f,1.6f,.12f,.3f,.5f,.25f); box(-8.3f,.7f,-2.f,.12f,1.4f,.12f,.32f,.52f,.26f);
   box(8.f,.8f,-3.f,.12f,1.6f,.12f,.3f,.5f,.25f); box(8.3f,.7f,-2.f,.12f,1.4f,.12f,.32f,.52f,.26f);
   box(-5.f,.5f,-6.f,.3f,1.f,.3f,.4f,.3f,.2f); box(5.f,.5f,-6.f,.3f,1.f,.3f,.4f,.3f,.2f); box(0,.55f,-6.f,11.f,.12f,.9f,.45f,.34f,.22f);
   break;
  case ramen::BossId::ChalkComb: // Clark geometry hall: slate, chalk grid + rectangle, chalkboard, pillars.
   box(0,.01f,0,14,.02f,9.5f,.18f,.19f,.22f);
   box(-3.5f,.015f,0,.08f,.01f,9.5f,.75f,.75f,.7f); box(3.5f,.015f,0,.08f,.01f,9.5f,.75f,.75f,.7f);
   box(0,.015f,-2.5f,6.f,.01f,.12f,.9f,.9f,.85f); box(0,.015f,2.5f,6.f,.01f,.12f,.9f,.9f,.85f);
   box(-3.f,.015f,0,.12f,.01f,5.f,.9f,.9f,.85f); box(3.f,.015f,0,.12f,.01f,5.f,.9f,.9f,.85f);
   box(0,1.4f,-6.5f,5.f,2.2f,.2f,.12f,.14f,.12f); box(0,.25f,-6.4f,5.f,.1f,.3f,.3f,.25f,.18f);
   box(-6.f,1.f,-6.f,.8f,2.f,.8f,.25f,.26f,.3f); box(6.f,1.f,-6.f,.8f,2.f,.8f,.25f,.26f,.3f);
   break;
  case ramen::BossId::LatticeBantam: // WPI machine shop: steel plates, machine frame, gear block, bench.
   box(0,.01f,0,14,.02f,9.5f,.35f,.36f,.38f);
   box(-3.5f,.015f,0,.1f,.01f,9.5f,.22f,.22f,.24f); box(3.5f,.015f,0,.1f,.01f,9.5f,.22f,.22f,.24f);
   box(0,.015f,-1.5f,14,.01f,.1f,.22f,.22f,.24f); box(0,.015f,2.f,14,.01f,.1f,.22f,.22f,.24f);
   box(-6.5f,.015f,-4.f,.25f,.01f,.25f,.2f,.2f,.22f); box(6.5f,.015f,4.f,.25f,.01f,.25f,.2f,.2f,.22f);
   box(-4.f,1.2f,-6.f,.4f,2.4f,.4f,.45f,.46f,.48f); box(-1.f,1.2f,-6.f,.4f,2.4f,.4f,.45f,.46f,.48f); box(-2.5f,2.5f,-6.f,3.4f,.4f,.4f,.45f,.46f,.48f);
   box(4.f,1.f,-6.f,2.f,2.f,.6f,.5f,.42f,.25f); box(6.5f,.5f,-5.5f,2.f,1.f,1.f,.4f,.32f,.22f);
   break;
  case ramen::BossId::BlizzardBroody: // Elm Park snowfield: snow sheet, ice patches, snow trees.
   box(0,.01f,0,14,.02f,9.5f,.88f,.9f,.92f);
   box(-3.f,.015f,-2.f,3.5f,.01f,2.5f,.65f,.8f,.88f); box(3.5f,.015f,2.f,3.f,.01f,2.f,.65f,.8f,.88f);
   box(-8.f,.5f,-4.f,.3f,1.f,.3f,.35f,.25f,.18f); box(-8.f,1.6f,-4.f,1.6f,1.6f,1.6f,.92f,.94f,.96f);
   box(8.f,.5f,-4.f,.3f,1.f,.3f,.35f,.25f,.18f); box(8.f,1.6f,-4.f,1.6f,1.6f,1.6f,.92f,.94f,.96f);
   box(0,.5f,-6.5f,.3f,1.f,.3f,.35f,.25f,.18f); box(0,1.6f,-6.5f,1.6f,1.6f,1.6f,.92f,.94f,.96f);
   break;
  case ramen::BossId::OrchardHen: // Green Hill orchard: grass, soil rows, fruit trees, fence.
   box(0,.01f,0,14,.02f,9.5f,.3f,.5f,.25f);
   box(0,.015f,-2.f,14,.01f,.6f,.4f,.3f,.2f); box(0,.015f,.5f,14,.01f,.6f,.4f,.3f,.2f); box(0,.015f,3.f,14,.01f,.6f,.4f,.3f,.2f);
   box(-7.f,.6f,-5.5f,.35f,1.2f,.35f,.4f,.3f,.2f); box(-7.f,1.8f,-5.5f,2.f,1.5f,2.f,.25f,.45f,.2f);
   box(-6.4f,1.8f,-5.f,.25f,.25f,.25f,.85f,.3f,.15f); box(-7.6f,1.6f,-5.9f,.25f,.25f,.25f,.85f,.3f,.15f);
   box(7.f,.6f,-5.5f,.35f,1.2f,.35f,.4f,.3f,.2f); box(7.f,1.8f,-5.5f,2.f,1.5f,2.f,.25f,.45f,.2f);
   box(7.6f,1.8f,-5.f,.25f,.25f,.25f,.85f,.3f,.15f); box(6.4f,1.6f,-5.9f,.25f,.25f,.25f,.85f,.3f,.15f);
   box(-3.f,.4f,-6.f,.2f,.8f,.2f,.5f,.4f,.28f); box(0,.4f,-6.f,.2f,.8f,.2f,.5f,.4f,.28f); box(3.f,.4f,-6.f,.2f,.8f,.2f,.5f,.4f,.28f); box(0,.6f,-6.f,6.4f,.12f,.12f,.5f,.4f,.28f);
   break;
  case ramen::BossId::ChimneyRooster: // Vernon Hill chimneyworks: soot plates, ash, chimney stacks, smoke.
   box(0,.01f,0,14,.02f,9.5f,.16f,.15f,.15f);
   box(-3.f,.015f,1.f,3.f,.01f,2.f,.45f,.44f,.43f); box(3.f,.015f,-2.f,2.5f,.01f,2.f,.45f,.44f,.43f);
   box(-5.f,2.f,-6.f,1.4f,4.f,1.4f,.4f,.2f,.16f); box(-5.f,4.2f,-6.f,1.7f,.4f,1.7f,.35f,.18f,.14f); box(-5.f,5.f,-6.f,1.f,1.2f,1.f,.6f,.6f,.6f);
   box(4.f,1.5f,-6.f,1.1f,3.f,1.1f,.4f,.2f,.16f); box(4.f,3.15f,-6.f,1.4f,.3f,1.4f,.35f,.18f,.14f); box(4.f,3.9f,-6.f,.8f,1.f,.8f,.6f,.6f,.6f);
   break;
  case ramen::BossId::Bellringer: // Holy Cross bell tower: stone checker, tower + bell, columns.
   box(0,.01f,0,14,.02f,9.5f,.45f,.43f,.4f);
   box(-3.5f,.015f,-2.f,3.f,.01f,3.f,.38f,.36f,.33f); box(3.5f,.015f,2.5f,3.f,.01f,3.f,.38f,.36f,.33f);
   box(0,2.f,-6.5f,2.2f,4.f,2.2f,.5f,.46f,.4f); box(0,4.4f,-6.5f,1.2f,1.f,1.2f,.85f,.7f,.3f); box(0,5.1f,-6.5f,2.6f,.3f,2.6f,.45f,.4f,.35f);
   box(-6.5f,1.2f,-5.5f,.7f,2.4f,.7f,.55f,.52f,.47f); box(6.5f,1.2f,-5.5f,.7f,2.4f,.7f,.55f,.52f,.47f);
   break;
  case ramen::BossId::ArchivistChick: // Downtown library stacks: wood strips, book stacks, shelf wall.
   box(0,.01f,0,14,.02f,9.5f,.45f,.35f,.22f);
   box(0,.015f,-3.f,14,.01f,.1f,.38f,.29f,.18f); box(0,.015f,-1.f,14,.01f,.1f,.38f,.29f,.18f); box(0,.015f,1.f,14,.01f,.1f,.38f,.29f,.18f); box(0,.015f,3.f,14,.01f,.1f,.38f,.29f,.18f);
   box(-5.f,.6f,-6.f,1.2f,1.2f,1.f,.6f,.25f,.2f); box(-5.f,1.35f,-6.f,1.f,.3f,.9f,.25f,.35f,.55f); box(-3.5f,.45f,-6.f,1.2f,.9f,1.f,.25f,.4f,.3f);
   box(3.f,1.2f,-6.5f,5.f,2.4f,.5f,.4f,.3f,.2f); box(3.f,1.8f,-6.2f,4.6f,.5f,.2f,.55f,.4f,.25f);
   break;
  case ramen::BossId::BrothBroker: // Shrewsbury trading floor: tiles, ticker strip, board, columns, scale.
   box(0,.01f,0,14,.02f,9.5f,.3f,.32f,.35f);
   box(0,.015f,-4.f,14,.01f,.5f,.1f,.12f,.14f);
   box(-3.5f,.015f,0,.1f,.01f,9.5f,.22f,.24f,.27f); box(3.5f,.015f,0,.1f,.01f,9.5f,.22f,.24f,.27f);
   box(0,2.4f,-6.5f,8.f,1.f,.3f,.08f,.1f,.12f); box(0,3.f,-6.5f,8.4f,.15f,.35f,.5f,.42f,.25f);
   box(-6.5f,1.2f,-6.f,.7f,2.4f,.7f,.4f,.38f,.35f); box(6.5f,1.2f,-6.f,.7f,2.4f,.7f,.4f,.38f,.35f);
   box(-3.f,.7f,-5.5f,1.f,1.4f,.6f,.55f,.5f,.4f);
   break;
  case ramen::BossId::LanternFowl: // Lincoln Square lantern house: warm stone, glow discs, lantern posts, back wall.
   box(0,.01f,0,14,.02f,9.5f,.4f,.35f,.28f);
   box(-3.5f,.015f,-1.5f,1.6f,.01f,1.6f,.9f,.6f,.25f); box(3.5f,.015f,-1.5f,1.6f,.01f,1.6f,.9f,.6f,.25f);
   box(-3.5f,.015f,2.5f,1.6f,.01f,1.6f,.9f,.6f,.25f); box(3.5f,.015f,2.5f,1.6f,.01f,1.6f,.9f,.6f,.25f);
   box(-7.5f,1.f,-5.f,.2f,2.f,.2f,.25f,.2f,.15f); box(-7.5f,2.2f,-5.f,.6f,.7f,.6f,.95f,.65f,.25f);
   box(7.5f,1.f,-5.f,.2f,2.f,.2f,.25f,.2f,.15f); box(7.5f,2.2f,-5.f,.6f,.7f,.6f,.95f,.65f,.25f);
   box(-7.5f,1.f,3.5f,.2f,2.f,.2f,.25f,.2f,.15f); box(-7.5f,2.2f,3.5f,.6f,.7f,.6f,.95f,.65f,.25f);
   box(7.5f,1.f,3.5f,.2f,2.f,.2f,.25f,.2f,.15f); box(7.5f,2.2f,3.5f,.6f,.7f,.6f,.95f,.65f,.25f);
   box(0,1.5f,-9.68f,10.f,3.f,.4f,.35f,.28f,.2f);
   break;
  case ramen::BossId::GoldenChicken: // Worcester Public Market arena: market floor, aisle runner, stalls, sign.
   box(0,.01f,0,14,.02f,9.5f,.5f,.42f,.3f);
   box(0,.015f,0,2.f,.01f,9.5f,.65f,.2f,.15f);
   box(-5.f,.6f,-6.f,3.f,1.2f,1.2f,.45f,.32f,.2f); box(-5.f,1.8f,-6.f,3.4f,.25f,1.6f,.75f,.25f,.2f);
   box(5.f,.6f,-6.f,3.f,1.2f,1.2f,.45f,.32f,.2f); box(5.f,1.8f,-6.f,3.4f,.25f,1.6f,.75f,.25f,.2f);
   box(0,2.8f,-6.5f,3.f,.8f,.2f,.85f,.65f,.3f);
   break;
  case ramen::BossId::ChashuEmperor: // Shrewsbury pork house: tiles, braising-pit ring, spit frame, hanging roasts.
   box(0,.01f,0,14,.02f,9.5f,.42f,.3f,.26f);
   box(2.f,.015f,0,.5f,.01f,.5f,.6f,.3f,.2f); box(-2.f,.015f,0,.5f,.01f,.5f,.6f,.3f,.2f);
   box(0,.015f,2.f,.5f,.01f,.5f,.6f,.3f,.2f); box(0,.015f,-2.f,.5f,.01f,.5f,.6f,.3f,.2f);
   box(1.4f,.015f,1.4f,.5f,.01f,.5f,.6f,.3f,.2f); box(-1.4f,.015f,1.4f,.5f,.01f,.5f,.6f,.3f,.2f);
   box(1.4f,.015f,-1.4f,.5f,.01f,.5f,.6f,.3f,.2f); box(-1.4f,.015f,-1.4f,.5f,.01f,.5f,.6f,.3f,.2f);
   box(-4.f,1.f,-6.f,.3f,2.f,.3f,.3f,.3f,.32f); box(-1.f,1.f,-6.f,.3f,2.f,.3f,.3f,.3f,.32f);
   box(-2.5f,1.9f,-6.f,3.6f,.18f,.18f,.5f,.5f,.52f); box(-2.5f,1.6f,-6.f,1.6f,.5f,.5f,.6f,.3f,.18f);
   box(4.f,1.6f,-6.f,.7f,1.f,.7f,.62f,.32f,.2f); box(5.5f,1.6f,-6.f,.7f,1.f,.7f,.62f,.32f,.2f); box(4.75f,2.3f,-6.f,2.6f,.15f,.15f,.35f,.35f,.37f);
   break;
  case ramen::BossId::TonkotsuTitan: // Underground broth lab: lab tiles, vat ring, vats, pipes.
   box(0,.01f,0,14,.02f,9.5f,.35f,.38f,.4f);
   box(2.5f,.015f,0,.5f,.01f,.5f,.55f,.58f,.6f); box(-2.5f,.015f,0,.5f,.01f,.5f,.55f,.58f,.6f);
   box(0,.015f,2.5f,.5f,.01f,.5f,.55f,.58f,.6f); box(0,.015f,-2.5f,.5f,.01f,.5f,.55f,.58f,.6f);
   box(1.8f,.015f,1.8f,.5f,.01f,.5f,.55f,.58f,.6f); box(-1.8f,.015f,1.8f,.5f,.01f,.5f,.55f,.58f,.6f);
   box(1.8f,.015f,-1.8f,.5f,.01f,.5f,.55f,.58f,.6f); box(-1.8f,.015f,-1.8f,.5f,.01f,.5f,.55f,.58f,.6f);
   box(-4.f,1.f,-6.f,2.2f,2.f,2.2f,.55f,.57f,.6f); box(-4.f,2.1f,-6.f,2.4f,.2f,2.4f,.45f,.47f,.5f);
   box(3.f,.8f,-6.f,1.8f,1.6f,1.8f,.55f,.57f,.6f);
   box(0,2.6f,-6.5f,10.f,.3f,.3f,.4f,.42f,.45f); box(-6.f,1.3f,-6.5f,.3f,2.6f,.3f,.4f,.42f,.45f); box(6.f,1.3f,-6.5f,.3f,2.6f,.3f,.4f,.42f,.45f);
   break;
  case ramen::BossId::TruffleTyrant: // Wealthy district truffle house: carpet, gold trim, columns, panels, chandelier.
   box(0,.01f,0,14,.02f,9.5f,.45f,.12f,.16f);
   box(0,.015f,-4.2f,14,.01f,.2f,.8f,.65f,.25f); box(0,.015f,4.7f,14,.01f,.2f,.8f,.65f,.25f);
   box(-6.5f,1.5f,-5.5f,.8f,3.f,.8f,.85f,.8f,.7f); box(6.5f,1.5f,-5.5f,.8f,3.f,.8f,.85f,.8f,.7f);
   box(0,1.5f,-9.68f,10.f,3.f,.4f,.5f,.35f,.3f);
   box(0,3.4f,-3.f,1.2f,.3f,1.2f,.85f,.7f,.3f); box(0,4.2f,-3.f,.12f,1.4f,.12f,.6f,.55f,.4f);
   break;
  case ramen::BossId::SusanoChicken: // Hidden arena: dark stone, bone-line motif, broken pillars, armory rack.
   box(0,.01f,0,14,.02f,9.5f,.14f,.13f,.16f);
   box(0,.015f,-2.f,10.f,.01f,.15f,.85f,.83f,.78f); box(-3.f,.015f,0,.15f,.01f,8.f,.85f,.83f,.78f); box(3.f,.015f,1.f,.15f,.01f,7.f,.85f,.83f,.78f);
   box(-6.f,1.f,-6.f,1.f,2.f,1.f,.35f,.33f,.38f); box(-6.f,2.3f,-6.f,.8f,.6f,.8f,.35f,.33f,.38f);
   box(6.f,.7f,-6.f,1.f,1.4f,1.f,.35f,.33f,.38f); box(0,1.4f,-6.8f,1.2f,2.8f,1.2f,.32f,.3f,.35f);
   box(-3.f,.8f,-6.2f,2.5f,1.6f,.5f,.3f,.25f,.2f); box(-3.5f,1.6f,-6.1f,.12f,1.2f,.12f,.7f,.72f,.75f); box(-2.5f,1.6f,-6.1f,.12f,1.2f,.12f,.7f,.72f,.75f);
   break;
  case ramen::BossId::Count: break; // Sentinel, never a fight.
 }
}

// Phase 2b: draw one simulation danger zone. The geometry comes from the
// boss's visibleZones(), so the picture is the damage. Danger and safe
// zones differ by SHAPE, never hue alone: danger circles are rings with a
// center dot (a second inner ring while executing, mirroring stateRings);
// safe zones are square outlines with a center cross (circles), dashed
// rows (bars), or ray fans (wedges). Colors are redundant coding only.
// Zones sit at y 0.05, above the dressing (top 0.02) and pad strips (top
// 0.048), below the telegraph rings (bottom 0.06). All static: no pulsing.
void drawZoneShape(const ramen::ZoneShape& s, bool exec) {
 const float r=s.safe?.6f:.95f, g=s.safe?.9f:.8f, b=s.safe?.9f:.45f;
 const float y=.05f, h=.02f;
 auto dot=[&](float x,float z,float w) { box(x,y,z,w,h,w,r,g,b); };
 if(s.kind==ramen::ZoneKind::Circle) {
  if(s.safe) {
   const float e=s.radius;
   box(s.x,y,s.z-e,2.f*e,h,.12f,r,g,b); box(s.x,y,s.z+e,2.f*e,h,.12f,r,g,b);
   box(s.x-e,y,s.z,.12f,h,2.f*e,r,g,b); box(s.x+e,y,s.z,.12f,h,2.f*e,r,g,b);
   box(s.x,y,s.z,.5f,h,.12f,r,g,b); box(s.x,y,s.z,.12f,h,.5f,r,g,b);
  } else {
   const auto& lut16=circleLut<16>();
   for(int i=0;i<16;i++) { const std::size_t idx=static_cast<std::size_t>(i); dot(s.x+lut16.c[idx]*s.radius,s.z+lut16.s[idx]*s.radius,.13f); }
   if(exec) {
    const auto& lut10=circleLut<10>();
    for(int i=0;i<10;i++) { const std::size_t idx=static_cast<std::size_t>(i); dot(s.x+lut10.c[idx]*s.radius*.65f,s.z+lut10.s[idx]*s.radius*.65f,.11f); }
   }
   dot(s.x,s.z,.18f);
  }
 } else if(s.kind==ramen::ZoneKind::BarX || s.kind==ramen::ZoneKind::BarZ) {
  const bool barX=s.kind==ramen::ZoneKind::BarX;
  const float line=barX?s.x:s.z, w=2.f*s.radius;
  for(int i=0;i<16;i++) {
   if(s.safe && (i%2)) continue; // safe bars are dashed
   const float t=-4.5f+float(i)*9.5f/15;
   if(barX) box(line,y,t,w,h,.14f,r,g,b); else box(t,y,line,.14f,h,w,r,g,b);
  }
  const float c1=-4.5f, c2=5.f;
  if(barX) { box(line,y,c1,w,h,.3f,r,g,b); box(line,y,c2,w,h,.3f,r,g,b); }
  else { box(c1,y,line,.3f,h,w,r,g,b); box(c2,y,line,.3f,h,w,r,g,b); }
 } else if(s.kind==ramen::ZoneKind::Segment) {
  const float dx=s.x2-s.x, dz=s.z2-s.z, len=std::sqrt(dx*dx+dz*dz);
  const int n=len>0?static_cast<int>(len/.55f)+1:1;
  // Fight readability depth 4: safe segments/cones drew the
  // identical solid vocabulary as danger; hue alone told stand-here
  // from get-out (the depth-3 wedge gap, remaining kinds). Safe
  // segments dash their dots and carry a center cross; safe cones
  // dash their cross-bars and carry the cross at the apex.
  for(int i=0;i<=n;i++) { if(s.safe && (i%2)) continue; const float t=n>0?float(i)/float(n):0.f; const float bx=s.x+dx*t, bz=s.z+dz*t; if(bx<-7.5f||bx>7.5f||bz<-5.5f||bz>5.5f) continue; dot(bx,bz,.14f); }
  if(s.safe) { const float mx=(s.x+s.x2)/2.f, mz=(s.z+s.z2)/2.f; box(mx,y,mz,.5f,h,.12f,r,g,b); box(mx,y,mz,.12f,h,.5f,r,g,b); }
  if(len>0) { // perpendicular end ticks
   const float px=-dz/len*s.radius, pz=dx/len*s.radius;
   box(s.x,y,s.z,std::abs(px)*2.f+.1f,h,std::abs(pz)*2.f+.1f,r,g,b);
   box(s.x2,y,s.z2,std::abs(px)*2.f+.1f,h,std::abs(pz)*2.f+.1f,r,g,b);
  }
 } else if(s.kind==ramen::ZoneKind::Cone) {
  const float cosHalf=std::sqrt(s.param), tanHalf=std::sqrt(1.f-s.param)/cosHalf;
  for(int i=1;i<=5;i++) { if(s.safe && (i%2==0)) continue; // cross-bars widening with distance: the cone reads as a cone
   const float d=s.radius*float(i)/5.f, hw=d*tanHalf;
   const float cx=s.x+s.x2*d, cz=s.z+s.z2*d;
   const float px=-s.z2, pz=s.x2; // perpendicular
   box(cx,y,cz,std::abs(px)*2.f*hw+.1f,h,std::abs(pz)*2.f*hw+.1f,r,g,b);
  }
  if(s.safe) { box(s.x,y,s.z,.5f,h,.12f,r,g,b); box(s.x,y,s.z,.12f,h,.5f,r,g,b); }
  else dot(s.x,s.z,.18f);
 } else if(s.kind==ramen::ZoneKind::Wedge) {
  const float half=std::acos(s.param); // half-angle in radians
  const float centerAng=std::atan2(s.z2,s.x2);
  // Fight readability depth 3: the safe wedge (Tonkotsu weak sector)
  // drew the identical solid ray fan as the danger wedge (Golden wing
  // sweep); hue alone told stand-here from get-out. Safe wedges dash
  // their rays (the safe-bar vocabulary) and carry a center cross
  // (the safe-circle vocabulary); danger wedges stay solid with a dot.
  for(int k=-1;k<=1;k++) { // center ray plus both edge rays
   const float a=centerAng+float(k)*half;
   const float dx=std::cos(a), dz=std::sin(a);
   for(int i=1;i<=5;i++) { if(s.safe && (i%2==0)) continue; const float d=s.radius*float(i)/5.f; dot(s.x+dx*d,s.z+dz*d,.13f); }
  }
  for(int i=0;i<=4;i++) { if(s.safe && (i%2)) continue; const float a=centerAng-half+2.f*half*float(i)/4.f; dot(s.x+std::cos(a)*s.radius,s.z+std::sin(a)*s.radius,.13f); }
  if(s.safe) { box(s.x,y,s.z,.5f,h,.12f,r,g,b); box(s.x,y,s.z,.12f,h,.5f,r,g,b); }
  else dot(s.x,s.z,.18f);
 }
}
// Phase 2b: draw the current boss's visibleZones(). Bellringer keeps
// its bespoke zone drawing later in drawRegionalFight; its overload
// is a no-op so the generic loop never double-draws it. The Truffle
// Tyrant joined the generic loop 2026-12-09 (fight-feel): its
// visibleZones() now carries the aroma/rejection/plate ground, and
// only the trial plates stay bespoke below.
template<typename Boss> void drawBossZones(const Boss& boss, bool exec) {
 const auto zones=boss.visibleZones();
 for(int i=0;i<zones.count;i++) drawZoneShape(zones.shapes[static_cast<std::size_t>(i)],exec);
}
void drawBossZones(const ramen::Bellringer&, bool) {}

// Regional fight presentation (Operation Big Screen D3): the Pixel
// used to render the stale opening scene during a regional fight (the
// frame function only drew session.arena). This draws the regional
// arena instead: the party's player models, the in-flight eggs, the
// supply piles, a boss box with a state ring. The
// boss box is generic (one box, not a per-boss model) and the ring
// marks the boss's state, not the exact danger zone: the per-attack
// telegraph geometry (lanes, corridors, circles) is not drawn yet and
// is the remaining presentation follow-up. The HUD (GameActivity)
// names the boss and its state in text, so the state is never
// color-only. Called only when session.regionalActive().
// The domain show (Boss 2026-11-16, R2): the vision Geno, Tenka Manmen
// no Hasha · Ajitama Musō no Shinsen, shows on the first opening
// victory. A stylized domain interior, clearly not the world map: a
// dark void floor, a backdrop wall, and three static domain rings;
// Geno, Tenka Manmen no Hasha · Ajitama Musō no Shinsen, front-center
// drawing his blade; all nineteen boss figures standing in two rows,
// falling and bleaching as the light front passes. The light glow
// whitens the figures through the builders' hitFlash channel (the same
// whitening the farewell uses), so the wipe reads by shape and motion,
// never by color alone.
void drawDomainShow() {
 const auto& scene=session.domainShowScene;
 const auto visual=ramen::domainShowVisual(scene.ticks,session.reducedMotion);
 auto ring=[](float x,float z,float radius,float r,float g,float b) {
  const auto& lut=circleLut<32>();
  if(graphicsMode>=2 && !vulkanBackendActive()) { // GLES instanced fast path only; under Vulkan box() routes to vkBox (a direct gpuBoxes call here crashed the Vulkan domain show)
   const bool timed=timingStatsActive();
   const double t=timed?ramen::gfxNow():0.0;
   std::array<ramen::BoxInstance,32> batch{};
   for(int i=0;i<32;i++) { const std::size_t idx=static_cast<std::size_t>(i); batch[idx]={x+lut.c[idx]*radius,.08f,z+lut.s[idx]*radius,.075f,.04f,.075f,r,g,b}; }
   gpuBoxes.addBatch(batch.data(),batch.size());
   if(timed) ramen::glStats.boxMs+=ramen::gfxNow()-t;
   return;
  }
  for(int i=0;i<32;i++) { const std::size_t idx=static_cast<std::size_t>(i); box(x+lut.c[idx]*radius,.08f,z+lut.s[idx]*radius,.075f,.04f,.075f,r,g,b); }
 };
 box(0,-.2f,0,14.f,.05f,12.f,.05f,.05f,.10f);
 box(0,4.f,-7.f,14.f,6.f,.1f,.08f,.06f,.16f);
 ring(0,0,2.f,.9f,.85f,.6f);
 ring(0,0,4.f,.7f,.65f,.45f);
 ring(0,0,6.f,.5f,.45f,.3f);
 if(visual.lightFront>0.f) ring(ramen::kDomainShowBladeX,ramen::kDomainShowBladeZ,visual.lightFront,1.f,1.f,1.f);
 drawNpc(ramen::kDomainShowGenoX,ramen::kDomainShowGenoZ,ramen::npcLook(ramen::NpcId::Geno),scene.ticks);
 drawModel(ramen::buildDomainBladeModel(ramen::kDomainShowBladeX,ramen::kDomainShowBladeY,ramen::kDomainShowBladeZ,visual.bladeDraw,visual.bladeAngle));
 const int bossTicks=scene.ticks;
 const float glow=visual.lightGlow;
 // 4-core build (Living Arena): the nineteen figures build in parallel on the JobPool,
 // each into its own slot (buildBossFigure is pure), then draw here in boss order.
 static std::array<ramen::Model,ramen::kBossCount> figures; static std::array<bool,ramen::kBossCount> drew;
 const bool timed=timingStatsActive();
 const double buildStart=timed?ramen::gfxNow():0.0;
 jobPool().parallelForGuided(ramen::kBossCount,[&](int i) {
  const auto slot=ramen::domainShowSlot(i);
  drew[static_cast<std::size_t>(i)]=ramen::buildBossFigure(i,slot.x,slot.z,bossTicks,glow,figures[static_cast<std::size_t>(i)]);
 },1,2);
 if(timed) ramen::glStats.buildMs+=ramen::gfxNow()-buildStart;
 for(int i=0;i<ramen::kBossCount;i++) if(drew[static_cast<std::size_t>(i)]) drawModel(ramen::tipDomainShowModel(figures[static_cast<std::size_t>(i)],visual.bossFall[static_cast<std::size_t>(i)]));
}
void drawBossArenaVenue(ramen::BossId id, bool opening = false) {
 const auto& spec = ramen::bossArenaSpec(id);
 // Distinct venue floor base & trim border
 box(0.f, -.04f, 0.f, 8.2f, .04f, 6.2f, spec.floorR, spec.floorG, spec.floorB);
 box(0.f, .01f, -5.9f, 8.2f, .03f, .16f, spec.trimR, spec.trimG, spec.trimB);
 box(0.f, .01f,  5.9f, 8.2f, .03f, .16f, spec.trimR, spec.trimG, spec.trimB);
 // Authored architectural landmarks & readable combat lanes.
 // Opening fight only (Boss photo 2026-12-10): the two solid-gold
 // venue lantern boxes read as yellow blocks, so they draw as
 // composed lanterns (dark post + warm pale lantern + cap) inside
 // the same bounding box. The Golden rematch keeps the solid gold.
 const auto nearF = [](float a, float b) { return a - b < 0.001f && b - a < 0.001f; };
 for (int si = 0; si < spec.structureCount; ++si) {
  const auto& st = spec.structures[static_cast<std::size_t>(si)];
  if (opening && id == ramen::BossId::GoldenChicken && nearF(st.hx, 0.45f) && nearF(st.hy, 0.75f) &&
      nearF(st.hz, 0.45f) && nearF(st.r, 0.94f) && nearF(st.g, 0.74f) && nearF(st.b, 0.22f)) {
   for (const auto& p : ramen::composedLanternParts(st.x, st.z))
    box(p.x, p.y, p.z, p.hx, p.hy, p.hz, p.r, p.g, p.b);
   continue;
  }
  box(st.x, st.y, st.z, st.hx, st.hy, st.hz, st.r, st.g, st.b);
 }
 // Boss ramen shop (2026-12-08): the fight happens inside the shop.
 // Counter, menu board, noren, stools, steam pots, shelf, lanterns,
 // tables, ticket machine along the north wall, the chef behind the
 // counter, and the boss's named differential props on the floor.
 // Bounded cost: 18 interior boxes + 6 differential props + chef
 // head/apron + 4 steam wisps = 30 boxes per fight frame.
 for (const auto& b : ramen::bossShopInterior(id)) {
  if (b.kind == ramen::ShopInteriorKind::Shopkeeper) {
   box(b.x, 0.55f, b.z, 0.30f, 0.55f, 0.25f, b.r, b.g, b.b);          // chef body (whites)
   box(b.x, 1.35f, b.z, 0.20f, 0.22f, 0.20f, 0.92f, 0.76f, 0.62f);    // chef head
   box(b.x, 0.70f, b.z + 0.26f, 0.26f, 0.40f, 0.03f, spec.trimR, spec.trimG, spec.trimB); // apron
   continue;
  }
  if (b.kind == ramen::ShopInteriorKind::TicketMachine) {
   box(b.x, b.y * 0.55f, b.z, b.hx, b.hy * 0.55f, b.hz, 0.22f, 0.24f, 0.28f); // dark kiosk base
   box(b.x, b.y + b.hy * 0.22f, b.z, b.hx * 0.90f, b.hy * 0.48f, b.hz * 0.85f, 0.28f, 0.30f, 0.35f); // upper housing
   box(b.x, b.y + b.hy * 0.28f, b.z + b.hz * 0.86f, b.hx * 0.65f, b.hy * 0.28f, 0.02f, 0.78f, 0.86f, 0.92f); // lit screen
   box(b.x, b.y - b.hy * 0.12f, b.z + b.hz * 0.88f, b.hx * 0.55f, 0.06f, 0.03f, 0.92f, 0.72f, 0.24f); // warm ticket slot trim
   continue;
  }
  if (b.kind == ramen::ShopInteriorKind::TicketMachine) {
   box(b.x, b.y * 0.55f, b.z, b.hx, b.hy * 0.55f, b.hz, 0.22f, 0.24f, 0.28f); // dark kiosk base
   box(b.x, b.y + b.hy * 0.22f, b.z, b.hx * 0.90f, b.hy * 0.48f, b.hz * 0.85f, 0.28f, 0.30f, 0.35f); // upper housing
   box(b.x, b.y + b.hy * 0.28f, b.z + b.hz * 0.86f, b.hx * 0.65f, b.hy * 0.28f, 0.02f, 0.78f, 0.86f, 0.92f); // lit screen
   box(b.x, b.y - b.hy * 0.12f, b.z + b.hz * 0.88f, b.hx * 0.55f, 0.06f, 0.03f, 0.92f, 0.72f, 0.24f); // warm ticket slot trim
   continue;
  }
  box(b.x, b.y, b.z, b.hx, b.hy, b.hz, b.r, b.g, b.b);
  if (b.kind == ramen::ShopInteriorKind::SteamPot) {
   const std::uint64_t t = session.regionalActive() ? session.regional->arena().ticks : session.arena.ticks;
   for (int w = 0; w < 2; w++) {
    const float rise = 0.25f * float((t / 12 + std::uint64_t(w) * 2) % 4);
    box(b.x + (w ? 0.14f : -0.14f), b.y + 0.45f + rise, b.z, 0.10f, 0.12f, 0.10f, 0.94f, 0.96f, 0.98f);
   }
  }
 }
 // Opening fight only (Boss photo 2026-12-10): the six solid-gold
 // counter racks read as yellow blocks, so they draw as composed
 // racks (wood posts + shelves + bowls + thin gold top trim) inside
 // the same bounding boxes. Collision derives from the spec boxes,
 // never from this draw, so it is untouched. The Golden rematch
 // keeps the solid gold racks.
 const auto differential=ramen::bossShopDifferentialProps(id);
 for (std::size_t index=0;index<differential.size();++index) {
  if (!ramen::bossShopDifferentialVisible(id,index,opening && session.openingArenaLayout())) continue;
  const auto& st=differential[index];
  if (opening && id == ramen::BossId::GoldenChicken && nearF(st.hx, 0.4f) && nearF(st.hy, 0.75f) &&
      (nearF(st.hz, 0.3f) || nearF(st.hz, 0.4f)) && nearF(st.r, spec.trimR) && nearF(st.g, spec.trimG) && nearF(st.b, spec.trimB)) {
   for (const auto& p : ramen::composedRackParts(st.x, st.z))
    box(p.x, p.y, p.z, p.hx, p.hy, p.hz, p.r, p.g, p.b);
   continue;
  }
  box(st.x, st.y, st.z, st.hx, st.hy, st.hz, st.r, st.g, st.b);
 }
 // AAA Slices 2.2 & 5.1: Live interactive arena hazard telegraphs & ice sheen
 const std::uint64_t arenaTicks = session.regionalActive() ? session.regional->arena().ticks : session.arena.ticks;
 const auto mech = ramen::evaluateArenaMechanics(id, arenaTicks);
 if (mech.icePatchActive) {
  box(0.f, 0.02f, 0.f, 2.6f, 0.015f, 2.0f, 0.72f, 0.88f, 0.96f);
 }
 for (int zi = 0; zi < mech.zoneCount; ++zi) {
  const auto& z = mech.zones[static_cast<std::size_t>(zi)];
  if (z.phase == ramen::ArenaHazardPhase::Idle) continue;
  const bool active = (z.phase == ramen::ArenaHazardPhase::Active);
  const float pulse = active ? 1.0f : (0.55f + 0.35f * std::abs(std::sin(static_cast<float>(arenaTicks) * 0.25f)));
  const float h = active ? 0.14f : 0.03f;
  box(z.x, h, z.z, z.hx, h, z.hz, z.r * pulse, z.g * pulse, z.b * pulse);
  // RT-9 (Grok Bot): readable without hue. A dark outline frames every
  // telegraphed or active zone, and an active zone adds pale cross-bars,
  // so telegraph vs active reads by shape and pattern in grayscale.
  const float oy = h + 0.012f, t = 0.07f;
  box(z.x, oy, z.z - z.hz, z.hx, 0.012f, t, 0.06f, 0.06f, 0.07f);
  box(z.x, oy, z.z + z.hz, z.hx, 0.012f, t, 0.06f, 0.06f, 0.07f);
  box(z.x - z.hx, oy, z.z, t, 0.012f, z.hz, 0.06f, 0.06f, 0.07f);
  box(z.x + z.hx, oy, z.z, t, 0.012f, z.hz, 0.06f, 0.06f, 0.07f);
  if (active) for (int k = -1; k <= 1; ++k) box(z.x + static_cast<float>(k) * z.hx * 0.5f, oy, z.z, 0.06f, 0.012f, z.hz, 0.94f, 0.94f, 0.90f);
 }
}
// AAA Slice 1.1: Practice Rooster visual arena — rattling silhouette, telegraph
// oscillation, vulnerable recovery lean, overhead HP bar, glowing egg rack.
void drawTutorialBoss(unsigned presence) {
 const auto& tb = session.tutorialBoss;
 drawMarketHall();
 if (ramen::PracticeRoosterTutorial::usesFloorEggScatter()) drawEggScatter(1.f);
 drawEggPiles(1.f, 8);
 const float pulse = 0.78f + 0.22f * std::sin(static_cast<float>(tb.ticks) * 0.14f);
 box(-3.0f, 0.22f, 1.4f, 0.55f, 0.22f, 0.35f, 0.96f * pulse, 0.84f * pulse, 0.28f);
 const float rattleX = (tb.telegraphTicks > 0) ? std::sin(static_cast<float>(tb.ticks) * 1.4f) * 0.22f : 0.f;
 const float leanZ = (tb.recoveryTicks > 0) ? 0.28f : 0.f;
 const float rx = tb.bossX + rattleX, rz = tb.bossZ + leanZ;
 contactShadow(rx, rz, 0.62f, 0.48f, 0.26f);
 constexpr float colors[12][3]={{.2f,.68f,.95f},{1,.52f,.18f},{.7f,.4f,.9f},{.3f,.82f,.5f},{.92f,.92f,.88f},{.05f,.55f,.55f},{.9f,.15f,.2f},{.12f,.42f,.28f},{.62f,.86f,1.f},{.9f,.3f,.6f},{.55f,.38f,.2f},{.6f,.9f,.25f}};
 const bool roosterFlash = tb.lastHitTicks > 66 && tb.lastHitPlayer >= 0 && tb.lastHitPlayer < 12;
 const float bodyR = roosterFlash ? colors[tb.lastHitPlayer][0] : ((tb.telegraphTicks > 0) ? 0.98f : 0.86f);
 const float bodyG = roosterFlash ? colors[tb.lastHitPlayer][1] : ((tb.telegraphTicks > 0) ? 0.42f : 0.32f);
 const float bodyB = roosterFlash ? colors[tb.lastHitPlayer][2] : ((tb.telegraphTicks > 0) ? 0.14f : 0.18f);
 box(rx, 0.65f, rz, 0.48f, 0.46f, 0.40f, bodyR, bodyG, bodyB);
 box(rx, 1.24f, rz + 0.14f, 0.26f, 0.24f, 0.26f, 0.94f, 0.86f, 0.72f);
 box(rx, 1.54f, rz + 0.14f, 0.10f, 0.14f, 0.22f, 0.92f, 0.16f, 0.14f);
 box(rx, 1.20f, rz + 0.42f, 0.10f, 0.08f, 0.12f, 0.98f, 0.78f, 0.14f);
 const float wingY = 0.72f + ((tb.telegraphTicks > 0) ? 0.18f * std::abs(std::sin(static_cast<float>(tb.ticks) * 0.9f)) : 0.f);
 box(rx - 0.56f, wingY, rz, 0.12f, 0.24f, 0.30f, 0.74f, 0.24f, 0.14f);
 box(rx + 0.56f, wingY, rz, 0.12f, 0.24f, 0.30f, 0.74f, 0.24f, 0.14f);
 const float hpFrac = std::clamp(static_cast<float>(tb.bossHp) / static_cast<float>(ramen::kPracticeRoosterMaxHp), 0.f, 1.f);
 box(rx, 1.92f, rz, 0.75f, 0.07f, 0.04f, 0.14f, 0.14f, 0.18f);
 if (hpFrac > 0.f) box(rx - 0.75f * (1.f - hpFrac), 1.92f, rz + 0.02f, 0.75f * hpFrac, 0.055f, 0.04f, 0.98f, 0.62f, 0.16f);
 if (tb.telegraphTicks > 0) {
  box(rx, 0.03f, rz, 1.35f, 0.02f, 1.35f, 0.98f, 0.44f, 0.16f);
 }
 for (int i = 0; i < 12; ++i) {
  if ((presence & (1u << i)) == 0) continue;
  const auto& p = session.arena.players[static_cast<std::size_t>(i)];
  contactShadow(p.x, p.z, 0.45f, 0.32f);
  drawPlayer(i, p, static_cast<std::uint64_t>(tb.ticks), false);
 }
 drawThrownEggs(session.arena);
}

// Shop interior visit (playtest fix 2026-12-12): the walkable inside
// of a ramen shop, drawn in arena coordinates from the same
// bossShopInterior geometry the fight uses. Floor, walls, counter,
// menu board, noren, stools, steam pots, tables, ticket machine,
// the shopkeeper as a figure behind the counter (June at Miss
// Ramen), the party at their interior positions, a south door frame
// with chevrons pointing out, and a counter menu cursor made of
// stacked chevron posts (count and position, never colour alone).
// NOT host-compiled: NEEDS ANDROID BUILD + DEVICE CHECK.
void drawShopVisit(unsigned presence) {
 const auto& v = session.shopVisit;
 const int npcTicks = session.clock.minuteOfDay * 60 + session.clock.tickInMinute;
 const bool diner=v.isMiss();
 if(diner) {
  // Cream and charcoal tile, blue wainscoting and glazed back panels
  // carry the exterior lunch car's style through to the counter.
  box(0.f,-.04f,.2f,7.4f,.04f,5.6f,.82f,.78f,.69f);
  for(int row=0;row<6;++row) for(int column=row%2;column<8;column+=2)
   box(-6.475f+1.85f*column,.003f,-4.467f+1.867f*row,.92f,.003f,.93f,.28f,.31f,.33f);
  box(0.f,1.6f,-6.0f,7.4f,1.6f,.12f,.86f,.81f,.70f);
  box(0.f,.58f,-5.85f,7.35f,.58f,.035f,.12f,.30f,.52f);
  box(0.f,1.18f,-5.8f,7.35f,.035f,.035f,.63f,.67f,.68f);
  for(float x:{-5.65f,5.65f}) {
   box(x,1.9f,-5.83f,1.15f,.56f,.045f,.54f,.60f,.62f);
   box(x,1.9f,-5.77f,1.06f,.47f,.025f,.34f,.55f,.63f);
   box(x,1.9f,-5.73f,.035f,.48f,.03f,.72f,.75f,.74f);
  }
 } else {
  box(0.f,-.04f,.2f,7.4f,.04f,5.6f,.42f,.34f,.26f);
  box(0.f,1.6f,-6.0f,7.4f,1.6f,.12f,.30f,.24f,.20f);
 }
 box(-7.2f, 1.2f, 0.2f, .12f, 1.2f, 5.6f, .34f, .27f, .22f); // west wall
 box(7.2f, 1.2f, 0.2f, .12f, 1.2f, 5.6f, .34f, .27f, .22f); // east wall
 box(-4.4f, 1.2f, 5.5f, 2.8f, 1.2f, .12f, .34f, .27f, .22f); // south wall, west of door
 box(4.4f, 1.2f, 5.5f, 2.8f, 1.2f, .12f, .34f, .27f, .22f); // south wall, east of door
 box(0.f, 2.2f, 5.5f, 1.6f, .35f, .12f, .30f, .24f, .20f); // door lintel
 for (int c = 0; c < 3; c++) // exit chevrons on the floor, pointing south out
  box(0.f, .03f, 4.15f + .3f * c, .5f - .13f * c, .02f, .12f, .95f, .92f, .8f);
 for (const auto& b : ramen::shopVisitInteriorBoxes(v)) {
  if (b.kind == ramen::ShopInteriorKind::Shopkeeper) {
   if (v.isMiss()) drawNpc(b.x, b.z, ramen::southbridgeNpcLook(ramen::SouthbridgeNpcId::JuneCook), npcTicks);
   else {
    box(b.x, 0.55f, b.z, 0.30f, 0.55f, 0.25f, b.r, b.g, b.b);
    box(b.x, 1.35f, b.z, 0.20f, 0.22f, 0.20f, 0.92f, 0.76f, 0.62f);
   }
   continue;
  }
  if(diner && (b.kind==ramen::ShopInteriorKind::Counter || b.kind==ramen::ShopInteriorKind::Table)) {
   box(b.x,b.y,b.z,b.hx,b.hy,b.hz,.16f,.35f,.55f);
   box(b.x,b.y+b.hy-.025f,b.z,b.hx,.025f,b.hz,.78f,.80f,.77f);
   if(b.kind==ramen::ShopInteriorKind::Counter)
    for(float x:{-2.55f,0.f,2.55f}) box(x,1.13f,-4.43f,.22f,.035f,.16f,.93f,.87f,.73f);
  } else if(diner && b.kind==ramen::ShopInteriorKind::Stool) {
   box(b.x,.14f,b.z,.10f,.14f,.10f,.51f,.55f,.57f);
   box(b.x,.43f,b.z,.22f,.035f,.22f,.64f,.68f,.68f);
   box(b.x,.52f,b.z,.27f,.065f,.27f,.68f,.20f,.14f);
  } else box(b.x,b.y,b.z,b.hx,b.hy,b.hz,b.r,b.g,b.b);
  if (b.kind == ramen::ShopInteriorKind::SteamPot)
   for (int w = 0; w < 2; w++) {
    const float rise = 0.25f * float((npcTicks / 12 + w * 2) % 4);
    box(b.x + (w ? 0.14f : -0.14f), b.y + 0.45f + rise, b.z, 0.10f, 0.12f, 0.10f, 0.94f, 0.96f, 0.98f);
   }
 }
 if (v.menuOpen) { // cursor: stacked posts on the counter, count = cursor+1
  for (int c = 0; c <= v.menuCursor && c < 10; c++)
   box(-3.1f + .28f * c, 1.28f, -4.6f, .09f, .18f, .09f, .95f, .92f, .8f);
 }
 for (unsigned i = 0; i < 12; i++) if (presence & (1u << i))
  contactShadow(v.x[i], v.z[i], .31f, .24f, .22f);
 for (int i = 0; i < 12; i++) if ((presence & (1u << i)) != 0)
  drawWalker(i, v.x[static_cast<std::size_t>(i)], v.z[static_cast<std::size_t>(i)], npcTicks,
             v.walkCycles[static_cast<std::size_t>(i)]);
}
void drawRegionalFight() {
 const auto& rf=*session.regional;
 const auto& ra=rf.arena();
 drawArenaDressing(rf.id()); // Phase 2a: per-arena dressing under the fight.
 drawBossArenaVenue(rf.id()); // Unique architectural venue, lane markings & palette per boss.
 // Arena boundary rails (Boss playtest 2026-12-08: the arena read as
 // scattered blocks): the venue floor has trim on two sides only;
 // low rails on all four sides close the rectangle so the fight
 // space reads as one arena. The camera fix in session.h is the
 // distortion fix; this is legibility.
 box(-7.2f, .18f, 0.f, .12f, .18f, 5.9f, .92f, .9f, .82f);
 box(7.2f, .18f, 0.f, .12f, .18f, 5.9f, .92f, .9f, .82f);
 box(0.f, .18f, -5.9f, 7.2f, .18f, .12f, .92f, .9f, .82f);
 box(0.f, .18f, 5.9f, 7.2f, .18f, .12f, .92f, .9f, .82f);
 if (ramen::encounterUsesFloorEggScatter(ramen::EncounterKind::RegionalBoss)) drawEggScatter(1);
 drawEggPiles(1,ra.wideArena?ramen::Arena::kSupplyCount:8); // Readable themed supply racks (no floor egg scatter).
 // Egg guarantee: the spawn pads refill too, so they are drawn (same
 // per-player strips as the opening fight) instead of staying invisible.
 constexpr float colors[12][3]={{.2f,.68f,.95f},{1,.52f,.18f},{.7f,.4f,.9f},{.3f,.82f,.5f},{.92f,.92f,.88f},{.05f,.55f,.55f},{.9f,.15f,.2f},{.12f,.42f,.28f},{.62f,.86f,1.f},{.9f,.3f,.6f},{.55f,.38f,.2f},{.6f,.9f,.25f}};
 for(int i=0;i<12;++i) { const auto& c=colors[i]; box(ramen::Arena::pad(i),.03f,ramen::Arena::padZ(i),.85f,.035f,.8f,c[0]*.6f,c[1]*.6f,c[2]*.6f); }
 // AAA Slice 1.2: visual co-op callouts (blue revive cover ring + golden setup halo)
 if (session.enableLiveCoopActions) {
  for (int i = 0; i < 12; ++i) {
   if (session.coop.hasReviveCover(i)) {
    const auto& cp = ra.players[static_cast<std::size_t>(i)];
    box(cp.x, 0.05f, cp.z, 0.85f, 0.03f, 0.85f, 0.24f, 0.72f, 0.98f);
   }
  }
  if (session.coop.setupWindowTicks > 0) {
   box(rf.bossX(), 0.06f, rf.bossZ(), 1.45f, 0.04f, 1.45f, 0.98f, 0.84f, 0.22f);
  }
 }
 // AAA Wave 2 Slice 7: orbiting golden stagger stars when boss is staggered
 if (ra.bossStaggerTicks > 0) {
  for (int s = 0; s < 3; ++s) {
   const float a = static_cast<float>(ra.ticks) * 0.16f + static_cast<float>(s) * 2.0943951f;
   box(rf.bossX() + std::cos(a) * 0.72f, 2.05f, rf.bossZ() + std::sin(a) * 0.72f, 0.14f, 0.14f, 0.14f, 0.99f, 0.86f, 0.24f);
  }
 }
 // Sprint item 4 (regional seat batching): the contact-shadow run the
 // Golden actorbatch order already uses. Every present player's blob,
 // then the boss blob at its flight height, queued adjacently between
 // the pads and the players so the stream coalesces them into one
 // draw (kKindShadowBlob; depth replay excludes blobs, so they never
 // cast). Regional actors previously had no blob at all, so a latched
 // shadow-map failure left them ungrounded; the blob plane (y .035)
 // sits below every pad top (y .065), same ordering argument as R2.
 const float bx=rf.bossX(),bz=rf.bossZ(),bh=rf.bossHeight();
  prefetchResidentPlayers(ra.players,ra.ticks,true,rf.bossState()==(int)ramen::BossState::Defeated);
 for(int i=0;i<12;++i) { const auto& p=ra.players[i]; if(p.present) contactShadow(p.x,p.z,.48f,.32f); }
 if(rf.bossHealth()>0 && rf.bossState()!=(int)ramen::BossState::Defeated) contactShadow(bx,bz,1.1f,.7f,.28f/(1.f+bh));
 for(int i=0;i<12;++i) {
  const auto& p=ra.players[i]; if(!p.present) continue;
  drawPlayer(i,p,ra.ticks,true,rf.bossState()==(int)ramen::BossState::Defeated,nullptr,ra.build[i].maxHealth); // regional boss fight: health bar shows; victory reads Happy
 }
 drawLockAndAim(ra,bx,bz); // R3 lock rings, L2 aim line
 drawChargeStacks(ra); // Batch G: charge-stack rings + connectors under grouped chargers
 const int state=rf.bossState();
 auto ring=[](float x,float z,float radius,float r,float g,float b) {
  const auto& lut=circleLut<32>();
  if(graphicsMode>=2 && !vulkanBackendActive()) { // GLES instanced fast path only; under Vulkan box() routes to vkBox (Pixel 2026-12-09: a direct gpuBoxes call here SIGSEGVed every Vulkan regional fight)
   const bool timed=timingStatsActive();
   const double t=timed?ramen::gfxNow():0.0;
   std::array<ramen::BoxInstance,32> batch{};
   for(int i=0;i<32;i++) { const std::size_t idx=static_cast<std::size_t>(i); batch[idx]={x+lut.c[idx]*radius,.08f,z+lut.s[idx]*radius,.075f,.04f,.075f,r,g,b}; }
   gpuBoxes.addBatch(batch.data(),batch.size());
   if(timed) ramen::glStats.boxMs+=ramen::gfxNow()-t;
   return;
  }
  for(int i=0;i<32;i++) { const std::size_t idx=static_cast<std::size_t>(i); box(x+lut.c[idx]*radius,.08f,z+lut.s[idx]*radius,.075f,.04f,.075f,r,g,b); }
 };
 // Phase 2b: draw the sim's own danger zones (visibleZones) under the boss
 // model and rings. The Bellringer overload is a no-op; its bespoke
 // zone drawing runs later in this function.
 std::visit([&](const auto& e){ drawBossZones(e.boss,state==(int)ramen::BossState::Execute); },rf.enc);
 if(rf.bossHealth()>0 && state!=(int)ramen::BossState::Defeated) {
  // Boss box: amber while telegraphing, red while executing, the
  // chicken gold otherwise. The box is a fixed 1.8 tall with its base
  // at the boss flight height: boss.height is 0 on the ground, so a
  // box sized by height would be invisible.
  const bool tele=state==(int)ramen::BossState::Telegraph, exec=state==(int)ramen::BossState::Execute;
  // Per-boss models (Sprint B groups A/B/C): draw the boss model when one
  // exists for this encounter; otherwise keep the generic box below.
  // The telegraph/execute ring after this block is unchanged.
  bool drewBossModel=false;
  const int bossTicks=static_cast<int>(ra.ticks);
  // Draw-layer transient hit tracker (Batch B/A6): the regional
  // counterpart of the Golden tracker in the opening-fight draw
  // path. A drop in bossHealth since the last drawn frame means the
  // boss took damage, so the model flashes for 10 ticks. Same
  // resync rules: increases (phase refills), tick rewinds (a new
  // fight), and tick jumps over 120 (restore/re-entry) resync
  // silently and clear any in-flight flash window.
  static int prevRegionalHealth=-1; static decltype(ra.ticks) prevRegionalTick=0, regionalHitTick=0; static bool haveRegionalHit=false;
  const auto nowRegionalTick=ra.ticks;
  const int nowRegionalHealth=rf.bossHealth();
  if(prevRegionalHealth<0 || nowRegionalTick<prevRegionalTick || nowRegionalTick-prevRegionalTick>120 || nowRegionalHealth>prevRegionalHealth) { prevRegionalHealth=nowRegionalHealth; haveRegionalHit=false; regionalHitTick=nowRegionalTick; }
  else if(nowRegionalHealth<prevRegionalHealth) { regionalHitTick=nowRegionalTick; haveRegionalHit=true; prevRegionalHealth=nowRegionalHealth; }
  prevRegionalTick=nowRegionalTick;
  float hitFlash=0.f;
  if(haveRegionalHit && nowRegionalTick>=regionalHitTick && nowRegionalTick-regionalHitTick<10) hitFlash=1.f-static_cast<float>(nowRegionalTick-regionalHitTick)/10.f;
  {
   // Forge boss visual (visual only): keyed off the registry boss id,
   // drawn through the same dynamic model path. Any failure leaves
   // drewBossModel false and the procedural chain below draws instead.
   ramen::BossId forgeId=ramen::BossId::Count; int forgeVariant=0;
   const std::size_t encIndex=rf.enc.index();
   if(encIndex<14) forgeId=static_cast<ramen::BossId>(encIndex);
   else if(encIndex<17) forgeId=static_cast<ramen::BossId>(encIndex+1); // pigs: variant order 14-16 -> BossId 15-17
   else if(encIndex==17) forgeId=ramen::BossId::GoldenChicken;
   else if(encIndex==18) forgeId=ramen::BossId::SusanoChicken;
   int forgeAttack=std::visit([](const auto& e)->int{ if constexpr (std::is_same_v<std::decay_t<decltype(e)>,ramen::SusanoChickenEncounter>) return 0; else return static_cast<int>(e.boss.attack); },rf.enc);
   if(const auto* ge=std::get_if<ramen::GoldenChickenEncounter>(&rf.enc)) forgeVariant=ge->boss.phase;
   else if(const auto* se=std::get_if<ramen::SusanoChickenEncounter>(&rf.enc)) { forgeVariant=se->boss.stage; if(se->boss.attack!=nullptr) { const auto stageAttacks=ramen::SusanoChicken::stageAttacks(se->boss.stage); for(int i=0;i<4;i++) if(stageAttacks[static_cast<std::size_t>(i)]==se->boss.attack) forgeAttack=i; } }
   // Renderer R5 (forgemorph): the same frame from GPU-resident keyframes
   // (no per-frame vertex upload). Anything R5 cannot draw (switch off,
   // variant not built, Vulkan backend) falls through to the CPU model.
   bool forgeOnGpu=gpu.morphReady;
#if defined(RAMEN_BUILD_VULKAN_V5)
   if(vulkanBackendActive()) forgeOnGpu=false;
#endif
   ramen::ForgeBossFrame forgeFrame;
   if(forgeOnGpu && ramen::forgeBossFrame(forgeId,forgeVariant,forgeAttack,static_cast<ramen::BossState>(state),bossTicks,hitFlash,bx,bh,bz,forgeFrame)) {
    flushBoxes(); drewBossModel=gpu.forgeMorph(forgeFrame); legacyState();
   }
   ramen::Model forgeModel;
   if(!drewBossModel && ramen::forgeBossModel(forgeId,forgeVariant,forgeAttack,static_cast<ramen::BossState>(state),bossTicks,hitFlash,bx,bh,bz,forgeModel)) { drawModel(forgeModel); drewBossModel=true; }
  }
  if(drewBossModel) {}
  else if(const auto* e=std::get_if<ramen::KettleWardenEncounter>(&rf.enc)) { drawModel(ramen::buildKettleWardenModel(e->boss,bossTicks,hitFlash)); drewBossModel=true; }
  else if(const auto* e=std::get_if<ramen::CensusHenEncounter>(&rf.enc)) { drawModel(ramen::buildCensusHenModel(e->boss,bossTicks,hitFlash)); drewBossModel=true; }
  else if(const auto* e=std::get_if<ramen::GlassbeakEncounter>(&rf.enc)) { drawModel(ramen::buildGlassbeakModel(e->boss,bossTicks,hitFlash)); drewBossModel=true; }
  else if(const auto* e=std::get_if<ramen::RailConductorEncounter>(&rf.enc)) { drawModel(ramen::buildRailConductorModel(e->boss,bossTicks,hitFlash)); drewBossModel=true; }
  else if(const auto* e=std::get_if<ramen::BrineMatriarchEncounter>(&rf.enc)) { drawModel(ramen::buildBrineMatriarchModel(e->boss,bossTicks,hitFlash)); drewBossModel=true; }
  else if(const auto* e=std::get_if<ramen::ChalkCombEncounter>(&rf.enc)) { drawModel(ramen::buildChalkCombModel(e->boss,bossTicks,hitFlash)); drewBossModel=true; }
  else if(const auto* e=std::get_if<ramen::LatticeBantamEncounter>(&rf.enc)) { drawModel(ramen::buildLatticeBantamModel(e->boss,bossTicks,hitFlash)); drewBossModel=true; }
  else if(const auto* e=std::get_if<ramen::BlizzardBroodyEncounter>(&rf.enc)) { drawModel(ramen::buildBlizzardBroodyModel(e->boss,bossTicks,hitFlash)); drewBossModel=true; }
  else if(const auto* e=std::get_if<ramen::OrchardHenEncounter>(&rf.enc)) { drawModel(ramen::buildOrchardHenModel(e->boss,bossTicks,hitFlash)); drewBossModel=true; }
  else if(const auto* e=std::get_if<ramen::ChimneyRoosterEncounter>(&rf.enc)) { drawModel(ramen::buildChimneyRoosterModel(e->boss,bossTicks,hitFlash)); drewBossModel=true; }
  else if(const auto* e=std::get_if<ramen::BellringerEncounter>(&rf.enc)) { drawModel(ramen::regionalModelsC::buildBellringerModel(e->boss,bossTicks,hitFlash)); drewBossModel=true; }
  else if(const auto* e=std::get_if<ramen::ArchivistChickEncounter>(&rf.enc)) { drawModel(ramen::regionalModelsC::buildArchivistChickModel(e->boss,bossTicks,hitFlash)); drewBossModel=true; }
  else if(const auto* e=std::get_if<ramen::BrothBrokerEncounter>(&rf.enc)) { drawModel(ramen::regionalModelsC::buildBrothBrokerModel(e->boss,bossTicks,hitFlash)); drewBossModel=true; }
  else if(const auto* e=std::get_if<ramen::LanternFowlEncounter>(&rf.enc)) { drawModel(ramen::regionalModelsC::buildLanternFowlModel(e->boss,bossTicks,hitFlash)); drewBossModel=true; }
  else if(const auto* e=std::get_if<ramen::GoldenChickenEncounter>(&rf.enc)) { drawModel(ramen::buildChickenModel(e->boss,rf.bossHealth(),bossTicks,hitFlash,false)); drewBossModel=true; } // Phase 2a (F6): the rematch draws the Golden model, not the generic box; showHealthBar=false because the fight draws its own bossMaxHealth bar and the in-model bar divides by a hardcoded 600.
  else if(const auto* e=std::get_if<ramen::ChashuEmperorEncounter>(&rf.enc)) { drawModel(ramen::regionalModelsC::buildChashuEmperorModel(e->boss,bossTicks,hitFlash)); drewBossModel=true; }
  else if(const auto* e=std::get_if<ramen::TonkotsuTitanEncounter>(&rf.enc)) { drawModel(ramen::regionalModelsC::buildTonkotsuTitanModel(e->boss,bossTicks,hitFlash)); drewBossModel=true; }
  else if(const auto* e=std::get_if<ramen::TruffleTyrantEncounter>(&rf.enc)) { drawModel(ramen::regionalModelsC::buildTruffleTyrantModel(e->boss,bossTicks,hitFlash)); drewBossModel=true; }
  else if(const auto* e=std::get_if<ramen::SusanoChickenEncounter>(&rf.enc)) { const auto sm=ramen::buildSusanoModel(e->boss,bossTicks,hitFlash); if(ramen::susanoModelValid(sm)) { drawModel(sm); drewBossModel=true; } }
  if(!drewBossModel) { const float fr=tele?1.f:.85f, fg=tele?.55f:.56f, fb=exec?.1f:.12f; box(bx,bh+.9f,bz,.9f,1.8f,.9f,fr+hitFlash*(1.f-fr)*.8f,fg+hitFlash*(1.f-fg)*.8f,fb+hitFlash*(1.f-fb)*.8f); }
  // Feel Alive A21: the telegraph/execute distinction is shape, never
  // hue alone. Telegraphing draws one ring; executing draws a second,
  // inner ring (stateRings). The amber/red colors stay as redundant
  // coding. The difference is static: no pulsing.
  const auto rings = ramen::stateRings(tele, exec);
  for (int r = 0; r < rings.count; r++) {
   // DEV-138 (Batch N1): the execute inner ring is white, a value
   // carrier in grayscale; the outer ring keeps the amber/red hue
   // coding. Telegraphing draws one amber ring; executing draws red
   // outside, white inside.
   const ramen::Rgb col=tele?ramen::kTelegraphAmber:(r==0?ramen::kTelegraphRed:ramen::kTelegraphExecuteInner);
   ring(bx, bz, rings.radii[static_cast<std::size_t>(r)], col.r, col.g, col.b);
  }
 }
 // PIG-03: the Truffle Tyrant's trial plates. Only the
 // Tyrant presents a trial; every other boss skips this block. The
 // plates are flat boxes on the floor: the steaming plate (the true
 // one) is gold with a steam wisp above it, decoys are plain gray, so
 // the clue is shape and brightness, never color alone. The real plate
 // is drawn whenever it is marked (the danger zone stays visible
 // after the trial is judged); decoys only while the trial is
 // presented. The aroma/rejection/plate danger ground itself draws
 // through the generic visibleZones loop (fight-feel 2026-12-09).
 if(const auto* ty=std::get_if<ramen::TruffleTyrantEncounter>(&rf.enc)) {
  const auto& w=ty->boss;
  if(w.plateMarked) {
   const bool presented=w.trialState()==ramen::TrialState::Presented;
   for(int i=0;i<3;i++) {
    const bool real=w.trialSteam[static_cast<std::size_t>(i)];
    if(!presented && !real) continue;
    box(w.trialX[static_cast<std::size_t>(i)],.06f,w.trialZ[static_cast<std::size_t>(i)],1.5f,.05f,1.5f,real?1.f:.55f,real?.8f:.55f,real?.1f:.5f);
    if(real && presented) box(w.trialX[static_cast<std::size_t>(i)],.35f,w.trialZ[static_cast<std::size_t>(i)],.15f,.3f,.15f,.95f,.95f,.9f);
   }
  }
 }
 // A12 (Batch C): the Bellringer's danger zones, drawn from the sim's
 // own visibleZone helper so the picture and the damage agree. The
 // wave is a single ring expanding from the boss; the silence zone is
 // a ring plus a cross through its center; the resonant floor is a
 // double ring plus a filled center square. The three zones differ in
 // shape and brightness, never in color alone, and no zone draws after
 // its discharge tick. The degenerate wave radius at the first Execute
 // frame is skipped (a dot, not a ring).
 if(const auto* be=std::get_if<ramen::BellringerEncounter>(&rf.enc)) {
  const auto zone=be->boss.visibleZone();
  if(zone.kind==ramen::BellringerZone::Wave && zone.radius>0.05f) {
   ring(zone.x,zone.z,zone.radius,.95f,.95f,.9f);
  } else if(zone.kind==ramen::BellringerZone::Silence) {
   ring(zone.x,zone.z,zone.radius,.9f,.9f,.95f);
   box(zone.x,.07f,zone.z,zone.radius,.03f,.09f,.9f,.9f,.95f);
   box(zone.x,.07f,zone.z,.09f,.03f,zone.radius,.9f,.9f,.95f);
  } else if(zone.kind==ramen::BellringerZone::Floor) {
   ring(zone.x,zone.z,zone.radius,.85f,.8f,.6f);
   ring(zone.x,zone.z,zone.radius*.6f,.85f,.8f,.6f);
   box(zone.x,.06f,zone.z,.5f,.03f,.5f,.85f,.8f,.6f);
  }
 }
 drawThrownEggs(ra);
}
// Directional shadow map (AAA lighting, Phase 1A): depth-only replay of
// the queued stream commands. Only GpuScene and GpuBoxes commands cast;
// legacy commands (guides, rain, mode-1 boxes) render exactly as today
// and never touch the map. Runs after all queueing, before the color
// pass; restores framebuffer, viewport, blend, and depth state.
void issueDepthCommand(void* owner,const ramen::VertexStream::Command& c) {
 if(c.run==ramen::GpuScene::issue) ramen::GpuScene::issueDepth(owner,c);
 else if(c.run==ramen::GpuBoxes::issue) ramen::GpuBoxes::issueDepth(owner,c);
}
void renderShadowMap() {
 gpu.shadowReady=false; gpuBoxes.shadowReady=false;
 const ramen::ShadowFit fit=ramen::shadowFit(currentCameraFrame,aspect,viewHalfHeight(),ramen::kShadowMapSize);
 if(!fit.valid || !gpu.ensureShadowMap()) return;
 gpu.shadowMatrix=fit.matrix;
 gpuBoxes.shadowMatrix=fit.matrix; gpuBoxes.shadowTex=gpu.shadowTex;
 GLint boundFbo=0; glGetIntegerv(GL_FRAMEBUFFER_BINDING,&boundFbo);
 GLint viewport[4]; glGetIntegerv(GL_VIEWPORT,viewport);
 const bool depthWas=glIsEnabled(GL_DEPTH_TEST)==GL_TRUE;
 const bool blendWas=glIsEnabled(GL_BLEND)==GL_TRUE;
 glBindFramebuffer(GL_FRAMEBUFFER,gpu.shadowFbo);
 glViewport(0,0,ramen::kShadowMapSize,ramen::kShadowMapSize);
 glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE);
 glClear(GL_DEPTH_BUFFER_BIT);
 glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
 vertexStream.replayDepth(issueDepthCommand);
 glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
 glBindFramebuffer(GL_FRAMEBUFFER,boundFbo);
 glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);
 if(depthWas) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
 if(blendWas) glEnable(GL_BLEND); else glDisable(GL_BLEND);
 gpu.shadowReady=true; gpuBoxes.shadowReady=true;
}

extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_frame(JNIEnv* env,jobject,jfloatArray controls,jint presence,jint collectMask,jint steps,jfloatArray output) try {
 std::lock_guard<std::mutex> lock(arenaMutex);
 static int tensorG5Pinned=0;
 if(!tensorG5Pinned) { ramen::g5::pinTensorG5MainX4(); tensorG5Pinned=1; }
 // RAMEN QA LAB render probe (P5): drain stale GL errors at frame
 // start when armed, so the captured flag belongs to this frame.
 // Bounded: a pathological driver cannot spin the frame.
 if(qaRenderArmed && !vulkanBackendActive()) { for(int drain=0; drain<16 && glGetError()!=GL_NO_ERROR; ++drain) {} }
 if(!controls || !output) return; if(!ramen::validFramePacket(env->GetArrayLength(controls),env->GetArrayLength(output))) return;
 const auto inputStart=profiler.start();
 // kFrameInputStride (13) floats per player: x,z,aimX,aimZ,fire,connected,dodge,charge,
 // cancel,interact,guard,lockToggle,aimHold; collect rides in collectMask.
 std::array<float,ramen::kFrameInputSize> raw{}; env->GetFloatArrayRegion(controls,0,ramen::kFrameInputSize,raw.data());
 if(env->ExceptionCheck()) { env->ExceptionClear(); return; }
 std::array<ramen::Input,12> inputs{};
 constexpr int S=ramen::kFrameInputStride;
 for(int i=0;i<12;++i) inputs[i]={raw[i*S],raw[i*S+1],raw[i*S+2],raw[i*S+3],raw[i*S+4]>.5f,raw[i*S+5]>.5f,raw[i*S+6]>.5f,raw[i*S+7]>.5f,raw[i*S+8]>.5f,raw[i*S+9]>.5f,(collectMask&(1<<i))!=0,raw[i*S+10]>.5f,raw[i*S+11]>.5f,raw[i*S+12]>.5f};
 if(graphicsProbeScene>=2) {
  presence=graphicsProbeScene==2?0:15;
  for(int i=0;i<4;i++) {inputs[i]={};inputs[i].connected=true;}
  if(graphicsProbeScene==8) {
   double now=ramen::gfxNow();if(fixturePrevious) fixtureAccumulator+=std::min(.1,(now-fixturePrevious)/1000.);fixturePrevious=now;
   steps=std::min(6,int(fixtureAccumulator*60));fixtureAccumulator-=double(steps)/60;
   for(int i=0;i<4;i++) {inputs[i].x=std::sin(float(arena.ticks)*.01f+float(i));inputs[i].z=std::cos(float(arena.ticks)*.013f+float(i));inputs[i].aimX=-arena.players[i].x;inputs[i].aimZ=arena.boss.z-arena.players[i].z;inputs[i].fire=arena.ticks%30==0;}
   if(arena.ticks%1800==0||ramen::fightOver(arena)) {ramen::graphicsFixture(session,8);arena.boss.phase=1+int(++fixtureCycle%3);}
  }
 }
 profiler.setScenario(profileScenario(static_cast<unsigned>(presence)&ramen::kPresenceMask));
 session.prepareArenaFrame(inputs,static_cast<unsigned>(presence)&ramen::kPresenceMask); arena.clearEvents();
 profiler.finish(ramen::ProfileMetric::Input,inputStart);
 const double simStart=ramen::gfxNow();
 for(int tick=0;tick<std::clamp(int(steps),0,6);++tick) {
  session.marketFrontOnDefeat=true; // the app places a chicken loss at the Market front (market_front.h); set per frame so a fresh Session keeps it
  session.step(inputs,static_cast<unsigned>(presence)&ramen::kPresenceMask,&profiler); // opening -> fight -> ramen counter (Phase 9)
  for(auto& input:inputs) { input.fire=false; input.dodge=false; input.cancel=false; input.collect=false; input.lockToggle=false; } // one-shots reach exactly one step
 }
 if(profiler.enabled) { frameStats.sim.add(ramen::gfxNow()-simStart); frameStats.players=std::popcount(static_cast<unsigned>(presence)&ramen::kPresenceMask); }
 // A render that advances no ticks (the pause overlay sets steps=0)
 // still observes presence: a controller leave/return during the
 // pause must not leave a stale QTE snapshot (Grok G-037 L-A7).
 // Stepped ticks already apply the L-A1 removal per tick, so this
 // runs only when the loop above ran zero times. IMPLEMENTED_UNVERIFIED:
 // native.cpp is not host-compiled; a presence change with no
 // intervening render stays invisible until the next render.
 if(std::clamp(int(steps),0,6)==0) session.observeCinematicPresence(inputs,static_cast<unsigned>(presence)&ramen::kPresenceMask);
 // Voice milestone (C4): refresh the utterance queue from the stepped
 // state once per rendered frame (including steps=0 pause renders, so a
 // presence change during the pause is observed). The derivation is pure
 // and host-tested (gameplay/voice_text.h); the Java poll reads the
 // queue via voiceEvent(). No JNI frame-contract change.
 ramen::announceVoiceFrame(session,static_cast<unsigned>(presence)&ramen::kPresenceMask);
 if(vulkanBackendActive()) {
  // Batch A: surface ownership + swapchain present only; scene parity
  // (models, boxes, rain, residency) lands in later batches. Simulation
  // above and the snapshot below run unchanged on both backends.
  currentCameraFrame=session.camera.frame();
  applyCameraPunch(currentCameraFrame);
  applyScooterSpeedZoom(currentCameraFrame,static_cast<unsigned>(presence));
#if defined(RAMEN_BUILD_VULKAN_V5)
  try {
   marketProjection=(!session.world.exploring && opening.stage!=ramen::OpeningStage::OutsideMarket) || session.tutorial.active || session.tutorialBoss.active || session.targetChallenge.active; // same derivation as the GLES branch (district NPC culling reads it)
   ramen::npcMeshCacheBeginFrame(); // CPU cache frame tick, same as the GLES branch
   vkRenderer->begin(windowW,windowH,profiler.enabled);
   vkRenderer->camera(currentCameraFrame,aspect,viewHalfHeight(),!session.outdoors());
   { // Batch C: shadow fit + wide floor/backdrop, mirroring the GLES frame prologue
    const ramen::ShadowFit fit=ramen::shadowFit(currentCameraFrame,aspect,viewHalfHeight(),ramen::kShadowMapSize);
    vkRenderer->setShadow(fit.matrix,fit.valid && graphicsMode>0);
    const float halfW=ramen::visibleHalfWidth(aspect,currentCameraFrame.zoom);
    const float cx=currentCameraFrame.panX;
    box(cx,-.25f,0,halfW+1.f,.05f,10.f,.10f,.11f,.14f);
    box(cx,4.f,-8.f,halfW+1.f,6.f,.1f,.14f,.18f,.26f);
   }
   // Batch C: scene dispatch mirrors the GLES order below. The scene
   // functions compose the branched draw helpers, so derivations are
   // identical; rain and egg scatter stay Batch D (no Vulkan pipeline).
   const unsigned drawMask=(static_cast<unsigned>(presence)&ramen::kPresenceMask)|session.companions.mask;
   if(graphicsProbeScene==2) drawMarketHall();
   else if(graphicsProbeScene==4) {drawMarketHall();for(int i=0;i<4;i++) {const auto& p=arena.players[i];contactShadow(p.x,p.z,.48f,.32f);drawPlayer(i,p,arena.ticks,false);}}
   else if(graphicsProbeScene==10) drawMarketHall(); // egg scatter is Batch D
   else if(session.domainShowScene.active) drawDomainShow();
   else if(session.tutorialBoss.active) drawTutorialBoss(drawMask);
   else if(session.regionalActive()) drawRegionalFight();
   else if(session.shopVisit.active) drawShopVisit(drawMask);
   else if(session.map.open) drawMap();
   else if(session.fortuneBlocking()) drawFortune();
   else if(session.tutorial.active || session.targetChallenge.active) drawTutorial();
   else if(session.marketFront.active && session.world.exploring) drawMarketFront(drawMask);
   else if(session.world.exploring) drawDistrict(drawMask);
   else if(!opening.fightReady()) drawOpening(opening,drawMask);
   else if(meal.counterOpen) drawCounter(meal,static_cast<unsigned>(presence)&ramen::kPresenceMask);
   else vkDrawFightScene();
   vkRenderer->end();
  } catch(const std::exception& error) {
   __android_log_print(ANDROID_LOG_ERROR,"RamenGfx","Vulkan frame failure, falling back to GLES: %s",error.what());
   vkRenderer.reset(); vulkanDead=true; renderBackend=RenderBackend::Gles; // Java polls vulkanBackendActive() and recreates the surface on GLES
  } catch(...) {
   __android_log_print(ANDROID_LOG_ERROR,"RamenGfx","Vulkan frame failure (unknown), falling back to GLES");
   vkRenderer.reset(); vulkanDead=true; renderBackend=RenderBackend::Gles;
  }
#endif
 } else {
 const auto renderStart=profiler.start();
 const double renderWallStart=ramen::gfxNow();
 // FTZ/DN for render and mesh prep only. Simulation above already stepped.
 // Released before the gameplay snapshot so subnormal sim state is copied as stored.
 ramen::g5::ScopedTensorG5Fpcr renderFpcr;
 ramen::glStats={}; ramen::npcMeshCacheBeginFrame(); if(profiler.enabled || telemetryRing.isEnabled()) gpuClock.begin(); if(profiler.enabled) gpuTimeline.beginFrame();
 if(graphicsMode>0) vertexStream.begin();
 currentCameraFrame=session.camera.frame(); // the cinematic camera for this rendered frame (M5)
 applyCameraPunch(currentCameraFrame); // Living Arena: a prop impact punches the camera (presentation only)
 applyScooterSpeedZoom(currentCameraFrame,static_cast<unsigned>(presence));
 marketProjection=(!session.world.exploring && opening.stage!=ramen::OpeningStage::OutsideMarket) || session.tutorial.active || session.tutorialBoss.active || session.targetChallenge.active; // the tutorial frames the hall like the fight scene
 gpuBoxes.camera=currentCameraFrame;gpuBoxes.aspect=aspect;gpuBoxes.half=viewHalfHeight();
 gpu.beginFrame();
 gpu.camera=currentCameraFrame; gpu.aspect=aspect; gpu.halfHeight=viewHalfHeight(); gpu.indoor=!session.outdoors(); gpu.draws=0; gpu.uploadBytes=0;
 // Render scaling (D10): when the internal target is smaller than the
 // window, render into the offscreen framebuffer and blit it up.
 // Otherwise render directly (no extra pass for no gain). An
 // incomplete framebuffer or a missing blit program falls back to
 // direct rendering.
 const auto target=ramen::renderTargetSize(windowW,windowH,renderQuality,graphicsHeightCap);
 // Upscaler milestone 1: when the upscaler owns a scene target it replaces
 // the D10 render-scaling path for this frame (the scene is drawn once, into
 // the upscale target, and present() performs the only upscale). When
 // bypassed (Off, the default) the D10 path below behaves exactly as before.
 const bool useUpscaler=!upscaler.bypassed();
 const bool useFbo=!useUpscaler && blitProgram!=0 && (target.w!=windowW || target.h!=windowH) && ensureFbo(target.w,target.h);
 upscaler.beginScene();
 // The upscaler binds its own target in beginScene; otherwise the D10 target or the window.
 sceneTarget={true,!useUpscaler,useFbo?fbo:0u,useFbo?target.w:windowW,useFbo?target.h:windowH};
 if(graphicsMode==0) prepareSceneTarget(); // the original path draws immediately
 glUseProgram(program); glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,vbo);
 { // Use the side space (Pixel feedback): on a wide screen the projection
  // shows more world than the arena covers, so the sides were empty dark
  // clear color. A wide floor and a backdrop wall fill the visible width
  // with environment, sized from the live camera frame and aspect so they
  // adapt to any screen. The floor sits just below the arena floor (so it
  // only shows where the scene does not) and the wall stands far behind
  // the play area; the scene draws over them.
  const float halfW=ramen::visibleHalfWidth(aspect,currentCameraFrame.zoom);
  const float cx=currentCameraFrame.panX;
  box(cx,-.25f,0,halfW+1.f,.05f,10.f,.10f,.11f,.14f);
  box(cx,4.f,-8.f,halfW+1.f,6.f,.1f,.14f,.18f,.26f);
 }
 const unsigned drawMask=(static_cast<unsigned>(presence)&ramen::kPresenceMask)|session.companions.mask;
 if(graphicsProbeScene==2) drawMarketHall();
 else if(graphicsProbeScene==4) {drawMarketHall();for(int i=0;i<4;i++) {const auto& p=arena.players[i];contactShadow(p.x,p.z,.48f,.32f);drawPlayer(i,p,arena.ticks,false);}}
 else if(graphicsProbeScene==10) {drawMarketHall();drawEggScatter(1);}
 else if(session.domainShowScene.active) drawDomainShow(); // the domain show is modal: the vision wins over every scene
 else if(session.tutorialBoss.active) drawTutorialBoss(drawMask);
 else if(session.regionalActive()) drawRegionalFight(); // the regional fight draws its own arena (D3); it takes precedence over the map, fortune, and world
 else if(session.shopVisit.active) drawShopVisit(drawMask); // inside a ramen shop: the interior wins over the street
 else if(session.map.open) drawMap(); // the world map schematic (M12) takes precedence when open
 else if(session.fortuneBlocking()) drawFortune();
 else if(session.tutorial.active || session.targetChallenge.active) drawTutorial(); // Practice arena wins over district exploration when Field Manual or Ajitama Toss is open
 else if(session.marketFront.active && session.world.exploring) drawMarketFront(drawMask);
 else if(session.world.exploring) drawDistrict(drawMask);
 else if(!opening.fightReady()) drawOpening(opening,drawMask);
 else if(meal.counterOpen) drawCounter(meal,static_cast<unsigned>(presence)&ramen::kPresenceMask);
 else {
 drawMarketHall();
 drawBossArenaVenue(ramen::BossId::GoldenChicken, true); // opening: composed racks/lanterns, rematch keeps solid gold
 if (ramen::encounterUsesFloorEggScatter(ramen::EncounterKind::CampaignGolden)) drawEggScatter(1);
 drawEggPiles(1);

 constexpr float colors[12][3]={{.2f,.68f,.95f},{1,.52f,.18f},{.7f,.4f,.9f},{.3f,.82f,.5f},{.92f,.92f,.88f},{.05f,.55f,.55f},{.9f,.15f,.2f},{.12f,.42f,.28f},{.62f,.86f,1.f},{.9f,.3f,.6f},{.55f,.38f,.2f},{.6f,.9f,.25f}};
 if(actorBatchOrder) {
  // Renderer R2: every pad, then every contact shadow, then every player,
  // instead of pad/shadow/player per seat. The 12 pads join one box batch
  // (each shadow and player used to flush it) and the 12 shadows become
  // adjacent stream commands that merge into one draw (GpuScene::coalesce).
  // Same draws, same state; only the order across seats changes. The image
  // is unchanged because pads and players are opaque and depth-tested and
  // the shadow plane (y .035) lies below every pad top (y .065); the only
  // exceptions are exact depth ties between a pad and a player, and player
  // geometry below y .035 inside a later seat's shadow (before: darkened by
  // seat order; now: never). debug.ramen.actorbatch=1 enables this order; the landed default is off (the old order) pending Boss device screenshot approval.
  for(int i=0;i<12;++i) { const auto& c=colors[i]; for (const auto& p : ramen::padOutlineParts(ramen::Arena::pad(i), ramen::Arena::padZ(i), c[0]*.6f, c[1]*.6f, c[2]*.6f)) box(p.x, p.y, p.z, p.hx, p.hy, p.hz, p.r, p.g, p.b); }
  prefetchResidentPlayers(arena.players,arena.ticks,true,arena.boss.state==ramen::BossState::Defeated);
  for(int i=0;i<12;++i) { const auto& p=arena.players[i]; if(p.present) contactShadow(p.x,p.z,.48f,.32f); }
  for(int i=0;i<12;++i) { const auto& p=arena.players[i]; if(p.present) drawPlayer(i,p,arena.ticks,true,arena.boss.state==ramen::BossState::Defeated,nullptr,arena.build[i].maxHealth); } // M7 (below)
 } else
 prefetchResidentPlayers(arena.players,arena.ticks,true,arena.boss.state==ramen::BossState::Defeated);
 for(int i=0;i<12;++i) {
  const auto& p=arena.players[i]; const auto& c=colors[i];
  for (const auto& op : ramen::padOutlineParts(ramen::Arena::pad(i), ramen::Arena::padZ(i), c[0]*.6f, c[1]*.6f, c[2]*.6f)) box(op.x, op.y, op.z, op.hx, op.hy, op.hz, op.r, op.g, op.b);
  if(!p.present) continue;
  contactShadow(p.x,p.z,.48f,.32f);
  drawPlayer(i,p,arena.ticks,true,arena.boss.state==ramen::BossState::Defeated,nullptr,arena.build[i].maxHealth); // M7: the player model (body, spherical head, feet, egg, status, health, markers); arena is the Golden Chicken fight, so the health bar shows; victory reads Happy
 }
 drawLockAndAim(arena,arena.boss.x,arena.boss.z); // R3 lock rings, L2 aim line
 drawChargeStacks(arena); // Batch G: charge-stack rings + connectors under grouped chargers
 const auto& boss=arena.boss;
 auto ring=[](float x,float z,float radius,float r,float g,float b) {
  const auto mesh=ramen::telegraphRing(x,z,radius);
  std::array<float,ramen::kRingSegments*6*4> vertices{};
  const float halfZ=viewHalfHeight();
  for(std::size_t i=0;i<mesh.size();i++) {
   const auto& v=mesh[i];
   vertices[i*4]=(v.x-currentCameraFrame.panX)/(halfZ*aspect);
   vertices[i*4+1]=(v.y*currentCameraFrame.tiltY-(v.z-currentCameraFrame.panZ)*currentCameraFrame.tiltZ+currentCameraFrame.offsetY)/halfZ;
   vertices[i*4+2]=(-(v.z-currentCameraFrame.panZ)*currentCameraFrame.tiltY-v.y*currentCameraFrame.tiltZ)/20;
   vertices[i*4+3]=1.f;
  }
  flushBoxes(); submitLegacy(vertices.data(),mesh.size(),r,g,b);
 };
 if(arena.combat) drawArenaProps(arena,ring); // Living Arena: the Market's props, the prompts, the Chicken's marked throws, impacts
 if(arena.bossStaggerTicks>0) {
  for(int s=0;s<3;++s) {
   const float a=static_cast<float>(arena.ticks)*0.16f+static_cast<float>(s)*2.0943951f;
   box(boss.x+std::cos(a)*0.78f,2.15f+boss.height,boss.z+std::sin(a)*0.78f,0.14f,0.14f,0.14f,0.99f,0.86f,0.24f);
  }
 }
 const bool cutsceneActive=session.transitionCutscene.active();
 const float cutsceneYOffset=cutsceneActive?session.transitionCutscene.renderYOffset():0.f;
 const float renderHeight=std::max(0.f,boss.height+cutsceneYOffset); // the shadow and the airborne marker follow the RENDERED model, not the frozen gameplay height
 if(arena.targetHealth>0 || cutsceneActive) { // the model draws through the cutscene: the beats start at zero phase health (the burn-kill case), when the old gate would have shown the box fallback for the whole cinematic
  contactShadow(boss.x,boss.z,1.1f, .7f,.28f/(1.f+renderHeight));
  // Draw-layer transient hit tracker (model transformation milestone,
  // 2026-11-12): a drop in targetHealth since the last drawn frame means
  // the boss took damage, so the model flashes for 10 ticks. No game
  // state is read or written beyond sampling targetHealth/ticks. The
  // tracker resyncs without flashing on increases (phase transitions
  // reset targetHealth upward), tick rewinds (a new fight), and tick
  // jumps over 120 (restore/re-entry). A resync also clears any
  // in-flight flash window, so a phase refill or a same-process
  // restore cannot inherit a leftover flash (Grok G-023). Burn damage
  // pulses the flash every 30 ticks while active: damage-over-time
  // feedback.
  static int prevDrawnHealth=-1; static decltype(arena.ticks) prevDrawnTick=0, hitTick=0; static bool haveHit=false;
  const auto nowTick=arena.ticks;
  if(prevDrawnHealth<0 || nowTick<prevDrawnTick || nowTick-prevDrawnTick>120 || arena.targetHealth>prevDrawnHealth) { prevDrawnHealth=arena.targetHealth; haveHit=false; hitTick=nowTick; }
  else if(arena.targetHealth<prevDrawnHealth) { hitTick=nowTick; haveHit=true; prevDrawnHealth=arena.targetHealth; }
  prevDrawnTick=nowTick;
  float hitFlash=0.f;
  if(haveHit && nowTick>=hitTick && nowTick-hitTick<10) hitFlash=1.f-static_cast<float>(nowTick-hitTick)/10.f;
  if(cutsceneActive) hitFlash=0.f; // the cutscene owns the presentation: the frozen arena tick would pin the flash at full for the whole cinematic
  if(!drawResidentChicken(boss,arena.targetHealth,arena.ticks,hitFlash,arena.phaseMaxHealth,session.transitionCutscene.renderPhase(boss.phase),session.transitionCutscene.wingsRaised(),cutsceneYOffset)) // R4: the GPU-resident chicken first; else the per-frame build below
  drawModel(ramen::buildTransitionChickenModel(boss,arena.targetHealth,arena.ticks,hitFlash,arena.phaseMaxHealth,session.transitionCutscene.renderPhase(boss.phase),session.transitionCutscene.wingsRaised(),cutsceneYOffset)); // The Golden Chicken model (sculpted phases, flames, stars, wind-up, hit-flash). The fight model carries no overhead health bar: the top-of-screen HUD bar is the boss bar. During a transition cutscene the render phase, windup pose, and Y offset come from the beat runner (the old model falls, the new model emerges; the sink is a render offset, never gameplay height). Inactive, the helper is exactly buildChickenModel.
  const float x=boss.x,z=boss.z,h=renderHeight;
  if(h>.05f) { ring(x,z,.9f,.07f,.07f,.08f); box(x,.06f,z,.55f,.02f,.4f,.1f,.1f,.11f); }
 } else if(boss.ordinary) { // white ordinary chicken walks away after Poltriumph
  const auto farewell=ramen::chickenFarewell(arena.ticks>=arena.defeatTick?arena.ticks-arena.defeatTick:0);
  if(!farewell.gone) {
   // G6: the farewell draws the fight model itself, whitened and
   // walking off (buildFarewellChickenModel), not the box stand-in;
   // the walk-off timing, rise, whitening, and scream ring are
   // unchanged. The flat-box fallback below stays for non-farewell
   // defeats (legacy single-phase fixtures only).
   const float wx=boss.x+farewell.offset;
   drawModel(ramen::buildFarewellChickenModel(boss,farewell.white,farewell.rise,farewell.offset,static_cast<int>(arena.ticks)));
   if(farewell.scream) ring(wx,boss.z,1.f+float(arena.ticks-arena.defeatTick-120u)*.03f,1,1,1);
  }
 } else box(boss.x,.3f,boss.z,.8f,.3f,.65f,.85f,.56f,.12f);
 if(boss.state==ramen::BossState::Transition && !session.transitionCutscene.inBeats()) { // transformation: expanding ring, black flame into Phoenix, green into Poltriumph. Suppressed while cutscene beats run: the beat ring below owns the visual then, so exactly one ring draws.
  const float progress=1.f-float(boss.timer)/90.f;
  if(boss.transitionTo==2) ring(boss.x,boss.z,3.f*progress+.5f,.08f,.02f,.1f);
  else ring(boss.x,boss.z,3.f*progress+.5f,.1f,.9f,.3f);
 }
 if(session.transitionCutscene.ringProgress()>=0.f) { // the cutscene transformation ring: the same geometry and colors as the transition ring, driven by beat progress
  const float p=session.transitionCutscene.ringProgress();
  if(session.transitionCutscene.transitionTo()==2) ring(boss.x,boss.z,3.f*p+.5f,.08f,.02f,.1f);
  else ring(boss.x,boss.z,3.f*p+.5f,.1f,.9f,.3f);
 }
 if(session.transitionCutscene.wellActive()) { box(boss.x,.05f,boss.z,3.f,.02f,3.f,.02f,.02f,.05f); ring(boss.x,boss.z,3,.12f,.05f,.2f); } // the P2 to P3 cutscene well forms AT the boss: the existing BlackHole well geometry, transient, no gameplay effect (the Arena is frozen and the pull loop never runs)
 if(boss.state==ramen::BossState::Telegraph || boss.state==ramen::BossState::Execute) {
  if(boss.attack==ramen::BossAttack::Cluck) ring(boss.x,boss.z,3,1,.8f,.1f);
  if(boss.attack==ramen::BossAttack::Scream) { ring(boss.x,boss.z,4,.55f,.1f,.75f); ring(boss.x,boss.z,3.6f,.3f,.05f,.4f); }
  if(boss.attack==ramen::BossAttack::Teleport) {
   ring(boss.markX,boss.markZ,1.6f,.08f,.02f,.1f); ring(boss.markX,boss.markZ,1.2f,.6f,.1f,.9f);
   for(int f=0;f<4;f++) box(boss.markX+(f%2?.6f:-.6f),.4f,boss.markZ+(f<2?.6f:-.6f),.12f,.4f,.12f,.05f,.02f,.06f);
  }
  if(boss.attack==ramen::BossAttack::BurntEgg || boss.attack==ramen::BossAttack::Electric) {
   const bool electric=boss.attack==ramen::BossAttack::Electric;
   const float r=electric?.5f:1.f,g=electric?.85f:.45f,b=electric?1.f:.08f;
   guide(boss.x,boss.z,boss.x+boss.directionX*12,boss.z+boss.directionZ*12,r,g,b);
   for(int i=0;i<12;i++) if(boss.volleyTargets&(1u<<i)) guide(boss.x,boss.z,boss.mark2X[i],boss.mark2Z[i],r,g,b);
  }
  if(boss.attack==ramen::BossAttack::Peck) ring(boss.x+boss.directionX,boss.z+boss.directionZ,1.2f,.4f,1,.3f);
  if(boss.attack==ramen::BossAttack::TriplePeck) ring(boss.x+boss.directionX,boss.z+boss.directionZ,1.2f,.4f,1,.3f); // same peck ring, three pulses
  if(boss.attack==ramen::BossAttack::Grab) ring(boss.x+boss.directionX,boss.z+boss.directionZ,1.5f,1,.9f,.9f);
  if(boss.attack==ramen::BossAttack::Charge && boss.state==ramen::BossState::Telegraph) for(int i=1;i<=24;i++) box(boss.x+boss.directionX*float(i)*.5f,.1f,boss.z+boss.directionZ*float(i)*.5f,.12f,.05f,.12f,.4f,1,.3f);
  if(boss.attack==ramen::BossAttack::Dive) {
   ring(boss.markX,boss.markZ,1.6f,1,.3f,.15f);
   box(boss.markX,.1f,boss.markZ,.8f,.04f,.07f,1,1,1); box(boss.markX,.1f,boss.markZ,.07f,.04f,.8f,1,1,1);
  }
  if(boss.attack==ramen::BossAttack::PhoenixDive) { // same marked landing as Dive, black-flame ring
   ring(boss.markX,boss.markZ,1.6f,.08f,.02f,.1f);
   box(boss.markX,.1f,boss.markZ,.8f,.04f,.07f,1,1,1); box(boss.markX,.1f,boss.markZ,.07f,.04f,.8f,1,1,1);
  }
  if(boss.attack==ramen::BossAttack::Fire) for(int i=1;i<=10;i++) {
   float d=float(i)*.5f;
   box(boss.x+boss.directionX*d,.08f,boss.z+boss.directionZ*d,.07f,.03f,.07f,1.f,.72f,.16f);
   for(float side:{-1.f,1.f}) box(boss.x+(boss.directionX*.825f-boss.directionZ*.565f*side)*d,.09f,boss.z+(boss.directionZ*.825f+boss.directionX*.565f*side)*d,.08f,.04f,.08f,1,.45f,.1f);
  }
  if(boss.attack==ramen::BossAttack::Orbit) for(int i=0;i<4;i++) { const float a=boss.orbitAngle[i]; box(boss.x+std::cos(a)*1.2f,.3f,boss.z+std::sin(a)*1.2f,.25f,.25f,.25f,.9f,.75f,.2f); }
  if(boss.attack==ramen::BossAttack::Thunderclap) { ring(boss.x,boss.z,3.f,1,.8f,.1f); if(boss.state==ramen::BossState::Execute) ring(boss.x,boss.z,4.5f,.9f,.3f,.05f); }
  if(boss.attack==ramen::BossAttack::EchoCluck) { ring(boss.x,boss.z,3.f,1,.8f,.1f); if(boss.state==ramen::BossState::Execute) ring(boss.x,boss.z,4.5f,.9f,.3f,.05f); } // same two-pulse rings as Thunderclap
  if(boss.attack==ramen::BossAttack::Scramble) for(int i=0;i<4;i++) { box(boss.mark2X[i],.1f,boss.mark2Z[i],.8f,.04f,.07f,1,1,1); box(boss.mark2X[i],.1f,boss.mark2Z[i],.07f,.04f,.8f,1,1,1); }
  if(boss.attack==ramen::BossAttack::RoyalPeck) ring(boss.x+boss.directionX*1.4f,boss.z+boss.directionZ*1.4f,1.8f,.9f,.75f,.2f);
  if(boss.attack==ramen::BossAttack::BlackHole) { // Phase 2 black hole: a dark well that pulls players in
   const float wellR=boss.blackHoleRadius(); // 3 unhardened; 6 in the hardened opening fight
   if(boss.state==ramen::BossState::Telegraph) { ring(boss.x,boss.z,wellR,.05f,.02f,.1f); if(boss.pressureAttacks) ring(boss.x,boss.z,wellR-.25f,.9f,.9f,.9f); } // telegraph: where the well will form (hardened: a white inner rim, so the edge reads by shape and brightness, not hue)
   else if(boss.blackHoleActive) {
    box(boss.blackHoleX,.05f,boss.blackHoleZ,3.f,.02f,3.f,.02f,.02f,.05f); ring(boss.blackHoleX,boss.blackHoleZ,wellR,.12f,.05f,.2f);
    if(boss.pressureAttacks) { // hardened: inward chevrons on the rim show the pull direction; the white core ring marks the crush zone
     ring(boss.blackHoleX,boss.blackHoleZ,ramen::GoldenChicken::kBlackHoleCoreRadius,1,1,1);
     for(int k=0;k<8;k++) { const float a=float(k)*.7854f+float(arena.ticks%120u)*.0524f; for(int j=0;j<3;j++) { const float d=wellR-.4f-float(j)*.35f; box(boss.blackHoleX+std::cos(a)*d,.07f,boss.blackHoleZ+std::sin(a)*d,.07f,.03f,.07f,.85f,.85f,.95f); } }
    }
   }
  }
  if(boss.attack==ramen::BossAttack::WingSweep) { // Phase 1 Wing Sweep (hardened opening fight): shape-coded, never hue alone
   const float base=std::atan2(boss.directionZ,boss.directionX), half=std::acos(ramen::GoldenChicken::kWingWedgeCos), reach=ramen::GoldenChicken::kWingReach;
   if(boss.state==ramen::BossState::Telegraph || boss.elapsed<=1) { // the wing's reach: three spokes plus a dotted arc, exactly the wedge that hits
    for(int k=-1;k<=1;k++) { const float a=base+float(k)*half; for(int i=1;i<=5;i++) { const float d=reach*float(i)/5.f; box(boss.x+std::cos(a)*d,.09f,boss.z+std::sin(a)*d,.08f,.04f,.08f,1,1,1); } }
    for(int i=0;i<=8;i++) { const float a=base-half+2.f*half*float(i)/8.f; box(boss.x+std::cos(a)*reach,.1f,boss.z+std::sin(a)*reach,.13f,.06f,.13f,1,.85f,.2f); }
   }
   if(boss.state==ramen::BossState::Execute && boss.wingShockActive()) ring(boss.x,boss.z,boss.wingShockRadius(),1,1,1); // the spreading shock ring, white
   if(boss.state==ramen::BossState::Execute) { // the extended wing: a tall post at the tip; dotted pull lines to every player it is sucking back
    box(boss.wingTipX(),.5f,boss.wingTipZ(),.12f,.5f,.12f,1,1,1);
    if(boss.wingSuckActive()) for(int i=0;i<12;i++) if(boss.wingCaughtMask&(1u<<i)) { const auto& p=arena.players[i]; for(int j=1;j<=6;j++) { const float t=float(j)/7.f; box(p.x+(boss.wingTipX()-p.x)*t,.12f,p.z+(boss.wingTipZ()-p.z)*t,.07f,.07f,.07f,1,1,1); } }
   }
  }
  if(boss.attack==ramen::BossAttack::ArenaCluck) { // Phase 3 Arena Cluck: a tall "!" over the boss and stacked rings; on the boom, wide rings across the arena
   if(boss.state==ramen::BossState::Telegraph) {
    box(boss.x,2.75f,boss.z,.11f,.35f,.11f,1,1,1); box(boss.x,2.15f,boss.z,.11f,.1f,.11f,1,1,1);
    const float grow=1.f-float(std::max(0,boss.timer))/50.f;
    for(int k=1;k<=3;k++) ring(boss.x,boss.z,float(k)*1.2f+grow*.6f,1,1,1);
   } else if(boss.elapsed<=12) for(int k=1;k<=3;k++) ring(boss.x,boss.z,float(k)*3.f+float(boss.elapsed)*.25f,1,.85f,.2f);
  }
  if(boss.attack==ramen::BossAttack::Feint && boss.state==ramen::BossState::Telegraph) for(int i=0;i<2;i++) box(boss.feintX[i],.4f,boss.feintZ[i],.5f,.5f,.5f,.08f,.02f,.1f);
  if(boss.attack==ramen::BossAttack::ScorchedEarth && boss.state==ramen::BossState::Telegraph) { // markers at the two plant spots (mark +/- 1.5), clamped exactly like the plant itself; the hazards themselves draw below once planted
   for(int h=0;h<2;h++) {
    const float mx=std::clamp(boss.markX+(h==0?-1.5f:1.5f),ramen::GoldenChicken::kMinX,ramen::GoldenChicken::kMaxX);
    ring(mx,boss.markZ,1.2f,.9f,.3f,.05f);
   }
  }
  if(boss.attack==ramen::BossAttack::EmberRing && boss.state==ramen::BossState::Telegraph) { // ring markers at the four plant spots (cardinal points, radius 2.0), clamped to the arena bounds exactly like the plant itself (Grok G-026 L-3); the hazards themselves draw below once planted
   for(int h=0;h<4;h++) {
    const float mx=std::clamp(boss.x+(h==0?2.f:h==1?-2.f:0.f),ramen::GoldenChicken::kMinX,ramen::GoldenChicken::kMaxX);
    const float mz=std::clamp(boss.z+(h==2?2.f:h==3?-2.f:0.f),ramen::GoldenChicken::kMinZ,ramen::GoldenChicken::kMaxZ);
    ring(mx,mz,1.2f,.9f,.3f,.05f);
   }
  }
  if(boss.attack==ramen::BossAttack::TripleVolley && boss.state==ramen::BossState::Telegraph) { // fixed fan guides: center plus/minus 25 degrees, Electric colors (Phase 1)
   const float base=std::atan2(boss.directionZ,boss.directionX);
   for(float off:{-0.4363f,0.f,0.4363f}) { const float a=base+off; guide(boss.x,boss.z,boss.x+std::cos(a)*12,boss.z+std::sin(a)*12,.5f,.85f,1.f); }
  }
  if(boss.attack==ramen::BossAttack::AshVolley && boss.state==ramen::BossState::Telegraph) { // same fixed fan as TripleVolley, burnt-egg colors (Phase 2)
   const float base=std::atan2(boss.directionZ,boss.directionX);
   for(float off:{-0.4363f,0.f,0.4363f}) { const float a=base+off; guide(boss.x,boss.z,boss.x+std::cos(a)*12,boss.z+std::sin(a)*12,1.f,.45f,.08f); }
  }
  if(boss.attack==ramen::BossAttack::FloorFrenzy && boss.state==ramen::BossState::Execute) ring(boss.frenzyX,boss.frenzyZ,1.f,1,.4f,.1f);
  if(boss.attack==ramen::BossAttack::VenomFrenzy && boss.state==ramen::BossState::Execute) ring(boss.frenzyX,boss.frenzyZ,1.f,.1f,.7f,.2f); // same zone ring, poison green
  if(boss.attack==ramen::BossAttack::SpiralPeck && boss.state==ramen::BossState::Execute) ring(boss.spiralPX,boss.spiralPZ,1.f,.9f,.75f,.2f);
  if(boss.attack==ramen::BossAttack::PinballPeck) { if(boss.state==ramen::BossState::Telegraph) for(int i=1;i<=12;i++) box(boss.x+boss.directionX*float(i)*.5f,.1f,boss.z+boss.directionZ*float(i)*.5f,.12f,.05f,.12f,.9f,.75f,.2f); else if(boss.pinballArmed) ring(boss.x+boss.directionX,boss.z+boss.directionZ,1.2f,.9f,.75f,.2f); }
 }
 for(int h=0;h<4;h++) if(boss.hazardActive[h]) { if(boss.hazardPoison[h]) { box(boss.hazardX[h],.1f,boss.hazardZ[h],.5f,.05f,.5f,.05f,.35f,.1f); ring(boss.hazardX[h],boss.hazardZ[h],1.2f,.1f,.7f,.2f); } else { box(boss.hazardX[h],.1f,boss.hazardZ[h],.5f,.05f,.5f,.15f,.05f,.02f); ring(boss.hazardX[h],boss.hazardZ[h],1.2f,.3f,.15f,.05f); } }
 for(const auto& f:boss.fireballs) if(f.active) {
  box(f.x,.7f,f.z,.24f,.24f,.24f,1.f,.3f,.03f);
  ring(f.x,f.z,.45f,1.f,.65f,.12f);
 }
 for(const auto& egg:boss.volley) if(egg.active) {
  const bool electric=boss.attack==ramen::BossAttack::Electric || boss.attack==ramen::BossAttack::TripleVolley;
  box(egg.x,.65f,egg.z,.25f,.3f,.25f,electric?.6f:.3f,electric?.85f:.12f,electric?1.f:.05f);
  ring(egg.x,egg.z,.6f,electric?.7f:1.f,electric?.9f:.45f,electric?1.f:.08f);
 }
 if(boss.orbActive && boss.attack==ramen::BossAttack::BurntEgg) { box(boss.orbX,.65f,boss.orbZ,.25f,.3f,.25f,.2f,.1f,.05f); ring(boss.orbX,boss.orbZ,.6f,1.f,.45f,.08f); }
 else if(boss.orbActive && boss.attack==ramen::BossAttack::Electric) { box(boss.orbX,.65f,boss.orbZ,.25f,.3f,.25f,.6f,.85f,1); ring(boss.orbX,boss.orbZ,.6f,.7f,.9f,1); }
 drawThrownEggs(arena);
 }
 if(graphicsProbeScene==1) { // render-only fixture; never steps or saves campaign state
  drawEggScatter(1);
  for(int i=0;i<4;i++) { ramen::Player p; p.present=p.connected=true; p.x=2.f+float(i)*1.4f; p.z=2.f;
   contactShadow(p.x,p.z,.48f,.32f); drawPlayer(i,p,0,false); }
  ramen::GoldenChicken visual; visual.phase=2; visual.x=6.f; visual.z=0;
  visual.state=ramen::BossState::Execute; visual.attack=ramen::BossAttack::Scream;
  drawModel(ramen::buildChickenModel(visual,600,0));
 }
 drawRain();
 flushBoxes();
 if(graphicsMode>0) { gpu.prepareDraws(); renderShadowMap(); if(gpu.shadowReady) gpuTimeline.markPass(0); } // prepareDraws: R3 packs changed seats before any pass
 prepareSceneTarget();
 if(graphicsMode>0) {
  // GPU timeline load test (probe launches only): the scene pass runs
  // gpuLoad times, each a cleared and flushed render of the same
  // commands, so the fence-measured scene time must scale with the
  // multiplier. The final run is the normal one, so the image is unchanged.
  if(graphicsProbeScene>0) for(int repeat=1;repeat<gpuLoad;++repeat) { sceneTarget.pending=true; vertexStream.replayColor(); glFlush(); }
  if(graphicsProbeScene>0 && gpuLoad>1) sceneTarget.pending=true;
  vertexStream.draw();
 }
 gpuTimeline.markPass(1);
 // Upscaler milestone 1: present() runs here, in the D10 blit position, so
 // the shadow-map replay and the vertex-stream draw above it land in the
 // scene target; it stays inside the measured CpuRendering scope below.
 const double presentStart=ramen::gfxNow(); if(profiler.enabled) frameStats.sceneCpu.add(presentStart-renderWallStart);
 if(useUpscaler) upscaler.present();
 else if(useFbo) { // no later pass reads depth; avoid writing it out of tile memory
  const GLenum discard=GL_DEPTH_ATTACHMENT; glInvalidateFramebuffer(GL_FRAMEBUFFER,1,&discard);
  glBindFramebuffer(GL_FRAMEBUFFER,0); glViewport(0,0,windowW,windowH);
  glDisable(GL_DEPTH_TEST); glDepthMask(GL_FALSE);
  glUseProgram(blitProgram); glBindVertexArray(blitVao); glBindTexture(GL_TEXTURE_2D,fboTexture);
  ramen::glStats.group=ramen::Present;
  glDrawArrays(GL_TRIANGLES,0,3); glDepthMask(GL_TRUE); glEnable(GL_DEPTH_TEST);
 }
 gpuTimeline.markPass(2);
 // RAMEN QA LAB render probe (P5): capture one armed frame. The
 // draw count is this frame's (gpu.draws was reset at frame
 // start); the error flag was drained at frame start, so a
 // non-zero value here belongs to this frame's drawing. Captured
 // before the profiler log block below, whose glGetError() would
 // otherwise consume the flag. Read-only: no render state changes.
 if(qaRenderArmed) { qaRenderDraws=gpu.draws; qaRenderGlError=glGetError(); qaRenderCaptured=true; qaRenderArmed=false; }
 if(profiler.enabled) { static unsigned logFrames=0; if(++logFrames%120==0) {
  const auto error=glGetError();
  __android_log_print(error==GL_NO_ERROR?ANDROID_LOG_INFO:ANDROID_LOG_ERROR,"RamenGfx","scene_draws=%zu dynamic_upload_bytes=%zu target=%dx%d gl_error=%u stream_orphans=%u stream_drains=%u timer_supported=%d disjoints=%u query_skips=%u",gpu.draws,gpu.uploadBytes,target.w,target.h,error,vertexStream.orphans,vertexStream.wraps,gpuClock.supported?1:0,gpuClock.disjoints,gpuClock.skips);
 } }
 if(profiler.enabled || telemetryRing.isEnabled()) gpuClock.end();
 if(graphicsMode>0) vertexStream.end();
 profiler.finish(ramen::ProfileMetric::CpuRendering,renderStart);
 if(profiler.enabled) frameStats.presentWait.add(ramen::gfxNow()-presentStart);
 if(profiler.enabled || telemetryRing.isEnabled()) frameStats.record(ramen::gfxNow()-renderWallStart,gpuClock.completed.data(),gpuClock.completedCount,graphicsMode,graphicsProbeScene,target.w,target.h);
 gpuTimeline.endFrame(); if(profiler.enabled || !gpuTimeline.pending.empty()) gpuTimeline.poll(graphicsMode,graphicsProbeScene,graphicsProbeScene>0?gpuLoad:1);
 renderFpcr.release();
 } // end GLES render branch (Vulkan branch above presents through the swapchain)
 std::array<float,ramen::kFrameSnapshotSize> snapshot{};
 // Regional fights (D3): the snapshot carries the regional arena's
 // players and the regional boss, not the idle opening arena. The
 // boss attack slot is 0 for a regional fight (regional attacks are
 // per-boss enums, not BossAttack; the Java HUD names the boss and
 // its state instead of looking up a Golden attack hint).
 const bool inRegional=session.regionalActive();
 const ramen::Arena& snapArena=inRegional?session.regional->arena():arena;
 for(int i=0;i<12;++i) { const auto& p=snapArena.players[i]; snapshot[i*10]=p.x; snapshot[i*10+1]=p.z; snapshot[i*10+2]=float(p.inventory); snapshot[i*10+3]=float(p.health); snapshot[i*10+4]=float(p.events); snapshot[i*10+5]=p.connected?1.f:0.f; snapshot[i*10+6]=p.chargeTime; snapshot[i*10+7]=p.dodgeCooldown; snapshot[i*10+8]=p.dodgeTime; snapshot[i*10+9]=float(p.reviveTicks)/90.f; }
 snapshot[120]=inRegional?float(session.regional->bossHealth()):float(arena.targetHealth); snapshot[121]=float(snapArena.ticks%1000000u);
 snapshot[122]=inRegional?float(session.regional->bossState()):static_cast<float>(arena.boss.state); snapshot[123]=inRegional?0.f:static_cast<float>(arena.boss.attack); snapshot[124]=inRegional?float(session.regional->susanoStage()>0?session.regional->susanoStage():session.regional->bossPhase()):float(arena.boss.phase);
 const bool inPracticeModal=session.tutorial.active || session.tutorialBoss.active || session.targetChallenge.active;
 snapshot[126]=inPracticeModal?0.f:static_cast<float>(opening.stage); snapshot[127]=float(opening.line); snapshot[128]=float(opening.selection); snapshot[129]=float(opening.ajitama);
 bool any=false,living=false; for(const auto& p:snapArena.players) if(p.present) { any=true; living=living||p.health>0; }
 const bool swPending=session.companions.secondWindPending(snapArena,static_cast<unsigned>(presence)&ramen::kPresenceMask);
 snapshot[125]=inPracticeModal?0.f:inRegional?(any&&!living&&!swPending?2.f:0.f):session.world.exploring?3.f:!opening.fightReady()?0.f:session.progress.result==ramen::RunResult::Defeat?2.f:arena.targetHealth==0?1.f:any&&!living&&!swPending?2.f:0.f;
 snapshot[130]=meal.counterOpen?1.f:0.f; for(int i=0;i<4;i++) snapshot[131+i]=float(meal.diners[static_cast<std::size_t>(i)].fullness); // Phase F (D9): the diner globals STAY 4. The 139-float snapshot is frozen (slots 135-138 hold the regional trial state) and no Java code reads 131-134; all 12 diners render through buildCounterModel, which reads the meal state directly. Growing these globals would change the JNI contract sizes, which Phase F must not do.
 // PIG-03: the Truffle Tyrant's presentation state, 0 for any other
 // fight (the boss attack slot [123] stays 0 for regionals). [135] the
 // Palate Trial (0 Idle / 1 Presented / 2 Judged), [136] the critics
 // judgment (0 Rejection / 1 Revision / 2 Approval), [137] the aroma
 // state (0 Fresh / 1 Concentrated / 2 Dissipating), [138] whether the
 // judged trial was correct (1) or wrong (0).
 snapshot[135]=inRegional?float(session.regional->bossTrial()):0.f; snapshot[136]=inRegional?float(session.regional->bossJudgment()):0.f; snapshot[137]=inRegional?float(session.regional->bossAroma()):0.f; snapshot[138]=inRegional?float(session.regional->bossTrialCorrect()):0.f;
 env->SetFloatArrayRegion(output,0,ramen::kFrameSnapshotSize,snapshot.data());
} catch(const std::exception& error) {
 __android_log_print(ANDROID_LOG_ERROR,"RamenGfx","render failure: %s",error.what());
 auto type=env->FindClass("java/lang/RuntimeException");if(type) env->ThrowNew(type,error.what());
}

extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveArena(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 const auto text=ramen::saveArenaState(arena);
 auto result=env->NewByteArray(static_cast<jsize>(text.size()));
 if(result) env->SetByteArrayRegion(result,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data()));
 return result;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreArena(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>65536) return false;
 std::string text(static_cast<size_t>(env->GetArrayLength(data)),'\0');
 env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data()));
 if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex);
 if(!ramen::loadArenaState(text,arena)) return false;
 // Physical holds cannot survive an Activity: never release a stale charge or revive.
 for(int i=0;i<12;i++) { arena.cancelActions(i); arena.players[i].connected=false; }
 arena.clearEvents();
 // The arena record does not store the build (it is derived from RTLEVEL/
 // RTLOADOUT), so re-apply it after a restore or a leveled player would
 // fight the rest of this encounter with the baseline modifiers.
 session.applyBuilds(); return true;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_practiceRoosterActive(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 return session.tutorialBoss.active;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_openingPracticeActive(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 return (session.tutorial.active && session.tutorial.roosterAfterPractice) ||
        (session.tutorialBoss.active && session.tutorialBoss.quickSparring);
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_touchCombatActive(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 return !session.cinematicActive() && !session.tutorial.qteVisible()
     && (session.bossFightActive() || session.tutorial.active || session.tutorialBoss.active);
}
// Phase 8 opening persistence/HUD. A separate RTOPEN record keeps the RTARENA 2 fight checkpoint unchanged.
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_openingText(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); const unsigned pm=session.lastPresenceMask; const unsigned cm=session.companions.mask;
  const unsigned humanMask=((pm&~cm)&ramen::kPresenceMask)!=0u?((pm&~cm)&ramen::kPresenceMask):(pm&ramen::kPresenceMask);
  if(session.tutorialBoss.active) {
   unsigned pCount=0; for(unsigned bi=0;bi<12;bi++) if((humanMask&(1u<<bi))!=0) ++pCount;
   text="Worcester Public Market\n"+session.tutorialBoss.promptText(std::max(1u,pCount))+" (HP "+std::to_string(session.tutorialBoss.bossHp)+"/"+std::to_string(ramen::kPracticeRoosterMaxHp)+")";
   if(!session.ambientText.empty() && session.ambientTextTicks>0) text+="\n"+session.ambientText;
  } else if(session.tutorial.active) {
   text=session.fieldManualHudText(pm);
  } else if(session.targetChallenge.active) {
   text="AJITAMA TOSS CHALLENGE\n"+session.targetChallenge.bannerText();
  } else {
   text=ramen::openingText(opening,pm,cm);
   if(session.tutorialOfferDue()) text+=ramen::tutorialOfferLine();
  }
 }
 return cachedJString(env,openingTextCache,text);
}
// Cinematic QTE prompt for the HUD (Section 4): TITLE / ACTION / SECONDS, or empty when no prompt is visible.
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_tutorialCue(JNIEnv* env,jobject) {
 const char* cue="";
 std::lock_guard<std::mutex> lock(arenaMutex);
 if(session.tutorial.active && !session.tutorial.qteVisible()) {
  using Button=ramen::TutorialButton;
  switch(ramen::tutorialButtonFor(session.tutorial)) {
   case Button::LeftStick: cue="Move"; break;
   case Button::RightStick: cue="Aim stick"; break;
   case Button::Collect: cue="Collect"; break;
   case Button::LockOn: cue="Lock on"; break;
   case Button::Throw: cue=session.tutorial.roosterAfterPractice && session.tutorial.lesson==ramen::TutorialLesson::HitTarget?"Aim stick+Throw":"Throw"; break;
   case Button::Dodge: cue="Dodge"; break;
   case Button::Charge: cue="Charge"; break;
   case Button::Guard: cue="Guard"; break;
   case Button::Confirm: cue="Confirm"; break;
   case Button::GuardConfirm: cue="Guard+Confirm"; break;
   case Button::None: break;
  }
 } else if(session.tutorialBoss.active) {
  if(session.tutorialBoss.awaitingConfirm) cue="Confirm";
  else switch(session.tutorialBoss.step) {
   case ramen::TutorialStep::MoveAndFace: cue="Move+Aim stick"; break;
   case ramen::TutorialStep::CollectAndThrow: cue="Collect+Throw"; break;
   case ramen::TutorialStep::ReadTelegraph: cue="Dodge"; break;
   case ramen::TutorialStep::HelpOrRecover: cue="Guard"; break;
   case ramen::TutorialStep::WinAndContinue: cue=session.tutorialBoss.quickSparring?"Dodge+Throw+Charge":"Throw+Charge"; break;
   case ramen::TutorialStep::Complete: break;
  }
 }
 return cachedJString(env,tutorialCueCache,cue);
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_cinematicText(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); const unsigned pm=session.lastPresenceMask; if(session.domainShowScene.active) {if(session.domainShowScene.armed)text=ramen::genoSceneHeader(true)+"\nPRESS CONFIRM!";} else if(session.genoScene.active) {if(session.genoScene.armed)text=ramen::genoSceneHeader(false)+"\nPRESS CONFIRM!";} else if(session.transitionCutscene.inBeats()) text=ramen::transitionBeatDisplay(session.transitionCutscene); else if(session.cinematicActive() && session.cinematicDef!=nullptr) text=ramen::cinematicDisplay(session.cinematic,*session.cinematicDef,pm); else if(session.tutorial.qteVisible()) text=ramen::cinematicDisplay(session.tutorial.qte,ramen::MovesTutorial::practiceDef(),pm); else if(arena.boss.state==ramen::BossState::Transition) { if(arena.boss.transitionTo==2) text="PHOENIX FLOWER"; else if(arena.boss.transitionTo==3) text="POLTRIUMPH"; } }
 return cachedJString(env,cinematicTextCache,text);
}
// Pause menu panels (M11): the Character sheet and the Quest Journal, read from the Session.
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_characterText(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); const std::string summary=session.characterSheetHeader(session.lastPresenceMask); text=(summary.empty()?"":summary+"\n\n")+ramen::characterText(session.levels,session.loadouts,session.mastery,session.bowlBuilderKnown(),session.lastPresenceMask); }
 return cachedJString(env,characterTextCache,text);
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_questJournalText(JNIEnv* env,jobject) {
 // R1 M3: the journal reads records plus stage views plus the target
 // resolver, so it needs the live drivers, world, boss progress, and
 // reward ownership, not just the log. NEEDS ANDROID BUILD + DEVICE
 // CHECK (native.cpp is not host-compiled): IMPLEMENTED_UNVERIFIED
 // until a PC/Android build compiles this call site.
 // Batch C (R2): the validated active-quest pick rides the context so
 // the picked entry carries the " [ACTIVE]" marker; with no pick the
 // context default (-1) keeps the text byte-identical.
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); const ramen::QuestDerivationInputs in{session.quests,session.story,session.hospital,session.fortune,session.winter,session.world}; ramen::QuestJournalContext ctx{in,&session.bossProgress,&session.progress,&session.loadouts,true,-1,false,ramen::AreaId::Count,""}; ctx.showCampaignProgress=true; ctx.activeQuest=session.validatedActiveQuest(); ctx.recoveryActive=session.campaignJournalActive(); if(ctx.recoveryActive) { ctx.recoveryArea=session.objectiveState().area; ctx.recoveryNext=session.explorationGoal(); if(!session.recoveryObjectiveActive()) ctx.campaignTitle="The fourteen seals"; } text=ramen::questJournalText(ctx); }
 return cachedJString(env,questJournalTextCache,text);
}
// Batch C (R2): the S2 journal target list (see
// gameplay/pause_menu.h questJournalTargetsText): one
// "index,lifecycle,area,visited" line per visible journal entry, in
// journal order. Additive JNI, following the questJournalText
// pattern; the 156/139 frame contract is untouched. NEEDS ANDROID
// BUILD + DEVICE CHECK (native.cpp is not host-compiled):
// IMPLEMENTED_UNVERIFIED until a PC/Android build compiles this call
// site.
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_questJournalTargets(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); const ramen::QuestDerivationInputs in{session.quests,session.story,session.hospital,session.fortune,session.winter,session.world}; ramen::QuestJournalContext ctx{in,&session.bossProgress,&session.progress,&session.loadouts,true,-1,false,ramen::AreaId::Count,""}; ctx.recoveryActive=session.campaignJournalActive(); if(ctx.recoveryActive) ctx.recoveryArea=session.objectiveState().area; text=ramen::questJournalTargetsText(ctx); }
 return cachedJString(env,questJournalTargetsCache,text);
}
// Batch C (R2): set/clear/toggle the player-picked active quest
// (transient Session state, never saved). setActiveQuest returns false
// for an out-of-range, undiscovered, or completed quest.
// G-1 Ruling 1 (Boss, 2026-11-18): toggleActiveQuest is the
// Confirm-toggle: Confirm on the already-picked entry clears the
// pick. It is a separate JNI on Session::toggleActiveQuest, never a
// branch inside setActiveQuest, so the Map bridge (which calls
// setActiveQuest) can never clear the pick it just set. Additive
// JNIs; the 156/139 frame contract is untouched. NEEDS ANDROID BUILD
// + DEVICE CHECK (native.cpp is not host-compiled):
// IMPLEMENTED_UNVERIFIED until a PC/Android build compiles these call
// sites.
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_setActiveQuest(JNIEnv*,jobject,jint quest) { std::lock_guard<std::mutex> lock(arenaMutex); return session.setActiveQuest(static_cast<int>(quest)); }
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_clearActiveQuest(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.clearActiveQuest(); }
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_toggleActiveQuest(JNIEnv*,jobject,jint quest) { std::lock_guard<std::mutex> lock(arenaMutex); return session.toggleActiveQuest(static_cast<int>(quest)); }
// World map (M12-M14): toggle (single owner), open state, text, destination.
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_knownPauseFeatures(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return static_cast<jint>(session.knownPauseFeatures()); }
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_mapToggle(JNIEnv*,jobject,jint player) { std::lock_guard<std::mutex> lock(arenaMutex); if(!session.map.open && (!(session.knownPauseFeatures()&(1u<<4)) || session.mapBlocked())) return false; return ramen::toggleMap(session.map,static_cast<int>(player)); }
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_mapCycle(JNIEnv*,jobject,jint player,jint direction) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 return ramen::cycleMapDestination(session.map,player,session.mapDestinationEffective(),session.world.visited,direction);
}
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_mapOwner(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return session.map.owner; }
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_mapOpen(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return session.map.open; }
// M4 Change 2: quest markers ride the map text. The marker lines are
// derived from the quest records through the target resolver (see
// gameplay/quest_markers.h); mapText places them under their areas.
// Batch C (R2): the validated pick rides the marker call so the
// picked quest marker carries the " [ACTIVE]" suffix; with no pick
// the call is byte-identical.
// NEEDS ANDROID BUILD + DEVICE CHECK (native.cpp is not host-compiled):
// IMPLEMENTED_UNVERIFIED until a PC/Android build compiles this call site.
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_mapText(JNIEnv* env,jobject) { std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); const ramen::QuestDerivationInputs in{session.quests,session.story,session.hospital,session.fortune,session.winter,session.world}; const auto markers=ramen::questMapMarkers(in,&session.bossProgress,session.validatedActiveQuest(),session.recoveryObjectiveActive()?session.objectiveState().area:ramen::AreaId::Count,session.recoveryObjectiveShort()); text=ramen::mapText(session.world,session.bossProgress,session.mapDestinationEffective(),&session.historicalMap,&markers,session.kaedama.tier,ramen::kaedamaHeatTitle(session.kaedama.tier),ramen::susanoGateOpen(session.bossProgress,session.domain),session.openRecoveryMarketReturn()); } return cachedJString(env,mapTextCache,text); }
// Day 3 G3: the objective area for Java's map cursor, so D-pad cycling
// starts from the plotted objective instead of from nothing. -1 when
// there is no objective (fresh game, campaign complete). The C++
// destination itself is NOT set here: the effective destination (manual
// first, objective default second) is computed in C++ at display time,
// so the manual-pick visited-only gate in mapDestination is untouched.
// NEEDS ANDROID BUILD + DEVICE CHECK (native.cpp is not host-compiled).
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_objectiveArea(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); const auto a=session.objectiveArea(); return a==ramen::AreaId::Count?-1:static_cast<jint>(a); }
// Batch C (R2): the effective map area for Java's D-pad destination
// cursor after the journal-to-map bridge, following the objectiveArea
// pattern: the native mapDestinationEffective() ordinal, or -1 for
// Count. Java must not re-derive it: the native computation is the
// single source of truth for the plotted marker. Additive JNI; the
// 156/139 frame contract is untouched. NEEDS ANDROID BUILD + DEVICE
// CHECK (native.cpp is not host-compiled): IMPLEMENTED_UNVERIFIED
// until a PC/Android build compiles this call site.
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_effectiveMapArea(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); const auto a=session.mapDestinationEffective(); return a==ramen::AreaId::Count?-1:static_cast<jint>(a); }
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_mapDestination(JNIEnv*,jobject,jint area) { std::lock_guard<std::mutex> lock(arenaMutex); if(ramen::mapDestinationIndexValid(area) && (area==static_cast<jint>(ramen::AreaId::Count) || (session.world.visited&(1u<<static_cast<unsigned>(area))))) session.map.destination=static_cast<ramen::AreaId>(area); // 0..11 are the areas, 12 is Count (clear); out-of-range is ignored
}
// Regional presentation (D3): whether a regional fight is active and
// the active boss's display name, for the Java HUD header. The name
// comes from the boss registry, plain: the Susano stage renders as
// its own "Stage N of 5" line in the HUD (Batch P2, A10), never as a
// title suffix, so the two never disagree.
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_regionalActive(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return session.regionalActive(); }
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_regionalBossName(JNIEnv* env,jobject) {
 std::string name; { std::lock_guard<std::mutex> lock(arenaMutex); if(session.regionalActive()) { const auto* def=ramen::bossDef(session.regional->id()); name=def!=nullptr?def->displayName:""; } }
 return cachedJString(env,regionalBossNameCache,name);
}
// Render quality (D10): 0 Performance, 1 Balanced, 2 Automatic. The
// next frame recreates the offscreen framebuffer at the new target.
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_setRenderQuality(JNIEnv*,jobject,jint quality) { std::lock_guard<std::mutex> lock(arenaMutex); renderQuality=quality>=0 && quality<=2?quality:1; }
// Upscaler milestone 1: debug modes and thermal input. All three take
// arenaMutex; the Java side calls them on the GL thread (queueEvent, or
// directly from onSurfaceCreated) so a mode change never lands mid-frame.
// Mode values 0/1/2 map to Off/GpuOnly/GpuPlusModel; anything else is ignored.
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_setUpscaleMode(JNIEnv*,jobject,jint mode) { std::lock_guard<std::mutex> lock(arenaMutex); if(mode==0) upscaler.setMode(ramen::upscale::Mode::Off); else if(mode==1) upscaler.setMode(ramen::upscale::Mode::GpuOnly); else if(mode==2) upscaler.setMode(ramen::upscale::Mode::GpuPlusModel);
#if defined(RAMEN_BUILD_VULKAN_V5)
 if(vkRenderer) vkRenderer->setUpscaleMode(mode);
#endif
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_upscaleText(JNIEnv* env,jobject) { std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=upscaler.text(); } return cachedJString(env,upscaleTextCache,text); }
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_setThermalState(JNIEnv*,jobject,jint status,jfloat headroom) { std::lock_guard<std::mutex> lock(arenaMutex); upscaler.setThermal(ramen::upscale::ThermalSample{status,headroom}); session.npcTpu.setThermalStatus(static_cast<int>(status)); }
// Kuru Kuru logo texture upload (additive JNI; the 156/139 frame contract
// is untouched). GL-thread-only, like initialize()/resize(): NO arenaMutex,
// because that mutex guards session state, not GL state, and the upload
// must never land mid-frame. The Java side calls it from onSurfaceCreated
// (and only there), after initialize(). Validates before touching GL: a
// bad array leaves the previous logo state alone and the plaque keeps
// rendering the fallback sign red.
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_uploadLogoTexture(JNIEnv* env,jobject,jbyteArray rgba,jint w,jint h) {
 if(!rgba || w<1 || h<1 || w>1024 || h>1024) return false;
 const jsize len=env->GetArrayLength(rgba);
 if(len!=static_cast<jsize>(4)*w*h) return false;
 std::vector<unsigned char> bytes(static_cast<std::size_t>(len));
 env->GetByteArrayRegion(rgba,0,len,reinterpret_cast<jbyte*>(bytes.data()));
 if(env->ExceptionCheck()) { env->ExceptionClear(); return false; }
#if defined(RAMEN_BUILD_VULKAN_V5)
 if(vulkanBackendActive()) return vkRenderer->uploadLogo(bytes.data(),w,h);
#endif
 return gpu.uploadLogo(bytes.data(),w,h);
}
// Reduced-motion setting for the cinematic camera (M5): when set, the
// camera never leaves the gameplay frame and no shake is applied.
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_setReducedMotion(JNIEnv* env,jobject,jboolean reduced) { (void)env; std::lock_guard<std::mutex> lock(arenaMutex); session.reducedMotion=reduced; }
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_setAccessibilityOptions(JNIEnv* env,jobject,jboolean reducedMotion,jboolean autoCross,jboolean holdToMash,jboolean longerPrompts) { (void)env; std::lock_guard<std::mutex> lock(arenaMutex); session.reducedMotion=reducedMotion; session.autoCrossOpenStreets=autoCross; session.holdToMash=holdToMash; session.longerPrompts=longerPrompts; }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveOpening(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::saveOpeningState(opening); }
 auto result=env->NewByteArray(static_cast<jsize>(text.size()));
 if(result) env->SetByteArrayRegion(result,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data()));
 return result;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreOpening(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>1024) return false;
 std::string text(static_cast<size_t>(env->GetArrayLength(data)),'\0');
 env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data()));
 if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex);
 return ramen::loadOpeningState(text,opening);
}
// afterOrder=true only when resuming a fight checkpoint saved before the opening existed.
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_startOpening(JNIEnv*,jobject,jboolean afterOrder) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 if(session.fortuneBlocking()) return;
 session.clearCinematicStateForReplayOpening(); // D1: a replay mid-video must not strand videoPending/the def (the opening would freeze at the scan branch); same member list as the restart fix, after the fortune guard so a refused replay discards nothing.
 // A pristine (never-fought) legacy checkpoint still gets the opening; only real fight progress is resumed directly.
 const bool progress=arena.boss.phase>1 || arena.targetHealth<600 || arena.poltriumphDefeated;
 session.world.returnMarket();
 opening=afterOrder && progress?ramen::MarketOpening::afterOrder():ramen::MarketOpening::newGame();
 session.progress.beginRun(afterOrder&&progress?ramen::RunKind::Legacy:ramen::RunKind::Opening);
 meal.counterOpen=false; session.story.close(); session.cat.close(); session.winter.progress.close(); session.winter.continuation.close(); session.chats.close(); if(!opening.fightReady()) meal.fightRewarded=false;
}
// Phase 9 ramen counter. Separate RTMEAL 1 record: RTARENA 2 and RTOPEN 1 are unchanged.
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_restaurantText(JNIEnv* env,jobject,jint presence) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex);
  if(meal.counterOpen) {
   const unsigned masked=static_cast<unsigned>(presence)&ramen::kPresenceMask;
   // Single-surface rule (text-bombardment milestone): display mirrors
   // the counter branch's input-ownership order in Session::step (cat
   // menu, then story, then the story-quest modal, then the
   // customer/festival panels the counter menu opens). A panel or modal
   // that owns input owns the display alone; only the default view
   // carries the hospital line and the quest text.
   const std::string modal=ramen::storyModalText(session.quests,session.story.visits,ramen::StoryTrigger::Counter,&session.storyQuests.debate,&session.storyQuests.restaurant,&session.storyQuests.competition,&session.storyQuests.lateNight,session.clock.minuteOfDay,session.storyQuests.selection,&session.storyQuests.storm,&session.storyQuests.broth,&session.storyQuests.egg,&session.storyQuests.recipe,&session.storyQuests.brothCase,&session.storyQuests.bowl,&session.storyQuests.noodle,&session.storyQuests.rain,&session.storyQuests.medicinal,&session.storyQuests.listening,&session.storyQuests.table,&session.storyQuests.order,&session.storyQuests.chair,&session.storyQuests.panel);
   if(session.cat.menuOpen) text=ramen::catText(session.cat,session.story,masked,session.catWeather());
   else if(session.story.active) text=ramen::narrativeText(session.story);
   else if(session.hospital.watching) text=ramen::hospitalSceneText(session.hospital);
   else if(!modal.empty()) text=modal;
   else if(session.customer.open) text=ramen::customerText(session.customer);
   else if(session.festival.open()) text=session.festival.text();
   else {
    session.syncKaedamaOffer();
    text=ramen::restaurantText(meal,masked,session.progress.openingVictory,ramen::sealCount(session.bossProgress),session.bossProgress.susanoDefeated);
    if(session.completeGameMode) {
     int leadCur=0;
     for(unsigned pi=0;pi<12;pi++) if((masked&(1u<<pi))!=0) { leadCur=meal.diners[pi].cursor; break; }
     text+="\n"+ramen::counterTabHeaderLine(leadCur);
     text+="\n"+ramen::formatRamenPassport(session.districtShopsTastedMask);
     text+="\n"+session.dailyChalkboardText();
     if(session.activeShopBuff!=ramen::ShopBuffKind::None && session.activeShopBuffTicks>0) {
      text+="  ·  Active Buff: "+std::string(ramen::shopBuffLabel(session.activeShopBuff))+" ("+ramen::shopBuffRemainingText(session.activeShopBuffTicks)+")";
     }
     const std::string ctip=session.contextualTips.takeCounterTip();
     if(!ctip.empty()) text+="\n"+ctip;
    }
    text+="\n"+ramen::narrativeText(session.story)+"\n"+ramen::catText(session.cat,session.story,masked,session.catWeather());
    text+="\n"+ramen::hospitalText(session.hospital);
    text+=ramen::storyText(session.quests,session.story.visits,ramen::StoryTrigger::Counter,session.weather.raining(),session.storyQuests.selection,&session.storyQuests.debate,&session.storyQuests.restaurant,&session.storyQuests.competition,&session.storyQuests.lateNight,session.clock.minuteOfDay,&session.storyQuests.storm,&session.storyQuests.broth,&session.storyQuests.egg,&session.storyQuests.recipe,&session.storyQuests.brothCase,&session.storyQuests.bowl,&session.storyQuests.noodle,&session.storyQuests.rain,&session.storyQuests.medicinal,&session.storyQuests.listening,&session.storyQuests.table,&session.storyQuests.order,&session.storyQuests.chair,&session.storyQuests.panel);
    // Batch E (R3): the arc-quest next-step lines ride the default
    // view only, after the quest text, derived in
    // Session::counterQuestHandoffText. Panels and modals above own
    // the display alone and never see them.
    const auto completion=session.counterQuestCompletionText();
    if(!completion.empty()) text+="\n"+completion;
    const auto handoff=session.counterQuestHandoffText();
    if(!handoff.empty()) text+="\n"+handoff;
    // Batch F (R5): the counter signal line rides the default view
    // only, after the quest text and handoff, derived from the
    // counter visit clock in Session::counterSignalLine. Panels and
    // modals above own the display alone and never see it.
    const auto counterSig=session.counterSignalLine();
    if(!counterSig.empty()) text+="\n"+counterSig;
   }
  }
  text=session.xpPopupText()+text; // XP pop-up marker block, as worldText
 }
 return cachedJString(env,restaurantTextCache,text);
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveMeal(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::saveMealState(meal); }
 auto result=env->NewByteArray(static_cast<jsize>(text.size()));
 if(result) env->SetByteArrayRegion(result,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data()));
 return result;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreMeal(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>1024) return false;
 std::string text(static_cast<size_t>(env->GetArrayLength(data)),'\0');
 env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data()));
 if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex);
 if(!ramen::loadMealState(text,meal)) return false;
 if(meal.counterOpen && !session.counterAllowed()) meal.counterOpen=false; // never restore into the counter mid-opening or mid-fight
 return true;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_openCounter(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); if(session.fortuneBlocking()) return false; if(meal.counterOpen) { if(session.cat.menuOpen) return true; if(!session.story.active) session.story.talk(); return true; } return session.openCounter(); }
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restUntilMorning(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return session.restUntilMorning(); }
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_restartFight(JNIEnv*,jobject,jint presence) { std::lock_guard<std::mutex> lock(arenaMutex); session.restartFight(static_cast<unsigned>(presence)&ramen::kPresenceMask); }
// Regional restart (Batch S0, A7) and Boss Suite stub entry/exit
// (Batch S0): additive JNIs; the 156/139 frame contract is untouched.
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_restartRegionalFight(JNIEnv*,jobject,jint presence) { std::lock_guard<std::mutex> lock(arenaMutex); session.restartRegionalFight(static_cast<unsigned>(presence)&ramen::kPresenceMask); }
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_restartSuiteFight(JNIEnv*,jobject,jint presence) { std::lock_guard<std::mutex> lock(arenaMutex); session.restartSuiteFight(static_cast<unsigned>(presence)&ramen::kPresenceMask); }
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_abandonSuiteFight(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.abandonSuiteFight(); }
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_enterBossSuite(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.enterBossSuite(); }
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_clearBossSuiteStub(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.clearBossSuiteStub(); }
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_exitBossSuite(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session=ramen::Session{}; }
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_bossSuiteExitRequested(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return session.bossSuiteStubExitRequested; }
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_bossSuiteText(JNIEnv* env,jobject) { std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=session.bossSuiteText(); } return cachedJString(env,bossSuiteTextCache,text); }
// Phase 10: separate story record; older saves need no migration of the existing records.
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveStory(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::saveNarrative(session.story); }
 auto result=env->NewByteArray(static_cast<jsize>(text.size()));
 if(result) env->SetByteArrayRegion(result,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data()));
 return result;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreStory(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>1024) return false;
 std::string text(static_cast<size_t>(env->GetArrayLength(data)),'\0');
 env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data()));
 if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex);
 if(!ramen::loadNarrative(text,session.story)) return false;
 if(!meal.counterOpen) session.story.close();
 session.syncHandBuiltQuestMirrors(); // R1 M2: re-derive the quest 1 mirror after restore.
 return true;
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginStoryRestore(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); session.beginStoryRestore();
}
// Phase 11: cat relationships survive Activity/process recreation; no old schema changes.
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_openCat(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); return session.openCat();
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginCatRestore(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); session.beginCatRestore();
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveCat(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::saveCat(session.cat); }
 jbyteArray data=env->NewByteArray(static_cast<jsize>(text.size()));
 if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data()));
 return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreCat(JNIEnv* env,jobject,jbyteArray data) {
 if(!data) return false;
 const jsize size=env->GetArrayLength(data); if(size<=0 || size>1024) return false;
 std::string text(static_cast<std::size_t>(size),'\0'); env->GetByteArrayRegion(data,0,size,reinterpret_cast<jbyte*>(text.data()));
 if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex); return ramen::loadCat(text,session.cat);
}
// Phase 12 independent weather record; no migration/reset of prior records or Domain unlock.
// Weather depth pass 2: the full line (phase, forecast, intensity,
// wetness, cosmetic statement) is returned unconditionally. The old
// outdoors() gate made the counter line always blank (the counter is
// open exactly when outdoors() is false) and left pause indoors with
// an empty line, so the detail was displayed nowhere. Interior dry
// rendering is unchanged; this is menu text for planning the exit.
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_weatherText(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::weatherText(session.weather); }
 return cachedJString(env,weatherTextCache,text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginWeatherRestore(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); session.beginWeatherRestore();
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveWeather(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::saveWeather(session.weather); }
 jbyteArray data=env->NewByteArray(static_cast<jsize>(text.size()));
 if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data()));
 return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreWeather(JNIEnv* env,jobject,jbyteArray data) {
 if(!data) return false;
 const jsize size=env->GetArrayLength(data); if(size<=0 || size>1024) return false;
 std::string text(static_cast<std::size_t>(size),'\0'); env->GetByteArrayRegion(data,0,size,reinterpret_cast<jbyte*>(text.data()));
 if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex); return ramen::loadWeather(text,session.weather);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_dismissXpPopups(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 session.dismissXpPopups();
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_beginExploration(JNIEnv*,jobject,jint presence) {
 std::lock_guard<std::mutex> lock(arenaMutex); return session.beginExploration(static_cast<unsigned>(presence)&ramen::kPresenceMask);
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_exploreRefusalText(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=session.exploreRefusalReason(); }
 return cachedJString(env,exploreRefusalCache,text);
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_counterRefusalText(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=session.counterRefusalReason(); }
 return cachedJString(env,counterRefusalCache,text);
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_catRefusalText(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=session.catRefusalReason(); }
 return cachedJString(env,catRefusalCache,text);
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_retreatAvailable(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 return session.marketRetreatAvailable() ? JNI_TRUE : JNI_FALSE;
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_worldText(JNIEnv* env,jobject,jint presence) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex);
  // F1: the pending Market story modal renders here, before the
  // ambientText fallback, so a branch that owns the frame is visible
  // instead of hiding behind the stuck return banner. Empty unless a
  // Market story quest is pending and not deferred this visit.
  const std::string storyModal=session.marketStoryModalText();
  const std::string epilogueHud=session.epilogueHudText(static_cast<unsigned>(presence)&ramen::kPresenceMask);
  if(!epilogueHud.empty()) text=epilogueHud; // the Fifth Bowl epilogue owns input after the Susano victory, so it owns the display
  else if(session.domainShowScene.active) {
   text=ramen::genoSceneHeader(true)+"\n"+session.ambientText;
   text+=session.domainShowScene.ticks<ramen::kDomainShowWatchEnd?"\nWatch the vision. Controls are paused.":session.domainShowScene.armed?"\nPress Confirm to see the results.":"\nRelease all controls, then press Confirm to see the results.";
  } else if(session.genoScene.active) {
   text=ramen::genoSceneHeader(false)+"\n"+session.ambientText;
   text+=session.genoScene.ticks<360?"\n"+ramen::genoPausedLine():session.genoScene.armed?"\nPress Confirm to explore Worcester.":"\nRelease all controls, then press Confirm to explore Worcester.";
  } else if(session.marketFront.active) text=session.marketFrontText();
  else if(session.chats.active()) text=ramen::chatText(session.chats);
  else if(session.winter.modalActive()) text=ramen::winterText(session.winter,session.world,static_cast<unsigned>(presence)&ramen::kPresenceMask);
  else if(!storyModal.empty()) text="WORCESTER\n"+storyModal;
  else if(!session.ambientText.empty() && session.ambientTextTicks>0) {
   text=session.ambientBannerText(static_cast<unsigned>(presence)&ramen::kPresenceMask);
   const auto next=text.find("\nNext: ");
   // A live conversation is the banner. The quest stays in the guide
   // underneath; it does not insert itself into what the person said.
   const bool npcTalk=!session.npcDialogueSpeech.empty() && session.ambientText==session.npcDialogueBanner;
   if(!npcTalk && (next!=std::string::npos || (session.shopVisit.active && session.shopVisit.isMiss()))) {
    const auto quest=session.questGuidance();
    if(!quest.empty() && next!=std::string::npos) {
     const auto end=text.find('\n',next+1);
     text.replace(next+1,end==std::string::npos?end:end-next-1,quest);
    } else if(!quest.empty()) {
     const auto heading=text.find('\n');
     text.insert(heading==std::string::npos?text.size():heading,"\n"+quest);
    }
   }
  }
  // Day 3 G1: the exploration guide is the default in-world content, not
  // a replacement for transient messages. The Geno lesson, NPC chat,
  // winter modal, Market story modal, and ambientText above still take precedence while present;
  // when none is active the guide (area, gates, landmarks, boss spots,
  // plaques, controls) is what the player sees. Derived from live session
  // state by Session::explorationGuideText, the same path host tests cover.
  else text=session.explorationGuideText(static_cast<unsigned>(presence)&ramen::kPresenceMask,true);
   // XP pop-up (Boss 2026-12-13): marker block rides the existing
   // text surface; Java lifts it into the pop-up view. No new JNI.
   text=session.xpPopupText()+text;
 }
 return cachedJString(env,worldTextCache,text);
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_placeText(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 const char* name=session.world.exploring?ramen::kAreas[static_cast<std::size_t>(session.world.area)].name:"Worcester Public Market";
 const auto goal=session.placeObjectiveText();const auto text=std::string(name)+(goal.empty()?"":"\n\n"+goal); // Phase E1: pause header carries the current step; the full objective lives in the Quest Journal
 return env->NewStringUTF(text.c_str());
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_useAntidote(JNIEnv*,jobject,jint player) {
 std::lock_guard<std::mutex> lock(arenaMutex);return session.useAntidote(static_cast<unsigned>(player));
}
// Fixed player identity: the four players are named people, not customizable slots.
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_playerName(JNIEnv* env,jobject,jint slot) {
 return env->NewStringUTF(ramen::playerName(static_cast<unsigned>(slot)));
}
// Packed chat cue for CuePlayer: high 16 bits = blip Hz, low 16 bits = ms; 0 = no chat active.
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_chatCue(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 if(!session.chats.active()) return 0;
 const int hz=ramen::chatCueHz(session.chats),ms=ramen::chatCueMs(session.chats);
 if(hz<=0 || ms<=0 || hz>65535 || ms>65535) return 0;
 return (hz<<16)|ms;
}
// Voice milestone (C4): the packed voice event for the Java poll:
// "<sequence>\n<stopSequence>\n<text>". One call returns the whole
// event atomically under the arena mutex, so Java never sees a sequence
// from one refresh paired with text from another. Empty text with an
// advanced stopSequence means "stop speaking".
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_voiceEvent(JNIEnv* env,jobject) {
 std::string packed; { std::lock_guard<std::mutex> lock(arenaMutex); packed=std::to_string(session.voice.sequence)+"\n"+std::to_string(session.voice.stopSequence)+"\n"+session.voice.text; }
 return cachedJString(env,voiceEventCache,packed);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginWorldRestore(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); session.beginWorldRestore();
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveWorld(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::saveWorld(session.world); }
 jbyteArray data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreWorld(JNIEnv* env,jobject,jbyteArray data) {
 if(!data) return false; const jsize size=env->GetArrayLength(data); if(size<=0 || size>1024) return false;
 std::string text(static_cast<std::size_t>(size),'\0'); env->GetByteArrayRegion(data,0,size,reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreWorldState(text);
}
// Phase 14 diagnostics are never serialized with gameplay or used for game rules.
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_configureProfile(JNIEnv*,jobject,jboolean enabled,jboolean reset) {
 std::lock_guard<std::mutex> lock(arenaMutex); profiler.enabled=enabled; if(reset) {profiler.reset();frameStats={};refreshFrameStatsSink();++gpuClock.epoch;gpuClock.completedCount=0;}
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_recordProfileFrame(JNIEnv*,jobject,jlong interval,jlong memory) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 if(interval>0) profiler.record(ramen::ProfileMetric::Frame,static_cast<std::uint64_t>(interval));
 if(memory>=0) profiler.record(ramen::ProfileMetric::Memory,static_cast<std::uint64_t>(memory));
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_profileText(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=profiler.text(); if(profiler.enabled) text+="\n"+upscaler.text(); } return cachedJString(env,profileTextCache,text);
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_profileJson(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=profiler.json(); } return env->NewStringUTF(text.c_str());
}
// Passive telemetry (P4): additive JNI, no frame-contract change.
// configureTelemetry flips the ring flag and re-arms the FrameStats
// sink; telemetryDrain returns the drained records as newline
// delimited JSON (empty string when nothing was recorded). Both run
// under arenaMutex, like the profiler JNI above.
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_configureTelemetry(JNIEnv*,jobject,jboolean enabled) {
 std::lock_guard<std::mutex> lock(arenaMutex); telemetryRing.setEnabled(enabled!=0); refreshFrameStatsSink();
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_telemetryDrain(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::telemetryDrainJson(telemetryRing); } return env->NewStringUTF(text.c_str());
}
// RAMEN QA LAB (validation P5): additive JNI, no frame-contract
// change. The replay and codec checks run on scratch Sessions
// built inside the call (gameplay/qa_lab.h): they never reference
// the live session or arena globals, never call a restore path,
// and never touch files or prefs. They take arenaMutex
// conservatively, like the profiler JNI, serializing the scratch
// work against paused renders. The render-probe trio arms,
// reads, and reports the one-frame capture; the scene itself is
// set through the existing setGraphicsProbeScene (scene 1 only,
// the render-only fixture) from the Lab panel flow.
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_qaRunReplayOnce(JNIEnv* env,jobject,jstring text) {
 std::string line;
 {
  std::lock_guard<std::mutex> lock(arenaMutex);
  if(text==nullptr) { line="ok=0;error=null replay text;ticks=0;checkpoints=0;hashes=;golden="; }
  else {
   const char* chars=env->GetStringUTFChars(text,nullptr);
   if(chars==nullptr) { line="ok=0;error=replay text unavailable;ticks=0;checkpoints=0;hashes=;golden="; }
   else {
    line=ramen::qaReplayResultLine(ramen::qaRunReplayOnceText(std::string(chars)));
    env->ReleaseStringUTFChars(text,chars);
   }
  }
 }
 return env->NewStringUTF(line.c_str());
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_qaCodecRoundTrip(JNIEnv* env,jobject) {
 std::string line; { std::lock_guard<std::mutex> lock(arenaMutex); line=ramen::qaCodecResultLine(ramen::qaCodecRoundTrip()); } return env->NewStringUTF(line.c_str());
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_qaArmRenderProbe(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); qaRenderArmed=true; qaRenderCaptured=false; qaRenderDraws=0; qaRenderGlError=0;
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_qaRenderProbeResult(JNIEnv* env,jobject) {
 std::string line; { std::lock_guard<std::mutex> lock(arenaMutex); line=std::string("captured=")+(qaRenderCaptured?"1":"0")+";draws="+std::to_string(qaRenderDraws)+";gl_error="+std::to_string(qaRenderGlError); } return env->NewStringUTF(line.c_str());
}
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_qaProbeScene(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); return static_cast<jint>(graphicsProbeScene);
}
// Phase16: independent modular narrative record; all older record schemas remain intact.
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_openWinter(JNIEnv*,jobject,jint presence) {
 std::lock_guard<std::mutex> lock(arenaMutex); return session.openWinter(static_cast<unsigned>(presence)&ramen::kPresenceMask);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginWinterRestore(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); session.beginWinterRestore();
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveWinter(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::saveWinter(session.winter); }
 auto data=env->NewByteArray(static_cast<jsize>(text.size()));
 if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreWinter(JNIEnv* env,jobject,jbyteArray data) {
 if(!data) return false; const jsize size=env->GetArrayLength(data); if(size<=0 || size>4096) return false;
 std::string text(static_cast<std::size_t>(size),'\0'); env->GetByteArrayRegion(data,0,size,reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex); const bool ok=ramen::loadWinter(text,session.winter); if(ok) session.syncHandBuiltQuestMirrors(); return ok;
}
// Section20 main-story gate: independent record, no optional return/explanation API.
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginFortuneRestore(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); session.beginFortuneRestore();
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_fortuneActive(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); return session.fortuneBlocking();
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_fortuneText(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::fortuneText(session.fortune); } return env->NewStringUTF(text.c_str());
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveFortune(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::saveFortune(session.fortune); }
 auto data=env->NewByteArray(static_cast<jsize>(text.size()));
 if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreFortune(JNIEnv* env,jobject,jbyteArray data) {
 if(!data) return false; const jsize size=env->GetArrayLength(data); if(size<=0 || size>128) return false;
 std::string text(static_cast<std::size_t>(size),'\0'); env->GetByteArrayRegion(data,0,size,reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex); const bool ok=ramen::loadFortune(text,session.fortune); if(ok) session.syncHandBuiltQuestMirrors(); return ok;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_openNpcChat(JNIEnv*,jobject,jint presence) {
 std::lock_guard<std::mutex> lock(arenaMutex); return session.openNpcChat(static_cast<unsigned>(presence)&ramen::kPresenceMask);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginChatRestore(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); session.beginChatRestore();
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveChats(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::saveChats(session.chats); }
 auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreChats(JNIEnv* env,jobject,jbyteArray data) {
 if(!data) return false; const jsize size=env->GetArrayLength(data); if(size<=0 || size>512) return false;
 std::string text(static_cast<std::size_t>(size),'\0'); env->GetByteArrayRegion(data,0,size,reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex); return ramen::loadChats(text,session.chats);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginQuestRestore(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); session.beginQuestRestore();
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveQuests(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::saveQuests(session.quests); }
 auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreQuests(JNIEnv* env,jobject,jbyteArray data) {
 if(!data) return false; const jsize size=env->GetArrayLength(data); if(size<=0 || size>1024) return false;
 std::string text(static_cast<std::size_t>(size),'\0'); env->GetByteArrayRegion(data,0,size,reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false;
 // H4: the quest restore completes the RTQUEST + loadouts pair (loadouts
 // restore earlier in the Java sequence), so derive the pending Perfect
 // Pressure challenge here. D9-6: derive the story loadout rewards the
 // same way, beside it. No save record is added.
 std::lock_guard<std::mutex> lock(arenaMutex); const bool ok=ramen::loadQuests(text,session.quests); if(ok) { session.derivePressureChallengePending(); session.deriveStoryLoadoutRewards(); session.syncHandBuiltQuestMirrors(); } return ok;
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginHospitalRestore(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); session.beginHospitalRestore();
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveHospital(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::saveHospital(session.hospital); }
 auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreHospital(JNIEnv* env,jobject,jbyteArray data) {
 if(!data) return false; const jsize size=env->GetArrayLength(data); if(size<=0 || size>256) return false;
 std::string text(static_cast<std::size_t>(size),'\0'); env->GetByteArrayRegion(data,0,size,reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex); return ramen::loadHospital(text,session.hospital);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_prepareFortuneRestore(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); session.prepareFortuneRestore();
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_mergeFortune(JNIEnv* env,jobject,jbyteArray a,jbyteArray b) {
 auto read=[env](jbyteArray data) {
  if(!data) return std::string{}; const jsize size=env->GetArrayLength(data); if(size<=0 || size>128) return std::string{};
  std::string text(static_cast<std::size_t>(size),'\0'); env->GetByteArrayRegion(data,0,size,reinterpret_cast<jbyte*>(text.data())); return text;
 };
 const auto first=read(a); if(env->ExceptionCheck()) { env->ExceptionClear(); return nullptr; } const auto second=read(b); if(env->ExceptionCheck()) { env->ExceptionClear(); return nullptr; }
 ramen::FortuneEncounter merged; if(!ramen::mergeFortune(first,second,merged)) return nullptr;
 const auto text=ramen::saveFortune(merged); auto result=env->NewByteArray(static_cast<jsize>(text.size()));
 if(result) env->SetByteArrayRegion(result,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return result;
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_skipArrival(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); if(!session.fortuneBlocking()) opening.skipEntrance(); }

extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_newCampaign(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session=ramen::Session{}; }

// Progression is an independent bounded record; existing arena/meal/opening schemas stay intact.
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginProgressRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginProgressRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveProgress(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveProgress(session.progress); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreProgress(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>512) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return ramen::loadProgress(text,session.progress);
}
// Culinary Power Progression levels and loadouts are independent bounded
// records; existing arena/meal/opening schemas stay intact. UNVERIFIED on
// device: the C++ save/load is host-tested, but the Java call sites that
// invoke these have not been built or run on the Pixel yet. Restore levels
// before loadouts: loadout validation checks the equipped techniques
// against the player's level.
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginLevelRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginLevelRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveLevels(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=session.saveLevelsText(); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreLevels(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreLevels(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginLoadoutRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginLoadoutRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveLoadouts(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=session.saveLoadoutsText(); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreLoadouts(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreLoadouts(text);
}
// Technique mastery (RTMASTERY 1) is an independent bounded record; an
// older save without it keeps the all-Apprentice default. UNVERIFIED on
// device: the C++ save/load is host-tested, but the Java call sites that
// invoke these have not been built or run on the Pixel yet.
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginMasteryRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginMasteryRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveMastery(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=session.saveMasteryText(); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreMastery(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreMastery(text);
}
// Character profiles (expansion Phase C, RTPROFILE 2 since Phase H; v1 records still load): the roster lives
// in the separate "profiles" prefs file, never in the campaign
// checkpoint. The JNI size guard is 65536 (the RTPROFILE record cap),
// NOT 2048: a full 32-profile roster exceeds the per-record caps used
// by the slot arrays. confirmProfilesCommitted advances the M-4
// watermark and is called only after the Java prefs commit succeeds.
// UNVERIFIED on device: the C++ save/load is host-tested, but the Java
// call sites have not been built or run on the Pixel yet.
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginProfileRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginProfileRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveProfiles(JNIEnv* env,jobject) {
 // Phase E: flush bound slots into their profiles before serializing,
 // so progression earned during play survives the next profile-derived
 // load. No-op when ungoverned; the roster is untouched otherwise.
 std::lock_guard<std::mutex> lock(arenaMutex); session.flushSlotsToProfiles(); const auto text=ramen::saveRoster(session.profileStore.roster); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreProfiles(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>65536) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreProfiles(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_confirmProfilesCommitted(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.confirmProfilesCommitted(); }
// Host campaign + credit log (expansion Phase H): the RTCAMPAIGN 1
// record lives in the checkpoint prefs file (key "campaign"), the
// RTAPPLIED 1 credit log in the "profiles" prefs file (key
// "creditApplied", committed in the same batch as the roster).
// saveCampaign returns an empty array when no campaign exists, so
// Java writes no record; assignFreshCampaignId is a no-op when an
// id already exists. UNVERIFIED on device: the C++ save/load is
// host-tested, but the Java call sites have not been built or run
// on the Pixel yet.
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginCampaignRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginCampaignRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveCampaign(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=session.saveCampaignText(); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreCampaign(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>1024) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreCampaign(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_assignFreshCampaignId(JNIEnv*,jobject,jlong nonce) { std::lock_guard<std::mutex> lock(arenaMutex); session.assignFreshCampaignId(static_cast<std::uint64_t>(nonce)); }
// Save slots + shop checkpoints (Boss design 2026-12-09, format
// extension approved): the RTSLOT 1 record lives in the slot's prefs
// file (key "slot"). canSaveNow gates the lifecycle save: a fight, an
// ambush, or a QTE cinematic refuses, and the last checkpoint save
// stands. applyCheckpointPlacement runs after Continue restores, so
// the party resumes at the furthest valid ramen-shop checkpoint.
// Frame contract unchanged: 156/139/13.
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveSlotMeta(JNIEnv* env,jobject,jint slot) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=session.saveSlotMetaText(slot); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_canSaveNow(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return session.canSaveNow(); }
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_saveRefusalReason(JNIEnv* env,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return env->NewStringUTF(session.saveRefusalReason().c_str()); }
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_checkpointLabel(JNIEnv* env,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return env->NewStringUTF(session.checkpointLabel().c_str()); }
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_applyCheckpointPlacement(JNIEnv*,jobject,jint presence) { std::lock_guard<std::mutex> lock(arenaMutex); session.applyCheckpointPlacement(static_cast<unsigned>(presence)); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveCreditLog(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=session.saveCreditLogText(); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreCreditLog(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>65536) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreCreditLog(text);
}
// ---- Phase F lobby bridge (ControllerActivity + host/binding setters) ----
// The lobby edits the roster and drives save migration through the same
// Session store the game uses. Roster functions are mutex-guarded like
// the GameActivity profile functions above. The migration step functions
// are STATELESS and pure: Java passes a snapshot of the four "profiles"
// prefs keys, the real protocol function runs against an in-memory
// ProfilePrefs preloaded from that snapshot, and the result encodes the
// outcome plus the ONE batch Java must apply with a single
// SharedPreferences commit() (A-C1: torn-batch windows exist only if
// putBatch is not atomic). Nothing here touches prefs storage.
// Snapshot mask bits: 1 roster, 2 journal, 4 backup, 8 applied.
// Step result encoding: "<outcomeCode>" then zero or more batch lines,
// "W\t<key>\t<hex value>" for writes and "R\t<key>" for removals.
// MigrationOutcome codes follow the enum order in save_migration.h:
// 0 Prepared, 1 Committed, 2 AlreadyApplied, 3 JournalInFlight,
// 4 RosterChanged, 5 NotPrepared, 6 InvalidCommit, 7 CorruptStore,
// 8 StorageFailed, 9 VerifyFailed. RecoveryOutcome codes: 0 NoJournal,
// 1 RolledBack, 2 RolledForward, 3 CorruptJournal, 4 Inconsistent,
// 5 StorageFailed. The Java driver (MigrationDriver) pins these codes.
namespace {
std::string pfJniString(JNIEnv* env,jstring value) {
 if(!value) return std::string();
 const char* chars=env->GetStringUTFChars(value,nullptr);
 if(!chars) return std::string();
 std::string out(chars);
 env->ReleaseStringUTFChars(value,chars);
 return out;
}
bool pfJniBytes(JNIEnv* env,jbyteArray data,std::string& out) {
 if(!data) { out.clear(); return true; }
 if(env->GetArrayLength(data)>65536) return false;
 out.assign(static_cast<std::size_t>(env->GetArrayLength(data)),'\0');
 env->GetByteArrayRegion(data,0,static_cast<jsize>(out.size()),reinterpret_cast<jbyte*>(out.data()));
 if(env->ExceptionCheck()) { env->ExceptionClear(); return false; } return true;
}
jstring pfJniNewString(JNIEnv* env,const std::string& text) { return env->NewStringUTF(text.c_str()); }
jbyteArray pfJniNewBytes(JNIEnv* env,const std::string& text) {
 auto data=env->NewByteArray(static_cast<jsize>(text.size()));
 if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data()));
 return data;
}
bool pfParseInt(const std::string& text,int& out) {
 if(text.empty()) return false;
 std::size_t i=0; bool neg=false;
 if(text[0]=='-') { neg=true; i=1; if(text.size()==1) return false; }
 long v=0;
 for(;i<text.size();i++) { if(text[i]<'0' || text[i]>'9') return false; v=v*10+(text[i]-'0'); if(v>1000000) return false; }
 out=neg?-static_cast<int>(v):static_cast<int>(v); return true;
}
bool pfParseU64(const std::string& text,std::uint64_t& out) {
 if(text.empty()) return false;
 std::uint64_t v=0;
 for(char c:text) { if(c<'0' || c>'9') return false; const unsigned d=static_cast<unsigned>(c-'0'); if(v>(std::numeric_limits<std::uint64_t>::max()-d)/10ull) return false; v=v*10ull+d; }
 out=v; return true;
}
std::vector<std::string> pfSplit(const std::string& text,char sep) {
 std::vector<std::string> parts; std::string cur;
 for(char c:text) { if(c==sep) { parts.push_back(cur); cur.clear(); } else cur+=c; }
 parts.push_back(cur); return parts;
}
struct PfSnapshotPrefs : ramen::ProfilePrefs {
 std::map<std::string,std::string> values;
 std::vector<std::pair<std::string,std::string>> lastWrites;
 std::vector<std::string> lastRemovals;
 bool batched{false};
 bool contains(const std::string& key) const override { return values.find(key)!=values.end(); }
 std::string get(const std::string& key) const override { auto it=values.find(key); return it==values.end()?std::string():it->second; }
 bool putBatch(const std::vector<std::pair<std::string,std::string>>& writes,const std::vector<std::string>& removals) override {
  lastWrites=writes; lastRemovals=removals; batched=true;
  for(const auto& w:writes) values[w.first]=w.second;
  for(const auto& r:removals) values.erase(r);
  return true;
 }
};
void pfLoadSnapshot(JNIEnv* env,PfSnapshotPrefs& prefs,jstring roster,jstring journal,jstring backup,jstring applied,jint mask) {
 if((mask&1)!=0) prefs.values[ramen::kProfilePrefsRosterKey]=pfJniString(env,roster);
 if((mask&2)!=0) prefs.values[ramen::kProfilePrefsJournalKey]=pfJniString(env,journal);
 if((mask&4)!=0) prefs.values[ramen::kProfilePrefsBackupKey]=pfJniString(env,backup);
 if((mask&8)!=0) prefs.values[ramen::kProfilePrefsAppliedKey]=pfJniString(env,applied);
}
std::string pfEncodeStep(int outcome,const PfSnapshotPrefs& prefs) {
 std::string out=std::to_string(outcome);
 if(prefs.batched) {
  for(const auto& w:prefs.lastWrites) { out+='\n'; out+='W'; out+='\t'; out+=w.first; out+='\t'; out+=ramen::hexEncodeBytes(w.second); }
  for(const auto& r:prefs.lastRemovals) { out+='\n'; out+='R'; out+='\t'; out+=r; }
 }
 return out;
}
std::string pfEncodeBundle(const ramen::MigrationCommit& commit) {
 std::string out=std::to_string(commit.eventId);
 out+='\n'; out+=ramen::hexEncodeBytes(commit.rosterText);
 out+='\n'; out+=ramen::hexEncodeBytes(commit.baseRosterText);
 out+='\n'; out+=ramen::hexEncodeBytes(commit.backupText);
 out+='\n'; out+=ramen::hexEncodeBytes(commit.journalText);
 out+='\n';
 for(int i=0;i<12;i++) { if(i!=0) out+=','; out+=std::to_string(commit.assignedIds[static_cast<std::size_t>(i)]); }
 return out;
}
bool pfDecodeBundle(const std::string& text,ramen::MigrationCommit& out) {
 const auto fields=pfSplit(text,'\n');
 if(fields.size()!=6) return false;
 std::uint64_t eventId=0;
 if(!pfParseU64(fields[0],eventId) || eventId==0) return false;
 std::string rosterText,baseText,backupText,journalText;
 if(!ramen::hexDecodeBytes(fields[1],rosterText) || !ramen::hexDecodeBytes(fields[2],baseText) || !ramen::hexDecodeBytes(fields[3],backupText) || !ramen::hexDecodeBytes(fields[4],journalText)) return false;
 ramen::CharacterRoster candidate;
 if(!ramen::loadRoster(rosterText,candidate)) return false;
 const auto ids=pfSplit(fields[5],',');
 if(ids.size()!=12) return false;
 ramen::MigrationCommit commit;
 for(int i=0;i<12;i++) if(!pfParseU64(ids[static_cast<std::size_t>(i)],commit.assignedIds[static_cast<std::size_t>(i)])) return false;
 commit.candidateRoster=candidate; commit.rosterText=rosterText; commit.baseRosterText=baseText; commit.backupText=backupText; commit.journalText=journalText; commit.eventId=eventId;
 out=commit; return true;
}
} // namespace
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_bindSlotProfile(JNIEnv*,jobject,jint slot,jlong id) { std::lock_guard<std::mutex> lock(arenaMutex); return session.bindSlotProfile(static_cast<int>(slot),static_cast<ramen::ProfileId>(id)); }
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_setHostProfile(JNIEnv*,jobject,jlong id) { std::lock_guard<std::mutex> lock(arenaMutex); return session.setHostProfile(static_cast<ramen::ProfileId>(id)); }
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_ControllerActivity_profileRosterLoad(JNIEnv* env,jobject,jbyteArray data) {
 std::string text; const bool present=data!=nullptr;
 if(!pfJniBytes(env,data,text)) return false;
 std::lock_guard<std::mutex> lock(arenaMutex); session.beginProfileRestore();
 if(!present || text.empty()) return true;
 return session.restoreProfiles(text);
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_ControllerActivity_profileRosterSave(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); session.flushSlotsToProfiles(); return pfJniNewBytes(env,ramen::saveRoster(session.profileStore.roster));
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_ControllerActivity_profileRosterConfirm(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.confirmProfilesCommitted(); }
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_ControllerActivity_profileList(JNIEnv* env,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return pfJniNewString(env,session.profileListText()); }
extern "C" JNIEXPORT jlong JNICALL Java_com_ramentime_game_controllers_ControllerActivity_profileCreate(JNIEnv* env,jobject,jint templateIndex,jstring name) {
 const std::string displayName=pfJniString(env,name);
 std::lock_guard<std::mutex> lock(arenaMutex); ramen::ProfileId id=ramen::kInvalidProfileId;
 if(!session.profileCreate(static_cast<int>(templateIndex),displayName,id)) return 0;
 return static_cast<jlong>(id);
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_ControllerActivity_profileRename(JNIEnv* env,jobject,jlong id,jstring name) {
 const std::string displayName=pfJniString(env,name);
 std::lock_guard<std::mutex> lock(arenaMutex); return session.profileRename(static_cast<ramen::ProfileId>(id),displayName);
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_ControllerActivity_profileDelete(JNIEnv*,jobject,jlong id,jboolean confirmed) {
 std::lock_guard<std::mutex> lock(arenaMutex); return session.profileDelete(static_cast<ramen::ProfileId>(id),confirmed!=0);
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_ControllerActivity_migrationPropose(JNIEnv* env,jobject,jbyteArray levels,jbyteArray loadouts,jbyteArray mastery) {
 std::string levelsText,loadoutsText,masteryText;
 if(!pfJniBytes(env,levels,levelsText) || !pfJniBytes(env,loadouts,loadoutsText) || !pfJniBytes(env,mastery,masteryText)) return nullptr;
 ramen::MigrationProposal proposal;
 if(!ramen::proposeMigration(levelsText,loadoutsText,masteryText,proposal)) return nullptr;
 std::string out=std::to_string(proposal.legacy.slotCount);
 for(int i=0;i<proposal.legacy.slotCount;i++) {
  const auto& slot=proposal.slots[static_cast<std::size_t>(i)];
  const auto& level=proposal.legacy.levels[static_cast<std::size_t>(i)];
  out+='\n'; out+='S'; out+='\t'; out+=std::to_string(slot.slot); out+='\t'; out+=std::to_string(slot.templateIndex); out+='\t'; out+=ramen::hexEncodeName(slot.displayName); out+='\t'; out+=std::to_string(level.level); out+='\t'; out+=std::to_string(level.bossWins); out+='\t'; out+=std::to_string(level.repeatWins);
 }
 return pfJniNewString(env,out);
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_ControllerActivity_migrationConfirm(JNIEnv* env,jobject,jbyteArray levels,jbyteArray loadouts,jbyteArray mastery,jstring confirmations,jbyteArray roster) {
 std::string levelsText,loadoutsText,masteryText,rosterText;
 if(!pfJniBytes(env,levels,levelsText) || !pfJniBytes(env,loadouts,loadoutsText) || !pfJniBytes(env,mastery,masteryText) || !pfJniBytes(env,roster,rosterText)) return nullptr;
 std::array<ramen::SlotConfirmation,12> conf{};
 const auto lines=pfSplit(pfJniString(env,confirmations),'\n');
 for(const auto& line:lines) {
  if(line.empty()) continue;
  const auto fields=pfSplit(line,'\t');
  if(fields.size()!=4) return nullptr;
  int slot=0,confirmed=0,tmpl=-1;
  if(!pfParseInt(fields[0],slot) || slot<0 || slot>=12) return nullptr;
  if(!pfParseInt(fields[1],confirmed) || (confirmed!=0 && confirmed!=1)) return nullptr;
  if(!pfParseInt(fields[2],tmpl) || tmpl<-1) return nullptr;
  std::string name;
  if(!fields[3].empty() && !ramen::hexDecodeBytes(fields[3],name)) return nullptr;
  conf[static_cast<std::size_t>(slot)].confirmed=confirmed!=0; conf[static_cast<std::size_t>(slot)].templateIndex=tmpl; conf[static_cast<std::size_t>(slot)].displayName=name;
 }
 ramen::MigrationProposal proposal;
 if(!ramen::proposeMigration(levelsText,loadoutsText,masteryText,proposal)) return nullptr;
 ramen::CharacterRoster base;
 if(roster!=nullptr && !ramen::loadRoster(rosterText,base)) return nullptr;
 ramen::MigrationCommit commit;
 if(ramen::confirmMigration(proposal,conf,base,commit)!=ramen::ConfirmResult::Ok) return nullptr;
 return pfJniNewString(env,pfEncodeBundle(commit));
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_ControllerActivity_migrationPrepare(JNIEnv* env,jobject,jstring bundle,jstring roster,jstring journal,jstring backup,jstring applied,jint mask) {
 ramen::MigrationCommit commit;
 if(!pfDecodeBundle(pfJniString(env,bundle),commit)) return pfJniNewString(env,"6");
 PfSnapshotPrefs prefs; pfLoadSnapshot(env,prefs,roster,journal,backup,applied,mask);
 return pfJniNewString(env,pfEncodeStep(static_cast<int>(ramen::prepareMigration(prefs,commit)),prefs));
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_ControllerActivity_migrationCommit(JNIEnv* env,jobject,jstring bundle,jstring roster,jstring journal,jstring backup,jstring applied,jint mask) {
 ramen::MigrationCommit commit;
 if(!pfDecodeBundle(pfJniString(env,bundle),commit)) return pfJniNewString(env,"6");
 PfSnapshotPrefs prefs; pfLoadSnapshot(env,prefs,roster,journal,backup,applied,mask);
 return pfJniNewString(env,pfEncodeStep(static_cast<int>(ramen::commitMigration(prefs,commit)),prefs));
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_ControllerActivity_migrationRecover(JNIEnv* env,jobject,jstring roster,jstring journal,jstring backup,jstring applied,jint mask) {
 PfSnapshotPrefs prefs; pfLoadSnapshot(env,prefs,roster,journal,backup,applied,mask);
 return pfJniNewString(env,pfEncodeStep(static_cast<int>(ramen::recoverMigration(prefs)),prefs));
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_ControllerActivity_migrationVerify(JNIEnv* env,jobject,jstring bundle,jstring roster,jstring applied,jboolean journalPresent) {
 ramen::MigrationCommit commit;
 if(!pfDecodeBundle(pfJniString(env,bundle),commit)) return false;
 return ramen::verifyMigrationResult(pfJniString(env,roster),pfJniString(env,applied),journalPresent!=0,commit);
}
// Boss-fight gate (expansion Phase E): the Java join-deferral gate
// reads this once per frame (cached) and defers new joins while true.
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_choiceModalActive(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return session.choiceModalActive(); } // Session 0.1.51 finding 1: additive JNI, the 156/139 frame contract is untouched
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_openingArenaActive(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 return session.openingArenaLayout() && !session.regionalActive() && session.bossFightActive();
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_bossFightActive(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return session.bossFightActive(); }
// Living Worcester / boss records (RTCLOCK, RTSTUGGLE, RTTURTLE, RTMISSRAMEN, RTMISSIN, RTNPC,
// RTTECHNO, RTBOSS, RTDOMAIN). Independent bounded records; an older save
// without any of them keeps the defaults. UNVERIFIED on device: the C++
// save/load is host-tested, but the Java call sites have not been built or
// run on the Pixel yet. Restore order: clock before NPCs (schedules read
// it); levels before loadouts (already established); boss before domain
// (the secret gate reads boss state).
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginClockRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginClockRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveClock(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveWorldClock(session.clock); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreClock(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreClock(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginStuggleRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginStuggleRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveStuggle(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveStuggle(session.stuggle); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreStuggle(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreStuggle(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginTurtleRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginTurtleRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveTurtle(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveTurtleBoy(session.turtle); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreTurtle(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreTurtle(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginMissRamenRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginMissRamenRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveMissRamen(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveMissRamenExterior(session.missRamen); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreMissRamen(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreMissRamen(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginMissInteriorRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginMissInteriorRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveMissInterior(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveMissRamenInterior(session.missInterior); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreMissInterior(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreMissInterior(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginTotalityWallRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginTotalityWallRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveTotalityWall(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveTotalityWall(session.totalityWall); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreTotalityWall(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreTotalityWall(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginWorcesterCommonRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginWorcesterCommonRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveWorcesterCommon(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveWorcesterCommon(session.worcesterCommon); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreWorcesterCommon(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreWorcesterCommon(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginUnionStationRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginUnionStationRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveUnionStation(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveUnionStation(session.unionStation); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreUnionStation(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreUnionStation(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginMechanicsHallRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginMechanicsHallRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveMechanicsHall(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveMechanicsHall(session.mechanicsHall); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreMechanicsHall(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreMechanicsHall(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginBlackstoneCanalRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginBlackstoneCanalRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveBlackstoneCanal(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveBlackstoneCanal(session.blackstoneCanal); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreBlackstoneCanal(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreBlackstoneCanal(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginBancroftTowerRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginBancroftTowerRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveBancroftTower(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveBancroftTower(session.bancroftTower); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreBancroftTower(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreBancroftTower(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginGreenHillParkRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginGreenHillParkRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveGreenHillPark(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveGreenHillPark(session.greenHillPark); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreGreenHillPark(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreGreenHillPark(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginAntiquarianSocietyRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginAntiquarianSocietyRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveAntiquarianSociety(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveAntiquarianSociety(session.antiquarianSociety); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreAntiquarianSociety(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreAntiquarianSociety(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginHistoricalEasterEggsRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginHistoricalEasterEggsRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveHistoricalEasterEggs(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveHistoricalEasterEggs(session.easterEggs); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreHistoricalEasterEggs(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreHistoricalEasterEggs(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginHistoricalMapRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginHistoricalMapRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveHistoricalMap(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveHistoricalMap(session.historicalMap); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreHistoricalMap(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreHistoricalMap(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginBettysExteriorRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginBettysExteriorRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveBettysExterior(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveHurricaneBettysExterior(session.bettysExterior); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreBettysExterior(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreBettysExterior(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginBettysInteriorRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginBettysInteriorRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveBettysInterior(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveHurricaneBettysInterior(session.bettysInterior); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreBettysInterior(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreBettysInterior(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginSouthbridgeNpcsRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginSouthbridgeNpcsRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveSouthbridgeNpcs(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveSouthbridgeNpcs(session.southbridgeNpcs); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreSouthbridgeNpcs(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreSouthbridgeNpcs(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginHistoricalNpcsRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginHistoricalNpcsRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveHistoricalNpcs(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveHistoricalNpcs(session.historicalNpcs); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreHistoricalNpcs(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreHistoricalNpcs(text);
}
// The gear slot (pressure_suit.h): RTGEAR 1, mirrored on historicalNpcs.
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginGearRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginGearRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveGear(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveGear(session.gear); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreGear(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreGear(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginConvergenceRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginConvergenceRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveConvergence(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveConvergence(session.convergence); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreConvergence(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreConvergence(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginBrothWalkersRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginBrothWalkersRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveBrothWalkers(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveBrothWalkers(session.brothWalkers); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreBrothWalkers(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreBrothWalkers(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginNpcRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginNpcRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveNpcs(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveNpcRoster(session.npcs); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreNpcs(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreNpcs(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginNpcMemoryRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginNpcMemoryRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveNpcMemory(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveNpcMemory(session.npcMemory); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreNpcMemory(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreNpcMemory(text);
}
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_activeBossArenaCue(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 if(session.regionalActive()) {
  const int id=static_cast<int>(session.regional->id());
  const int tel=(session.regional->bossState()==static_cast<int>(ramen::BossState::Telegraph))?1:0;
  return (id<<1)|tel;
 }
 if(session.bossFightActive()) {
  const int id=static_cast<int>(ramen::BossId::GoldenChicken);
  const int tel=(session.arena.boss.state==ramen::BossState::Telegraph)?1:0;
  return (id<<1)|tel;
 }
 return -1;
}
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_tutorialHitCue(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 if(session.tutorial.active && session.arena.lastTargetHitTicks>0 && session.arena.lastTargetHitPlayer>=0 && session.arena.lastTargetHitPlayer<12) {
  int totalHits=0;
  for(int c:session.arena.targetHitCounts) totalHits+=c;
  return ((std::max(1,totalHits)&0x7FFF)<<5)|((session.arena.lastTargetHitPlayer&0xF)<<1)|(session.arena.lastTargetHitCharged?1:0);
 }
 if(session.tutorialBoss.active && session.tutorialBoss.lastHitTicks>0 && session.tutorialBoss.lastHitPlayer>=0 && session.tutorialBoss.lastHitPlayer<12) {
  int totalHits=0;
  for(int c:session.tutorialBoss.hitCounts) totalHits+=c;
  return ((std::max(1,totalHits)&0x7FFF)<<5)|((session.tutorialBoss.lastHitPlayer&0xF)<<1);
 }
 return -1;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_staggerCueActive(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 if(session.bossFightActive() && session.arena.bossStaggerTicks>0) return JNI_TRUE;
 if(session.regionalActive() && session.regional->arena().bossStaggerTicks>0) return JNI_TRUE;
 return JNI_FALSE;
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_startTargetChallenge(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 session.targetChallenge.start();
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_cycleBossModifier(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 session.bossModifier=ramen::cycleBossModifier(session.bossModifier);
 return env->NewStringUTF(ramen::bossModifierLabel(session.bossModifier));
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_startFieldManual(JNIEnv*,jobject,jint presence) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 session.startFieldManual(static_cast<unsigned>(presence)&ramen::kPresenceMask);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginTechnocopiaRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginTechnocopiaRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveTechnocopia(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveTechnocopia(session.technocopia); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreTechnocopia(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreTechnocopia(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginKaedamaRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginKaedamaRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveKaedama(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveKaedamaState(session.kaedama); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreKaedama(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>512) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreKaedama(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginWave3LoreRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginWave3LoreRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveWave3Lore(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveWave3Lore(session.wave3Lore); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreWave3Lore(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>512) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreWave3Lore(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginWooBoxesRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginWooBoxesRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveWooBoxes(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveWooBoxes(session.wooBoxes); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreWooBoxes(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>512) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreWooBoxes(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginRamenPassportRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginRamenPassportRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveRamenPassport(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveRamenPassport(session.districtShopsTastedMask); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreRamenPassport(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>512) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreRamenPassport(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginBossRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginBossRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveBossProgress(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveBossProgress(session.bossProgress); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreBossProgress(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>4096) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreBossProgress(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginDomainRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginDomainRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveDomain(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveDomainState(session.domain); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreDomain(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreDomain(text);
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_openSoy(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return session.openSoy(); }
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_progressStatus(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return session.progress.revision*8+(session.progress.shopOpen?4:0)+static_cast<int>(session.progress.result); }
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_progressText(JNIEnv* env,jobject,jint presence) {
 std::lock_guard<std::mutex> lock(arenaMutex); auto text=ramen::progressText(session.progress,meal,static_cast<unsigned>(presence)&ramen::kPresenceMask);
 // Batch E (R3): the victory handoff rides the results screen only
 // (a Victory result, never mid-fight and never on a defeat). The
 // derivation lives in Session::victoryHandoffText; progressText
 // itself is unchanged, so its host pins still hold.
 if(session.progress.result==ramen::RunResult::Victory) { const auto handoff=session.victoryHandoffText(); if(!handoff.empty()) { if(!text.empty() && text.back()!='\n') text+='\n'; text+=handoff+"\n"; } }
 return env->NewStringUTF(text.c_str());
}
// Bowl Builder (UNVERIFIED on device: the JNI methods exist, but no Java
// call site has run on the Pixel yet; the C++ modal is host-verified).
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_openBowlBuilder(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return session.openBowlBuilder(); }
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_bowlBuilderStatus(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return session.builder.open?1:0; }
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_fightMaxHealth(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return session.regionalActive()?session.regional->bossMaxHealth():arena.phaseMaxHealth; }
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_pickupDelta(JNIEnv*,jobject,jint player) { std::lock_guard<std::mutex> lock(arenaMutex); const ramen::Arena& a=session.regionalActive()?session.regional->arena():arena; return a.freshPickupDelta(player); }
// Stage B additive JNIs (the 156/139 frame contract is untouched): whether Limitless Ajitama is live on the snapshot arena, and that arena's egg cap. The main arena never sets domainActive, so the flag is false outside regional fights.
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_domainActive(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); const ramen::Arena& a=session.regionalActive()?session.regional->arena():arena; return a.domainActive; }
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_eggCap(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); const ramen::Arena& a=session.regionalActive()?session.regional->arena():arena; return a.combat?24:8; }
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_bowlBuilderText(JNIEnv* env,jobject,jint presence) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=session.xpPopupText()+ramen::bowlBuilderText(session.builder,session.levels,session.loadouts,static_cast<unsigned>(presence)&ramen::kPresenceMask,&session.mastery,session.gear.wornMask,session.gear.ownedMask,session.world.visited,&session.quests); return env->NewStringUTF(text.c_str());
}
// Perfect Pressure challenge (UNVERIFIED on device: JNI methods exist, but
// no Java call site has run on the Pixel yet; the C++ modal is host-verified).
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_pressureChallengeStatus(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return session.challenge.open?1:0; }
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_pressureChallengeText(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::pressureChallengeText(session.challenge); return env->NewStringUTF(text.c_str());
}
// Cooking at the Kuru Kuru counter (MAKE WORCESTER PLAYABLE Phase 1;
// UNVERIFIED on device: JNI methods exist, but no Java call site has run
// on the Pixel yet; the C++ modal is host-verified). The modal opens from
// the counter's Cook action, not from a Java button, so there is no
// openCooking JNI: the counter step opens it.
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_cookingStatus(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return session.cooking.open?1:0; }
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_cookingText(JNIEnv* env,jobject,jint presence) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=session.xpPopupText()+ramen::cookingText(session.cooking,static_cast<unsigned>(presence)&ramen::kPresenceMask); return env->NewStringUTF(text.c_str());
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginCookingRestore(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); session.beginCookingRestore();
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveCooking(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::saveCooking(session.cooking); }
 jbyteArray data=env->NewByteArray(static_cast<jsize>(text.size()));
 if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data()));
 return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreCooking(JNIEnv* env,jobject,jbyteArray data) {
 if(!data) return false;
 const jsize size=env->GetArrayLength(data); if(size<=0 || size>1024) return false;
 std::string text(static_cast<std::size_t>(size),'\0'); env->GetByteArrayRegion(data,0,size,reinterpret_cast<jbyte*>(text.data()));
 if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreCooking(text);
}
// Phase 3 (MAKE WORCESTER PLAYABLE): separate RTCUST 1 record for Mabel's
// order. No openCustomer JNI: the talk modal opens from the counter's Talk
// action, and its text rides the counter text (restaurantText branch).
// IMPLEMENTED_UNVERIFIED: not compiled or run on the Pixel yet.
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginCustomerRestore(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); session.beginCustomerRestore();
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveCustomer(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::saveCustomer(session.customer); }
 jbyteArray data=env->NewByteArray(static_cast<jsize>(text.size()));
 if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data()));
 return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreCustomer(JNIEnv* env,jobject,jbyteArray data) {
 if(!data) return false;
 const jsize size=env->GetArrayLength(data); if(size<=0 || size>1024) return false;
 std::string text(static_cast<std::size_t>(size),'\0'); env->GetByteArrayRegion(data,0,size,reinterpret_cast<jbyte*>(text.data()));
 if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreCustomer(text);
}

extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_setGraphicsBudget(JNIEnv*,jobject,jint height) { std::lock_guard<std::mutex> lock(arenaMutex); graphicsHeightCap=std::clamp(int(height),360,1080); }

extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_setGraphicsProbeScene(JNIEnv*,jobject,jint scene) { std::lock_guard<std::mutex> lock(arenaMutex); graphicsProbeScene=scene>=0&&scene<=15?int(scene):0; fixtureCycle=0;fixturePrevious=fixtureAccumulator=0;if(graphicsProbeScene>=2) ramen::graphicsFixture(session,graphicsProbeScene); }
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_setGpuLoad(JNIEnv*,jobject,jint load) { std::lock_guard<std::mutex> lock(arenaMutex); gpuLoad=load>=1&&load<=8?int(load):1; }

extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_counterPanel(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return session.counterPanel(); }
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_backToCounter(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return session.backToCounter(); }

extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_focusCounterAction(JNIEnv*,jobject,jint player,jint shortcut) { std::lock_guard<std::mutex> lock(arenaMutex); return player>=0 && player<12 && session.focusCounterAction(static_cast<unsigned>(player),shortcut); }
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_counterMenuHint(JNIEnv* env,jobject,jint player) { std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); if(player>=0 && player<12) text=session.counterMenuHint(static_cast<unsigned>(player)); } return env->NewStringUTF(text.c_str()); }

extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_setGraphicsMode(JNIEnv*,jobject,jint mode) { graphicsMode=std::clamp(int(mode),0,2); }

// Pre-rendered video cutscenes (opening fight only): additive JNIs, the
// 156/139 frame contract is untouched. videoRequest() is polled on the
// GL thread after frame(); videoEnded() arrives via queueEvent with id
// validation in Session::reportVideoEnded (stale/duplicate = no-op);
// setVideoArmed() arms the phase from asset presence. No snapshot slot,
// no new event bit, no callback.
// Hunger growl cues: bits 0-11 = after-fight growls, bits 12-23 = reminder growls; read-and-clear under the session mutex.
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_takeHungerGrowls(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); const unsigned packed=(session.hungerGrowlAfterFight&4095u)|((session.hungerGrowlNow&4095u)<<12); session.hungerGrowlAfterFight=0; session.hungerGrowlNow=0; return static_cast<jint>(packed); }
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_videoRequest(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return static_cast<jint>(session.videoPending); }
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_videoEnded(JNIEnv*,jobject,jint videoId,jint reason) { std::lock_guard<std::mutex> lock(arenaMutex); session.reportVideoEnded(static_cast<int>(videoId),static_cast<int>(reason)); }
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_setVideoArmed(JNIEnv*,jobject,jboolean armed) { std::lock_guard<std::mutex> lock(arenaMutex); session.videoArmed=armed; }

// Option 1B Tensor G5 NPC Social Brain (additive JNIs; the 156/139 frame contract
// and all save schemas stay untouched). pollNpcTpuRequest runs on the GL thread at
// HUD cadence (every 10 exploring non-combat frames); submitNpcTpuOutput arrives from
// the dedicated background TPU worker thread under arenaMutex.
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_setNpcTpuAvailable(JNIEnv*,jobject,jboolean available) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 session.npcTpu.setAvailable(available!=0);
}
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_pollNpcTpuRequest(JNIEnv* env,jobject,jint presence,jlong nowMs,jfloatArray inputOut) {
 if(!inputOut || env->GetArrayLength(inputOut)<ramen::kNpcBrainInputFloats) return -1;
 std::array<float,ramen::kNpcBrainInputFloats> encoded{};
 int slot=-1;
 {
  std::lock_guard<std::mutex> lock(arenaMutex);
  slot=session.pollNpcTpuPrewarm(static_cast<unsigned>(presence),static_cast<std::uint64_t>(nowMs<0?0:nowMs),encoded);
 }
 if(slot>=0) {
  env->SetFloatArrayRegion(inputOut,0,ramen::kNpcBrainInputFloats,encoded.data());
  if(env->ExceptionCheck()) { env->ExceptionClear(); return -1; }
 }
 return static_cast<jint>(slot);
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_submitNpcTpuOutput(JNIEnv* env,jobject,jint speakerSlot,jlong nowMs,jfloatArray logitsIn,jfloat latencyMs) {
 if(!logitsIn || env->GetArrayLength(logitsIn)<ramen::kNpcBrainOutputFloats) return JNI_FALSE;
 std::array<float,ramen::kNpcBrainOutputFloats> raw{};
 env->GetFloatArrayRegion(logitsIn,0,ramen::kNpcBrainOutputFloats,raw.data());
 if(env->ExceptionCheck()) { env->ExceptionClear(); return JNI_FALSE; }
 std::lock_guard<std::mutex> lock(arenaMutex);
 return session.submitNpcTpuOutput(static_cast<int>(speakerSlot),static_cast<std::uint64_t>(nowMs<0?0:nowMs),raw,static_cast<float>(latencyMs))?JNI_TRUE:JNI_FALSE;
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_npcTpuVoiceProsody(JNIEnv* env,jobject,jlong nowMs,jfloatArray out2) {
 if(!out2 || env->GetArrayLength(out2)<2) return;
 std::array<float,2> prosody{1.0f,1.0f};
 {
  std::lock_guard<std::mutex> lock(arenaMutex);
  prosody=session.npcTpu.activeVoiceProsody(static_cast<std::uint64_t>(nowMs<0?0:nowMs));
 }
 env->SetFloatArrayRegion(out2,0,2,prosody.data());
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_npcTpuStatusText(JNIEnv* env,jobject) {
 std::string text;
 {
  std::lock_guard<std::mutex> lock(arenaMutex);
  text=session.npcTpu.statusText();
 }
 return env->NewStringUTF(text.c_str());
}
// PLAY-SOLO-1 (Phase 3): additive solo companion & Second Wind JNIs (156/139 frame contract untouched).
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_setSoloOptions(JNIEnv*,jobject,jboolean crew,jboolean secondWind) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 session.setSoloOptions(crew!=0,secondWind!=0);
}
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_companionMask(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 return static_cast<jint>(session.companions.mask);
}
