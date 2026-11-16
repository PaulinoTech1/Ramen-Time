// GPU-resident NPC meshes (engine efficiency plan, Task 2).
// gameplay/npc_resident.h turns one NPC mesh cache entry into a mesh
// that is uploaded once and drawn with a position and bob uniform,
// instead of being posed on the CPU and uploaded every frame.
//
// Coverage: the resident mesh run through a C++ mirror of the
// vertex shader's tag transform lands where the CPU pose puts it
// (every roster, Southbridge, walk-up, Market and pedestrian look,
// at several positions and ticks); colours and materials carry over;
// shades outside the taggable range fail closed; cache slots map to
// stream kinds that collide with nothing else.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "gameplay/npc_resident.h"
#include "gameplay/walkup_speakers.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"npc_resident assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps) { return std::fabs(a-b)<=eps; }
// The resident mesh, drawn by the shader mirror at (x, z) with bob,
// against the CPU-posed model for the same entry.
void requireMatches(const NpcMeshCacheEntry& entry,const Model& posed,float x,float z,float bob,const char* what) {
 const NpcResidentMesh resident=npcResidentMesh(entry);
 require(resident.tagSafe,what);
 require(resident.model.parts.size()==posed.parts.size(),what);
 for(std::size_t i=0;i<posed.parts.size();i++) {
  const auto& a=resident.model.parts[i]; const auto& b=posed.parts[i];
  require(a.mesh.vertices.size()==b.mesh.vertices.size(),what);
  require(a.r==b.r && a.g==b.g && a.b==b.b,what);
  require(a.roughness==b.roughness && a.metalness==b.metalness && a.textureSlot==b.textureSlot,what);
  for(std::size_t k=0;k<b.mesh.vertices.size();k++) {
   const MeshVertex drawn=npcResidentShaderVertex(a.mesh.vertices[k],x,z,bob);
   const MeshVertex& want=b.mesh.vertices[k];
   require(near(drawn.x,want.x,1e-5f) && near(drawn.y,want.y,1e-5f) && near(drawn.z,want.z,1e-5f),what);
   require(near(drawn.nx,want.nx,1e-6f) && drawn.ny==want.ny && near(drawn.nz,want.nz,1e-6f),what);
   require(near(drawn.shade,want.shade,2e-7f),what); // the tag encoding stores -1-shade, so a bobbing vertex decodes to within one float step
   require(drawn.u==want.u && drawn.v==want.v,what);
  }
 }
}
void checkNpc(const NpcLook& look,const char* what) {
 const float spots[3][2]={{0.f,0.f},{-6.25f,3.5f},{7.75f,-4.125f}};
 const int ticks[4]={0,13,777,86399};
 for(const auto& spot:spots) for(const int t:ticks) {
  const auto& entry=npcMeshCacheEntryNpc(look);
  requireMatches(entry,poseNpcModel(entry,look,spot[0],spot[1],t),spot[0],spot[1],npcIdleBob(t)*look.height,what);
 }
}
void testRosterLooks() {
 npcMeshCacheInvalidate();
 for(int i=0;i<kNpcCount;i++) checkNpc(npcLook(static_cast<NpcId>(i)),"roster NPC resident mesh matches its CPU pose");
 checkNpc(couplePartnerLook(),"couple partner resident mesh matches its CPU pose");
 for(int i=0;i<kSouthbridgeNpcCount;i++) checkNpc(southbridgeNpcLook(static_cast<SouthbridgeNpcId>(i)),"Southbridge NPC resident mesh matches its CPU pose");
 for(int i=0;i<kWalkupSpeakerCount;i++) checkNpc(walkupLook(i),"walk-up speaker resident mesh matches its CPU pose");
 checkNpc(marketRegularLook(),"Market regular resident mesh matches its CPU pose");
 checkNpc(marketCookLook(),"Market cook resident mesh matches its CPU pose");
}
void testFacingIsBakedIn() {
 npcMeshCacheInvalidate();
 NpcLook turned=npcLook(NpcId::KindEmployee); turned.facing=1.2f;
 checkNpc(turned,"a turned NPC resident mesh matches its CPU pose");
 NpcLook other=turned; other.facing=-2.4f;
 checkNpc(other,"a differently turned NPC resident mesh matches its CPU pose");
 require(npcMeshCacheSlot(npcMeshCacheEntryNpc(turned))!=npcMeshCacheSlot(npcMeshCacheEntryNpc(other)),"two facings take two slots, so a baked rotation is never reused for another facing");
}
void testPedestrians() {
 npcMeshCacheInvalidate();
 for(int area=0;area<static_cast<int>(AreaId::Count);area++) {
  const PedestrianCrowd crowd=makePedestrianCrowd(static_cast<AreaId>(area),0);
  for(int i=0;i<crowd.count;i++) for(const int t:{0,7,400}) {
   AmbientPedestrian p=crowd.pedestrians[static_cast<std::size_t>(i)];
   for(const int pause:{0,30}) {
    p.pauseTicks=pause;
    const auto& entry=npcMeshCacheEntryPedestrian(crowd.looks[static_cast<std::size_t>(i)]);
    requireMatches(entry,posePedestrianModel(entry,p,t),p.x,p.z,pedestrianBob(p,t),"pedestrian resident mesh matches its CPU pose");
   }
  }
 }
}
void testBobOnlyMovesWeightedVertices() {
 npcMeshCacheInvalidate();
 const NpcLook look=npcLook(NpcId::KindEmployee);
 const auto& entry=npcMeshCacheEntryNpc(look);
 const NpcResidentMesh resident=npcResidentMesh(entry);
 std::size_t bobbing=0,still=0;
 for(std::size_t i=0;i<resident.model.parts.size();i++) for(std::size_t k=0;k<resident.model.parts[i].mesh.vertices.size();k++) {
  const auto& v=resident.model.parts[i].mesh.vertices[k];
  const float lifted=npcResidentShaderVertex(v,0.f,0.f,.5f).y-npcResidentShaderVertex(v,0.f,0.f,0.f).y;
  const bool weighted=entry.bobWeights[i][k]!=0;
  require(weighted ? near(lifted,.5f,1e-6f) : lifted==0.f,"bob lifts exactly the weighted vertices");
  (weighted?bobbing:still)++;
 }
 require(bobbing>0 && still>0,"the look has both bobbing and planted vertices, so the check above tested both");
}
void testUntaggableShadeFailsClosed() {
 npcMeshCacheInvalidate();
 NpcMeshCacheEntry entry=npcMeshCacheEntryNpc(npcLook(NpcId::KindEmployee));
 require(npcResidentMesh(entry).tagSafe,"real looks are tag safe");
 std::size_t part=0,vertex=0; bool found=false;
 for(std::size_t i=0;i<entry.bobWeights.size()&&!found;i++) for(std::size_t k=0;k<entry.bobWeights[i].size();k++) if(entry.bobWeights[i][k]!=0) { part=i; vertex=k; found=true; break; }
 require(found,"a bobbing vertex exists");
 const float kept=entry.model.parts[part].mesh.vertices[vertex].shade;
 entry.model.parts[part].mesh.vertices[vertex].shade=1.5f;
 require(!npcResidentMesh(entry).tagSafe,"a bobbing vertex brighter than 1 cannot carry a tag");
 entry.model.parts[part].mesh.vertices[vertex].shade=-.25f;
 require(!npcResidentMesh(entry).tagSafe,"a bobbing vertex with negative shade cannot carry a tag");
 entry.model.parts[part].mesh.vertices[vertex].shade=kept;
 for(std::size_t i=0;i<entry.bobWeights.size();i++) for(std::size_t k=0;k<entry.bobWeights[i].size();k++) if(entry.bobWeights[i][k]==0) { entry.model.parts[i].mesh.vertices[k].shade=-1.f; i=entry.bobWeights.size()-1; break; }
 require(!npcResidentMesh(entry).tagSafe,"a planted vertex at shade -1 would be read as a tag");
}
void testSlotsAndKinds() {
 require(kRenderCacheNpcSlots==static_cast<int>(kNpcMeshCacheCapacity),"one GPU slot per NPC mesh cache entry");
 require(kRenderCacheTotalSlots==static_cast<int>(npcCacheIndex(0))+kRenderCacheNpcSlots,"the slot table ends with the NPC slots");
 for(unsigned slot=0;slot<static_cast<unsigned>(kRenderCacheNpcSlots);slot++) {
  const unsigned index=npcCacheIndex(slot);
  const int kind=kindForCacheIndex(index);
  require(index<static_cast<unsigned>(kRenderCacheTotalSlots),"NPC cache index is inside the slot table");
  require(isNpcCacheIndex(index) && isNpcKind(kind),"NPC slot recognised by index and kind");
  require(!isActorCacheIndex(index) && !isDistrictCacheIndex(index),"NPC index is neither an actor nor a district index");
  require(!isActorKind(kind) && !isDistrictKind(kind),"NPC kind is neither an actor nor a district kind");
  require(kind!=kKindEggs && kind!=kKindDynamic && kind!=kKindShadowBlob && kind!=kKindHall,"NPC kind collides with no fixed kind");
  require(cacheIndexForKind(kind)==static_cast<int>(index),"kind maps back to its cache index");
 }
 require(!isNpcKind(kKindEggs) && !isNpcKind(kKindDistrictLast) && !isNpcKind(kKindNpcLast+1),"kinds outside the NPC range are not NPC kinds");
 require(!isNpcCacheIndex(static_cast<unsigned>(kRenderCacheSlots)),"the index that would map to the egg kind is not an NPC slot");
 npcMeshCacheInvalidate();
 const auto& a=npcMeshCacheEntryNpc(npcLook(NpcId::KindEmployee));
 const auto& b=npcMeshCacheEntryNpc(npcLook(NpcId::UnfriendlyChef));
 require(npcMeshCacheSlot(a)<kNpcMeshCacheCapacity && npcMeshCacheSlot(b)<kNpcMeshCacheCapacity,"entries report a slot inside the table");
 require(npcMeshCacheSlot(a)!=npcMeshCacheSlot(b),"two looks take two slots");
 require(&npcMeshCacheEntryNpc(npcLook(NpcId::KindEmployee))==&a,"a second lookup returns the same slot");
 require(a.sequence!=b.sequence,"each insertion has its own sequence, the GPU slot's revision");
}
void testNoPerFramePoseOrUpload() {
 npcMeshCacheInvalidate();
 const NpcLook look=npcLook(NpcId::KindEmployee);
 const auto buildsBefore=npcMeshCacheStats().builds;
 npcMeshCacheBeginFrame();
 const auto& first=npcMeshCacheEntryNpc(look);
 const auto sequence=first.sequence;
 for(int frame=0;frame<600;frame++) {
  npcMeshCacheBeginFrame();
  const auto& entry=npcMeshCacheEntryNpc(look);
  require(entry.sequence==sequence,"600 frames of one NPC keep one revision, so the GPU slot uploads once");
  require(npcMeshCacheStats().frameVerticesPosed==0 && npcMeshCacheStats().frameUploadBytes==0,"the resident path poses and uploads nothing per frame");
 }
 require(npcMeshCacheStats().builds==buildsBefore+1,"600 frames of one NPC build its mesh once");
 npcMeshCacheInvalidate();
 require(npcMeshCacheEntryNpc(look).sequence!=sequence,"after a context loss the rebuilt entry has a new revision, so the new context uploads it");
}
}
int main() {
 testRosterLooks();
 testFacingIsBakedIn();
 testPedestrians();
 testBobOnlyMovesWeightedVertices();
 testUntaggableShadeFailsClosed();
 testSlotsAndKinds();
 testNoPerFramePoseOrUpload();
 std::cout<<"npc_resident tests passed ("<<checks<<" checks)\n";
 return 0;
}
