// NPC models: every NPC as detailed as the playable character.
// buildNpcModel (gameplay/npc_models.h) mirrors buildPlayerModel
// part for part: tapered torso, spherical head, two legs, two arms,
// apron or scarf or tie, face, per-NPC headwear, and a back or side
// item. Part layout, living:
// 0 torso, 1 head, 2 left leg, 3 right leg, 4 left arm, 5 right arm,
// then one part each for the front item (apron, scarf, tie), the
// headwear, the red headband (Geno only), and the back item (spoon,
// ladle, towel, notebook, satchel, cane), in that order, only when
// the look calls for them. Base is 7 parts (torso, head, 2 legs,
// 2 arms, face).
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "gameplay/npc_models.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"npc_model assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
float centreX(const Mesh& mesh) { const auto b=meshBounds(mesh); return (b.minX+b.maxX)/2; }
float centreY(const Mesh& mesh) { const auto b=meshBounds(mesh); return (b.minY+b.maxY)/2; }
float centreZ(const Mesh& mesh) { const auto b=meshBounds(mesh); return (b.minZ+b.maxZ)/2; }
float topY(const Mesh& mesh) { return meshBounds(mesh).maxY; }
bool meshesValid(const Model& m) {
 for(const auto& part:m.parts) if(!validMesh(part.mesh)) return false;
 return true;
}
int expectedParts(const NpcLook& l) {
 int n=7; // torso, head, 2 legs, 2 arms, face
 if(l.front!=NpcFront::None) ++n;
 if(l.headwear!=NpcHeadwear::None) ++n;
 if(l.headbandR>0.f || l.headbandG>0.f || l.headbandB>0.f) ++n;
 if(l.back!=NpcBack::None) ++n;
 return n;
}
} // namespace
int main() {
 // --- Part counts: base 7 plus one per front, headwear, headband, back ---
 for(int i=0;i<kNpcCount;i++) {
  const auto id=static_cast<NpcId>(i);
  const auto& look=npcLook(id);
  const Model m=buildNpcModel(0,0,look,0);
  require(static_cast<int>(m.parts.size())==expectedParts(look),"roster NPC part count matches its look");
  require(meshesValid(m),"roster NPC meshes are valid");
 }
 for(int i=0;i<kSouthbridgeNpcCount;i++) {
  const auto id=static_cast<SouthbridgeNpcId>(i);
  const auto& look=southbridgeNpcLook(id);
  const Model m=buildNpcModel(0,0,look,0);
  require(static_cast<int>(m.parts.size())==expectedParts(look),"Southbridge NPC part count matches its look");
  require(meshesValid(m),"Southbridge NPC meshes are valid");
 }
 require(static_cast<int>(buildNpcModel(0,0,couplePartnerLook(),0).parts.size())==expectedParts(couplePartnerLook()),"Ben part count matches his look");
 require(static_cast<int>(buildNpcModel(0,0,marketRegularLook(),0).parts.size())==expectedParts(marketRegularLook()),"Market regular part count matches her look");
 require(static_cast<int>(buildNpcModel(0,0,marketCookLook(),0).parts.size())==expectedParts(marketCookLook()),"Market cook part count matches his look");
 // --- Spot counts: Geno is the most detailed, Ben the plainest ---
 require(buildNpcModel(0,0,npcLook(NpcId::Geno),0).parts.size()==11,"Geno has 11 parts (7 base + apron + chef hat + headband + spoon)");
 require(buildNpcModel(0,0,couplePartnerLook(),0).parts.size()==8,"Ben has 8 parts (7 base + flat cap)");
 // --- Identity: torso is the body colour, head is skin, legs are dark ---
 for(int i=0;i<kNpcCount;i++) {
  const auto& look=npcLook(static_cast<NpcId>(i));
  const Model m=buildNpcModel(2.f,-1.f,look,0);
  require(near(m.parts[0].r,look.r) && near(m.parts[0].g,look.g) && near(m.parts[0].b,look.b),"torso wears the look body colour");
  require(near(m.parts[1].r,.85f) && near(m.parts[1].g,.72f) && near(m.parts[1].b,.56f),"head is skin-toned");
  require(near(m.parts[2].r,.1f) && near(m.parts[2].g,.13f) && near(m.parts[2].b,.18f),"left leg is dark");
  require(near(centreX(m.parts[0].mesh),2.f) && near(centreZ(m.parts[0].mesh),-1.f),"model sits at the NPC position");
 }
 // --- Colours and heights are in range ---
 for(int i=0;i<kNpcCount;i++) {
  const auto& l=npcLook(static_cast<NpcId>(i));
  require(l.r>=0.f && l.r<=1.f && l.g>=0.f && l.g<=1.f && l.b>=0.f && l.b<=1.f,"roster body colour in range");
  require(l.height>=0.9f && l.height<=1.1f,"roster height in range");
 }
 for(int i=0;i<kSouthbridgeNpcCount;i++) {
  const auto& l=southbridgeNpcLook(static_cast<SouthbridgeNpcId>(i));
  require(l.r>=0.f && l.r<=1.f && l.g>=0.f && l.g<=1.f && l.b>=0.f && l.b<=1.f,"Southbridge body colour in range");
  require(l.height>=0.9f && l.height<=1.1f,"Southbridge height in range");
 }
 // --- Distinctness: no two roster NPCs share body colour, headwear, front, and back ---
 for(int i=0;i<kNpcCount;i++) for(int j=i+1;j<kNpcCount;j++) {
  const auto& a=npcLook(static_cast<NpcId>(i));
  const auto& b=npcLook(static_cast<NpcId>(j));
  const bool same=near(a.r,b.r) && near(a.g,b.g) && near(a.b,b.b) && a.headwear==b.headwear && a.front==b.front && a.back==b.back;
  require(!same,"roster NPCs are visually distinct");
 }
 // --- Facing: the apron sits in front of the torso, the scarf too ---
 {
  const Model mara=buildNpcModel(0,0,npcLook(NpcId::KindEmployee),0);
  // Mara faces south (rotY 0): her apron is south (+z) of her torso.
  require(centreZ(mara.parts[6].mesh)>centreZ(mara.parts[0].mesh),"Mara's apron is in front of her torso");
  const Model ana=buildNpcModel(0,0,npcLook(NpcId::EstablishedCouple),0);
  // Ana faces east (rotY pi/2): her scarf is east (+x) of her torso.
  require(centreX(ana.parts[6].mesh)>centreX(ana.parts[0].mesh),"Ana's scarf is in front of her torso, facing Ben");
 }
 // --- The couple face each other and differ ---
 {
  const auto& ana=npcLook(NpcId::EstablishedCouple);
  const auto ben=couplePartnerLook();
  require(near(ana.facing,1.5707963f),"Ana faces east");
  require(near(ben.facing,-1.5707963f),"Ben faces west");
  require(!near(ana.r,ben.r) || !near(ana.g,ben.g) || !near(ana.b,ben.b),"Ana and Ben wear different colours");
 }
 // --- Height: Geno towers, Abernathy stoops ---
 {
  const Model geno=buildNpcModel(0,0,npcLook(NpcId::Geno),0);
  const Model abe=buildNpcModel(0,0,npcLook(NpcId::StubbornRegular),0);
  require(topY(geno.parts[1].mesh)>topY(abe.parts[1].mesh),"Geno's head is higher than Abernathy's");
  require(npcLook(NpcId::Geno).height>npcLook(NpcId::StubbornRegular).height,"Geno is taller than Abernathy");
 }
 // --- Geno's red headband is present and red ---
 {
  const Model geno=buildNpcModel(0,0,npcLook(NpcId::Geno),0);
  bool found=false;
  for(const auto& part:geno.parts) if(near(part.r,.80f) && near(part.g,.15f) && near(part.b,.15f)) found=true;
  require(found,"Geno wears a red headband");
 }
 // --- Idle bob: the torso breathes between ticks ---
 {
  const Model still=buildNpcModel(0,0,npcLook(NpcId::KindEmployee),0);
  const Model breathed=buildNpcModel(0,0,npcLook(NpcId::KindEmployee),13);
  require(std::fabs(centreY(breathed.parts[0].mesh)-centreY(still.parts[0].mesh))>0.005f,"NPC torso bobs between ticks");
 }
 std::cout<<"npc_model_tests: "<<checks<<" checks passed\n";
 return 0;
}
