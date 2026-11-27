// NPC models: every NPC as detailed as the playable character.
// buildNpcModel (gameplay/npc_models.h) dispatches to the sculpted
// anime builder (Stage F) with the verbatim legacy builder as the
// fallback. The sculpted figure keeps the legacy part layout:
// 0 torso, 1 head, 2 left leg, 3 right leg, 4 left arm, 5 right arm,
// then one part each for the front item (apron, scarf, tie), the
// headwear, the red headband (Geno only), and the back item (spoon,
// ladle, towel, notebook, satchel, cane), in that order, only when
// the look calls for them. Base is 7 parts (torso, head, 2 legs,
// 2 arms, face). Colours, facing, height scaling, and the idle bob
// are unchanged; only the geometry and materials are sculpted.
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
std::size_t modelVerts(const Model& m) { std::size_t t=0; for(const auto& p:m.parts) t+=p.mesh.vertices.size(); return t; }
bool meshesIdentical(const Mesh& a,const Mesh& b) {
 if(a.vertices.size()!=b.vertices.size()) return false;
 for(std::size_t i=0;i<a.vertices.size();i++) {
  const auto& x=a.vertices[i]; const auto& y=b.vertices[i];
  if(x.x!=y.x || x.y!=y.y || x.z!=y.z || x.nx!=y.nx || x.ny!=y.ny || x.nz!=y.nz || x.u!=y.u || x.v!=y.v) return false;
 }
 return true;
}
bool modelIdentical(const Model& a,const Model& b) {
 if(a.parts.size()!=b.parts.size()) return false;
 for(std::size_t i=0;i<a.parts.size();i++) if(!meshesIdentical(a.parts[i].mesh,b.parts[i].mesh)) return false;
 return true;
}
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
  // Legs stay grounded; the head and face ride the bob.
  require(meshesIdentical(still.parts[2].mesh,breathed.parts[2].mesh),"the left leg never moves with the bob");
  require(meshesIdentical(still.parts[3].mesh,breathed.parts[3].mesh),"the right leg never moves with the bob");
  require(centreY(breathed.parts[1].mesh)>centreY(still.parts[1].mesh),"the head rides the bob");
 }
 // --- Cane split: the shaft stays grounded, the hook rides the bob ---
 {
  const Model still=buildNpcModel(0,0,npcLook(NpcId::StubbornRegular),0);
  const Model breathed=buildNpcModel(0,0,npcLook(NpcId::StubbornRegular),13);
  const auto& caneStill=still.parts.back().mesh;
  const auto& caneBreathed=breathed.parts.back().mesh;
  require(near(meshBounds(caneStill).minY,meshBounds(caneBreathed).minY),"the cane shaft stays grounded");
  require(meshBounds(caneBreathed).maxY-meshBounds(caneStill).maxY>0.005f,"the cane hook rides the bob");
 }
 // --- Sculpted geometry: the shared vocabulary, exact part counts ---
 {
  // Torso 384, head 564, legs 384, arms 408, Neutral face 372:
  // the same builders the player figure uses, at standard size.
  for(int i=0;i<kNpcCount;i++) {
   const auto& look=npcLook(static_cast<NpcId>(i));
   const Model m=buildNpcModel(0,0,look,0);
   require(m.parts[0].mesh.vertices.size()==384,"the NPC torso is the sculpted lathe");
   require(m.parts[1].mesh.vertices.size()==528,"the NPC head is the shaped lathe, not a sphere");
   require(m.parts[2].mesh.vertices.size()==348 && m.parts[3].mesh.vertices.size()==348,"the NPC legs are sculpted");
   require(m.parts[4].mesh.vertices.size()==348 && m.parts[5].mesh.vertices.size()==348,"the NPC arms are sculpted");
   const std::size_t faceIdx=look.front==NpcFront::None?6:7;
   require(m.parts[faceIdx].mesh.vertices.size()==324,"the NPC face is the Neutral anime face");
   require(near(m.parts[0].roughness,kAnimeFabricRough),"the torso uses the fabric material");
   require(near(m.parts[1].roughness,kAnimeSkinRough),"the head uses the skin material");
  }
  // Builder counts for the NPC-only vocabulary.
  require(animeNpcHairMesh().vertices.size()==420,"the NPC hair builder count is pinned");
  require(animeFlatCapMesh().vertices.size()==180,"the flat cap builder count is pinned");
  require(animeWideBrimMesh().vertices.size()==216,"the wide-brim builder count is pinned");
  require(animeChefHatMesh().vertices.size()==360,"the chef hat builder count is pinned");
  require(animeHoodMesh().vertices.size()==324,"the hood builder count is pinned");
  require(animeBandMesh().vertices.size()==120,"the band builder count is pinned");
  require(animeNpcApronMesh().vertices.size()==276,"the NPC apron is the panel + tie, no relief");
  require(animeScarfMesh().vertices.size()==228,"the scarf builder count is pinned");
  require(animeTieMesh().vertices.size()==120,"the tie builder count is pinned");
  require(animeSatchelMesh().vertices.size()==108,"the satchel builder count is pinned");
  require(animeCaneMesh(0.f).vertices.size()==108,"the cane builder count is pinned");
  // Headwear, front, and back builders are pairwise distinct by
  // geometry (several share a vertex count, so counts alone do
  // not distinguish them).
  const Mesh hats[7]={animeCapMesh(),animeFlatCapMesh(),animeWideBrimMesh(),animeChefHatMesh(),animeNpcHairMesh(),animeHeadbandMesh(),animeHoodMesh()};
  for(int a=0;a<7;a++) for(int b=a+1;b<7;b++)
   require(!meshesIdentical(hats[a],hats[b]),"no two headwear builders share geometry");
  const Mesh fronts[3]={animeNpcApronMesh(),animeScarfMesh(),animeTieMesh()};
  for(int a=0;a<3;a++) for(int b=a+1;b<3;b++)
   require(!meshesIdentical(fronts[a],fronts[b]),"no two front builders share geometry");
  const Mesh backs[6]={animeSpoonMesh(),animeLadleMesh(),animeTowelMesh(),animeNotebookMesh(),animeSatchelMesh(),animeCaneMesh(0.f)};
  for(int a=0;a<6;a++) for(int b=a+1;b<6;b++)
   require(!meshesIdentical(backs[a],backs[b]),"no two back-item builders share geometry");
  // The hood leaves the face window open: no hood vertex sits in
  // front of the face band.
  for(const auto& v:animeHoodMesh().vertices)
   if(std::fabs(v.x)<0.12f && v.y>-0.05f && v.y<0.10f) require(v.z<=0.f,"the hood never covers the face");
  // Materials for the role gear: satin scarf and tie, metal spoon.
  const Model ana=buildNpcModel(0,0,npcLook(NpcId::EstablishedCouple),0);
  require(near(ana.parts[6].roughness,0.55f),"the scarf uses the satin material");
  const Model vance=buildNpcModel(0,0,npcLook(NpcId::ExploitativeOwner),0);
  require(near(vance.parts[6].roughness,0.55f),"the tie uses the satin material");
  const Model geno=buildNpcModel(0,0,npcLook(NpcId::Geno),0);
  require(near(geno.parts.back().roughness,0.35f) && near(geno.parts.back().metalness,0.8f),"the spoon uses the metal material");
 }
 // --- Vertex budget: every named look fits 4000, Geno is the max ---
 {
  std::size_t worst=0;
  auto check=[&](const NpcLook& look) {
   const Model m=buildNpcModel(0,0,look,0);
   require(npcFigureValid(m),"every named look passes fallback validation");
   require(modelVerts(m)<=4000,"every named look fits the 4000-vertex NPC budget");
   require(modelIdentical(m,buildNpcModel(0,0,look,0)),"every named look builds deterministically");
   const auto b=modelBounds(m);
   require(b.minX>=-0.5f && b.maxX<=0.5f && b.minZ>=-0.5f && b.maxZ<=0.5f,"every named look stays within 0.5 of its spot");
   require(b.maxY<=2.f,"every named look stays below the player marker height");
   if(modelVerts(m)>worst) worst=modelVerts(m);
  };
  for(int i=0;i<kNpcCount;i++) check(npcLook(static_cast<NpcId>(i)));
  check(couplePartnerLook());
  for(int i=0;i<kSouthbridgeNpcCount;i++) check(southbridgeNpcLook(static_cast<SouthbridgeNpcId>(i)));
  check(marketRegularLook());
  check(marketCookLook());
  require(worst==3564,"the worst named look is Geno, Tenka Manmen no Hasha · Ajitama Musō no Shinsen, at 3564 vertices");
 }
 // --- Fallback validation rejects bad models ---
 {
  require(!npcFigureValid(Model{}),"an empty model fails NPC validation");
  Model shortModel=buildNpcModel(0,0,npcLook(NpcId::Geno),0);
  shortModel.parts.resize(6);
  require(!npcFigureValid(shortModel),"a 6-part model fails NPC validation");
  Model nanModel=buildNpcModel(0,0,npcLook(NpcId::Geno),0);
  nanModel.parts[0].mesh.vertices[0].x=std::nanf("");
  require(!npcFigureValid(nanModel),"a NaN vertex fails NPC validation");
  Model emptyPart=buildNpcModel(0,0,npcLook(NpcId::Geno),0);
  emptyPart.parts[3].mesh.vertices.clear();
  require(!npcFigureValid(emptyPart),"an empty part fails NPC validation");
  Model tallModel=buildNpcModel(0,0,npcLook(NpcId::Geno),0);
  for(auto& v:tallModel.parts[1].mesh.vertices) v.y*=3.f;
  require(!npcFigureValid(tallModel),"an over-height model fails NPC validation");
 }
 // --- Legacy identity: the fallback builder is byte-stable ---
 {
  for(int i=0;i<kNpcCount;i++) {
   const auto& look=npcLook(static_cast<NpcId>(i));
   const Model legacy=buildLegacyNpcModel(0,0,look,0);
   require(static_cast<int>(legacy.parts.size())==expectedParts(look),"the legacy model keeps its part layout");
   require(modelIdentical(legacy,buildLegacyNpcModel(0,0,look,0)),"the legacy build is deterministic");
   for(const auto& part:legacy.parts) require(validMesh(part.mesh),"every legacy part is a valid mesh");
  }
  const Model geno=buildLegacyNpcModel(0,0,npcLook(NpcId::Geno),0);
  require(geno.parts[1].mesh.vertices.size()==240,"the legacy head is still the 6x8 sphere");
  require(geno.parts[0].mesh.vertices.size()==72,"the legacy torso is still two boxes");
  // The default look builds 7 sculpted parts, never blank.
  require(buildNpcModel(0,0,NpcLook{},0).parts.size()==7,"the default look builds the 7-part base");
 }
 std::cout<<"npc_model_tests: "<<checks<<" checks passed\n";
 return 0;
}
