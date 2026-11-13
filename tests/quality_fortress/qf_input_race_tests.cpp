// Quality Fortress vertical slice, TEST 2: controller + pause race.
// DRAFT (staged outside the repo while the hourly run owns the tree).
// Native-level invariants behind the Java pause contract (GameActivity.togglePause
// calls cancelControls, which clears held charge and sends cancel; onPause and
// focus loss do the same; while paused the GLSurfaceView stops stepping the
// simulation, so no tick runs with a half-released charge):
//   - a held charge builds (charging, chargeTicks > 0)
//   - a cancel edge clears the charge and spawns NO egg
//   - a disconnect clears the charge and spawns NO egg
//   - a plain release (charge false, no cancel) spawns exactly one egg (control)
//   - the pause sequence (charge, cancel edge, resume with charge false) spawns NO egg
// Without the cancel edge, a charge released during a paused gap fires on the first
// resumed tick; that is why cancelControls exists, and the test pins it.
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
static Arena chargedArena() {
  Arena a(true); a.setPresence(1); a.players[0].inventory=3;
  auto in=idle(); in[0].charge=true;
  for(int t=0;t<10;t++) a.step(in);
  return a;
}
int main() {
  { // Charge builds.
    Arena a=chargedArena();
    require(a.players[0].charging && a.players[0].chargeTicks>0,
      "holding charge for 10 ticks builds a charge");
    require(activeEggs(a)==0,"no egg spawns while the charge is held");
  }
  { // Cancel edge clears the charge with no egg.
    Arena a=chargedArena();
    auto in=idle(); in[0].cancel=true;
    a.step(in);
    require(!a.players[0].charging && a.players[0].chargeTicks==0,
      "cancel clears a held charge");
    require(activeEggs(a)==0,"cancel spawns no egg");
    // Resume after the cancel: still no egg, no stuck charge.
    a.step(idle());
    require(!a.players[0].charging && activeEggs(a)==0,
      "no egg and no stuck charge on the tick after a cancel");
  }
  { // Disconnect clears the charge with no egg.
    Arena a=chargedArena();
    auto in=idle(); in[0].connected=false;
    a.step(in);
    require(!a.players[0].charging && a.players[0].chargeTicks==0,
      "disconnect clears a held charge");
    require(activeEggs(a)==0,"disconnect spawns no egg");
  }
  { // Control: a plain release spawns exactly one egg.
    Arena a=chargedArena();
    a.step(idle()); // charge false, no cancel: release branch
    require(activeEggs(a)==1,"releasing a charge spawns exactly one egg");
    require(!a.players[0].charging,"the charge is spent after release");
  }
  { // Pause sequence: charge, cancel edge (what togglePause sends), resume.
    Arena a=chargedArena();
    auto in=idle(); in[0].cancel=true; a.step(in); // pause edge
    // The paused gap: no ticks step while charge is false.
    // Resume with charge released and no cancel held.
    a.step(idle());
    require(!a.players[0].charging && activeEggs(a)==0,
      "pause (cancel edge) then resume spawns no egg");
  }
  { // The hazard the cancel edge exists for: without it, a charge released
    // during a paused gap fires on the first resumed tick.
    Arena a=chargedArena();
    a.step(idle()); // no cancel: release fires
    require(activeEggs(a)==1,
      "without a cancel edge, a charge released across a gap fires on resume (documents why cancelControls matters)");
  }
  { // Input isolation spot check: player 1 charging does not charge player 0.
    Arena a(true); a.setPresence(3);
    a.players[0].inventory=3; a.players[1].inventory=3;
    auto in=idle(); in[1].charge=true;
    for(int t=0;t<10;t++) a.step(in);
    require(a.players[1].charging && !a.players[0].charging,
      "player 1 charging never charges player 0");
  }
  if(failures==0) std::cout<<"qf_input_race checks="<<checks<<" PASS\n";
  else std::cout<<"qf_input_race checks="<<checks<<" FAILED: "<<failures<<" failures\n";
  return failures==0?0:1;
}
