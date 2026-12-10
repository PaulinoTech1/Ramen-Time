// BANCROFT TOWER (Historical Worcester M13). The 1900 stone memorial
// tower, examined from Worcester Common's west side center, on the
// condensed-map stand-in for Salisbury Park. An environmental
// interaction, not an enemy, not a boss, not required for the campaign:
// Square near the tower examines it, one verified fact per press during
// a visit. No reward, no achievement, no quest. Every fact below is
// verified in the historical fact registry
// (gameplay/historical_landmarks.h, entry "bancroft_tower"): built in
// 1900 to honor George Bancroft (1800-1891), historian and statesman,
// born at the foot of the hill on Salisbury Street; built by Stephen
// Salisbury III and designed by Worcester architects Earle and Fisher
// (Stephen C. Earle and Clellan W. Fisher) at a cost of about $15,000;
// 56 feet high, granite and natural stone, boulders, cobblestones and
// rock-faced granite, looking like a miniature feudal castle; standing
// in Salisbury Park atop Prospect Hill on the city's northwest end, one
// of three stone observation towers built in Worcester's parks and the
// only one remaining; bequeathed to the Worcester Art Museum and deeded
// to the Parks Department in 1912; listed on the National Register of
// Historic Places on March 5, 1980; Bancroft was Secretary of the Navy
// and founded the U.S. Naval Academy. The examine is exterior only: the
// real tower is usually closed and opens only for occasional tours, so
// nothing here asserts a current operating status and no entry is
// offered. Stephen Salisbury III's death year is deliberately not
// asserted: sources disagree (1905 vs 1907). Nothing here invents a
// quotation or a date; the plaque line in beat 0 is the tower's own
// public inscription as reproduced in the registry sources.
#pragma once
#include "world.h"
namespace ramen {
struct BancroftTower {
 // The tower is examined from Worcester Common's west side center
 // (-4,0), the condensed-map stand-in for Salisbury Park. The first
 // draft placed it at (-5,2) west side south; that spot is the Truffle
 // Tyrant's truffle house, so a press there challenges the boss and
 // the tower was unreachable (caught by the world and session suites
 // at 81/83). Clearances at (-4,0): the truffle house (-5,2) sits
 // 2.24 away and its boss trigger routes first; the Worcester Common
 // examine (-5,-2) sits 2.24 away and routes before this branch; the
 // Elm Park marker (-2,2) and the 1850 convention marker (-2,-2) sit
 // 2.83 away and the fixed landmarks route before the eggs; Turtle
 // Boy (0,0) sits 4.0 away; the Convergence circle (5,-2) and the
 // glass garden (5,2) sit 9.22 away. The west gate (-6.5,0) sits 2.5
 // away: the gate's radius-1 zone and the tower's radius-2 zone
 // overlap, so Session guards this branch with the M2 gate rule
 // exactly as the Common, the station, and the canal do. No NPC
 // stands on the Common and the Broth Walkers spawn only on Norwich
 // and Portland, so no roster conflict exists.
 float x{kBancroftTowerX},z{kBancroftTowerZ};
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
 // The examine sequence, one verified tower fact per step.
 static int stepCount() { return 5; }
 static const char* towerBeat(int step) {
  switch(step) {
   case 0: return "built in 1900 to honor George Bancroft, 1800-1891";
   case 1: return "Stephen Salisbury III built it, Earle and Fisher designed it, about $15,000";
   case 2: return "56 feet of granite and natural stone, a miniature castle";
   case 3: return "Salisbury Park atop Prospect Hill, one of three towers, the only one left";
   default: return "Worcester Art Museum, Parks Department 1912, National Register 1980";
  }
 }
 bool nearTower(const std::array<WorldWalker,12>& walkers,unsigned player) const {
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
   case 0: return p+": \"Built in 1900, to honor the memory of George Bancroft.\"\nThe plaque on Bancroft Tower reads: THIS TOWER WAS BUILT IN 1900 TO HONOR THE MEMORY OF GEORGE BANCROFT, 1800-1891, BORN AT THE FOOT OF THIS HILL. Bancroft was a Worcester native, a historian and statesman, and the tower stands on the hill above the Salisbury Street spot where he was born.";
   case 1: return p+": \"Stephen Salisbury III built it. Earle and Fisher designed it. Fifteen thousand dollars.\"\nStephen Salisbury III, a Worcester benefactor, built the tower as a memorial to Bancroft, who had been a childhood friend of Salisbury's father. Worcester architects Stephen C. Earle and Clellan W. Fisher designed it, and it cost about $15,000 to build.";
   case 2:
    if(multiplayer) return p+": \"Fifty-six feet of granite and natural stone. A miniature castle.\"\n"+second+": \"Boulders, cobblestones, rock-faced granite. It looks like it wandered out of a storybook.\"";
    return p+": \"Fifty-six feet of granite and natural stone. A miniature castle.\"\nBancroft Tower stands 56 feet high, built of boulders, cobblestones, and rock-faced granite, trimmed with stone. It looks like a miniature feudal castle, a stone folly raised as a monument and nothing else.";
   case 3: return p+": \"Salisbury Park, atop Prospect Hill. One of three towers, the only one left.\"\nThe tower stands in Salisbury Park atop Prospect Hill, on the northwest end of the city, with some of the best views in Worcester. It was one of three stone observation towers built in the city's parks in the late 19th century, and it is the only one remaining.";
   default: {
    const std::string base=p+": \"Worcester Art Museum, then the Parks Department in 1912. National Register, 1980.\"\nWhen Salisbury died the tower was bequeathed to the Worcester Art Museum, which deeded it to the Parks Department in 1912. It was listed on the National Register of Historic Places on March 5, 1980. Bancroft himself left a larger legacy: he was Secretary of the Navy and founded the U.S. Naval Academy at Annapolis.";
    return multiplayer?base+"\n"+second+": \"Same tower next time. It has stood here since 1900.\"":base+"\n(The tower has stood on this hill since 1900.)";
   }
  }
 }
};
inline bool validBancroftTower(const BancroftTower& m) {
 if(!std::isfinite(m.x) || !std::isfinite(m.z) || std::abs(m.x)>7.f || std::abs(m.z)>9.28f) return false;
 if(m.interactionsThisVisit<0 || m.interactionsThisVisit>100000 || m.totalInteractions<0 || m.totalInteractions>100000) return false;
 if(m.lastVisit<-1 || m.lastVisit>100000) return false;
 if(m.activePlayer<-1 || m.activePlayer>11) return false;
 if(m.step<0 || m.step>=BancroftTower::stepCount() || m.dialogueTicks<0) return false;
 return true;
}
inline std::string saveBancroftTower(const BancroftTower& m) {
 const auto payload=std::to_string(m.x)+" "+std::to_string(m.z)+" "+std::to_string(m.interactionsThisVisit)+" "+std::to_string(m.totalInteractions)+" "+std::to_string(m.sequenceComplete?1:0)+" "+std::to_string(m.lastVisit);
 return "RTBANCROFT 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadBancroftTower(const std::string& text,BancroftTower& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTBANCROFT" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 BancroftTower m; int seq{-1};
 if(!(s>>m.x>>m.z>>m.interactionsThisVisit>>m.totalInteractions>>seq>>m.lastVisit)) return false;
 if(seq<0 || seq>1) return false;
 m.sequenceComplete=seq==1;
 s>>std::ws; if(!s.eof() || !validBancroftTower(m)) return false;
 destination=m; return true;
}
} // namespace ramen
