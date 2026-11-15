// NPC / pedestrian mesh cache (Stream 1, 25-NPC optimization).
// gameplay/npc_mesh_cache.h caches the static character geometry
// per distinct look and poses it per frame, instead of rebuilding
// every mesh from primitives every frame.
//
// Coverage: deterministic keys, hit/miss accounting, invalidation
// on appearance change, bounded size with deterministic FIFO
// eviction, context-loss invalidation, appearance preservation
// (cached posed model equals a freshly built model part for part),
// no cross-character contamination, and the host-measured
// before/after frame numbers (mesh constructions and uploaded
// geometry bytes per frame).
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "gameplay/npc_mesh_cache.h"
#include "gameplay/material_kit.h" // coexistence pin: this TU includes both headers, so a redefinition of modelVertexCount fails the host gate (NDK-found, Batch 2)
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"npc_mesh_cache assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
bool meshesValid(const Model& m) {
 for(const auto& part:m.parts) if(!validMesh(part.mesh)) return false;
 return true;
}
// Exact part-for-part equality: same parts, same vertex counts,
// same colours and materials, every vertex float bit-identical.
bool modelExact(const Model& a,const Model& b) {
 if(a.parts.size()!=b.parts.size()) return false;
 for(std::size_t i=0;i<a.parts.size();i++) {
  const auto& x=a.parts[i]; const auto& y=b.parts[i];
  if(x.mesh.vertices.size()!=y.mesh.vertices.size()) return false;
  if(x.r!=y.r || x.g!=y.g || x.b!=y.b) return false;
  if(x.roughness!=y.roughness || x.metalness!=y.metalness || x.textureSlot!=y.textureSlot) return false;
  for(std::size_t k=0;k<x.mesh.vertices.size();k++) {
   const auto& vx=x.mesh.vertices[k]; const auto& vy=y.mesh.vertices[k];
   if(vx.x!=vy.x || vx.y!=vy.y || vx.z!=vy.z) return false;
   if(vx.nx!=vy.nx || vx.ny!=vy.ny || vx.nz!=vy.nz) return false;
   if(vx.shade!=vy.shade || vx.u!=vy.u || vx.v!=vy.v) return false;
  }
 }
 return true;
}
// Appearance equality: same parts, colours and materials exactly,
// vertex positions/normals within eps. y may differ by one float
// ulp between a fresh build and a cached pose (the fresh builder
// adds the idle bob before the height scale, the pose adds
// bob * height after it), so y is compared with eps, never ==.
bool modelNear(const Model& a,const Model& b,float eps=0.00001f) {
 if(a.parts.size()!=b.parts.size()) return false;
 for(std::size_t i=0;i<a.parts.size();i++) {
  const auto& x=a.parts[i]; const auto& y=b.parts[i];
  if(x.mesh.vertices.size()!=y.mesh.vertices.size()) return false;
  if(x.r!=y.r || x.g!=y.g || x.b!=y.b) return false;
  if(x.roughness!=y.roughness || x.metalness!=y.metalness || x.textureSlot!=y.textureSlot) return false;
  for(std::size_t k=0;k<x.mesh.vertices.size();k++) {
   const auto& vx=x.mesh.vertices[k]; const auto& vy=y.mesh.vertices[k];
   if(!near(vx.x,vy.x,eps) || !near(vx.y,vy.y,eps) || !near(vx.z,vy.z,eps)) return false;
   if(!near(vx.nx,vy.nx,eps) || !near(vx.ny,vy.ny,eps) || !near(vx.nz,vy.nz,eps)) return false;
   if(!near(vx.shade,vy.shade,eps) || !near(vx.u,vy.u,eps) || !near(vx.v,vy.v,eps)) return false;
  }
 }
 return true;
}
float centreY(const Mesh& mesh) { const auto b=meshBounds(mesh); return (b.minY+b.maxY)/2; }
NpcLook npcLookAt(int i) { return npcLook(static_cast<NpcId>(i)); }
} // namespace
int main() {
 // --- Deterministic keys: same look, same key and hash ---
 {
  const NpcLook mara=npcLook(NpcId::KindEmployee);
  require(npcMeshKey(mara)==npcMeshKey(mara),"same NPC look gives the same key");
  require(npcMeshKeyHash(npcMeshKey(mara))==npcMeshKeyHash(npcMeshKey(mara)),"same NPC look gives the same key hash");
  require(!(npcMeshKey(mara,0)==npcMeshKey(mara,1)),"LOD level is part of the key");
  require(npcMeshKeyHash(npcMeshKey(mara,0))!=npcMeshKeyHash(npcMeshKey(mara,1)),"LOD level changes the key hash");
  auto changed=[&](NpcLook l){ return npcMeshKey(l); };
  { NpcLook l=mara; l.r+=0.1f; require(!(changed(l)==npcMeshKey(mara)),"body colour change changes the key"); }
  { NpcLook l=mara; l.sr+=0.1f; require(!(changed(l)==npcMeshKey(mara)),"secondary colour change changes the key"); }
  { NpcLook l=mara; l.hr+=0.1f; require(!(changed(l)==npcMeshKey(mara)),"hair colour change changes the key"); }
  { NpcLook l=mara; l.height+=0.05f; require(!(changed(l)==npcMeshKey(mara)),"height change changes the key"); }
  { NpcLook l=mara; l.facing=1.0f; require(!(changed(l)==npcMeshKey(mara)),"facing change changes the key"); }
  { NpcLook l=mara; l.headwear=NpcHeadwear::Cap; require(!(changed(l)==npcMeshKey(mara)),"headwear change changes the key"); }
  { NpcLook l=mara; l.front=NpcFront::None; require(!(changed(l)==npcMeshKey(mara)),"front item change changes the key"); }
  { NpcLook l=mara; l.back=NpcBack::None; require(!(changed(l)==npcMeshKey(mara)),"back item change changes the key"); }
  { NpcLook l=npcLook(NpcId::Geno); l.headbandR=0.f; l.headbandG=0.f; l.headbandB=0.f; require(!(changed(l)==npcMeshKey(npcLook(NpcId::Geno))),"headband change changes the key"); }
  const PedestrianLook ped=kPedestrianLooks[0];
  require(pedestrianMeshKey(ped)==pedestrianMeshKey(ped),"same pedestrian look gives the same key");
  { PedestrianLook l=ped; l.r+=0.1f; require(!(pedestrianMeshKey(l)==pedestrianMeshKey(ped)),"pedestrian colour change changes the key"); }
  { PedestrianLook l=ped; l.height+=0.02f; require(!(pedestrianMeshKey(l)==pedestrianMeshKey(ped)),"pedestrian height change changes the key"); }
  { PedestrianLook l=ped; l.width+=0.02f; require(!(pedestrianMeshKey(l)==pedestrianMeshKey(ped)),"pedestrian width change changes the key"); }
  { PedestrianLook l=ped; l.accessory=0; require(!(pedestrianMeshKey(l)==pedestrianMeshKey(ped)),"pedestrian accessory change changes the key"); }
  require(!(npcMeshKey(mara)==pedestrianMeshKey(ped)),"NPC and pedestrian keys never compare equal");
  require(npcMeshKey(npcLook(NpcId::KindEmployee))!=npcMeshKey(npcLook(NpcId::UnfriendlyChef)),"two roster NPCs have different keys");
  require(npcMeshKey(npcLook(NpcId::KindEmployee))!=npcMeshKey(couplePartnerLook()),"Mara and Ben have different keys");
 }
 // --- Hit / miss: first get builds, second get hits, local model is exact ---
 {
  npcMeshCacheInvalidate();
  const NpcLook geno=npcLook(NpcId::Geno);
  const unsigned long long missesBefore=npcMeshCacheStats().misses;
  const unsigned long long hitsBefore=npcMeshCacheStats().hits;
  const unsigned long long buildsBefore=npcMeshCacheStats().builds;
  const Model& first=npcMeshCacheGetNpc(geno);
  require(npcMeshCacheStats().misses==missesBefore+1,"first get of a look is a miss");
  require(npcMeshCacheStats().builds==buildsBefore+1,"first get builds the local model");
  require(npcMeshCacheSize()==1,"one entry after the first get");
  const Model& second=npcMeshCacheGetNpc(geno);
  require(npcMeshCacheStats().hits==hitsBefore+1,"second get of the same look is a hit");
  require(npcMeshCacheStats().builds==buildsBefore+1,"second get builds nothing");
  require(&first==&second,"hit returns the same cached model object");
  NpcLook facingZero=geno; facingZero.facing=0.f;
  const Model freshLocal=buildNpcModel(0.f,0.f,facingZero,0);
  require(modelExact(first,freshLocal),"cached local model equals a fresh origin build part for part, bit for bit");
  require(meshesValid(first),"cached local model meshes are valid");
  // Posing does not mutate the cached local model.
  const Model posedOnce=cachedNpcModel(2.5f,-1.5f,geno,37);
  const Model posedTwice=cachedNpcModel(2.5f,-1.5f,geno,37);
  require(modelExact(posedOnce,posedTwice),"same pose twice gives the same model");
  require(modelExact(first,freshLocal),"posing leaves the cached local model untouched");
 }
 // --- Invalidation on appearance change: a changed look misses and rebuilds ---
 {
  npcMeshCacheInvalidate();
  NpcLook mara=npcLook(NpcId::KindEmployee);
  const Model warm=cachedNpcModel(0.f,0.f,mara,0);
  require(npcMeshCacheSize()==1,"one entry after warming Mara");
  mara.r=0.10f; mara.g=0.20f; mara.b=0.30f;
  const unsigned long long buildsBefore=npcMeshCacheStats().builds;
  const Model changed=cachedNpcModel(0.f,0.f,mara,0);
  require(npcMeshCacheStats().builds==buildsBefore+1,"changed look misses and rebuilds");
  require(npcMeshCacheSize()==2,"changed look is a second entry, not an overwrite");
  require(changed.parts[0].r==0.10f && changed.parts[0].g==0.20f && changed.parts[0].b==0.30f,"changed look poses with its new torso colour");
  require(warm.parts[0].r==npcLook(NpcId::KindEmployee).r,"old look keeps its old torso colour");
  require(!modelNear(warm,changed),"old and changed poses differ");
 }
 // --- Bounded size, deterministic FIFO eviction ---
 {
  require(kNpcMeshCacheCapacity==64,"cache capacity is 64 entries");
  require(64<=static_cast<int>(kNpcMeshCacheCapacity),"capacity holds 2-3 areas' working sets (per-frame set is ~12 looks)");
  npcMeshCacheInvalidate();
  const unsigned long long evictBefore=npcMeshCacheStats().evictions;
  NpcLook base{};
  base.height=1.0f;
  for(int i=0;i<72;i++) {
   NpcLook l=base; l.r=0.01f*static_cast<float>(i); l.g=0.5f; l.b=0.25f;
   (void)npcMeshCacheGetNpc(l);
  }
  require(npcMeshCacheSize()==kNpcMeshCacheCapacity,"cache never grows past capacity");
  require(npcMeshCacheStats().evictions==evictBefore+8,"72 inserts into a 64-entry cache evict exactly 8");
  for(int i=0;i<8;i++) {
   NpcLook l=base; l.r=0.01f*static_cast<float>(i); l.g=0.5f; l.b=0.25f;
   require(npcMeshCacheFind(npcMeshKey(l))==nullptr,"the 8 oldest inserts are evicted");
  }
  for(int i=8;i<72;i++) {
   NpcLook l=base; l.r=0.01f*static_cast<float>(i); l.g=0.5f; l.b=0.25f;
   require(npcMeshCacheFind(npcMeshKey(l))!=nullptr,"the 64 newest inserts are still cached");
  }
  // Deterministic: the same insert order evicts the same entries.
  npcMeshCacheInvalidate();
  const unsigned long long evictBefore2=npcMeshCacheStats().evictions;
  for(int i=0;i<72;i++) {
   NpcLook l=base; l.r=0.01f*static_cast<float>(i); l.g=0.5f; l.b=0.25f;
   (void)npcMeshCacheGetNpc(l);
  }
  require(npcMeshCacheStats().evictions==evictBefore2+8,"replaying the same inserts evicts the same count");
  for(int i=0;i<8;i++) {
   NpcLook l=base; l.r=0.01f*static_cast<float>(i); l.g=0.5f; l.b=0.25f;
   require(npcMeshCacheFind(npcMeshKey(l))==nullptr,"replay evicts the same 8 oldest entries");
  }
  // Bounded memory: live cached vertices stay inside the capacity
  // bound. Anime figures measure 3192-3876 verts each (merge
  // assessment probe, 2026-11-14); the bound uses 4096 verts per
  // entry, generous above the measured max, and must be re-pinned
  // with a reason if figure budgets ever move it.
  const std::size_t maxBytes=kNpcMeshCacheCapacity*4096*sizeof(MeshVertex);
  require(npcMeshCacheVertexBytes()<=maxBytes,"cached vertex bytes stay inside the capacity bound");
  std::cout<<"npc_mesh_cache: 72 distinct looks cached in "<<npcMeshCacheVertexBytes()<<" bytes (bound "<<maxBytes<<")\n";
 }
 // --- Context-loss invalidation ---
 {
  npcMeshCacheInvalidate();
  (void)npcMeshCacheGetNpc(npcLook(NpcId::KindEmployee));
  (void)npcMeshCacheGetPedestrian(kPedestrianLooks[3]);
  require(npcMeshCacheSize()==2,"two entries before context loss");
  const unsigned long long missesBefore=npcMeshCacheStats().misses;
  npcMeshCacheInvalidate();
  require(npcMeshCacheSize()==0,"context-loss invalidate empties the cache");
  require(npcMeshCacheFind(npcMeshKey(npcLook(NpcId::KindEmployee)))==nullptr,"Mara is gone after invalidate");
  (void)npcMeshCacheGetNpc(npcLook(NpcId::KindEmployee));
  require(npcMeshCacheStats().misses==missesBefore+2,"first get after invalidate is a miss (one probe miss, one get miss)");
 }
 // --- Appearance preservation: every NPC look, cached pose vs fresh build ---
 {
  npcMeshCacheInvalidate();
  const float x=2.5f, z=-1.5f; const int ticks=37;
  auto checkNpc=[&](const NpcLook& look,const char* what) {
   const Model fresh=buildNpcModel(x,z,look,ticks);
   const Model posed=cachedNpcModel(x,z,look,ticks);
   require(modelNear(fresh,posed),what);
   require(meshesValid(posed),"cached NPC pose has valid meshes");
  };
  for(int i=0;i<kNpcCount;i++) checkNpc(npcLookAt(i),"roster NPC cached pose matches its fresh build");
  checkNpc(couplePartnerLook(),"Ben cached pose matches his fresh build");
  for(int i=0;i<kSouthbridgeNpcCount;i++)
   checkNpc(southbridgeNpcLook(static_cast<SouthbridgeNpcId>(i)),"Southbridge NPC cached pose matches its fresh build");
  checkNpc(marketRegularLook(),"Market regular cached pose matches her fresh build");
  checkNpc(marketCookLook(),"Market cook cached pose matches his fresh build");
  // The idle bob still moves: same look, different ticks, different torso height.
  {
   const NpcLook mara=npcLook(NpcId::KindEmployee);
   const Model still=cachedNpcModel(0.f,0.f,mara,0);
   const Model breathed=cachedNpcModel(0.f,0.f,mara,13);
   require(std::fabs(centreY(breathed.parts[0].mesh)-centreY(still.parts[0].mesh))>0.005f,"cached NPC torso still bobs between ticks");
  }
  // Facing still applies: Ana faces Ben (pi/2), her fresh and cached
  // poses agree, and they differ from a facing-0 pose of her look.
  {
   const NpcLook ana=npcLook(NpcId::EstablishedCouple);
   const Model posed=cachedNpcModel(0.f,0.f,ana,0);
   NpcLook flat=ana; flat.facing=0.f;
   const Model flatPosed=cachedNpcModel(0.f,0.f,flat,0);
   require(!modelNear(posed,flatPosed),"facing changes the posed figure");
  }
 }
 // --- Appearance preservation: pedestrians, single and crowd ---
 {
  npcMeshCacheInvalidate();
  const int ticks=100;
  for(int i=0;i<kPedestrianLookCount;i++) {
   const PedestrianLook& look=kPedestrianLooks[static_cast<std::size_t>(i)];
   AmbientPedestrian p; p.x=1.5f; p.z=2.4f; p.pauseTicks=0;
   const Model fresh=buildPedestrianModel(p,look,ticks);
   const Model posed=cachedPedestrianModel(p,look,ticks);
   require(modelNear(fresh,posed),"pedestrian cached pose matches its fresh build");
   require(meshesValid(posed),"cached pedestrian pose has valid meshes");
  }
  // Paused pedestrians do not bob; moving ones do.
  {
   const PedestrianLook& look=kPedestrianLooks[0];
   AmbientPedestrian moving; moving.x=0.f; moving.z=2.4f; moving.pauseTicks=0;
   AmbientPedestrian paused; paused.x=0.f; paused.z=2.4f; paused.pauseTicks=99;
   const Model freshPaused=buildPedestrianModel(paused,look,ticks);
   const Model posedPaused=cachedPedestrianModel(paused,look,ticks);
   require(modelNear(freshPaused,posedPaused),"paused pedestrian cached pose matches its fresh build");
   const Model posedMoving=cachedPedestrianModel(moving,look,ticks);
   const Model posedStill=cachedPedestrianModel(moving,look,0);
   require(std::fabs(centreY(posedMoving.parts[0].mesh)-centreY(posedStill.parts[0].mesh))>0.005f,"cached pedestrian body still bobs while moving");
   require(!modelNear(posedPaused,posedMoving),"paused and moving poses of one pedestrian differ");
  }
  // Whole crowd, fresh vs cached, part for part.
  {
   const PedestrianCrowd crowd=makePedestrianCrowd(AreaId::Market,3);
   require(crowd.count==kMaxPedestriansPerArea,"Market crowd has 4 pedestrians");
   const Model fresh=buildPedestrianCrowdModel(crowd,ticks);
   const Model posed=cachedPedestrianCrowdModel(crowd,ticks);
   require(modelNear(fresh,posed),"pedestrian crowd cached pose matches its fresh build");
   require(meshesValid(posed),"cached crowd pose has valid meshes");
   const PedestrianCrowd indoors=makePedestrianCrowd(AreaId::TechnocopiaLobby,3);
   require(indoors.count==0,"Technocopia crowd is empty");
   require(cachedPedestrianCrowdModel(indoors,ticks).parts.empty(),"cached empty crowd draws nothing");
  }
 }
 // --- No cross-character contamination ---
 {
  npcMeshCacheInvalidate();
  const NpcLook mara=npcLook(NpcId::KindEmployee);
  const NpcLook okafor=npcLook(NpcId::UnfriendlyChef);
  const Model maraFirst=cachedNpcModel(1.f,1.f,mara,5);
  (void)cachedNpcModel(-2.f,0.f,okafor,5);
  const Model maraSecond=cachedNpcModel(1.f,1.f,mara,5);
  require(modelExact(maraFirst,maraSecond),"posing another character in between does not change Mara");
  require(maraFirst.parts[0].r!=okafor.r || maraFirst.parts[0].g!=okafor.g,"Mara and Okafor keep different torso colours");
 }
 // --- Before / after frame measurement (host-measured) ---
 // One frame: 16 NPC figures (9 roster + Ben + 4 Southbridge +
 // Market regular + Market cook) plus a 4-pedestrian Market crowd.
 {
  const int ticks=100;
  const PedestrianCrowd crowd=makePedestrianCrowd(AreaId::Market,3);
  auto buildFrameFresh=[&]() {
   std::size_t verts=0;
   for(int i=0;i<kNpcCount;i++) verts+=npcMeshModelVertexCount(buildNpcModel(0.f,0.f,npcLookAt(i),ticks));
   verts+=npcMeshModelVertexCount(buildNpcModel(0.f,0.f,couplePartnerLook(),ticks));
   for(int i=0;i<kSouthbridgeNpcCount;i++)
    verts+=npcMeshModelVertexCount(buildNpcModel(0.f,0.f,southbridgeNpcLook(static_cast<SouthbridgeNpcId>(i)),ticks));
   verts+=npcMeshModelVertexCount(buildNpcModel(0.f,0.f,marketRegularLook(),ticks));
   verts+=npcMeshModelVertexCount(buildNpcModel(0.f,0.f,marketCookLook(),ticks));
   verts+=npcMeshModelVertexCount(buildPedestrianCrowdModel(crowd,ticks));
   return verts;
  };
  auto buildFrameCached=[&]() {
   for(int i=0;i<kNpcCount;i++) (void)cachedNpcModel(0.f,0.f,npcLookAt(i),ticks);
   (void)cachedNpcModel(0.f,0.f,couplePartnerLook(),ticks);
   for(int i=0;i<kSouthbridgeNpcCount;i++)
    (void)cachedNpcModel(0.f,0.f,southbridgeNpcLook(static_cast<SouthbridgeNpcId>(i)),ticks);
   (void)cachedNpcModel(0.f,0.f,marketRegularLook(),ticks);
   (void)cachedNpcModel(0.f,0.f,marketCookLook(),ticks);
   (void)cachedPedestrianCrowdModel(crowd,ticks);
  };
  // BEFORE: the old path, every figure rebuilt from primitives.
  meshBuildCountersReset();
  const std::size_t vertsBefore=buildFrameFresh();
  const unsigned long long primBefore=meshBuildCounters.primitives;
  const unsigned long long builtVertsBefore=meshBuildCounters.vertices;
  const std::size_t uploadBefore=vertsBefore*kNpcMeshUploadBytesPerVertex;
  require(primBefore>0,"old path builds primitives every frame");
  require(builtVertsBefore==vertsBefore,"old path generates every posed vertex from primitives");
  // AFTER, cold cache: first frame builds each distinct look once.
  npcMeshCacheInvalidate();
  npcMeshCacheBeginFrame();
  buildFrameCached();
  const unsigned long long coldBuilds=npcMeshCacheStats().frameMeshBuilds;
  const unsigned long long coldPrim=npcMeshCacheStats().framePrimitives;
  const unsigned long long coldBuiltVerts=npcMeshCacheStats().frameVerticesBuilt;
  const unsigned long long coldPosed=npcMeshCacheStats().frameVerticesPosed;
  const unsigned long long coldUpload=npcMeshCacheStats().frameUploadBytes;
  require(coldBuilds==20,"cold frame builds exactly the 20 distinct looks (16 NPC + 4 pedestrian)");
  require(coldPrim==2*primBefore,"cold frame builds each look twice (flat + probe bob), so twice the primitives of one old frame");
  require(coldBuiltVerts==2*builtVertsBefore,"cold frame generates twice the vertices of the old frame");
  require(coldPosed==vertsBefore,"cold frame poses the same vertex count as the old frame");
  require(coldUpload==uploadBefore,"cold frame uploads the same geometry bytes as the old frame");
  // AFTER, warm cache: steady state, zero construction.
  const unsigned long long hitsBefore=npcMeshCacheStats().hits;
  const unsigned long long missesBefore=npcMeshCacheStats().misses;
  npcMeshCacheBeginFrame();
  buildFrameCached();
  const unsigned long long warmBuilds=npcMeshCacheStats().frameMeshBuilds;
  const unsigned long long warmPrim=npcMeshCacheStats().framePrimitives;
  const unsigned long long warmBuiltVerts=npcMeshCacheStats().frameVerticesBuilt;
  const unsigned long long warmPosed=npcMeshCacheStats().frameVerticesPosed;
  const unsigned long long warmUpload=npcMeshCacheStats().frameUploadBytes;
  require(warmBuilds==0,"warm frame builds no models");
  require(warmPrim==0,"warm frame builds no primitives");
  require(warmBuiltVerts==0,"warm frame generates no vertices from primitives");
  require(warmPosed==vertsBefore,"warm frame poses the same vertex count as the old frame");
  require(warmUpload==uploadBefore,"warm frame uploads the same geometry bytes as the old frame (drawModel path re-uploads; the saving is construction, not upload)");
  require(npcMeshCacheStats().hits==hitsBefore+20,"warm frame hits the cache for all 20 figures");
  require(npcMeshCacheStats().misses==missesBefore,"warm frame misses nothing");
  std::cout<<"npc_mesh_cache frame (16 NPC + 4 pedestrians, ticks=100):\n";
  std::cout<<"  BEFORE old path: "<<primBefore<<" primitives, "<<builtVertsBefore<<" vertices built, "<<vertsBefore<<" posed vertices, "<<uploadBefore<<" upload bytes\n";
  std::cout<<"  AFTER cold cache: "<<coldBuilds<<" builds, "<<coldPrim<<" primitives, "<<coldBuiltVerts<<" vertices built, "<<coldPosed<<" posed vertices, "<<coldUpload<<" upload bytes\n";
  std::cout<<"  AFTER warm cache: "<<warmBuilds<<" builds, "<<warmPrim<<" primitives, "<<warmBuiltVerts<<" vertices built, "<<warmPosed<<" posed vertices, "<<warmUpload<<" upload bytes\n";
  std::cout<<"  cache entries: "<<npcMeshCacheSize()<<", cached vertex bytes: "<<npcMeshCacheVertexBytes()<<"\n";
 }
 std::cout<<"npc_mesh_cache_tests: "<<checks<<" checks passed\n";
 return 0;
}
