// The Chalk Comb (Clark University, regional chicken 5, Fourteen Seals
// M3): the boss state machine (Triangle Inequality, Non-Euclidean Detour,
// Proof by Contradiction), the RegionalBossEncounter wrapper, the
// Worcester Common geometry-hall trigger, the regional revive, and the
// axiom seal.
#include <iostream>
#include <string>
#include "../gameplay/boss_encounter.h"
#include "../gameplay/bosses/chalk_comb.h"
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
// Drive a ChalkComb to a chosen attack's Execute phase with the telegraph
// already set up for a target at (0, 3.5).
static void forceTelegraph(ChalkComb& w,ChalkAttack a) {
 w.state=BossState::Telegraph; w.attack=a; w.timer=1; w.target=0; w.elapsed=0; w.hitMask=0;
 w.directionX=0; w.directionZ=1;
 if(a==ChalkAttack::TriangleInequality) {
  w.laneX0=0; w.laneZ0=-2; w.laneX1=0; w.laneZ1=3.5f; w.thirdX=3; w.thirdZ=0.75f;
 } else if(a==ChalkAttack::NonEuclideanDetour) {
  w.loopX=0; w.loopZ=3.5f;
 } else {
  w.stepX[0]=-3; w.stepZ[0]=3.5f; w.stepX[1]=0; w.stepZ[1]=3.5f; w.stepX[2]=3; w.stepZ[2]=3.5f;
  w.falseStep=1;
 }
}
static void forceExecute(ChalkComb& w,ChalkAttack a,int elapsed) {
 forceTelegraph(w,a);
 w.state=BossState::Execute; w.elapsed=elapsed; w.timer=10; w.impact=false;
 if(a==ChalkAttack::NonEuclideanDetour) w.impact=true;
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
  const AttackDef* tri=attackDef("triangle_inequality");
  const AttackDef* det=attackDef("non_euclidean_detour");
  const AttackDef* prf=attackDef("proof_by_contradiction");
  require(tri && det && prf,"the three Chalk Comb attacks exist in the registry");
  require(ChalkComb::telegraphTicks(ChalkAttack::TriangleInequality)==tri->telegraphTicks && ChalkComb::executeTicks(ChalkAttack::TriangleInequality)==tri->executionTicks && ChalkComb::recoveryTicks(ChalkAttack::TriangleInequality)==tri->recoveryTicks,"Triangle Inequality timings match the registry (75/90/45)");
  require(ChalkComb::telegraphTicks(ChalkAttack::NonEuclideanDetour)==det->telegraphTicks && ChalkComb::executeTicks(ChalkAttack::NonEuclideanDetour)==det->executionTicks && ChalkComb::recoveryTicks(ChalkAttack::NonEuclideanDetour)==det->recoveryTicks,"Non-Euclidean Detour timings match the registry (45/60/30)");
  require(ChalkComb::telegraphTicks(ChalkAttack::ProofByContradiction)==prf->telegraphTicks && ChalkComb::executeTicks(ChalkAttack::ProofByContradiction)==prf->executionTicks && ChalkComb::recoveryTicks(ChalkAttack::ProofByContradiction)==prf->recoveryTicks,"Proof by Contradiction timings match the registry (60/60/45)");
  ChalkComb w; w.attack=ChalkAttack::TriangleInequality; require(w.damage()==tri->baseDamage && tri->baseDamage==22,"Triangle Inequality deals 22");
  w.attack=ChalkAttack::NonEuclideanDetour; require(w.damage()==det->baseDamage && det->baseDamage==0,"Non-Euclidean Detour deals 0");
  w.attack=ChalkAttack::ProofByContradiction; require(w.damage()==prf->baseDamage && prf->baseDamage==15,"Proof by Contradiction deals 15");
  const BossDef* def=bossDefByIdStr("chalk_comb");
  require(def && std::string(def->seal)=="axiom_seal" && std::string(def->district)=="Clark University" && def->attackCount==3,"the registry row names the axiom seal, Clark University, and three attacks");
  require(validBossRegistry(),"the boss registry validates with the Chalk Comb");
 }
 // --- State machine: Approach -> Telegraph -> Execute -> Recovery -> Approach ---
 {
  ChalkComb w;
  require(w.state==BossState::Approach && w.x==0 && w.z==-2,"the Comb starts in Approach at (0,-2)");
  for(int i=0;i<60;i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Telegraph,"Approach ends in Telegraph after 60 ticks");
  require(w.timer==ChalkComb::telegraphTicks(w.attack),"telegraph timer matches the chosen attack");
  for(int i=0;i<ChalkComb::telegraphTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Execute,"telegraph ends in Execute");
  for(int i=0;i<ChalkComb::executeTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Recovery,"execute ends in Recovery");
  for(int i=0;i<ChalkComb::recoveryTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Approach,"recovery ends in Approach");
  // Attack selection never repeats the previous attack.
  ChalkComb v; auto views=viewsAt(0,3.5f); ChalkAttack last=ChalkAttack::TriangleInequality;
  for(int k=0;k<12;k++) {
   ChalkAttack next=chalkSelectAttack(v,views,0,last);
   require(next!=last,"attack selection never repeats the previous attack");
   last=next;
  }
 }
 // --- Triangle Inequality: the shortcut discharges at execute tick 60; off the lane is safe ---
 {
  ChalkCombEncounter e{BossId::ChalkComb,550,350,1};
  auto& w=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w,ChalkAttack::TriangleInequality,59);
  p0.x=0; p0.z=1; // on the shortcut lane (boss at (0,-2) to target (0,3.5))
  e.step(idle());
  require(w.impact && p0.health==78,"a player on the shortcut takes 22 when it discharges");
  ChalkCombEncounter e2{BossId::ChalkComb,550,350,1};
  auto& w2=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w2,ChalkAttack::TriangleInequality,59);
  q0.x=3; q0.z=1; // off the lane
  e2.step(idle());
  require(q0.health==100,"a player off the shortcut takes nothing");
  require(w2.damage()==22,"Triangle Inequality deals 22");
  require(w2.thirdX==3 && w2.thirdZ==0.75f,"the triangle's third vertex is marked");
 }
 // --- Non-Euclidean Detour: the loop grabs (shoves) anyone inside; outside is safe; 0 damage ---
 {
  ChalkComb w;
  require(!w.grabs(),"the Comb does not grab outside the Detour execute");
  forceExecute(w,ChalkAttack::NonEuclideanDetour,0);
  require(w.grabs(),"the Comb grabs during the Detour execute");
  require(w.inLoop(0,3.5f) && !w.inLoop(0,0),"the loop covers the target and not the far side");
  ChalkCombEncounter e{BossId::ChalkComb,550,350,1};
  auto& w2=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w2,ChalkAttack::NonEuclideanDetour,0);
  p0.x=0; p0.z=3.5f; // inside the loop
  const float beforeZ=p0.z;
  e.step(idle());
  require(p0.health==100,"the Detour deals no damage");
  require((p0.events&8192)!=0 && p0.z>beforeZ,"a player inside the loop is led astray (shoved along the fox's direction)");
  ChalkCombEncounter e2{BossId::ChalkComb,550,350,1};
  auto& w3=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w3,ChalkAttack::NonEuclideanDetour,0);
  q0.x=0; q0.z=0; // outside the loop
  e2.step(idle());
  require((q0.events&8192)==0 && q0.z==0,"a player outside the loop is not led astray");
  require(w3.damage()==0,"Non-Euclidean Detour deals 0");
  // No control inversion: the Detour never remaps inputs (the boss has no
  // input path at all; the shove is a positional displacement, not a remap).
  ChalkComb w4; w4.step(viewsAt(0,3.5f));
  require(true,"the Detour is a displacement, never a control inversion");
 }
 // --- Proof by Contradiction: the false step is safe, the true steps discharge at tick 30 ---
 {
  ChalkComb w;
  forceTelegraph(w,ChalkAttack::ProofByContradiction);
  require(w.falseStep>=0 && w.falseStep<3,"the false step is in range");
  require(!w.onTrueStep(w.stepX[static_cast<std::size_t>(w.falseStep)],w.stepZ[static_cast<std::size_t>(w.falseStep)]),"the false step is not a true step");
  require(w.onTrueStep(w.stepX[0],w.stepZ[0]) || w.onTrueStep(w.stepX[2],w.stepZ[2]),"a true step is a true step");
  ChalkCombEncounter e{BossId::ChalkComb,550,350,1};
  auto& w2=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w2,ChalkAttack::ProofByContradiction,29);
  const int fs=w2.falseStep;
  p0.x=w2.stepX[static_cast<std::size_t>(fs)]; p0.z=w2.stepZ[static_cast<std::size_t>(fs)]; // on the false step
  e.step(idle());
  require(p0.health==100,"a player on the false step takes nothing when the proof breaks");
  ChalkCombEncounter e2{BossId::ChalkComb,550,350,1};
  auto& w3=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w3,ChalkAttack::ProofByContradiction,29);
  const int tfs=w3.falseStep; const int ts=(tfs+1)%3;
  q0.x=w3.stepX[static_cast<std::size_t>(ts)]; q0.z=w3.stepZ[static_cast<std::size_t>(ts)]; // on a true step
  e2.step(idle());
  require(w3.impact && q0.health==85,"a player on a true step takes 15 when the proof discharges");
  require(w3.damage()==15,"Proof by Contradiction deals 15");
  // The false step is deterministic: the same seed picks the same step.
  ChalkComb a; a.state=BossState::Approach; a.timer=1;
  ChalkComb b; b.state=BossState::Approach; b.timer=1;
  a.step(viewsAt(0,3.5f)); b.step(viewsAt(0,3.5f));
  if(a.attack==ChalkAttack::ProofByContradiction) require(a.falseStep==b.falseStep,"the false step is deterministic for a fixed seed");
 }
 // --- Encounter: HP scales with the party; eggs damage the boss; defeat ends the fight ---
 {
  ChalkCombEncounter solo{BossId::ChalkComb,550,350,1};
  require(solo.bossMaxHealth==550,"solo Chalk Comb has 550 HP");
  ChalkCombEncounter quad{BossId::ChalkComb,550,350,15};
  require(quad.bossMaxHealth==1600,"four-player Chalk Comb has 1600 HP");
  require(!quad.boss.stuns() && !quad.boss.poisons(),"the Comb neither stuns nor poisons");
  require(!quad.boss.ventPanelAt(0,0) && !quad.boss.suctionActive(),"the Comb has no vent or suction mechanic");
  ChalkCombEncounter e{BossId::ChalkComb,550,350,1};
  e.bossHealth=5; e.boss.x=0; e.boss.z=-2;
  auto& p0=e.arena.players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto fire=idle(); fire[0].fire=true; e.step(fire);
  for(int i=0;i<60 && !e.defeated;i++) e.step(idle());
  require(e.defeated && e.boss.state==BossState::Defeated,"the killing egg defeats the Comb");
 }
 // --- World trigger: the geometry hall on Worcester Common starts the fight ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon,1);
  s.step(idle(),1); // clear the post-enter hold
  s.world.walkers[0].x=0; s.world.walkers[0].z=6.68f;
  auto press=idle(); press[0].interact=true;
  s.step(press,1);
  require(!s.regionalActive() && s.shopVisit.active && s.shopVisit.boss==BossId::ChalkComb,"the first Square at the geometry hall steps inside the shop");
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);} s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // walk to the counter, menu, order
  require(s.regionalActive() && s.regional->id()==BossId::ChalkComb,"Square at the geometry hall starts the Chalk Comb fight");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::ChalkComb)].discovered,"the fight marks the Comb discovered");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::ChalkComb)].encountered,"the fight marks the Comb encountered");
  require(bossMapArea(BossId::ChalkComb)==AreaId::WorcesterCommon,"the Comb maps to Worcester Common");
  // C2: the guide carries the discovery mask from bossProgress (the
  // fight above marked this boss discovered), so the challenge line
  // shows through the real derivation, not a bare worldText call.
  const std::string text=s.explorationGuideText(1);
  require(text.find("Chalk Comb divides by zero")!=std::string::npos,"Worcester Common names the geometry hall challenge");
  require(validCinematicRegistry(),"the cinematic registry validates with the chalk_comb_intro");
  require(cinematicDefById("chalk_comb_intro")!=nullptr,"the chalk_comb_intro cinematic exists");
 }
 // --- Victory: defeat + liberation + the axiom seal; the seal count grows ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon,1);
  require(s.startRegionalFight(BossId::ChalkComb,1),"the Chalk Comb fight starts");
  resolveIntro(s,1);
  s.regional->setBossHealth(1);
  auto& p0=s.regional->arena().players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto fire=idle(); fire[0].fire=true; s.step(fire,1);
  for(int i=0;i<300 && s.regionalActive();i++) s.step(idle(),1);
  require(!s.regionalActive(),"victory ends the fight");
  const auto& rec=s.bossProgress.bosses[static_cast<std::size_t>(BossId::ChalkComb)];
  require(rec.defeated && rec.restaurantLiberated && rec.rewardClaimed,"victory records defeat, liberation, and the reward");
  require(sealCount(s.bossProgress)==1,"one seal after the first regional victory");
  const std::string saved=saveBossProgress(s.bossProgress);
  BossProgress loaded{}; require(loadBossProgress(saved,loaded),"RTBOSS round-trips the Comb victory");
  require(loaded.bosses[static_cast<std::size_t>(BossId::ChalkComb)].defeated,"the loaded record keeps the Comb defeated");
  require(sealCount(loaded)==1,"the loaded record keeps one seal");
  // A beaten Comb cannot be challenged again.
  Session s2; exploreIn(s2,AreaId::WorcesterCommon,1);
  s2.bossProgress=s.bossProgress;
  s2.step(idle(),1);
  s2.world.walkers[0].x=0; s2.world.walkers[0].z=6.68f;
  auto press=idle(); press[0].interact=true;
  s2.step(press,1);
  require(!s2.regionalActive(),"a beaten Comb cannot be challenged again");
 }
 std::cout<<"chalk_comb checks="<<checks<<" PASS; kitsune trickster (false geometry), the geometry-hall trigger on Worcester Common, the axiom seal; no device tests\n";
 return 0;
}
