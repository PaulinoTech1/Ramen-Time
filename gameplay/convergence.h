// RAMEN CONVERGENCE (Susano M10). One of two Domain unlock call sites
// in the game (the other is the domain show on the first opening
// victory; unlock-once across both, Boss 2026-11-16 R2). Once all
// fourteen seals are collected and the final Golden Chicken is beaten,
// the party can begin the Convergence at the convergence circle on
// Worcester Common: seven bowls, two seals each, one Square press per
// bowl. The seventh bowl calls unlockDomain and wakes Limitless
// Ajitama, unless the Domain is already awake (then the ritual still
// completes, granting nothing). The ritual is a campaign milestone,
// not a per-visit examine: steps persist in RTCONVERGE 1, so walking
// away mid-ritual keeps the gathered seals and the next press resumes
// where the party left off. No combat, no RNG, no quest, no seal step
// unlocks the Domain; this is the gate, and the narrative validation
// suite still asserts no ordinary quest unlocks it.
// The eleven registry-only regional chickens (Rail Conductor onward)
// are not yet playable fights; the Convergence is reachable in play
// once their milestones land, and host-tested now by constructing the
// completed campaign state, the same way M9's rematch gate is tested.
#pragma once
#include <cmath>
#include "boss_progress.h"
#include "campaign.h"
#include "players.h"
namespace ramen {
struct Convergence {
 // The convergence circle: east side of Worcester Common, north of the
 // glass garden, clear of the Turtle Boy statue at the center (0,0) and
 // of the east gate (6.5,0).
 float x{kConvergenceX},z{kConvergenceZ};
 int stepsDone{}; // bowls completed, 0..7; the seventh completes the ritual
 bool complete{}; // the Domain was unlocked here
 // Transient interaction state (not persisted; a save mid-beat cancels
 // it cleanly on load, the completed bowls stay done).
 bool active{};
 int activePlayer{-1};
 int step{};
 int dialogueTicks{};
 // Seven bowls, two seals each, in registry order.
 static int stepCount() { return 7; }
 // True when the next interaction is the seventh bowl: the Domain
 // unlock, the one irreversible step of the ritual. Phase F host
 // authority gates only this step; bowls 1-6 stay a shared ritual.
 bool nextUnlocks() const { return !complete && stepsDone==stepCount()-1; }
 static const char* beatText(int step) {
  switch(step) {
   case 0: return "Seven bowls for seven hills. The first bowl: The Kettle Warden's Pressure Seal and The Census Hen's Ledger Seal -- steam and count, fire and paper. Two seals rest in the bowl.";
   case 1: return "The second bowl: Glassbeak's Prism Seal and The Rail Conductor's Transit Seal -- light bent through the Common, trains kept on time. Four seals rest now.";
   case 2: return "The third bowl: The Brine Matriarch's Brine Seal and The Chalk Comb's Axiom Seal -- lake water and a proved theorem. Six seals rest now.";
   case 3: return "The fourth bowl: The Lattice Bantam's Lattice Seal and The Blizzard Broody's Winter Seal -- a machine shop that holds, a snowfield that lets go. Eight seals rest now.";
   case 4: return "The fifth bowl: The Orchard Hen's Harvest Seal and The Chimney Rooster's Soot Seal -- Green Hill apples and Vernon Hill smoke. Ten seals rest now.";
   case 5: return "The sixth bowl: The Bellringer's Resonance Seal and The Archivist Chick's Archive Seal -- a tower that still rings, a library that still remembers. Twelve seals rest now.";
   case 6: return "The seventh bowl: The Broth Broker's Broker Seal and The Lantern Fowl's Lantern Seal. Fourteen seals, one bowl, one city. LIMITLESS AJITAMA -- the Domain is awake. Eggs without limit, once a day.";
   default: return ""; // corrupt step never claims the Domain awake
  }
 }
 // Phase E3 physical ritual: the disc carries seven visible bowl
 // seats (material_kit buildConvergenceDisc, same angle/radius;
 // drift-pinned by living_worcester_phase_e3). Each bowl is offered
 // standing at its own seat, so the ritual is a walk around the
 // disc, not seven presses at one spot. Steps/save/XP unchanged.
 static void seatOffset(int step,float& dx,float& dz) {
  const float a=static_cast<float>(step)*0.8976f;
  dx=std::cos(a)*1.0f; dz=std::sin(a)*1.0f;
 }
 static const char* seatName(int step) {
  switch(step) {
   case 0: return "east";
   case 1: return "southeast";
   case 2: return "south";
   case 3: return "southwest";
   case 4: return "west";
   case 5: return "northwest";
   default: return "north";
  }
 }
 bool nearNextSeat(const std::array<WorldWalker,12>& walkers,unsigned player) const {
  if(player>=12 || stepsDone<0 || stepsDone>=stepCount()) return false;
  float dx=0,dz=0; seatOffset(stepsDone,dx,dz);
  const float px=walkers[player].x-(x+dx),pz=walkers[player].z-(z+dz);
  return px*px+pz*pz<=0.55f*0.55f;
 }
 bool nearCircle(const std::array<WorldWalker,12>& walkers,unsigned player) const {
  if(player>=12) return false;
  const float dx=walkers[player].x-x,dz=walkers[player].z-z;
  return dx*dx+dz*dz<=4.f;
 }
 // Offer the next bowl. Returns false when an interaction is already
 // active, the player is invalid, the ritual is complete, or the
 // campaign has not earned the Convergence yet. The seventh bowl is
 // the unlock: it calls unlockDomain when the Domain is still locked
 // and only completes when the unlock succeeds; when the Domain is
 // already awake (the domain show granted it first) the seventh bowl
 // completes the ritual without granting, so no double grant and no
 // second charge can ever land.
 bool interact(int player,unsigned presence,BossProgress& p,DomainState& d) {
  if(active || player<0 || player>=12) return false;
  // Endgame depth 5: the ritual needs its player present (presence-0
  // seventh bowl unlocked the Domain for an empty party), and a
  // corrupt step count refuses instead of wedging the ritual in an
  // invalid incomplete state. Refusal mutates nothing.
  if((presence&(1u<<static_cast<unsigned>(player)))==0u) return false;
  if(stepsDone<0 || stepsDone>=stepCount()) return false;
  if(complete || !convergenceEarned(p)) return false;
  active=true; activePlayer=player;
  step=stepsDone;
  dialogueTicks=240;
  if(step==stepCount()-1) {
   if(!d.domainUnlocked && !unlockDomain(d)) { active=false; activePlayer=-1; return false; }
   complete=true;
  }
  stepsDone=std::min(stepCount(),stepsDone+1);
  return true;
 }
 void stepInteraction() {
  if(!active) return;
  dialogueTicks=std::clamp(dialogueTicks,0,100000); // soak depth 4: corrupt ticks cannot pin the dialogue
  if(dialogueTicks<=1) { dialogueTicks=0; active=false; activePlayer=-1; return; }
  --dialogueTicks;
 }
 // The current dialogue text. The initiating player is PLAYER N; a
 // second present player supplies the companion line at the fourth bowl.
 std::string text(unsigned presence) const {
  if(!active || activePlayer<0 || activePlayer>=12) return "";
  const std::string p="PLAYER "+std::to_string(activePlayer+1);
  const bool multiplayer=(presence&~(1u<<static_cast<unsigned>(activePlayer)))!=0;
  const std::string second=companionLabel(presence,activePlayer);
  if(step==3 && multiplayer) return p+": \""+beatText(step)+"\"\n"+second+": \"Halfway. The bowls are getting heavier.\"";
  return p+": \""+beatText(step)+"\"";
 }
};
inline bool validConvergence(const Convergence& c) {
 if(!std::isfinite(c.x) || !std::isfinite(c.z) || std::abs(c.x)>7.f || std::abs(c.z)>9.28f) return false;
 if(c.stepsDone<0 || c.stepsDone>Convergence::stepCount()) return false;
 if(c.complete && c.stepsDone!=Convergence::stepCount()) return false;
 if(!c.complete && c.stepsDone>=Convergence::stepCount()) return false;
 if(c.activePlayer<-1 || c.activePlayer>11) return false;
 if(c.active && c.activePlayer<0) return false; // an active beat always has its player
 if(c.step<0 || c.step>=Convergence::stepCount() || c.dialogueTicks<0) return false;
 return true;
}
inline std::string saveConvergence(const Convergence& c) {
 const auto payload=std::to_string(c.x)+" "+std::to_string(c.z)+" "+std::to_string(c.stepsDone)+" "+std::to_string(c.complete?1:0);
 return "RTCONVERGE 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadConvergence(const std::string& text,Convergence& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTCONVERGE" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 Convergence c; int done{-1};
 if(!(s>>c.x>>c.z>>c.stepsDone>>done)) return false;
 if(done<0 || done>1) return false;
 c.complete=done==1;
 s>>std::ws; if(!s.eof() || !validConvergence(c)) return false;
 if(saveConvergence(c)!=text) return false; // canonicality, like RTCLOCK
 destination=c; return true;
}
} // namespace ramen
