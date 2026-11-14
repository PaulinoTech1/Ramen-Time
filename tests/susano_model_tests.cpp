// Anime Worcester Stage F, sub-batch F5d: the Susano Chicken model.
// Susano had no model builder: the regional render path drew the
// generic fallback box. This suite pins the sculpted figure: the
// fixed 20-part layout, the stage-escalation quartet (bone shards,
// crossed sheaths, scales, wall blocks, crown and flames), facing,
// wind-up, enrage, hit-flash, legs, fallback validation, the
// decided 4000-vertex boss budget, silhouette shape, telegraph
// clearance, and determinism. The stage read is shape, never hue
// alone. Graphics only: no gameplay state, no cinematics wiring.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "gameplay/bosses/susano_model.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"susano model assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
SusanoChicken susano(int stage) { SusanoChicken b; b.stage=stage; b.enraged=(stage>=5); return b; }
std::size_t modelVerts(const Model& m) { std::size_t t=0; for(const auto& p:m.parts) t+=p.mesh.vertices.size(); return t; }
bool partIdentical(const ModelPart& a,const ModelPart& b) {
 if(a.mesh.vertices.size()!=b.mesh.vertices.size()) return false;
 for(std::size_t k=0;k<a.mesh.vertices.size();k++) {
  const auto& x=a.mesh.vertices[k]; const auto& y=b.mesh.vertices[k];
  if(x.x!=y.x || x.y!=y.y || x.z!=y.z || x.nx!=y.nx || x.ny!=y.ny || x.nz!=y.nz || x.u!=y.u || x.v!=y.v) return false;
 }
 return a.r==b.r && a.g==b.g && a.b==b.b && a.roughness==b.roughness && a.metalness==b.metalness && a.textureSlot==b.textureSlot;
}
bool meshEqual(const Mesh& a,const Mesh& b) {
 if(a.vertices.size()!=b.vertices.size()) return false;
 for(std::size_t k=0;k<a.vertices.size();k++) {
  const auto& x=a.vertices[k]; const auto& y=b.vertices[k];
  if(x.x!=y.x || x.y!=y.y || x.z!=y.z) return false;
 }
 return true;
}
} // namespace
int main() {
 // --- Structure: fixed layout, part budget, validation ---
 const std::size_t kStageTotals[5]={3732,3972,3804,3684,3960};
 const std::size_t kCoreCounts[16]={564,288,198,90,90,270,360,180,180,270,270,96,90,90,252,252};
 for(int st=1;st<=5;st++) {
  const auto m=buildSusanoModel(susano(st),0,0.f);
  require(m.parts.size()==kSusanoModelParts,"the Susano model has 20 parts in every stage");
  require(m.parts.size()<=static_cast<std::size_t>(kSusanoPartBudget),"the Susano model fits the 28-part budget");
  require(susanoModelValid(m),"the sculpted Susano model validates in every stage");
  require(modelPartsValid(m),"every Susano part is a valid mesh");
  require(modelVerts(m)==kStageTotals[st-1],"the stage total is pinned");
  for(std::size_t i=0;i<16;i++) require(m.parts[i].mesh.vertices.size()==kCoreCounts[i],"the core part count is pinned");
  for(const auto& p:m.parts) {
   require(p.textureSlot==-1,"every Susano part is untextured");
   require(p.r>=0.f && p.r<=1.f && p.g>=0.f && p.g<=1.f && p.b>=0.f && p.b<=1.f,"every Susano colour is in range");
   require(p.roughness>=0.f && p.roughness<=1.f && p.metalness>=0.f && p.metalness<=1.f,"every Susano material is in range");
  }
  // Determinism: the same boss and tick build the same model.
  const auto again=buildSusanoModel(susano(st),0,0.f);
  for(std::size_t i=0;i<20;i++) require(partIdentical(m.parts[i],again.parts[i]),"the Susano model is deterministic");
 }
 // --- Stage clamping: out-of-range stages never render blank ---
 require(modelVerts(buildSusanoModel(susano(0),0,0.f))==kStageTotals[0],"stage 0 builds like stage 1");
 require(modelVerts(buildSusanoModel(susano(6),0,0.f))==kStageTotals[4],"stage 6 builds like stage 5");
 // --- The base figure is shared; only the quartet changes ---
 for(int st=2;st<=4;st++) {
  const auto base=buildSusanoModel(susano(1),0,0.f);
  const auto other=buildSusanoModel(susano(st),0,0.f);
  for(std::size_t i=0;i<16;i++) require(partIdentical(base.parts[i],other.parts[i]),"the base figure is identical across stages 1-4");
 }
 // --- Escalation quartet: distinct geometry per stage ---
 {
  Model staged[5];
  for(int st=1;st<=5;st++) staged[st-1]=buildSusanoModel(susano(st),0,0.f);
  // Pairwise: at least one escalation part differs in vertex count
  // or geometry between every pair of stages.
  for(int a=0;a<5;a++) for(int b=a+1;b<5;b++) {
   bool differs=false;
   for(std::size_t i=16;i<20;i++) {
    if(staged[a].parts[i].mesh.vertices.size()!=staged[b].parts[i].mesh.vertices.size() || !meshEqual(staged[a].parts[i].mesh,staged[b].parts[i].mesh)) differs=true;
   }
   require(differs,"the escalation quartet differs between every pair of stages");
  }
  // Stage 1: four bone shards, pale, low at the feet.
  for(std::size_t i=16;i<20;i++) {
   require(staged[0].parts[i].mesh.vertices.size()==48,"each bone shard is a 48-vertex lathe");
   require(near(staged[0].parts[i].r,0.9f),"the shards are bone-white");
   const auto b=meshBounds(staged[0].parts[i].mesh);
   require(b.maxY<=0.5f,"the shards stay at the feet");
  }
  // Stage 2: the sheath blades cross (tips past the centre line).
  const auto lb=meshBounds(staged[1].parts[16].mesh), rb=meshBounds(staged[1].parts[17].mesh);
  require(lb.maxX>0.f && rb.minX<0.f,"the sheath blades cross");
  require(staged[1].parts[18].mesh.vertices.size()==144 && staged[1].parts[19].mesh.vertices.size()==144,"the pauldrons are flattened spheres");
  // Stage 3: the beam tops the scales, pans hang below it.
  const auto beam=meshBounds(staged[2].parts[16].mesh), panL=meshBounds(staged[2].parts[17].mesh), panR=meshBounds(staged[2].parts[18].mesh);
  require(beam.minY>panL.maxY && beam.minY>panR.maxY,"the scales beam tops the pans");
  require(panL.maxX<0.f && panR.minX>0.f,"the pans hang on either side");
  // Stage 4: the wall blocks rise in an arc behind the boss.
  float prevTop=-1.f;
  for(std::size_t i=16;i<19;i++) {
   const auto b=meshBounds(staged[3].parts[i].mesh);
   require(b.maxZ<0.f,"the wall blocks stand behind the boss");
   require(b.maxY>prevTop,"the wall blocks rise toward the centre");
   prevTop=b.maxY;
  }
  // Stage 5: the crown sits on the head and tops the crest.
  const auto crown=meshBounds(staged[4].parts[16].mesh), crest=meshBounds(staged[4].parts[5].mesh);
  require(crown.minY>2.5f,"the crown sits on the head");
  require(crown.maxY>crest.maxY-0.2f,"the crown reaches the crest height");
  for(std::size_t i=17;i<20;i++) require(near(staged[4].parts[i].r,0.6f),"the verdict flames are dark red");
 }
 // --- Facing: the beak points along the boss direction ---
 {
  auto east=susano(1); east.directionX=1; east.directionZ=0;
  const auto eb=meshBounds(buildSusanoModel(east,0,0.f).parts[2].mesh);
  require(eb.minX>0.f,"the beak points +x when the boss faces +x");
  auto west=susano(1); west.directionX=-1; west.directionZ=0;
  const auto wb=meshBounds(buildSusanoModel(west,0,0.f).parts[2].mesh);
  require(wb.maxX<0.f,"the beak points -x when the boss faces -x");
  auto zero=susano(1); zero.directionX=0; zero.directionZ=0;
  const auto zb=meshBounds(buildSusanoModel(zero,0,0.f).parts[2].mesh);
  require(zb.minZ>-2.f,"a zero direction falls back to +z facing");
  auto nan=susano(1); nan.directionX=std::nanf(""); nan.directionZ=std::nanf("");
  require(susanoModelValid(buildSusanoModel(nan,0,0.f)),"a NaN direction still builds a valid model");
 }
 // --- Wind-up: wings rise, the head group dips ---
 {
  const auto calm=buildSusanoModel(susano(1),0,0.f);
  auto tele=susano(1); tele.state=BossState::Telegraph;
  const auto wind=buildSusanoModel(tele,0,0.f);
  for(std::size_t i=7;i<11;i++) {
   const auto cb=meshBounds(calm.parts[i].mesh), wb=meshBounds(wind.parts[i].mesh);
   require(near(wb.minY,cb.minY+0.3f),"the wings rise 0.3 in the wind-up");
  }
  for(std::size_t i:{1u,2u,3u,4u,5u,12u,13u}) {
   const auto cb=meshBounds(calm.parts[i].mesh), wb=meshBounds(wind.parts[i].mesh);
   require(near(wb.minY,cb.minY-0.15f),"the head group dips 0.15 in the wind-up");
  }
  const auto collarCalm=meshBounds(calm.parts[11].mesh), collarWind=meshBounds(wind.parts[11].mesh);
  require(near(collarWind.minY,collarCalm.minY),"the collar stays with the body in the wind-up");
  // The stage-5 crown dips with the head group.
  const auto calm5=buildSusanoModel(susano(5),0,0.f);
  auto tele5=susano(5); tele5.state=BossState::Telegraph;
  const auto wind5=buildSusanoModel(tele5,0,0.f);
  require(near(meshBounds(wind5.parts[16].mesh).minY,meshBounds(calm5.parts[16].mesh).minY-0.15f),"the crown dips with the head group");
 }
 // --- Enrage: red eyes and a darkened body ---
 {
  const auto calm=buildSusanoModel(susano(1),0,0.f);
  auto mad=susano(1); mad.enraged=true;
  const auto enr=buildSusanoModel(mad,0,0.f);
  require(near(enr.parts[0].r,calm.parts[0].r*0.8f),"enrage darkens the body");
  require(near(enr.parts[3].r,1.f) && near(enr.parts[3].g,0.15f),"enrage reddens the eyes");
  const auto stage5=buildSusanoModel(susano(5),0,0.f);
  require(near(stage5.parts[3].r,1.f),"stage 5 fights with red eyes");
 }
 // --- Hit-flash: brightens, clamps, NaN-safe ---
 {
  const auto base=buildSusanoModel(susano(1),0,0.f);
  const auto flash=buildSusanoModel(susano(1),0,1.f);
  for(std::size_t i=0;i<20;i++) {
   require(flash.parts[i].r>=base.parts[i].r,"hit-flash brightens every part");
   require(flash.parts[i].r<=1.f,"hit-flash never exceeds white");
  }
  const auto over=buildSusanoModel(susano(1),0,2.f);
  for(std::size_t i=0;i<20;i++) require(near(over.parts[i].r,flash.parts[i].r),"an over-range flash clamps to full flash");
  const auto nan=buildSusanoModel(susano(1),0,std::nanf(""));
  for(std::size_t i=0;i<20;i++) require(near(nan.parts[i].r,base.parts[i].r),"a NaN flash builds unflashed");
 }
 // --- Legs: grounded on the floor, dangling while airborne ---
 {
  const auto ground=buildSusanoModel(susano(1),0,0.f);
  require(near(meshBounds(ground.parts[14].mesh).minY,0.f),"the legs stand on the floor while grounded");
  auto air=susano(1); air.height=1.f;
  require(near(meshBounds(buildSusanoModel(air,0,0.f).parts[14].mesh).minY,0.78f),"the legs dangle while airborne");
 }
 // --- Validator: accepts every stage and state, rejects corruption ---
 {
  for(int st=1;st<=5;st++) for(int s=0;s<6;s++) {
   auto b=susano(st); b.state=static_cast<BossState>(s);
   require(susanoModelValid(buildSusanoModel(b,30,0.f)),"the validator accepts every stage and state");
  }
  const auto good=buildSusanoModel(susano(3),0,0.f);
  Model empty; require(!susanoModelValid(empty),"the validator rejects an empty model");
  auto few=good; few.parts.resize(19); require(!susanoModelValid(few),"the validator rejects a truncated model");
  auto many=good; many.parts.push_back(good.parts[0]); require(!susanoModelValid(many),"the validator rejects an over-count model");
  auto hollow=good; hollow.parts[0].mesh.vertices.clear(); require(!susanoModelValid(hollow),"the validator rejects an empty part");
  auto nan=good; nan.parts[0].mesh.vertices[0].x=std::nanf(""); require(!susanoModelValid(nan),"the validator rejects a NaN vertex");
  auto tall=good; for(auto& v:tall.parts[0].mesh.vertices) v.y*=3.f; require(!susanoModelValid(tall),"the validator rejects an over-height model");
  auto sunk=good; for(auto& v:sunk.parts[0].mesh.vertices) v.y-=1.f; require(!susanoModelValid(sunk),"the validator rejects a sunk model");
 }
 // --- Budget: every stage inside the decided 4000-vertex budget ---
 for(int st=1;st<=5;st++) {
  require(modelVerts(buildSusanoModel(susano(st),0,0.f))<=4000,"every Susano stage fits the 4000-vertex boss budget");
  require(modelVerts(buildSusanoModel(susano(st),0,0.f))<65536,"every Susano stage fits the cached-slot bound");
 }
 // --- Silhouette: bigger than the Golden, standing on the floor ---
 {
  const auto m=buildSusanoModel(susano(1),0,0.f);
  const auto b=modelBounds(m);
  require(b.maxY-b.minY>3.0f,"Susano stands taller than the Golden Chicken");
  require(b.maxX-b.minX>3.0f,"Susano spans wider than the Golden Chicken");
  require(near(b.minY,0.f),"Susano stands on the floor");
  // Depth: the figure, tail, and stage props stay inside a 2.6
  // depth envelope around the boss, so the marked telegraph zones
  // (radius 2.0-3.0 around the target) read clear of the body.
  require(b.maxZ-b.minZ<2.6f,"the Susano figure stays inside the depth envelope");
 }
 // --- No tick motion: the model is static per state ---
 {
  const auto a=buildSusanoModel(susano(2),0,0.f), b=buildSusanoModel(susano(2),47,0.f);
  for(std::size_t i=0;i<20;i++) require(partIdentical(a.parts[i],b.parts[i]),"the Susano model does not move with ticks");
 }
 std::cout<<"susano model tests: "<<checks<<" checks passed\n";
 return 0;
}
