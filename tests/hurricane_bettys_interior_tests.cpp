// Hurricane Betty's interior tests (Historical Worcester M5).
#include "../gameplay/hurricane_bettys_interior.h"
#include "../gameplay/historical_landmarks.h"
#include <cstdlib>
#include <iostream>
#include <string>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"hurricane-bettys-interior assertion failed: "<<message<<"\n"; std::exit(1); } }
bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
}
int main() {
 using namespace ramen;
 HurricaneBettysInterior m;
 require(m.x==kHurricaneBettysX && m.z==kHurricaneBettysZ,"the interior stands at the M2 Betty's spot (5,-2)");
 require(HurricaneBettysInterior::stepCount()==5,"five interior beats, one per press");
 require(validHurricaneBettysInterior(m),"the default interior state is valid");
 // The beats are the counter, the one-bowl board, a stool, the order, the empty bowl.
 require(contains(HurricaneBettysInterior::interiorBeat(0),"counter"),"beat 0 is stepping inside to the counter");
 require(contains(HurricaneBettysInterior::interiorBeat(1),"one bowl"),"beat 1 is the one-bowl menu board");
 require(contains(HurricaneBettysInterior::interiorBeat(2),"stool"),"beat 2 is taking a stool");
 require(contains(HurricaneBettysInterior::interiorBeat(3),"one bowl"),"beat 3 is ordering the one bowl");
 require(contains(HurricaneBettysInterior::interiorBeat(4),"outside"),"beat 4 steps back outside");
 // Fact/fiction: the interior is game fiction, and the registry says so.
 // No interior line invents a dated historical claim about the real venue,
 // and the house bowl is deliberately not ramen.
 const auto* bettys=historicalLandmarkById("hurricane_bettys");
 require(bettys!=nullptr,"the registry still holds Hurricane Betty's");
 bool interiorListed=false;
 for(int c=0;c<bettys->fictionalChangeCount;c++) if(std::string(bettys->fictionalChanges[c]).find("interior")!=std::string::npos) interiorListed=true;
 require(interiorListed,"the registry lists the interior among the fictional changes");
 // nearBettys: radius 2 around the storefront, players 0-3 only.
 std::array<WorldWalker,12> walkers{};
 walkers[0]={5.f,-2.f}; require(m.nearBettys(walkers,0),"standing at the storefront is near it");
 walkers[0]={3.f,-2.f}; require(m.nearBettys(walkers,0),"two units west is still near it");
 walkers[0]={2.9f,-2.f}; require(!m.nearBettys(walkers,0),"past two units is not near it");
 walkers[0]={-5.f,-2.f}; require(!m.nearBettys(walkers,0),"Miss Ramen's side is not near Betty's");
 require(!m.nearBettys(walkers,12),"player 12 does not exist");
 // The interior sequence walks the beats in order across a visit.
 require(m.interact(0,1,1),"the first interior press starts");
 require(m.step==0 && m.interactionsThisVisit==1 && m.totalInteractions==1,"the first press is beat 0");
 require(contains(m.text(1),"counter"),"beat 0 text names the counter");
 require(contains(m.text(1),"Not one"),"beat 0 text names the absence of noodles");
 require(!contains(m.text(1),"National Register"),"beat 0 makes no historical claim");
 // Interiors depth 2026-12-09: a press during an active beat
 // advances immediately, Miss Ramen parity; the old refusal silently
 // refreshed the same beat. The 240-tick timeout remains the fallback
 // for a player who never presses.
 require(m.interact(1,1,1) && m.step==1,"a second press during an active beat advances to beat 1");
 require(contains(m.text(1),"not ramen"),"beat 1 text names the non-ramen bowl");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(!m.active,"the interaction clears after 240 ticks");
 require(m.interact(1,1,3) && m.step==2,"the next press after the timeout is beat 2");
 require(contains(m.text(3),"PLAYER 2"),"beat 2 in multiplayer carries the companion line");
 require(contains(m.text(3),"Stool"),"beat 2 text names the stool");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(0,1,1) && m.step==3,"the fourth press is beat 3");
 require(contains(m.text(1),"isn't ramen"),"beat 3 text orders the non-ramen bowl");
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
 HurricaneBettysInterior bad=m; bad.x=99.f; require(!validHurricaneBettysInterior(bad),"an out-of-bounds storefront position is rejected");
 bad=m; bad.interactionsThisVisit=-1; require(!validHurricaneBettysInterior(bad),"a negative interaction count is rejected");
 bad=m; bad.step=5; require(!validHurricaneBettysInterior(bad),"a step past the sequence is rejected");
 bad=m; bad.activePlayer=12; require(!validHurricaneBettysInterior(bad),"an impossible active player is rejected");
 // Save/load round-trips and rejects corruption.
 const auto saved=saveHurricaneBettysInterior(m);
 require(saved.rfind("RTBETTIN 1 ",0)==0,"the record carries the RTBETTIN 1 magic");
 HurricaneBettysInterior restored;
 require(loadHurricaneBettysInterior(saved,restored),"the record restores");
 require(restored.x==m.x && restored.z==m.z && restored.interactionsThisVisit==m.interactionsThisVisit && restored.totalInteractions==m.totalInteractions && restored.sequenceComplete==m.sequenceComplete && restored.lastVisit==m.lastVisit,"the restored state matches");
 require(!restored.active,"a mid-interaction save loads inactive");
 std::string tampered=saved; tampered[tampered.size()-1]='9';
 require(!loadHurricaneBettysInterior(tampered,restored),"a tampered payload is rejected");
 require(!loadHurricaneBettysInterior("RTBETTIN 2 0\n0",restored),"a wrong-version record is rejected");
 require(!loadHurricaneBettysInterior("RTMISSIN 1 0\n0",restored),"the diner interior record's magic is rejected");
 require(!loadHurricaneBettysInterior("RTBETTIN 1 0",restored),"a record without a payload is rejected");
 std::cout<<"hurricane-bettys-interior checks="<<checks<<" PASS; 5 interior beats, entry gate in Session, RTBETTIN 1 round-trip\n";
 return 0;
}
