// WORCESTER COMMON (Historical Worcester M9). The city's oldest public
// green, examined from the City Hall steps on the west side of the Common.
// An environmental interaction, not an enemy, not a boss, not required for
// the campaign: Square near the steps examines the Common, one verified
// fact per press during a visit. No reward, no achievement, no quest.
// Every fact below is verified in the historical fact registry
// (gameplay/historical_landmarks.h, entry "worcester_common"): established
// 1669, 20 acres then and 4.4 now; the July 14, 1776 reading of the
// Declaration of Independence by Isaiah Thomas, the first public reading
// in New England, marked by a brass star on the sidewalk in front of City
// Hall; City Hall's cornerstone laid in 1896 on the western end, on the
// site of the 1719 meeting house where the first town meeting was held in
// 1722; the reflecting pool removed and replaced by the Worcester Common
// Oval, 12,000 square feet of ice first skated November 30, 2012; three
// war memorials, the most per acre of any Worcester park. Nothing here
// asserts a current operating status, and nothing invents a quotation or
// a date. The examine text describes verified facts only.
#pragma once
#include "world.h"
namespace ramen {
struct WorcesterCommon {
 // The Common is examined from the City Hall steps, west side north of
 // the truffle house: clear of Turtle Boy at the center (0,0) and of the
 // Convergence circle east (5,-2). The Truffle Tyrant's truffle house
 // sits at (-5,2), four units south, so the two radius-2 triggers meet
 // at the (-5,0) midpoint; the boss trigger routes first in Session, so
 // a press at the midpoint challenges the Tyrant and the Common examine
 // only fires when the party is clearly at the steps. The west gate
 // (-6.5,0) is 2.5 away, inside the trigger's reach at the gate edge, so
 // Session guards this branch with the M2 gate rule (a player at a gate
 // travels) exactly as the Totality wall does.
 float x{kWorcesterCommonX},z{kWorcesterCommonZ};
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
 // The examine sequence, one verified Common fact per step.
 static int stepCount() { return 5; }
 static const char* commonBeat(int step) {
  switch(step) {
   case 0: return "established 1669, 20 acres then, 4.4 now";
   case 1: return "July 14, 1776, Isaiah Thomas, first public reading in New England";
   case 2: return "City Hall, cornerstone 1896, meeting house 1719";
   case 3: return "the Oval, 12,000 square feet of ice, first skated November 30, 2012";
   default: return "three war memorials, the most per acre of any Worcester park";
  }
 }
 bool nearCommon(const std::array<WorldWalker,12>& walkers,unsigned player) const {
  if(player>=12) return false;
  const float dx=walkers[player].x-x,dz=walkers[player].z-z;
  return dx*dx+dz*dz<=4.f;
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
   case 0: return p+": \"Older than the city around it. This green was set aside in 1669.\"\nThe Common was established in 1669 as a common open space. Twenty acres then; 4.4 acres remain today, the city's oldest publicly accessible green space.";
   case 1: return p+": \"A brass star in the sidewalk. July 14, 1776.\"\nOn July 14, 1776, Isaiah Thomas read the Declaration of Independence here, the first public reading in New England. The brass star fixed on the sidewalk in front of City Hall marks the spot.";
   case 2:
    if(multiplayer) return p+": \"City Hall, cornerstone 1896. The meeting house stood here first.\"\n"+second+": \"1719, and the first town meeting in 1722. The Common was the town before the town had streets.\"";
    return p+": \"City Hall, cornerstone 1896. The meeting house stood here first.\"\nCity Hall stands on the western end of the Common, on the site of the meeting house built in 1719, where the first town meeting was held in 1722.";
   case 3: return p+": \"The Oval. 12,000 square feet of ice where the reflecting pool used to be.\"\nThe reflecting pool that stretched along the park's northern boundary was removed and replaced by the Worcester Common Oval. Residents laced up their skates there for the first time on November 30, 2012.";
   default: {
    const std::string base=p+": \"Three war memorials on four acres. The most per acre of any Worcester park.\"\nThe Common holds the Soldiers' Memorial, the World War II Memorial, and the Southeast Asia War Memorial, and the Southwest Asia War Memorial designated in 1993 is the official State monument for the veterans of that war.";
    return multiplayer?base+"\n"+second+": \"Same green next time. It has been here since 1669.\"":base+"\n(The green has been here since 1669.)";
   }
  }
 }
};
inline bool validWorcesterCommon(const WorcesterCommon& m) {
 if(!std::isfinite(m.x) || !std::isfinite(m.z) || std::abs(m.x)>7.f || std::abs(m.z)>9.28f) return false;
 if(m.interactionsThisVisit<0 || m.interactionsThisVisit>100000 || m.totalInteractions<0 || m.totalInteractions>100000) return false;
 if(m.lastVisit<-1 || m.lastVisit>100000) return false;
 if(m.activePlayer<-1 || m.activePlayer>11) return false;
 if(m.step<0 || m.step>=WorcesterCommon::stepCount() || m.dialogueTicks<0) return false;
 return true;
}
inline std::string saveWorcesterCommon(const WorcesterCommon& m) {
 const auto payload=std::to_string(m.x)+" "+std::to_string(m.z)+" "+std::to_string(m.interactionsThisVisit)+" "+std::to_string(m.totalInteractions)+" "+std::to_string(m.sequenceComplete?1:0)+" "+std::to_string(m.lastVisit);
 return "RTCOMMON 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadWorcesterCommon(const std::string& text,WorcesterCommon& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTCOMMON" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 WorcesterCommon m; int seq{-1};
 if(!(s>>m.x>>m.z>>m.interactionsThisVisit>>m.totalInteractions>>seq>>m.lastVisit)) return false;
 if(seq<0 || seq>1) return false;
 m.sequenceComplete=seq==1;
 s>>std::ws; if(!s.eof() || !validWorcesterCommon(m)) return false;
 destination=m; return true;
}
} // namespace ramen
