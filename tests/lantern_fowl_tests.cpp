// The Lantern Fowl (Lincoln Square, regional chicken 13,
// Fourteen Seals M11): the boss state machine (Lantern Judgment,
// Extinguished Path, Final Illumination), the RegionalBossEncounter
// wrapper, the Lincoln Square lantern house trigger on Portland
// Street's west side, the regional revive, and the lantern seal.
#include <iostream>
#include <string>
#include "../gameplay/boss_encounter.h"
#include "../gameplay/bosses/lantern_fowl.h"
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
// Drive a LanternFowl to a chosen attack's Execute phase with the
// telegraph already set up for a target at (0, 3.5).
static void forceTelegraph(LanternFowl& w,LanternFowlAttack a) {
 w.state=BossState::Telegraph; w.attack=a; w.timer=1; w.target=0; w.elapsed=0; w.hitMask=0;
 w.directionX=0; w.directionZ=1;
 if(a==LanternFowlAttack::LanternJudgment) {
  w.judgeX=0; w.judgeZ=3.5f;
 } else if(a==LanternFowlAttack::ExtinguishedPath) {
  // A dark line from the Fowl (0,-2) through the target (0,3.5) in the
  // Fowl's facing direction (0,1).
  w.x=0; w.z=-2; w.pathX=0; w.pathZ=-2; w.pathDirX=0; w.pathDirZ=1;
 } else {
  w.illumX=0; w.illumZ=3.5f;
 }
}
static void forceExecute(LanternFowl& w,LanternFowlAttack a,int elapsed) {
 forceTelegraph(w,a);
 w.state=BossState::Execute; w.elapsed=elapsed; w.timer=10; w.impact=false;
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
  const AttackDef* judgment=attackDef("lantern_judgment");
  const AttackDef* path=attackDef("extinguished_path");
  const AttackDef* illum=attackDef("final_illumination");
  require(judgment && path && illum,"the three Lantern Fowl attacks exist in the registry");
  require(LanternFowl::telegraphTicks(LanternFowlAttack::LanternJudgment)==judgment->telegraphTicks && LanternFowl::executeTicks(LanternFowlAttack::LanternJudgment)==judgment->executionTicks && LanternFowl::recoveryTicks(LanternFowlAttack::LanternJudgment)==judgment->recoveryTicks,"Lantern Judgment timings match the registry (60/90/45)");
  require(LanternFowl::telegraphTicks(LanternFowlAttack::ExtinguishedPath)==path->telegraphTicks && LanternFowl::executeTicks(LanternFowlAttack::ExtinguishedPath)==path->executionTicks && LanternFowl::recoveryTicks(LanternFowlAttack::ExtinguishedPath)==path->recoveryTicks,"Extinguished Path timings match the registry (45/90/45)");
  require(LanternFowl::telegraphTicks(LanternFowlAttack::FinalIllumination)==illum->telegraphTicks && LanternFowl::executeTicks(LanternFowlAttack::FinalIllumination)==illum->executionTicks && LanternFowl::recoveryTicks(LanternFowlAttack::FinalIllumination)==illum->recoveryTicks,"Final Illumination timings match the registry (75/120/60)");
  LanternFowl w; w.attack=LanternFowlAttack::LanternJudgment; require(w.damage()==judgment->baseDamage && judgment->baseDamage==20,"Lantern Judgment deals 20");
  w.attack=LanternFowlAttack::ExtinguishedPath; require(w.damage()==path->baseDamage && path->baseDamage==10,"Extinguished Path deals 10");
  w.attack=LanternFowlAttack::FinalIllumination; require(w.damage()==illum->baseDamage && illum->baseDamage==25,"Final Illumination deals 25");
  const BossDef* def=bossDefByIdStr("lantern_fowl");
  require(def && std::string(def->seal)=="lantern_seal" && std::string(def->district)=="Portland Street" && def->attackCount==3,"the registry row names the lantern seal, Lincoln Square, and three attacks");
  require(validBossRegistry(),"the boss registry validates with the Lantern Fowl");
 }
 // --- State machine: Approach -> Telegraph -> Execute -> Recovery -> Approach ---
 {
  LanternFowl w;
  require(w.state==BossState::Approach && w.x==0 && w.z==-2,"the Fowl starts in Approach at (0,-2)");
  for(int i=0;i<60;i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Telegraph,"Approach ends in Telegraph after 60 ticks");
  require(w.timer==LanternFowl::telegraphTicks(w.attack),"telegraph timer matches the chosen attack");
  for(int i=0;i<LanternFowl::telegraphTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Execute,"telegraph ends in Execute");
  for(int i=0;i<LanternFowl::executeTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Recovery,"execute ends in Recovery");
  for(int i=0;i<LanternFowl::recoveryTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Approach,"recovery ends in Approach");
  // Attack selection never repeats the previous attack.
  LanternFowl v; auto views=viewsAt(0,3.5f); LanternFowlAttack last=LanternFowlAttack::LanternJudgment;
  for(int k=0;k<12;k++) {
   LanternFowlAttack next=lanternFowlSelectAttack(v,views,0,last);
   require(next!=last,"attack selection never repeats the previous attack");
   last=next;
  }
 }
 // --- Lantern Judgment: the judgment zone discharges at tick 45 (20 dmg); outside it is safe ---
 {
  LanternFowlEncounter e{BossId::LanternFowl,900,350,1};
  auto& w=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w,LanternFowlAttack::LanternJudgment,44);
  p0.x=0; p0.z=3.5f; // in the judgment zone
  e.step(idle());
  require(w.impact && p0.health==80,"a player in the judgment zone takes 20 when the judgment discharges");
  LanternFowlEncounter e2{BossId::LanternFowl,900,350,1};
  auto& w2=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w2,LanternFowlAttack::LanternJudgment,44);
  q0.x=0; q0.z=0; // out of the judgment zone
  e2.step(idle());
  require(q0.health==100,"a player out of the judgment zone takes nothing");
  require(w2.damage()==20,"Lantern Judgment deals 20");
  // The judgment neither stuns, poisons, nor shoves.
  LanternFowl w3;
  forceExecute(w3,LanternFowlAttack::LanternJudgment,10);
  require(!w3.stuns() && !w3.poisons() && !w3.grabs(),"the judgment neither stuns, poisons, nor shoves");
 }
 // --- Extinguished Path: the dark line discharges at tick 45 (10 dmg); off the line is safe ---
 {
  LanternFowlEncounter e{BossId::LanternFowl,900,350,1};
  auto& w=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w,LanternFowlAttack::ExtinguishedPath,44);
  p0.x=0; p0.z=1; // on the line (the Fowl at (0,-2) facing (0,1))
  e.step(idle());
  require(w.impact && p0.health==90,"a player on the extinguished path takes 10 when it discharges");
  LanternFowlEncounter e2{BossId::LanternFowl,900,350,1};
  auto& w2=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w2,LanternFowlAttack::ExtinguishedPath,44);
  q0.x=3; q0.z=1; // off the line (cross product 3 > half-width 0.6)
  e2.step(idle());
  require(q0.health==100,"a player off the extinguished path takes nothing");
  require(w2.damage()==10,"Extinguished Path deals 10");
  // Behind the Fowl is safe (the line runs forward only).
  LanternFowlEncounter e3{BossId::LanternFowl,900,350,1};
  auto& w3=e3.boss; auto& r0=e3.arena.players[0];
  forceExecute(w3,LanternFowlAttack::ExtinguishedPath,44);
  r0.x=0; r0.z=-3; // behind the Fowl (along < 0)
  e3.step(idle());
  require(r0.health==100,"a player behind the Fowl takes nothing from the extinguished path");
 }
 // --- Final Illumination: the large zone discharges at tick 45 (25 dmg); outside it is safe ---
 {
  LanternFowlEncounter e{BossId::LanternFowl,900,350,1};
  auto& w=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w,LanternFowlAttack::FinalIllumination,44);
  p0.x=0; p0.z=3.5f; // in the illumination zone
  e.step(idle());
  require(w.impact && p0.health==75,"a player in the illumination zone takes 25 when it discharges");
  LanternFowlEncounter e2{BossId::LanternFowl,900,350,1};
  auto& w2=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w2,LanternFowlAttack::FinalIllumination,44);
  q0.x=0; q0.z=-1; // out of the illumination zone (4.5 from (0,3.5), radius 3.5)
  e2.step(idle());
  require(q0.health==100,"a player out of the illumination zone takes nothing");
  require(w2.damage()==25,"Final Illumination deals 25");
  // The illumination zone is larger than the judgment zone (3.5 vs 2).
  LanternFowl w3;
  forceExecute(w3,LanternFowlAttack::FinalIllumination,44);
  require(w3.inIllumination(0,0),"the illumination zone reaches (0,0) from (0,3.5)");
  LanternFowl w4;
  forceExecute(w4,LanternFowlAttack::LanternJudgment,44);
  require(!w4.inJudgment(0,0),"the judgment zone does not reach (0,0) from (0,3.5)");
 }
 // --- Encounter: HP scales with the party; eggs damage the boss; defeat ends the fight ---
 {
  LanternFowlEncounter solo{BossId::LanternFowl,900,350,1};
  require(solo.bossMaxHealth==900,"solo Lantern Fowl has 900 HP");
  LanternFowlEncounter quad{BossId::LanternFowl,900,350,15};
  require(quad.bossMaxHealth==1950,"four-player Lantern Fowl has 1950 HP");
  require(!quad.boss.stuns() && !quad.boss.poisons() && !quad.boss.grabs(),"the Fowl neither stuns, poisons, nor shoves");
  require(!quad.boss.ventPanelAt(0,0) && !quad.boss.suctionActive(),"the Fowl has no vent or suction mechanic");
  LanternFowlEncounter e{BossId::LanternFowl,900,350,1};
  e.bossHealth=5; e.boss.x=0; e.boss.z=-2;
  auto& p0=e.arena.players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto fire=idle(); fire[0].fire=true; e.step(fire);
  for(int i=0;i<60 && !e.defeated;i++) e.step(idle());
  require(e.defeated && e.boss.state==BossState::Defeated,"the killing egg defeats the Fowl");
 }
 // --- World trigger: the lantern house on Portland Street's west side starts the fight ---
 {
  Session s; exploreIn(s,AreaId::PortlandStreet,1);
  s.step(idle(),1); // clear the post-enter hold
  s.world.walkers[0].x=-5; s.world.walkers[0].z=-2;
  auto press=idle(); press[0].interact=true;
  s.step(press,1);
  require(!s.regionalActive() && s.shopVisit.active && s.shopVisit.boss==BossId::LanternFowl,"the first Square at the lantern house steps inside the shop");
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);} s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // walk to the counter, menu, order
  require(s.regionalActive() && s.regional->id()==BossId::LanternFowl,"Square at the lantern house starts the Lantern Fowl fight");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::LanternFowl)].discovered,"the fight marks the Fowl discovered");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::LanternFowl)].encountered,"the fight marks the Fowl encountered");
  require(bossMapArea(BossId::LanternFowl)==AreaId::PortlandStreet,"the Fowl maps to Portland Street");
  // C2: the guide carries the discovery mask from bossProgress (the
  // fight above marked this boss discovered), so the challenge line
  // shows through the real derivation, not a bare worldText call.
  const std::string text=s.explorationGuideText(1);
  require(text.find("Lantern Fowl opens its eye")!=std::string::npos,"Portland Street names the lantern house challenge");
  require(validCinematicRegistry(),"the cinematic registry validates with the lantern_fowl_intro");
  require(cinematicDefById("lantern_fowl_intro")!=nullptr,"the lantern_fowl_intro cinematic exists");
  // The ledger office (-5,2) still works: it sits 4.00 from the lantern house trigger.
  Session s2; exploreIn(s2,AreaId::PortlandStreet,1);
  s2.step(idle(),1);
  s2.world.walkers[0].x=-5; s2.world.walkers[0].z=2;
  auto press2=idle(); press2[0].interact=true;
  s2.step(press2,1);
  require(!s2.regionalActive() && s2.shopVisit.active && s2.shopVisit.boss==BossId::CensusHen,"the first Square at the ledger office steps inside the CensusHen shop");
  for(int t=0;t<1500 && s2.shopVisit.active && !s2.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s2.shopVisit.x[0],-1.f,1.f);s2.step(w,1);} s2.step(idle(),1); s2.step(press2,1); s2.step(idle(),1); s2.step(press2,1); // walk to the counter, menu, order
  require(s2.regionalActive() && s2.regional->id()==BossId::CensusHen,"Square at the ledger office starts the Census Hen fight, not the Fowl");
  // The Salisbury Mansion marker (2,-2) still works: it sits 7.00 from the lantern house trigger.
  Session s3; exploreIn(s3,AreaId::PortlandStreet,1);
  s3.step(idle(),1);
  s3.world.walkers[0].x=2; s3.world.walkers[0].z=-2;
  auto press3=idle(); press3[0].interact=true;
  s3.step(press3,1);
  require(!s3.regionalActive(),"Square at the Salisbury Mansion marker does not start the Fowl fight");
 }
 // --- Victory: defeat + liberation + the lantern seal; the seal count grows ---
 {
  Session s; exploreIn(s,AreaId::PortlandStreet,1);
  require(s.startRegionalFight(BossId::LanternFowl,1),"the Lantern Fowl fight starts");
  resolveIntro(s,1);
  s.regional->setBossHealth(1);
  auto& p0=s.regional->arena().players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto fire=idle(); fire[0].fire=true; s.step(fire,1);
  for(int i=0;i<300 && s.regionalActive();i++) s.step(idle(),1);
  require(!s.regionalActive(),"victory ends the fight");
  const auto& rec=s.bossProgress.bosses[static_cast<std::size_t>(BossId::LanternFowl)];
  require(rec.defeated && rec.restaurantLiberated && rec.rewardClaimed,"victory records defeat, liberation, and the reward");
  require(sealCount(s.bossProgress)==1,"one seal after the first regional victory");
  const std::string saved=saveBossProgress(s.bossProgress);
  BossProgress loaded{}; require(loadBossProgress(saved,loaded),"RTBOSS round-trips the Fowl victory");
  require(loaded.bosses[static_cast<std::size_t>(BossId::LanternFowl)].defeated,"the loaded record keeps the Fowl defeated");
  require(sealCount(loaded)==1,"the loaded record keeps one seal");
  // A beaten Fowl cannot be challenged again.
  Session s2; exploreIn(s2,AreaId::PortlandStreet,1);
  s2.bossProgress=s.bossProgress;
  s2.step(idle(),1);
  s2.world.walkers[0].x=-5; s2.world.walkers[0].z=-2;
  auto press=idle(); press[0].interact=true;
  s2.step(press,1);
  require(!s2.regionalActive(),"a beaten Fowl cannot be challenged again");
 }
 std::cout<<"lantern_fowl checks="<<checks<<" PASS; chochin-obake (light and shadow as shapes, the great eye as a telegraph, Behold), the Lincoln Square lantern house trigger on Portland Street's west side, the lantern seal; no device tests\n";
 return 0;
}
