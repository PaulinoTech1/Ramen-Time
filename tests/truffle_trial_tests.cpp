// The Truffle Tyrant, reworked (Three Boars PIG-03): the Palate
// Trial. The Earth Boar judges every bowl by aroma alone. Every
// Perfect Plate attack presents three plates in a row across the
// target, the real one at the target's feet and two decoys 2.5 units
// to either side; only the real plate steams, and the steam never
// moves after the trial is presented. An egg that has flown at least
// 0.25 s and lands on a plate judges the trial: the correct plate
// spoils the NEXT attack (a 15-tick telegraph, then it fizzles without
// executing), a decoy hurries it (its telegraph is 15 ticks shorter).
// One judgment per trial; an unjudged trial expires when the attack
// ends. The fragrance cloud has three states by execute thirds
// (Fresh / Concentrated / Dissipating); while Dissipating it is spent
// (no poison, no boundary). Each Critics' Rejection announces one of
// three judgments, fixed at Telegraph: Rejection shoves away (the old
// behavior), Revision reverses the shove, Approval opens the Tyrant
// instead of shoving (eggs deal half again). Damage numbers never
// change (0 / 15 / 0), the solo HP stays 650, and he still never
// stuns: mechanics-first difficulty, no HP inflation, no one-shot.
#include <cmath>
#include <iostream>
#include <string>
#include "../gameplay/boss_encounter.h"
#include "../gameplay/bosses/truffle_tyrant.h"
#include "../gameplay/loadouts.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,4>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static std::array<CombatantView,4> viewsAt(float x,float z) {
 std::array<CombatantView,4> v{};
 v[0]={x,z,true,false,100};
 return v;
}
// Drive a TruffleTyrant to a chosen attack's Execute phase with the
// telegraph already set up (plate as the Approach transition would set
// it for a target at (0, 3.5), boss at (0, -2)). The trial is NOT
// presented: forceTelegraph bypasses the transition, so trial tests
// present it with presentTrial below. The judgment stays Rejection,
// so a forced Critics reads as the old behavior.
static void forceTelegraph(TruffleTyrant& w,TruffleAttack a) {
 w.state=BossState::Telegraph; w.attack=a; w.timer=1; w.target=0; w.elapsed=0; w.hitMask=0;
 w.directionX=0; w.directionZ=1;
 if(a==TruffleAttack::PerfectPlate) {
  w.plateX=0; w.plateZ=3.5f; w.plateMarked=true;
 }
}
// Present a trial the way the real transition would for a target at
// (0, 3.5), boss at (0, -2), direction (0, 1): the real slot sits at
// the target's feet, decoys 2.5 units to either side along the
// perpendicular.
static void presentTrial(TruffleTyrant& w,int real) {
 w.trialReal=real;
 for(int i=0;i<3;i++) {
  const float off=static_cast<float>(i-real)*2.5f;
  w.trialX[static_cast<std::size_t>(i)]=std::clamp(0.f+(-1.f)*off,-6.f,6.f);
  w.trialZ[static_cast<std::size_t>(i)]=3.5f;
  w.trialSteam[static_cast<std::size_t>(i)]=(i==real);
 }
 w.plateX=0; w.plateZ=3.5f; w.plateMarked=true;
 w.trial=TrialState::Presented; w.trialCorrect=false;
}
// Drive cycles until a Perfect Plate Telegraph is observed (cap 4
// cycles; selection never repeats, so three cycles guarantee it).
// Leaves the boss in that Telegraph.
static bool driveToPlateTelegraph(TruffleTyrant& w,const std::array<CombatantView,4>& v) {
 for(int c=0;c<4;c++) {
  for(int i=0;i<60;i++) w.step(v);
  if(w.state==BossState::Telegraph && w.attack==TruffleAttack::PerfectPlate) return true;
  for(int i=0;i<TruffleTyrant::telegraphTicks(w.attack)+TruffleTyrant::executeTicks(w.attack)+TruffleTyrant::recoveryTicks(w.attack);i++) w.step(v);
 }
 return false;
}
// Drive cycles until a Critics' Rejection Telegraph is observed (cap
// 4 cycles). Leaves the boss in that Telegraph.
static bool driveToCriticsTelegraph(TruffleTyrant& w,const std::array<CombatantView,4>& v) {
 for(int c=0;c<4;c++) {
  for(int i=0;i<60;i++) w.step(v);
  if(w.state==BossState::Telegraph && w.attack==TruffleAttack::CriticsRejection) return true;
  for(int i=0;i<TruffleTyrant::telegraphTicks(w.attack)+TruffleTyrant::executeTicks(w.attack)+TruffleTyrant::recoveryTicks(w.attack);i++) w.step(v);
 }
 return false;
}
// Drive a Tyrant encounter until a trial is Presented (cap 1500
// ticks). Heals and repositions the players each 60-tick chunk so the
// drive survives the boss's attacks; P0 stays the target at (0, 3.5),
// P1 waits out of the way at (6, 3.5).
static bool driveEncounterToTrial(TruffleTyrantEncounter& enc) {
 for(int t=0;t<1500;t+=60) {
  auto& p0=enc.arena.players[0]; auto& p1=enc.arena.players[1];
  p0.x=0; p0.z=3.5f; p0.health=100; p0.poisonDoses=0;
  p1.x=6; p1.z=3.5f; p1.health=100; p1.poisonDoses=0;
  for(int i=0;i<60;i++) { enc.step(idle()); if(enc.boss.trialState()==TrialState::Presented) return true; }
 }
 return enc.boss.trialState()==TrialState::Presented;
}
static bool anyEggActive(const TruffleTyrantEncounter& enc) {
 for(const auto& e:enc.arena.eggs) if(e.active) return true;
 return false;
}
int main() {
 // --- The trial starts Idle, the judgment starts Rejection ---
 {
  TruffleTyrant w;
  require(w.trialState()==TrialState::Idle,"the trial starts Idle");
  require(w.judgmentState()==CriticsJudgment::Rejection,"the judgment starts Rejection");
  require(w.aromaState()==AromaState::Fresh,"the aroma starts Fresh");
  require(std::string(TruffleTyrant::judgmentName(CriticsJudgment::Rejection))=="Rejection","Rejection is named Rejection");
  require(std::string(TruffleTyrant::judgmentName(CriticsJudgment::Revision))=="Revision","Revision is named Revision");
  require(std::string(TruffleTyrant::judgmentName(CriticsJudgment::Approval))=="Approval","Approval is named Approval");
  require(w.trialsPresented==0 && w.trialsJudgedCorrect==0 && w.trialsJudgedWrong==0 && w.attacksSpoiled==0,"no trial telemetry yet");
 }
 // --- The trial is presented through the real transition: three
 // plates, the real one at the target's feet, only it steaming ---
 {
  TruffleTyrant w;
  auto v=viewsAt(0,3.5f);
  require(driveToPlateTelegraph(w,v),"a Perfect Plate Telegraph appears within four cycles");
  require(w.trialState()==TrialState::Presented,"the trial is Presented at the Perfect Plate Telegraph");
  require(w.trialReal>=0 && w.trialReal<3,"the real slot is one of the three plates");
  require(w.plateMarked && w.trialX[static_cast<std::size_t>(w.trialReal)]==w.plateX && w.trialZ[static_cast<std::size_t>(w.trialReal)]==w.plateZ,"the real plate is the marked plate at the target's feet");
  int steaming=0;
  for(int i=0;i<3;i++) if(w.trialSteam[static_cast<std::size_t>(i)]) { steaming++; require(i==w.trialReal,"only the real plate steams"); }
  require(steaming==1,"exactly one plate steams");
  for(int i=0;i<3;i++) for(int j=i+1;j<3;j++) {
   const float dx=w.trialX[static_cast<std::size_t>(i)]-w.trialX[static_cast<std::size_t>(j)],dz=w.trialZ[static_cast<std::size_t>(i)]-w.trialZ[static_cast<std::size_t>(j)];
   require(dx*dx+dz*dz>=4.f,"the three plates are distinct positions");
  }
  require(w.trialsPresented==1,"one trial presented");
  // The steam never moves after presentation: run the telegraph and
  // the trial still names the same real plate.
  const int real=w.trialReal;
  for(int i=0;i<TruffleTyrant::telegraphTicks(w.attack);i++) w.step(v);
  require(w.state==BossState::Execute && w.trialReal==real && w.trialSteam[static_cast<std::size_t>(real)],"the steam stays on the real plate through the telegraph");
  // The decoys are never dangerous, even at the serve tick.
  for(int i=0;i<45;i++) w.step(v);
  require(w.state==BossState::Execute && w.elapsed==45,"serve tick reached");
  require(w.danger(w.plateX,w.plateZ),"the real plate is served at tick 45");
  for(int i=0;i<3;i++) if(i!=w.trialReal) require(!w.danger(w.trialX[static_cast<std::size_t>(i)],w.trialZ[static_cast<std::size_t>(i)]),"a decoy plate is never dangerous");
 }
 // --- Trial resolution: arming, correct, wrong, one judgment only ---
 {
  TruffleTyrant w;
  presentTrial(w,1);
  require(!w.tryPlateHit(0,3.5f,0.1f),"an egg under 0.25 s old cannot judge a plate");
  require(w.trialState()==TrialState::Presented,"the unarmed egg leaves the trial Presented");
  require(!w.tryPlateHit(0,0,0.3f),"an egg far from every plate judges nothing");
  require(w.tryPlateHit(-2.5f,3.5f,0.3f),"an armed egg on a decoy judges the trial");
  require(w.trialState()==TrialState::Judged && !w.trialCorrect,"the decoy judgment is wrong");
  require(w.nextAttackHastened && !w.nextAttackSpoiled,"a wrong judgment hurries the next attack");
  require(w.trialsJudgedWrong==1,"one wrong judgment counted");
  require(!w.tryPlateHit(0,3.5f,0.3f),"a judged trial answers no plate");
  require(w.trialsJudgedWrong==1,"the second strike does not double-count");
  TruffleTyrant w2;
  presentTrial(w2,0);
  require(w2.tryPlateHit(0,3.5f,0.3f),"an armed egg on the real plate judges the trial");
  require(w2.trialState()==TrialState::Judged && w2.trialCorrect,"the real-plate judgment is correct");
  require(w2.nextAttackSpoiled && !w2.nextAttackHastened,"a correct judgment spoils the next attack");
  require(w2.trialsJudgedCorrect==1,"one correct judgment counted");
  // A decoy clamped onto the real plate's spot by the arena wall can
  // never steal a correct judgment: the real plate is checked first.
  TruffleTyrant w3;
  presentTrial(w3,1);
  w3.trialX[0]=0; w3.trialZ[0]=3.5f; // a decoy stacked on the real plate
  require(w3.tryPlateHit(0,3.5f,0.3f) && w3.trialCorrect,"the stacked spot still judges correct");
 }
 // --- A correct judgment spoils the next attack: 15-tick telegraph,
 // then Recovery, never Execute ---
 {
  TruffleTyrant w;
  auto v=viewsAt(0,3.5f);
  w.nextAttackSpoiled=true;
  for(int i=0;i<60;i++) w.step(v);
  require(w.state==BossState::Telegraph && w.timer==15 && w.attackSpoiled,"the spoiled attack telegraphs for 15 ticks");
  bool sawExecute=false;
  for(int i=0;i<15;i++) { w.step(v); if(w.state==BossState::Execute) sawExecute=true; }
  require(!sawExecute && w.state==BossState::Recovery,"the spoiled attack fizzles into Recovery without executing");
  require(w.attacksSpoiled==1,"one attack spoiled");
  require(!w.nextAttackSpoiled && !w.attackSpoiled,"the verdict is consumed once");
 }
 // --- A wrong judgment hurries the next attack by 15 ticks ---
 {
  TruffleTyrant w;
  auto v=viewsAt(0,3.5f);
  w.nextAttackHastened=true;
  for(int i=0;i<60;i++) w.step(v);
  require(w.state==BossState::Telegraph,"the hurried attack telegraphs");
  require(w.timer==TruffleTyrant::telegraphTicks(w.attack)-15,"the hurried telegraph is 15 ticks shorter");
  const int tele=w.timer;
  for(int i=0;i<tele;i++) w.step(v);
  require(w.state==BossState::Execute,"the hurried attack still executes");
  require(!w.nextAttackHastened,"the verdict is consumed once");
 }
 // --- An unjudged trial expires when the attack ends ---
 {
  TruffleTyrant w;
  auto v=viewsAt(0,3.5f);
  require(driveToPlateTelegraph(w,v),"a Perfect Plate Telegraph appears");
  require(w.trialState()==TrialState::Presented,"the trial is Presented");
  for(int i=0;i<TruffleTyrant::telegraphTicks(w.attack)+TruffleTyrant::executeTicks(w.attack);i++) w.step(v);
  require(w.state==BossState::Recovery && w.trialState()==TrialState::Idle,"the unjudged trial expires at the end of the attack");
  require(!w.nextAttackSpoiled && !w.nextAttackHastened,"an expired trial leaves no verdict");
 }
 // --- The aroma states: Fresh and Concentrated poison, Dissipating
 // is spent (no poison, no boundary) ---
 {
  TruffleTyrant w; forceTelegraph(w,TruffleAttack::AromaticOverload);
  auto v=viewsAt(0,0);
  w.step(v); // telegraph -> Execute
  require(w.state==BossState::Execute && w.elapsed==0,"Aromatic Overload enters Execute");
  w.step(v); // elapsed 1: Fresh
  require(w.aromaState()==AromaState::Fresh,"execute ticks 1-40 are Fresh");
  require(w.poisons() && w.danger(0,0),"Fresh poisons inside the cloud");
  for(int i=0;i<39;i++) w.step(v); // elapsed 40
  require(w.aromaState()==AromaState::Fresh,"tick 40 is still Fresh");
  w.step(v); // elapsed 41
  require(w.aromaState()==AromaState::Concentrated,"execute ticks 41-80 are Concentrated");
  require(w.poisons() && w.danger(0,0),"Concentrated still poisons inside the cloud");
  for(int i=0;i<39;i++) w.step(v); // elapsed 80
  require(w.aromaState()==AromaState::Concentrated,"tick 80 is still Concentrated");
  w.step(v); // elapsed 81
  require(w.aromaState()==AromaState::Dissipating,"execute ticks 81-120 are Dissipating");
  require(!w.poisons() && !w.danger(0,0),"Dissipating neither poisons nor threatens");
  for(int i=0;i<38;i++) w.step(v); // elapsed 119
  require(w.state==BossState::Execute && w.aromaState()==AromaState::Dissipating,"tick 119 is still Dissipating");
  w.step(v); // elapsed 120: Recovery
  require(w.state==BossState::Recovery,"the execution ends at tick 120");
 }
 // --- The critics' judgments: announced at Telegraph, fixed for the
 // whole attack, each with its own response ---
 {
  // Approval opens the Tyrant: no shove, eggs deal half again.
  TruffleTyrant w; forceTelegraph(w,TruffleAttack::CriticsRejection);
  w.judgment=CriticsJudgment::Approval;
  auto v=viewsAt(0,0);
  w.step(v); // telegraph -> Execute
  require(w.state==BossState::Execute && !w.grabs(),"Approval does not shove during Execute");
  require(w.eggDamageTaken(11,false)==16,"Approval bonuses an egg 11 -> 16");
  require(w.eggDamageTaken(33,true)==49,"Approval bonuses a charged egg 33 -> 49");
  w.step(v); // first Execute tick: the wave is live
  require(w.danger(0,0),"the wave is still marked during Approval");
  // Rejection and Revision keep base egg damage.
  TruffleTyrant w2; forceTelegraph(w2,TruffleAttack::CriticsRejection);
  w2.judgment=CriticsJudgment::Rejection;
  w2.step(v);
  require(w2.eggDamageTaken(11,false)==11,"Rejection takes base egg damage");
  require(w2.grabs(),"Rejection shoves during Execute");
  TruffleTyrant w3; forceTelegraph(w3,TruffleAttack::CriticsRejection);
  w3.judgment=CriticsJudgment::Revision;
  w3.step(v);
  require(w3.eggDamageTaken(11,false)==11,"Revision takes base egg damage");
  require(w3.grabs(),"Revision shoves during Execute");
  // Through the real transition: the judgment is drawn at Telegraph
  // and the direction follows it (toward the target, or reversed for
  // Revision). The judgment never changes mid-attack.
  TruffleTyrant w4;
  auto v4=viewsAt(0,3.5f);
  require(driveToCriticsTelegraph(w4,v4),"a Critics' Rejection Telegraph appears within four cycles");
  const CriticsJudgment j=w4.judgmentState();
  const float tx=0-w4.x,tz=3.5f-w4.z,tl=std::sqrt(tx*tx+tz*tz);
  const float dot=(w4.directionX*tx+w4.directionZ*tz)/tl;
  if(j==CriticsJudgment::Revision) require(dot<-0.99f,"Revision reverses the shove direction");
  else require(dot>0.99f,"Rejection and Approval face the target");
  for(int i=0;i<TruffleTyrant::telegraphTicks(w4.attack);i++) w4.step(v4);
  require(w4.state==BossState::Execute && w4.judgmentState()==j,"the judgment is fixed for the whole attack");
  require(w4.grabs()==(j!=CriticsJudgment::Approval),"only Approval skips the shove");
  require(!w4.stuns() && !w4.poisons(),"Critics' Rejection neither stuns nor poisons");
 }
 // --- Defeat clears the trial and the verdicts ---
 {
  TruffleTyrant w;
  presentTrial(w,2);
  w.nextAttackSpoiled=true;
  w.defeat();
  require(w.state==BossState::Defeated && w.trialState()==TrialState::Idle,"defeat clears the trial");
  require(!w.nextAttackSpoiled && !w.nextAttackHastened && !w.attackSpoiled,"defeat clears the verdicts");
  require(!w.poisons() && !w.grabs(),"a defeated Tyrant neither poisons nor shoves");
 }
 // --- Damage numbers and HP are unchanged by PIG-03 ---
 {
  TruffleTyrant w;
  require(w.damage()==0,"Aromatic Overload deals 0 direct damage");
  forceTelegraph(w,TruffleAttack::PerfectPlate);
  require(w.damage()==15,"Perfect Plate deals 15");
  forceTelegraph(w,TruffleAttack::CriticsRejection);
  require(w.damage()==0,"Critics' Rejection deals 0 direct damage");
  require(!w.stuns(),"the Tyrant never stuns");
  TruffleTyrantEncounter enc(BossId::TruffleTyrant,650,350,1);
  require(enc.bossMaxHealth==650,"solo Truffle Tyrant still has 650 HP");
  require(enc.bossHealth==650,"the encounter starts at full HP");
 }
 // --- Encounter: a real thrown egg judges the trial correct, the
 // judging egg deals no boss damage, and the next attack fizzles ---
 {
  std::array<BuildModifiers,4> builds{};
  for(int p=0;p<4;p++) builds[static_cast<std::size_t>(p)]=computePlayerBuild(CharacterLevel{},PlayerLoadout{startingLoadout()},nullptr);
  TruffleTyrantEncounter enc(BossId::TruffleTyrant,650,350,3);
  enc.applyBuilds(builds);
  require(driveEncounterToTrial(enc),"a trial is Presented within 1500 ticks");
  const int real=enc.boss.trialReal;
  const float rx=enc.boss.trialX[static_cast<std::size_t>(real)],rz=enc.boss.trialZ[static_cast<std::size_t>(real)];
  require(enc.boss.trialX[static_cast<std::size_t>(real)]==enc.boss.plateX,"the real plate is the marked plate in the encounter");
  // P1 throws from (4.5, 3.5) along the plate row: the egg passes the
  // near decoy while unarmed, arms, and strikes the real plate.
  auto& p1=enc.arena.players[1];
  p1.x=4.5f; p1.z=3.5f; p1.facingX=-1; p1.facingZ=0; p1.inventory=12; p1.health=100;
  const int before=enc.bossHealth;
  auto in=idle(); in[1].fire=true; enc.step(in);
  for(int i=0;i<60 && enc.boss.trialState()==TrialState::Presented;i++) enc.step(idle());
  require(enc.boss.trialState()==TrialState::Judged && enc.boss.trialCorrect,"the thrown egg judged the trial correct");
  require(enc.bossHealth==before,"the judging egg dealt no boss damage");
  require(!anyEggActive(enc),"the judging egg was consumed by the plate");
  // Drive to the next Telegraph: it is the spoiled one.
  bool sawSpoiled=false;
  for(int t=0;t<600 && !sawSpoiled;t++) {
   const int prev=static_cast<int>(enc.boss.state);
   enc.step(idle());
   if(prev==static_cast<int>(BossState::Approach) && enc.boss.state==BossState::Telegraph) {
    require(enc.boss.timer==15 && enc.boss.attackSpoiled,"the spoiled attack telegraphs for 15 ticks");
    sawSpoiled=true;
   }
   enc.arena.players[0].health=100; enc.arena.players[1].health=100;
  }
  require(sawSpoiled,"the spoiled Telegraph appears within 600 ticks");
  bool sawExecute=false;
  for(int i=0;i<15;i++) { enc.step(idle()); if(enc.boss.state==BossState::Execute) sawExecute=true; }
  require(!sawExecute && enc.boss.state==BossState::Recovery,"the spoiled attack fizzles in the encounter");
  require(enc.boss.attacksSpoiled==1,"one attack spoiled in the encounter");
 }
 // --- Encounter: a real thrown egg judges the trial wrong, and the
 // next attack's telegraph is 15 ticks shorter ---
 {
  std::array<BuildModifiers,4> builds{};
  for(int p=0;p<4;p++) builds[static_cast<std::size_t>(p)]=computePlayerBuild(CharacterLevel{},PlayerLoadout{startingLoadout()},nullptr);
  TruffleTyrantEncounter enc(BossId::TruffleTyrant,650,350,3);
  enc.applyBuilds(builds);
  require(driveEncounterToTrial(enc),"a trial is Presented within 1500 ticks");
  const int real=enc.boss.trialReal;
  const int decoy=(real+1)%3;
  const float dx=enc.boss.trialX[static_cast<std::size_t>(decoy)],dz=enc.boss.trialZ[static_cast<std::size_t>(decoy)];
  // P1 throws from 3.5 units south of the decoy, straight at it: the
  // egg arms on the way and strikes the decoy, never the real plate
  // (the boss stands 2.5 units off the flight line).
  auto& p1=enc.arena.players[1];
  p1.x=dx; p1.z=dz-3.5f; p1.facingX=0; p1.facingZ=1; p1.inventory=12; p1.health=100;
  const int before=enc.bossHealth;
  auto in=idle(); in[1].fire=true; enc.step(in);
  for(int i=0;i<60 && enc.boss.trialState()==TrialState::Presented;i++) enc.step(idle());
  require(enc.boss.trialState()==TrialState::Judged && !enc.boss.trialCorrect,"the thrown egg judged the trial wrong");
  require(enc.bossHealth==before,"the wrong judging egg dealt no boss damage");
  bool sawHurried=false;
  for(int t=0;t<600 && !sawHurried;t++) {
   const int prev=static_cast<int>(enc.boss.state);
   enc.step(idle());
   if(prev==static_cast<int>(BossState::Approach) && enc.boss.state==BossState::Telegraph) {
    require(enc.boss.timer==TruffleTyrant::telegraphTicks(enc.boss.attack)-15,"the hurried telegraph is 15 ticks shorter");
    sawHurried=true;
   }
   enc.arena.players[0].health=100; enc.arena.players[1].health=100;
  }
  require(sawHurried,"the hurried Telegraph appears within 600 ticks");
 }
 // --- Encounter: an egg thrown from atop the real plate cannot judge
 // it (it is unarmed on the way out) and hits the boss instead ---
 {
  std::array<BuildModifiers,4> builds{};
  for(int p=0;p<4;p++) builds[static_cast<std::size_t>(p)]=computePlayerBuild(CharacterLevel{},PlayerLoadout{startingLoadout()},nullptr);
  TruffleTyrantEncounter enc(BossId::TruffleTyrant,650,350,3);
  enc.applyBuilds(builds);
  require(driveEncounterToTrial(enc),"a trial is Presented within 1500 ticks");
  auto& p0=enc.arena.players[0];
  p0.x=enc.boss.plateX; p0.z=enc.boss.plateZ; p0.facingX=0; p0.facingZ=-1; p0.inventory=12; p0.health=100;
  const int before=enc.bossHealth;
  auto in=idle(); in[0].fire=true; enc.step(in);
  for(int i=0;i<60 && enc.bossHealth==before;i++) enc.step(idle());
  require(enc.boss.trialState()==TrialState::Presented,"the egg from atop the plate leaves the trial Presented");
  require(enc.bossHealth==before-11,"that egg hit the boss instead (11)");
 }
 // --- Encounter: the Dissipating cloud stops poisoning ---
 {
  std::array<BuildModifiers,4> builds{};
  for(int p=0;p<4;p++) builds[static_cast<std::size_t>(p)]=computePlayerBuild(CharacterLevel{},PlayerLoadout{startingLoadout()},nullptr);
  TruffleTyrantEncounter enc(BossId::TruffleTyrant,650,350,1);
  enc.applyBuilds(builds);
  auto& pl=enc.arena.players[0];
  pl.x=0; pl.z=0; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
  forceTelegraph(enc.boss,TruffleAttack::AromaticOverload);
  for(int i=0;i<5;i++) enc.step(idle());
  require(pl.poisonDoses==1,"the Fresh cloud poisons a player standing in it");
  for(int i=0;i<80;i++) enc.step(idle()); // into Dissipating (elapsed ~86)
  require(enc.boss.state==BossState::Execute && enc.boss.aromaState()==AromaState::Dissipating,"the cloud is Dissipating");
  pl.poisonDoses=0; pl.poisonImmuneTicks=0; pl.health=100;
  for(int i=0;i<10;i++) enc.step(idle());
  require(pl.poisonDoses==0,"the Dissipating cloud adds no dose");
  require(pl.health==100,"the cloud still deals no direct damage");
 }
 // --- Encounter: Approval does not shove, and its eggs deal 16 ---
 {
  std::array<BuildModifiers,4> builds{};
  for(int p=0;p<4;p++) builds[static_cast<std::size_t>(p)]=computePlayerBuild(CharacterLevel{},PlayerLoadout{startingLoadout()},nullptr);
  TruffleTyrantEncounter enc(BossId::TruffleTyrant,650,350,1);
  enc.applyBuilds(builds);
  auto& pl=enc.arena.players[0];
  pl.x=0; pl.z=0; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
  forceTelegraph(enc.boss,TruffleAttack::CriticsRejection);
  enc.boss.judgment=CriticsJudgment::Approval;
  for(int i=0;i<5;i++) enc.step(idle());
  require(enc.boss.state==BossState::Execute,"Approval enters Execute");
  require(pl.z==0,"Approval does not shove the player");
  const int before=enc.bossHealth;
  auto in=idle(); in[0].fire=true; enc.step(in);
  for(int i=0;i<60 && enc.bossHealth==before;i++) enc.step(idle());
  require(enc.bossHealth==before-16,"an egg during Approval deals 16");
 }
 // --- Encounter: Revision shoves toward the Tyrant ---
 {
  std::array<BuildModifiers,4> builds{};
  for(int p=0;p<4;p++) builds[static_cast<std::size_t>(p)]=computePlayerBuild(CharacterLevel{},PlayerLoadout{startingLoadout()},nullptr);
  TruffleTyrantEncounter enc(BossId::TruffleTyrant,650,350,3);
  enc.applyBuilds(builds);
  bool sawRevision=false;
  for(int t=0;t<4000 && !sawRevision;t+=60) {
   auto& p0=enc.arena.players[0]; auto& p1=enc.arena.players[1];
   p0.x=0; p0.z=3.5f; p0.health=100; p0.poisonDoses=0;
   p1.x=6; p1.z=3.5f; p1.health=100; p1.poisonDoses=0;
   for(int i=0;i<60;i++) {
    enc.step(idle());
    if(enc.boss.attack==TruffleAttack::CriticsRejection && enc.boss.state==BossState::Telegraph && enc.boss.judgmentState()==CriticsJudgment::Revision) { sawRevision=true; break; }
   }
  }
  require(sawRevision,"a Revision Rejection appears within 4000 ticks");
  const float bx=enc.boss.x,bz=enc.boss.z;
  auto& p0=enc.arena.players[0];
  p0.x=bx; p0.z=bz+2.f; p0.health=100; p0.poisonDoses=0;
  for(int i=0;i<60 && enc.boss.state!=BossState::Execute;i++) enc.step(idle());
  require(enc.boss.state==BossState::Execute,"the Revision Rejection is executing");
  for(int i=0;i<5;i++) enc.step(idle());
  require(p0.z<bz,"Revision shoves the player toward the Tyrant");
  require(std::fabs(p0.z-(bz-2.f))<0.01f,"the Revision shove moves the player 4 units toward the Tyrant");
 }
 std::cout<<"truffle_trial checks="<<checks<<" PASS\n"; return 0;
}
