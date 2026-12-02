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
 // --- An alive player model: body, spherical head, feet, egg, health, number ---
 {
  const auto m=buildPlayerModel(0,alivePlayer(),0,true);
  // Anime figure (Stage B, all slots Stage F): torso, head, 2 legs,
  // egg, 2 arms, apron, face, headwear, back item, hair, health
  // backdrop, health fill, number glyph = 14 + playerNumberPartCount
  // parts. The legacy layout lives only in buildLegacyPlayerModel
  // (see below).
  require(m.parts.size()==18,"player 0's model has 18 parts (12 anime core + health bar + 3 number parts for \"1\")");
  require(m.parts[0].r==.2f && near(m.parts[0].g,.68f),"the body carries the player's colour");
  require(m.parts[1].mesh.vertices.size()!=8*(6*6-6),"June's head is a shaped lathe, not the old sphere");
  require(m.parts[11].mesh.vertices.size()>0,"June's model has a hair part");
  require(m.parts[1].r==.85f && near(m.parts[1].g,.72f),"the head is skin-toned");
  require(m.parts[4].r>.9f,"the held egg stays the fifth part so facing can place it");
  const auto b=modelBounds(m);
  require(near(b.minX,-.38f,0.05f) && near(b.maxX,.38f,0.05f),"the player model is centred on the player (the health bar sets the x extent)");
  // Player 3's number is "4" (5 parts: plate + 4 segments), so 19 parts.
  require(buildPlayerModel(3,alivePlayer(),0,true).parts.size()==20,"player 3's model has a 5-part number glyph");
  // Legacy identity: the fallback builder keeps the old 13-part
  // layout plus the number glyph.
  require(buildLegacyPlayerModel(1,alivePlayer(),0,true).parts.size()==20,"the legacy player 1 model has 20 parts (14 + 6 number parts for \"2\")");
  require(buildLegacyPlayerModel(2,alivePlayer(),0,true).parts.size()==20,"the legacy player 2 model has 20 parts (14 + 6 number parts for \"3\")");
  require(buildLegacyPlayerModel(2,alivePlayer(),0,true).parts[9].mesh.vertices.size()==8*(6*6-6),"the legacy Wren hair is a pole-fan sphere");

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
  require(m.parts.size()==18+4,"poison, charge track and fill, and dodge-ghost parts appear when the state says so");
  auto q=alivePlayer(); q.connected=false;
  const auto dm=buildPlayerModel(0,q,0,true);
  require(near(dm.parts[0].r,.2f*.35f,0.01f),"a disconnected player is dimmed");
  auto h=alivePlayer(); h.health=20;
  const auto hm=buildPlayerModel(0,h,0,true);
  require(near(hm.parts[13].r,1.f),"a low-health player's health fill is red");
  // The health fill narrows with health (part 13 is the fill: the hair part shifts the HUD by one).
  const auto hb=meshBounds(hm.parts[13].mesh);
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
  // Model transformation milestone (2026-11-12): legs add 2 parts to the
  // old 15 (body, head, beak, 2 eyes, crest, tail, 4 wings, collar,
  // 2 cheeks, health), so phase 1 is 17 parts, plus the G5 bar
  // backing = 18.
  require(m.parts.size()==18,"a phase-1 chicken model has 18 parts");
  // Anime Worcester Stage C: the phase-1 body is a shaped lathe
  // (6 bands x 10 segments + 2 cap fans) plus a breast ellipsoid
  // (5x6), the head is a shaped lathe (5 bands x 8 + 2 caps), and
  // the crest is three swept plumes (3 x (2 quad bands + pole fan
  // + base cap) at 5 segments). Part roles and indices unchanged.
  require(m.parts[0].mesh.vertices.size()==(6*10*6+2*10*3)+(6*(6*5-6)),"the sculpted phase-1 body is a lathe plus a breast mass");
  require(m.parts[1].mesh.vertices.size()==(5*8*6+2*8*3),"the sculpted phase-1 head is a shaped lathe");
  require(m.parts[5].mesh.vertices.size()==3*(2*5*6+5*3+5*3),"the sculpted phase-1 crest is three swept plumes");
  // Phoenix flames appear only in phase 2 (6 extra parts).
  // Model transformation milestone (2026-11-12): 17 base parts + 6 flames, plus the G5 bar backing.
  require(buildChickenModel(chicken(2),600,0).parts.size()==24,"a Phoenix model adds 6 flame parts");
  // Self-stunned stars appear only when self-stunned (3 extra parts).
  auto s=chicken(1); s.selfStunned=true;
  // Model transformation milestone (2026-11-12): 17 base parts + 3 stars, plus the G5 bar backing.
  require(buildChickenModel(s,600,0).parts.size()==21,"a self-stunned chicken adds 3 star parts");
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
 // --- Model transformation milestone (2026-11-12): silhouettes, facing, legs, enrage, materials, hit flash ---
 {
  // Part budget: every phase/state combination stays under the budget.
  for(int ph=1;ph<=3;ph++) for(int combo=0;combo<4;combo++) {
   auto b=chicken(ph); b.enraged=(combo&1)!=0; b.selfStunned=(combo&2)!=0;
   require(buildChickenModel(b,600,0).parts.size()<=static_cast<std::size_t>(kGoldenChickenPartBudget),"every Golden phase/state stays under the part budget");
  }
  auto worst=chicken(2); worst.enraged=true; worst.selfStunned=true;
  require(buildChickenModel(worst,600,0).parts.size()==28,"the worst case (phase 2, enraged, stunned) is 28 parts (at the budget: watch item)");
  // Per-phase silhouettes differ in geometry, not only colour. In phase 2
  // the 6 flames occupy indices 0-5, so the body is index 6, the crest 11,
  // and the tail 12; phases 1 and 3 keep the old indices.
  const auto p1=buildChickenModel(chicken(1),600,0), p2=buildChickenModel(chicken(2),600,0), p3=buildChickenModel(chicken(3),600,0);
  const auto b1=meshBounds(p1.parts[0].mesh), b2=meshBounds(p2.parts[6].mesh), b3=meshBounds(p3.parts[0].mesh);
  require(!near(b1.maxX-b1.minX,b2.maxX-b2.minX,0.01f),"phase 2 has a leaner body than phase 1");
  require(b3.maxX-b3.minX>b1.maxX-b1.minX,"phase 3 has a bulkier body than phase 1");
  require(p1.parts[5].mesh.vertices.size()==3*(2*5*6+5*3+5*3),"the phase-1 crest is three swept plumes (Stage C)");
  require(p2.parts[11].mesh.vertices.size()==3*(2*4*6+4*3+4*3),"the phase-2 crest is three swept plumes (Stage F)");
  require(p3.parts[5].mesh.vertices.size()==2*(2*5*6+5*3+5*3),"the phase-3 crest is two splayed plumes (Stage F)");
  // Legacy identity: the fallback crests keep their merged cones.
  require(buildLegacyChickenModel(chicken(2),600,0).parts[11].mesh.vertices.size()==3*8*6,"the legacy phase-2 crest is three merged cones");
  require(buildLegacyChickenModel(chicken(3),600,0).parts[5].mesh.vertices.size()==2*8*6,"the legacy phase-3 crest is two merged cones");
  // Anime Worcester Stage C/F: the phase-1 tail is a four-feather
  // fan, the phase-2 tail a three-feather rising plume, the
  // phase-3 tail a three-feather low fan; all three tails differ
  // in geometry (lengths and angles), not just counts.
  require(p1.parts[6].mesh.vertices.size()==4*(2*5*6+5*3+5*3),"the phase-1 tail is a four-feather fan");
  require(p2.parts[12].mesh.vertices.size()==3*(2*5*6+5*3+5*3),"the phase-2 tail is a three-feather rising plume");
  require(p3.parts[6].mesh.vertices.size()==3*(2*5*6+5*3+5*3),"the phase-3 tail is a three-feather low fan");
  require(buildLegacyChickenModel(chicken(2),600,0).parts[12].mesh.vertices.size()==3*36,"the legacy phase-2 tail plume is unchanged");
  require(buildLegacyChickenModel(chicken(3),600,0).parts[6].mesh.vertices.size()==3*36,"the legacy phase-3 tail fan is unchanged");
  // Facing: the beak points along the boss direction. The fixture sits at
  // (0,-2), so +x facing puts the beak at x>0 and +z facing at z>-2.
  auto east=chicken(1); east.directionX=1; east.directionZ=0;
  const auto eb=meshBounds(buildChickenModel(east,600,0).parts[2].mesh);
  require(eb.minX>0 && near((eb.minZ+eb.maxZ)/2,-2.f,0.01f),"a boss facing +x points its beak +x");
  const auto sb=meshBounds(p1.parts[2].mesh);
  require(sb.minZ>-2.f && near((sb.minX+sb.maxX)/2,0.f,0.01f),"a boss facing +z points its beak +z");
  // Degenerate direction falls back to +z, never NaN.
  auto zero=chicken(1); zero.directionX=0; zero.directionZ=0;
  const auto zb=meshBounds(buildChickenModel(zero,600,0).parts[2].mesh);
  require(near(zb.minZ,sb.minZ),"a zero direction falls back to +z facing");
  auto nanb=chicken(1); nanb.directionX=std::nanf(""); nanb.directionZ=std::nanf("");
  bool finite=true;
  for(const auto& part:buildChickenModel(nanb,600,0).parts) for(const auto& v:part.mesh.vertices) finite=finite && std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
  require(finite,"a NaN direction produces no NaN vertices");
  // Legs: one merged leg+foot part per side, standing on the floor while
  // grounded and dangling from the body while airborne.
  const auto lb0=meshBounds(p1.parts[14].mesh), lb1=meshBounds(p1.parts[15].mesh);
  require(near(lb0.minY,0.f,0.01f) && near(lb1.minY,0.f,0.01f),"grounded legs stand on the floor");
  require(near(meshBounds(p2.parts[20].mesh).minY,0.f,0.01f) && near(meshBounds(p3.parts[14].mesh).minY,0.f,0.01f),"legs stand on the floor in every phase");
  auto fly=chicken(1); fly.height=1;
  const auto fb=meshBounds(buildChickenModel(fly,600,0).parts[14].mesh);
  require(near(fb.minY,.78f,0.01f),"airborne legs dangle from the body");
  // Enrage: one hackle part, red eyes, a darkened body.
  auto mad=chicken(1); mad.enraged=true;
  const auto mp=buildChickenModel(mad,600,0);
  require(mp.parts.size()==p1.parts.size()+1,"an enraged chicken adds the hackle part");
  require(near(mp.parts[3].r,1.f) && near(p1.parts[3].r,.03f),"enraged eyes are red, calm eyes are dark");
  require(mp.parts[0].r<p1.parts[0].r,"the enraged body is darker than the calm body");
  // Materials: the phase-1 body is glossy metal on the Metal atlas tile;
  // the parts vary; the health bar keeps the old flat defaults.
  require(near(p1.parts[0].roughness,.35f) && near(p1.parts[0].metalness,.8f),"the golden body is glossy metal");
  require(p1.parts[0].textureSlot==static_cast<int>(AtlasTile::Metal),"the golden body uses the Metal atlas tile");
  require(p2.parts[6].textureSlot==-1 && p3.parts[0].textureSlot==-1,"the phase-2 and phase-3 bodies stay flat");
  bool varied=false;
  for(std::size_t i=1;i<p1.parts.size();i++) varied=varied || !near(p1.parts[i].roughness,p1.parts[0].roughness);
  require(varied,"Golden part materials vary across the model");
  require(near(p1.parts[p1.parts.size()-1].roughness,.85f) && p1.parts[p1.parts.size()-1].textureSlot==-1,"the health bar keeps the old flat defaults");
  // Hit flash: brightens the body, clamps, ignores NaN, and the default
  // call matches an explicit 0. The builder is deterministic.
  const auto noFlash=buildChickenModel(chicken(1),600,0);
  const auto fullFlash=buildChickenModel(chicken(1),600,0,1.f);
  require(fullFlash.parts[0].r>noFlash.parts[0].r && fullFlash.parts[0].g>noFlash.parts[0].g,"a full hit flash brightens the body");
  require(near(buildChickenModel(chicken(1),600,0,0.f).parts[0].r,noFlash.parts[0].r),"an explicit 0 flash matches the default call");
  require(near(buildChickenModel(chicken(1),600,0,5.f).parts[0].r,fullFlash.parts[0].r),"a flash above 1 clamps to 1");
  require(near(buildChickenModel(chicken(1),600,0,-2.f).parts[0].r,noFlash.parts[0].r),"a negative flash clamps to 0");
  require(near(buildChickenModel(chicken(1),600,0,std::nanf("")).parts[0].r,noFlash.parts[0].r),"a NaN flash reads as no flash");
  const auto again=buildChickenModel(chicken(1),600,0);
  require(again.parts.size()==noFlash.parts.size() && near(again.parts[0].mesh.vertices[0].x,noFlash.parts[0].mesh.vertices[0].x),"the builder is deterministic");
 }
 std::cout<<"models tests: "<<checks<<" checks passed\n";
}
