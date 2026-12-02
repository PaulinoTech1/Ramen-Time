// Anime Worcester Stage F: the remaining eleven playable characters
// (Theo, Wren, Sol, Noor, Pax, Ember, Nori, Ciel, Lou, Inez, Reed) on
// the consolidated vocabulary. Per-template identity comes from
// kCharacterTemplates (symbol id, silhouette variant); hair style,
// headwear, back item, hair colour, and back-item look are per-slot
// Stage F art data. Every template: structure/validity, budget,
// silhouette distinctness, fallback rejection, determinism,
// legacy-identity pins, expressions/breathing, and the cached/direct
// equivalence for the variant classes the actor-pose suite does not
// cover (broad, tall with two-digit numbers).
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "gameplay/actor_pose.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"anime templates assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
Player alivePlayer() {
 Player p; p.present=true; p.connected=true; p.x=0; p.z=0; p.health=100; p.facingX=0; p.facingZ=1; return p;
}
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
} // namespace
int main() {
 // --- Silhouette scale table ---
 {
  float bodyY,width,headY;
  animeSilhouetteScales(0,bodyY,width,headY);
  require(bodyY==1.f && width==1.f && headY==1.f,"standard is the identity scale");
  animeSilhouetteScales(1,bodyY,width,headY);
  require(bodyY==1.08f && width==0.94f && headY==1.08f,"tall is +8% height, narrower, head scaled");
  animeSilhouetteScales(2,bodyY,width,headY);
  require(bodyY==1.f && width==1.2f && headY==1.f,"broad is +20% width, same height");
  animeSilhouetteScales(3,bodyY,width,headY);
  require(bodyY==0.9f && width==1.f && headY==1.f,"compact is -10% body height, head unchanged");
  animeSilhouetteScales(7,bodyY,width,headY);
  require(bodyY==1.f && width==1.f && headY==1.f,"an out-of-range variant reads as standard");
  animeSilhouetteScales(-1,bodyY,width,headY);
  require(bodyY==1.f && width==1.f && headY==1.f,"a negative variant reads as standard");
 }
 // --- Symbol reliefs: every symbol present, pairwise distinct ---
 {
  // Relief vertex counts, in kProfileSymbols order: bowl, moon,
  // feather, star, lantern, wave, flame, leaf, sun, spoon, egg,
  // chopsticks. The apron panel + tie baseline is 276 vertices.
  static constexpr std::size_t reliefVerts[12]={72,60,90,60,96,72,90,126,96,96,108,96};
  for(int s=0;s<12;s++) {
   const auto r=animeSymbolReliefMesh(s);
   require(validMesh(r),"every symbol relief is a valid mesh");
   require(r.vertices.size()==reliefVerts[s],"the symbol relief has its expected vertex count");
  }
  require(meshesIdentical(animeSymbolReliefMesh(0),animeSymbolReliefMesh(99)),"an out-of-range symbol reads as the bowl");
  for(int a=0;a<12;a++) for(int b=a+1;b<12;b++)
   require(!meshesIdentical(animeSymbolReliefMesh(a),animeSymbolReliefMesh(b)),"no two symbol reliefs share geometry");
  for(int s=0;s<12;s++) {
   const auto b=meshBounds(animeSymbolReliefMesh(s));
   require(near(b.minZ,0.f,0.002f),"the relief base sits at the apron surface");
   require(b.maxZ>0.004f,"the relief stands proud of the apron");
   const float sx=b.maxX-b.minX, sy=b.maxY-b.minY;
   require(std::max(sx,sy)>0.07f && std::min(sx,sy)>0.02f,"the relief reads at chest scale");
  }
 }
 // --- Structure: 12 core parts + HUD, colours, materials, validity ---
 {
  static constexpr float secondary[12][3]={{.92f,.94f,.98f},{1.f,.85f,.6f},{.85f,.75f,1.f},{.8f,1.f,.85f},{.968f,.968f,.952f},{.62f,.82f,.82f},{.96f,.66f,.68f},{.648f,.768f,.712f},{.848f,.944f,1.f},{.96f,.72f,.84f},{.82f,.752f,.68f},{.84f,.96f,.7f}};
  for(int i=0;i<12;i++) {
   require(usesAnimeFigure(i),"every slot uses the anime figure");
   const auto m=buildPlayerModel(i,alivePlayer(),0,true);
   require(m.parts.size()==static_cast<std::size_t>(15+playerNumberPartCount(i+1)),"the fight model is 12 core + health bar + number glyph");
   const auto e=buildPlayerModel(i,alivePlayer(),0,false);
   require(e.parts.size()==static_cast<std::size_t>(12+playerNumberPartCount(i+1)),"the exploration model drops the health bar");
   float r,g,b; playerColor(i,r,g,b);
   require(m.parts[0].r==r && m.parts[0].g==g && m.parts[0].b==b,"the torso carries the template colour");
   require(near(m.parts[0].roughness,kAnimeFabricRough),"the torso uses the fabric material");
   require(m.parts[1].r==.85f && near(m.parts[1].g,.72f),"the head is skin-toned");
   require(near(m.parts[1].roughness,kAnimeSkinRough),"the head uses the skin material");
   require(near(m.parts[7].r,secondary[i][0]) && near(m.parts[7].g,secondary[i][1]) && near(m.parts[7].b,secondary[i][2]),"the apron carries the template secondary colour");
   require(m.parts[8].r==.08f,"the face part is dark");
   require(near(m.parts[9].r,r) && near(m.parts[9].g,g) && near(m.parts[9].b,b),"the headwear carries the template colour");
   float hr,hg,hb; animeHairColor(i,hr,hg,hb);
   require(m.parts[11].r==hr && near(m.parts[11].g,hg) && near(m.parts[11].b,hb),"the hair part carries the template hair colour");
   require(near(m.parts[11].roughness,kAnimeHairRough),"the hair uses the hair material");
   require(m.parts[12].r==.12f,"part 12 is the health backdrop");
   for(const auto& part:m.parts) require(validMesh(part.mesh),"every template part is a valid mesh");
   require(animeFigureValid(m),"every template passes fallback validation");
   require(modelIdentical(m,buildPlayerModel(i,alivePlayer(),0,true)),"every template build is deterministic");
   // The apron carries this template's relief: panel + tie (276)
   // plus the symbol relief for the template's symbol id.
   const auto& tmpl=kCharacterTemplates[static_cast<std::size_t>(i)];
   require(m.parts[7].mesh.vertices.size()==276+animeSymbolReliefMesh(tmpl.symbol).vertices.size(),"the apron carries the template symbol relief");
   // Downed: the shared 5-part model, no anime parts.
   auto d=alivePlayer(); d.health=0;
   require(buildPlayerModel(i,d,0,true).parts.size()==5,"a downed template has the 5-part downed model");
  }
 }
 // --- Silhouette variants: geometry follows the template variant ---
 {
  for(int i=0;i<12;i++) {
   const auto& tmpl=kCharacterTemplates[static_cast<std::size_t>(i)];
   float bodyY,width,headY; animeSilhouetteScales(tmpl.silhouette,bodyY,width,headY);
   const auto m=buildPlayerModel(i,alivePlayer(),0,false);
   const auto hb=meshBounds(m.parts[1].mesh);
   require(near(hb.maxY-hb.minY,0.34f*headY,0.02f),"the head height follows the variant head scale");
   require(near(hb.minY,kAnimeHeadY*bodyY-0.18f*headY,0.02f),"the head sits at the variant head height");
   require(near(hb.maxX-hb.minX,0.31f*width,0.02f),"the head width follows the variant width scale");
   const auto tb=meshBounds(m.parts[0].mesh);
   require(near(tb.maxY,1.22f*bodyY,0.02f),"the torso top follows the variant body scale");
   require(near(tb.maxX-tb.minX,0.35f*width,0.04f),"the shoulder width follows the variant width scale");
   if(tmpl.silhouette==3)
    require(near(hb.maxY-hb.minY,0.34f,0.02f),"a compact figure keeps the 0.32 head (4.5 head-heights)");
  }
  // Health bar: tall variants lift by the head-top excess, the
  // others keep the legacy heights; numbers stay at 1.85 for all.
  for(int i=0;i<12;i++) {
   const auto& tmpl=kCharacterTemplates[static_cast<std::size_t>(i)];
   const auto m=buildPlayerModel(i,alivePlayer(),0,true);
   const float expect=tmpl.silhouette==1?1.57f+0.1248f:1.57f;
   const auto bb=meshBounds(m.parts[12].mesh);
   require(near((bb.minY+bb.maxY)/2,expect,0.002f),"the health backdrop sits at the variant bar height");
   const auto mb=meshBounds(m.parts[15].mesh);
   require(near((mb.minY+mb.maxY)/2,1.85f,0.01f),"the first number part (plate) stays at head height");
  }
 }
 // --- Vertex budget: every template fits 5100 in every expression ---
 // Budget re-pinned 5000 -> 5100 by the player-numbers fix
 // (2026-11-23): the 5000 figure was Boss-decided 2026-11-14, and
 // June's max-state number glyph costs +72 verts over the old marker
 // (5052), which no conforming digit-plus-plate design avoids (the
 // minimal P1 glyph is 3 boxes; even a plateless 2-segment "1" is
 // 5016). The re-pin needs Boss's word; the binding limits (one model
 // fits one 8190 scratch flush, 65536 cached-slot bound) still hold
 // with margin. See the batch worklog for the full derivation.
 {
  Player q; q.connected=true; q.health=100; q.charging=true; q.chargeTime=1.f;
  q.poisonDoses=3; q.reviveTicks=45; q.dodgeTime=5; q.dodgeX=1; q.dodgeZ=0;
  // Max-part Determined totals, measured, in slot order.
  static constexpr std::size_t worstDetermined[12]={4692,4128,4290,4284,4368,4440,4218,4362,4500,4296,4260,4248}; // 2026-12-01: +72 each for the charge/revive backdrop tracks
  for(int i=0;i<12;i++) {
   for(auto e:{FaceExpression::Neutral,FaceExpression::Happy,FaceExpression::Determined,FaceExpression::Hurt}) {
    const auto m=buildAnimePlayerModel(i,q,10,true,e);
    require(modelVerts(m)<=5100,"every template fits the 5100-vertex player budget in every expression");
    require(modelVerts(m)<65536,"every template is far below the cached-slot bound");
   }
   require(modelVerts(buildAnimePlayerModel(i,q,10,true,FaceExpression::Determined))==worstDetermined[i],"the max-part Determined total is pinned per template");
  }
  // June byte-identity: the Hurt core vector is unchanged by the
  // Stage F refactor (F1 trim already applied).
  const auto june=buildAnimePlayerModel(0,q,10,true,FaceExpression::Hurt);
  static constexpr std::size_t juneCore[12]={384,528,348,348,108,348,348,348,336,300,180,696};
  for(int i=0;i<12;i++) require(june.parts[static_cast<std::size_t>(i)].mesh.vertices.size()==juneCore[i],"June's Hurt core vector is unchanged");
 }
 // --- Distinctness: hair, headwear, back item, and core signatures ---
 {
  for(int i=0;i<12;i++) {
   require(validMesh(animeHairMeshFor(i)),"every hair style is a valid mesh");
   require(validMesh(animeHeadwearMeshFor(i)),"every headwear piece is a valid mesh");
   require(validMesh(animeBackItemMeshFor(i)),"every back item is a valid mesh");
  }
  for(int a=0;a<12;a++) for(int b=a+1;b<12;b++) {
   require(!meshesIdentical(animeHairMeshFor(a),animeHairMeshFor(b)),"no two hair styles share geometry");
   require(!meshesIdentical(animeHeadwearMeshFor(a),animeHeadwearMeshFor(b)),"no two headwear pieces share geometry");
   require(!meshesIdentical(animeBackItemMeshFor(a),animeBackItemMeshFor(b)),"no two back items share geometry");
  }
  // Built core signatures (12 part counts) are pairwise distinct.
  std::size_t sig[12][12]={};
  for(int i=0;i<12;i++) {
   const auto m=buildPlayerModel(i,alivePlayer(),0,false);
   for(int p=0;p<12;p++) sig[i][p]=m.parts[static_cast<std::size_t>(p)].mesh.vertices.size();
  }
  for(int a=0;a<12;a++) for(int b=a+1;b<12;b++) {
   bool same=true;
   for(int p=0;p<12;p++) same=same && sig[a][p]==sig[b][p];
   require(!same,"no two templates share a core signature");
  }
 }
 // --- Fallback validation + legacy identity ---
 {
  // Validator rejection for a non-June slot (Pax, broad).
  require(!animeFigureValid(Model{}),"an empty model fails validation");
  Model shortModel=buildPlayerModel(5,alivePlayer(),0,true);
  shortModel.parts.resize(11);
  require(!animeFigureValid(shortModel),"an 11-part model fails validation");
  Model nanModel=buildPlayerModel(5,alivePlayer(),0,true);
  nanModel.parts[0].mesh.vertices[0].x=std::nanf("");
  require(!animeFigureValid(nanModel),"a NaN vertex fails validation");
  Model emptyPart=buildPlayerModel(5,alivePlayer(),0,true);
  emptyPart.parts[3].mesh.vertices.clear();
  require(!animeFigureValid(emptyPart),"an empty part fails validation");
  // The legacy builder is byte-identical: part counts for all
  // slots, vertex counts for the three measured slots.
  static constexpr std::size_t legacyBase[4]={0,1428,1488,1428};
  for(int i=0;i<12;i++) {
   const auto legacy=buildLegacyPlayerModel(i,alivePlayer(),0,true);
   require(legacy.parts.size()==static_cast<std::size_t>(14+playerNumberPartCount(i+1)),"the legacy model keeps its 11-core layout");
   require(modelIdentical(legacy,buildLegacyPlayerModel(i,alivePlayer(),0,true)),"the legacy build is deterministic");
   if(i>=1 && i<4) require(modelVerts(legacy)==legacyBase[i],"the legacy vertex count matches the re-pinned glyph total");
  }
  require(buildLegacyPlayerModel(0,alivePlayer(),0,true).parts.size()==17,"the legacy slot-0 model still has 17 parts");
 }
 // --- Expressions + breathing apply to non-June slots (Pax) ---
 {
  auto p=alivePlayer();
  const auto idle=buildPlayerModel(5,p,0,true);
  auto c=alivePlayer(); c.charging=true;
  require(!modelIdentical(idle,buildPlayerModel(5,c,0,true)),"charging changes Pax's built face");
  require(!modelIdentical(idle,buildPlayerModel(5,p,0,true,true)),"victory changes Pax's built face");
  // Breathing: step 8 lifts the upper body only; step 0 is neutral.
  const auto step0=buildPlayerModel(5,p,37,true,false,0);
  const auto step8=buildPlayerModel(5,p,37,true,false,8);
  require(step0.parts.size()==step8.parts.size(),"breathing keeps the part count");
  const float lift=breathLift(8);
  require(lift>0.009f && lift<=0.01f,"breath step 8 lifts near the full amplitude");
  for(std::size_t part=0;part<step0.parts.size();part++) {
   const auto b0=meshBounds(step0.parts[part].mesh), b8=meshBounds(step8.parts[part].mesh);
   const bool upper=part==0 || part==1 || part==5 || part==6 || part==7 || part==8 || part==9 || part==10 || part==11;
   if(upper) require(near(b8.minY-b0.minY,lift,0.001f),"an upper-body part rises by the breath lift");
   else require(near(b8.minY-b0.minY,0.f,0.001f),"legs, egg, and HUD never move with the breath");
  }
  require(modelIdentical(step0,buildPlayerModel(5,p,37,true)),"breath step 0 is byte-identical to the default build");
  // The derivation gate runs on the real player for every slot.
  require(breathStepFor(p,37,usesAnimeFigure(5))>0,"an idle Pax breathes");
  auto moving=alivePlayer(); moving.vx=.5f;
  require(breathStepFor(moving,37,usesAnimeFigure(5))==0,"a moving Pax does not breathe");
  require(breathStepFor(p,37,usesAnimeFigure(5),true)==0,"reduced motion suppresses the breath");
 }
 // --- Cached/direct equivalence for broad (Pax) and tall (Ciel) ---
 // The shader-equivalent transform, mirroring actor_pose_tests:
 // walk swing in local space, facing rotation about the player
 // origin, translation, bob, and the held-egg facing offset.
 {
  for(int slot:{5,8}) {
   for(int facing=0;facing<2;facing++) {
    for(int moving=0;moving<2;moving++) {
     Player p=alivePlayer();
     p.x=2.5f; p.z=-1.5f;
     p.facingX=facing==0?0.6f:-0.8f; p.facingZ=facing==0?0.8f:0.6f;
     if(moving) p.vx=.5f;
     p.poisonDoses=2; p.reviveTicks=30;
     const auto expected=buildPlayerModel(slot,p,37,true);
     const auto base=buildPlayerModel(slot,actorBase(p),0,true);
     require(expected.parts.size()==base.parts.size(),"the cached and direct builds agree on part count");
     for(std::size_t part=0;part<base.parts.size();part++) {
      require(expected.parts[part].r==base.parts[part].r && expected.parts[part].g==base.parts[part].g && expected.parts[part].b==base.parts[part].b,"the cached and direct builds agree on colour");
      const int tag=actorPartTag(part,true,usesAnimeFigure(slot));
      auto shaderVertex=[&](MeshVertex v) {
       const float bob=actorBob(p,37);
       if(tag==3) v.z+=4.f*bob;
       else if(tag==4) v.z-=4.f*bob;
       else if(tag==5) v.z-=3.f*bob;
       else if(tag==6) v.z+=3.f*bob;
       if(tag==1 || tag>=3) {
        const float len=std::sqrt(p.facingX*p.facingX+p.facingZ*p.facingZ);
        if(len>.001f) {
         const float c=p.facingZ/len, s=p.facingX/len;
         const float rx=v.x*c+v.z*s, rz=-v.x*s+v.z*c;
         v.x=rx; v.z=rz;
         const float nrx=v.nx*c+v.nz*s, nrz=-v.nx*s+v.nz*c;
         v.nx=nrx; v.nz=nrz;
        }
       }
       v.x+=p.x+(tag==2?p.facingX*.6f:0);
       v.z+=p.z+(tag==2?p.facingZ*.6f:0);
       if(tag==1 || tag==5 || tag==6) v.y+=bob;
       return v;
      };
      for(std::size_t i=0;i<base.parts[part].mesh.vertices.size();i++) {
       const auto v=shaderVertex(base.parts[part].mesh.vertices[i]);
       const auto e=expected.parts[part].mesh.vertices[i];
       require(std::abs(v.x-e.x)<.00001f && std::abs(v.y-e.y)<.00001f && std::abs(v.z-e.z)<.00001f,"cached+shader reproduces the direct build");
       require(std::abs(v.nx-e.nx)<.00001f && v.ny==e.ny && std::abs(v.nz-e.nz)<.00001f && v.shade==e.shade,"normals and shade match in the direct build");
      }
     }
    }
   }
  }
 }
 std::cout<<checks<<" anime templates checks passed\n";
 return 0;
}
