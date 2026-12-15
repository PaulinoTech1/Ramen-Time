// HURRICANE BETTY'S EXTERIOR (Historical Worcester M5). The storefront
// at 350 Southbridge Street, in-game as Hurricane Betty's: the sole
// commercial establishment in Ramen Time that does not sell ramen. An
// environmental interaction, not an enemy, not a boss, not required for
// the campaign: Square near the storefront examines the exterior, one
// beat per examine during a visit. No reward, no achievement, no quest.
// The interior is wired in M5 as well (gameplay/hurricane_bettys_interior.h):
// once this exterior sequence is complete the door stands open and the
// party can step inside. The examine never wires entry and never promises
// it; the final step notes the door stands open and stops there.
// Verified facts here: the address (350 Southbridge Street) and the sign
// slogan SAVING THE WORLD ONE BOWL AT A TIME (a fictional parody, not an
// authentic past advertisement; see gameplay/historical_landmarks.h).
// Every other exterior detail (the wide door, the chalkboard in the
// window, the one-bowl board) is GAME FICTION, invented for the game and
// listed as such in the registry. Nothing here asserts a current
// operating status, and nothing here references any real recent events.
#pragma once
#include "world.h"
namespace ramen {
struct HurricaneBettysExterior {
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
 // The examine sequence, one beat per step.
 static int stepCount() { return 5; }
 static const char* exteriorBeat(int step) {
  switch(step) {
   case 0: return "the sign, SAVING THE WORLD ONE BOWL AT A TIME";
   case 1: return "350 Southbridge Street";
   case 2: return "the wide door";
   case 3: return "the chalkboard in the window";
   default: return "the door stands open";
  }
 }
 bool nearBettys(const std::array<WorldWalker,12>& walkers,unsigned player) const {
  if(player>=12) return false;
  const float dx=walkers[player].x-x,dz=walkers[player].z-z;
  return dx*dx+dz*dz<=4.f;
 }
 // Living Worcester remaining-items: physical inspection. Each
 // exterior beat is inspected standing at its own visible feature
 // on the entrance frame (sign on the west post, address plaque
 // on the east post, the wide door, the chalkboard board east of
 // the frame, the open threshold), not by repeated Confirm at one
 // spot. Beat order, counts, completion, discovery, and the
 // RTBETTYS save record are unchanged: the same five presses, now
 // at five places. No reward or XP exists to preserve.
 static void featureSpot(int step,float& fx,float& fz) {
  switch(step) {
   case 0: fx=kHurricaneBettysX-0.7f; fz=kHurricaneBettysZ+0.4f; break; // sign, west post
   case 1: fx=kHurricaneBettysX+0.85f; fz=kHurricaneBettysZ+0.4f; break; // address plaque, east post
   case 2: fx=kHurricaneBettysX; fz=kHurricaneBettysZ+0.5f; break; // wide door, middle
   case 3: fx=kHurricaneBettysX-1.45f; fz=kHurricaneBettysZ+0.3f; break; // chalkboard board, west side (east would leave walk bounds)
   default: fx=kHurricaneBettysX; fz=kHurricaneBettysZ-0.45f; break; // open threshold (south of the centre collider push-out)
  }
 }
 static const char* featureWhere(int step) {
  switch(step) {
   case 0: return "the sign on the west post";
   case 1: return "the address plaque on the east post";
   case 2: return "the wide door in the middle";
   case 3: return "the chalkboard board on the west side";
   default: return "the open threshold in the middle";
  }
 }
 int nextStepForVisit(int visit) const {
  if(sequenceComplete) return stepCount();
  if(visit!=lastVisit) return 0;
  return std::min(interactionsThisVisit,stepCount()-1);
 }
 bool nearNextFeature(const std::array<WorldWalker,12>& walkers,unsigned player,int visit) const {
  if(player>=12 || sequenceComplete) return false;
  float fx=0.f,fz=0.f; featureSpot(nextStepForVisit(visit),fx,fz);
  const float dx=walkers[player].x-fx,dz=walkers[player].z-fz;
  return dx*dx+dz*dz<=0.30f; // about 0.55 units: at the feature, not merely in the disc
 }
 // Begin an examine. The step is the interaction count this visit, capped
 // at the final step. Returns false if an interaction is already active.
 bool interact(int player,int visit,unsigned presence) {
  if(active || player<0 || player>=12) return false;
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
   case 0: return p+": \"The sign reads SAVING THE WORLD ONE BOWL AT A TIME.\"\nThe only storefront on this street that does not sell ramen, and it says so in big letters. One bowl. That is the whole promise.";
   case 1: return p+": \"350 Southbridge Street. Same street as the diner, other end of the block.\"\nThe address is painted over the door, plain as a bus stop. This place does not hide where it is.";
   case 2:
    if(multiplayer) return p+": \"Wide door. Wider than the diner's, and it opens outward.\"\n"+second+": \"A door that opens outward is a door that expects a crowd.\"";
    return p+": \"Wide door. Wider than the diner's, and it opens outward.\"\n(A passerby holds it for a friend, like it is the most ordinary door on the street.)";
   case 3: return p+": \"The chalkboard in the window says ONE BOWL. Nothing else.\"\nOne bowl. No list, no prices, no pictures. Whatever the bowl is, the house is sure about it.";
   default: {
    const std::string base=p+": \"The door stands open. Inside, a counter and a chalkboard, and the smell of something that is not ramen.\"\nThe only non-ramen room in Worcester, and the door is open.";
    return multiplayer?base+"\n"+second+": \"One bowl. Let's see what a bowl is when it is not ramen.\"":base+"\n(One bowl waits inside, no noodles required.)";
   }
  }
 }
};
inline bool validHurricaneBettysExterior(const HurricaneBettysExterior& m) {
 if(!std::isfinite(m.x) || !std::isfinite(m.z) || std::abs(m.x)>7.f || std::abs(m.z)>9.28f) return false;
 if(m.interactionsThisVisit<0 || m.interactionsThisVisit>100000 || m.totalInteractions<0 || m.totalInteractions>100000) return false;
 if(m.lastVisit<-1 || m.lastVisit>100000) return false;
 if(m.activePlayer<-1 || m.activePlayer>11) return false;
 if(m.step<0 || m.step>=HurricaneBettysExterior::stepCount() || m.dialogueTicks<0) return false;
 return true;
}
inline std::string saveHurricaneBettysExterior(const HurricaneBettysExterior& m) {
 const auto payload=std::to_string(m.x)+" "+std::to_string(m.z)+" "+std::to_string(m.interactionsThisVisit)+" "+std::to_string(m.totalInteractions)+" "+std::to_string(m.sequenceComplete?1:0)+" "+std::to_string(m.lastVisit);
 return "RTBETTYS 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadHurricaneBettysExterior(const std::string& text,HurricaneBettysExterior& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTBETTYS" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 HurricaneBettysExterior m; int seq{-1};
 if(!(s>>m.x>>m.z>>m.interactionsThisVisit>>m.totalInteractions>>seq>>m.lastVisit)) return false;
 if(seq<0 || seq>1) return false;
 m.sequenceComplete=seq==1;
 s>>std::ws; if(!s.eof() || !validHurricaneBettysExterior(m)) return false;
 destination=m; return true;
}
} // namespace ramen
