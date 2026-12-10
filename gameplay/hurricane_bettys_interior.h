// HURRICANE BETTY'S INTERIOR (Historical Worcester M5). The inside of
// the storefront at 350 Southbridge Street, in-game as Hurricane Betty's:
// the sole commercial establishment in Ramen Time that does not sell
// ramen. An environmental interaction, not an enemy, not a boss, not
// required for the campaign: Square near the storefront, once the
// exterior sequence is complete (the door stands open), steps inside for
// one interior beat per press during a visit. No reward, no achievement,
// no quest. The interior is GAME FICTION: the room, the counter, the
// stools, the chalkboard, the cook, and the one house bowl are invented
// for the game; only the address and the slogan are verified facts, and
// the registry (gameplay/historical_landmarks.h) lists the interior
// among the fictional changes. The house bowl is deliberately not ramen:
// Betty's is the one place in Worcester where a bowl is something else.
// Nothing here asserts a current operating status, and nothing here
// references any real recent events. Entry is gated on the exterior
// sequence (M5 exterior): the door opens only after the outside has told
// everything it can. The gate lives in Session, not here; this module is
// the interior state machine.
#pragma once
#include "world.h"
namespace ramen {
struct HurricaneBettysInterior {
 // The storefront stands on the east side of Southbridge Street.
 float x{kHurricaneBettysX},z{kHurricaneBettysZ};
 int interactionsThisVisit{};
 int totalInteractions{};
 bool sequenceComplete{};
 int lastVisit{-1};
 // Transient interaction state (not persisted; a save mid-interaction
 // cancels it cleanly on load).
 bool active{};
 int activePlayer{-1};
 int step{};
 int dialogueTicks{};
 // The interior sequence, one beat per press during a visit.
 static int stepCount() { return 5; }
 static const char* interiorBeat(int step) {
  switch(step) {
   case 0: return "step inside, counter and chalkboard";
   case 1: return "the menu board, one bowl";
   case 2: return "take a stool at the counter";
   case 3: return "order the one bowl";
   default: return "finish the bowl, step back outside";
  }
 }
 bool nearBettys(const std::array<WorldWalker,12>& walkers,unsigned player) const {
  if(player>=12) return false;
  const float dx=walkers[player].x-x,dz=walkers[player].z-z;
  return dx*dx+dz*dz<=4.f;
 }
 // Begin an interior beat. The step is the interaction count this visit,
 // capped at the final step. A press during an active beat advances to
 // the next beat immediately, exactly like Miss Ramen's interior (the
 // old refusal silently refreshed the same beat for another 240
 // ticks). Returns false only for an invalid player slot.
 bool interact(int player,int visit,unsigned presence) {
  // Interiors depth 6: the beat belongs to a present player; an
  // absent slot or empty party starts nothing and mutates nothing.
  // Corrupt counts repair/saturate into the valid range instead of
  // rendering the final beat or overflowing.
  if(player<0 || player>=12 || (presence&(1u<<static_cast<unsigned>(player)))==0) return false;
  if(visit<0 || visit>100000) return false;
  if(visit!=lastVisit) { lastVisit=visit; interactionsThisVisit=0; }
  interactionsThisVisit=std::clamp(interactionsThisVisit,0,100000);
  totalInteractions=std::clamp(totalInteractions,0,100000);
  active=true; activePlayer=player;
  step=std::min(interactionsThisVisit,stepCount()-1);
  interactionsThisVisit=std::min(100000,interactionsThisVisit+1);
  totalInteractions=std::min(100000,totalInteractions+1);
  if(step==stepCount()-1) sequenceComplete=true;
  dialogueTicks=240;
  return true;
 }
 void stepInteraction() {
  if(!active) return;
  dialogueTicks=std::clamp(dialogueTicks,0,100000);
  if(--dialogueTicks<=0) { active=false; activePlayer=-1; }
 }
 // The current dialogue text. The initiating player is PLAYER N; a second
 // present player supplies the companion line at step 2.
 std::string text(unsigned presence) const {
  // Interiors depth 5: no active player, no beat; the shift below
  // must never see a negative or oversize slot.
  if(!active || activePlayer<0 || activePlayer>=12) return "";
  if(step<0 || step>=stepCount()) return ""; // depth 6: corrupt step is no beat, not the finale
  const std::string p="PLAYER "+std::to_string(activePlayer+1);
  const bool multiplayer=(presence&~ (1u<<static_cast<unsigned>(activePlayer)))!=0;
  const std::string second=companionLabel(presence,activePlayer);
  switch(step) {
   case 0: return p+": \"Warm in here. Low room, one counter, one chalkboard.\"\nThe door closes behind you. The chalkboard over the counter reads ONE BOWL, in the same hand as the sign outside. No noodles anywhere. Not one.";
   case 1: return p+": \"The board lists one bowl. Just one. And it is not ramen.\"\nThe house bowl: broth, barley, and whatever the garden gave up this morning. The board does not explain it. It does not have to.";
   case 2:
    if(multiplayer) return p+": \"Stool's mine. Counter seat, best view of the kitchen.\"\n"+second+": \"Take the next one. The cook watches everybody from here.\"";
    return p+": \"Stool's mine. Counter seat, best view of the kitchen.\"\n(You take the middle stool. The cook nods like you have been coming here for years.)";
   case 3: return p+": \"One bowl, please. The one that isn't ramen.\"\nThe cook slides the bowl across the counter without a word. Steam fogs the window. The first spoonful tastes like a bowl that never heard of noodles, and never missed them.";
   default: {
    const std::string base=p+": \"Empty bowl. Clean spoon. That is the whole review.\"\nThe bowl is empty. The counter waits for the next visit.";
    return multiplayer?base+"\n"+second+": \"Same stool next time. One bowl, no noodles, no argument.\"":base+"\n(Same stool next time. One bowl, no noodles, no argument.)";
   }
  }
 }
};
inline bool validHurricaneBettysInterior(const HurricaneBettysInterior& m) {
 if(!std::isfinite(m.x) || !std::isfinite(m.z) || std::abs(m.x)>7.f || std::abs(m.z)>9.28f) return false;
 if(m.interactionsThisVisit<0 || m.interactionsThisVisit>100000 || m.totalInteractions<0 || m.totalInteractions>100000) return false;
 if(m.lastVisit<-1 || m.lastVisit>100000) return false;
 if(m.activePlayer<-1 || m.activePlayer>11) return false;
 if(m.step<0 || m.step>=HurricaneBettysInterior::stepCount() || m.dialogueTicks<0) return false;
 return true;
}
inline std::string saveHurricaneBettysInterior(const HurricaneBettysInterior& m) {
 const auto payload=std::to_string(m.x)+" "+std::to_string(m.z)+" "+std::to_string(m.interactionsThisVisit)+" "+std::to_string(m.totalInteractions)+" "+std::to_string(m.sequenceComplete?1:0)+" "+std::to_string(m.lastVisit);
 return "RTBETTIN 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadHurricaneBettysInterior(const std::string& text,HurricaneBettysInterior& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTBETTIN" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 HurricaneBettysInterior m; int seq{-1};
 if(!(s>>m.x>>m.z>>m.interactionsThisVisit>>m.totalInteractions>>seq>>m.lastVisit)) return false;
 if(seq<0 || seq>1) return false;
 m.sequenceComplete=seq==1;
 s>>std::ws; if(!s.eof() || !validHurricaneBettysInterior(m)) return false;
 destination=m; return true;
}
} // namespace ramen
