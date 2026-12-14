// TOTALITY WALL (Art of Worcester M3). The Southbridge art environment:
// the Totality mural on the exterior side wall of George's Coney Island
// (in-game: George's Coney Counter), 158 Southbridge Street. An environmental
// interaction, not an enemy, not a boss, not required for the campaign:
// Square near the wall examines it, one verified fact per press during a
// visit. No reward, no achievement, no quest. Every fact below is verified
// in the public-art registry (gameplay/public_art.h): Totality, Kai
// Griffiths and Ryan Gardell, 2017, Artifakt Studios credit, 158
// Southbridge Street, geometric faces and surreal detail on the exterior
// side wall. Asset status is LICENSE_PENDING: a verified reference is NOT
// permission to reproduce the artwork. Nothing here ships artwork pixels
// or claims a license; the in-game rendering stays placeholder boxes
// (large mural rendering arrives in M4), and the examine text describes
// verified facts only. Nothing here asserts a current operating status.
#pragma once
#include "world.h"
namespace ramen {
struct TotalityWall {
 // The wall stands on the side wall of George's Coney Counter, center of
 // the street's north side, clear of Miss Ramen (west) and Betty's (east).
 float x{kTotalityWallX},z{kTotalityWallZ};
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
 // The examine sequence, one verified wall fact per step.
 static int stepCount() { return 5; }
 static const char* wallBeat(int step) {
  switch(step) {
   case 0: return "geometric faces";
   case 1: return "surreal detail";
   case 2: return "Kai Griffiths and Ryan Gardell";
   case 3: return "2017, Artifakt Studios";
   default: return "158 Southbridge Street";
  }
 }
 bool nearWall(const std::array<WorldWalker,12>& walkers,unsigned player) const {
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
   case 0: return p+": \"Faces. Geometry for skin, and every one of them is looking at the street.\"\nGeometric faces cover the side wall of George's Coney Counter, flat color and hard edges, bigger than the shop's sign.";
   case 1: return p+": \"The detail is surreal. Nothing here is quite a face and quite not.\"\nSurreal detail crowds the edges of the faces: eyes where a wall should have none, a mouth under an eyebrow. It rewards standing still.";
   case 2:
    if(multiplayer) return p+": \"Two names on the plaque. Kai Griffiths and Ryan Gardell.\"\n"+second+": \"A wall with a byline. The city signs its murals.\"";
    return p+": \"Two names on the plaque. Kai Griffiths and Ryan Gardell.\"\n(The plaque is small, bolted low, easy to miss if you never stop walking.)";
   case 3: return p+": \"2017. Artifakt Studios.\"\nThe plaque dates the wall to 2017 and credits Artifakt Studios. Nine years on, and the wall is still here.";
   default: {
    const std::string base=p+": \"158 Southbridge Street. George's Coney Island.\"\nThe wall belongs to the building: the side wall of George's Coney Island, in-game George's Coney Counter. The mural is a landmark now, and the street walks past it every day.";
    return multiplayer?base+"\n"+second+": \"Same wall next time. It is not going anywhere.\"":base+"\n(The mural is not going anywhere.)";
   }
  }
 }
};
inline bool validTotalityWall(const TotalityWall& m) {
 if(!std::isfinite(m.x) || !std::isfinite(m.z) || std::abs(m.x)>7.f || std::abs(m.z)>9.28f) return false;
 if(m.interactionsThisVisit<0 || m.interactionsThisVisit>100000 || m.totalInteractions<0 || m.totalInteractions>100000) return false;
 if(m.lastVisit<-1 || m.lastVisit>100000) return false;
 if(m.activePlayer<-1 || m.activePlayer>11) return false;
 if(m.step<0 || m.step>=TotalityWall::stepCount() || m.dialogueTicks<0) return false;
 return true;
}
inline std::string saveTotalityWall(const TotalityWall& m) {
 const auto payload=std::to_string(m.x)+" "+std::to_string(m.z)+" "+std::to_string(m.interactionsThisVisit)+" "+std::to_string(m.totalInteractions)+" "+std::to_string(m.sequenceComplete?1:0)+" "+std::to_string(m.lastVisit);
 return "RTTOTALITY 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadTotalityWall(const std::string& text,TotalityWall& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTTOTALITY" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 TotalityWall m; int seq{-1};
 if(!(s>>m.x>>m.z>>m.interactionsThisVisit>>m.totalInteractions>>seq>>m.lastVisit)) return false;
 if(seq<0 || seq>1) return false;
 m.sequenceComplete=seq==1;
 s>>std::ws; if(!s.eof() || !validTotalityWall(m)) return false;
 destination=m; return true;
}
} // namespace ramen
