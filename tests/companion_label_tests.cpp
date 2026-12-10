// Feel Alive A29: the companion line in two-voice ambient dialogue names
// the actual second present player, never a hardcoded PLAYER 2. The shared
// helper (companionLabel) is tested exhaustively; four representative
// dialogue structs are driven end to end with non-adjacent presence masks
// (the old code named PLAYER 2 for all of them).
#include <iostream>
#include <string>
#include "../gameplay/players.h"
#include "../gameplay/turtle_boy.h"
#include "../gameplay/miss_ramen_interior.h"
#include "../gameplay/mechanics_hall.h"
#include "../gameplay/susano_choice.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
int main() {
 // --- The helper: exhaustive over initiators and presence shapes ---
 {
  for(int initiator=0;initiator<12;initiator++) {
   // Solo: no companion, whatever the mask shape.
   require(companionLabel(1u<<static_cast<unsigned>(initiator),initiator).empty(),"solo presence has no companion");
   require(companionLabel(0,initiator).empty(),"empty presence has no companion");
   // Every other slot, alone with the initiator, is named exactly.
   for(int other=0;other<12;other++) {
    if(other==initiator) continue;
    const unsigned mask=(1u<<static_cast<unsigned>(initiator))|(1u<<static_cast<unsigned>(other));
    require(companionLabel(mask,initiator)=="PLAYER "+std::to_string(other+1),"the other present player is named");
   }
   // Full roster: the lowest-index player other than the initiator.
   const int expected=initiator==0?1:0;
   require(companionLabel(4095u,initiator)=="PLAYER "+std::to_string(expected+1),"full roster names the lowest other slot");
   // The initiator need not be in the mask: the lowest present player wins.
   if(initiator!=4 && initiator!=7)
    require(companionLabel((1u<<4)|(1u<<7),initiator)=="PLAYER 5","an absent initiator still yields the lowest present player");
  }
  require(companionLabel((1u<<4)|(1u<<7),4)=="PLAYER 8","an initiator inside the mask is excluded");
  require(companionLabel((1u<<4)|(1u<<7),7)=="PLAYER 5","an initiator inside the mask is excluded, lowest other wins");
  // Degenerate initiator: -1 excludes nothing, so the lowest present wins.
  require(companionLabel((1u<<3)|(1u<<9),-1)=="PLAYER 4","initiator -1 names the lowest present player");
  require(companionLabel(0,-1).empty(),"initiator -1 with empty presence names nobody");
  // The old hardcode's exact failure: P1 + P5 present names P5, never P2.
  require(companionLabel((1u<<0)|(1u<<4),0)=="PLAYER 5","P1+P5 names PLAYER 5");
 }
 // --- Turtle Boy, step 3: initiator P1, second present P5 ---
 {
  TurtleBoy t;
  for(int i=0;i<3;i++) { require(t.interact(0,1,1),"examine advances"); for(int k=0;k<240;k++) t.stepInteraction(); }
  require(t.interact(0,1,1) && t.step==3,"the fourth examine is step 3");
  const auto text=t.text((1u<<0)|(1u<<4));
  require(contains(text,"PLAYER 5:"),"turtle companion names the second present player");
  require(!contains(text,"PLAYER 2"),"turtle companion never names the hardcoded slot");
  require(contains(text,"PLAYER 1:"),"the initiator keeps the PLAYER 1 label");
 }
 // --- Turtle Boy, initiator P5, second present P8 ---
 {
  TurtleBoy t;
  for(int i=0;i<3;i++) { require(t.interact(4,1,1),"examine advances"); for(int k=0;k<240;k++) t.stepInteraction(); }
  require(t.interact(4,1,1) && t.step==3,"the fourth examine is step 3");
  const auto text=t.text((1u<<4)|(1u<<7));
  require(contains(text,"PLAYER 8:"),"a later initiator still gets the true companion");
  require(contains(text,"PLAYER 5:"),"the initiator label follows the initiator");
 }
 // --- Miss Ramen interior, beat 2: initiator P2, second present P6 ---
 {
  MissRamenInterior m;
  require(m.interact(1,1,3),"the first interior press starts");
  require(m.interact(1,1,3) && m.step==1,"a press during an active beat advances");
  for(int i=0;i<240;i++) m.stepInteraction();
  require(m.interact(1,1,3) && m.step==2,"the third press is beat 2");
  const auto text=m.text((1u<<1)|(1u<<5));
  require(contains(text,"PLAYER 6: \"Take the next one"),"miss ramen companion names the second present player");
  require(!contains(text,"PLAYER 2: \"Take the next one"),"the companion line is not attributed to the hardcoded slot");
 }
 // --- Mechanics Hall, step 2: initiator P12, second present P1 ---
 {
  MechanicsHall m;
  for(int i=0;i<2;i++) { require(m.interact(11,1,1),"examine advances"); for(int k=0;k<240;k++) m.stepInteraction(); }
  require(m.interact(11,1,1) && m.step==2,"the third examine is step 2");
  const auto text=m.text((1u<<11)|(1u<<0));
  require(contains(text,"PLAYER 1:"),"the companion wraps to the lowest slot");
  require(contains(text,"PLAYER 12:"),"the initiator keeps the PLAYER 12 label");
  require(!contains(text,"PLAYER 2:"),"no hardcoded companion label appears");
 }
 // --- Susano choice: initiator P3, second present P11 ---
 {
  SusanoChoice c;
  require(c.offer(2),"the offer opens");
  const auto text=c.offerText((1u<<2)|(1u<<10));
  require(contains(text,"PLAYER 11:"),"susano companion names the second present player");
  require(!contains(text,"PLAYER 2"),"susano companion never names the hardcoded slot");
  require(contains(text,"PLAYER 3:"),"the offerer keeps the PLAYER 3 label");
 }
 // --- Solo behavior is unchanged: no companion line at all ---
 {
  TurtleBoy t;
  for(int i=0;i<3;i++) { require(t.interact(0,1,1),"examine advances"); for(int k=0;k<240;k++) t.stepInteraction(); }
  require(t.interact(0,1,1),"the fourth examine starts");
  const auto text=t.text(1u<<0);
  require(!contains(text,"PLAYER 2"),"solo turtle text has no companion label");
  require(contains(text,"PEDESTRIAN"),"solo turtle text keeps the pedestrian line");
 }
 std::cout<<"companion_label_tests: "<<checks<<" checks passed\n";
 return 0;
}
