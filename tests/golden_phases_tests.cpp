// Anime Worcester Stage F: the sculpted Golden Chicken, Phases 2
// (Phoenix Flower) and 3 (Poltriumph). Structure, legacy colour
// and material identity, preserved behavior (wind-up, flap,
// facing, legs, enrage, hit-flash, health bar), fallback
// validation, the decided 4000-vertex boss budget, silhouette
// shape pins, telegraph clearance, and the entrance variants.
// Legacy phase colours and materials are kept exactly; the
// palette divergence stays an open Boss question.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "gameplay/models.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"golden phases assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
GoldenChicken chicken(int phase) { GoldenChicken b; b.phase=phase; return b; }
std::size_t modelVerts(const Model& m) { std::size_t t=0; for(const auto& p:m.parts) t+=p.mesh.vertices.size(); return t; }
bool modelIdentical(const Model& a,const Model& b) {
 if(a.parts.size()!=b.parts.size()) return false;
 for(std::size_t i=0;i<a.parts.size();i++) {
  if(a.parts[i].mesh.vertices.size()!=b.parts[i].mesh.vertices.size()) return false;
  for(std::size_t k=0;k<a.parts[i].mesh.vertices.size();k++) {
   const auto& x=a.parts[i].mesh.vertices[k]; const auto& y=b.parts[i].mesh.vertices[k];
   if(x.x!=y.x || x.y!=y.y || x.z!=y.z || x.nx!=y.nx || x.ny!=y.ny || x.nz!=y.nz || x.u!=y.u || x.v!=y.v) return false;
  }
 }
 return true;
}
} // namespace
int main() {
 // --- Structure: layout, part budget, validation, determinism ---
 {
  // Phase 2: 6 flames + 16 core + G5 backing + health bar = 24 calm.
  const auto calm2=buildChickenModel(chicken(2),600,0);
  require(calm2.parts.size()==24,"a calm sculpted phase-2 model has 24 parts");
  auto mad2=chicken(2); mad2.enraged=true;
  require(buildChickenModel(mad2,600,0).parts.size()==25,"an enraged phase-2 model adds the hackle part");
  auto stun2=chicken(2); stun2.selfStunned=true;
  require(buildChickenModel(stun2,600,0).parts.size()==27,"a self-stunned phase-2 model adds 3 star parts");
  auto worst2=chicken(2); worst2.enraged=true; worst2.selfStunned=true;
  require(buildChickenModel(worst2,600,0).parts.size()==28,"an enraged self-stunned phase-2 model has 28 parts (at the budget: watch item)");
  require(buildChickenModel(chicken(2),600,0,0.f,false).parts.size()==22,"the phase-2 entrance variant drops the health bar part");
  // Phase 3: the 16-part core + G5 backing + health bar = 18 calm.
  const auto calm3=buildChickenModel(chicken(3),600,0);
  require(calm3.parts.size()==18,"a calm sculpted phase-3 model has 18 parts");
  auto mad3=chicken(3); mad3.enraged=true;
  require(buildChickenModel(mad3,600,0).parts.size()==19,"an enraged phase-3 model adds the hackle part");
  auto stun3=chicken(3); stun3.selfStunned=true;
  require(buildChickenModel(stun3,600,0).parts.size()==21,"a self-stunned phase-3 model adds 3 star parts");
  auto worst3=chicken(3); worst3.enraged=true; worst3.selfStunned=true;
  require(buildChickenModel(worst3,600,0).parts.size()==22,"an enraged self-stunned phase-3 model has 22 parts");
  require(buildChickenModel(chicken(3),600,0,0.f,false).parts.size()==16,"the phase-3 entrance variant drops the health bar part");
  for(int phase=2;phase<=3;phase++) for(int combo=0;combo<4;combo++) {
   auto b=chicken(phase); b.enraged=(combo&1)!=0; b.selfStunned=(combo&2)!=0;
   const auto m=buildChickenModel(b,600,0);
   require(m.parts.size()<=static_cast<std::size_t>(kGoldenChickenPartBudget),"every sculpted state stays under the part budget");
   for(const auto& part:m.parts) require(validMesh(part.mesh),"every sculpted part is a valid mesh");
   require(phase==2?goldenPhase2Valid(m):goldenPhase3Valid(m),"every sculpted state passes validation");
  }
  require(modelIdentical(calm2,buildChickenModel(chicken(2),600,0)),"the sculpted phase-2 builder is deterministic");
  require(modelIdentical(calm3,buildChickenModel(chicken(3),600,0)),"the sculpted phase-3 builder is deterministic");
  // An out-of-range phase falls back to the legacy builder.
  require(modelIdentical(buildChickenModel(chicken(0),600,0),buildLegacyChickenModel(chicken(0),600,0)),"phase 0 uses the legacy builder");
  require(modelIdentical(buildChickenModel(chicken(4),600,0),buildLegacyChickenModel(chicken(4),600,0)),"phase 4 uses the legacy builder");
 }
 // --- Legacy colour and material identity, part by part ---
 {
  // The sculpted layouts match the legacy layouts index for
  // index, so colours, materials, and atlas slots compare
  // directly: the sculpt changes geometry only.
  for(int phase=2;phase<=3;phase++) {
   for(int combo=0;combo<4;combo++) {
    auto b=chicken(phase); b.enraged=(combo&1)!=0; b.selfStunned=(combo&2)!=0;
    for(float flash:{0.f,1.f}) {
     const auto sculpted=buildChickenModel(b,600,0,flash);
     const auto legacy=buildLegacyChickenModel(b,600,0,flash);
     require(sculpted.parts.size()==legacy.parts.size(),"the sculpted and legacy layouts agree on part count");
     for(std::size_t i=0;i<sculpted.parts.size();i++) {
      const auto& a=sculpted.parts[i]; const auto& l=legacy.parts[i];
      require(a.r==l.r && a.g==l.g && a.b==l.b,"the sculpted part keeps the legacy colour");
      require(a.roughness==l.roughness && a.metalness==l.metalness,"the sculpted part keeps the legacy material");
      require(a.textureSlot==l.textureSlot,"the sculpted part keeps the legacy atlas slot");
     }
    }
   }
  }
  // Phase bodies carry no Metal tile (only Phase 1 does).
  require(buildChickenModel(chicken(2),600,0).parts[6].textureSlot==-1,"the phase-2 body stays flat");
  require(buildChickenModel(chicken(3),600,0).parts[0].textureSlot==-1,"the phase-3 body stays flat");
 }
 // --- Preserved behavior: wind-up, flap, facing, legs, enrage, flash, bar ---
 {
  // Wind-up: wings rise 0.3, the whole head group dips 0.15,
  // the collar stays with the body. Phase 2 indices: wings
  // 13-16, head group 7/8/9/10/11/18/19, collar 17. Phase 3:
  // wings 7-10, head group 1/2/3/4/5/12/13, collar 11.
  for(int phase=2;phase<=3;phase++) {
   auto t=chicken(phase); t.state=BossState::Telegraph;
   const auto calm=buildChickenModel(chicken(phase),600,0);
   const auto wound=buildChickenModel(t,600,0);
   const std::size_t wing=phase==2?13:7, collar=phase==2?17:11;
   require(near(meshBounds(wound.parts[wing].mesh).minY-meshBounds(calm.parts[wing].mesh).minY,.3f,0.01f),"a telegraphing sculpted chicken raises its wings by 0.3");
   const int headGroup2[7]={7,8,9,10,11,18,19}, headGroup3[7]={1,2,3,4,5,12,13};
   for(int k=0;k<7;k++) {
    const std::size_t pi=static_cast<std::size_t>(phase==2?headGroup2[k]:headGroup3[k]);
    require(near(meshBounds(wound.parts[pi].mesh).minY-meshBounds(calm.parts[pi].mesh).minY,-.15f,0.01f),"a telegraphing sculpted chicken dips its whole head group by 0.15");
   }
   require(near(meshBounds(wound.parts[collar].mesh).minY,meshBounds(calm.parts[collar].mesh).minY),"the collar does not dip with the head");
  }
  // Flap: Phase 2 flaps its outer wings, Phase 3 never flaps.
  const auto p2a=buildChickenModel(chicken(2),600,0), p2b=buildChickenModel(chicken(2),600,30);
  require(!near(meshBounds(p2a.parts[15].mesh).minY,meshBounds(p2b.parts[15].mesh).minY,0.001f),"a sculpted Phoenix outer wing flaps with the tick");
  require(near(meshBounds(p2a.parts[13].mesh).minY,meshBounds(p2b.parts[13].mesh).minY),"a sculpted Phoenix inner wing does not flap");
  require(modelIdentical(buildChickenModel(chicken(3),600,0),buildChickenModel(chicken(3),600,30)),"a calm sculpted Poltriumph is identical across ticks (no flap)");
  // Facing: the beak points with the direction; degenerate and
  // NaN directions fall back to +z without NaN vertices.
  for(int phase=2;phase<=3;phase++) {
   const std::size_t beak=phase==2?8:2;
   auto east=chicken(phase); east.directionX=1; east.directionZ=0;
   const auto eb=meshBounds(buildChickenModel(east,600,0).parts[beak].mesh);
   require(eb.minX>0 && near((eb.minZ+eb.maxZ)/2,-2.f,0.01f),"a sculpted boss facing +x points its beak +x");
   const auto calm=buildChickenModel(chicken(phase),600,0);
   const auto sb=meshBounds(calm.parts[beak].mesh);
   require(sb.minZ>-2.f && near((sb.minX+sb.maxX)/2,0.f,0.01f),"a sculpted boss facing +z points its beak +z");
   auto zero=chicken(phase); zero.directionX=0; zero.directionZ=0;
   require(near(meshBounds(buildChickenModel(zero,600,0).parts[beak].mesh).minZ,sb.minZ),"a sculpted zero direction falls back to +z facing");
   auto nanb=chicken(phase); nanb.directionX=std::nanf(""); nanb.directionZ=std::nanf("");
   bool finite=true;
   for(const auto& part:buildChickenModel(nanb,600,0).parts) for(const auto& v:part.mesh.vertices) finite=finite && std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
   require(finite,"a sculpted NaN direction produces no NaN vertices");
  }
  // Legs: grounded on the floor, dangling while airborne.
  for(int phase=2;phase<=3;phase++) {
   const std::size_t leg=phase==2?20:14;
   const auto calm=buildChickenModel(chicken(phase),600,0);
   require(near(meshBounds(calm.parts[leg].mesh).minY,0.f,0.01f) && near(meshBounds(calm.parts[leg+1].mesh).minY,0.f,0.01f),"sculpted grounded legs stand on the floor");
   auto fly=chicken(phase); fly.height=1;
   require(near(meshBounds(buildChickenModel(fly,600,0).parts[leg].mesh).minY,.78f,0.01f),"sculpted airborne legs dangle from the body");
  }
  // Enrage: red eyes, darker body, hackle present.
  for(int phase=2;phase<=3;phase++) {
   const auto calm=buildChickenModel(chicken(phase),600,0);
   auto mad=chicken(phase); mad.enraged=true;
   const auto mp=buildChickenModel(mad,600,0);
   const std::size_t eye=phase==2?9:3, body=phase==2?6:0;
   require(near(mp.parts[eye].r,1.f) && near(calm.parts[eye].r,.03f),"sculpted enraged eyes are red, calm eyes are dark");
   require(mp.parts[body].r<calm.parts[body].r,"the sculpted enraged body is darker than the calm body");
  }
  // Hit flash: brightens, clamps, NaN reads as none; the eyes,
  // flames, stars, hackle, and health bar keep their colours.
  for(int phase=2;phase<=3;phase++) {
   const auto calm=buildChickenModel(chicken(phase),600,0);
   const std::size_t body=phase==2?6:0, eye=phase==2?9:3;
   const auto fullFlash=buildChickenModel(chicken(phase),600,0,1.f);
   require(fullFlash.parts[body].r>calm.parts[body].r && fullFlash.parts[body].g>calm.parts[body].g,"a full hit flash brightens the sculpted body");
   require(near(buildChickenModel(chicken(phase),600,0,5.f).parts[body].r,fullFlash.parts[body].r),"a flash above 1 clamps to 1");
   require(near(buildChickenModel(chicken(phase),600,0,-2.f).parts[body].r,calm.parts[body].r),"a negative flash clamps to 0");
   require(near(buildChickenModel(chicken(phase),600,0,std::nanf("")).parts[body].r,calm.parts[body].r),"a NaN flash reads as no flash");
   require(fullFlash.parts[eye].r==calm.parts[eye].r,"the eyes never flash-mix");
   require(fullFlash.parts.back().r==calm.parts.back().r,"the health bar never flash-mixes");
   if(phase==2) require(fullFlash.parts[0].r==calm.parts[0].r,"the flames never flash-mix");
   auto worst=chicken(phase); worst.enraged=true; worst.selfStunned=true;
   const auto wCalm=buildChickenModel(worst,600,0), wFlash=buildChickenModel(worst,600,0,1.f);
   const std::size_t hackle=phase==2?22:16;
   require(wFlash.parts[hackle].r==wCalm.parts[hackle].r,"the hackle never flash-mixes");
   require(wFlash.parts[hackle+1].r==wCalm.parts[hackle+1].r,"the stars never flash-mix");
  }
  // Health bar: half width at half health, last part.
  for(int phase=2;phase<=3;phase++) {
   const auto half=buildChickenModel(chicken(phase),300,0);
   require(near(meshBounds(half.parts.back().mesh).maxX-meshBounds(half.parts.back().mesh).minX,1.f,0.05f),"the sculpted health bar is half width at half health");
  }
 }
 // --- Phoenix flames: the Amaterasu shroud (Boss 2026-11-16) ---
 // The flames coat the body instead of orbiting it. One shared shroud
 // helper serves both builders, so the sculpted and legacy flame parts
 // are identical and the anime-to-legacy pop keeps the same flame look.
 // The damage ring is untouched: flameContact still tests the legacy
 // orbit, pinned byte-identical in amaterasu_flame_tests.cpp.
 {
  for(int ticks:{0,17,30,59}) {
   const auto m=buildChickenModel(chicken(2),600,ticks);
   const auto leg=buildLegacyChickenModel(chicken(2),600,ticks);
   for(int f=0;f<6;f++) {
    const auto& fp=m.parts[static_cast<std::size_t>(f)];
    const auto& lp=leg.parts[static_cast<std::size_t>(f)];
    require(fp.mesh.vertices.size()==72,"a flame part is two 36-vertex jagged tongues");
    require(fp.r==.05f && fp.g==.02f && fp.b==.06f && fp.roughness==.3f && fp.metalness==.2f && fp.textureSlot==-1,"a flame part keeps the near-black material");
    bool same=fp.mesh.vertices.size()==lp.mesh.vertices.size();
    for(std::size_t k=0;k<fp.mesh.vertices.size() && same;k++) {
     const auto& x=fp.mesh.vertices[k]; const auto& y=lp.mesh.vertices[k];
     same=x.x==y.x && x.y==y.y && x.z==y.z && x.nx==y.nx && x.ny==y.ny && x.nz==y.nz && x.u==y.u && x.v==y.v;
    }
    require(same && fp.r==lp.r && fp.g==lp.g && fp.b==lp.b,"the sculpted and legacy flame parts are identical");
    // Body-anchored: the bounds centre sits on the body flank (the
    // boss stands at z=-2), inside the body radius and off the orbit
    // ring (.85-.95).
    const auto fb=meshBounds(fp.mesh);
    const float cx=(fb.minX+fb.maxX)/2.f, cz=(fb.minZ+fb.maxZ)/2.f+2.f;
    const float cr=std::sqrt(cx*cx+cz*cz);
    require(cr>0.3f && cr<0.7f,"a flame part centre sits on the body flank, off the orbit ring");
    // The base keeps the exact legacy bob formula, no height term: the
    // flame bottom is the validator span floor (see models.h).
    const float expectY=1.1f+.35f*std::sin(static_cast<float>(ticks%40)*.157f+static_cast<float>(f))-0.17f;
    require(near(fb.minY,expectY),"a flame part base follows the legacy bob formula");
   }
  }
  // Flicker in place: the vertices move with the tick, but the part
  // centre stays on the body flank instead of travelling the ring.
  const auto t0=buildChickenModel(chicken(2),600,0), t30=buildChickenModel(chicken(2),600,30);
  require(!near(meshBounds(t0.parts[0].mesh).minX,meshBounds(t30.parts[0].mesh).minX,0.001f),"the flames move with the tick");
  const auto b0=meshBounds(t0.parts[0].mesh), b30=meshBounds(t30.parts[0].mesh);
  const float dcx=(b0.minX+b0.maxX)/2.f-(b30.minX+b30.maxX)/2.f, dcz=(b0.minZ+b0.maxZ)/2.f-(b30.minZ+b30.maxZ)/2.f;
  require(std::sqrt(dcx*dcx+dcz*dcz)<0.15f,"the flames flicker in place instead of orbiting");
 }
 // --- Fallback validation: accepts every real state, rejects corruption ---
 {
  for(int phase=2;phase<=3;phase++) {
   auto valid=[&](const Model& m) { return phase==2?goldenPhase2Valid(m):goldenPhase3Valid(m); };
   require(valid(buildChickenModel(chicken(phase),600,0)),"the calm sculpted model validates");
   auto worst=chicken(phase); worst.enraged=true; worst.selfStunned=true;
   require(valid(buildChickenModel(worst,600,0)),"the worst-case sculpted model validates");
   require(valid(buildChickenModel(chicken(phase),600,0,0.f,false)),"the entrance variant validates");
   require(!valid(Model{}),"an empty model fails validation");
   auto few=buildChickenModel(chicken(phase),600,0);
   few.parts.resize(phase==2?21:15);
   require(!valid(few),"a model with too few parts fails validation");
   auto many=buildChickenModel(chicken(phase),600,0);
   while(many.parts.size()<=static_cast<std::size_t>(kGoldenChickenPartBudget)) many.parts.push_back(many.parts[0]);
   require(!valid(many),"a model over the part budget fails validation");
   auto hollow=buildChickenModel(chicken(phase),600,0);
   hollow.parts[0].mesh.vertices.clear();
   require(!valid(hollow),"a model with an empty part fails validation");
   auto nanm=buildChickenModel(chicken(phase),600,0);
   nanm.parts[0].mesh.vertices[0].x=std::nanf("");
   require(!valid(nanm),"a model with a NaN vertex fails validation");
   auto tall=buildChickenModel(chicken(phase),600,0);
   for(auto& v:tall.parts[0].mesh.vertices) v.y+=100.f;
   require(!valid(tall),"a model with insane bounds fails validation");
   auto sunk=buildChickenModel(chicken(phase),600,0);
   const std::size_t leg=phase==2?20:14;
   for(auto& v:sunk.parts[leg].mesh.vertices) v.y-=1.f;
   require(!valid(sunk),"a model below the floor fails validation");
  }
 }
 // --- Vertex budget: the decided 4000-vertex boss budget ---
 {
  const auto calm2=buildChickenModel(chicken(2),600,0);
  require(modelVerts(calm2)==3780,"the calm sculpted phase-2 model is 3780 vertices (3744 + 36 for the G5 backing box)");
  const auto calm3=buildChickenModel(chicken(3),600,0);
  require(modelVerts(calm3)==3204,"the calm sculpted phase-3 model is 3204 vertices (3168 + 36 for the G5 backing box)");
  for(int phase=2;phase<=3;phase++) {
   auto worst=chicken(phase); worst.enraged=true; worst.selfStunned=true;
   require(modelVerts(buildChickenModel(worst,600,0))<=4000,"the worst-case sculpted model fits the 4000-vertex boss budget");
   const auto calm=buildChickenModel(chicken(phase),600,0);
   require(modelVerts(calm)>modelVerts(buildLegacyChickenModel(chicken(phase),600,0)),"the sculpt carries more geometry than the legacy model");
   for(const auto& part:calm.parts) require(part.mesh.vertices.size()<=4000,"every sculpted part fits the budget alone");
   require(modelVerts(calm)<65536,"the sculpted model is far below the cached-slot bound");
  }
 }
 // --- Silhouette shape: the phases differ in body line and masses ---
 {
  const auto p1=buildChickenModel(chicken(1),600,0);
  const auto p2=buildChickenModel(chicken(2),600,0);
  const auto p3=buildChickenModel(chicken(3),600,0);
  // Body lines: Phoenix narrowest, Poltriumph broadest.
  const float w1=meshBounds(p1.parts[0].mesh).maxX-meshBounds(p1.parts[0].mesh).minX;
  const float w2=meshBounds(p2.parts[6].mesh).maxX-meshBounds(p2.parts[6].mesh).minX;
  const float w3=meshBounds(p3.parts[0].mesh).maxX-meshBounds(p3.parts[0].mesh).minX;
  require(w2<w1 && w1<w3,"the phase body widths order Phoenix < Golden < Poltriumph");
  require(near(w3,1.64f,0.02f),"the Poltriumph body spans the 1.64 footprint");
  // Poltriumph hangs lower than the Golden body: the lower stance.
  require(meshBounds(p3.parts[0].mesh).minY<meshBounds(p1.parts[0].mesh).minY,"the Poltriumph body hangs lower than the Golden body");
  require(near(meshBounds(p3.parts[0].mesh).minY,0.20f,0.01f),"the Poltriumph body bottom sits at 0.20");
  // Tails: the Phoenix plume rises highest, the Poltriumph fan
  // stays low and spreads wide.
  const float t1=meshBounds(p1.parts[6].mesh).maxY;
  const float t2=meshBounds(p2.parts[12].mesh).maxY;
  const float t3=meshBounds(p3.parts[6].mesh).maxY;
  require(t2>t1 && t1>t3,"the tail tops order Phoenix > Golden > Poltriumph");
  const float tw3=meshBounds(p3.parts[6].mesh).maxX-meshBounds(p3.parts[6].mesh).minX;
  require(tw3>0.6f,"the Poltriumph tail fan spreads wide");
  // Beaks: the Phoenix beak is longest, the Poltriumph beak widest.
  const float b1d=meshBounds(p1.parts[2].mesh).maxZ-meshBounds(p1.parts[2].mesh).minZ;
  const float b2d=meshBounds(p2.parts[8].mesh).maxZ-meshBounds(p2.parts[8].mesh).minZ;
  const float b1w=meshBounds(p1.parts[2].mesh).maxX-meshBounds(p1.parts[2].mesh).minX;
  const float b3w=meshBounds(p3.parts[2].mesh).maxX-meshBounds(p3.parts[2].mesh).minX;
  require(b2d>b1d,"the Phoenix beak is longer than the Golden beak");
  require(b3w>b1w,"the Poltriumph beak is wider than the Golden beak");
  // No two phases share a body, crest, or tail mesh.
  require(!modelIdentical(p1,p2) && !modelIdentical(p1,p3) && !modelIdentical(p2,p3),"no two phases share a model");
 }
 // --- Telegraph clearance: floor rings and discs stay unobstructed ---
 {
  for(int phase=2;phase<=3;phase++) for(int combo=0;combo<4;combo++) {
   auto b=chicken(phase); b.enraged=(combo&1)!=0; b.selfStunned=(combo&2)!=0;
   const auto m=buildChickenModel(b,600,0);
   const auto leg=buildLegacyChickenModel(b,600,0);
   float floorR=0.f, lowR=0.f, minY=1e9f, maxR=0.f, legMaxR=0.f;
   for(const auto& part:m.parts) for(const auto& v:part.mesh.vertices) {
    minY=std::min(minY,v.y);
    const float r=std::sqrt(v.x*v.x+(v.z+2.f)*(v.z+2.f));
    maxR=std::max(maxR,r);
    if(v.y<0.25f) floorR=std::max(floorR,r);
    if(v.y<0.5f) lowR=std::max(lowR,r);
   }
   for(const auto& part:leg.parts) for(const auto& v:part.mesh.vertices)
    legMaxR=std::max(legMaxR,static_cast<float>(std::sqrt(v.x*v.x+(v.z+2.f)*(v.z+2.f))));
   require(minY>=-0.01f,"no sculpted vertex goes below the floor");
   require(floorR<0.6f,"only the legs intrude at floor-ring height");
   require(lowR<0.6f,"the low footprint stays inside the innermost telegraph ring");
   require(maxR<=legMaxR+0.1f,"the sculpted reach stays near the legacy reach");
  }
  for(int phase=2;phase<=3;phase++) {
   const auto calm=buildChickenModel(chicken(phase),600,0);
   const auto leg=buildLegacyChickenModel(chicken(phase),600,0);
   require(modelBounds(calm).maxY<=modelBounds(leg).maxY+0.01f,"nothing sculpted rises above the legacy model top");
  }
 }
 // --- Entrance single-model: the cinematic draws the fight model ---
 {
  for(int phase=2;phase<=3;phase++) {
   const auto fight=buildChickenModel(chicken(phase),600,0);
   const auto entrance=buildChickenModel(chicken(phase),600,0,0.f,false);
   require(entrance.parts.size()+2==fight.parts.size(),"the entrance variant is the fight model minus two parts (G5 backing + fill)");
   bool shared=true;
   for(std::size_t i=0;i<entrance.parts.size() && shared;i++) {
    if(entrance.parts[i].mesh.vertices.size()!=fight.parts[i].mesh.vertices.size()) shared=false;
    for(std::size_t k=0;k<entrance.parts[i].mesh.vertices.size() && shared;k++) {
     const auto& x=entrance.parts[i].mesh.vertices[k]; const auto& y=fight.parts[i].mesh.vertices[k];
     shared=shared && x.x==y.x && x.y==y.y && x.z==y.z;
    }
    shared=shared && entrance.parts[i].r==fight.parts[i].r && entrance.parts[i].g==fight.parts[i].g && entrance.parts[i].b==fight.parts[i].b;
   }
   require(shared,"every shared entrance part is identical to the fight model");
   const auto& bar=fight.parts[fight.parts.size()-1];
   require(near(bar.roughness,.85f) && bar.textureSlot==-1,"the dropped part is the flat health bar");
   const auto direct=phase==2?buildAnimePhoenixModel(chicken(2),600,0,0.f,false):buildAnimePoltriumphModel(chicken(3),600,0,0.f,false);
   require(modelIdentical(entrance,direct),"the entrance variant comes from the same builder as the fight model");
  }
 }
 std::cout<<checks<<" golden phases checks passed\n";
 return 0;
}
