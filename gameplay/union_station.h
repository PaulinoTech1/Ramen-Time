// UNION STATION (Historical Worcester M10). The 1911 railroad station,
// examined from Portland Street's east side north. An environmental
// interaction, not an enemy, not a boss, not required for the campaign:
// Square near the station examines it, one verified fact per press
// during a visit. No reward, no achievement, no quest. Every fact below
// is verified in the historical fact registry
// (gameplay/historical_landmarks.h, entry "union_station"): opened
// June 4, 1911, replacing the 1875 station with its 212-foot clock
// tower; designed by Watson & Huckel in French Renaissance Revival
// style for the Boston and Albany Railroad, also serving the New York,
// New Haven and Hartford and the Boston and Maine railroads, whose names
// are engraved in marble above the entrance; twin 175-foot towers
// removed in 1926 and rebuilt in the restoration in steel sheathed in
// fiberglass; abandoned in the 1970s, listed on the National Register
// of Historic Places in 1980, restored for $32 million and reopened to
// passengers in July 2000; the Grand Hall keeps its elliptical
// stained-glass ceiling, marble floor and columns, and mahogany trim.
// The station was called the most beautiful building in Massachusetts
// when completed. Nothing here asserts a current operating status, and
// nothing invents a quotation or a date. The examine text describes
// verified facts only. The street number is deliberately not asserted:
// sources give 2 Washington Square and 34 Washington Square.
#pragma once
#include "world.h"
namespace ramen {
struct UnionStation {
 // The station is examined from Portland Street's east side north,
 // clear of the Census Hen's ledger office west (-5,2) and of the
 // Salisbury Mansion marker at (2,-2), which sits 3.0 away: the fixed
 // landmarks route before the eggs in Session, so a press between them
 // examines the station. The east gate (6.5,0) is 2.5 away, inside the
 // trigger's reach at the gate edge, so Session guards this branch with
 // the M2 gate rule (a player at a gate travels) exactly as the
 // Totality wall and the Common do.
 float x{kUnionStationX},z{kUnionStationZ};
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
 // The examine sequence, one verified station fact per step.
 static int stepCount() { return 5; }
 static const char* stationBeat(int step) {
  switch(step) {
   case 0: return "opened June 4, 1911, replacing the 1875 station";
   case 1: return "Watson & Huckel, French Renaissance Revival, railroad names in marble";
   case 2: return "twin 175-foot towers, removed 1926, rebuilt in the restoration";
   case 3: return "abandoned in the 1970s, National Register 1980, reopened July 2000";
   default: return "the Grand Hall, stained glass and marble, the most beautiful building in Massachusetts";
  }
 }
 bool nearStation(const std::array<WorldWalker,12>& walkers,unsigned player) const {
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
   case 0: return p+": \"Opened June 4, 1911. The old station had a 212-foot clock tower.\"\nUnion Station opened on June 4, 1911, replacing the 1875 station, which was known for its 212-foot clock tower and massive masonry arches over the train shed.";
   case 1: return p+": \"Watson and Huckel. French Renaissance, built for the Boston and Albany.\"\nThe station was designed by the Philadelphia firm of Watson & Huckel in a French Renaissance Revival style, built for the Boston and Albany Railroad. It also served the New York, New Haven and Hartford and the Boston and Maine railroads, whose names are still engraved in the marble above the entrance.";
   case 2:
    if(multiplayer) return p+": \"Twin towers, 175 feet. Taken down in 1926, rebuilt in the restoration.\"\n"+second+": \"Train vibration weakened them. The new ones are steel sheathed in fiberglass, not terra cotta.\"";
    return p+": \"Twin towers, 175 feet. Taken down in 1926, rebuilt in the restoration.\"\nThe station originally had a pair of 175-foot towers flanking the main entrance. They were removed in 1926 after vibration from the trains weakened them, and were rebuilt during the restoration in steel sheathed in molded fiberglass.";
   case 3: return p+": \"Empty for decades. National Register 1980, thirty-two million dollars, reopened July 2000.\"\nThe station was abandoned in the 1970s and listed on the National Register of Historic Places in 1980. The Worcester Redevelopment Authority restored it for $32 million, and it reopened to passengers in July 2000.";
   default: {
    const std::string base=p+": \"The Grand Hall. Stained glass, marble, mahogany. The most beautiful building in Massachusetts.\"\nThe Grand Hall, the original waiting room, keeps its elliptical stained-glass ceiling, marble floor and columns, and mahogany wood trim. When the station was completed in 1911 it was called the most beautiful building in Massachusetts.";
    return multiplayer?base+"\n"+second+": \"Same station next time. It has been here since 1911.\"":base+"\n(The station has stood here since 1911.)";
   }
  }
 }
};
inline bool validUnionStation(const UnionStation& m) {
 if(!std::isfinite(m.x) || !std::isfinite(m.z) || std::abs(m.x)>7.f || std::abs(m.z)>9.28f) return false;
 if(m.interactionsThisVisit<0 || m.interactionsThisVisit>100000 || m.totalInteractions<0 || m.totalInteractions>100000) return false;
 if(m.lastVisit<-1 || m.lastVisit>100000) return false;
 if(m.activePlayer<-1 || m.activePlayer>11) return false;
 if(m.step<0 || m.step>=UnionStation::stepCount() || m.dialogueTicks<0) return false;
 return true;
}
inline std::string saveUnionStation(const UnionStation& m) {
 const auto payload=std::to_string(m.x)+" "+std::to_string(m.z)+" "+std::to_string(m.interactionsThisVisit)+" "+std::to_string(m.totalInteractions)+" "+std::to_string(m.sequenceComplete?1:0)+" "+std::to_string(m.lastVisit);
 return "RTUNION 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadUnionStation(const std::string& text,UnionStation& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTUNION" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 UnionStation m; int seq{-1};
 if(!(s>>m.x>>m.z>>m.interactionsThisVisit>>m.totalInteractions>>seq>>m.lastVisit)) return false;
 if(seq<0 || seq>1) return false;
 m.sequenceComplete=seq==1;
 s>>std::ws; if(!s.eof() || !validUnionStation(m)) return false;
 destination=m; return true;
}
} // namespace ramen
