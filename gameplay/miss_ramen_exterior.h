// MISS RAMEN EXTERIOR (Historical Worcester M3). The 1948 Worcester Lunch
// Car Company diner #812 at 302 Southbridge Street, in-game as Miss Ramen.
// An environmental interaction, not an enemy, not a boss, not required for
// the campaign: Square near the diner examines the exterior, one verified
// feature per examine during a visit. No reward, no achievement, no quest.
// The interior is NOT wired here; entering the diner arrives in M4. The
// examine never claims the door leads anywhere yet: the final step notes
// the door stands open and the counter waits inside, and stops there.
// Every feature below is a verified fact from the historical registry
// (gameplay/historical_landmarks.h): 1948, Lunch Car #812, cream body, blue
// pillar, striped blue-and-white awning, elevated Providence & Worcester
// Railroad tracks, showroom diner, National Register 2003. Nothing here
// asserts a current operating status.
#pragma once
#include "world.h"
namespace ramen {
struct MissRamenExterior {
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
 // The examine sequence, one verified exterior feature per step.
 static int stepCount() { return 5; }
 static const char* exteriorFeature(int step) {
  switch(step) {
   case 0: return "1948 Worcester Lunch Car Company diner #812, cream body";
   case 1: return "blue pillar";
   case 2: return "striped blue-and-white awning";
   case 3: return "elevated Providence & Worcester Railroad tracks behind the diner";
   default: return "showroom diner, National Register of Historic Places 2003";
  }
 }
 bool nearDiner(const std::array<WorldWalker,12>& walkers,unsigned player) const {
  if(player>=12) return false;
  const float dx=walkers[player].x-x,dz=walkers[player].z-z;
  return dx*dx+dz*dz<=4.f;
 }
 // Begin an examine. The step is the interaction count this visit, capped
 // at the final step. A press during an active beat advances to the next
 // beat immediately (no forced 4 s wait); the 240-tick timeout remains as
 // a fallback for a player who never presses. Returns false only for an
 // invalid player slot.
 bool interact(int player,int visit,unsigned presence) {
  if(player<0 || player>=12) return false;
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
  dialogueTicks=std::clamp(dialogueTicks,0,100000); // soak depth 4: corrupt ticks cannot overflow or pin the dialogue
  if(--dialogueTicks<=0) { active=false; activePlayer=-1; }
 }
 // The current dialogue text. The initiating player is PLAYER N; a second
 // present player supplies the companion line at step 2.
 std::string text(unsigned presence) const {
  if(!active) return "";
  const std::string p="PLAYER "+std::to_string(activePlayer+1);
  const bool multiplayer=(presence&~ (1u<<static_cast<unsigned>(activePlayer)))!=0;
  const std::string second=companionLabel(presence,activePlayer);
  switch(step) {
   case 0: return p+": \"A lunch car. A real one, from 1948.\"\nCream body, Worcester Lunch Car Company #812. The diner is older than every ramen shop on this street.";
   case 1: return p+": \"That blue pillar holds up the whole corner.\"\nOne blue pillar, still painted, still standing.";
   case 2:
    if(multiplayer) return p+": \"Striped awning, blue and white. It matches the pillar.\"\n"+second+": \"Somebody cared about this place.\"";
    return p+": \"Striped awning, blue and white. It matches the pillar.\"\n(A passerby nods at the awning like it is an old friend.)";
   case 3: return p+": \"The railroad runs right behind it, up on the embankment.\"\nElevated Providence & Worcester tracks. The lunch car watched the trains go by for decades.";
   default: {
    const std::string base=p+": \"Showroom diner, once. The company showed this car to buyers across the street from its factory. National Register, 2003.\"\nThe door stands open. Inside, the counter and the stools wait.";
    return multiplayer?base+"\n"+second+": \"Then let's eat. The outside has told us everything it can.\"":base+"\n(The outside has told you everything it can. Step inside for a bowl.)";
   }
  }
 }
};
inline bool validMissRamenExterior(const MissRamenExterior& m) {
 if(!std::isfinite(m.x) || !std::isfinite(m.z) || std::abs(m.x)>7.f || std::abs(m.z)>9.28f) return false;
 if(m.interactionsThisVisit<0 || m.interactionsThisVisit>100000 || m.totalInteractions<0 || m.totalInteractions>100000) return false;
 if(m.lastVisit<-1 || m.lastVisit>100000) return false;
 if(m.activePlayer<-1 || m.activePlayer>11) return false;
 if(m.step<0 || m.step>=MissRamenExterior::stepCount() || m.dialogueTicks<0) return false;
 return true;
}
inline std::string saveMissRamenExterior(const MissRamenExterior& m) {
 const auto payload=std::to_string(m.x)+" "+std::to_string(m.z)+" "+std::to_string(m.interactionsThisVisit)+" "+std::to_string(m.totalInteractions)+" "+std::to_string(m.sequenceComplete?1:0)+" "+std::to_string(m.lastVisit);
 return "RTMISSRAMEN 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadMissRamenExterior(const std::string& text,MissRamenExterior& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTMISSRAMEN" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 MissRamenExterior m; int seq{-1};
 if(!(s>>m.x>>m.z>>m.interactionsThisVisit>>m.totalInteractions>>seq>>m.lastVisit)) return false;
 if(seq<0 || seq>1) return false;
 m.sequenceComplete=seq==1;
 s>>std::ws; if(!s.eof() || !validMissRamenExterior(m)) return false;
 destination=m; return true;
}
} // namespace ramen
