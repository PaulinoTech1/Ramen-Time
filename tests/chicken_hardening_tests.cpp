// Hardened opening fight (Boss 2026-12-08): "The first boss fight is too
// easy, we need to make it harder, the companions help out too much."
// Phase 1 Wing Sweep (strike + knockback + wall bounce, shock ring,
// suck-back that only a dodge escapes), Phase 2 Black Hole (a real pull
// that walking beats at the rim and dodging beats at the core), Phase 3
// Arena Cluck (a loud, timed boom that shakes the arena). Every attack is
// gated behind Session::chickenPressure / Arena::chickenPressureEnabled;
// with the gate off the fight is bit-identical to before (the bench
// checksum is spot-checked separately by profile_bench).
#include "gameplay/session.h"
#include "gameplay/checkpoint.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
using namespace ramen;
using Inputs=std::array<Input,12>;
static int checks{};
static void require(bool ok,const char* why) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<why<<"\n"; std::exit(1); } }
static Inputs idle(unsigned mask=1u) { Inputs in{}; for(unsigned i=0;i<12;i++) in[i].connected=(mask&(1u<<i))!=0; return in; }
static float dist(float ax,float az,float bx,float bz) { return std::sqrt((ax-bx)*(ax-bx)+(az-bz)*(az-bz)); }
// A combat arena with the hardened attacks on, the boss parked at (bx,bz)
// facing +z, about to enter Execute of `attack` on the next step.
static std::unique_ptr<Arena> hardArena(unsigned presence,int phase,BossAttack attack,float bx=0.f,float bz=-2.f,float dirX=0.f,float dirZ=1.f) {
 auto a=std::make_unique<Arena>(true); a->setPresence(presence); a->chickenPressureEnabled=true;
 a->boss.phase=phase; a->boss.state=BossState::Telegraph; a->boss.attack=attack; a->boss.timer=1; a->boss.elapsed=0;
 a->boss.x=bx; a->boss.z=bz; a->boss.height=0; a->boss.directionX=dirX; a->boss.directionZ=dirZ;
 a->targetHealth=a->phaseMaxHealth=5000; a->scalingLatched=true; // no phase change mid-test
 for(auto& p:a->players) { p.x=-9.f; p.z=4.5f; } // park everyone far away; tests place who they need
 return a;
}
static void stepN(Arena& a,const Inputs& in,int n) { for(int t=0;t<n;t++) { a.clearEvents(); a.step(in); } }
int main() {
 // ---- Gate: off by default; the unhardened fight never sees the new attacks ----
 {
  Arena a(true);
  require(!a.chickenPressureEnabled && !a.boss.pressureAttacks,"the hardened attacks are off by default (fixtures, bench)");
  auto s=std::make_unique<Session>();
  require(!s->chickenPressure,"a fresh Session leaves the hardened fight off; the game turns it on at startup");
  require(static_cast<int>(BossAttack::WingSweep)==28 && static_cast<int>(BossAttack::ArenaCluck)==29,"the new attacks are appended as 28 and 29 (0..27 keep their meaning)");
  int wings=0,clucks=0;
  for(unsigned seed=1;seed<400;seed++) for(int ph=1;ph<=3;ph++) {
   GoldenChicken b; b.seed=seed; b.phase=ph; std::array<CombatantView,12> v{}; v[0]={0,0,true,false,100}; std::array<int,12> alive{}; alive[0]=0;
   for(int k=0;k<6;k++) { const auto c=b.selectAttack(v,alive,1,0); if(c==BossAttack::WingSweep) ++wings; if(c==BossAttack::ArenaCluck) ++clucks; }
  }
  require(wings==0 && clucks==0,"with the gate off, 7182 rolls never pick Wing Sweep or Arena Cluck");
  int hardWings=0;
  for(unsigned seed=1;seed<400;seed++) {
   GoldenChicken b; b.seed=seed; b.phase=1; b.pressureAttacks=true; std::array<CombatantView,12> v{}; v[0]={0,0,true,false,100}; std::array<int,12> alive{}; alive[0]=0;
   for(int k=0;k<6;k++) if(b.selectAttack(v,alive,1,0)==BossAttack::WingSweep) ++hardWings;
  }
  require(hardWings>100,"with the gate on, Wing Sweep is a regular Phase 1 attack");
  GoldenChicken off; off.phase=2; GoldenChicken on=off; on.pressureAttacks=true;
  require(off.blackHoleRadius()==GoldenChicken::kBlackHoleRadius && off.blackHolePullAt(.5f)==GoldenChicken::kBlackHolePull && off.blackHolePullAt(2.9f)==GoldenChicken::kBlackHolePull,"with the gate off the well keeps radius 3.0 and the flat 0.05 pull");
  require(on.blackHoleRadius()==6.f,"the hardened well reaches radius 6");
 }
 // ---- Phase 1 Wing Sweep: strike damage + knockback ----
 float struckZ{},struckHealth{};
 {
  auto a=hardArena(7u,1,BossAttack::WingSweep);
  a->players[0].x=0; a->players[0].z=-.4f;          // in front, inside the wing's reach (1.6)
  a->players[1].x=-4.f; a->players[1].z=-2.f;       // to the side, outside the wedge: only the ring can reach it
  a->players[2].x=0; a->players[2].z=-4.f;          // behind: outside the wedge, 2.0 away
  const auto in=idle(7u);
  stepN(*a,in,1); require(a->boss.state==BossState::Execute && a->boss.elapsed==0,"the windup ends");
  stepN(*a,in,1);
  require(a->boss.elapsed==1,"Execute tick 1");
  require(a->players[0].health<100 && a->players[0].health>=70,"the wing strike damages the player in front (20 at solo scaling)");
  require(a->players[2].health==100 && a->players[1].health==100,"nobody outside the drawn wedge is struck");
  require((a->boss.wingCaughtMask&1u)!=0 && a->flingTicks[0]>0,"the struck player is caught and flung");
  const float z0=a->players[0].z;
  stepN(*a,in,GoldenChicken::kWingFlingTicks);
  require(a->players[0].z>z0+2.f,"the knockback throws the player more than 2 units away from the wing");
  require(a->flingTicks[0]==0,"the knockback is bounded (18 ticks)");
  struckZ=a->players[0].z; struckHealth=static_cast<float>(a->players[0].health);
  // The shock ring: the player at distance 2 behind the boss is hit when the
  // ring's band passes (radius 2.0 at elapsed 10); the side player at 4 later.
  require(a->players[2].health<100,"the shock ring hits the player behind the boss as it spreads");
  stepN(*a,in,12);
  require(a->players[1].health==100-GoldenChicken::kWingShockDamage,"the ring keeps spreading and hits the player 4 units out (16 at solo scaling)");
  const int afterRing=a->players[1].health; stepN(*a,in,20);
  require(a->players[1].health==afterRing,"the ring hits each player once");
  require((a->boss.wingShockMask&1u)==0,"the struck player is not hit again by the ring");
 }
 // ---- Shock ring: a well-timed dodge passes through it ----
 {
  auto a=hardArena(3u,1,BossAttack::WingSweep);
  a->players[0].x=4.f; a->players[0].z=-2.f; // ring band reaches 4.0 at elapsed 16
  a->players[1].x=-4.f; a->players[1].z=-2.f;
  auto in=idle(3u); stepN(*a,in,2);
  const int ringTick=static_cast<int>(4.f/GoldenChicken::kWingShockSpeed); // the band reaches 4.0 here
  while(a->boss.elapsed<ringTick-4) stepN(*a,in,1);
  auto dodge=in; dodge[0].dodge=true; dodge[0].z=1.f; stepN(*a,dodge,1);
  stepN(*a,in,14);
  require(a->players[0].health==100,"dodging through the shock ring takes nothing");
  require(a->players[1].health<100,"standing still in the ring's path takes the hit");
 }
 // ---- Wall bounce ----
 {
  Arena probe(true); const float hw=probe.playerHalfWidth();
  auto a=hardArena(1u,1,BossAttack::WingSweep,hw-3.f,0.f,1.f,0.f); // boss near the east wall, facing it
  a->players[0].x=hw-1.6f; a->players[0].z=0.f;
  const auto in=idle(1u); stepN(*a,in,2);
  require(a->flingTicks[0]>0 && a->flingVx[0]>0,"flung toward the east wall");
  int bounceTick=-1; for(int t=0;t<GoldenChicken::kWingFlingTicks;t++) { stepN(*a,in,1); if(bounceTick<0 && a->wallBounces>0) bounceTick=t; }
  require(a->wallBounces>=1,"the flung player bounces off the wall");
  require(a->players[0].x<=hw && a->players[0].x<hw-.2f,"after the bounce the player comes back off the wall, inside the arena");
  require(a->flingVx[0]<=0.f,"the bounce reverses the wall-ward velocity");
 }
 // ---- Suck-back: walking cannot escape, a dodge can ----
 {
  auto walk=hardArena(1u,1,BossAttack::WingSweep), dodge=hardArena(1u,1,BossAttack::WingSweep);
  for(auto* a:{walk.get(),dodge.get()}) { a->players[0].x=0; a->players[0].z=-.4f; }
  auto away=idle(1u); away[0].z=1.f; // hold the stick away from the boss the whole time
  stepN(*walk,away,2); stepN(*dodge,away,2);
  require((walk->boss.wingCaughtMask&1u)!=0 && (dodge->boss.wingCaughtMask&1u)!=0,"both players are struck and caught");
  while(walk->boss.elapsed<GoldenChicken::kWingSuckStart+1) { stepN(*walk,away,1); stepN(*dodge,away,1); }
  const float startWalk=dist(walk->players[0].x,walk->players[0].z,walk->boss.wingTipX(),walk->boss.wingTipZ());
  auto roll=away; roll[0].dodge=true; stepN(*dodge,roll,1);
  require((dodge->boss.wingCaughtMask&1u)==0 && dodge->wingEscapes==1,"a dodge during the suck-back breaks the hold");
  const int dodgeHealth=dodge->players[0].health, walkHealthBefore=walk->players[0].health;
  while(walk->boss.state==BossState::Execute) { stepN(*walk,away,1); stepN(*dodge,away,1); }
  require(walk->wingClamps==1 && walk->players[0].health<walkHealthBefore,"walking away still gets the player sucked into the wing and clamped");
  require(dodge->wingClamps==0 && dodge->players[0].health==dodgeHealth,"the dodger is never clamped");
  require(startWalk>2.f,"the suck-back starts from well outside the clamp");
  require(dist(dodge->players[0].x,dodge->players[0].z,dodge->boss.wingTipX(),dodge->boss.wingTipZ())>3.f,"the dodger ends far from the wing");
  require(walk->boss.wingCaughtMask==0 && dodge->boss.wingCaughtMask==0,"the hold never outlives the attack");
 }
 (void)struckZ; (void)struckHealth;
 // ---- Phase 2 black hole: the pull versus walking and dodging ----
 {
  auto make=[](float px){ auto a=hardArena(1u,2,BossAttack::BlackHole,0.f,0.f); a->players[0].x=px; a->players[0].z=0; stepN(*a,idle(1u),1); a->boss.timer=100000; return a; };
  { auto a=make(4.f); require(a->boss.blackHoleActive,"the well forms"); const float x0=a->players[0].x; stepN(*a,idle(1u),30); require(a->players[0].x<x0-.6f,"an idle player at the rim is physically pulled in"); }
  { auto a=make(5.f); auto out=idle(1u); out[0].x=1.f; stepN(*a,out,120); require(a->players[0].x>6.f,"walking out from the rim escapes the well"); }
  { auto a=make(1.5f); auto out=idle(1u); out[0].x=1.f; stepN(*a,out,120); require(a->players[0].x<2.f,"walking alone cannot climb out of the core (d<=1.6)"); }
  { auto a=make(1.5f); auto out=idle(1u); out[0].x=1.f; auto roll=out; roll[0].dodge=true;
    for(int t=0;t<240;t++) { stepN(*a,(t%45==0)?roll:out,1); }
    require(a->players[0].x>6.f,"dodging out of the core, then walking, escapes the well"); }
  { auto a=make(3.f); const int h=a->players[0].health; stepN(*a,idle(1u),150);
    require(a->wellCoreHits>=2 && a->players[0].health<h,"a player who stays in is dragged to the core and crushed");
    require(a->wellCoreHits<=150/GoldenChicken::kBlackHoleCoreInterval+1 && a->players[0].health>0,"the crush is bounded (one 6-point hit per 45 ticks; the existing Phase 2 flame aura adds its own), not an instant wipe"); }
  { auto a=make(1.3f); auto roll=idle(1u); roll[0].x=1.f; roll[0].dodge=true; const int h=a->players[0].health; stepN(*a,roll,1);
    require(a->players[0].health==h,"a dodging player is never crushed"); }
  // Unhardened: the old numbers, untouched.
  { Arena a(true); a.setPresence(1); a.boss.phase=2; a.boss.state=BossState::Execute; a.boss.attack=BossAttack::BlackHole; a.boss.timer=1000; a.boss.blackHoleActive=true; a.boss.x=a.boss.blackHoleX=0; a.boss.z=a.boss.blackHoleZ=0;
    a.players[0].x=2.5f; a.players[0].z=0; a.step(idle(1u)); require(std::abs(a.players[0].x-(2.5f-GoldenChicken::kBlackHolePull))<1e-5f,"unhardened: the flat 0.05/tick pull is unchanged");
    Arena b(true); b.setPresence(1); b.boss=a.boss; b.players[0].x=4.f; b.players[0].z=0; b.step(idle(1u)); require(b.players[0].x==4.f,"unhardened: radius 3 is unchanged"); }
 }
 // ---- Phase 3 Arena Cluck: timing, the boom, the shake ----
 {
  GoldenChicken b; b.pressureAttacks=true; b.enterPoltriumph();
  std::array<CombatantView,12> v{}; v[0]={2,2,true,false,100};
  int firstCluck=-1,idleTicks=0;
  for(int t=0;t<3000 && firstCluck<0;t++) {
   if(b.state!=BossState::Telegraph && b.state!=BossState::Execute) ++idleTicks;
   b.step(v);
   if(b.state==BossState::Telegraph && b.attack==BossAttack::ArenaCluck) firstCluck=t;
  }
  require(firstCluck>0,"Phase 3 forces an Arena Cluck");
  require(idleTicks>=GoldenChicken::kArenaCluckInterval,"the cluck waits out its 540-tick clock (every now and then, not every attack)");
  require(b.timer==GoldenChicken::telegraphTicks(BossAttack::ArenaCluck) && b.timer==50,"a 50-tick windup precedes the boom");
  require(b.pressureCallout,"the windup raises the text callout");
  require(b.arenaCluckCountdown==GoldenChicken::kArenaCluckInterval,"the clock restarts");
  GoldenChicken p1; p1.pressureAttacks=true; p1.phase=1; for(int t=0;t<3000;t++) { p1.step(v); require(p1.attack!=BossAttack::ArenaCluck,"the cluck belongs to Phase 3 only"); }
  GoldenChicken plain; plain.enterPoltriumph(); for(int t=0;t<3000;t++) { plain.step(v); require(plain.attack!=BossAttack::ArenaCluck,"no cluck with the gate off"); }
 }
 {
  auto a=hardArena(7u,3,BossAttack::ArenaCluck);
  a->players[0].x=-8.f; a->players[0].z=4.f; a->players[1].x=8.f; a->players[1].z=-4.f; a->players[2].x=3.f; a->players[2].z=3.f;
  auto in=idle(7u); stepN(*a,in,1);
  auto boom=in; boom[2].dodge=true; boom[2].x=1.f; a->clearEvents(); a->step(boom);
  require(a->boss.arenaCluckBoom() && a->arenaCluckBooms==1,"the boom lands on Execute tick 1");
  for(int i=0;i<3;i++) require((a->players[i].events&(65536u|32768u))==(65536u|32768u),"everyone hears the cluck (65536) and feels the ground slam (32768), anywhere in the arena");
  require(a->players[0].health<100 && a->players[1].health<100,"the boom reaches both far corners");
  require(a->players[0].stunTicks>0 && a->players[1].stunTicks>0,"the boom staggers");
  require(a->players[2].health==100 && a->players[2].stunTicks==0,"dodging as it lands avoids the boom");
  require(a->cluckShakeRequest==GoldenChicken::kArenaCluckShakeTicks,"the boom asks for a 40-tick arena shake");
  const int h0=a->players[0].health; a->boss.elapsed=0; a->boss.state=BossState::Execute; stepN(*a,in,1); // a held boss can sit on tick 1 twice
  require(a->players[0].health==h0 && a->arenaCluckBooms==1,"the boom resolves once per attack");
 }
 // Session: the boom shakes the camera, and the callout is words, not color.
 {
  auto s=std::make_unique<Session>(); s->setChickenPressure(true);
  s->arena.cluckShakeRequest=GoldenChicken::kArenaCluckShakeTicks; s->arena.boss.attack=BossAttack::ArenaCluck; s->arena.boss.pressureCallout=true;
  s->afterChickenPressureStep();
  require(s->camera.shakeTicks==GoldenChicken::kArenaCluckShakeTicks && s->camera.shakeMagnitude==GoldenChicken::kArenaCluckShake,"the Session turns the boom into a camera shake");
  require(s->arena.cluckShakeRequest==0 && !s->arena.boss.pressureCallout,"each request is drained once");
  require(s->ambientText.find("LOUD CLUCK")!=std::string::npos && s->ambientText.find("DODGE")!=std::string::npos,"the cluck callout names the attack and the counter in words");
  for(auto a:{BossAttack::WingSweep,BossAttack::BlackHole,BossAttack::ArenaCluck}) { const std::string t=Session::chickenPressureCallout(a); require(t.find("DODGE")!=std::string::npos,"every hardened callout says when to dodge"); require(t.find("red")==std::string::npos && t.find("green")==std::string::npos,"no callout leans on red or green"); }
 }
 // ---- Telegraphs are drawn shapes, and the drawn wedge is exactly the hit ----
 {
  GoldenChicken b; b.pressureAttacks=true; b.phase=1; b.x=0; b.z=0; b.directionX=0; b.directionZ=1; b.attack=BossAttack::WingSweep; b.state=BossState::Telegraph;
  auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].kind==ZoneKind::Wedge && z.shapes[0].param>0 && z.shapes[0].param<1,"the wing telegraph is a wedge (shape, not hue)");
  b.state=BossState::Execute; b.elapsed=1; int inside=0,mismatch=0;
  // Hold the zones by value: binding a reference into the visibleZones()
  // temporary dangles (UB) and read garbage shape fields in this loop.
  const auto execZones=b.visibleZones();
  for(int ix=-30;ix<=30;ix++) for(int iz=-30;iz<=30;iz++) { const float px=ix*.1f,pz=iz*.1f; const bool hit=b.wingStrikes(px,pz);
   const auto& s=execZones.shapes[0]; const float dx=px-s.x,dz=pz-s.z,d2=dx*dx+dz*dz; const bool drawn=d2>.25f && d2<=s.radius*s.radius && dx*s.x2+dz*s.z2>=s.param*std::sqrt(d2);
   if(hit) ++inside; if(hit && !drawn) ++mismatch; }
  require(inside>100 && mismatch==0,"every point the wing strikes lies inside the drawn wedge");
  b.elapsed=15; z=b.visibleZones(); require(z.count==1 && z.shapes[0].kind==ZoneKind::Circle && z.shapes[0].radius==b.wingShockRadius(),"the shock ring is drawn at its live radius");
  b.attack=BossAttack::ArenaCluck; b.state=BossState::Telegraph; z=b.visibleZones(); require(z.count==1 && z.shapes[0].radius>=20.f,"the cluck's zone covers the whole arena: only a dodge avoids it");
 }
 // ---- Save: a checkpoint mid-attack restores; the transient grip is dropped, never stranded ----
 {
  for(auto atk:{BossAttack::WingSweep,BossAttack::ArenaCluck}) {
   auto a=hardArena(1u,atk==BossAttack::WingSweep?1:3,atk); a->players[0].x=0; a->players[0].z=-.4f; stepN(*a,idle(1u),2);
   const std::string text=saveArenaState(*a); Arena r; require(loadArenaState(text,r),"a save taken mid-attack loads (RTARENA v7, attack 28/29 accepted)");
   require(r.boss.attack==atk && r.boss.wingCaughtMask==0 && r.flingTicks[0]==0 && !r.chickenPressureEnabled,"the restore keeps the attack and drops the transient grip");
  }
 }
 // ---- Companions are pressured too, and the intended loss still lands ----
 {
  // A host-only MEASUREMENT (not device feel): per phase, 24 seeds x 3600
  // ticks, gate off vs on, a scripted human who throws at the boss plus
  // Theo and Wren under their normal AI. HP is refilled every tick so
  // nobody dies and the number is pure incoming pressure; boss HP is
  // pinned so the phase holds; boss damage dealt is the party's output.
  // Only robust facts are asserted: every new mechanic lands on the
  // companions (slots 1-2), and the Phase 3 cluck adds pressure. The
  // rest is printed for the PR; it is seed-noisy at this sample size.
  constexpr int kSeeds=24;
  long base[4]{},hard[4]{},crewBase[4]{},crewHard[4]{},dealtBase[4]{},dealtHard[4]{};
  long crewWing=0,crewRing=0,crewCore=0,crewBoom=0;
  for(int pass=0;pass<2;pass++) for(int ph=1;ph<=3;ph++) for(int k=0;k<kSeeds;k++) {
   auto s=std::make_unique<Session>(); s->setSoloOptions(true,false); s->setChickenPressure(pass==1);
   s->opening.stage=OpeningStage::Fight; s->startHungryFight(1u);
   require(s->companions.mask==6u,"Theo and Wren fight beside the human");
   s->arena.boss.seed=1000u+static_cast<unsigned>(k)*7919u; if(ph==2) s->arena.boss.enterPhoenix(); if(ph==3) s->arena.boss.enterPoltriumph();
   auto in=idle(1u);
   for(int t=0;t<3600;t++) {
    s->arena.targetHealth=s->arena.phaseMaxHealth; s->blackHoleQteFired=true; s->closeQteCooldown=1000000;
    for(int i=0;i<3;i++) { s->arena.players[i].health=100; s->arena.players[i].poisonDoses=0; }
    in[0].aimX=s->arena.boss.x-s->arena.players[0].x; in[0].aimZ=s->arena.boss.z-s->arena.players[0].z; in[0].fire=(t%20==0); in[0].collect=(t%20==10);
    s->step(in,1u);
    const auto& b=s->arena.boss;
    (pass?dealtHard:dealtBase)[ph]+=s->arena.phaseMaxHealth-s->arena.targetHealth;
    long& all=(pass?hard:base)[ph]; long& crew=(pass?crewHard:crewBase)[ph];
    for(int i=0;i<3;i++) { const long lost=100-s->arena.players[i].health; all+=lost; if(i>0) crew+=lost;
     if(pass==1 && i>0 && lost>0 && b.state==BossState::Execute) {
      if(b.attack==BossAttack::WingSweep && b.elapsed==1 && (b.hitMask&(1u<<i))) ++crewWing;
      if(b.attack==BossAttack::WingSweep && (b.wingShockMask&(1u<<i)) && b.wingShockHits(s->arena.players[i].x,s->arena.players[i].z)) ++crewRing;
      if(b.attack==BossAttack::ArenaCluck && b.elapsed==1) ++crewBoom;
     }
     if(pass==1 && i>0 && s->arena.wellCoreCooldown[static_cast<std::size_t>(i)]==GoldenChicken::kBlackHoleCoreInterval) ++crewCore;
    }
   }
  }
  for(int ph=1;ph<=3;ph++) std::cout<<"MEASURE phase "<<ph<<" ("<<kSeeds<<" seeds x 3600 ticks, human + Theo + Wren): party damage taken, gate off "<<base[ph]<<" -> on "<<hard[ph]<<" ("<<hard[ph]*100/base[ph]<<"%); companions "<<crewBase[ph]<<" -> "<<crewHard[ph]<<"; party damage dealt to the boss "<<dealtBase[ph]<<" -> "<<dealtHard[ph]<<" ("<<dealtHard[ph]*100/dealtBase[ph]<<"%)\n";
  std::cout<<"MEASURE companion hits by the new mechanics: wing strike "<<crewWing<<", shock ring "<<crewRing<<", black hole core "<<crewCore<<", cluck boom "<<crewBoom<<"\n";
  require(crewWing>0 && crewRing>0 && crewCore>0 && crewBoom>0,"every new mechanic lands on the companions too");
  require(hard[3]>base[3] && crewHard[3]>crewBase[3],"the Phase 3 cluck adds pressure on the party and the companions");
 }
 {
  // The intended loss: an idle human with Theo and Wren, gate on, opening
  // fight. The party must still be wiped, the Defeat observed, and Chef
  // Geno's lesson delivered; no soft-lock on the way.
  long ticksOn=-1,ticksOff=-1;
  for(int pass=0;pass<2;pass++) {
   auto s=std::make_unique<Session>(); s->setSoloOptions(true,false); s->setChickenPressure(pass==1);
   s->opening.stage=OpeningStage::Fight; s->startHungryFight(1u); s->progress.beginRun(RunKind::Opening);
   const auto in=idle(1u); long t=0;
   for(;t<60000 && s->progress.result!=RunResult::Defeat;t++) s->step(in,1u);
   (pass?ticksOn:ticksOff)=s->progress.result==RunResult::Defeat?t:-1;
   if(pass==1) {
    require(s->progress.result==RunResult::Defeat,"the hardened opening fight still ends in the intended loss");
    for(int k=0;k<15 && !s->genoScene.active;k++) s->step(in,1u);
    for(int k=0;k<390;k++) s->step(in,1u);
    auto confirm=in; confirm[0].interact=true; s->step(confirm,1u); s->step(in,1u);
    require(s->world.exploring && s->world.area==AreaId::Market,"after the loss the party is outside in the Market");
    require(s->progress.genoGreeted && s->ambientText.find("Chef Geno")!=std::string::npos,"Chef Geno's lesson follows the hardened loss");
   }
  }
  std::cout<<"MEASURE idle human + Theo + Wren, ticks to the intended loss: gate off "<<ticksOff<<", gate on "<<ticksOn<<"\n";
 }
 std::cout<<"chicken-hardening: ALL GREEN ("<<checks<<" checks)\n";
 return 0;
}
