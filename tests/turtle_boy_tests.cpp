// Turtle Boy (Worcester Common, Burnside Fountain): the examine prompt, the
// five-step escalating dialogue ending in the exact line "Yeah its ramen time
// let's leave.", multiplayer reactions, shared per-visit state, and RTTURTLE
// persistence. No reward, no boss, no achievement.
#include <iostream>
#include <string>
#include "../gameplay/turtle_boy.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static std::array<WorldWalker,12> walkersAt(float x,float z) {
 std::array<WorldWalker,12> w{};
 w[0]={x,z}; w[1]={x+0.5f,z};
 return w;
}
int main() {
 // --- Location and prompt ---
 {
  TurtleBoy t;
  require(t.x==0 && t.z==0,"Turtle Boy stands at the center of the Common");
  auto near=walkersAt(0.5f,0.5f);
  auto far=walkersAt(6.f,3.f);
  require(t.nearStatue(near,0),"a player beside the statue can examine it");
  require(!t.nearStatue(far,0),"a player across the Common cannot examine it");
  require(t.stepCount()==5,"the sequence has five steps");
 }
 // --- The escalating sequence, solo ---
 {
  TurtleBoy t; auto w=walkersAt(0.5f,0.5f);
  const char* expected[5]={"Wow, nice turtle.","Still a pretty nice turtle.","Do you think the turtle likes ramen?","Yeah, but what does the turtle think?","Yeah, it's ramen time."};
  for(int i=0;i<5;i++) {
   require(t.interact(0,1,1),"examine starts an interaction");
   const auto text=t.text(1);
   require(text.find(expected[i])!=std::string::npos,"step text matches");
   require(t.step==i,"the step matches the interaction count");
   // One active interaction at a time.
   require(!t.interact(0,1,1),"a second interact while active is refused");
   for(int k=0;k<240;k++) t.stepInteraction();
   require(!t.active,"the interaction ends after its dialogue ticks");
  }
  require(t.interactionsThisVisit==5 && t.totalInteractions==5,"five interactions counted this visit");
  require(t.sequenceComplete,"the full sequence is remembered as complete");
  // The fifth step carries the companion's irritation in multiplayer and the solo exit line alone.
  TurtleBoy t2; auto w2=walkersAt(0.5f,0.5f);
  for(int i=0;i<4;i++) { t2.interact(0,1,1); for(int k=0;k<240;k++) t2.stepInteraction(); }
  t2.interact(0,1,1);
  const auto lastSolo=t2.text(1);
  require(lastSolo.find("COMPANION") == std::string::npos,"solo fifth step has no phantom companion");
  require(lastSolo.find("Yeah, it's ramen time.")!=std::string::npos,"the solo exit line is preserved");
  const auto lastMulti=t2.text(3);
  require(lastMulti.find("We've been standing here talking about a turtle for five minutes.")!=std::string::npos,"the companion is visibly irritated at step five in multiplayer");
  require(lastMulti.find("Yeah its ramen time let's leave.")!=std::string::npos,"the exact exit line is preserved in multiplayer");
 }
 // --- A new visit resets the escalation (but the completion memory stays) ---
 {
  TurtleBoy t; auto w=walkersAt(0.5f,0.5f);
  for(int i=0;i<5;i++) { t.interact(0,1,1); for(int k=0;k<240;k++) t.stepInteraction(); }
  require(t.sequenceComplete,"sequence complete after five examines");
  require(t.interact(0,2,1),"a new visit allows examining again");
  require(t.step==0,"the sequence restarts at step one on a new visit");
  require(t.interactionsThisVisit==1,"the per-visit count reset");
  require(t.sequenceComplete,"the completion memory survives the new visit");
  require(t.totalInteractions==6,"the lifetime count keeps growing");
 }
 // --- Multiplayer: one interaction, Player 2 reacts ---
 {
  TurtleBoy t; auto w=walkersAt(0.5f,0.5f);
  for(int i=0;i<3;i++) { t.interact(0,1,3); for(int k=0;k<240;k++) t.stepInteraction(); }
  require(t.interact(0,1,3),"player 1 examines a fourth time with player 2 present");
  const auto text=t.text(3);
  require(text.find("Can we please go eat ramen?")!=std::string::npos,"player 2 asks to go eat ramen");
  require(text.find("Yeah, but what does the turtle think?")!=std::string::npos,"player 1 still asks about the turtle");
  // The shared state does not restart when a different controller interacts.
  for(int k=0;k<240;k++) t.stepInteraction();
  require(t.interact(1,1,3),"player 2 examines next");
  require(t.step==4,"the shared sequence continues from step five, it does not restart per player");
 }
 // --- Ambient lines exist and vary ---
 {
  bool saw[4]={};
  for(int i=0;i<4;i++) { const auto* l=TurtleBoy::ambientLine(i); require(l!=nullptr && *l,"ambient line exists"); saw[i]=std::string(l).find("Turtle Boy")!=std::string::npos || std::string(l).find("fountain")!=std::string::npos || std::string(l).find("pedestrian")!=std::string::npos || std::string(l).find("sculpture")!=std::string::npos; }
  require(saw[0] && saw[1] && saw[2] && saw[3],"all four ambient lines mention the statue, the fountain, a pedestrian, or the sculpture");
 }
 // --- Persistence: roundtrip, corruption, invalid ---
 {
  TurtleBoy t; auto w=walkersAt(0.5f,0.5f);
  for(int i=0;i<3;i++) { t.interact(0,1,1); for(int k=0;k<240;k++) t.stepInteraction(); }
  const auto saved=saveTurtleBoy(t);
  TurtleBoy restored;
  require(loadTurtleBoy(saved,restored) && saveTurtleBoy(restored)==saved,"RTTURTLE roundtrip is exact");
  require(restored.interactionsThisVisit==3 && restored.totalInteractions==3 && !restored.sequenceComplete,"restored counts and completion flag");
  require(!restored.active,"a save does not restore a mid-interaction state");
  auto bad=saved; bad[bad.size()-2]='8';
  TurtleBoy keep=restored;
  require(!loadTurtleBoy(bad,restored),"corrupt RTTURTLE rejected");
  require(saveTurtleBoy(restored)==saveTurtleBoy(keep),"rejected load preserves state");
  require(!loadTurtleBoy("",restored) && !loadTurtleBoy("RTTURTLE 2 0\n0",restored),"empty and wrong-version records rejected");
 }
 std::cout<<"turtle_boy checks="<<checks<<" PASS\n"; return 0;
}
