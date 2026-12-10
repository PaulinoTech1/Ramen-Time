// MECHANICS HALL (Historical Worcester M11). The 1857 concert hall,
// examined from Worcester Common's north-center-east, on the Main Street
// side of the Common next to City Hall. An environmental interaction,
// not an enemy, not a boss, not required for the campaign: Square near
// the hall examines it, one verified fact per press during a visit. No
// reward, no achievement, no quest. Every fact below is verified in the
// historical fact registry (gameplay/historical_landmarks.h, entry
// "mechanics_hall"): dedicated March 19, 1857, built by the Worcester
// County Mechanics Association (founded 1842), ground broken July 1855,
// cornerstone laid September 3, 1855; designed by Elbridge Boyden in
// Renaissance Revival style, its Great Hall on the third floor with
// acoustics so clear that speakers and music carried without any
// amplification, judged the nation's finest pre-Civil War concert hall;
// the Hook Organ, built in 1864 by E. & G.G. Hook of Boston, 52 stops
// and 3,504 pipes, the oldest unaltered four-keyboard organ in the
// Western Hemisphere still at its installation site; speakers from
// Charles Dickens to Susan B. Anthony and performers from Enrico Caruso
// to Ella Fitzgerald, and home to the Worcester Music Festival since
// 1859, the nation's oldest music festival; 321 Main Street, restored
// in 1977 and reopened December 4, 1977, listed on the National
// Register of Historic Places. Nothing here asserts a current operating
// status, and nothing invents a quotation or a date. The examine text
// describes verified facts only. The year of the National Register
// listing is deliberately not asserted: sources confirm the listing but
// the year was not verified for this run.
#pragma once
#include "world.h"
namespace ramen {
struct MechanicsHall {
 // The hall is examined from Worcester Common's north-center-east
 // (2,-2), on the Main Street side of the Common. Clearances: the 1850
 // convention marker (-2,-2) sits 4.0 away, outside the radius-2
 // trigger; the Burnside Fountain plaque (2,1) sits 3.0 away and the
 // fixed landmarks route before the eggs, so a press between them
 // examines the hall; Turtle Boy (0,0) sits 2.83 away and routes first
 // at the statue; the Convergence circle (5,-2) sits 3.0 away and
 // routes before the landmarks. The Common has no north gate: its
 // gates are west (-6.5,0), east (6.5,0), and south (0,9.28, Main
 // Street to Kelley Square). The nearest gate, east, sits 4.92 away,
 // well outside the radius-2 trigger, so no gate conflict exists;
 // Session still guards this branch with the M2 gate rule for
 // consistency with the other landmarks.
 float x{kMechanicsHallX},z{kMechanicsHallZ};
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
   case 0: return "dedicated March 19, 1857, built by the Mechanics Association";
   case 1: return "Elbridge Boyden, Renaissance Revival, the Great Hall on the third floor";
   case 2: return "the Hook Organ, 1864, 52 stops, 3,504 pipes";
   case 3: return "Dickens to Susan B. Anthony, Caruso to Ella Fitzgerald, the Music Festival";
   default: return "321 Main Street, restored 1977, National Register of Historic Places";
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
   case 0: return p+": \"Dedicated March 19, 1857. The Mechanics Association built it.\"\nMechanics Hall was dedicated on March 19, 1857. The Worcester County Mechanics Association, founded in 1842 to teach artisans the skills of the mills, broke ground in July 1855 and laid the cornerstone on September 3, 1855, with a parade led by the Boston Brass Band.";
   case 1: return p+": \"Elbridge Boyden. Renaissance Revival. The Great Hall is on the third floor.\"\nThe hall was designed by architect Elbridge Boyden in Renaissance Revival style. Its Great Hall sits on the third floor, and its acoustics are so clear that audiences heard speakers' voices and music distinctly without any amplification, which had not been invented yet. Architectural historians have judged it the nation's finest pre-Civil War concert hall.";
   case 2:
    if(multiplayer) return p+": \"The Hook Organ. 1864. Fifty-two stops, three thousand five hundred and four pipes.\"\n"+second+": \"Oldest unaltered four-keyboard organ in the Western Hemisphere, still where it was installed.\"";
    return p+": \"The Hook Organ. 1864. Fifty-two stops, three thousand five hundred and four pipes.\"\nThe Worcester Organ was built in 1864 by E. & G.G. Hook of Boston. It has 52 stops and 3,504 pipes, and it is the oldest unaltered four-keyboard organ in the Western Hemisphere still located at its installation site. It was the largest instrument the Hook company had made at the time.";
   case 3: return p+": \"Dickens spoke here. So did Susan B. Anthony. Caruso sang here.\"\nThe hall drew speakers from Charles Dickens to Susan B. Anthony, and its acoustics attracted performers from Enrico Caruso to Ella Fitzgerald, Yo-Yo Ma to Mel Torme. It has been home to the Worcester Music Festival since 1859, the oldest music festival in the nation.";
   default: {
    const std::string base=p+": \"321 Main Street. Restored in 1977. National Register of Historic Places.\"\nMechanics Hall stands at 321 Main Street. It fell into disuse, was once reduced to a roller skating rink, and narrowly escaped demolition before the Worcester County Mechanics Association restored it; it reopened in its full glory on December 4, 1977, and is listed on the National Register of Historic Places.";
    return multiplayer?base+"\n"+second+": \"Same hall next time. It has stood here since 1857.\"":base+"\n(The hall has stood on Main Street since 1857.)";
   }
  }
 }
};
inline bool validMechanicsHall(const MechanicsHall& m) {
 if(!std::isfinite(m.x) || !std::isfinite(m.z) || std::abs(m.x)>7.f || std::abs(m.z)>9.28f) return false;
 if(m.interactionsThisVisit<0 || m.interactionsThisVisit>100000 || m.totalInteractions<0 || m.totalInteractions>100000) return false;
 if(m.lastVisit<-1 || m.lastVisit>100000) return false;
 if(m.activePlayer<-1 || m.activePlayer>11) return false;
 if(m.step<0 || m.step>=MechanicsHall::stepCount() || m.dialogueTicks<0) return false;
 return true;
}
inline std::string saveMechanicsHall(const MechanicsHall& m) {
 const auto payload=std::to_string(m.x)+" "+std::to_string(m.z)+" "+std::to_string(m.interactionsThisVisit)+" "+std::to_string(m.totalInteractions)+" "+std::to_string(m.sequenceComplete?1:0)+" "+std::to_string(m.lastVisit);
 return "RTMECH 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadMechanicsHall(const std::string& text,MechanicsHall& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTMECH" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 MechanicsHall m; int seq{-1};
 if(!(s>>m.x>>m.z>>m.interactionsThisVisit>>m.totalInteractions>>seq>>m.lastVisit)) return false;
 if(seq<0 || seq>1) return false;
 m.sequenceComplete=seq==1;
 s>>std::ws; if(!s.eof() || !validMechanicsHall(m)) return false;
 destination=m; return true;
}
} // namespace ramen
