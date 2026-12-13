// The Broth Broker (Shrewsbury Street, regional chicken 12,
// Fourteen Seals M10): the boss state machine (Margin Call,
// Volatility Halt, Liquidity Crisis), the RegionalBossEncounter
// wrapper, the Shrewsbury Street trading floor trigger on the Market's
// south-east side, the regional revive, and the broker seal.
#include <iostream>
#include <string>
#include "../gameplay/boss_encounter.h"
#include "../gameplay/bosses/broth_broker.h"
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
// Drive a BrothBroker to a chosen attack's Execute phase with the
// telegraph already set up for a target at (0, 3.5).
static void forceTelegraph(BrothBroker& w,BrothBrokerAttack a) {
 w.state=BossState::Telegraph; w.attack=a; w.timer=1; w.target=0; w.elapsed=0; w.hitMask=0;
 w.directionX=0; w.directionZ=1;
 if(a==BrothBrokerAttack::MarginCall) {
  w.marginX=0; w.marginZ=3.5f;
 } else if(a==BrothBrokerAttack::VolatilityHalt) {
  w.haltX=0; w.haltZ=3.5f;
 } else {
  w.crisisX=0; w.crisisZ=3.5f;
 }
}
static void forceExecute(BrothBroker& w,BrothBrokerAttack a,int elapsed) {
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
  const AttackDef* margin=attackDef("margin_call");
  const AttackDef* halt=attackDef("volatility_halt");
  const AttackDef* crisis=attackDef("liquidity_crisis");
  require(margin && halt && crisis,"the three Broth Broker attacks exist in the registry");
  require(BrothBroker::telegraphTicks(BrothBrokerAttack::MarginCall)==margin->telegraphTicks && BrothBroker::executeTicks(BrothBrokerAttack::MarginCall)==margin->executionTicks && BrothBroker::recoveryTicks(BrothBrokerAttack::MarginCall)==margin->recoveryTicks,"Margin Call timings match the registry (45/120/45)");
  require(BrothBroker::telegraphTicks(BrothBrokerAttack::VolatilityHalt)==halt->telegraphTicks && BrothBroker::executeTicks(BrothBrokerAttack::VolatilityHalt)==halt->executionTicks && BrothBroker::recoveryTicks(BrothBrokerAttack::VolatilityHalt)==halt->recoveryTicks,"Volatility Halt timings match the registry (30/120/30)");
  require(BrothBroker::telegraphTicks(BrothBrokerAttack::LiquidityCrisis)==crisis->telegraphTicks && BrothBroker::executeTicks(BrothBrokerAttack::LiquidityCrisis)==crisis->executionTicks && BrothBroker::recoveryTicks(BrothBrokerAttack::LiquidityCrisis)==crisis->recoveryTicks,"Liquidity Crisis timings match the registry (60/120/45)");
  BrothBroker w; w.attack=BrothBrokerAttack::MarginCall; require(w.damage()==margin->baseDamage && margin->baseDamage==25,"Margin Call deals 25");
  w.attack=BrothBrokerAttack::VolatilityHalt; require(w.damage()==halt->baseDamage && halt->baseDamage==0,"Volatility Halt deals 0");
  w.attack=BrothBrokerAttack::LiquidityCrisis; require(w.damage()==crisis->baseDamage && crisis->baseDamage==0,"Liquidity Crisis deals 0");
  const BossDef* def=bossDefByIdStr("broth_broker");
  require(def && std::string(def->seal)=="broker_seal" && std::string(def->district)=="Shrewsbury Street" && def->attackCount==3,"the registry row names the broker seal, Shrewsbury Street, and three attacks");
  require(validBossRegistry(),"the boss registry validates with the Broth Broker");
 }
 // --- State machine: Approach -> Telegraph -> Execute -> Recovery -> Approach ---
 {
  BrothBroker w;
  require(w.state==BossState::Approach && w.x==0 && w.z==-2,"the Broker starts in Approach at (0,-2)");
  for(int i=0;i<60;i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Telegraph,"Approach ends in Telegraph after 60 ticks");
  require(w.timer==BrothBroker::telegraphTicks(w.attack),"telegraph timer matches the chosen attack");
  for(int i=0;i<BrothBroker::telegraphTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Execute,"telegraph ends in Execute");
  for(int i=0;i<BrothBroker::executeTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Recovery,"execute ends in Recovery");
  for(int i=0;i<BrothBroker::recoveryTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Approach,"recovery ends in Approach");
  // Attack selection never repeats the previous attack.
  BrothBroker v; auto views=viewsAt(0,3.5f); BrothBrokerAttack last=BrothBrokerAttack::MarginCall;
  for(int k=0;k<12;k++) {
   BrothBrokerAttack next=brothBrokerSelectAttack(v,views,0,last);
   require(next!=last,"attack selection never repeats the previous attack");
   last=next;
  }
 }
 // --- Margin Call: the margin zone discharges at tick 45 (25 dmg); outside it is safe ---
 {
  BrothBrokerEncounter e{BossId::BrothBroker,850,350,1};
  auto& w=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w,BrothBrokerAttack::MarginCall,44);
  p0.x=0; p0.z=3.5f; // in the margin zone
  e.step(idle());
  require(w.impact && p0.health==75,"a player in the margin zone takes 25 when the margin call discharges");
  BrothBrokerEncounter e2{BossId::BrothBroker,850,350,1};
  auto& w2=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w2,BrothBrokerAttack::MarginCall,44);
  q0.x=0; q0.z=0; // out of the margin zone
  e2.step(idle());
  require(q0.health==100,"a player out of the margin zone takes nothing");
  require(w2.damage()==25,"Margin Call deals 25");
  // The margin call neither stuns nor shoves.
  BrothBroker w3;
  forceExecute(w3,BrothBrokerAttack::MarginCall,10);
  require(!w3.stuns() && !w3.grabs(),"the margin call neither stuns nor shoves");
 }
 // --- Volatility Halt: the halt zone discharges at tick 45 (0 damage) and stuns; outside it is safe ---
 {
  BrothBrokerEncounter e{BossId::BrothBroker,850,350,1};
  auto& w=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w,BrothBrokerAttack::VolatilityHalt,44);
  p0.x=0; p0.z=3.5f; // in the halt zone
  e.step(idle());
  require(w.impact && p0.health==100,"a player in the halt zone takes no damage (the halt is a stun, not a hit)");
  require(p0.stunTicks>0,"a player in the halt zone is stunned (halted)");
  BrothBrokerEncounter e2{BossId::BrothBroker,850,350,1};
  auto& w2=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w2,BrothBrokerAttack::VolatilityHalt,44);
  q0.x=0; q0.z=0; // out of the halt zone
  e2.step(idle());
  require(q0.health==100 && q0.stunTicks==0,"a player out of the halt zone takes nothing and is not stunned");
  require(w2.damage()==0,"Volatility Halt deals 0");
  // The halt stuns only during its own execute.
  BrothBroker w3;
  forceExecute(w3,BrothBrokerAttack::VolatilityHalt,10);
  require(w3.stuns(),"the halt stuns during its execute");
  BrothBroker w4;
  forceExecute(w4,BrothBrokerAttack::MarginCall,10);
  require(!w4.stuns(),"the margin call does not stun");
 }
 // --- Liquidity Crisis: the crisis zone discharges at tick 45 (0 damage) and shoves; outside it is safe ---
 {
  BrothBrokerEncounter e{BossId::BrothBroker,850,350,1};
  auto& w=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w,BrothBrokerAttack::LiquidityCrisis,44);
  p0.x=0; p0.z=3.5f; // in the crisis zone
  float beforeX=p0.x, beforeZ=p0.z;
  e.step(idle());
  require(w.impact && p0.health==100,"a player in the crisis zone takes no damage (the crisis is a shove, not a hit)");
  require((p0.x!=beforeX || p0.z!=beforeZ),"a player in the crisis zone is shoved by the crisis");
  BrothBrokerEncounter e2{BossId::BrothBroker,850,350,1};
  auto& w2=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w2,BrothBrokerAttack::LiquidityCrisis,44);
  q0.x=0; q0.z=0; // out of the crisis zone
  e2.step(idle());
  require(q0.health==100 && q0.x==0 && q0.z==0,"a player out of the crisis zone takes nothing and is not shoved");
  require(w2.damage()==0,"Liquidity Crisis deals 0");
  // The crisis grabs (shoves) only during its own execute.
  BrothBroker w3;
  forceExecute(w3,BrothBrokerAttack::LiquidityCrisis,10);
  require(w3.grabs(),"the crisis grabs during its execute");
  BrothBroker w4;
  forceExecute(w4,BrothBrokerAttack::VolatilityHalt,10);
  require(!w4.grabs(),"the halt does not grab");
 }
 // --- Encounter: HP scales with the party; eggs damage the boss; defeat ends the fight ---
 {
  BrothBrokerEncounter solo{BossId::BrothBroker,850,350,1};
  require(solo.bossMaxHealth==850,"solo Broth Broker has 850 HP");
  BrothBrokerEncounter quad{BossId::BrothBroker,850,350,15};
  require(quad.bossMaxHealth==1900,"four-player Broth Broker has 1900 HP");
  require(!quad.boss.poisons(),"the Broker never poisons");
  require(!quad.boss.ventPanelAt(0,0) && !quad.boss.suctionActive(),"the Broker has no vent or suction mechanic");
  BrothBrokerEncounter e{BossId::BrothBroker,850,350,1};
  e.bossHealth=5; e.boss.x=0; e.boss.z=-2;
  auto& p0=e.arena.players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto fire=idle(); fire[0].fire=true; e.step(fire);
  for(int i=0;i<60 && !e.defeated;i++) e.step(idle());
  require(e.defeated && e.boss.state==BossState::Defeated,"the killing egg defeats the Broker");
 }
 // --- World trigger: the trading floor on Shrewsbury Street starts the fight (D-5) ---
 {
  Session s; exploreIn(s,AreaId::ShrewsburyStreet,1);
  s.step(idle(),1); // clear the post-enter hold
  s.world.walkers[0].x=5; s.world.walkers[0].z=3;
  auto press=idle(); press[0].interact=true;
  s.step(press,1);
  require(!s.regionalActive() && s.shopVisit.active && s.shopVisit.boss==BossId::BrothBroker,"the first Square at the trading floor steps inside the shop");
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);} s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // walk to the counter, menu, order
  require(s.regionalActive() && s.regional->id()==BossId::BrothBroker,"Square at the trading floor starts the Broth Broker fight");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::BrothBroker)].discovered,"the fight marks the Broker discovered");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::BrothBroker)].encountered,"the fight marks the Broker encountered");
  require(bossMapArea(BossId::BrothBroker)==AreaId::ShrewsburyStreet,"the Broker maps to Shrewsbury Street");
  // C2: the guide carries the discovery mask from bossProgress (the
  // fight above marked this boss discovered), so the challenge line
  // shows through the real derivation, not a bare worldText call.
  const std::string text=s.explorationGuideText(1);
  require(text.find("Broth Broker sells broth futures")!=std::string::npos,"Shrewsbury Street names the trading floor challenge");
  require(validCinematicRegistry(),"the cinematic registry validates with the broth_broker_intro");
  require(cinematicDefById("broth_broker_intro")!=nullptr,"the broth_broker_intro cinematic exists");
  // The counter still works: it sits 9.60 from the trading floor trigger.
  Session s2; exploreIn(s2,AreaId::Market,1);
  s2.step(idle(),1);
  s2.world.walkers[0].x=0; s2.world.walkers[0].z=-8.38f;
  auto press2=idle(); press2[0].interact=true;
  s2.step(press2,1);
  require(!s2.regionalActive(),"Square at the counter does not start the Broker fight");
 }
 // --- Victory: defeat + liberation + the broker seal; the seal count grows ---
 {
  Session s; exploreIn(s,AreaId::Market,1);
  require(s.startRegionalFight(BossId::BrothBroker,1),"the Broth Broker fight starts");
  resolveIntro(s,1);
  s.regional->setBossHealth(1);
  auto& p0=s.regional->arena().players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto fire=idle(); fire[0].fire=true; s.step(fire,1);
  for(int i=0;i<300 && s.regionalActive();i++) s.step(idle(),1);
  require(!s.regionalActive(),"victory ends the fight");
  const auto& rec=s.bossProgress.bosses[static_cast<std::size_t>(BossId::BrothBroker)];
  require(rec.defeated && rec.restaurantLiberated && rec.rewardClaimed,"victory records defeat, liberation, and the reward");
  require(sealCount(s.bossProgress)==1,"one seal after the first regional victory");
  const std::string saved=saveBossProgress(s.bossProgress);
  BossProgress loaded{}; require(loadBossProgress(saved,loaded),"RTBOSS round-trips the Broker victory");
  require(loaded.bosses[static_cast<std::size_t>(BossId::BrothBroker)].defeated,"the loaded record keeps the Broker defeated");
  require(sealCount(loaded)==1,"the loaded record keeps one seal");
  // A beaten Broker cannot be challenged again.
  Session s2; exploreIn(s2,AreaId::ShrewsburyStreet,1);
  s2.bossProgress=s.bossProgress;
  s2.step(idle(),1);
  s2.world.walkers[0].x=5; s2.world.walkers[0].z=3;
  auto press=idle(); press[0].interact=true;
  s2.step(press,1);
  require(!s2.regionalActive(),"a beaten Broker cannot be challenged again");
 }
 std::cout<<"broth_broker checks="<<checks<<" PASS; bake-danuki (the market as performance, the belly-drum telegraph, the temporary correction), the Shrewsbury Street trading floor trigger on the Market's south-east side, the broker seal; no device tests\n";
 return 0;
}
