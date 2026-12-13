// The Archivist Chick (Downtown library district, regional chicken 11,
// Fourteen Seals M9): the boss state machine (Recorded Footsteps,
// Margin Note, Revised Edition), the RegionalBossEncounter wrapper, the
// downtown library stacks trigger on Kelley Square's north-east side,
// the regional revive, and the archive seal.
#include <iostream>
#include <string>
#include "../gameplay/boss_encounter.h"
#include "../gameplay/bosses/archivist_chick.h"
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
// Drive an ArchivistChick to a chosen attack's Execute phase with the
// telegraph already set up for a target at (0, 3.5).
static void forceTelegraph(ArchivistChick& w,ArchivistAttack a) {
 w.state=BossState::Telegraph; w.attack=a; w.timer=1; w.target=0; w.elapsed=0; w.hitMask=0;
 w.directionX=0; w.directionZ=1;
 if(a==ArchivistAttack::RecordedFootsteps) {
  w.footX=0; w.footZ=3.5f;
 } else if(a==ArchivistAttack::MarginNote) {
  w.noteX=0; w.noteZ=3.5f;
 } else {
  w.revX=0; w.revZ=3.5f;
 }
}
static void forceExecute(ArchivistChick& w,ArchivistAttack a,int elapsed) {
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
  const AttackDef* foot=attackDef("recorded_footsteps");
  const AttackDef* note=attackDef("margin_note");
  const AttackDef* rev=attackDef("revised_edition");
  require(foot && note && rev,"the three Archivist Chick attacks exist in the registry");
  require(ArchivistChick::telegraphTicks(ArchivistAttack::RecordedFootsteps)==foot->telegraphTicks && ArchivistChick::executeTicks(ArchivistAttack::RecordedFootsteps)==foot->executionTicks && ArchivistChick::recoveryTicks(ArchivistAttack::RecordedFootsteps)==foot->recoveryTicks,"Recorded Footsteps timings match the registry (60/90/45)");
  require(ArchivistChick::telegraphTicks(ArchivistAttack::MarginNote)==note->telegraphTicks && ArchivistChick::executeTicks(ArchivistAttack::MarginNote)==note->executionTicks && ArchivistChick::recoveryTicks(ArchivistAttack::MarginNote)==note->recoveryTicks,"Margin Note timings match the registry (45/60/30)");
  require(ArchivistChick::telegraphTicks(ArchivistAttack::RevisedEdition)==rev->telegraphTicks && ArchivistChick::executeTicks(ArchivistAttack::RevisedEdition)==rev->executionTicks && ArchivistChick::recoveryTicks(ArchivistAttack::RevisedEdition)==rev->recoveryTicks,"Revised Edition timings match the registry (45/120/45)");
  ArchivistChick w; w.attack=ArchivistAttack::RecordedFootsteps; require(w.damage()==foot->baseDamage && foot->baseDamage==18,"Recorded Footsteps deals 18");
  w.attack=ArchivistAttack::MarginNote; require(w.damage()==note->baseDamage && note->baseDamage==0,"Margin Note deals 0");
  w.attack=ArchivistAttack::RevisedEdition; require(w.damage()==rev->baseDamage && rev->baseDamage==12,"Revised Edition deals 12");
  const BossDef* def=bossDefByIdStr("archivist_chick");
  require(def && std::string(def->seal)=="archive_seal" && std::string(def->district)=="Downtown library district" && def->attackCount==3,"the registry row names the archive seal, the downtown library district, and three attacks");
  require(validBossRegistry(),"the boss registry validates with the Archivist Chick");
 }
 // --- State machine: Approach -> Telegraph -> Execute -> Recovery -> Approach ---
 {
  ArchivistChick w;
  require(w.state==BossState::Approach && w.x==0 && w.z==-2,"the Archivist starts in Approach at (0,-2)");
  for(int i=0;i<60;i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Telegraph,"Approach ends in Telegraph after 60 ticks");
  require(w.timer==ArchivistChick::telegraphTicks(w.attack),"telegraph timer matches the chosen attack");
  for(int i=0;i<ArchivistChick::telegraphTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Execute,"telegraph ends in Execute");
  for(int i=0;i<ArchivistChick::executeTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Recovery,"execute ends in Recovery");
  for(int i=0;i<ArchivistChick::recoveryTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Approach,"recovery ends in Approach");
  // Attack selection never repeats the previous attack.
  ArchivistChick v; auto views=viewsAt(0,3.5f); ArchivistAttack last=ArchivistAttack::RecordedFootsteps;
  for(int k=0;k<12;k++) {
   ArchivistAttack next=archivistSelectAttack(v,views,0,last);
   require(next!=last,"attack selection never repeats the previous attack");
   last=next;
  }
 }
 // --- Recorded Footsteps: the zone is fixed at the telegraph position; stand where you were and you are hit ---
 {
  ArchivistChickEncounter e{BossId::ArchivistChick,800,350,1};
  auto& w=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w,ArchivistAttack::RecordedFootsteps,44);
  p0.x=0; p0.z=3.5f; // standing where the target was at the telegraph
  e.step(idle());
  require(w.impact && p0.health==82,"a player standing on their recorded footsteps takes 18 when they discharge");
  ArchivistChickEncounter e2{BossId::ArchivistChick,800,350,1};
  auto& w2=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w2,ArchivistAttack::RecordedFootsteps,44);
  q0.x=0; q0.z=0; // moved away from the recorded position
  e2.step(idle());
  require(q0.health==100,"a player who moved away from their recorded footsteps takes nothing");
  require(w2.damage()==18,"Recorded Footsteps deals 18");
  // The footstep zone does not follow the target: it stays at the telegraph position.
  ArchivistChick w3;
  forceTelegraph(w3,ArchivistAttack::RecordedFootsteps);
  require(w3.footX==0 && w3.footZ==3.5f,"the footstep zone is fixed at the telegraph position");
  w3.step(viewsAt(5,0)); // the target moves away during the telegraph
  require(w3.footX==0 && w3.footZ==3.5f,"the footstep zone does not follow the target");
 }
 // --- Margin Note: the note zone discharges at tick 45 (0 damage) and shoves; outside it is safe ---
 {
  ArchivistChickEncounter e{BossId::ArchivistChick,800,350,1};
  auto& w=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w,ArchivistAttack::MarginNote,44);
  p0.x=0; p0.z=3.5f; // in the note zone
  float beforeX=p0.x, beforeZ=p0.z;
  e.step(idle());
  require(w.impact && p0.health==100,"a player in the note zone takes no damage (the note is a shove, not a hit)");
  require((p0.x!=beforeX || p0.z!=beforeZ),"a player in the note zone is shoved by the note");
  ArchivistChickEncounter e2{BossId::ArchivistChick,800,350,1};
  auto& w2=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w2,ArchivistAttack::MarginNote,44);
  q0.x=0; q0.z=0; // out of the note zone
  e2.step(idle());
  require(q0.health==100 && q0.x==0 && q0.z==0,"a player out of the note zone takes nothing and is not shoved");
  require(w2.damage()==0,"Margin Note deals 0");
  // The note grabs (shoves) only during its own execute.
  ArchivistChick w3;
  forceExecute(w3,ArchivistAttack::MarginNote,10);
  require(w3.grabs(),"the note grabs during its execute");
  ArchivistChick w4;
  forceExecute(w4,ArchivistAttack::RecordedFootsteps,10);
  require(!w4.grabs(),"the footsteps do not grab");
 }
 // --- Revised Edition: the zone revises at tick 30 to the target's current position, then discharges at tick 45 ---
 {
  ArchivistChick w;
  forceTelegraph(w,ArchivistAttack::RevisedEdition);
  require(w.revX==0 && w.revZ==3.5f,"the revised zone starts at the target's position");
  w.step(viewsAt(0,3.5f)); // telegraph timer 1 -> Execute
  require(w.state==BossState::Execute,"the telegraph ends in Execute");
  // The target moves to (5,0) before tick 30; the zone should revise to (5,0).
  // Elapsed counts 1..30 over 30 Execute steps; the revision fires at elapsed==30.
  for(int i=0;i<30;i++) w.step(viewsAt(5,0));
  require(w.revX==5 && w.revZ==0,"the revised zone moves to the target's current position at tick 30");
  ArchivistChickEncounter e{BossId::ArchivistChick,800,350,1};
  auto& w2=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w2,ArchivistAttack::RevisedEdition,44);
  w2.revX=0; w2.revZ=3.5f; // the revised zone (as if the target stood at (0,3.5) at tick 30)
  p0.x=0; p0.z=3.5f; // standing where the target was at tick 30
  e.step(idle());
  require(w2.impact && p0.health==88,"a player standing on the revised zone takes 12 when it discharges");
  ArchivistChickEncounter e2{BossId::ArchivistChick,800,350,1};
  auto& w3=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w3,ArchivistAttack::RevisedEdition,44);
  w3.revX=0; w3.revZ=3.5f;
  q0.x=0; q0.z=0; // moved away from the revised zone
  e2.step(idle());
  require(q0.health==100,"a player who moved away from the revised zone takes nothing");
  require(w3.damage()==12,"Revised Edition deals 12");
 }
 // --- Encounter: HP scales with the party; eggs damage the boss; defeat ends the fight ---
 {
  ArchivistChickEncounter solo{BossId::ArchivistChick,800,350,1};
  require(solo.bossMaxHealth==800,"solo Archivist Chick has 800 HP");
  ArchivistChickEncounter quad{BossId::ArchivistChick,800,350,15};
  require(quad.bossMaxHealth==1850,"four-player Archivist Chick has 1850 HP");
  require(!quad.boss.stuns() && !quad.boss.poisons(),"the Archivist neither stuns nor poisons");
  require(!quad.boss.ventPanelAt(0,0) && !quad.boss.suctionActive(),"the Archivist has no vent or suction mechanic");
  ArchivistChickEncounter e{BossId::ArchivistChick,800,350,1};
  e.bossHealth=5; e.boss.x=0; e.boss.z=-2;
  auto& p0=e.arena.players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto fire=idle(); fire[0].fire=true; e.step(fire);
  for(int i=0;i<60 && !e.defeated;i++) e.step(idle());
  require(e.defeated && e.boss.state==BossState::Defeated,"the killing egg defeats the Archivist");
 }
 // --- World trigger: the library stacks on Kelley Square's north-east side starts the fight ---
 {
  Session s; exploreIn(s,AreaId::KelleySquare,1);
  s.step(idle(),1); // clear the post-enter hold
  s.world.walkers[0].x=3; s.world.walkers[0].z=-3;
  auto press=idle(); press[0].interact=true;
  s.step(press,1);
  require(!s.regionalActive() && s.shopVisit.active && s.shopVisit.boss==BossId::ArchivistChick,"the first Square at the library stacks steps inside the shop");
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);} s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // walk to the counter, menu, order
  require(s.regionalActive() && s.regional->id()==BossId::ArchivistChick,"Square at the library stacks starts the Archivist Chick fight");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::ArchivistChick)].discovered,"the fight marks the Archivist discovered");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::ArchivistChick)].encountered,"the fight marks the Archivist encountered");
  require(bossMapArea(BossId::ArchivistChick)==AreaId::KelleySquare,"the Archivist maps to Kelley Square");
  // C2: the guide carries the discovery mask from bossProgress (the
  // fight above marked this boss discovered), so the challenge line
  // shows through the real derivation, not a bare worldText call.
  const std::string text=s.explorationGuideText(1);
  require(text.find("Archivist Chick reads the record")!=std::string::npos,"Kelley Square names the library stacks challenge");
  require(validCinematicRegistry(),"the cinematic registry validates with the archivist_chick_intro");
  require(cinematicDefById("archivist_chick_intro")!=nullptr,"the archivist_chick_intro cinematic exists");
  // The pork house (-5,-2) still works: it sits 8.06 from the library stacks trigger.
  Session s2; exploreIn(s2,AreaId::KelleySquare,1);
  s2.step(idle(),1);
  s2.world.walkers[0].x=-5; s2.world.walkers[0].z=-2;
  auto press2=idle(); press2[0].interact=true;
  s2.step(press2,1);
  require(!s2.regionalActive() && s2.shopVisit.active && s2.shopVisit.boss==BossId::ChashuEmperor,"the first Square at the pork house steps inside the ChashuEmperor shop");
  for(int t=0;t<1500 && s2.shopVisit.active && !s2.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s2.shopVisit.x[0],-1.f,1.f);s2.step(w,1);} s2.step(idle(),1); s2.step(press2,1); s2.step(idle(),1); s2.step(press2,1); // walk to the counter, menu, order
  require(s2.regionalActive() && s2.regional->id()==BossId::ChashuEmperor,"Square at the pork house starts the Chashu Emperor fight, not the Archivist");
 }
 // --- Victory: defeat + liberation + the archive seal; the seal count grows ---
 {
  Session s; exploreIn(s,AreaId::KelleySquare,1);
  require(s.startRegionalFight(BossId::ArchivistChick,1),"the Archivist Chick fight starts");
  resolveIntro(s,1);
  s.regional->setBossHealth(1);
  auto& p0=s.regional->arena().players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto fire=idle(); fire[0].fire=true; s.step(fire,1);
  for(int i=0;i<300 && s.regionalActive();i++) s.step(idle(),1);
  require(!s.regionalActive(),"victory ends the fight");
  const auto& rec=s.bossProgress.bosses[static_cast<std::size_t>(BossId::ArchivistChick)];
  require(rec.defeated && rec.restaurantLiberated && rec.rewardClaimed,"victory records defeat, liberation, and the reward");
  require(sealCount(s.bossProgress)==1,"one seal after the first regional victory");
  const std::string saved=saveBossProgress(s.bossProgress);
  BossProgress loaded{}; require(loadBossProgress(saved,loaded),"RTBOSS round-trips the Archivist victory");
  require(loaded.bosses[static_cast<std::size_t>(BossId::ArchivistChick)].defeated,"the loaded record keeps the Archivist defeated");
  require(sealCount(loaded)==1,"the loaded record keeps one seal");
  // A beaten Archivist cannot be challenged again.
  Session s2; exploreIn(s2,AreaId::KelleySquare,1);
  s2.bossProgress=s.bossProgress;
  s2.step(idle(),1);
  s2.world.walkers[0].x=3; s2.world.walkers[0].z=-3;
  auto press=idle(); press[0].interact=true;
  s2.step(press,1);
  require(!s2.regionalActive(),"a beaten Archivist cannot be challenged again");
 }
 std::cout<<"archivist_chick checks="<<checks<<" PASS; satori (the record, the pattern, the revision), the downtown library stacks trigger on Kelley Square's north-east side, the archive seal; no device tests\n";
 return 0;
}
