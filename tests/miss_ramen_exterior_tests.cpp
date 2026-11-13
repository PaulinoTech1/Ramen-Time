// Miss Ramen exterior tests (Historical Worcester M3).
#include "../gameplay/miss_ramen_exterior.h"
#include "../gameplay/historical_landmarks.h"
#include <cstdlib>
#include <iostream>
#include <string>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"miss-ramen-exterior assertion failed: "<<message<<"\n"; std::exit(1); } }
bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
}
int main() {
 using namespace ramen;
 MissRamenExterior m;
 require(m.x==kMissRamenX && m.z==kMissRamenZ,"the exterior stands at the M2 diner spot (-5,-2)");
 require(MissRamenExterior::stepCount()==5,"five exterior features, one per examine");
 require(validMissRamenExterior(m),"the default exterior state is valid");
 // Every feature is a verified fact from the registry: no invented detail.
 require(contains(MissRamenExterior::exteriorFeature(0),"1948") && contains(MissRamenExterior::exteriorFeature(0),"812"),"step 0 names the 1948 Lunch Car #812");
 require(contains(MissRamenExterior::exteriorFeature(1),"blue pillar"),"step 1 is the blue pillar");
 require(contains(MissRamenExterior::exteriorFeature(2),"blue-and-white awning"),"step 2 is the striped blue-and-white awning");
 require(contains(MissRamenExterior::exteriorFeature(3),"Providence & Worcester") && contains(MissRamenExterior::exteriorFeature(3),"Railroad"),"step 3 is the elevated Providence & Worcester Railroad tracks");
 require(contains(MissRamenExterior::exteriorFeature(4),"National Register") && contains(MissRamenExterior::exteriorFeature(4),"2003"),"step 4 is the showroom history and the 2003 National Register listing");
 // The registry and the exterior agree on the diner.
 const auto* diner=historicalLandmarkById("miss_worcester_diner");
 require(diner!=nullptr && contains(diner->fact,"1948") && contains(diner->fact,"Worcester Lunch Car Company"),"the registry fact backs the exterior features");
 // nearDiner: radius 2 around the diner, players 0-3 only.
 std::array<WorldWalker,12> walkers{};
 walkers[0]={-5.f,-2.f}; require(m.nearDiner(walkers,0),"standing at the diner is near it");
 walkers[0]={-3.f,-2.f}; require(m.nearDiner(walkers,0),"two units east is still near it");
 walkers[0]={-2.9f,-2.f}; require(!m.nearDiner(walkers,0),"past two units is not near it");
 walkers[0]={5.f,-2.f}; require(!m.nearDiner(walkers,0),"Hurricane Betty's side is not near the diner");
 require(!m.nearDiner(walkers,12),"player 12 does not exist");
 // The examine sequence walks the features in order across a visit.
 require(m.interact(0,1,1),"the first examine starts");
 require(m.step==0 && m.interactionsThisVisit==1 && m.totalInteractions==1,"the first examine is step 0");
 require(contains(m.text(1),"1948"),"step 0 text names 1948");
 // A press during an active beat advances immediately (no forced 4 s wait).
 require(m.interact(1,1,1) && m.step==1 && m.interactionsThisVisit==2 && m.totalInteractions==2,"a press during an active beat advances to the next beat");
 require(contains(m.text(1),"blue pillar"),"step 1 text names the blue pillar");
 // The 240-tick timeout still clears a beat the player never advances.
 for(int i=0;i<240;i++) m.stepInteraction();
 require(!m.active,"the interaction clears after 240 ticks");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(1,1,3) && m.step==2,"the third examine is step 2");
 require(contains(m.text(3),"PLAYER 2"),"step 2 in multiplayer carries the companion line");
 require(contains(m.text(3),"awning"),"step 2 text names the awning");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(0,1,1) && m.step==3,"the fourth examine is step 3");
 require(contains(m.text(1),"railroad") || contains(m.text(1),"Railroad"),"step 3 text names the railroad");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(0,1,1) && m.step==4,"the fifth examine is step 4");
 require(m.sequenceComplete,"the fifth examine completes the sequence");
 require(contains(m.text(1),"National Register"),"step 4 text names the National Register listing");
 require(contains(m.text(1),"door stands open"),"the final step notes the open door");
 require(!contains(m.text(1),"Square to enter"),"the exterior never wires entry; the interior arrives in M4");
 for(int i=0;i<240;i++) m.stepInteraction();
 // A sixth examine in the same visit stays on the final step.
 require(m.interact(0,1,1) && m.step==4,"a later examine in the same visit repeats the final step");
 for(int i=0;i<240;i++) m.stepInteraction();
 // A new visit restarts the sequence.
 require(m.interact(0,2,1) && m.step==0 && m.interactionsThisVisit==1,"a new visit restarts at step 0");
 require(m.totalInteractions==7,"the total counts every examine across visits");
 // Validation rejects bad state.
 MissRamenExterior bad=m; bad.x=99.f; require(!validMissRamenExterior(bad),"an out-of-bounds diner position is rejected");
 bad=m; bad.interactionsThisVisit=-1; require(!validMissRamenExterior(bad),"a negative interaction count is rejected");
 bad=m; bad.step=5; require(!validMissRamenExterior(bad),"a step past the sequence is rejected");
 bad=m; bad.activePlayer=12; require(!validMissRamenExterior(bad),"an impossible active player is rejected");
 // Save/load round-trips and rejects corruption.
 const auto saved=saveMissRamenExterior(m);
 require(saved.rfind("RTMISSRAMEN 1 ",0)==0,"the record carries the RTMISSRAMEN 1 magic");
 MissRamenExterior restored;
 require(loadMissRamenExterior(saved,restored),"the record restores");
 require(restored.x==m.x && restored.z==m.z && restored.interactionsThisVisit==m.interactionsThisVisit && restored.totalInteractions==m.totalInteractions && restored.sequenceComplete==m.sequenceComplete && restored.lastVisit==m.lastVisit,"the restored state matches");
 require(!restored.active,"a mid-interaction save loads inactive");
 std::string tampered=saved; tampered[tampered.size()-1]='9';
 require(!loadMissRamenExterior(tampered,restored),"a tampered payload is rejected");
 require(!loadMissRamenExterior("RTMISSRAMEN 2 0\n0",restored),"a wrong-version record is rejected");
 require(!loadMissRamenExterior("RTTURTLE 1 0\n0",restored),"another record's magic is rejected");
 require(!loadMissRamenExterior("RTMISSRAMEN 1 0",restored),"a record without a payload is rejected");
 std::cout<<"miss-ramen-exterior checks="<<checks<<" PASS; 5 verified features, examine sequence, RTMISSRAMEN 1 round-trip; entry not wired (M4)\n";
 return 0;
}
