// Anime Worcester Stage E: idle breathing on the anime-figure path, and
// the Stage E shared-vocabulary consolidation. On the resident path
// breathing rides its own shader uniform (upper-body y on tags 1, 5,
// 6 only), never the cache key and never actor.z: the Stage B verdict
// stands (actor.z drives both bob and limb swing, so folding the lift
// into it would swing the legs). The derivation is
// quantized (15 ticks per step, 16 steps over a 240-tick breath),
// the builder lifts only the upper-body parts through the existing
// yOff channel, and step 0 is exactly neutral. Legacy figures never
// see the step. The consolidation pins: the shared modelPartsValid
// helper accepts every shipped sculpted model and rejects every
// corruption class the three validators pinned.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>
#include "gameplay/actor_pose.h"
#include "gameplay/scenes/market_showcase.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"anime breathing assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
Player alivePlayer() {
 Player p; p.present=true; p.connected=true; p.x=0; p.z=0; p.health=100; p.facingX=0; p.facingZ=1; return p;
}
GoldenChicken chicken(int phase=1) { GoldenChicken b; b.phase=phase; return b; }
std::size_t modelVerts(const Model& m) { std::size_t t=0; for(const auto& p:m.parts) t+=p.mesh.vertices.size(); return t; }
bool meshIdentical(const Mesh& a,const Mesh& b) {
 if(a.vertices.size()!=b.vertices.size()) return false;
 for(std::size_t k=0;k<a.vertices.size();k++) {
  const auto& x=a.vertices[k]; const auto& y=b.vertices[k];
  if(x.x!=y.x || x.y!=y.y || x.z!=y.z || x.nx!=y.nx || x.ny!=y.ny || x.nz!=y.nz || x.u!=y.u || x.v!=y.v || x.shade!=y.shade) return false;
 }
 return true;
}
bool modelIdentical(const Model& a,const Model& b) {
 if(a.parts.size()!=b.parts.size()) return false;
 for(std::size_t i=0;i<a.parts.size();i++) {
  if(!meshIdentical(a.parts[i].mesh,b.parts[i].mesh)) return false;
  if(a.parts[i].r!=b.parts[i].r || a.parts[i].g!=b.parts[i].g || a.parts[i].b!=b.parts[i].b) return false;
 }
 return true;
}
float centreY(const Mesh& m) {
 float s=0.f; for(const auto& v:m.vertices) s+=v.y;
 return m.vertices.empty()?0.f:s/static_cast<float>(m.vertices.size());
}
} // namespace
int main() {
 // --- Derivation: the gate ---
 {
  const Player idle=alivePlayer();
  require(breathStepFor(idle,0,true)==0,"step 0 at tick 0");
  require(breathStepFor(idle,8,true)==0,"step 0 inside the first quantum");
  require(breathStepFor(idle,14,true)==0,"step 0 at the last tick of the first quantum");
  require(breathStepFor(idle,15,true)==1,"step 1 at tick 15");
  require(breathStepFor(idle,30,true)==2,"step 2 at tick 30");
  require(breathStepFor(idle,120,true)==8,"step 8 at mid-breath");
  require(breathStepFor(idle,239,true)==15,"step 15 at the last tick of the cycle");
  require(breathStepFor(idle,240,true)==0,"the breath wraps at 240 ticks");
  require(breathStepFor(idle,255,true)==1,"the breath advances after the wrap");
  require(breathStepFor(idle,480,true)==0,"the breath wraps every cycle");
  require(breathStepFor(idle,-1,true)==15,"a negative tick normalizes into the cycle");
  require(breathStepFor(idle,-240,true)==0,"a negative full cycle lands on step 0");
  require(breathStepFor(idle,37,true)==breathStepFor(idle,37,true),"the derivation is deterministic");
  Player moving=idle; moving.vx=0.1f;
  require(breathStepFor(moving,120,true)==0,"moving suppresses the breath");
  Player strafing=idle; strafing.vz=-0.1f;
  require(breathStepFor(strafing,120,true)==0,"strafing suppresses the breath");
  Player charging=idle; charging.charging=true; charging.chargeTime=0.5f;
  require(breathStepFor(charging,120,true)==0,"charging suppresses the breath");
  Player dodging=idle; dodging.dodgeTime=5.f;
  require(breathStepFor(dodging,120,true)==0,"dodging suppresses the breath");
  Player downed=idle; downed.health=0;
  require(breathStepFor(downed,120,true)==0,"a downed player does not breathe");
  require(breathStepFor(idle,120,false)==0,"a legacy slot never breathes");
  require(breathStepFor(idle,120,true,true)==0,"reduced motion suppresses the breath");
  Player hurt=idle; hurt.health=20;
  require(breathStepFor(hurt,120,true)==8,"low health still breathes (the Hurt face is separate)");
  Player remote=idle; remote.connected=false;
  require(breathStepFor(remote,120,true)==8,"a disconnected June still breathes");
  for(int t=0;t<480;t++) {
   const int s=breathStepFor(idle,t,true);
   require(s>=0 && s<kBreathSteps,"every tick maps to a valid step");
  }
 }
 // --- Lift: the deformation amount ---
 {
  require(breathLift(0)==0.f,"step 0 lifts exactly nothing");
  require(near(breathLift(8),kBreathLift,0.000001f),"step 8 lifts the full amplitude");
  require(near(breathLift(4),kBreathLift*0.5f,0.000001f),"step 4 lifts half amplitude");
  require(near(breathLift(12),kBreathLift*0.5f,0.000001f),"step 12 lifts half amplitude");
  require(breathLift(4)==breathLift(12),"the breath is symmetric about the peak");
  require(breathLift(-1)==0.f,"a negative step reads as no lift");
  require(breathLift(16)==0.f,"a step past the cycle reads as no lift");
  require(breathLift(99)==0.f,"a wild step reads as no lift");
  float prev=-1.f;
  for(int s=0;s<=8;s++) { require(breathLift(s)>=prev,"the lift rises monotonically to the peak"); prev=breathLift(s); }
  for(int s=8;s<16;s++) { require(breathLift(s)>=breathLift(s+1),"the lift falls monotonically after the peak"); }
  for(int s=0;s<16;s++) require(breathLift(s)>=0.f && breathLift(s)<=kBreathLift,"every step lifts within amplitude");
 }
 // --- Builder: step 0 is byte-identical, counts never move ---
 {
  const Player p=alivePlayer();
  const auto base=buildPlayerModel(0,p,0,true);
  const auto stepped=buildPlayerModel(0,p,0,true,false,0);
  require(modelIdentical(base,stepped),"an explicit step 0 is byte-identical to the default build");
  const std::size_t verts=modelVerts(base);
  require(verts==modelVerts(buildPlayerModel(0,p,37,true,false,8)),"vertex count is identical at peak breath");
  for(int s=0;s<16;s++) {
   const auto m=buildPlayerModel(0,p,0,true,false,s);
   require(modelVerts(m)==verts,"vertex count never changes across breath steps");
   require(m.parts.size()==base.parts.size(),"part count never changes across breath steps");
   require(animeFigureValid(m),"every breath step validates");
   for(const auto& part:m.parts) require(validMesh(part.mesh),"every breath-step part is a valid mesh");
   require(modelIdentical(m,buildPlayerModel(0,p,0,true,false,s)),"each breath step builds deterministically");
  }
 }
 // --- Builder: only the upper body moves, by exactly the lift ---
 {
  const Player p=alivePlayer();
  const auto still=buildPlayerModel(0,p,0,true,false,0);
  const auto peak=buildPlayerModel(0,p,0,true,false,8);
  // Legs (2,3), egg (4), health (12,13), number glyph (14,15,16) never move.
  for(std::size_t part:{2u,3u,4u,12u,13u,14u,15u,16u})
   require(meshIdentical(still.parts[part].mesh,peak.parts[part].mesh),"grounded and HUD parts never move with the breath");
  // Upper parts (0,1,5,6,7,8,9,10,11) shift up by exactly the lift, x/z/normals untouched.
  for(std::size_t part:{0u,1u,5u,6u,7u,8u,9u,10u,11u}) {
   const auto& a=still.parts[part].mesh; const auto& b=peak.parts[part].mesh;
   require(a.vertices.size()==b.vertices.size(),"upper parts keep their vertices");
   for(std::size_t k=0;k<a.vertices.size();k++) {
    const auto& x=a.vertices[k]; const auto& y=b.vertices[k];
    require(x.x==y.x && x.z==y.z,"breathing never moves a vertex in x or z");
    require(x.nx==y.nx && x.ny==y.ny && x.nz==y.nz,"breathing never changes a normal");
    require(near(y.y-x.y,kBreathLift,0.00001f),"upper vertices rise by exactly the lift");
   }
  }
  // The torso centre follows the breath curve: rises to the peak, falls back.
  float prevY=centreY(still.parts[0].mesh);
  for(int s=1;s<=8;s++) {
   const float y=centreY(buildPlayerModel(0,p,0,true,false,s).parts[0].mesh);
   require(y>prevY,"the torso centre rises to the peak");
   prevY=y;
  }
  for(int s=9;s<16;s++) {
   const float y=centreY(buildPlayerModel(0,p,0,true,false,s).parts[0].mesh);
   require(y<prevY,"the torso centre falls after the peak");
   prevY=y;
  }
  require(near(centreY(buildPlayerModel(0,p,0,true,false,15).parts[0].mesh)-centreY(still.parts[0].mesh),breathLift(15),0.00001f),"step 15 sits one lift-step above neutral");
  // No-health-bar layout breathes the same way (15 parts: 12 core + the 3-part "1" glyph).
  const auto noHud0=buildPlayerModel(0,p,0,false,false,0);
  const auto noHud8=buildPlayerModel(0,p,0,false,false,8);
  require(noHud0.parts.size()==15 && noHud8.parts.size()==15,"the no-HUD layout keeps 15 parts");
  require(meshIdentical(noHud0.parts[2].mesh,noHud8.parts[2].mesh),"legs stay grounded without the HUD too");
  require(centreY(noHud8.parts[0].mesh)>centreY(noHud0.parts[0].mesh),"the torso breathes without the HUD too");
 }
 // --- Legacy identity: the step never reaches a legacy figure ---
 // Stage F: every living slot breathes through the dispatcher, so
 // the legacy builder is called directly here; it takes no step
 // parameter, so a legacy figure cannot breathe by construction.
 {
  const Player p=alivePlayer();
  for(int i=0;i<12;i++)
   require(modelIdentical(buildLegacyPlayerModel(i,p,0,true),buildLegacyPlayerModel(i,p,0,true)),"a legacy figure build is deterministic");
  Player downed=alivePlayer(); downed.health=0;
  require(modelIdentical(buildPlayerModel(0,downed,0,true,false,0),buildPlayerModel(0,downed,0,true,false,8)),"a downed June ignores the breath step");
  Player moving=alivePlayer(); moving.vx=0.5f;
  require(modelIdentical(buildPlayerModel(0,moving,37,true,false,0),buildPlayerModel(0,moving,37,true,false,0)),"a moving build is deterministic");
 }
 // --- Cache key: the step never rebuilds (resident breath uniform) ---
 {
  const Player p=alivePlayer();
  const auto key=actorKey(p,true);
  require(key.size()==12,"ActorKey carries 12 floats");
  require(key[11]==0.f,"element 11 stays neutral");
  require(actorKey(p,true,false,0)==actorKey(p,true),"an explicit step 0 equals the default key");
  require(actorKey(p,true,false,8)==actorKey(p,true,false,0),"the breath step leaves the key unchanged, so the cache never rebuilds for breathing");
  require(actorKey(p,true,false,8)[11]==0.f,"the step no longer rides element 11");
  Player moved=p; moved.x+=3.f; moved.z-=2.f; moved.facingX=-1.f; moved.vx+=0.1f;
  require(actorKey(p,true,false,8)==actorKey(moved,true,false,8),"position, facing, and velocity still do not change the key");
  require(actorKey(p,false,false,8)!=actorKey(p,true,false,8),"showHealth still changes the key");
  require(actorKey(p,true,true,8)!=actorKey(p,true,false,8),"the victory flag still changes the key");
 }
 // --- Cached/direct equivalence WITH breathing (the resident path) ---
 // The resident build (actorBase, breath step 0, full-width bars)
 // plus the shader-equivalent transform must reproduce the direct
 // build at every breath step: the lift enters only as the breath
 // uniform's upper-body y, and actor.z (walk bob, 0 for this idle
 // player) never carries it, so the legs cannot swing. Mirrors
 // actor_pose_tests' shaderVertex.
 {
  for(int step=0;step<16;step++) {
   for(int facing=0;facing<2;facing++) {
    Player p=alivePlayer();
    p.x=2.5f; p.z=-1.5f;
    p.facingX=facing==0?0.6f:-0.8f; p.facingZ=facing==0?0.8f:0.6f;
    const auto expected=buildPlayerModel(0,p,37,true,false,step);
    const auto base=buildPlayerModel(0,actorBase(p),0,true,false,0,true);
    require(expected.parts.size()==base.parts.size(),"breathing keeps the part count in both paths");
    for(std::size_t part=0;part<base.parts.size();part++) {
     const int tag=actorTagForPart(base.parts[part],part,true,usesAnimeFigure(0));
     const auto bars=actorBarFractions(p);
     auto shaderVertex=[&](MeshVertex v) {
      const float bob=actorBob(p,37);
      if(tag==17) v.x*=bars[0];
      else if(tag==18) v.x*=bars[1];
      else if(tag==19) v.x*=bars[2];
      if(tag==3) v.z+=4.f*bob;
      else if(tag==4) v.z-=4.f*bob;
      else if(tag==5) v.z-=3.f*bob;
      else if(tag==6) v.z+=3.f*bob;
      if(tag==1 || (tag>=3 && tag<=6)) {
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
      if(tag==1 || tag==5 || tag==6) v.y+=bob+breathLift(step);
      return v;
     };
     for(std::size_t i=0;i<base.parts[part].mesh.vertices.size();i++) {
      const auto v=shaderVertex(base.parts[part].mesh.vertices[i]);
      const auto e=expected.parts[part].mesh.vertices[i];
      require(std::abs(v.x-e.x)<.00001f && std::abs(v.y-e.y)<.00001f && std::abs(v.z-e.z)<.00001f,"cached+shader reproduces the breathing build");
      require(std::abs(v.nx-e.nx)<.00001f && v.ny==e.ny && std::abs(v.nz-e.nz)<.00001f && v.shade==e.shade,"normals and shade match in the breathing build");
     }
    }
   }
  }
 }
 // --- Shared validation helper (Stage E consolidation) ---
 {
  require(modelPartsValid(buildPlayerModel(0,alivePlayer(),0,true)),"June passes the shared helper");
  require(modelPartsValid(buildChickenModel(chicken(1),600,0)),"Golden Phase 1 passes the shared helper");
  require(modelPartsValid(buildShowcaseDoorAwning()),"the showcase door awning passes the shared helper");
  require(modelPartsValid(buildShowcaseLantern()),"the showcase lantern passes the shared helper");
  // The three validators still accept their shipped models.
  require(animeFigureValid(buildPlayerModel(0,alivePlayer(),0,true)),"June still passes animeFigureValid");
  require(goldenPhase1Valid(buildChickenModel(chicken(1),600,0)),"Phase 1 still passes goldenPhase1Valid");
  require(showcaseValid(buildShowcaseDoorAwning(),kShowcaseDoorAwningBudget),"the door awning still passes showcaseValid");
  // Corruption classes: each fails the shared helper.
  Model emptyPart=buildPlayerModel(0,alivePlayer(),0,true);
  emptyPart.parts[0].mesh.vertices.clear();
  require(!modelPartsValid(emptyPart),"an empty part fails the shared helper");
  Model nanNormal=buildPlayerModel(0,alivePlayer(),0,true);
  nanNormal.parts[0].mesh.vertices[0].nx=std::nanf("");
  require(!modelPartsValid(nanNormal),"a NaN normal fails the shared helper");
  Model badShade=buildPlayerModel(0,alivePlayer(),0,true);
  badShade.parts[0].mesh.vertices[0].shade=2.f;
  require(!modelPartsValid(badShade),"an out-of-range shade fails the shared helper");
  Model badUv=buildPlayerModel(0,alivePlayer(),0,true);
  badUv.parts[0].mesh.vertices[0].u=2.f;
  require(!modelPartsValid(badUv),"an out-of-range UV fails the shared helper");
  Model ragged=buildPlayerModel(0,alivePlayer(),0,true);
  ragged.parts[0].mesh.vertices.pop_back();
  require(!modelPartsValid(ragged),"a non-multiple-of-3 vertex count fails the shared helper");
  Model empty;
  require(modelPartsValid(empty),"an empty model has no invalid parts (the validators reject it on count)");
  // The validators still reject through the shared helper.
  require(!animeFigureValid(emptyPart),"animeFigureValid rejects an empty part");
  require(!goldenPhase1Valid(nanNormal),"goldenPhase1Valid rejects a NaN normal");
  require(!showcaseValid(ragged,kShowcaseDoorAwningBudget),"showcaseValid rejects a ragged mesh");
 }
 std::cout<<checks<<" anime breathing checks passed\n";
 return 0;
}
