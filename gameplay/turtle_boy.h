#pragma once
#include "world.h"
namespace ramen {
// TURTLE BOY (Burnside Fountain, Worcester Common). A small bronze statue of
// a boy and a turtle above a fountain. An environmental interaction, not an
// enemy, not a boss, not required for the campaign, and deliberately mundane:
// the joke is that an ordinary monument generates an unreasonable amount of
// discussion. No reward, no achievement, no hidden supernatural encounter.
struct TurtleBoy {
 // The statue stands at the center of the Common.
 float x{},z{};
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
 // The escalating sequence, one step per examine during a visit.
 static int stepCount() { return 5; }
 bool nearStatue(const std::array<WorldWalker,12>& walkers,unsigned player) const {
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
 // present player supplies the annoyed companion line at step 3.
 std::string text(unsigned presence) const {
  if(!active) return "";
  const std::string p="PLAYER "+std::to_string(activePlayer+1);
  const bool multiplayer=(presence&~ (1u<<static_cast<unsigned>(activePlayer)))!=0;
  const std::string second=companionLabel(presence,activePlayer);
  switch(step) {
   case 0: return p+": \"Wow, nice turtle.\"\n(The statue remains motionless.)";
   case 1: return p+": \"Still a pretty nice turtle.\"\n(A nearby pedestrian glances at the player.)";
   case 2: return p+": \"Do you think the turtle likes ramen?\"\nPEDESTRIAN: \"It's a statue.\"";
   case 3:
    if(multiplayer) return p+": \"Yeah, but what does the turtle think?\"\n"+second+": \"Can we please go eat ramen?\"";
    return p+": \"Yeah, but what does the turtle think?\"\nPEDESTRIAN: \"Why do you keep asking about the turtle?\"";
   default:
    if(multiplayer) return p+": \"I just think it's a really nice turtle.\"\n"+second+": \"We've been standing here talking about a turtle for five minutes.\"\n"+p+": \"Yeah its ramen time let's leave.\"";
    return p+": \"I just think it's a really nice turtle.\"\n(Five minutes admiring a bronze turtle is plenty.)\n"+p+": \"Yeah, it's ramen time.\"";
  }
 }
 // Ambient detail: nearby NPCs occasionally notice the statue. Pure flavor,
 // no interaction, no reward.
 static const char* ambientLine(int index) {
  switch(index%4) {
   case 0: return "A nearby pedestrian takes a picture of Turtle Boy.";
   case 1: return "A local historian explains the fountain's history to no one in particular.";
   case 2: return "An eccentric researcher discusses the sculpture's artistic symbolism.";
   default: return "A pedestrian walks past Turtle Boy without looking up.";
  }
 }
};
inline bool validTurtleBoy(const TurtleBoy& t) {
 if(!std::isfinite(t.x) || !std::isfinite(t.z) || std::abs(t.x)>7.f || std::abs(t.z)>9.28f) return false;
 if(t.interactionsThisVisit<0 || t.interactionsThisVisit>100000 || t.totalInteractions<0 || t.totalInteractions>100000) return false;
 if(t.lastVisit<-1 || t.lastVisit>100000) return false;
 if(t.activePlayer<-1 || t.activePlayer>11) return false;
 if(t.step<0 || t.step>=TurtleBoy::stepCount() || t.dialogueTicks<0) return false;
 return true;
}
inline std::string saveTurtleBoy(const TurtleBoy& t) {
 const auto payload=std::to_string(t.x)+" "+std::to_string(t.z)+" "+std::to_string(t.interactionsThisVisit)+" "+std::to_string(t.totalInteractions)+" "+std::to_string(t.sequenceComplete?1:0)+" "+std::to_string(t.lastVisit);
 return "RTTURTLE 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadTurtleBoy(const std::string& text,TurtleBoy& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTTURTLE" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 TurtleBoy t; int seq{-1};
 if(!(s>>t.x>>t.z>>t.interactionsThisVisit>>t.totalInteractions>>seq>>t.lastVisit)) return false;
 if(seq<0 || seq>1) return false;
 t.sequenceComplete=seq==1;
 s>>std::ws; if(!s.eof() || !validTurtleBoy(t)) return false;
 destination=t; return true;
}
}
