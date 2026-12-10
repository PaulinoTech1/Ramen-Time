// BLACKSTONE CANAL (Historical Worcester M12). The buried canal,
// examined from the Harding Street trace on the Canal District's west
// side south, where blue paving marks the canal bed. An environmental
// interaction, not an enemy, not a boss, not required for the campaign:
// Square near the trace examines it, one verified fact per press during
// a visit. No reward, no achievement, no quest. Every fact below is
// verified in the historical fact registry
// (gameplay/historical_landmarks.h, entry "blackstone_canal"): opened
// October 7, 1828, the packet boat Lady Carrington arriving in Worcester
// as the first vessel; it cost $750,000, twice its initial estimate;
// 45 miles, 49 granite locks, a 451-foot rise from Providence
// tidewater to Worcester, engineered by Benjamin Wright (chief
// engineer of the Erie Canal) and Holmes Hutchinson;
// the Worcester route ran from Thomas Street through downtown, past
// what is now Union Station, down Harding Street, met Mill Brook and
// made The Island near what is now Crompton Park; the working canal ran
// two-day trips each way in 72-foot barges, built by Irish immigrant
// labor; the Providence and Worcester Railroad opened in 1847, the last
// toll came in 1848, the neglected canal was used as a sewer and arched
// over in the 1890s, and a portion still flows beneath Harding Street.
// There is no open waterway in the modern city: the game never draws
// one, and the examine text says so. Nothing here asserts a current
// operating status, and nothing invents a quotation or a date. The
// opening year is 1828: one modern retelling says 1827 and another
// counts 48 locks, but the canal's own National Register nomination and
// the contemporary reporting agree on October 7, 1828 and 49 locks, and
// the registry already records those figures (M7).
#pragma once
#include "world.h"
namespace ramen {
struct BlackstoneCanal {
 // The canal is examined from the Harding Street trace on the Canal
 // District's west side south (-5,2), on the buried canal bed. The
 // trace moved here from the east side south (5,2): Mr. Vance stands
 // at (3,2), exactly 2.0 from the east spot, inside the radius-2
 // trigger, so a press at Vance examined the canal instead of talking
 // to him and broke the npc_memory suite. Clearances at the west spot:
 // the Tonkotsu Titan's broth lab (-5,-2) sits 4.0 away and its boss
 // trigger routes first, so a press at the (-5,0) midpoint challenges
 // the Titan; the canal marker egg (0,-2) sits 6.4 away and the fixed
 // landmarks route before the eggs; Priya stands at (0,2), 5.0 away,
 // Dev at (-3,0), 2.83 away, and the landmarks route before NPC talk.
 // The west gate (-6.5,0) sits 2.5 away, inside the trigger's reach
 // for a player standing at the gate, so Session guards this branch
 // with the M2 gate rule exactly as Union Station does.
 float x{kBlackstoneCanalX},z{kBlackstoneCanalZ};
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
 // The examine sequence, one verified canal fact per step.
 static int stepCount() { return 5; }
 static const char* canalBeat(int step) {
  switch(step) {
   case 0: return "opened October 7, 1828, the Lady Carrington first into Worcester";
   case 1: return "45 miles, 49 granite locks, a 451-foot rise";
   case 2: return "Thomas Street, downtown, Harding Street, Mill Brook, The Island";
   case 3: return "two-day trips in 72-foot barges, built by Irish immigrant labor";
   default: return "last toll 1848, arched over in the 1890s, still flowing under Harding Street";
  }
 }
 bool nearCanal(const std::array<WorldWalker,12>& walkers,unsigned player) const {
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
   case 0: return p+": \"October 7, 1828. The Lady Carrington came up the canal first.\"\nThe Blackstone Canal opened on October 7, 1828, when the packet boat Lady Carrington arrived in Worcester, the first vessel to make the trip from Providence. Construction had begun in 1825 and cost $750,000, twice its initial estimate.";
   case 1: return p+": \"Forty-five miles. Forty-nine granite locks. Four hundred fifty-one feet up.\"\nThe canal ran 45 miles from Providence to Worcester, climbing 451 feet from tidewater through 49 granite locks. It was engineered by Benjamin Wright, chief engineer of the Erie Canal, and Holmes Hutchinson, who later became Chief Engineer of New York's canals.";
   case 2:
    if(multiplayer) return p+": \"Thomas Street, downtown, Harding Street. Then Mill Brook.\"\n"+second+": \"And The Island, where Crompton Park is now.\"";
    return p+": \"Thomas Street, downtown, Harding Street. Then Mill Brook.\"\nIn Worcester the canal ran from Thomas Street through downtown, passed just west of what is now Union Station, then went down Harding Street. There it met Mill Brook and made an island near what is now Crompton Park, an area that became known as The Island.";
   case 3: return p+": \"Two days down, two days back. Seventy-two-foot barges.\"\nA canal boat took two days from Worcester to Providence and two days to return, carrying goods and passengers in 72-foot barges. The canal was built with picks, shovels, and wheelbarrows, mostly by Irish immigrant labor.";
   default: {
    const std::string base=p+": \"Last toll 1848. Arched over in the 1890s. Still flowing under Harding Street.\"\nThe Providence and Worcester Railroad opened in 1847, and the canal collected its last toll in 1848. Neglected, then used as a sewer, the canal was arched over in the 1890s and new roads were built on the canal bed. A portion of it still flows beneath Harding Street today, but there is no open waterway here anymore.";
    return multiplayer?base+"\n"+second+": \"Under our feet the whole time.\"":base+"\n(Still running quietly beneath the street.)";
   }
  }
 }
};
inline bool validBlackstoneCanal(const BlackstoneCanal& c) {
 if(!std::isfinite(c.x) || !std::isfinite(c.z) || std::abs(c.x)>7.f || std::abs(c.z)>9.28f) return false;
 if(c.interactionsThisVisit<0 || c.interactionsThisVisit>100000 || c.totalInteractions<0 || c.totalInteractions>100000) return false;
 if(c.lastVisit<-1 || c.lastVisit>100000) return false;
 if(c.activePlayer<-1 || c.activePlayer>11) return false;
 if(c.step<0 || c.step>=BlackstoneCanal::stepCount() || c.dialogueTicks<0) return false;
 return true;
}
inline std::string saveBlackstoneCanal(const BlackstoneCanal& c) {
 const auto payload=std::to_string(c.x)+" "+std::to_string(c.z)+" "+std::to_string(c.interactionsThisVisit)+" "+std::to_string(c.totalInteractions)+" "+std::to_string(c.sequenceComplete?1:0)+" "+std::to_string(c.lastVisit);
 return "RTBLACKSTONE 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadBlackstoneCanal(const std::string& text,BlackstoneCanal& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTBLACKSTONE" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 BlackstoneCanal c; int seq{-1};
 if(!(s>>c.x>>c.z>>c.interactionsThisVisit>>c.totalInteractions>>seq>>c.lastVisit)) return false;
 if(seq<0 || seq>1) return false;
 c.sequenceComplete=seq==1;
 s>>std::ws; if(!s.eof() || !validBlackstoneCanal(c)) return false;
 destination=c; return true;
}
} // namespace ramen
