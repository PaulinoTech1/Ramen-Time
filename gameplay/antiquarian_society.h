// AMERICAN ANTIQUARIAN SOCIETY (Historical Worcester M14). The
// 1812 learned society and national research library, examined from
// Norwich Street's north-center, on the condensed-map stand-in for
// 185 Salisbury Street. An environmental interaction, not an enemy,
// not a boss, not required for the campaign: Square near the hall
// examines it, one verified fact per press during a visit. No reward,
// no achievement, no quest. Every fact below is verified in the
// historical fact registry
// (gameplay/historical_landmarks.h, entry "antiquarian_society"):
// founded October 24, 1812 by Isaiah Thomas, printer and
// Revolutionary patriot, the third historical society in America and
// the first national in scope; Thomas started the collection with
// about 8,000 books from his own library and a $20,000 endowment,
// and Worcester was chosen because it was an inland town safe from
// the British fleet during the War of 1812; the first library
// building was erected in 1820 downtown and the second in 1853 at
// Highland Street; the present Antiquarian Hall at 185 Salisbury
// Street, Georgian Revival, designed by Winslow, Bigelow &
// Wadsworth and completed in 1910, was made possible by a $200,000
// bequest from Stephen Salisbury and is a National Historic Landmark;
// the collection holds more than four million items printed through
// 1876, including more than half of all books and pamphlets
// published in America before 1821, and the Society holds the
// largest collection of Esther Howland's valentine cards. The
// examine is exterior only: a research library's reading room is
// not a public walk-in, so no entry is offered and no current
// operating status is asserted. Nothing here invents a quotation or
// a date; the mission line in beat 0 paraphrases the Society's own
// stated mission as recorded in the registry sources.
#pragma once
#include "world.h"
namespace ramen {
struct AntiquarianSociety {
 // The Society is examined from Norwich Street's north-center (0,-2),
 // the condensed-map stand-in for 185 Salisbury Street; the real hall
 // sits on Salisbury Street near Park Avenue, west of downtown, and
 // Norwich Street is the westernmost area of the condensed map.
 // Clearances at (0,-2): Norwich Street holds no other landmark, no
 // Easter egg, no boss trigger, and no fixed NPC, so nothing overlaps
 // the radius-2 trigger; the east gate (6.5,0) sits 6.5 away, well
 // outside the trigger, so no gate conflict exists; the M2 gate guard
 // is kept for consistency with the other landmarks. The Broth
 // Walkers spawn on Norwich Street, but they are ambient encounters
 // and the fixed landmarks route before them, so a shuffling walker
 // never steals the hall press.
 float x{kAntiquarianX},z{kAntiquarianZ};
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
 // The examine sequence, one verified hall fact per step.
 static int stepCount() { return 5; }
 static const char* hallBeat(int step) {
  switch(step) {
   case 0: return "Founded October 24, 1812 by Isaiah Thomas, third society in America, first national";
   case 1: return "Thomas gave 8,000 books and $20,000; Worcester was safe from the British fleet";
   case 2: return "First hall 1820 downtown, second 1853 on Highland Street, this is the third home";
   case 3: return "Antiquarian Hall, 185 Salisbury Street, 1910, Salisbury bequest, National Historic Landmark";
   default: return "Four million items printed through 1876, half of all books before 1821";
  }
 }
 bool nearHall(const std::array<WorldWalker,12>& walkers,unsigned player) const {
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
   case 0: return p+": \"Founded October 24, 1812, by Isaiah Thomas. The third historical society in America, the first national one.\"\nThe American Antiquarian Society was founded on October 24, 1812, on the initiative of Isaiah Thomas, a Revolutionary War patriot and Worcester printer. It was the third historical society established in America, and the first to be national in scope: its mission is to collect and preserve the antiquities of the country and whatever enlarges the sphere of human knowledge.";
   case 1: return p+": \"Thomas gave eight thousand books and twenty thousand dollars. Worcester was safe from the British fleet.\"\nIsaiah Thomas started the collection with about 8,000 books from his own library and a $20,000 endowment, a substantial sum for the time. Worcester was chosen as the Society's permanent home because it was an inland town, safe from attack by the British fleet, which was then raiding the American coast in the War of 1812.";
   case 2:
    if(multiplayer) return p+": \"First hall in 1820, downtown. Second in 1853, on Highland Street. This is the third home.\"\n"+second+": \"Two earlier halls, both in Worcester, neither one still standing.\"";
    return p+": \"First hall in 1820, downtown. Second in 1853, on Highland Street. This is the third home.\"\nThe first library building was erected in 1820 in downtown Worcester. In 1853 the Society moved its collections to a larger building at the corner of Highland Street, also in Worcester. Neither earlier building still stands; the present hall is the Society's third home.";
   case 3: return p+": \"Antiquarian Hall, 185 Salisbury Street. Built 1910, paid for by Stephen Salisbury. National Historic Landmark.\"\nThe present building, Antiquarian Hall, stands at 185 Salisbury Street on the corner of Park Avenue. Designed by Winslow, Bigelow & Wadsworth in Georgian Revival style, it was begun in October 1909 and completed late in 1910; construction was made possible by a $200,000 bequest from Stephen Salisbury, a prominent Worcester businessman. It is a U.S. National Historic Landmark.";
   default: {
    const std::string base=p+": \"Four million items printed through 1876. More than half of every book published before 1821.\"\nThe Society's library holds more than four million books, pamphlets, newspapers, broadsides, and manuscripts printed through 1876 in what is now the United States, including more than half of all books and pamphlets published in America before 1821. It also holds the largest collection of Esther Howland's valentine cards; the Society was awarded the National Humanities Medal in 2013 for safeguarding the American story.";
    return multiplayer?base+"\n"+second+": \"Same hall next time. It has kept the story since 1812.\"":base+"\n(The hall has kept the story since 1812.)";
   }
  }
 }
};
inline bool validAntiquarianSociety(const AntiquarianSociety& m) {
 if(!std::isfinite(m.x) || !std::isfinite(m.z) || std::abs(m.x)>7.f || std::abs(m.z)>9.28f) return false;
 if(m.interactionsThisVisit<0 || m.interactionsThisVisit>100000 || m.totalInteractions<0 || m.totalInteractions>100000) return false;
 if(m.lastVisit<-1 || m.lastVisit>100000) return false;
 if(m.activePlayer<-1 || m.activePlayer>11) return false;
 if(m.step<0 || m.step>=AntiquarianSociety::stepCount() || m.dialogueTicks<0) return false;
 return true;
}
inline std::string saveAntiquarianSociety(const AntiquarianSociety& m) {
 const auto payload=std::to_string(m.x)+" "+std::to_string(m.z)+" "+std::to_string(m.interactionsThisVisit)+" "+std::to_string(m.totalInteractions)+" "+std::to_string(m.sequenceComplete?1:0)+" "+std::to_string(m.lastVisit);
 return "RTANTIQUARIAN 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadAntiquarianSociety(const std::string& text,AntiquarianSociety& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTANTIQUARIAN" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 AntiquarianSociety m; int seq{-1};
 if(!(s>>m.x>>m.z>>m.interactionsThisVisit>>m.totalInteractions>>seq>>m.lastVisit)) return false;
 if(seq<0 || seq>1) return false;
 m.sequenceComplete=seq==1;
 s>>std::ws; if(!s.eof() || !validAntiquarianSociety(m)) return false;
 destination=m; return true;
}
} // namespace ramen
