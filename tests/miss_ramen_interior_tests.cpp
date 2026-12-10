// Miss Ramen interior tests (Historical Worcester M4).
#include "../gameplay/miss_ramen_interior.h"
#include "../gameplay/historical_landmarks.h"
#include <cstdlib>
#include <iostream>
#include <string>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"miss-ramen-interior assertion failed: "<<message<<"\n"; std::exit(1); } }
bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
std::array<ramen::Input,12> missIdle() { std::array<ramen::Input,12> in{}; for(auto& i:in) i.connected=true; return in; }
}
int main() {
 using namespace ramen;
 MissRamenInterior m;
 require(m.x==kMissRamenX && m.z==kMissRamenZ,"the interior stands at the M2 diner spot (-5,-2)");
 require(MissRamenInterior::stepCount()==5,"five interior beats, one per press");
 require(validMissRamenInterior(m),"the default interior state is valid");
 // The beats are the counter, the menu, a stool, the order, the empty bowl.
 require(contains(MissRamenInterior::interiorBeat(0),"counter"),"beat 0 is stepping inside to the counter");
 require(contains(MissRamenInterior::interiorBeat(1),"menu"),"beat 1 is the menu board");
 require(contains(MissRamenInterior::interiorBeat(2),"stool"),"beat 2 is taking a stool");
 require(contains(MissRamenInterior::interiorBeat(3),"house bowl"),"beat 3 is ordering the house bowl");
 require(contains(MissRamenInterior::interiorBeat(4),"outside"),"beat 4 steps back outside");
 // Fact/fiction: the interior is game fiction, and the registry says so.
 // No interior line invents a dated historical claim about the real diner.
 const auto* diner=historicalLandmarkById("miss_worcester_diner");
 require(diner!=nullptr,"the registry still holds the diner");
 bool interiorListed=false;
 for(int c=0;c<diner->fictionalChangeCount;c++) if(std::string(diner->fictionalChanges[c]).find("interior")!=std::string::npos) interiorListed=true;
 require(interiorListed,"the registry lists the interior among the fictional changes");
 // nearDiner: radius 2 around the diner, players 0-3 only.
 std::array<WorldWalker,12> walkers{};
 walkers[0]={-5.f,-2.f}; require(m.nearDiner(walkers,0),"standing at the diner is near it");
 walkers[0]={-3.f,-2.f}; require(m.nearDiner(walkers,0),"two units east is still near it");
 walkers[0]={-2.9f,-2.f}; require(!m.nearDiner(walkers,0),"past two units is not near it");
 walkers[0]={5.f,-2.f}; require(!m.nearDiner(walkers,0),"Hurricane Betty's side is not near the diner");
 require(!m.nearDiner(walkers,12),"player 12 does not exist");
 // The interior sequence walks the beats in order across a visit.
 require(m.interact(0,1,1),"the first interior press starts");
 require(m.step==0 && m.interactionsThisVisit==1 && m.totalInteractions==1,"the first press is beat 0");
 require(contains(m.text(1),"counter"),"beat 0 text names the counter");
 require(!contains(m.text(1),"National Register"),"beat 0 makes no historical claim");
 // A press during an active beat advances immediately (no forced 4 s wait).
 require(m.interact(1,1,3) && m.step==1 && m.interactionsThisVisit==2 && m.totalInteractions==2,"a press during an active beat advances to the next beat");
 require(contains(m.text(1),"#812"),"beat 1 text names the house bowl #812");
 // The 240-tick timeout still clears a beat the player never advances.
 for(int i=0;i<240;i++) m.stepInteraction();
 require(!m.active,"the interaction clears after 240 ticks");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(1,1,3) && m.step==2,"the third press is beat 2");
 require(contains(m.text(3),"PLAYER 2"),"beat 2 in multiplayer carries the companion line");
 require(contains(m.text(3),"Stool"),"beat 2 text names the stool");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(0,1,1) && m.step==3,"the fourth press is beat 3");
 require(contains(m.text(1),"One #812"),"beat 3 text orders the house bowl");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(0,1,1) && m.step==4,"the fifth press is beat 4");
 require(m.sequenceComplete,"the fifth press completes the sequence");
 require(contains(m.text(1),"empty"),"beat 4 text names the empty bowl");
 require(contains(m.text(1),"next visit"),"the final beat points at the next visit, not a new area");
 for(int i=0;i<240;i++) m.stepInteraction();
 // A sixth press in the same visit stays on the final beat.
 require(m.interact(0,1,1) && m.step==4,"a later press in the same visit repeats the final beat");
 for(int i=0;i<240;i++) m.stepInteraction();
 // A new visit restarts the sequence.
 require(m.interact(0,2,1) && m.step==0 && m.interactionsThisVisit==1,"a new visit restarts at beat 0");
 require(m.totalInteractions==7,"the total counts every press across visits");
 // Validation rejects bad state.
 MissRamenInterior bad=m; bad.x=99.f; require(!validMissRamenInterior(bad),"an out-of-bounds diner position is rejected");
 bad=m; bad.interactionsThisVisit=-1; require(!validMissRamenInterior(bad),"a negative interaction count is rejected");
 bad=m; bad.step=5; require(!validMissRamenInterior(bad),"a step past the sequence is rejected");
 bad=m; bad.activePlayer=12; require(!validMissRamenInterior(bad),"an impossible active player is rejected");
 // Save/load round-trips and rejects corruption.
 const auto saved=saveMissRamenInterior(m);
 require(saved.rfind("RTMISSIN 1 ",0)==0,"the record carries the RTMISSIN 1 magic");
 MissRamenInterior restored;
 require(loadMissRamenInterior(saved,restored),"the record restores");
 require(restored.x==m.x && restored.z==m.z && restored.interactionsThisVisit==m.interactionsThisVisit && restored.totalInteractions==m.totalInteractions && restored.sequenceComplete==m.sequenceComplete && restored.lastVisit==m.lastVisit,"the restored state matches");
 require(!restored.active,"a mid-interaction save loads inactive");
 std::string tampered=saved; tampered[tampered.size()-1]='9';
 require(!loadMissRamenInterior(tampered,restored),"a tampered payload is rejected");
 require(!loadMissRamenInterior("RTMISSIN 2 0\n0",restored),"a wrong-version record is rejected");
 require(!loadMissRamenInterior("RTMISSRAMEN 1 0\n0",restored),"the exterior record's magic is rejected");
 require(!loadMissRamenInterior("RTMISSIN 1 0",restored),"a record without a payload is rejected");
 // --- Miss Ramen ordering (Day 2 task 8): a real 3-bowl menu ---
 require(kMissMenuCount==3,"three bowls on the Miss Ramen menu");
 require(std::string(kMissMenu[0].name)=="#812" && kMissMenu[0].cost==4 && kMissMenu[0].fullness==35,"the #812 is the house shoyu");
 require(std::string(kMissMenu[1].name)=="Showroom Special" && kMissMenu[1].cost==5,"the Showroom Special is the premium bowl");
 require(std::string(kMissMenu[2].name)=="Blue Pillar" && kMissMenu[2].cost==3,"the Blue Pillar is the lighter bowl");
 require(MissRamenInterior::missActionCount()==7 && MissRamenInterior::missLeaveAction()==6,"seven cursor actions: order 0-2, eat 3-5, leave 6");
 {
  MissRamenInterior ordM; Restaurant meal;
  require(ordM.beginOrder(0) && ordM.ordering && ordM.orderPlayer==0 && ordM.orderCursor==0,"beginOrder opens the menu");
  require(!ordM.beginOrder(1),"a second beginOrder fails while the menu is open");
  require(!ordM.beginOrder(12),"player 12 does not exist");
  const auto menu=ordM.orderText(meal,1);
  require(contains(menu,"MISS RAMEN") && contains(menu,"#812") && contains(menu,"Showroom Special") && contains(menu,"Blue Pillar"),"the menu lists all three bowls");
  require(contains(menu,"JUNE") && contains(menu,"4t") && contains(menu,"5t") && contains(menu,"3t"),"the menu names June and the ticket prices");
  // Order the #812: confirm on cursor 0 deducts tickets and fills the tray.
  auto in=missIdle();
  for(int t=0;t<25;t++) ordM.stepOrder(in,1,meal); // clear the release hold, pass the 20-tick min
  require(ordM.ordering,"the menu stays open while ordering");
  in[0].fire=true; ordM.stepOrder(in,1,meal); // order (edge)
  require(meal.diners[0].tickets==4 && meal.diners[0].missTray[0]==1 && meal.diners[0].missTrayCount()==1,"ordering the #812 costs 4 tickets and fills the tray");
  require(contains(ordM.lastOrderResult,"Ordered #812"),"the result names the ordered bowl");
  // A held confirm never repeats the purchase.
  for(int t=0;t<10;t++) ordM.stepOrder(in,1,meal);
  require(meal.diners[0].missTray[0]==1 && meal.diners[0].tickets==4,"a held confirm never repeats a purchase");
  in[0].fire=false; ordM.stepOrder(in,1,meal); // release
  // Navigate to the eat action (cursor 3) and eat the #812 for fullness.
  for(int n=0;n<3;n++) { in[0].z=1; ordM.stepOrder(in,1,meal); in[0].z=0; ordM.stepOrder(in,1,meal); }
  require(ordM.orderCursor==3,"three nav presses reach the eat action");
  in[0].fire=true; ordM.stepOrder(in,1,meal); in[0].fire=false; ordM.stepOrder(in,1,meal);
  require(meal.diners[0].missTray[0]==0 && meal.diners[0].fullness==75,"eating the #812 empties the tray and adds 35 fullness");
  require(contains(ordM.lastOrderResult,"Ate #812"),"the result names the eaten bowl");
  // Eating from an empty tray is refused.
  in[0].fire=true; ordM.stepOrder(in,1,meal); in[0].fire=false; ordM.stepOrder(in,1,meal);
  require(meal.diners[0].fullness==75 && contains(ordM.lastOrderResult,"No #812"),"eating from an empty tray is refused");
  // Leave via the cursor: nav to Leave (cursor 6) and confirm.
  for(int n=0;n<3;n++) { in[0].z=1; ordM.stepOrder(in,1,meal); in[0].z=0; ordM.stepOrder(in,1,meal); }
  require(ordM.orderCursor==6,"three more nav presses reach Leave");
  // Hat-up value (z=-1, what Java's MenuControls.vertical emits for
  // D-pad up) steps back and wraps: cursor 6 -> 5 -> ... -> 0 -> 6.
  in[0].z=-1; ordM.stepOrder(in,1,meal); in[0].z=0; ordM.stepOrder(in,1,meal);
  require(ordM.orderCursor==5,"a hat-up press steps the cursor back");
  for(int n=0;n<5;n++) { in[0].z=-1; ordM.stepOrder(in,1,meal); in[0].z=0; ordM.stepOrder(in,1,meal); }
  require(ordM.orderCursor==0,"five more hat-up presses reach the first action");
  in[0].z=-1; ordM.stepOrder(in,1,meal); in[0].z=0; ordM.stepOrder(in,1,meal);
  require(ordM.orderCursor==6,"hat-up wraps from the first action to Leave");
  in[0].fire=true; ordM.stepOrder(in,1,meal); in[0].fire=false; ordM.stepOrder(in,1,meal);
  require(!ordM.ordering,"confirming Leave closes the menu");
  require(ordM.orderText(meal,1).empty(),"the menu text clears when the menu closes");
  // Return: re-entering keeps the tray, tickets, and fullness.
  require(ordM.beginOrder(0) && ordM.ordering,"returning re-opens the menu");
  require(meal.diners[0].tickets==4 && meal.diners[0].fullness==75,"returning keeps tickets and fullness");
 }
 // Dodge leaves the diner (edge-triggered, 60-tick minimum).
 {
  MissRamenInterior dodgeM; Restaurant meal;
  require(dodgeM.beginOrder(0),"dodge test opens the menu");
  auto in=missIdle();
  for(int t=0;t<25;t++) dodgeM.stepOrder(in,1,meal);
  in[0].dodge=true; dodgeM.stepOrder(in,1,meal); in[0].dodge=false; dodgeM.stepOrder(in,1,meal);
  require(dodgeM.ordering,"dodge before 60 ticks does not close the menu");
  for(int t=0;t<40;t++) dodgeM.stepOrder(in,1,meal); // past 60 ticks
  in[0].dodge=true; dodgeM.stepOrder(in,1,meal); in[0].dodge=false;
  require(!dodgeM.ordering,"dodge after 60 ticks closes the menu");
 }
 // Ticket, tray, and fullness limits are enforced.
 {
  MissRamenInterior limitM; Restaurant meal;
  meal.diners[0].tickets=0;
  require(limitM.beginOrder(0),"limits test opens the menu");
  auto in=missIdle();
  for(int t=0;t<25;t++) limitM.stepOrder(in,1,meal);
  in[0].fire=true; limitM.stepOrder(in,1,meal); in[0].fire=false; limitM.stepOrder(in,1,meal);
  require(meal.diners[0].missTrayCount()==0 && contains(limitM.lastOrderResult,"Not enough"),"ordering with no tickets is refused");
  // A full tray refuses the order.
  meal.diners[0].tickets=99; meal.diners[0].tray={2,2,2,0,0}; // 6 Kuru Kuru items
  in[0].fire=true; limitM.stepOrder(in,1,meal); in[0].fire=false; limitM.stepOrder(in,1,meal);
  require(meal.diners[0].missTrayCount()==0 && contains(limitM.lastOrderResult,"tray is full"),"ordering with a full tray is refused");
  // Too full to eat: the bowl stays on the tray.
  meal.diners[0].tray={0,0,0,0,0}; meal.diners[0].missTray={0,0,1}; meal.diners[0].fullness=95;
  for(int n=0;n<5;n++) { in[0].z=1; limitM.stepOrder(in,1,meal); in[0].z=0; limitM.stepOrder(in,1,meal); }
  require(limitM.orderCursor==5,"five nav presses reach the Blue Pillar eat action");
  in[0].fire=true; limitM.stepOrder(in,1,meal); in[0].fire=false; limitM.stepOrder(in,1,meal);
  require(meal.diners[0].missTray[2]==1 && meal.diners[0].fullness==95 && contains(limitM.lastOrderResult,"Too full"),"too full to eat leaves the bowl on the tray");
 }
 // A mid-order save loads with the menu closed and the tray intact.
 {
  MissRamenInterior saveM; Restaurant meal;
  require(saveM.beginOrder(0),"save test opens the menu");
  const auto midSaved=saveMissRamenInterior(saveM);
  MissRamenInterior midRestored;
  require(loadMissRamenInterior(midSaved,midRestored) && !midRestored.ordering,"a mid-order save loads with the menu closed");
 }
 std::cout<<"miss-ramen-interior checks="<<checks<<" PASS; 5 interior beats, entry gate in Session, RTMISSIN 1 round-trip, 3-bowl ordering menu\n";
 return 0;
}
