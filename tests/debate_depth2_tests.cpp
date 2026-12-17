// Debate depth pass 2: the argument must be read, and backing out
// must be as clean as arguing. Support restates the argued position;
// Circle returns from Support to the positions (a mis-picked position
// no longer forces a deliberate collapse or an unwanted win) and
// defers from Position; a nav edge and a Confirm edge on the same
// tick move only, so nobody confirms a line that just scrolled under
// the cursor unread; the reward note names the Clear Table Shoyu and
// states that only the best reasoning earns it (two of the three
// sound arguments settle the debate with no reward) and that a sound
// argument is final.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/story_quests.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
static std::array<ramen::Input,12> inputWith(bool interact,float z=0.f,bool dodge=false,int slot=0) {
 std::array<ramen::Input,12> in{}; in[static_cast<std::size_t>(slot)].connected=true;
 in[static_cast<std::size_t>(slot)].interact=interact; in[static_cast<std::size_t>(slot)].z=z;
 in[static_cast<std::size_t>(slot)].dodge=dodge; return in;
}
int main() {
 using namespace ramen;
 const std::array<const char*,3> positions{{"POS-UNJUST","POS-REASON","POS-CHICKEN"}};
 // Support restates the argued position, for every position.
 for(int pos=0;pos<3;pos++) {
  Debate d; d.begin(); d.step(inputWith(false),1,7);
  for(int i=0;i<pos;i++) { d.step(inputWith(false,1.f),1,7); d.step(inputWith(false),1,7); }
  d.step(inputWith(true),1,7);
  require(d.stage==DebateStage::Support && d.position==pos,"support opens on the argued position");
  require(has(d.text(positions),positions[static_cast<std::size_t>(pos)]),"support text restates the argued position");
  require(has(d.text(positions),"Circle: back to positions"),"support footer names the back-out");
 }
 // Circle from Support returns to the positions, cursor on the argued
 // one, nothing recorded; the player can then argue a different
 // position and win with it in the same visit.
 {
  Debate d; d.begin(); d.step(inputWith(false),1,7);
  d.step(inputWith(false,1.f),1,7); d.step(inputWith(false),1,7);
  d.step(inputWith(true),1,7); // argue position 1
  d.step(inputWith(false),1,7);
  auto r=d.step(inputWith(false,0.f,true),1,7);
  require(r==DebateOutcome::Open && d.stage==DebateStage::Position && d.selection==1 && d.position==-1,"dodge in support returns to positions, cursor kept");
  d.step(inputWith(false),1,7);
  d.step(inputWith(false,-1.f),1,7); d.step(inputWith(false),1,7);
  require(d.selection==0,"nav after back-out moves from the kept cursor");
  d.step(inputWith(true),1,7); d.step(inputWith(false),1,7);
  d.step(inputWith(false,1.f),1,7); d.step(inputWith(false),1,7);
  d.step(inputWith(false,1.f),1,7); d.step(inputWith(false),1,7);
  r=d.step(inputWith(true),1,7);
  require(r==DebateOutcome::Resolved && d.position==0,"re-argued position resolves in the same visit");
 }
 // Circle from Position is the Not now deferral; Circle also
 // dismisses the collapse notice.
 {
  Debate d; d.begin(); d.step(inputWith(false),1,7);
  auto r=d.step(inputWith(false,0.f,true),1,7);
  require(r==DebateOutcome::Closed && !d.open() && d.closedAt==7 && d.position==-1,"dodge in position defers cleanly");
  Debate c; c.begin(); c.step(inputWith(false),1,7); c.step(inputWith(true),1,7); c.step(inputWith(false),1,7);
  r=c.step(inputWith(true),1,7);
  require(r==DebateOutcome::Collapsed,"wrong support still collapses");
  c.step(inputWith(false),1,7);
  r=c.step(inputWith(false,0.f,true),1,7);
  require(r==DebateOutcome::Closed && !c.open(),"dodge dismisses the collapse notice");
 }
 // Dodge wins over a same-tick Confirm in Support: no evidence is
 // presented by a mash artifact.
 {
  Debate d; d.begin(); d.step(inputWith(false),1,7); d.step(inputWith(true),1,7); d.step(inputWith(false),1,7);
  auto r=d.step(inputWith(true,0.f,true),1,7);
  require(r==DebateOutcome::Open && d.stage==DebateStage::Position,"dodge beats same-tick confirm in support");
 }
 // A nav edge and a Confirm edge on the same tick move only, in both
 // stages; a fresh press then confirms the line actually shown. The
 // nav may come from another player's stick while the host confirms.
 {
  Debate d; d.begin(); d.step(inputWith(false),1,7);
  auto r=d.step(inputWith(true,1.f),1,7);
  require(r==DebateOutcome::Open && d.stage==DebateStage::Position && d.selection==1,"nav+confirm same tick moves only at Position");
  d.step(inputWith(false),1,7);
  r=d.step(inputWith(true),1,7);
  require(d.stage==DebateStage::Support && d.position==1,"fresh confirm argues the shown position");
  d.step(inputWith(false),1,7);
  r=d.step(inputWith(true,1.f),1,7);
  require(r==DebateOutcome::Open && d.stage==DebateStage::Support && d.selection==1,"nav+confirm same tick moves only at Support");
  d.step(inputWith(false),1,7);
  // Host slot 0 confirms while slot 1 flicks the stick: still move only.
  // Slot 1 settles present first (depth 4: a joining player's held
  // stick does not move the cursor on the join tick).
  auto settle=inputWith(false); settle[1].connected=true;
  d.step(settle,3,7,0);
  auto both=inputWith(true); both[1].connected=true; both[1].z=1.f;
  r=d.step(both,3,7,0);
  require(r==DebateOutcome::Open && d.stage==DebateStage::Support && d.selection==2,"other player's nav blocks host confirm that tick");
 }
 // Backing out is any present player's, so an absent host slot never
 // traps the party in the modal.
 {
  Debate d; d.begin(); d.step(inputWith(false),1,7);
  // Slot 1 settles present first (depth 4: a joining player's Circle
  // is spent joining and does not defer unread).
  d.step(inputWith(false,0.f,false,1),2,7,0);
  auto r=d.step(inputWith(false,0.f,true,1),2,7,0);
  require(r==DebateOutcome::Closed && !d.open(),"non-host dodge defers when host cannot confirm");
 }
 // Mashing Confirm from the first frame still collapses: the
 // rewarded argument is not the default cursor path.
 {
  Debate d; d.begin();
  DebateOutcome r=DebateOutcome::Open;
  for(int i=0;i<12 && r==DebateOutcome::Open;i++) { r=d.step(inputWith(true),1,7); if(r==DebateOutcome::Open) d.step(inputWith(false),1,7); }
  require(r==DebateOutcome::Collapsed,"confirm mashing collapses, never resolves");
 }
 // The reward note names the reward, its condition, and finality,
 // before arguing; it does not claim every sound argument earns it.
 {
  QuestLog log; CampaignProgress progress;
  storySync(log,7,StoryTrigger::Counter);
  require(storyChoose(log,progress,7,0,7,false),"setup: Perfect Pressure resolved first");
  Debate d; d.begin();
  const std::string t=storyText(log,7,StoryTrigger::Counter,false,0,&d);
  require(has(t,"Clear Table Shoyu"),"reward named before arguing");
  require(has(t,"already on the table"),"reward condition stated honestly");
  require(has(t,"hold it in the courtyard to settle the debate."),"finality stated before arguing: holding the floor settles it (35ca6b2f dropped 'for good')");
  require(!has(t,"Only a sound argument earns the reward."),"no false sound-argument reward claim");
 }
 std::cout<<"debate_depth2 checks="<<checks<<" PASS\n"; return 0;
}
