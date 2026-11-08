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
 std::array<WorldWalker,4> walkers{};
 walkers[0]={-5.f,-2.f}; require(m.nearDiner(walkers,0),"standing at the diner is near it");
 walkers[0]={-3.f,-2.f}; require(m.nearDiner(walkers,0),"two units east is still near it");
 walkers[0]={-2.9f,-2.f}; require(!m.nearDiner(walkers,0),"past two units is not near it");
 walkers[0]={5.f,-2.f}; require(!m.nearDiner(walkers,0),"Hurricane Betty's side is not near the diner");
 require(!m.nearDiner(walkers,4),"player 4 does not exist");
 // The interior sequence walks the beats in order across a visit.
 require(m.interact(0,1,1),"the first interior press starts");
 require(m.step==0 && m.interactionsThisVisit==1 && m.totalInteractions==1,"the first press is beat 0");
 require(contains(m.text(1),"counter"),"beat 0 text names the counter");
 require(!contains(m.text(1),"National Register"),"beat 0 makes no historical claim");
 require(!m.interact(1,1,1),"a second press cannot start while one is active");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(!m.active,"the interaction clears after 240 ticks");
 require(m.interact(0,1,1) && m.step==1,"the second press is beat 1");
 require(contains(m.text(1),"#812"),"beat 1 text names the house bowl #812");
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
 bad=m; bad.activePlayer=4; require(!validMissRamenInterior(bad),"an impossible active player is rejected");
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
 std::cout<<"miss-ramen-interior checks="<<checks<<" PASS; 5 interior beats, entry gate in Session, RTMISSIN 1 round-trip\n";
 return 0;
}
