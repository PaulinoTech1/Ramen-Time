// The Rail Conductor (Union Station, regional chicken 4): the boss state
// machine (Departure Window, Platform Transfer, Missed Connection), the
// RegionalBossEncounter wrapper, the Portland Street platform trigger, the
// regional revive, and the Domain/revive input priority (one press never
// both revives a teammate and spends the Domain charge).
#include <iostream>
#include <string>
#include "../gameplay/boss_encounter.h"
#include "../gameplay/bosses/rail_conductor.h"
#include "../gameplay/boss_progress.h"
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
// Drive a RailConductor to a chosen attack's Execute phase with the
// telegraph already set up for a target at (0, 3.5).
static void forceTelegraph(RailConductor& w,RailAttack a) {
 w.state=BossState::Telegraph; w.attack=a; w.timer=1; w.target=0; w.elapsed=0; w.hitMask=0;
 w.directionX=0; w.directionZ=1;
 if(a==RailAttack::DepartureWindow) {
  w.laneX[0]=-3.f; w.laneX[1]=0; w.laneX[2]=3.f;
 } else if(a==RailAttack::PlatformTransfer) {
  w.corridorX[0]=-4.5f; w.corridorX[1]=4.5f;
  w.corridorTargetX[0]=-1.5f; w.corridorTargetX[1]=1.5f;
 } else {
  w.strikeX=0; w.strikeZ=-2; w.strikeArmed=false;
 }
}
static void forceExecute(RailConductor& w,RailAttack a,int elapsed) {
 forceTelegraph(w,a);
 w.state=BossState::Execute; w.elapsed=elapsed; w.timer=10; w.impact=false;
 if(a==RailAttack::PlatformTransfer) { w.corridorX[0]=-1.5f; w.corridorX[1]=1.5f; w.impact=true; }
 if(a==RailAttack::MissedConnection) w.strikeArmed=true;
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
static void unlockDomain(Session& s) {
 s.domain.domainUnlocked=true; s.domain.worldDay=1; s.domain.domainChargeAvailable=true;
}
int main() {
 // --- Boss state machine: Approach walks, then Telegraph/Execute/Recovery ---
 {
  RailConductor w;
  require(w.state==BossState::Approach && w.x==0 && w.z==-2,"the Conductor starts in Approach at (0,-2)");
  auto v=viewsAt(0,3.5f);
  for(int i=0;i<60;i++) w.step(v);
  require(w.state==BossState::Telegraph,"Approach ends in Telegraph after 60 ticks");
  require(w.timer==RailConductor::telegraphTicks(w.attack),"telegraph timer matches the chosen attack");
  const RailAttack first=w.attack;
  for(int i=0;i<RailConductor::telegraphTicks(first);i++) w.step(v);
  require(w.state==BossState::Execute,"telegraph ends in Execute");
  for(int i=0;i<RailConductor::executeTicks(first);i++) w.step(v);
  require(w.state==BossState::Recovery,"execute ends in Recovery");
  for(int i=0;i<RailConductor::recoveryTicks(first);i++) w.step(v);
  require(w.state==BossState::Approach,"recovery ends in Approach");
  // Attack selection never repeats the immediately previous attack.
  RailAttack last=first;
  for(int k=0;k<12;k++) {
   RailAttack next=railSelectAttack(w,v,0,last);
   require(next!=last,"attack selection never repeats the previous attack");
   last=next;
  }
 }
 // --- Departure Window: lanes discharge at execute tick 60; gaps are safe ---
 {
  RailConductorEncounter e{BossId::RailConductor,550,350,1};
  auto& w=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w,RailAttack::DepartureWindow,59);
  p0.x=0; p0.z=3.5f; // on the center lane
  e.step(idle());
  require(w.impact && p0.health==80,"a player on a lane takes 20 when the lanes discharge");
  RailConductorEncounter e2{BossId::RailConductor,550,350,1};
  auto& w2=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w2,RailAttack::DepartureWindow,59);
  q0.x=1.5f; q0.z=3.5f; // between the lanes
  e2.step(idle());
  require(q0.health==100,"a player between the lanes takes nothing");
  require(w2.damage()==20,"Departure Window deals 20");
 }
 // --- Platform Transfer: corridors shift at execute entry; outside is dangerous ---
 {
  RailConductor w;
  forceTelegraph(w,RailAttack::PlatformTransfer);
  require(w.corridorX[0]==-4.5f && w.corridorX[1]==4.5f,"corridors wait at the edges during the telegraph");
  require(!w.inCorridor(0),"the center is not safe during the telegraph");
  w.step(viewsAt(0,3.5f)); // telegraph timer 1 -> Execute
  require(w.state==BossState::Execute,"the telegraph ends in Execute");
  require(w.corridorX[0]==-1.5f && w.corridorX[1]==1.5f,"the corridors shift to the marked positions at execute entry");
  RailConductorEncounter e{BossId::RailConductor,550,350,1};
  auto& w2=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w2,RailAttack::PlatformTransfer,0);
  p0.x=0; p0.z=3.5f; // outside both corridors
  e.step(idle());
  require(p0.health==90,"a player outside the corridors takes 10 once per attack");
  RailConductorEncounter e2{BossId::RailConductor,550,350,1};
  auto& w3=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w3,RailAttack::PlatformTransfer,0);
  q0.x=-1.5f; q0.z=3.5f; // inside a marked corridor
  e2.step(idle());
  require(q0.health==100,"a player inside a marked corridor takes nothing");
 }
 // --- Missed Connection: the delayed strike lands at the departure point ---
 {
  RailConductorEncounter e{BossId::RailConductor,550,350,1};
  auto& w=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w,RailAttack::MissedConnection,44);
  p0.x=0; p0.z=-2; // at the departure point
  e.step(idle());
  require(w.impact && p0.health==78,"a player at the departure point takes 22 when the strike lands");
  RailConductorEncounter e2{BossId::RailConductor,550,350,1};
  auto& w2=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w2,RailAttack::MissedConnection,44);
  q0.x=4; q0.z=3.5f; // far from the departure point
  e2.step(idle());
  require(q0.health==100,"a player away from the departure point takes nothing");
  require(w2.damage()==22,"Missed Connection deals 22");
 }
 // --- Encounter: HP scales with the party; eggs damage the boss; defeat ends the fight ---
 {
  RailConductorEncounter solo{BossId::RailConductor,550,350,1};
  require(solo.bossMaxHealth==550,"solo Rail Conductor has 550 HP");
  RailConductorEncounter quad{BossId::RailConductor,550,350,15};
  require(quad.bossMaxHealth==1075,"four-player Rail Conductor has 1075 HP");
  require(!quad.boss.stuns() && !quad.boss.poisons() && !quad.boss.grabs(),"the Conductor neither stuns, poisons, nor grabs");
  require(!quad.boss.ventPanelAt(0,0) && !quad.boss.suctionActive(),"the Conductor has no vent or suction mechanic");
  RailConductorEncounter e{BossId::RailConductor,550,350,1};
  e.bossHealth=5; e.boss.x=0; e.boss.z=-2;
  auto& p0=e.arena.players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto fire=idle(); fire[0].fire=true; e.step(fire);
  for(int i=0;i<60 && !e.defeated;i++) e.step(idle());
  require(e.defeated && e.boss.state==BossState::Defeated,"the killing egg defeats the Conductor");
 }
 // --- World trigger: the platform on Portland Street starts the fight ---
 {
  Session s; exploreIn(s,AreaId::PortlandStreet,1);
  s.step(idle(),1); // clear the post-enter hold
  s.world.walkers[0].x=5; s.world.walkers[0].z=2;
  auto press=idle(); press[0].interact=true;
  s.step(press,1);
  require(!s.regionalActive() && s.shopVisit.active && s.shopVisit.boss==BossId::RailConductor,"the first Square at the platform steps inside the shop");
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);} s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // walk to the counter, menu, order
  require(s.regionalActive() && s.regional->id()==BossId::RailConductor,"Square at the platform starts the Rail Conductor fight");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::RailConductor)].discovered,"the fight marks the Conductor discovered");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::RailConductor)].encountered,"the fight marks the Conductor encountered");
  require(bossMapArea(BossId::RailConductor)==AreaId::PortlandStreet,"the Conductor maps to Portland Street");
  // C2: the guide carries the discovery mask from bossProgress (the
  // fight above marked this boss discovered), so the challenge line
  // shows through the real derivation, not a bare worldText call.
  const std::string text=s.explorationGuideText(1);
  require(text.find("Rail Conductor runs the timetable")!=std::string::npos,"Portland Street names the platform challenge");
 }
 // --- Victory: defeat + liberation + the transit seal; the seal count grows ---
 {
  Session s; exploreIn(s,AreaId::PortlandStreet,1);
  require(s.startRegionalFight(BossId::RailConductor,1),"the Rail fight starts");
  resolveIntro(s,1);
  s.regional->setBossHealth(5);
  auto& p0=s.regional->arena().players[0];
  p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  s.regional->setBossPos(0,-2);
  auto fire=idle(); fire[0].fire=true; s.step(fire,1);
  for(int i=0;i<60 && s.regionalActive();i++) s.step(idle(),1);
  require(!s.regionalActive(),"victory ends the fight");
  const auto& rec=s.bossProgress.bosses[static_cast<std::size_t>(BossId::RailConductor)];
  require(rec.defeated && rec.restaurantLiberated && rec.rewardClaimed,"victory records defeat, liberation, and the reward");
  require(sealCount(s.bossProgress)==1,"one seal after the first regional victory");
  const std::string saved=saveBossProgress(s.bossProgress);
  BossProgress loaded{}; require(loadBossProgress(saved,loaded),"RTBOSS round-trips the Conductor victory");
  require(loaded.bosses[static_cast<std::size_t>(BossId::RailConductor)].defeated,"the loaded record keeps the Conductor defeated");
  require(sealCount(loaded)==1,"the loaded record keeps one seal");
  // A defeated boss cannot be challenged again.
  Session s2; exploreIn(s2,AreaId::PortlandStreet,1);
  s2.bossProgress=s.bossProgress;
  s2.step(idle(),1);
  s2.world.walkers[0].x=5; s2.world.walkers[0].z=2;
  auto press=idle(); press[0].interact=true;
  s2.step(press,1);
  require(!s2.regionalActive(),"a beaten Conductor cannot be challenged again");
 }
 // --- Revive: a downed teammate revives in a regional fight ---
 {
  Session s; exploreIn(s,AreaId::PortlandStreet,15);
  require(s.startRegionalFight(BossId::RailConductor,15),"the Rail fight starts for the revive test");
  resolveIntro(s,15);
  auto& a=s.regional->arena();
  require(a.allowRevive,"the regional arena allows revive");
  a.players[1].health=0; a.players[1].x=0; a.players[1].z=3;
  a.players[0].x=0; a.players[0].z=3; a.players[0].health=100;
  auto hold=idle(); hold[0].interact=true;
  for(int i=0;i<45;i++) s.step(hold,15);
  require(a.players[0].reviveTicks>0 && a.players[0].reviveTarget==1,"holding Square near a downed teammate starts the revive");
  for(int i=0;i<60;i++) s.step(hold,15);
  require(a.players[1].health==50,"the revive restores the teammate to 50 HP");
  require(a.players[1].reviveProtectionTicks>0,"the revived teammate has protection ticks");
 }
 // --- Domain/revive priority: one press never both revives and spends the charge ---
 {
  // (a) A downed teammate in range: the revive runs, the charge stays.
  Session s; exploreIn(s,AreaId::PortlandStreet,15);
  unlockDomain(s);
  require(s.startRegionalFight(BossId::RailConductor,15),"the Rail fight starts for the priority test");
  resolveIntro(s,15);
  auto& a=s.regional->arena();
  a.players[1].health=0; a.players[1].x=0; a.players[1].z=3;
  a.players[0].x=0; a.players[0].z=3; a.players[0].health=100;
  auto hold=idle(); hold[0].interact=true;
  for(int i=0;i<100;i++) s.step(hold,15);
  require(a.players[1].health==50,"the revive completes while the Domain is available");
  require(s.domain.domainChargeAvailable,"the Domain charge is NOT spent by a revive press");
  require(!a.domainActive,"the Domain is not active after a revive press");
  // (b) No downed teammate: the same press spends the charge.
  Session s2; exploreIn(s2,AreaId::PortlandStreet,15);
  unlockDomain(s2);
  require(s2.startRegionalFight(BossId::RailConductor,15),"the Rail fight starts for the Domain test");
  resolveIntro(s2,15);
  // One idle step after the intro: the step that finishes the cinematic
  // returns through the cinematic branch, so domainUseHeld (set when the
  // fight started) is still true until a tick with no interact runs.
  s2.step(idle(),15);
  auto press=idle(); press[0].interact=true;
  s2.step(press,15);
  require(!s2.domain.domainChargeAvailable,"a lone interact press spends the Domain charge");
  require(s2.regional->arena().domainActive,"the Domain is active after the spend");
 }
 // --- Cinematic: the Conductor has its own intro, non-lethal like the others ---
 {
  const auto* def=regionalIntroDef(BossId::RailConductor);
  require(def!=nullptr && std::string(def->id)=="rail_conductor_intro","the Conductor has an intro def");
  require(std::string(def->trigger)=="regional_entrance" && !def->lethalOnFailure,"the intro is a non-lethal regional entrance");
  require(validCinematicRegistry(),"the cinematic registry validates with the Conductor intro");
  QteSequence q; q.begin(def->prompts,def->promptCount,false);
  for(int i=0;i<500 && q.state!=QteState::AwaitingInput;i++) q.step(idle(),1);
  require(q.state==QteState::AwaitingInput,"the intro prompt opens");
  const std::string disp=cinematicDisplay(q,*def);
  require(disp.find("THE RAIL CONDUCTOR CHECKS THE TIMETABLE")!=std::string::npos,"the intro display names the Conductor");
 }
 std::cout<<"rail-conductor: ALL GREEN ("<<checks<<" checks)\n";
 return 0;
}
