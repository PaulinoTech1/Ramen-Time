// Player and Golden Chicken models (Cinematic Combat and Visual
// Overhaul, M7-M8): part counts, colours, phase colours, telegraph
// wind-up, and the walk bob.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "gameplay/models.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"models assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
Player alivePlayer(int i=0) {
 Player p; p.present=true; p.connected=true; p.x=0; p.z=3.5f; p.health=100; p.facingX=0; p.facingZ=-1; (void)i; return p;
}
GoldenChicken chicken(int phase=1) {
 GoldenChicken b; b.phase=phase; b.x=0; b.z=-2; b.height=0; return b;
}
} // namespace
int main() {
 // --- The four player colours are distinct and match the renderer ---
 {
  float r0,g0,b0,r1,g1,b1; playerColor(0,r0,g0,b0); playerColor(1,r1,g1,b1);
  require(near(r0,.2f) && near(g0,.68f) && near(b0,.95f),"player 0 (June) is blue");
  require(near(r1,1.f) && near(g1,.52f) && near(b1,.18f),"player 1 (Theo) is orange");
  float r2,g2,b2,r3,g3,b3; playerColor(2,r2,g2,b2); playerColor(3,r3,g3,b3);
  require(near(r2,.7f) && near(b2,.9f),"player 2 (Wren) is purple");
  require(near(g3,.82f) && near(b3,.5f),"player 3 (Sol) is green");
 }
 // --- An alive player model: body, spherical head, feet, egg, health, markers ---
 {
  const auto m=buildPlayerModel(0,alivePlayer(),0,true);
  // torso, head, 2 legs, egg, 2 arms, apron, face, headwear, back item, health backdrop, health fill, 1 marker = 14 parts.
  require(m.parts.size()==14,"player 0's model has 14 parts (torso, head, legs, egg, arms, apron, face, headwear, back item, health bar, marker)");
  require(m.parts[0].r==.2f && near(m.parts[0].g,.68f),"the body carries the player's colour");
  require(m.parts[1].mesh.vertices.size()==6*8*6,"the head is a sphere, not a box");
  require(m.parts[1].r==.85f && near(m.parts[1].g,.72f),"the head is skin-toned");
  require(m.parts[4].r>.9f,"the held egg stays the fifth part so facing can place it");
  const auto b=modelBounds(m);
  require(near(b.minX,-.38f,0.05f) && near(b.maxX,.38f,0.05f),"the player model is centred on the player (the health bar sets the x extent)");
  // Player 3 has 4 markers (i+1), so 17 parts.
  require(buildPlayerModel(3,alivePlayer(),0,true).parts.size()==17,"player 3's model has 4 number markers");
  // Players 1 and 2: the same 14-part model plus one marker each per extra index.
  // (Re-haul headwear replaces the PR #3 hats: Theo cap, Wren hair, Sol bandana.)
  require(buildPlayerModel(1,alivePlayer(),0,true).parts.size()==15,"player 1's model has 15 parts (14 + 1 extra marker)");
  require(buildPlayerModel(2,alivePlayer(),0,true).parts.size()==16,"player 2's model has 16 parts (14 + 2 extra markers)");
  require(buildPlayerModel(2,alivePlayer(),0,true).parts[9].mesh.vertices.size()==6*8*6,"Wren's hair is a sphere");

 }
 // --- A downed player is a low body plus a white cross ---
 {
  auto p=alivePlayer(); p.health=0;
  const auto m=buildPlayerModel(0,p,0,true);
  require(m.parts.size()==5,"a downed player model has 5 parts (body + cross + two arms)");
  require(m.parts[1].r==1.f && m.parts[2].r==1.f,"the downed cross is white");
 }
 // --- Status parts appear only when the state says so ---
 {
  auto p=alivePlayer(); p.poisonDoses=2; p.charging=true; p.chargeTime=.5f; p.dodgeTime=5; p.dodgeX=1; p.dodgeZ=0;
  const auto m=buildPlayerModel(0,p,0,true);
  require(m.parts.size()==14+3,"poison, charge, and dodge-ghost parts appear when the state says so");
  auto q=alivePlayer(); q.connected=false;
  const auto dm=buildPlayerModel(0,q,0,true);
  require(near(dm.parts[0].r,.2f*.35f,0.01f),"a disconnected player is dimmed");
  auto h=alivePlayer(); h.health=20;
  const auto hm=buildPlayerModel(0,h,0,true);
  require(near(hm.parts[12].r,1.f),"a low-health player's health fill is red");
  // The health fill narrows with health (part 12 is the fill).
  const auto hb=meshBounds(hm.parts[12].mesh);
  require(near(hb.maxX-hb.minX,.38f*.2f*2,0.05f),"the health fill width scales with health");
 }
 // --- The walk bob moves the body while the player moves ---
 {
  auto p=alivePlayer(); p.vx=.5f;
  const auto still=buildPlayerModel(0,alivePlayer(),10,true);
  const auto moving=buildPlayerModel(0,p,10,true);
  const auto sb=meshBounds(still.parts[0].mesh), mb=meshBounds(moving.parts[0].mesh);
  require(!near(sb.minY,mb.minY,0.001f),"a moving player's body bobs");
  require(near(sb.minY,mb.minY,0.05f),"the walk bob is small (0.03)");
 }
 // --- The chicken body colour follows the phase ---
 {
  float r,g,b;
  chickenBodyColor(chicken(1),r,g,b); require(near(r,.85f) && near(g,.56f),"phase 1 (Golden) is golden");
  chickenBodyColor(chicken(2),r,g,b); require(near(r,.35f) && near(g,.18f),"phase 2 (Phoenix) is black-flamed");
  chickenBodyColor(chicken(3),r,g,b); require(near(r,.3f) && near(g,.75f),"phase 3 (Poltriumph) is green");
 }
 // --- The chicken model: body sphere, head, beak, eyes, crest, tail, wings, health ---
 {
  const auto m=buildChickenModel(chicken(1),600,0);
  // body, head, beak, 2 eyes, crest, tail, 4 wings, collar, 2 cheeks, health = 15 parts.
  require(m.parts.size()==15,"a phase-1 chicken model has 15 parts");
  require(m.parts[0].mesh.vertices.size()==8*12*6,"the chicken body is a sphere");
  require(m.parts[1].mesh.vertices.size()==6*8*6,"the chicken head is a sphere");
  require(m.parts[5].mesh.vertices.size()==8*6,"the crest is a cone");
  // Phoenix flames appear only in phase 2 (6 extra parts).
  require(buildChickenModel(chicken(2),600,0).parts.size()==21,"a Phoenix model adds 6 flame parts");
  // Self-stunned stars appear only when self-stunned (3 extra parts).
  auto s=chicken(1); s.selfStunned=true;
  require(buildChickenModel(s,600,0).parts.size()==18,"a self-stunned chicken adds 3 star parts");
  // The health bar narrows with targetHealth.
  const auto half=buildChickenModel(chicken(1),300,0);
  const auto hb=meshBounds(half.parts[half.parts.size()-1].mesh);
  require(near(hb.maxX-hb.minX,1.f,0.05f),"the chicken health bar is half width at half health");
 }
 // --- The telegraph wind-up raises the wings and dips the head ---
 {
  auto t=chicken(1); t.state=BossState::Telegraph;
  const auto calm=buildChickenModel(chicken(1),600,0);
  const auto wound=buildChickenModel(t,600,0);
  // Wing parts are indices 7-10 (body, head, beak, eyes, crest, tail = 0-6, then wings).
  const auto cw=meshBounds(calm.parts[7].mesh), ww=meshBounds(wound.parts[7].mesh);
  require(near(ww.minY-cw.minY,.3f,0.01f),"a telegraphing chicken raises its wings by 0.3");
  const auto ch=meshBounds(calm.parts[1].mesh), wh=meshBounds(wound.parts[1].mesh);
  require(near(wh.minY-ch.minY,-.15f,0.01f),"a telegraphing chicken dips its head by 0.15");
 }
 // --- Poltriumph does not flap; phase 1 does ---
 {
  const auto p0=buildChickenModel(chicken(3),600,0);
  const auto p30=buildChickenModel(chicken(3),600,30);
  const auto w0=meshBounds(p0.parts[9].mesh), w30=meshBounds(p30.parts[9].mesh);
  require(near(w0.minY,w30.minY),"a Poltriumph wingtip does not flap");
  const auto g0=buildChickenModel(chicken(1),600,0);
  const auto g30=buildChickenModel(chicken(1),600,30);
  const auto gw0=meshBounds(g0.parts[9].mesh), gw30=meshBounds(g30.parts[9].mesh);
  require(!near(gw0.minY,gw30.minY,0.001f),"a Golden Chicken wingtip flaps with the tick");
 }
 std::cout<<"models tests: "<<checks<<" checks passed\n";
}
