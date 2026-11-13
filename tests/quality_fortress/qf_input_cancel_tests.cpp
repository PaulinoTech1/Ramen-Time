// Quality Fortress Phase 2: input cancellation, Guard cross-product.
// The directive's PRESS CHARGE -> PAUSE -> RELEASE -> RESUME sequence is
// already behaviorally covered by qf_input_race (cancel edge, disconnect,
// plain release, pause sequence, and the hazard the cancel edge exists
// for). This suite covers what qf_input_race does not: the Guard (D6)
// interaction with charge and cancel.
//   - Guard + charge builds; a guarded release is deferred, never lost
//   - lifting Guard after a deferred release fires exactly one egg
//   - cancel while guarding + charging clears both and spawns no egg
//   - pause (cancel edge) with Guard held, then resume, spawns no egg
//   - a revive interrupted by cancel restarts from zero (focus-loss analog:
//     cancelActions is the same path focus loss and pause take)
#include <iostream>
#include "gameplay/arena.h"
using namespace ramen;
using Inputs=std::array<Input,12>;
static int failures=0;
static int checks=0;
static void require(bool ok,const std::string& msg) {
  ++checks;
  if(!ok) { ++failures; std::cout<<"FAIL: "<<msg<<"\n"; }
  else std::cout<<"PASS: "<<msg<<"\n";
}
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static int activeEggs(const Arena& a) {
  int n=0; for(const auto& e:a.eggs) if(e.active) ++n; return n;
}
static Arena guardedCharge() {
  Arena a(true); a.setPresence(1); a.players[0].inventory=3;
  auto in=idle(); in[0].charge=true; in[0].guard=true;
  for(int t=0;t<10;t++) a.step(in);
  return a;
}
int main() {
  { // Guard + charge builds, no egg while held.
    Arena a=guardedCharge();
    require(a.players[0].charging && a.players[0].chargeTicks>0,
      "holding charge + Guard builds a charge");
    require(a.players[0].guarding,"the player is guarding while Guard is held");
    require(activeEggs(a)==0,"no egg spawns while charge + Guard are held");
  }
  { // A guarded release is deferred: the charge is kept, not lost.
    Arena a=guardedCharge();
    auto in=idle(); in[0].guard=true; // charge released, Guard still held
    a.step(in);
    require(a.players[0].charging && a.players[0].chargeTicks>0,
      "releasing charge while guarding keeps the charge");
    require(activeEggs(a)==0,"a guarded release spawns no egg");
  }
  { // Lifting Guard after a deferred release fires exactly one egg.
    Arena a=guardedCharge();
    auto in=idle(); in[0].guard=true; a.step(in); // deferred release
    a.step(idle()); // Guard lifts, charge already released: the egg fires
    require(activeEggs(a)==1,"lifting Guard after a deferred release fires one egg");
    require(!a.players[0].charging,"the charge is spent after the deferred release fires");
  }
  { // Cancel while guarding + charging clears both, spawns no egg.
    Arena a=guardedCharge();
    auto in=idle(); in[0].cancel=true;
    a.step(in);
    require(!a.players[0].charging && a.players[0].chargeTicks==0,
      "cancel clears a held charge even while guarding");
    require(!a.players[0].guarding,"cancel clears the guard");
    require(activeEggs(a)==0,"cancel while guarding + charging spawns no egg");
    a.step(idle());
    require(!a.players[0].charging && activeEggs(a)==0,
      "no egg and no stuck charge on the tick after a guard cancel");
  }
  { // Pause (cancel edge) with Guard held, then resume: no egg, no stuck state.
    Arena a=guardedCharge();
    auto in=idle(); in[0].cancel=true; a.step(in); // pause edge
    a.step(idle()); // resume with everything released
    require(!a.players[0].charging && !a.players[0].guarding && activeEggs(a)==0,
      "pause with Guard held then resume leaves no egg, charge, or guard");
  }
  { // Revive interrupted by cancel restarts from zero (focus-loss analog).
    Arena a(false); a.allowRevive=true; a.setPresence(3);
    a.players[0].x=0; a.players[0].z=0; a.players[0].health=100;
    a.players[1].x=1; a.players[1].z=0; a.players[1].health=0;
    auto hold=idle(); hold[0].interact=true;
    for(int i=0;i<45;i++) a.step(hold);
    require(a.players[0].reviveTicks>0 && a.players[0].reviveTarget==1,
      "holding interact near a downed teammate builds the revive");
    auto cancel=idle(); cancel[0].cancel=true;
    a.step(cancel);
    require(a.players[0].reviveTicks==0 && a.players[0].reviveTarget==-1,
      "cancel clears the in-progress revive");
    require(a.players[1].health==0,"the teammate stays down after a cancelled revive");
    require(activeEggs(a)==0,"a cancelled revive spawns no egg");
    for(int i=0;i<90;i++) a.step(hold);
    require(a.players[1].health==50,"the revive completes to 50 HP after restarting");
    require(a.players[1].reviveProtectionTicks>0,
      "the revived teammate has protection ticks");
  }
  if(failures==0) std::cout<<"qf_input_cancel checks="<<checks<<" PASS\n";
  else std::cout<<"qf_input_cancel checks="<<checks<<" FAILED: "<<failures<<" failures\n";
  return failures==0?0:1;
}
