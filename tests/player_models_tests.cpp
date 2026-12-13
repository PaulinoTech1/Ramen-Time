// Player models, visual re-haul stream w03: articulated four-player
// models (torso, head, legs, held egg, arms, apron, face, headwear,
// back item, health bar, identity number) with walk, idle, charge and
// dodge poses and facing-dependent geometry. Part layout, living,
// all slots (Stage F anime figures): 0 torso, 1 head, 2 left leg,
// 3 right leg, 4 held egg, 5 left arm, 6 right arm, 7 apron, 8 face,
// 9 headwear, 10 back item, 11 hair, then the health backdrop and
// fill only when showHealth is true (boss fights), then the number
// glyph (playerNumberPartCount, player_number.h), then poison, revive,
// charge, dodge ghost when the state says so. The legacy layout (11
// core parts, no hair) survives only through buildLegacyPlayerModel,
// the per-template fallback.
// Downed: 5 parts (low body, white cross, two outstretched arms).
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "gameplay/models.h"
#include "gameplay/environment.h"
#include "gameplay/hunger_mark.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"player_models assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
float centreX(const Mesh& mesh) { const auto b=meshBounds(mesh); return (b.minX+b.maxX)/2; }
float centreY(const Mesh& mesh) { const auto b=meshBounds(mesh); return (b.minY+b.maxY)/2; }
float centreZ(const Mesh& mesh) { const auto b=meshBounds(mesh); return (b.minZ+b.maxZ)/2; }
std::size_t modelVerts(const Model& m) {
 std::size_t n=0;
 for(const auto& part:m.parts) n+=part.mesh.vertices.size();
 return n;
}
bool meshesValid(const Model& m) {
 for(const auto& part:m.parts) if(!validMesh(part.mesh)) return false;
 return true;
}
Player alivePlayer(int i=0) {
 Player p; p.present=true; p.connected=true; p.x=0; p.z=3.5f; p.health=100; p.facingX=0; p.facingZ=-1; (void)i; return p;
}
int numberPartsAtHead(const Model& m) {
 // The number glyph (plate + digit segments) sits in the 1.73..2.00 band
 // at head height: the lowest digit centre is 1.75. The health bar (1.57,
 // 1.58; 1.6948/1.7048 for tall variants) and the status bars (2.15, 2.4)
 // sit outside it, so the band count is exactly the glyph part count.
 int n=0;
 for(const auto& part:m.parts) {
  if(centreY(part.mesh)>=1.73f && centreY(part.mesh)<=2.00f) ++n;
 }
 return n;
}
bool hasNumberPlateAtHead(const Model& m) {
 for(const auto& part:m.parts) {
  if(centreY(part.mesh)>=1.73f && centreY(part.mesh)<=2.00f && part.r==.12f && part.g==.12f && part.b==.12f) return true;
 }
 return false;
}
bool hasDigitInPlayerColorAtHead(const Model& m,float r,float g,float b) {
 for(const auto& part:m.parts) {
  if(centreY(part.mesh)>=1.73f && centreY(part.mesh)<=2.00f && part.r==r && part.g==g && part.b==b) return true;
 }
 return false;
}
} // namespace
int main() {
 // --- Per-player part counts: 15 base (12 anime core + health backdrop/fill/tick) plus the number glyph ---
 {
  require(buildPlayerModel(0,alivePlayer(),0,true).parts.size()==18,"June has 18 parts (15 base + 3 number parts for \"1\")");
  require(buildPlayerModel(1,alivePlayer(),0,true).parts.size()==21,"Theo has 21 parts (15 base + 6 number parts for \"2\")");
  require(buildPlayerModel(2,alivePlayer(),0,true).parts.size()==21,"Wren has 21 parts (15 base + 6 number parts for \"3\")");
  require(buildPlayerModel(3,alivePlayer(),0,true).parts.size()==20,"Sol has 20 parts (15 base + 5 number parts for \"4\")");
 }
 // --- Identity: body colour, apron secondary, headwear, back item, number ---
 {
  static constexpr float apron[4][3]={{.92f,.94f,.98f},{1.f,.85f,.6f},{.85f,.75f,1.f},{.8f,1.f,.85f}};
  for(int i=0;i<4;i++) {
   const auto m=buildPlayerModel(i,alivePlayer(),0,true);
   float r,g,b; playerColor(i,r,g,b);
   require(m.parts[0].r==r && m.parts[0].g==g && m.parts[0].b==b,"the torso carries the player's colour");
   require(m.parts[1].mesh.vertices.size()!=8*(6*6-6),"the head is a shaped lathe, not the old sphere");
   require(m.parts[1].r==.85f && near(m.parts[1].g,.72f),"the head is skin-toned");
   require(near(m.parts[7].r,apron[i][0]) && near(m.parts[7].g,apron[i][1]) && near(m.parts[7].b,apron[i][2]),"the apron carries the player's secondary colour");
   require(!(near(m.parts[7].r,r) && near(m.parts[7].g,g) && near(m.parts[7].b,b)),"the apron colour differs from the body colour");
   require(near(m.parts[9].r,r) && near(m.parts[9].g,g) && near(m.parts[9].b,b),"the headwear carries the player's colour");
   require(numberPartsAtHead(m)==playerNumberPartCount(i+1),"the number glyph above the head has the digit's part count");
   require(hasNumberPlateAtHead(m),"the number glyph carries its dark plate for contrast");
   require(hasDigitInPlayerColorAtHead(m,r,g,b),"the number digits carry the player's colour");
  }
  // Headwear silhouettes differ per player: June sculpted band, Theo cap, Wren feather clip, Sol bandana.
  require(buildPlayerModel(0,alivePlayer(),0,true).parts[9].mesh.vertices.size()==300,"June's headband is a sculpted band plus knot and tails");
  require(buildPlayerModel(1,alivePlayer(),0,true).parts[9].mesh.vertices.size()==180,"Theo's cap is a sculpted dome plus a brim");
  require(buildPlayerModel(2,alivePlayer(),0,true).parts[9].mesh.vertices.size()==108,"Wren's feather clip is a vane plus a pin");
  require(buildPlayerModel(3,alivePlayer(),0,true).parts[9].mesh.vertices.size()==180,"Sol's bandana is a wide band plus a knot and tail");
  // Back items differ per player: June spoon, Theo towel, Wren notebook, Sol ladle.
  require(buildPlayerModel(0,alivePlayer(),0,true).parts[10].mesh.vertices.size()==180,"June's tasting spoon is a handle plus a bowl");
  require(buildPlayerModel(1,alivePlayer(),0,true).parts[10].mesh.vertices.size()==108,"Theo's towel is a draped cloth plus a fold");
  require(buildPlayerModel(2,alivePlayer(),0,true).parts[10].mesh.vertices.size()==120,"Wren's notebook is a cover plus pages plus a spine");
  require(buildPlayerModel(3,alivePlayer(),0,true).parts[10].mesh.vertices.size()==180,"Sol's ladle is a handle plus a bowl");
  require(!near(buildPlayerModel(0,alivePlayer(),0,true).parts[10].r,buildPlayerModel(2,alivePlayer(),0,true).parts[10].r,0.01f),"the spoon and the notebook differ in colour as well as shape");
 }
 // --- The held egg sits in front of the player along the facing direction ---
 {
  const auto m=buildPlayerModel(0,alivePlayer(),0,true);
  require(m.parts[4].mesh.vertices.size()==6*(6*4-6),"the held egg is a pole-fan sphere");
  require(m.parts[4].r==1.f && m.parts[4].g==1.f && m.parts[4].b==1.f,"the held egg is white");
  // Default facing (0,-1): the egg is 0.6 behind in z, at hand height.
  require(near(centreX(m.parts[4].mesh),0.f) && near(centreZ(m.parts[4].mesh),3.5f-.6f) && near(centreY(m.parts[4].mesh),.35f),"the egg sits 0.6 along the facing direction at hand height");
 }
 // --- Walk vs idle: legs swing opposite, arms swing opposite the legs ---
 {
  auto idle=alivePlayer(); idle.facingZ=1; // face +z so local +z is world +z
  auto walk=alivePlayer(); walk.facingZ=1; walk.vx=.5f;
  const auto im=buildPlayerModel(0,idle,5,true), wm=buildPlayerModel(0,walk,5,true);
  require(im.parts.size()==wm.parts.size(),"walking does not add or remove parts");
  const float bob=.03f*std::sin(5*.3f); // about 0.0299
  const auto il=meshBounds(im.parts[2].mesh), wl=meshBounds(wm.parts[2].mesh);
  require(near(wl.minZ-il.minZ,4.f*bob,0.01f),"the left leg swings forward with the walk phase");
  const auto ir=meshBounds(im.parts[3].mesh), wr=meshBounds(wm.parts[3].mesh);
  require(near(wr.minZ-ir.minZ,-4.f*bob,0.01f),"the right leg swings opposite the left leg");
  const auto ia=meshBounds(im.parts[5].mesh), wa=meshBounds(wm.parts[5].mesh);
  require(near(wa.minZ-ia.minZ,-3.f*bob,0.01f),"the left arm swings opposite the left leg");
  const auto ib=meshBounds(im.parts[0].mesh), wb=meshBounds(wm.parts[0].mesh);
  require(near(wb.minY-ib.minY,bob,0.01f),"the torso still bobs while walking");
  // At a zero crossing of the walk phase the walk pose equals the idle pose.
  const auto still=buildPlayerModel(0,alivePlayer(),0,true);
  auto moving=alivePlayer(); moving.vx=.5f;
  const auto zero=buildPlayerModel(0,moving,0,true);
  require(near(meshBounds(zero.parts[2].mesh).minZ,meshBounds(still.parts[2].mesh).minZ,0.001f),"at tick 0 the walk swing is zero, so walk equals idle");
 }
 // --- Dodge vs idle: crouch, arms out, legs lunged ---
 {
  auto dodge=alivePlayer(); dodge.facingZ=1; dodge.dodgeTime=5; dodge.dodgeX=1; dodge.dodgeZ=0;
  const auto im=buildPlayerModel(0,alivePlayer(),0,true), dm=buildPlayerModel(0,dodge,0,true);
  require(dm.parts.size()==im.parts.size()+1,"dodging adds only the dodge-ghost part");
  const auto it=meshBounds(im.parts[0].mesh), dt=meshBounds(dm.parts[0].mesh);
  require(near(dt.minY-it.minY,-.12f,0.01f),"a dodging torso crouches 0.12 lower");
  const auto ia=meshBounds(im.parts[6].mesh), da=meshBounds(dm.parts[6].mesh);
  require(da.maxX-ia.maxX>.3f,"a dodging right arm reaches out to the side");
  const auto il=meshBounds(im.parts[2].mesh), dl=meshBounds(dm.parts[2].mesh);
  require(dl.maxZ-il.maxZ>.05f,"a dodging left leg lunges forward");
  require(near(centreY(dm.parts[dm.parts.size()-1].mesh),.5f),"the dodge ghost sits at the old ghost height");
 }
 // --- Charge vs idle: both arms raise, torso leans forward ---
 {
  auto charge=alivePlayer(); charge.charging=true; charge.chargeTime=.5f; charge.facingX=0; charge.facingZ=1;
  const auto im=buildPlayerModel(0,alivePlayer(),0,true), cm=buildPlayerModel(0,charge,0,true);
  require(cm.parts.size()==im.parts.size()+2,"charging adds the charge backdrop and fill parts");
  // Progress-bar regression (2026-12-01): the fill rides a dark full-width track, so the
  // fraction reads separably; a trackless fill was not readable on glass.
  const auto& cBack=cm.parts[cm.parts.size()-2], &cFill=cm.parts[cm.parts.size()-1];
  require(cBack.r==.12f && cBack.g==.12f && cBack.b==.12f,"the charge track is the dark backdrop");
  require(near(meshBounds(cBack.mesh).maxX-meshBounds(cBack.mesh).minX,.7f,0.01f),"the charge track spans the full charge width");
  require(cFill.r==1.f && cFill.g==1.f && cFill.b==1.f,"the charge fill stays white");
  require(near(meshBounds(cFill.mesh).maxX-meshBounds(cFill.mesh).minX,.35f,0.01f),"at half charge the fill spans half the track");
  require(centreZ(cFill.mesh)>centreZ(cBack.mesh),"the charge fill stands proud of the track front face");
  auto chargeFull=charge; chargeFull.chargeTime=1.f;
  const auto cfm=buildPlayerModel(0,chargeFull,0,true);
  require(near(meshBounds(cfm.parts[cfm.parts.size()-1].mesh).maxX-meshBounds(cfm.parts[cfm.parts.size()-1].mesh).minX,.7f,0.01f),"at full charge the fill spans the whole track");
  const auto ia=meshBounds(im.parts[6].mesh), ca=meshBounds(cm.parts[6].mesh);
  require(near(ca.maxY-ia.maxY,.31f,0.02f),"a charging right arm raises above the idle arm");
  const auto it=meshBounds(im.parts[0].mesh), ct=meshBounds(cm.parts[0].mesh);
  require(near(ct.maxZ-it.maxZ,.05f,0.01f),"a charging torso leans 0.05 toward the facing direction");
 }
 // --- Revive progress: the same tracked bar shape as charge ---
 {
  auto revive=alivePlayer(); revive.reviveTicks=45;
  const auto im=buildPlayerModel(0,alivePlayer(),0,true), rm=buildPlayerModel(0,revive,0,true);
  require(rm.parts.size()==im.parts.size()+2,"reviving adds the revive backdrop and fill parts");
  const auto& rBack=rm.parts[rm.parts.size()-2], &rFill=rm.parts[rm.parts.size()-1];
  require(rBack.r==.12f && rBack.g==.12f && rBack.b==.12f,"the revive track is the dark backdrop");
  require(near(meshBounds(rBack.mesh).maxX-meshBounds(rBack.mesh).minX,.8f,0.01f),"the revive track spans the full revive width");
  require(near(meshBounds(rFill.mesh).maxX-meshBounds(rFill.mesh).minX,.4f,0.01f),"at 45 of 90 ticks the revive fill spans half the track");
  require(centreZ(rFill.mesh)>centreZ(rBack.mesh),"the revive fill stands proud of the track front face");
 }
 // --- Facing changes geometry: apron, face and egg follow the facing direction ---
 // June's apron wraps the torso (it is not the legacy front panel), so
 // the facing read is that its panel sits proud of the torso front and
 // rotates with facing; her face sits on the head surface, not 0.22 out.
 {
  auto north=alivePlayer(); north.facingX=0; north.facingZ=1;
  auto east=alivePlayer(); east.facingX=1; east.facingZ=0;
  const auto nm=buildPlayerModel(0,north,0,true), em=buildPlayerModel(0,east,0,true);
  require(near(centreZ(nm.parts[7].mesh),3.5f,0.05f),"facing north, June's wrap apron centres on the body");
  require(meshBounds(nm.parts[7].mesh).maxZ>meshBounds(nm.parts[0].mesh).maxZ,"facing north, June's apron panel is proud of the torso front");
  require(meshBounds(em.parts[7].mesh).maxX>meshBounds(em.parts[0].mesh).maxX,"facing east, June's apron panel rotates to the +x side");
  require(near(centreX(em.parts[4].mesh),.6f) && near(centreZ(em.parts[4].mesh),3.5f),"facing east, the egg is 0.6 to the east");
  require(near(centreZ(nm.parts[8].mesh),3.5f+.132f,0.01f),"facing north, the face sits on the +z surface of the head");
  require(centreZ(nm.parts[8].mesh)>centreZ(nm.parts[1].mesh),"facing north, the face is on the front of the head");
  require(near(centreX(em.parts[8].mesh),.132f,0.01f),"facing east, the face rotates to the +x side");
 }
 // --- Health bar: backdrop dark, fill red under 35 HP and width-scaled ---
 // (fight case: showHealth true, June's bar is at parts 12 and 13: the hair part shifts the HUD by one)
 {
  const auto m=buildPlayerModel(0,alivePlayer(),0,true);
  require(m.parts[12].r==.12f && m.parts[12].g==.12f,"the health backdrop is dark");
  const auto bb=meshBounds(m.parts[12].mesh);
  const auto fb=meshBounds(m.parts[13].mesh);
  require(fb.maxY>bb.maxY+.01f,"the health fill top stands proud of the backdrop top");
  require(fb.maxZ>bb.maxZ+.015f,"the health fill front stands proud of the backdrop front");
  const auto rm=buildPlayerModel(0,alivePlayer(),0,true,false,0,true);
  require(rm.parts[13].poseTag==17,"the resident health fill keeps pose tag 17");
  const auto rfb=meshBounds(rm.parts[13].mesh);
  require(near(rfb.maxY,fb.maxY,0.001f) && near(rfb.maxZ,fb.maxZ,0.001f),"the resident health fill keeps the proud geometry the shader scales");
  auto h=alivePlayer(); h.health=20;
  const auto hm=buildPlayerModel(0,h,0,true);
  require(near(hm.parts[13].r,1.f),"a low-health player's health fill is red");
  const auto hb=meshBounds(hm.parts[13].mesh);
  require(near(hb.maxX-hb.minX,.38f*.2f*2,0.05f),"the health fill width scales with health");
  require(hb.maxY>bb.maxY+.01f && hb.maxZ>bb.maxZ+.015f,"the low-health fill stays proud of the backdrop");
  // G1 shape cues: the white threshold tick stands at the 35 HP fill
  // edge and rises past the backdrop and fill; the low-health diamond
  // appears only under 35 HP and clears the backdrop silhouette.
  // Shape and position carry the state.
  require(m.parts[14].r==1.f && m.parts[14].g==1.f && m.parts[14].b==1.f,"the threshold tick is white");
  const auto tb=meshBounds(m.parts[14].mesh);
  require(near((tb.minX+tb.maxX)/2,.133f,0.005f),"the tick stands at the 35 HP fill edge");
  require(near(tb.maxY-tb.minY,.11f,0.005f),"the tick rises past the backdrop height");
  require(tb.maxY>fb.maxY+.015f && tb.maxZ>fb.maxZ+.005f,"the tick stands proud of the fill");
  require(m.parts[15].r==.12f,"at full health the part after the tick is the number plate, no diamond");
  require(hm.parts[15].r==1.f && hm.parts[15].mesh.vertices.size()==24,"a low-health player carries the white diamond marker");
  const auto db=meshBounds(hm.parts[15].mesh);
  require(near((db.minX+db.maxX)/2,.34f,0.01f),"the diamond sits at the bar's right end");
  require(db.maxY>bb.maxY+.09f,"the diamond clears the backdrop top");
  require(db.maxZ>bb.maxZ+.04f,"the diamond stands proud of the backdrop front");
  require(db.maxX-db.minX>.13f && db.maxY-db.minY>.13f,"the diamond is large enough to read by shape");
 }
 // --- Outside a boss fight the health bar is gone: two fewer parts ---
 {
  for(int i=0;i<4;i++) {
   const auto m=buildPlayerModel(i,alivePlayer(),0,false);
   const std::size_t firstNumber=usesAnimeFigure(i)?12:11;
   require(m.parts.size()==static_cast<std::size_t>((usesAnimeFigure(i)?12:11)+playerNumberPartCount(i+1)),"without a fight the model is two parts lighter (no health bar)");
   require(m.parts[firstNumber].r==.12f && m.parts[firstNumber].g==.12f && m.parts[firstNumber].b==.12f,"without a fight the number plate sits right after the core parts");
   require(numberPartsAtHead(m)==playerNumberPartCount(i+1),"the number glyph still identifies the player without the health bar");
  }
  const auto m=buildPlayerModel(0,alivePlayer(),0,false);
  bool hasHealth=false;
  for(const auto& part:m.parts) if(near(centreY(part.mesh),1.57f,0.01f) || near(centreY(part.mesh),1.58f,0.01f)) hasHealth=true;
  require(!hasHealth,"no part sits at the health bar height outside a fight");
  const auto fm=buildPlayerModel(0,alivePlayer(),0,true);
  require(fm.parts.size()==m.parts.size()+3,"a fight adds exactly the backdrop, the fill, and the tick");
 }
 // --- Status parts appear only when the state says so; disconnect dims ---
 {
  auto p=alivePlayer(); p.poisonDoses=2; p.charging=true; p.chargeTime=.5f; p.dodgeTime=5; p.dodgeX=1; p.dodgeZ=0;
  const auto m=buildPlayerModel(0,p,0,true);
  require(m.parts.size()==18+4,"poison, charge track and fill, and dodge-ghost parts appear when the state says so");
  auto q=alivePlayer(); q.connected=false;
  const auto dm=buildPlayerModel(0,q,0,true);
  require(near(dm.parts[0].r,.2f*.35f,0.01f),"a disconnected player is dimmed");
  require(near(dm.parts[7].r,.92f*.35f,0.01f),"a disconnected player's apron is dimmed too");
 }
 // --- A downed player is a low body plus a white cross, arms outstretched ---
 {
  auto p=alivePlayer(); p.health=0;
  const auto m=buildPlayerModel(0,p,0,true);
  require(m.parts.size()==5,"a downed player model has 5 parts (body, cross, two arms)");
  require(m.parts[1].r==1.f && m.parts[2].r==1.f,"the downed cross is white");
  require(near(centreY(m.parts[3].mesh),.22f) && near(centreY(m.parts[4].mesh),.22f),"the downed arms lie flat at the sides");
 }
 // --- Every part is a valid flat mesh; vertex budget fits the scratch buffer ---
 // All four base counts are anime figures in Stage F (June 4908
 // after the Stage F trim plus the player-numbers glyph: the old
 // 1-marker June was 4836; the "1" glyph is 3 parts, +72 vertices).
 // The legacy counts survive only through buildLegacyPlayerModel,
 // pinned in the anime-templates suite. The worst-case scene spans
 // scratch chunks (see render_cost_tests for the chunking
 // justification); the binding bound in production is the
 // 65536-vertex cached slot.
 {
  static constexpr std::size_t baseVerts[4]={4476,3912,4074,4068};
  for(int i=0;i<4;i++) {
   const auto m=buildPlayerModel(i,alivePlayer(),0,true);
   require(meshesValid(m),"every player model part is a valid mesh");
   require(m.parts[0].textureSlot==static_cast<int>(AtlasTile::Jacket),"the jacket uses its fabric atlas tile");
   require(m.parts[2].textureSlot==static_cast<int>(AtlasTile::Footwear) && m.parts[3].textureSlot==m.parts[2].textureSlot,"both legs use the footwear atlas tile");
   require(m.parts[7].textureSlot==static_cast<int>(AtlasTile::Apron),"the apron uses its stitched fabric atlas tile");
   for(std::size_t part=12;part<m.parts.size();++part) require(m.parts[part].textureSlot==-1,"player indicators stay flat");
   require(modelVerts(m)==baseVerts[i],"the per-player vertex count matches the budget");
  }
  // Worst case: the vertex-heaviest legacy-fallback player (Wren
  // or Sol, via the legacy builder directly) with poison 3, revive,
  // charge and dodge is 1704 vertices (slot 2: the "3" glyph is 6
  // parts where the old 3 markers were 3; the charge and revive
  // backdrop tracks add 36 vertices each, 2026-12-01); June in the
  // same state is 4692 after the G1 pole-fan sphere savings.
  // One anime + three legacy-fallback models plus one boss box and
  // rain fit two 8190-vertex scratch chunks; the all-anime scene is
  // pinned in render_cost_tests.
  Player p; p.connected=true; p.health=100; p.charging=true; p.chargeTime=1.f;
  p.poisonDoses=3; p.reviveTicks=45; p.dodgeTime=5; p.dodgeX=1; p.dodgeZ=0;
  p.x=0; p.z=0; p.facingX=1; p.facingZ=0;
  std::size_t worstLegacy=0;
  for(int i=1;i<4;i++) worstLegacy=std::max(worstLegacy,modelVerts(buildLegacyPlayerModel(i,p,10,true)));
  require(worstLegacy==1704,"a max-part legacy player model is 1704 vertices");
  const std::size_t worstAnime=modelVerts(buildPlayerModel(0,p,10,true));
  require(worstAnime==4692,"a max-part anime-figure player model is 4692 vertices");
  const std::size_t worstDynamic=worstAnime+3*worstLegacy+36+192;
  require(worstDynamic==10032 && worstDynamic<=2*8190,"the worst dynamic scene is 10032 vertices, inside two scratch chunks");
  // G1: the low-health diamond is the only health-dependent part, so
  // the true worst case is the same state at 34 HP.
  p.health=34;
  const std::size_t worstLow=modelVerts(buildPlayerModel(0,p,10,true));
  require(worstLow==4716 && worstLow<=5100,"a max-part low-health anime player is 4716 vertices, inside the 5100 budget");
  // The guard ring (240 vertices) is the one status part the older
  // worst-state constructions omitted; pin the true builder worst
  // case with it present so the budget claim covers every part.
  p.guarding=true;
  const std::size_t worstGuard=modelVerts(buildPlayerModel(0,p,10,true));
  require(worstGuard==4956 && worstGuard<=5100,"a max-part low-health guarding anime player is 4956 vertices, inside the 5100 budget");
 }
 // --- Hunger H mark (hunger indicator, Task 4) ---
 {
  const auto h=buildHungerMark(1.f,2.f);
  require(h.parts.size()==6 && hungerMarkPartCount()==6,"the H mark is a plate plus five segments");
  float lo=1e9f,hi=-1e9f,minX=1e9f,maxX=-1e9f,minY=1e9f,maxY=-1e9f;
  for(std::size_t k=0;k<h.parts.size();k++) {
   const auto& p=h.parts[k];
   const bool plate=p.r==.12f && p.g==.12f && p.b==.12f, red=p.r==.90f && p.g==.25f && p.b==.20f;
   require(plate||red,"every H part is the plate or the red segment colour");
   const auto b=meshBounds(p.mesh);
   lo=std::min(lo,b.minY); hi=std::max(hi,b.maxY);
   if(k>0) { minX=std::min(minX,b.minX); maxX=std::max(maxX,b.maxX); minY=std::min(minY,b.minY); maxY=std::max(maxY,b.maxY); }
  }
  require(near((minX+maxX)/2,1.f) && near((minY+maxY)/2,2.20f),"the H segments are centred at x=1, y=2.20");
  require(lo>2.00f,"the H sits above the number plate top");
  Restaurant r; const auto base=buildCounterModel(r,1).parts.size();
  r.diners[0].fullness=10;
  require(buildCounterModel(r,1).parts.size()==base+static_cast<std::size_t>(hungerMarkPartCount()),"a Starving diner adds exactly the H mark parts to the counter");
  r.diners[0].fullness=40;
  require(buildCounterModel(r,1).parts.size()==base,"a Peckish diner adds no H mark");
 }
 std::cout<<"player_models tests: "<<checks<<" checks passed\n";
}
