// Fight-feel depth pass 2 (autonomous run 2026-12-09): combat inputs
// honest. Measured windows pinned (throw gap, dodge cycle, charge
// curve), and the silent-drop gaps fixed: a charge release the throw
// cannot honour yet (full egg array, empty hands) is deferred like
// the guarded release instead of vanishing; holding L2
// to aim by hand never breaks the lock, as the Field Manual states;
// lock-on cannot toggle while stunned or cancelled, matching every
// other combat action. Presses eaten inside cooldown windows (fire,
// dodge, lock) and a charge release inside the throw cooldown are
// input buffering: deferring the cooldown release moved
// HOST_BENCH_CHECKSUM 3521 to 2799, so it is recorded for Boss ack
// with PR #64 and pinned here as current behaviour, not built.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include "../gameplay/arena.h"
#include "../gameplay/moves_tutorial.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static Arena regional(unsigned mask=1u) { Arena a(false); a.setPresence(mask); a.fightTargetValid=true; a.fightTargetX=0; a.fightTargetZ=-2; for(int i=0;i<12;i++) a.players[i].inventory=12; return a; }
static int eggsActive(const Arena& a) { int n=0; for(const auto& e:a.eggs) if(e.active) ++n; return n; }
int main() {
 // Measured windows: throw cooldown gap, dodge cycle, charge curve.
 {
  Arena a=regional(); auto in=idle(); in[0].fire=true;
  int throws=0,last=-100,minGap=999;
  for(int t=0;t<60;t++) { a.players[0].inventory=12; a.step(in); if(a.players[0].events&2) { ++throws; if(t-last<minGap) minGap=t-last; last=t; } a.clearEvents(); }
  require(throws==5 && minGap==13,"throw window: held fire throws every 13 ticks");
 }
 {
  Arena a=regional(); auto in=idle(); in[0].dodge=true;
  int first=-1,second=-1;
  for(int t=0;t<80;t++) { a.step(in); if(a.players[0].events&8) { if(first<0) first=t; else if(second<0) second=t; } a.clearEvents(); }
  require(first==0 && second==39,"dodge window: held dodge re-fires at tick 39 (0.18s dodge, 0.65s cooldown)");
 }
 {
  Arena a=regional(); auto in=idle(); in[0].charge=true;
  for(int t=0;t<59;t++) a.step(in);
  require(a.players[0].chargeTicks==59,"charge window: 59 ticks held is not full");
  a.step(in);
  require(a.players[0].chargeTicks==60,"charge window: full at 60 ticks");
  a.step(idle());
  int dmg=-1; for(const auto& e:a.eggs) if(e.active) dmg=e.damage;
  require(dmg==30,"charge window: full-charge egg deals 30");
 }
 // L2 aim by hand never breaks the lock (Field Manual Lock-on lesson).
 {
  Arena a=regional(); auto in=idle(); in[0].lockToggle=true; a.step(in);
  require(a.players[0].lockedOn,"L2 lock: R3 locks");
  auto hold=idle(); hold[0].aimHold=true; hold[0].aimX=-1;
  for(int t=0;t<60;t++) a.step(hold);
  require(a.players[0].lockedOn,"L2 lock: 60 ticks of L2 manual aim keep the lock");
  require(a.players[0].lockOverrideTicks==0,"L2 lock: manual aim under L2 never counts toward the override");
  auto deflect=idle(); deflect[0].aimX=-1;
  for(int t=0;t<29;t++) a.step(deflect);
  require(a.players[0].lockedOn,"L2 lock: 29 ticks of bare manual aim keep the lock");
  a.step(deflect);
  require(!a.players[0].lockedOn,"L2 lock: the 30th bare manual-aim tick breaks the lock");
 }
 // Charge release inside the throw cooldown is still lost (recorded
 // for Boss ack: deferring it moved the checksum, see header). Pin
 // the current behaviour so the decision is deliberate, not drift.
 {
  Arena a=regional(); auto fire=idle(); fire[0].fire=true; a.step(fire);
  auto charge=idle(); charge[0].charge=true; a.step(charge); a.step(charge);
  a.step(idle()); // release while throwCooldown still runs
  for(int t=0;t<20;t++) a.step(idle());
  require(eggsActive(a)==1 && !a.players[0].charging,"cooldown release: current behaviour pinned, charge lost in the throw gap (Boss ack owed)");
 }
 // Charge release with a full egg array is deferred, not lost.
 {
  Arena a=regional(); auto charge=idle(); charge[0].charge=true;
  for(int t=0;t<60;t++) a.step(charge);
  for(auto& e:a.eggs) { e.active=true; e.age=0; e.x=0; e.z=0; e.vx=0; e.vz=0; }
  const int invBefore=a.players[0].inventory;
  a.step(idle()); // release into a full array
  require(a.players[0].charging && a.players[0].chargeTicks==60,"full array: the full charge is kept when no egg slot is free");
  require(a.players[0].inventory==invBefore,"full array: no egg is spent on a throw that never left");
  a.eggs[0].active=false;
  a.step(idle());
  require(!a.players[0].charging && a.players[0].inventory==invBefore-1,"full array: the deferred egg leaves when a slot frees");
 }
 // Charge release with empty hands is deferred until an egg is held.
 {
  Arena a(true); a.setPresence(1u); // combat arena: no auto-refill without Collect
  a.players[0].inventory=1;
  auto charge=idle(); charge[0].charge=true;
  for(int t=0;t<30;t++) a.step(charge);
  a.players[0].inventory=0; // spent elsewhere mid-charge
  a.step(idle()); // release with empty hands
  require(a.players[0].charging,"empty hands: the charge is kept when there is no egg to throw");
  a.players[0].inventory=1;
  a.step(idle());
  require(!a.players[0].charging && eggsActive(a)==1,"empty hands: the deferred egg leaves once an egg is held");
 }
 // Guarded release still defers (existing contract, kept).
 {
  Arena a=regional(); auto charge=idle(); charge[0].charge=true;
  for(int t=0;t<30;t++) a.step(charge);
  auto guard=idle(); guard[0].guard=true; a.step(guard);
  require(a.players[0].charging,"guard release: the charge is kept while guarding");
  a.step(idle());
  require(eggsActive(a)==1,"guard release: the egg leaves when Guard lifts");
 }
 // Lock-on respects stun and cancel like every other combat action.
 {
  Arena a=regional(); a.players[0].stunTicks=30;
  auto in=idle(); in[0].lockToggle=true; in[0].aimHold=true; a.step(in);
  require(!a.players[0].lockedOn,"stun lock: R3 does nothing while stunned");
  require(!a.players[0].aiming,"stun lock: L2 aim does not engage while stunned");
  for(int t=0;t<40;t++) a.step(idle());
  auto again=idle(); again[0].lockToggle=true; a.step(again);
  require(a.players[0].lockedOn,"stun lock: R3 works again after the stun");
 }
 {
  Arena a=regional(); auto in=idle(); in[0].lockToggle=true; in[0].cancel=true; a.step(in);
  require(!a.players[0].lockedOn,"cancel lock: a cancelled press never toggles the lock");
 }
 // Party sizes 1/4/12: simultaneous charge releases all leave; a full
 // party holding L2 manual aim keeps every lock (no soft-lock, no drop).
 for(unsigned mask : {1u,15u,4095u}) {
  Arena a=regional(mask); auto charge=idle(); for(auto& i:charge) i.charge=true;
  for(int t=0;t<60;t++) a.step(charge);
  a.step(idle());
  int party=0; for(unsigned i=0;i<12;i++) if(mask&(1u<<i)) ++party;
  require(eggsActive(a)==party,"party release: every simultaneous charged egg leaves");
 }
 {
  Arena a=regional(4095u); auto in=idle(); for(auto& i:in) i.lockToggle=true; a.step(in);
  auto hold=idle(); for(auto& i:hold) { i.aimHold=true; i.aimX=-1; }
  for(int t=0;t<60;t++) a.step(hold);
  bool allLocked=true; for(int i=0;i<12;i++) allLocked=allLocked&&a.players[i].lockedOn;
  require(allLocked,"party lock: 12 players aiming by hand under L2 keep their locks");
 }
 // Field Manual honesty: the Charge lesson names the drop latch and
 // the deferred release; the Lock-on lesson claim is the one above.
 {
  MovesTutorial t; t.lesson=TutorialLesson::Charge;
  const std::string text=tutorialText(t,1u,false);
  require(text.find("release")!=std::string::npos && text.find("drops")!=std::string::npos,
          "manual: the Charge lesson names the dropped-charge recovery");
  require(text.find("kept")!=std::string::npos,
          "manual: the Charge lesson names the deferred release");
  MovesTutorial l; l.lesson=TutorialLesson::LockOn;
  require(tutorialText(l,1u,false).find("without breaking the lock")!=std::string::npos,
          "manual: the Lock-on lesson still promises L2 aim without breaking the lock");
 }
 std::cout<<"fight_feel2 checks="<<checks<<" PASS\n";
 return 0;
}
