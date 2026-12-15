// The Orchard Hen (Green Hill Park, regional chicken 8, Fourteen Seals
// M6): the boss state machine (Root Claim, Harvest Cycle, Seed
// Exchange), the RegionalBossEncounter wrapper, the Green Hill Park
// orchard trigger on Quinsigamond Lake's north side, the regional
// revive, and the harvest seal.
#include <iostream>
#include <string>
#include "../gameplay/boss_encounter.h"
#include "../gameplay/bosses/orchard_hen.h"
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
// Drive an OrchardHen to a chosen attack's Execute phase with the
// telegraph already set up for a target at (0, 3.5).
static void forceTelegraph(OrchardHen& w,OrchardAttack a) {
 w.state=BossState::Telegraph; w.attack=a; w.timer=1; w.target=0; w.elapsed=0; w.hitMask=0;
 w.directionX=0; w.directionZ=1;
 if(a==OrchardAttack::RootClaim) {
  w.rootX[0]=-3; w.rootZ[0]=3.5f; w.rootX[1]=0; w.rootZ[1]=3.5f; w.rootX[2]=3; w.rootZ[2]=3.5f;
 } else if(a==OrchardAttack::HarvestCycle) {
  w.harvestX=0; w.harvestZ=3.5f; w.harvestRadius=1.f;
 } else {
  w.seedX[0]=-3; w.seedZ[0]=3.5f; w.seedX[1]=0; w.seedZ[1]=3.5f; w.seedX[2]=3; w.seedZ[2]=3.5f;
 }
}
static void forceExecute(OrchardHen& w,OrchardAttack a,int elapsed) {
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
  const AttackDef* root=attackDef("root_claim");
  const AttackDef* harvest=attackDef("harvest_cycle");
  const AttackDef* seed=attackDef("seed_exchange");
  require(root && harvest && seed,"the three Orchard Hen attacks exist in the registry");
  require(OrchardHen::telegraphTicks(OrchardAttack::RootClaim)==root->telegraphTicks && OrchardHen::executeTicks(OrchardAttack::RootClaim)==root->executionTicks && OrchardHen::recoveryTicks(OrchardAttack::RootClaim)==root->recoveryTicks,"Root Claim timings match the registry (60/90/45)");
  require(OrchardHen::telegraphTicks(OrchardAttack::HarvestCycle)==harvest->telegraphTicks && OrchardHen::executeTicks(OrchardAttack::HarvestCycle)==harvest->executionTicks && OrchardHen::recoveryTicks(OrchardAttack::HarvestCycle)==harvest->recoveryTicks,"Harvest Cycle timings match the registry (75/90/45)");
  require(OrchardHen::telegraphTicks(OrchardAttack::SeedExchange)==seed->telegraphTicks && OrchardHen::executeTicks(OrchardAttack::SeedExchange)==seed->executionTicks && OrchardHen::recoveryTicks(OrchardAttack::SeedExchange)==seed->recoveryTicks,"Seed Exchange timings match the registry (45/90/45)");
  OrchardHen w; w.attack=OrchardAttack::RootClaim; require(w.damage()==root->baseDamage && root->baseDamage==15,"Root Claim deals 15");
  w.attack=OrchardAttack::HarvestCycle; require(w.damage()==harvest->baseDamage && harvest->baseDamage==18,"Harvest Cycle deals 18");
  w.attack=OrchardAttack::SeedExchange; require(w.damage()==seed->baseDamage && seed->baseDamage==12,"Seed Exchange deals 12");
  const BossDef* def=bossDefByIdStr("orchard_hen");
  require(def && std::string(def->seal)=="harvest_seal" && std::string(def->district)=="Quinsigamond Lake" && def->attackCount==3,"the registry row names the harvest seal, Green Hill Park, and three attacks");
  require(validBossRegistry(),"the boss registry validates with the Orchard Hen");
 }
 // --- State machine: Approach -> Telegraph -> Execute -> Recovery -> Approach ---
 {
  OrchardHen w;
  require(w.state==BossState::Approach && w.x==0 && w.z==-2,"the Hen starts in Approach at (0,-2)");
  for(int i=0;i<60;i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Telegraph,"Approach ends in Telegraph after 60 ticks");
  require(w.timer==OrchardHen::telegraphTicks(w.attack),"telegraph timer matches the chosen attack");
  for(int i=0;i<OrchardHen::telegraphTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Execute,"telegraph ends in Execute");
  for(int i=0;i<OrchardHen::executeTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Recovery,"execute ends in Recovery");
  for(int i=0;i<OrchardHen::recoveryTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Approach,"recovery ends in Approach");
  // Attack selection never repeats the previous attack.
  OrchardHen v; auto views=viewsAt(0,3.5f); OrchardAttack last=OrchardAttack::RootClaim;
  for(int k=0;k<12;k++) {
   OrchardAttack next=orchardSelectAttack(v,views,0,last);
   require(next!=last,"attack selection never repeats the previous attack");
   last=next;
  }
 }
 // --- Root Claim: the three root zones discharge at execute tick 45; a gap is safe ---
 {
  OrchardHenEncounter e{BossId::OrchardHen,650,350,1};
  auto& w=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w,OrchardAttack::RootClaim,44);
  p0.x=0; p0.z=3.5f; // in the center root zone
  e.step(idle());
  require(w.impact && p0.health==85,"a player in a root zone takes 15 when the roots rise");
  OrchardHenEncounter e2{BossId::OrchardHen,650,350,1};
  auto& w2=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w2,OrchardAttack::RootClaim,44);
  // The three root zones (radius 1.5, centers 3 apart) touch on the line,
  // so there is no gap on the line; the counterplay is to step off the
  // line. A player at (0,0) is 3.5 from the center zone, outside it.
  q0.x=0; q0.z=0;
  e2.step(idle());
  require(q0.health==100,"a player off the root line takes nothing");
  require(w2.damage()==15,"Root Claim deals 15");
 }
 // --- Harvest Cycle: the zone ripens (grows) and discharges at tick 45; outside it is safe ---
 {
  OrchardHen w;
  forceTelegraph(w,OrchardAttack::HarvestCycle);
  require(w.harvestRadius==1.f,"the harvest zone starts at radius 1");
  w.step(viewsAt(0,3.5f)); // telegraph timer 1 -> Execute
  require(w.state==BossState::Execute,"the telegraph ends in Execute");
  // The zone grows during the execute.
  float before=w.harvestRadius;
  w.step(viewsAt(0,3.5f));
  require(w.harvestRadius>before,"the harvest zone grows during the execute");
  require(w.harvestRadius<=OrchardHen::kHarvestRadiusMax,"the harvest zone never exceeds radius 2.5");
  OrchardHenEncounter e{BossId::OrchardHen,650,350,1};
  auto& w2=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w2,OrchardAttack::HarvestCycle,44);
  w2.harvestRadius=2.5f; // fully ripened
  p0.x=0; p0.z=3.5f; // in the harvest zone
  e.step(idle());
  require(w2.impact && p0.health==82,"a player in the harvest zone takes 18 when it discharges");
  OrchardHenEncounter e2{BossId::OrchardHen,650,350,1};
  auto& w3=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w3,OrchardAttack::HarvestCycle,44);
  w3.harvestRadius=2.5f;
  q0.x=0; q0.z=0; // out of the harvest zone
  e2.step(idle());
  require(q0.health==100,"a player out of the harvest zone takes nothing");
  require(w3.damage()==18,"Harvest Cycle deals 18");
 }
 // --- Seed Exchange: the three seed zones discharge at tick 45; outside them is safe ---
 {
  OrchardHenEncounter e{BossId::OrchardHen,650,350,1};
  auto& w=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w,OrchardAttack::SeedExchange,44);
  p0.x=0; p0.z=3.5f; // in the center seed zone
  e.step(idle());
  require(w.impact && p0.health==88,"a player in a seed zone takes 12 when the seeds sprout");
  OrchardHenEncounter e2{BossId::OrchardHen,650,350,1};
  auto& w2=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w2,OrchardAttack::SeedExchange,44);
  q0.x=0; q0.z=0; // out of the seed zones
  e2.step(idle());
  require(q0.health==100,"a player out of the seed zones takes nothing");
  require(w2.damage()==12,"Seed Exchange deals 12");
  // The seed zones are deterministic per seed (the LCG).
  OrchardHen a, b;
  a.step(viewsAt(0,3.5f)); // Approach ticks toward Telegraph; force the Seed Exchange
  a.state=BossState::Approach; a.timer=1; a.attack=OrchardAttack::RootClaim;
  b.state=BossState::Approach; b.timer=1; b.attack=OrchardAttack::RootClaim;
  // Both start with the same seed, so the same LCG sequence picks the same attack and seed positions.
  auto views=viewsAt(0,3.5f);
  a.step(views); b.step(views);
  require(a.attack==b.attack,"the same seed picks the same attack");
 }
 // --- Encounter: HP scales with the party; eggs damage the boss; defeat ends the fight ---
 {
  OrchardHenEncounter solo{BossId::OrchardHen,650,350,1};
  require(solo.bossMaxHealth==650,"solo Orchard Hen has 650 HP");
  OrchardHenEncounter quad{BossId::OrchardHen,650,350,15};
  require(quad.bossMaxHealth==1175,"four-player Orchard Hen has 1175 HP");
  require(!quad.boss.stuns() && !quad.boss.poisons() && !quad.boss.grabs(),"the Hen neither stuns, poisons, nor grabs");
  require(!quad.boss.ventPanelAt(0,0) && !quad.boss.suctionActive(),"the Hen has no vent or suction mechanic");
  OrchardHenEncounter e{BossId::OrchardHen,650,350,1};
  e.bossHealth=5; e.boss.x=0; e.boss.z=-2;
  auto& p0=e.arena.players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto fire=idle(); fire[0].fire=true; e.step(fire);
  for(int i=0;i<60 && !e.defeated;i++) e.step(idle());
  require(e.defeated && e.boss.state==BossState::Defeated,"the killing egg defeats the Hen");
 }
 // --- World trigger: the orchard on Quinsigamond Lake's north side starts the fight ---
 {
  Session s; exploreIn(s,AreaId::QuinsigamondLake,1);
  s.step(idle(),1); // clear the post-enter hold
  s.world.walkers[0].x=3; s.world.walkers[0].z=-3;
  auto press=idle(); press[0].interact=true;
  s.step(press,1);
  require(!s.regionalActive() && s.shopVisit.active && s.shopVisit.boss==BossId::OrchardHen,"the first Square at the orchard steps inside the shop");
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);} s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // walk to the counter, menu, order
  require(s.regionalActive() && s.regional->id()==BossId::OrchardHen,"Square at the orchard starts the Orchard Hen fight");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::OrchardHen)].discovered,"the fight marks the Hen discovered");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::OrchardHen)].encountered,"the fight marks the Hen encountered");
  require(bossMapArea(BossId::OrchardHen)==AreaId::QuinsigamondLake,"the Hen maps to Quinsigamond Lake");
  // C2: the guide carries the discovery mask from bossProgress (the
  // fight above marked this boss discovered), so the challenge line
  // shows through the real derivation, not a bare worldText call.
  const std::string text=s.explorationGuideText(1);
  require(text.find("Orchard Hen keeps the ledger")!=std::string::npos,"Quinsigamond Lake names the orchard challenge");
  require(validCinematicRegistry(),"the cinematic registry validates with the orchard_hen_intro");
  require(cinematicDefById("orchard_hen_intro")!=nullptr,"the orchard_hen_intro cinematic exists");
  // The lake shallows (3.2,4.2) still work: they sit 7.20 from the orchard trigger.
  Session s2; exploreIn(s2,AreaId::QuinsigamondLake,1);
  s2.step(idle(),1);
  s2.world.walkers[0].x=kLakeShallowsX; s2.world.walkers[0].z=kLakeShallowsZ;
  auto press2=idle(); press2[0].interact=true;
  s2.step(press2,1);
  require(!s2.regionalActive() && s2.shopVisit.active && s2.shopVisit.boss==BossId::BrineMatriarch,"the first Square at the lake shallows steps inside the BrineMatriarch shop");
  for(int t=0;t<1500 && s2.shopVisit.active && !s2.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s2.shopVisit.x[0],-1.f,1.f);s2.step(w,1);} s2.step(idle(),1); s2.step(press2,1); s2.step(idle(),1); s2.step(press2,1); // walk to the counter, menu, order
  require(s2.regionalActive() && s2.regional->id()==BossId::BrineMatriarch,"Square at the lake shallows starts the Brine Matriarch fight, not the Orchard Hen");
 }
 // --- Victory: defeat + liberation + the harvest seal; the seal count grows ---
 {
  Session s; exploreIn(s,AreaId::QuinsigamondLake,1);
  require(s.startRegionalFight(BossId::OrchardHen,1),"the Orchard Hen fight starts");
  resolveIntro(s,1);
  s.regional->setBossHealth(1);
  auto& p0=s.regional->arena().players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto fire=idle(); fire[0].fire=true; s.step(fire,1);
  for(int i=0;i<300 && s.regionalActive();i++) s.step(idle(),1);
  require(!s.regionalActive(),"victory ends the fight");
  const auto& rec=s.bossProgress.bosses[static_cast<std::size_t>(BossId::OrchardHen)];
  require(rec.defeated && rec.restaurantLiberated && rec.rewardClaimed,"victory records defeat, liberation, and the reward");
  require(sealCount(s.bossProgress)==1,"one seal after the first regional victory");
  const std::string saved=saveBossProgress(s.bossProgress);
  BossProgress loaded{}; require(loadBossProgress(saved,loaded),"RTBOSS round-trips the Hen victory");
  require(loaded.bosses[static_cast<std::size_t>(BossId::OrchardHen)].defeated,"the loaded record keeps the Hen defeated");
  require(sealCount(loaded)==1,"the loaded record keeps one seal");
  // A beaten Hen cannot be challenged again.
  Session s2; exploreIn(s2,AreaId::QuinsigamondLake,1);
  s2.bossProgress=s.bossProgress;
  s2.step(idle(),1);
  s2.world.walkers[0].x=3; s2.world.walkers[0].z=-3;
  auto press=idle(); press[0].interact=true;
  s2.step(press,1);
  require(!s2.regionalActive(),"a beaten Hen cannot be challenged again");
 }
 std::cout<<"orchard_hen checks="<<checks<<" PASS; kodama gardener (the ledger, the scallions), the Green Hill Park orchard trigger on Quinsigamond Lake's north side, the harvest seal; no device tests\n";
 return 0;
}
