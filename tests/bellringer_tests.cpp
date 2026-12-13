// The Bellringer (College of the Holy Cross, regional chicken 10,
// Fourteen Seals M8): the boss state machine (Bell Interference,
// Tolling Silence, Resonant Floor), the RegionalBossEncounter wrapper,
// the Holy Cross bell tower trigger on Worcester Common's south-west
// side, the regional revive, and the resonance seal.
#include <iostream>
#include <string>
#include "../gameplay/boss_encounter.h"
#include "../gameplay/bosses/bellringer.h"
#include "../gameplay/boss_progress.h"
#include "../gameplay/boss_registry.h"
#include "../gameplay/cinematic.h"
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static std::array<CombatantView,12> viewsAt(float x,float z) {
 std::array<CombatantView,12> v{};
 v[0]={x,z,true,false,100};
 return v;
}
// Drive a Bellringer to a chosen attack's Execute phase with the
// telegraph already set up for a target at (0, 3.5).
static void forceTelegraph(Bellringer& w,BellringerAttack a) {
 w.state=BossState::Telegraph; w.attack=a; w.timer=1; w.target=0; w.elapsed=0; w.hitMask=0;
 w.directionX=0; w.directionZ=1;
 if(a==BellringerAttack::BellInterference) {
  w.waveRadius=0.f;
 } else if(a==BellringerAttack::TollingSilence) {
  w.silenceX=0; w.silenceZ=3.5f;
 } else {
  w.floorX=0; w.floorZ=3.5f;
 }
}
static void forceExecute(Bellringer& w,BellringerAttack a,int elapsed) {
 forceTelegraph(w,a);
 w.state=BossState::Execute; w.elapsed=elapsed; w.timer=10; w.impact=false;
 if(a==BellringerAttack::BellInterference) { w.impact=true; w.waveRadius=Bellringer::kWaveMaxRadius*static_cast<float>(elapsed)/90.f; }
}
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static void resolveIntro(Session& s,unsigned presence) {
 int qt=0; for(;qt<1500 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.step(idle(),presence);
 require(s.cinematic.state==QteState::AwaitingInput,"the intro prompt opens");
 auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,presence);
 qt=0; for(;qt<1000 && s.cinematicDef!=nullptr;qt++) s.step(idle(),presence);
 require(s.cinematicDef==nullptr,"the intro finishes");
}
int main() {
 // --- Registry: the boss's timings and damage match the attack defs ---
 {
  const AttackDef* bell=attackDef("bell_interference");
  const AttackDef* toll=attackDef("tolling_silence");
  const AttackDef* floor=attackDef("resonant_floor");
  require(bell && toll && floor,"the three Bellringer attacks exist in the registry");
  require(Bellringer::telegraphTicks(BellringerAttack::BellInterference)==bell->telegraphTicks && Bellringer::executeTicks(BellringerAttack::BellInterference)==bell->executionTicks && Bellringer::recoveryTicks(BellringerAttack::BellInterference)==bell->recoveryTicks,"Bell Interference timings match the registry (60/90/45)");
  require(Bellringer::telegraphTicks(BellringerAttack::TollingSilence)==toll->telegraphTicks && Bellringer::executeTicks(BellringerAttack::TollingSilence)==toll->executionTicks && Bellringer::recoveryTicks(BellringerAttack::TollingSilence)==toll->recoveryTicks,"Tolling Silence timings match the registry (45/60/30)");
  require(Bellringer::telegraphTicks(BellringerAttack::ResonantFloor)==floor->telegraphTicks && Bellringer::executeTicks(BellringerAttack::ResonantFloor)==floor->executionTicks && Bellringer::recoveryTicks(BellringerAttack::ResonantFloor)==floor->recoveryTicks,"Resonant Floor timings match the registry (60/90/45)");
  Bellringer w; w.attack=BellringerAttack::BellInterference; require(w.damage()==bell->baseDamage && bell->baseDamage==18,"Bell Interference deals 18");
  w.attack=BellringerAttack::TollingSilence; require(w.damage()==toll->baseDamage && toll->baseDamage==0,"Tolling Silence deals 0");
  w.attack=BellringerAttack::ResonantFloor; require(w.damage()==floor->baseDamage && floor->baseDamage==15,"Resonant Floor deals 15");
  const BossDef* def=bossDefByIdStr("bellringer");
  require(def && std::string(def->seal)=="resonance_seal" && std::string(def->district)=="College of the Holy Cross" && def->attackCount==3,"the registry row names the resonance seal, the College of the Holy Cross, and three attacks");
  require(validBossRegistry(),"the boss registry validates with the Bellringer");
 }
 // --- State machine: Approach -> Telegraph -> Execute -> Recovery -> Approach ---
 {
  Bellringer w;
  require(w.state==BossState::Approach && w.x==0 && w.z==-2,"the Bellringer starts in Approach at (0,-2)");
  for(int i=0;i<60;i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Telegraph,"Approach ends in Telegraph after 60 ticks");
  require(w.timer==Bellringer::telegraphTicks(w.attack),"telegraph timer matches the chosen attack");
  for(int i=0;i<Bellringer::telegraphTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Execute,"telegraph ends in Execute");
  for(int i=0;i<Bellringer::executeTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Recovery,"execute ends in Recovery");
  for(int i=0;i<Bellringer::recoveryTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Approach,"recovery ends in Approach");
  // Attack selection never repeats the previous attack.
  Bellringer v; auto views=viewsAt(0,3.5f); BellringerAttack last=BellringerAttack::BellInterference;
  for(int k=0;k<12;k++) {
   BellringerAttack next=bellringerSelectAttack(v,views,0,last);
   require(next!=last,"attack selection never repeats the previous attack");
   last=next;
  }
 }
 // --- Bell Interference: the ring expands from the boss; on the ring is dangerous, off it is safe ---
 {
  Bellringer w;
  forceTelegraph(w,BellringerAttack::BellInterference);
  require(w.waveRadius==0.f,"the wave starts at the boss (radius 0)");
  w.step(viewsAt(0,3.5f)); // telegraph timer 1 -> Execute
  require(w.state==BossState::Execute,"the telegraph ends in Execute");
  require(w.impact,"the wave is live for the whole execute");
  // The wave expands during the execute.
  float before=w.waveRadius;
  w.step(viewsAt(0,3.5f));
  require(w.waveRadius>before,"the wave expands during the execute");
  require(w.waveRadius<=Bellringer::kWaveMaxRadius,"the wave never exceeds radius 6");
  BellringerEncounter e{BossId::Bellringer,750,350,1};
  auto& w2=e.boss; auto& p0=e.arena.players[0];
  // The boss starts at (0,-2); put the player at distance 3 from the boss (on the ring at radius 3).
  forceExecute(w2,BellringerAttack::BellInterference,45); // waveRadius = 6*45/90 = 3
  p0.x=0; p0.z=1; // distance from the boss (0,-2) is 3, on the ring
  e.step(idle());
  require(p0.health==82,"a player on the ring takes 18 once per ring");
  BellringerEncounter e2{BossId::Bellringer,750,350,1};
  auto& w3=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w3,BellringerAttack::BellInterference,45);
  q0.x=0; q0.z=0; // distance from the boss is 2, inside the ring (safe)
  e2.step(idle());
  require(q0.health==100,"a player inside the ring takes nothing");
  BellringerEncounter e3{BossId::Bellringer,750,350,1};
  auto& w4=e3.boss; auto& r0=e3.arena.players[0];
  forceExecute(w4,BellringerAttack::BellInterference,45);
  r0.x=0; r0.z=4.5f; // distance from the boss is 6.5, outside the ring (safe)
  e3.step(idle());
  require(r0.health==100,"a player outside the ring takes nothing");
  require(w4.damage()==18,"Bell Interference deals 18");
 }
 // --- Tolling Silence: the silence zone discharges at tick 45 (0 damage) and shoves; outside it is safe ---
 {
  BellringerEncounter e{BossId::Bellringer,750,350,1};
  auto& w=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w,BellringerAttack::TollingSilence,44);
  p0.x=0; p0.z=3.5f; // in the silence zone
  float beforeX=p0.x, beforeZ=p0.z;
  e.step(idle());
  require(w.impact && p0.health==100,"a player in the silence zone takes no damage (the toll is a shove, not a hit)");
  require((p0.x!=beforeX || p0.z!=beforeZ),"a player in the silence zone is shoved by the toll");
  BellringerEncounter e2{BossId::Bellringer,750,350,1};
  auto& w2=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w2,BellringerAttack::TollingSilence,44);
  q0.x=0; q0.z=0; // out of the silence zone
  e2.step(idle());
  require(q0.health==100 && q0.x==0 && q0.z==0,"a player out of the silence zone takes nothing and is not shoved");
  require(w2.damage()==0,"Tolling Silence deals 0");
  // The silence grabs (shoves) only during its own execute.
  Bellringer w3;
  forceExecute(w3,BellringerAttack::TollingSilence,10);
  require(w3.grabs(),"the silence grabs during its execute");
  Bellringer w4;
  forceExecute(w4,BellringerAttack::ResonantFloor,10);
  require(!w4.grabs(),"the floor does not grab");
 }
 // --- Resonant Floor: the large zone discharges at tick 45; outside it is safe ---
 {
  BellringerEncounter e{BossId::Bellringer,750,350,1};
  auto& w=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w,BellringerAttack::ResonantFloor,44);
  p0.x=0; p0.z=3.5f; // on the resonant floor
  e.step(idle());
  require(w.impact && p0.health==85,"a player on the resonant floor takes 15 when it discharges");
  BellringerEncounter e2{BossId::Bellringer,750,350,1};
  auto& w2=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w2,BellringerAttack::ResonantFloor,44);
  q0.x=0; q0.z=0; // off the resonant floor (3.5 from the center, radius 3)
  e2.step(idle());
  require(q0.health==100,"a player off the resonant floor takes nothing");
  require(w2.damage()==15,"Resonant Floor deals 15");
 }
 // --- Encounter: HP scales with the party; eggs damage the boss; defeat ends the fight ---
 {
  BellringerEncounter solo{BossId::Bellringer,750,350,1};
  require(solo.bossMaxHealth==750,"solo Bellringer has 750 HP");
  BellringerEncounter quad{BossId::Bellringer,750,350,15};
  require(quad.bossMaxHealth==1800,"four-player Bellringer has 1800 HP");
  require(!quad.boss.stuns() && !quad.boss.poisons(),"the Bellringer neither stuns nor poisons");
  require(!quad.boss.ventPanelAt(0,0) && !quad.boss.suctionActive(),"the Bellringer has no vent or suction mechanic");
  BellringerEncounter e{BossId::Bellringer,750,350,1};
  e.bossHealth=5; e.boss.x=0; e.boss.z=-2;
  auto& p0=e.arena.players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto fire=idle(); fire[0].fire=true; e.step(fire);
  for(int i=0;i<60 && !e.defeated;i++) e.step(idle());
  require(e.defeated && e.boss.state==BossState::Defeated,"the killing egg defeats the Bellringer");
 }
 // --- World trigger: the bell tower on Worcester Common's south-west side starts the fight ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon,1);
  s.step(idle(),1); // clear the post-enter hold
  s.world.walkers[0].x=-4; s.world.walkers[0].z=7.98f;
  auto press=idle(); press[0].interact=true;
  s.step(press,1);
  require(!s.regionalActive() && s.shopVisit.active && s.shopVisit.boss==BossId::Bellringer,"the first Square at the bell tower steps inside the shop");
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);} s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // walk to the counter, menu, order
  require(s.regionalActive() && s.regional->id()==BossId::Bellringer,"Square at the bell tower starts the Bellringer fight");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::Bellringer)].discovered,"the fight marks the Bellringer discovered");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::Bellringer)].encountered,"the fight marks the Bellringer encountered");
  require(bossMapArea(BossId::Bellringer)==AreaId::WorcesterCommon,"the Bellringer maps to Worcester Common");
  // C2: the guide carries the discovery mask from bossProgress (the
  // fight above marked this boss discovered), so the challenge line
  // shows through the real derivation, not a bare worldText call.
  const std::string text=s.explorationGuideText(1);
  require(text.find("Bellringer returns every echo")!=std::string::npos,"Worcester Common names the bell tower challenge");
  require(validCinematicRegistry(),"the cinematic registry validates with the bellringer_intro");
  require(cinematicDefById("bellringer_intro")!=nullptr,"the bellringer_intro cinematic exists");
  // The geometry hall (0,8.48) still works: it sits 4.27 from the bell tower trigger.
  Session s2; exploreIn(s2,AreaId::WorcesterCommon,1);
  s2.step(idle(),1);
  s2.world.walkers[0].x=0; s2.world.walkers[0].z=6.68f;
  auto press2=idle(); press2[0].interact=true;
  s2.step(press2,1);
  require(!s2.regionalActive() && s2.shopVisit.active && s2.shopVisit.boss==BossId::ChalkComb,"the first Square at the geometry hall steps inside the ChalkComb shop");
  for(int t=0;t<1500 && s2.shopVisit.active && !s2.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s2.shopVisit.x[0],-1.f,1.f);s2.step(w,1);} s2.step(idle(),1); s2.step(press2,1); s2.step(idle(),1); s2.step(press2,1); // walk to the counter, menu, order
  require(s2.regionalActive() && s2.regional->id()==BossId::ChalkComb,"Square at the geometry hall starts the Chalk Comb fight, not the Bellringer");
 }
 // --- Victory: defeat + liberation + the resonance seal; the seal count grows ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon,1);
  require(s.startRegionalFight(BossId::Bellringer,1),"the Bellringer fight starts");
  resolveIntro(s,1);
  s.regional->setBossHealth(1);
  auto& p0=s.regional->arena().players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto fire=idle(); fire[0].fire=true; s.step(fire,1);
  for(int i=0;i<300 && s.regionalActive();i++) s.step(idle(),1);
  require(!s.regionalActive(),"victory ends the fight");
  const auto& rec=s.bossProgress.bosses[static_cast<std::size_t>(BossId::Bellringer)];
  require(rec.defeated && rec.restaurantLiberated && rec.rewardClaimed,"victory records defeat, liberation, and the reward");
  require(sealCount(s.bossProgress)==1,"one seal after the first regional victory");
  const std::string saved=saveBossProgress(s.bossProgress);
  BossProgress loaded{}; require(loadBossProgress(saved,loaded),"RTBOSS round-trips the Bellringer victory");
  require(loaded.bosses[static_cast<std::size_t>(BossId::Bellringer)].defeated,"the loaded record keeps the Bellringer defeated");
  require(sealCount(loaded)==1,"the loaded record keeps one seal");
  // A beaten Bellringer cannot be challenged again.
  Session s2; exploreIn(s2,AreaId::WorcesterCommon,1);
  s2.bossProgress=s.bossProgress;
  s2.step(idle(),1);
  s2.world.walkers[0].x=-4; s2.world.walkers[0].z=7.98f;
  auto press=idle(); press[0].interact=true;
  s2.step(press,1);
  require(!s2.regionalActive(),"a beaten Bellringer cannot be challenged again");
 }
 // --- A12 (Batch C): visibleZone draws the danger the sim deals ---
 {
  // Approach: no zone for any attack.
  Bellringer fresh;
  require(fresh.visibleZone().kind==BellringerZone::None,"no zone in Approach");
  // Telegraph: every attack shows its ground. Fight-feel 2026-12-09:
  // the wave telegraph draws a static ring at maximum radius (the
  // full ground the wave will cross), not nothing.
  Bellringer wt; forceTelegraph(wt,BellringerAttack::BellInterference);
  const auto wtz=wt.visibleZone();
  require(wtz.kind==BellringerZone::Wave && wtz.radius==Bellringer::kWaveMaxRadius,"the wave zone shows at max radius during the Bell Interference telegraph");
  Bellringer st; forceTelegraph(st,BellringerAttack::TollingSilence);
  const auto sz=st.visibleZone();
  require(sz.kind==BellringerZone::Silence && sz.x==0 && sz.z==3.5f && sz.radius==Bellringer::kSilenceRadius,"the silence zone shows during its telegraph, at the target, radius 2.5");
  Bellringer ft; forceTelegraph(ft,BellringerAttack::ResonantFloor);
  const auto fz=ft.visibleZone();
  require(fz.kind==BellringerZone::Floor && fz.x==0 && fz.z==3.5f && fz.radius==Bellringer::kFloorRadius,"the floor zone shows during its telegraph, at the target, radius 3");
  // Execute: the wave tracks the expanding radius from the boss.
  Bellringer we; forceExecute(we,BellringerAttack::BellInterference,45);
  const auto wz=we.visibleZone();
  require(wz.kind==BellringerZone::Wave && wz.x==we.x && wz.z==we.z && wz.radius==3.f,"the wave zone tracks the expanding ring at radius 3 halfway through the execute");
  require(we.onWave(0,1),"the drawn wave radius agrees with the danger predicate (a player on the ring is on the wave)");
  require(!we.onWave(0,0),"a player inside the drawn wave is off the wave");
  // Execute: the placed zones show until the discharge tick, then hide.
  Bellringer se; forceExecute(se,BellringerAttack::TollingSilence,10);
  require(se.visibleZone().kind==BellringerZone::Silence,"the silence zone shows during the pre-discharge execute");
  require(se.inSilence(0,3.5f),"the drawn silence center agrees with the danger predicate");
  Bellringer se44; forceExecute(se44,BellringerAttack::TollingSilence,44);
  require(se44.visibleZone().kind==BellringerZone::Silence,"the silence zone still shows on the tick before discharge");
  Bellringer se45; forceExecute(se45,BellringerAttack::TollingSilence,45);
  require(se45.visibleZone().kind==BellringerZone::None,"the silence zone hides at the discharge tick");
  Bellringer se46; forceExecute(se46,BellringerAttack::TollingSilence,46);
  require(se46.visibleZone().kind==BellringerZone::None,"the silence zone stays hidden after discharge");
  Bellringer fe; forceExecute(fe,BellringerAttack::ResonantFloor,10);
  require(fe.visibleZone().kind==BellringerZone::Floor,"the floor zone shows during the pre-discharge execute");
  require(fe.onFloor(0,3.5f),"the drawn floor center agrees with the danger predicate");
  Bellringer fe45; forceExecute(fe45,BellringerAttack::ResonantFloor,45);
  require(fe45.visibleZone().kind==BellringerZone::None,"the floor zone hides at the discharge tick");
  // Recovery and Defeated: no zone for any attack.
  for(auto a:{BellringerAttack::BellInterference,BellringerAttack::TollingSilence,BellringerAttack::ResonantFloor}) {
   Bellringer r; forceExecute(r,a,10); r.state=BossState::Recovery;
   require(r.visibleZone().kind==BellringerZone::None,"no zone in Recovery");
   Bellringer d; forceExecute(d,a,10); d.defeat();
   require(d.visibleZone().kind==BellringerZone::None,"no zone when Defeated");
  }
  // Live step-through: the zone kind follows the selected attack
  // through Telegraph and Execute, whatever the selection picks.
  Bellringer live;
  for(int i=0;i<60;i++) live.step(viewsAt(0,3.5f));
  require(live.state==BossState::Telegraph,"the live Bellringer reaches Telegraph");
  const auto tz=live.visibleZone();
  if(live.attack==BellringerAttack::BellInterference) require(tz.kind==BellringerZone::Wave && tz.radius==Bellringer::kWaveMaxRadius,"the live telegraph shows the wave zone at max radius");
  else if(live.attack==BellringerAttack::TollingSilence) require(tz.kind==BellringerZone::Silence && tz.x==0 && tz.z==3.5f,"the live telegraph shows the silence zone at the target");
  else require(tz.kind==BellringerZone::Floor && tz.x==0 && tz.z==3.5f,"the live telegraph shows the floor zone at the target");
  for(int i=0;i<Bellringer::telegraphTicks(live.attack);i++) live.step(viewsAt(0,3.5f));
  require(live.state==BossState::Execute,"the live Bellringer reaches Execute");
  const auto ez=live.visibleZone();
  if(live.attack==BellringerAttack::BellInterference) require(ez.kind==BellringerZone::Wave && ez.radius==live.waveRadius,"the live execute shows the wave at the sim radius");
  else if(live.attack==BellringerAttack::TollingSilence) require(ez.kind==BellringerZone::Silence,"the live execute shows the silence zone before discharge");
  else require(ez.kind==BellringerZone::Floor,"the live execute shows the floor zone before discharge");
 }
 std::cout<<"bellringer checks="<<checks<<" PASS; yamabiko (the echo made visible, no sound-only cues), the Holy Cross bell tower trigger on Worcester Common's south-west side, the resonance seal; no device tests\n";
 return 0;
}
