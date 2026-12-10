// GREEN HILL PARK (Historical Worcester M14). Worcester's largest
// park, examined from the Market green, on the condensed-map stand-in
// for the park's east-side grounds. An environmental interaction, not
// an enemy, not a boss, not required for the campaign: Square near the
// park examines it, one verified fact per press during a visit. No
// reward, no achievement, no quest. Every fact below is verified in
// the historical fact registry
// (gameplay/historical_landmarks.h, entry "green_hill_park"): the
// largest municipal park in Worcester, almost 500 acres, atop one of
// the city's seven hills; the Green family estate from 1754, when Dr.
// Thomas Green bought about 180 acres; Andrew Green, who became
// Commissioner of Central Park in 1857, enlarged the estate and
// landscaped it; Andrew died in 1903 and left the estate to his
// nieces and nephews, who sold it to the City of Worcester, and the
// land officially became Green Hill Park on December 27, 1905, for
// $104,900 with $50,000 contributed by the family; Green Hill Pond,
// a 30-acre artificial pond made by damming a brook, and the
// 1910-11 picnic shelter. The acreage is deliberately under-claimed
// as "almost 500": sources give 470 acres (City of Worcester),
// 480 acres (Wikipedia), 482.4 acres (Park Spirit), and 549 acres
// for the estate at Andrew Green's death, so no single number is
// asserted. No current operating status is asserted: the examine is
// exterior only and no entry is offered. Nothing here invents a
// quotation or a date.
#pragma once
#include "world.h"
namespace ramen {
struct GreenHillPark {
 // The park is examined from the Market's center-east (2,0), the
 // condensed-map stand-in for its east-side grounds; the real park
 // sits in eastern Worcester. Clearances at (2,0): Mara (0,-2) sits
 // 2.83 away and Okafor (3,-2) 2.24 away, both outside the NPC
 // talk radius of 2, and the fixed landmarks route before NPC talk
 // in any case; Silas (5,0) sits 3.0 away; Abernathy (-4,2) 6.32
 // away; the Golden Chicken rematch (-5,-2) 7.28 away and its boss
 // trigger routes first; the Smiley plaque (0,2) sits 2.83 away and
 // the Valentines plaque (3,2) 2.24 away, both outside the egg
 // radius of 1.5, and the fixed landmarks route before the eggs;
 // the east gate (6.5,0) sits 4.5 away, well outside the trigger,
 // so no gate conflict exists; the M2 gate guard is kept for
 // consistency with the other landmarks. No Broth Walker spawn
 // conflict: walkers spawn only on Norwich and Portland, and the
 // landmarks route before them.
 float x{kGreenHillParkX},z{kGreenHillParkZ};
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
 // The examine sequence, one verified park fact per step.
 static int stepCount() { return 5; }
 static const char* parkBeat(int step) {
  switch(step) {
   case 0: return "Worcester's largest park, almost 500 acres, atop one of the seven hills";
   case 1: return "Green family estate from 1754, Dr. Thomas Green bought about 180 acres";
   case 2: return "Andrew Green, Central Park Commissioner 1857, enlarged and landscaped it";
   case 3: return "Andrew died 1903, the city bought it, Green Hill Park December 27, 1905";
   default: return "Green Hill Pond, 30 acres, dammed brook; the 1910-11 shelter";
  }
 }
 bool nearPark(const std::array<WorldWalker,12>& walkers,unsigned player) const {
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
   case 0: return p+": \"Worcester's largest park. Almost five hundred acres, on one of the seven hills.\"\nGreen Hill Park is Worcester's largest municipal park, almost 500 acres of upland in the eastern part of the city, sitting atop one of Worcester's seven main hills. It holds a golf course, fields for football, softball, and soccer, and the Massachusetts Vietnam Veterans' Memorial, dedicated in June 2002.";
   case 1: return p+": \"The Green family owned this land from 1754. Dr. Thomas Green bought about a hundred and eighty acres.\"\nThe land was the Green family estate for a century and a half. In 1754 Dr. Thomas Green bought about 180 acres from Thomas Adams; his son Dr. John Green inherited it and in 1757 built the family's first homestead on the hill, which the family called Stormont.";
   case 2:
    if(multiplayer) return p+": \"Andrew Green ran Central Park in New York. He came home and landscaped this place.\"\n"+second+": \"Commissioner of Central Park, 1857. He planted ornamental trees all over his own estate first.\"";
    return p+": \"Andrew Green ran Central Park in New York. He came home and landscaped this place.\"\nAndrew Green was given the family land in 1848 and enlarged it, turning a country farm into a landscaped estate with ornamental trees and a forty-two-room mansion. In 1857 he became Commissioner of Central Park in New York City, and his Worcester roots shaped his belief that parks improve city life.";
   case 3: return p+": \"Andrew died in 1903. The city bought it, and it became Green Hill Park on December 27, 1905.\"\nWhen Andrew Green died in 1903 he left the estate to five nieces and nephews, who sold the parkland to the City of Worcester for $104,900, contributing $50,000 of the price themselves. The land officially became Green Hill Park on December 27, 1905.";
   default: {
    const std::string base=p+": \"Green Hill Pond, thirty acres, a dammed brook. And the shelter from 1910.\"\nGreen Hill Pond is a 30-acre artificial pond: Andrew's brother Martin Green, a civil engineer, dammed a brook that cut through the estate to make it. Near the pond stands the Green Hill Park Shelter, a historic picnic shelter designed by George H. Clemence and built in 1910-11.";
    return multiplayer?base+"\n"+second+": \"Same park next time. It has stood here since 1905.\"":base+"\n(The park has stood on this hill since 1905.)";
   }
  }
 }
};
inline bool validGreenHillPark(const GreenHillPark& m) {
 if(!std::isfinite(m.x) || !std::isfinite(m.z) || std::abs(m.x)>7.f || std::abs(m.z)>9.28f) return false;
 if(m.interactionsThisVisit<0 || m.interactionsThisVisit>100000 || m.totalInteractions<0 || m.totalInteractions>100000) return false;
 if(m.lastVisit<-1 || m.lastVisit>100000) return false;
 if(m.activePlayer<-1 || m.activePlayer>11) return false;
 if(m.step<0 || m.step>=GreenHillPark::stepCount() || m.dialogueTicks<0) return false;
 return true;
}
inline std::string saveGreenHillPark(const GreenHillPark& m) {
 const auto payload=std::to_string(m.x)+" "+std::to_string(m.z)+" "+std::to_string(m.interactionsThisVisit)+" "+std::to_string(m.totalInteractions)+" "+std::to_string(m.sequenceComplete?1:0)+" "+std::to_string(m.lastVisit);
 return "RTGREENHILL 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadGreenHillPark(const std::string& text,GreenHillPark& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTGREENHILL" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 GreenHillPark m; int seq{-1};
 if(!(s>>m.x>>m.z>>m.interactionsThisVisit>>m.totalInteractions>>seq>>m.lastVisit)) return false;
 if(seq<0 || seq>1) return false;
 m.sequenceComplete=seq==1;
 s>>std::ws; if(!s.eof() || !validGreenHillPark(m)) return false;
 destination=m; return true;
}
} // namespace ramen
