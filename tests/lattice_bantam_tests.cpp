// The Lattice Bantam (Worcester Polytechnic Institute, regional chicken
// 6, Fourteen Seals M4): the boss state machine (Load-Bearing Error,
// Kinematic Chain, Tolerance Stack), the RegionalBossEncounter wrapper,
// the Norwich Street machine-shop trigger, the regional revive, and the
// lattice seal.
#include <iostream>
#include <string>
#include "../gameplay/boss_encounter.h"
#include "../gameplay/bosses/lattice_bantam.h"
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
// Drive a LatticeBantam to a chosen attack's Execute phase with the
// telegraph already set up for a target at (0, 3.5).
static void forceTelegraph(LatticeBantam& w,LatticeAttack a) {
 w.state=BossState::Telegraph; w.attack=a; w.timer=1; w.target=0; w.elapsed=0; w.hitMask=0;
 w.directionX=0; w.directionZ=1;
 if(a==LatticeAttack::LoadBearingError) {
  w.beamX[0]=-3.f; w.beamX[1]=0; w.beamX[2]=3.f; w.loadBeam=1;
 } else if(a==LatticeAttack::KinematicChain) {
  w.chainX=-6.f; w.chainZ=3.5f;
 } else {
  w.zoneX[0]=-3; w.zoneZ[0]=3.5f; w.zoneX[1]=0; w.zoneZ[1]=3.5f; w.zoneX[2]=3; w.zoneZ[2]=3.5f;
 }
}
static void forceExecute(LatticeBantam& w,LatticeAttack a,int elapsed) {
 forceTelegraph(w,a);
 w.state=BossState::Execute; w.elapsed=elapsed; w.timer=10; w.impact=false;
 if(a==LatticeAttack::KinematicChain) { w.impact=true; w.chainX=-6.f+static_cast<float>(elapsed)*0.1f; }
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
  const AttackDef* load=attackDef("load_bearing_error");
  const AttackDef* chain=attackDef("kinematic_chain");
  const AttackDef* tol=attackDef("tolerance_stack");
  require(load && chain && tol,"the three Lattice Bantam attacks exist in the registry");
  require(LatticeBantam::telegraphTicks(LatticeAttack::LoadBearingError)==load->telegraphTicks && LatticeBantam::executeTicks(LatticeAttack::LoadBearingError)==load->executionTicks && LatticeBantam::recoveryTicks(LatticeAttack::LoadBearingError)==load->recoveryTicks,"Load-Bearing Error timings match the registry (75/90/60)");
  require(LatticeBantam::telegraphTicks(LatticeAttack::KinematicChain)==chain->telegraphTicks && LatticeBantam::executeTicks(LatticeAttack::KinematicChain)==chain->executionTicks && LatticeBantam::recoveryTicks(LatticeAttack::KinematicChain)==chain->recoveryTicks,"Kinematic Chain timings match the registry (60/120/45)");
  require(LatticeBantam::telegraphTicks(LatticeAttack::ToleranceStack)==tol->telegraphTicks && LatticeBantam::executeTicks(LatticeAttack::ToleranceStack)==tol->executionTicks && LatticeBantam::recoveryTicks(LatticeAttack::ToleranceStack)==tol->recoveryTicks,"Tolerance Stack timings match the registry (60/90/45)");
  LatticeBantam w; w.attack=LatticeAttack::LoadBearingError; require(w.damage()==load->baseDamage && load->baseDamage==25,"Load-Bearing Error deals 25");
  w.attack=LatticeAttack::KinematicChain; require(w.damage()==chain->baseDamage && chain->baseDamage==18,"Kinematic Chain deals 18");
  w.attack=LatticeAttack::ToleranceStack; require(w.damage()==tol->baseDamage && tol->baseDamage==15,"Tolerance Stack deals 15");
  const BossDef* def=bossDefByIdStr("lattice_bantam");
  require(def && std::string(def->seal)=="lattice_seal" && std::string(def->district)=="Worcester Polytechnic Institute" && def->attackCount==3,"the registry row names the lattice seal, WPI, and three attacks");
  require(validBossRegistry(),"the boss registry validates with the Lattice Bantam");
 }
 // --- State machine: Approach -> Telegraph -> Execute -> Recovery -> Approach ---
 {
  LatticeBantam w;
  require(w.state==BossState::Approach && w.x==0 && w.z==-2,"the Bantam starts in Approach at (0,-2)");
  for(int i=0;i<60;i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Telegraph,"Approach ends in Telegraph after 60 ticks");
  require(w.timer==LatticeBantam::telegraphTicks(w.attack),"telegraph timer matches the chosen attack");
  for(int i=0;i<LatticeBantam::telegraphTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Execute,"telegraph ends in Execute");
  for(int i=0;i<LatticeBantam::executeTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Recovery,"execute ends in Recovery");
  for(int i=0;i<LatticeBantam::recoveryTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Approach,"recovery ends in Approach");
  // Attack selection never repeats the previous attack.
  LatticeBantam v; auto views=viewsAt(0,3.5f); LatticeAttack last=LatticeAttack::LoadBearingError;
  for(int k=0;k<12;k++) {
   LatticeAttack next=latticeSelectAttack(v,views,0,last);
   require(next!=last,"attack selection never repeats the previous attack");
   last=next;
  }
 }
 // --- Load-Bearing Error: the sagging beam collapses at execute tick 60; the other beams hold ---
 {
  LatticeBantamEncounter e{BossId::LatticeBantam,600,350,1};
  auto& w=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w,LatticeAttack::LoadBearingError,59);
  p0.x=0; p0.z=3.5f; // on the load-bearing beam (beam 1, center)
  e.step(idle());
  require(w.impact && p0.health==75,"a player on the load-bearing beam takes 25 when it collapses");
  LatticeBantamEncounter e2{BossId::LatticeBantam,600,350,1};
  auto& w2=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w2,LatticeAttack::LoadBearingError,59);
  q0.x=3; q0.z=3.5f; // on a non-load-bearing beam
  e2.step(idle());
  require(q0.health==100,"a player on a beam that holds takes nothing");
  require(w2.damage()==25,"Load-Bearing Error deals 25");
  require(w2.loadBeam>=0 && w2.loadBeam<3,"the load-bearing beam is in range");
 }
 // --- Kinematic Chain: the chain sweeps in x; in its path is dangerous, out of its row is safe ---
 {
  LatticeBantam w;
  forceTelegraph(w,LatticeAttack::KinematicChain);
  require(w.chainX==-6.f && w.chainZ==3.5f,"the chain starts at the west edge on the target's row");
  w.step(viewsAt(0,3.5f)); // telegraph timer 1 -> Execute
  require(w.state==BossState::Execute,"the telegraph ends in Execute");
  require(w.impact,"the chain is live for the whole execute");
  LatticeBantamEncounter e{BossId::LatticeBantam,600,350,1};
  auto& w2=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w2,LatticeAttack::KinematicChain,60); // chainX = 0
  p0.x=0; p0.z=3.5f; // in the chain's path (center joint at x=0)
  e.step(idle());
  require(p0.health==82,"a player in the chain's path takes 18 once per sweep");
  LatticeBantamEncounter e2{BossId::LatticeBantam,600,350,1};
  auto& w3=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w3,LatticeAttack::KinematicChain,60);
  q0.x=0; q0.z=0; // out of the chain's row
  e2.step(idle());
  require(q0.health==100,"a player out of the chain's row takes nothing");
  require(w3.damage()==18,"Kinematic Chain deals 18");
 }
 // --- Tolerance Stack: the overlap of two zones discharges at tick 45; a single zone is safe ---
 {
  LatticeBantam w;
  forceTelegraph(w,LatticeAttack::ToleranceStack);
  // The zones are 3 apart with radius 1.5, so adjacent zones touch at
  // exactly one point; the overlap is the midpoint between two centers.
  require(!w.inStackUp(0,3.5f),"the center zone alone is within spec (safe)");
  require(w.inStackUp(-1.5f,3.5f),"the midpoint of two adjacent zones is the stack-up (dangerous)");
  require(!w.inStackUp(0,0),"off the zones is safe");
  LatticeBantamEncounter e{BossId::LatticeBantam,600,350,1};
  auto& w2=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w2,LatticeAttack::ToleranceStack,44);
  p0.x=-1.5f; p0.z=3.5f; // in the stack-up overlap
  e.step(idle());
  require(w2.impact && p0.health==85,"a player in the stack-up takes 15 when it discharges");
  LatticeBantamEncounter e2{BossId::LatticeBantam,600,350,1};
  auto& w3=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w3,LatticeAttack::ToleranceStack,44);
  q0.x=0; q0.z=3.5f; // in a single zone only
  e2.step(idle());
  require(q0.health==100,"a player in a single zone takes nothing");
  require(w3.damage()==15,"Tolerance Stack deals 15");
 }
 // --- Encounter: HP scales with the party; eggs damage the boss; defeat ends the fight ---
 {
  LatticeBantamEncounter solo{BossId::LatticeBantam,600,350,1};
  require(solo.bossMaxHealth==600,"solo Lattice Bantam has 600 HP");
  LatticeBantamEncounter quad{BossId::LatticeBantam,600,350,15};
  require(quad.bossMaxHealth==1650,"four-player Lattice Bantam has 1650 HP");
  require(!quad.boss.stuns() && !quad.boss.poisons() && !quad.boss.grabs(),"the Bantam neither stuns, poisons, nor grabs");
  require(!quad.boss.ventPanelAt(0,0) && !quad.boss.suctionActive(),"the Bantam has no vent or suction mechanic");
  LatticeBantamEncounter e{BossId::LatticeBantam,600,350,1};
  e.bossHealth=5; e.boss.x=0; e.boss.z=-2;
  auto& p0=e.arena.players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto fire=idle(); fire[0].fire=true; e.step(fire);
  for(int i=0;i<60 && !e.defeated;i++) e.step(idle());
  require(e.defeated && e.boss.state==BossState::Defeated,"the killing egg defeats the Bantam");
 }
 // --- World trigger: the machine shop on Norwich Street starts the fight ---
 {
  Session s; exploreIn(s,AreaId::NorwichStreet,1);
  s.step(idle(),1); // clear the post-enter hold
  s.world.walkers[0].x=3; s.world.walkers[0].z=3;
  auto press=idle(); press[0].interact=true;
  s.step(press,1);
  require(!s.regionalActive() && s.shopVisit.active && s.shopVisit.boss==BossId::LatticeBantam,"the first Square at the machine shop steps inside the shop");
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);} s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // walk to the counter, menu, order
  require(s.regionalActive() && s.regional->id()==BossId::LatticeBantam,"Square at the machine shop starts the Lattice Bantam fight");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::LatticeBantam)].discovered,"the fight marks the Bantam discovered");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::LatticeBantam)].encountered,"the fight marks the Bantam encountered");
  require(bossMapArea(BossId::LatticeBantam)==AreaId::NorwichStreet,"the Bantam maps to Norwich Street");
  // C2: the guide carries the discovery mask from bossProgress (the
  // fight above marked this boss discovered), so the challenge line
  // shows through the real derivation, not a bare worldText call.
  const std::string text=s.explorationGuideText(1);
  require(text.find("Lattice Bantam checks the load path")!=std::string::npos,"Norwich Street names the machine shop challenge");
  require(validCinematicRegistry(),"the cinematic registry validates with the lattice_bantam_intro");
  require(cinematicDefById("lattice_bantam_intro")!=nullptr,"the lattice_bantam_intro cinematic exists");
 }
 // --- Victory: defeat + liberation + the lattice seal; the seal count grows ---
 {
  Session s; exploreIn(s,AreaId::NorwichStreet,1);
  require(s.startRegionalFight(BossId::LatticeBantam,1),"the Lattice Bantam fight starts");
  resolveIntro(s,1);
  s.regional->setBossHealth(1);
  auto& p0=s.regional->arena().players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto fire=idle(); fire[0].fire=true; s.step(fire,1);
  for(int i=0;i<300 && s.regionalActive();i++) s.step(idle(),1);
  require(!s.regionalActive(),"victory ends the fight");
  const auto& rec=s.bossProgress.bosses[static_cast<std::size_t>(BossId::LatticeBantam)];
  require(rec.defeated && rec.restaurantLiberated && rec.rewardClaimed,"victory records defeat, liberation, and the reward");
  require(sealCount(s.bossProgress)==1,"one seal after the first regional victory");
  const std::string saved=saveBossProgress(s.bossProgress);
  BossProgress loaded{}; require(loadBossProgress(saved,loaded),"RTBOSS round-trips the Bantam victory");
  require(loaded.bosses[static_cast<std::size_t>(BossId::LatticeBantam)].defeated,"the loaded record keeps the Bantam defeated");
  require(sealCount(loaded)==1,"the loaded record keeps one seal");
  // A beaten Bantam cannot be challenged again.
  Session s2; exploreIn(s2,AreaId::NorwichStreet,1);
  s2.bossProgress=s.bossProgress;
  s2.step(idle(),1);
  s2.world.walkers[0].x=3; s2.world.walkers[0].z=3;
  auto press=idle(); press[0].interact=true;
  s2.step(press,1);
  require(!s2.regionalActive(),"a beaten Bantam cannot be challenged again");
 }
 std::cout<<"lattice_bantam checks="<<checks<<" PASS; chicken engineer (noodle lattice), the machine-shop trigger on Norwich Street, the lattice seal; no device tests\n";
 return 0;
}
