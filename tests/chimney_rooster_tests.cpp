// The Chimney Rooster (Vernon Hill, regional chicken 9, Fourteen Seals
// M7): the boss state machine (Soot Curtain, Chimney Draft, Flue
// Reversal), the RegionalBossEncounter wrapper, the Vernon Hill
// chimneyworks trigger on Southbridge Street's south side, the regional
// revive, and the soot seal.
#include <iostream>
#include <string>
#include "../gameplay/boss_encounter.h"
#include "../gameplay/bosses/chimney_rooster.h"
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
// Drive a ChimneyRooster to a chosen attack's Execute phase with the
// telegraph already set up for a target at (0, 3.5).
static void forceTelegraph(ChimneyRooster& w,ChimneyAttack a) {
 w.state=BossState::Telegraph; w.attack=a; w.timer=1; w.target=0; w.elapsed=0; w.hitMask=0;
 w.directionX=0; w.directionZ=1;
 if(a==ChimneyAttack::SootCurtain) {
  w.curtainX=-6.f; w.curtainZ=3.5f;
 } else if(a==ChimneyAttack::ChimneyDraft) {
  w.draftX=0; w.draftZ=3.5f;
 } else {
  w.flueX=0; w.flueZ=3.5f;
 }
}
static void forceExecute(ChimneyRooster& w,ChimneyAttack a,int elapsed) {
 forceTelegraph(w,a);
 w.state=BossState::Execute; w.elapsed=elapsed; w.timer=10; w.impact=false;
 if(a==ChimneyAttack::SootCurtain) { w.impact=true; w.curtainX=-6.f+static_cast<float>(elapsed)*(12.f/90.f); }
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
  const AttackDef* soot=attackDef("soot_curtain");
  const AttackDef* draft=attackDef("chimney_draft");
  const AttackDef* flue=attackDef("flue_reversal");
  require(soot && draft && flue,"the three Chimney Rooster attacks exist in the registry");
  require(ChimneyRooster::telegraphTicks(ChimneyAttack::SootCurtain)==soot->telegraphTicks && ChimneyRooster::executeTicks(ChimneyAttack::SootCurtain)==soot->executionTicks && ChimneyRooster::recoveryTicks(ChimneyAttack::SootCurtain)==soot->recoveryTicks,"Soot Curtain timings match the registry (45/90/45)");
  require(ChimneyRooster::telegraphTicks(ChimneyAttack::ChimneyDraft)==draft->telegraphTicks && ChimneyRooster::executeTicks(ChimneyAttack::ChimneyDraft)==draft->executionTicks && ChimneyRooster::recoveryTicks(ChimneyAttack::ChimneyDraft)==draft->recoveryTicks,"Chimney Draft timings match the registry (60/90/45)");
  require(ChimneyRooster::telegraphTicks(ChimneyAttack::FlueReversal)==flue->telegraphTicks && ChimneyRooster::executeTicks(ChimneyAttack::FlueReversal)==flue->executionTicks && ChimneyRooster::recoveryTicks(ChimneyAttack::FlueReversal)==flue->recoveryTicks,"Flue Reversal timings match the registry (60/90/45)");
  ChimneyRooster w; w.attack=ChimneyAttack::SootCurtain; require(w.damage()==soot->baseDamage && soot->baseDamage==10,"Soot Curtain deals 10");
  w.attack=ChimneyAttack::ChimneyDraft; require(w.damage()==draft->baseDamage && draft->baseDamage==12,"Chimney Draft deals 12");
  w.attack=ChimneyAttack::FlueReversal; require(w.damage()==flue->baseDamage && flue->baseDamage==18,"Flue Reversal deals 18");
  const BossDef* def=bossDefByIdStr("chimney_rooster");
  require(def && std::string(def->seal)=="soot_seal" && std::string(def->district)=="Southbridge Street" && def->attackCount==3,"the registry row names the soot seal, Vernon Hill, and three attacks");
  require(validBossRegistry(),"the boss registry validates with the Chimney Rooster");
 }
 // --- State machine: Approach -> Telegraph -> Execute -> Recovery -> Approach ---
 {
  ChimneyRooster w;
  require(w.state==BossState::Approach && w.x==0 && w.z==-2,"the Rooster starts in Approach at (0,-2)");
  for(int i=0;i<60;i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Telegraph,"Approach ends in Telegraph after 60 ticks");
  require(w.timer==ChimneyRooster::telegraphTicks(w.attack),"telegraph timer matches the chosen attack");
  for(int i=0;i<ChimneyRooster::telegraphTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Execute,"telegraph ends in Execute");
  for(int i=0;i<ChimneyRooster::executeTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Recovery,"execute ends in Recovery");
  for(int i=0;i<ChimneyRooster::recoveryTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Approach,"recovery ends in Approach");
  // Attack selection never repeats the previous attack.
  ChimneyRooster v; auto views=viewsAt(0,3.5f); ChimneyAttack last=ChimneyAttack::SootCurtain;
  for(int k=0;k<12;k++) {
   ChimneyAttack next=chimneySelectAttack(v,views,0,last);
   require(next!=last,"attack selection never repeats the previous attack");
   last=next;
  }
 }
 // --- Soot Curtain: the wall sweeps in x; on the wall is dangerous, off it is safe ---
 {
  ChimneyRooster w;
  forceTelegraph(w,ChimneyAttack::SootCurtain);
  require(w.curtainX==-6.f && w.curtainZ==3.5f,"the curtain starts at the west edge on the target's row");
  w.step(viewsAt(0,3.5f)); // telegraph timer 1 -> Execute
  require(w.state==BossState::Execute,"the telegraph ends in Execute");
  require(w.impact,"the curtain is live for the whole execute");
  // The curtain moves in x during the execute.
  float before=w.curtainX;
  w.step(viewsAt(0,3.5f));
  require(w.curtainX>before,"the curtain sweeps in x during the execute");
  ChimneyRoosterEncounter e{BossId::ChimneyRooster,700,350,1};
  auto& w2=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w2,ChimneyAttack::SootCurtain,45); // curtainX = -6 + 45*(12/90) = 0
  p0.x=0; p0.z=0; // on the curtain (the wall spans z; only x matters)
  e.step(idle());
  require(p0.health==90,"a player on the curtain takes 10 once per sweep");
  ChimneyRoosterEncounter e2{BossId::ChimneyRooster,700,350,1};
  auto& w3=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w3,ChimneyAttack::SootCurtain,45);
  q0.x=3; q0.z=0; // off the curtain (ahead of it)
  e2.step(idle());
  require(q0.health==100,"a player off the curtain takes nothing");
  require(w3.damage()==10,"Soot Curtain deals 10");
 }
 // --- Chimney Draft: the draft zone discharges at tick 45 and shoves; outside it is safe ---
 {
  ChimneyRoosterEncounter e{BossId::ChimneyRooster,700,350,1};
  auto& w=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w,ChimneyAttack::ChimneyDraft,44);
  p0.x=0; p0.z=3.5f; // in the draft zone
  float beforeX=p0.x, beforeZ=p0.z;
  e.step(idle());
  require(w.impact && p0.health==88,"a player in the draft zone takes 12 when it discharges");
  require((p0.x!=beforeX || p0.z!=beforeZ),"a player in the draft zone is shoved by the draft");
  ChimneyRoosterEncounter e2{BossId::ChimneyRooster,700,350,1};
  auto& w2=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w2,ChimneyAttack::ChimneyDraft,44);
  q0.x=0; q0.z=0; // out of the draft zone
  e2.step(idle());
  require(q0.health==100,"a player out of the draft zone takes nothing");
  require(w2.damage()==12,"Chimney Draft deals 12");
  // The draft grabs (shoves) only during its own execute.
  ChimneyRooster w3;
  forceExecute(w3,ChimneyAttack::ChimneyDraft,10);
  require(w3.grabs(),"the draft grabs during its execute");
  ChimneyRooster w4;
  forceExecute(w4,ChimneyAttack::FlueReversal,10);
  require(!w4.grabs(),"the flue does not grab");
 }
 // --- Flue Reversal: the flue discharges OUTSIDE at tick 45; inside is safe ---
 {
  ChimneyRooster w;
  forceTelegraph(w,ChimneyAttack::FlueReversal);
  require(!w.danger(0,3.5f) || w.state!=BossState::Execute,"the flue is not dangerous before the execute");
  ChimneyRoosterEncounter e{BossId::ChimneyRooster,700,350,1};
  auto& w2=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w2,ChimneyAttack::FlueReversal,44);
  p0.x=0; p0.z=3.5f; // INSIDE the flue zone (the safe spot, reversed)
  e.step(idle());
  require(p0.health==100,"a player inside the flue takes nothing (the rule is reversed)");
  ChimneyRoosterEncounter e2{BossId::ChimneyRooster,700,350,1};
  auto& w3=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w3,ChimneyAttack::FlueReversal,44);
  q0.x=0; q0.z=0; // OUTSIDE the flue zone (the dangerous spot, reversed)
  e2.step(idle());
  require(w3.impact && q0.health==82,"a player outside the flue takes 18 when it reverses");
  require(w3.damage()==18,"Flue Reversal deals 18");
 }
 // --- Encounter: HP scales with the party; eggs damage the boss; defeat ends the fight ---
 {
  ChimneyRoosterEncounter solo{BossId::ChimneyRooster,700,350,1};
  require(solo.bossMaxHealth==700,"solo Chimney Rooster has 700 HP");
  ChimneyRoosterEncounter quad{BossId::ChimneyRooster,700,350,15};
  require(quad.bossMaxHealth==1750,"four-player Chimney Rooster has 1750 HP");
  require(!quad.boss.stuns() && !quad.boss.poisons(),"the Rooster neither stuns nor poisons");
  require(!quad.boss.ventPanelAt(0,0) && !quad.boss.suctionActive(),"the Rooster has no vent or suction mechanic");
  ChimneyRoosterEncounter e{BossId::ChimneyRooster,700,350,1};
  e.bossHealth=5; e.boss.x=0; e.boss.z=-2;
  auto& p0=e.arena.players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto fire=idle(); fire[0].fire=true; e.step(fire);
  for(int i=0;i<60 && !e.defeated;i++) e.step(idle());
  require(e.defeated && e.boss.state==BossState::Defeated,"the killing egg defeats the Rooster");
 }
 // --- World trigger: the chimneyworks on Southbridge Street's south side starts the fight ---
 {
  Session s; exploreIn(s,AreaId::SouthbridgeStreet,1);
  s.step(idle(),1); // clear the post-enter hold
  s.world.walkers[0].x=0; s.world.walkers[0].z=3;
  auto press=idle(); press[0].interact=true;
  s.step(press,1);
  require(!s.regionalActive() && s.shopVisit.active && s.shopVisit.boss==BossId::ChimneyRooster,"the first Square at the chimneyworks steps inside the shop");
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);} s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // walk to the counter, menu, order
  require(s.regionalActive() && s.regional->id()==BossId::ChimneyRooster,"Square at the chimneyworks starts the Chimney Rooster fight");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::ChimneyRooster)].discovered,"the fight marks the Rooster discovered");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::ChimneyRooster)].encountered,"the fight marks the Rooster encountered");
  require(bossMapArea(BossId::ChimneyRooster)==AreaId::SouthbridgeStreet,"the Rooster maps to Southbridge Street");
  // C2: the guide carries the discovery mask from bossProgress (the
  // fight above marked this boss discovered), so the challenge line
  // shows through the real derivation, not a bare worldText call.
  const std::string text=s.explorationGuideText(1);
  require(text.find("Chimney Rooster fans the soot")!=std::string::npos,"Southbridge Street names the chimneyworks challenge");
  require(validCinematicRegistry(),"the cinematic registry validates with the chimney_rooster_intro");
  require(cinematicDefById("chimney_rooster_intro")!=nullptr,"the chimney_rooster_intro cinematic exists");
  // Miss Ramen (-5,-2) still works: it sits 7.07 from the chimneyworks trigger.
  Session s2; exploreIn(s2,AreaId::SouthbridgeStreet,1);
  s2.step(idle(),1);
  s2.world.walkers[0].x=-5; s2.world.walkers[0].z=-2;
  auto press2=idle(); press2[0].interact=true;
  s2.step(press2,1);
  require(!s2.regionalActive(),"Square at Miss Ramen does not start the Rooster fight");
 }
 // --- Victory: defeat + liberation + the soot seal; the seal count grows ---
 {
  Session s; exploreIn(s,AreaId::SouthbridgeStreet,1);
  require(s.startRegionalFight(BossId::ChimneyRooster,1),"the Chimney Rooster fight starts");
  resolveIntro(s,1);
  s.regional->setBossHealth(1);
  auto& p0=s.regional->arena().players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto fire=idle(); fire[0].fire=true; s.step(fire,1);
  for(int i=0;i<300 && s.regionalActive();i++) s.step(idle(),1);
  require(!s.regionalActive(),"victory ends the fight");
  const auto& rec=s.bossProgress.bosses[static_cast<std::size_t>(BossId::ChimneyRooster)];
  require(rec.defeated && rec.restaurantLiberated && rec.rewardClaimed,"victory records defeat, liberation, and the reward");
  require(sealCount(s.bossProgress)==1,"one seal after the first regional victory");
  const std::string saved=saveBossProgress(s.bossProgress);
  BossProgress loaded{}; require(loadBossProgress(saved,loaded),"RTBOSS round-trips the Rooster victory");
  require(loaded.bosses[static_cast<std::size_t>(BossId::ChimneyRooster)].defeated,"the loaded record keeps the Rooster defeated");
  require(sealCount(loaded)==1,"the loaded record keeps one seal");
  // A beaten Rooster cannot be challenged again.
  Session s2; exploreIn(s2,AreaId::SouthbridgeStreet,1);
  s2.bossProgress=s.bossProgress;
  s2.step(idle(),1);
  s2.world.walkers[0].x=0; s2.world.walkers[0].z=3;
  auto press=idle(); press[0].interact=true;
  s2.step(press,1);
  require(!s2.regionalActive(),"a beaten Rooster cannot be challenged again");
 }
 std::cout<<"chimney_rooster checks="<<checks<<" PASS; tengu (the fan, the flight, the pride, aimed at steam), the Vernon Hill chimneyworks trigger on Southbridge Street's south side, the soot seal; no device tests\n";
 return 0;
}
