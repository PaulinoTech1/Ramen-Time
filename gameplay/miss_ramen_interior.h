// MISS RAMEN INTERIOR (Historical Worcester M4). The inside of the 1948
// Worcester Lunch Car Company diner #812 at 302 Southbridge Street, in-game
// as Miss Ramen. An environmental interaction, not an enemy, not a boss, not
// required for the campaign: Square near the diner, once the exterior
// sequence is complete (the door stands open), steps inside for one
// interior beat per press during a visit. No reward, no achievement, no
// quest. The interior is GAME FICTION: the counter, the stools, the menu
// board, the cook, and the house bowls are invented for the game; only the
// car itself (1948, Lunch Car #812, showroom diner, National Register
// 2003) is a verified fact, and it is recorded as such in the historical
// registry (gameplay/historical_landmarks.h), which lists the interior
// among the fictional changes. Nothing here asserts a current operating
// status. Entry is gated on the exterior sequence (M3): the door opens
// only after the outside has told everything it can. The gate lives in
// Session, not here; this module is the interior state machine.
#pragma once
#include "world.h"
namespace ramen {
struct MissRamenInterior {
 // The diner stands on the west side of Southbridge Street.
 float x{kMissRamenX},z{kMissRamenZ};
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
   case 0: return "step inside, counter and stools";
   case 1: return "the menu board";
   case 2: return "take a stool at the counter";
   case 3: return "order the house bowl";
   default: return "finish the bowl, step back outside";
  }
 }
 bool nearDiner(const std::array<WorldWalker,4>& walkers,unsigned player) const {
  if(player>=4) return false;
  const float dx=walkers[player].x-x,dz=walkers[player].z-z;
  return dx*dx+dz*dz<=4.f;
 }
 // Begin an interior beat. The step is the interaction count this visit,
 // capped at the final step. Returns false if an interaction is already
 // active.
 bool interact(int player,int visit,unsigned presence) {
  if(active || player<0 || player>=4) return false;
  if(visit!=lastVisit) { lastVisit=visit; interactionsThisVisit=0; }
  active=true; activePlayer=player;
  step=std::min(interactionsThisVisit,stepCount()-1);
  interactionsThisVisit=std::min(100000,interactionsThisVisit+1);
  totalInteractions=std::min(100000,totalInteractions+1);
  if(step==stepCount()-1) sequenceComplete=true;
  dialogueTicks=240;
  (void)presence;
  return true;
 }
 void stepInteraction() {
  if(!active) return;
  if(--dialogueTicks<=0) { active=false; activePlayer=-1; }
 }
 // The current dialogue text. The initiating player is PLAYER N; a second
 // present player supplies the companion line at step 2.
 std::string text(unsigned presence) const {
  if(!active) return "";
  const std::string p="PLAYER "+std::to_string(activePlayer+1);
  const bool multiplayer=(presence&~ (1u<<static_cast<unsigned>(activePlayer)))!=0;
  switch(step) {
   case 0: return p+": \"Smells like broth in here. And old wood.\"\nThe door closes behind you. The counter runs the length of the car, stools in a row, every one of them worn smooth where a thousand elbows rested.";
   case 1: return p+": \"The board lists three bowls. The #812, the Showroom Special, the Blue Pillar.\"\nThe menu board hangs over the counter, chalked in the cook's hand. The #812 is the house shoyu, named for the number on the car.";
   case 2:
    if(multiplayer) return p+": \"Stool's mine. Counter seat, best view of the grill.\"\nPLAYER 2: \"Take the next one. The cook watches everybody from here.\"";
    return p+": \"Stool's mine. Counter seat, best view of the grill.\"\n(You take the middle stool. The cook nods like you have been coming here for years.)";
   case 3: return p+": \"One #812, please.\"\nThe cook slides the bowl across the counter without a word. Steam fogs the window. The first spoonful tastes like the car has been serving it for decades.";
   default: return p+": \"Empty bowl. Clean spoon. That is the whole review.\"\nThe bowl is empty. The counter waits for the next visit.\nCOMPANION: \"Same stool next time. It is ours now.\"";
  }
 }
};
inline bool validMissRamenInterior(const MissRamenInterior& m) {
 if(!std::isfinite(m.x) || !std::isfinite(m.z) || std::abs(m.x)>7.f || std::abs(m.z)>3.8f) return false;
 if(m.interactionsThisVisit<0 || m.interactionsThisVisit>100000 || m.totalInteractions<0 || m.totalInteractions>100000) return false;
 if(m.lastVisit<-1 || m.lastVisit>100000) return false;
 if(m.activePlayer<-1 || m.activePlayer>3) return false;
 if(m.step<0 || m.step>=MissRamenInterior::stepCount() || m.dialogueTicks<0) return false;
 return true;
}
inline std::string saveMissRamenInterior(const MissRamenInterior& m) {
 const auto payload=std::to_string(m.x)+" "+std::to_string(m.z)+" "+std::to_string(m.interactionsThisVisit)+" "+std::to_string(m.totalInteractions)+" "+std::to_string(m.sequenceComplete?1:0)+" "+std::to_string(m.lastVisit);
 return "RTMISSIN 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadMissRamenInterior(const std::string& text,MissRamenInterior& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTMISSIN" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 MissRamenInterior m; int seq{-1};
 if(!(s>>m.x>>m.z>>m.interactionsThisVisit>>m.totalInteractions>>seq>>m.lastVisit)) return false;
 if(seq<0 || seq>1) return false;
 m.sequenceComplete=seq==1;
 s>>std::ws; if(!s.eof() || !validMissRamenInterior(m)) return false;
 destination=m; return true;
}
} // namespace ramen
