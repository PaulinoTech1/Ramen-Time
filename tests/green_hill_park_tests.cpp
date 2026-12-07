// Green Hill Park tests (Historical Worcester M14).
#include "../gameplay/green_hill_park.h"
#include "../gameplay/historical_landmarks.h"
#include <cstdlib>
#include <iostream>
#include <string>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"green-hill-park assertion failed: "<<message<<"\n"; std::exit(1); } }
bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
}
int main() {
 using namespace ramen;
 GreenHillPark m;
 require(m.x==kGreenHillParkX && m.z==kGreenHillParkZ,"the park is examined from the Market's center-east (2,0)");
 require(GreenHillPark::stepCount()==5,"five park beats, one per press");
 require(validGreenHillPark(m),"the default park state is valid");
 // The beats are the largest park, the 1754 estate, Andrew Green and Central Park, the 1905 purchase, the pond and shelter.
 require(contains(GreenHillPark::parkBeat(0),"almost 500"),"beat 0 is the almost-500-acre largest park");
 require(contains(GreenHillPark::parkBeat(1),"1754"),"beat 1 is the 1754 Green family estate");
 require(contains(GreenHillPark::parkBeat(2),"1857"),"beat 2 is Andrew Green, Central Park Commissioner 1857");
 require(contains(GreenHillPark::parkBeat(3),"1905"),"beat 3 is the 1905 purchase");
 require(contains(GreenHillPark::parkBeat(4),"1910"),"beat 4 is the 1910-11 shelter");
 // Fact check: every beat is a verified registry fact.
 const auto* park=historicalLandmarkById("green_hill_park");
 require(park!=nullptr,"the registry holds Green Hill Park");
 require(std::string(park->realName)=="Green Hill Park","the registry names the park");
 require(park->verification==HistoricalVerification::SourceVerified,"the park facts are source-verified");
 require(contains(park->fact,"largest") && contains(park->fact,"almost 500 acres"),"the registry fact carries the largest park at almost 500 acres");
 require(contains(park->fact,"1754") && contains(park->fact,"180 acres"),"the registry fact carries the 1754 purchase of about 180 acres");
 require(contains(park->fact,"Central Park") && contains(park->fact,"1857"),"the registry fact carries Andrew Green and Central Park 1857");
 require(contains(park->fact,"December 27, 1905") && contains(park->fact,"$104,900"),"the registry fact carries the December 27, 1905 purchase and the $104,900 price");
 require(contains(park->fact,"$50,000"),"the registry fact carries the family's $50,000 contribution");
 require(contains(park->fact,"Green Hill Pond") && contains(park->fact,"30-acre"),"the registry fact carries the 30-acre Green Hill Pond");
 require(contains(park->fact,"1910"),"the registry fact carries the 1910-11 shelter");
 require(contains(park->fact,"Vietnam Veterans"),"the registry fact carries the Vietnam Veterans' Memorial");
 require(!contains(park->fact,"549 acres"),"the registry deliberately does not assert the 549-acre estate figure as the park size");
 require(contains(park->realLocation,"Green Hill Park"),"the registry places the park in eastern Worcester");
 require(!landmarkExemptFromRamenRule("green_hill_park"),"the park is not exempt from the ramen rule");
 // nearPark: radius 2 around the park, players 0-3 only.
 std::array<WorldWalker,12> walkers{};
 walkers[0]={2.f,0.f}; require(m.nearPark(walkers,0),"standing at the park is near it");
 walkers[0]={0.f,0.f}; require(m.nearPark(walkers,0),"two units west is still near it");
 walkers[0]={4.f,0.f}; require(m.nearPark(walkers,0),"two units east is still near it");
 walkers[0]={2.f,-2.f}; require(m.nearPark(walkers,0),"two units north is still near it");
 walkers[0]={2.f,2.f}; require(m.nearPark(walkers,0),"two units south is still near it");
 walkers[0]={4.1f,0.f}; require(!m.nearPark(walkers,0),"past two units east is not near it");
 walkers[0]={0.f,2.f}; require(!m.nearPark(walkers,0),"the Smiley plaque spot is not near the park examine");
 walkers[0]={3.f,-2.f}; require(!m.nearPark(walkers,0),"Okafor's spot is not near the park examine");
 walkers[0]={5.f,0.f}; require(!m.nearPark(walkers,0),"Silas's spot is not near the park examine");
 walkers[0]={-5.f,-2.f}; require(!m.nearPark(walkers,0),"the Golden rematch spot is not near the park examine");
 require(!m.nearPark(walkers,12),"player 12 does not exist");
 // The examine sequence walks the beats in order across a visit.
 require(m.interact(0,1,1),"the first park press starts");
 require(m.step==0 && m.interactionsThisVisit==1 && m.totalInteractions==1,"the first press is beat 0");
 require(contains(m.text(1),"largest") && contains(m.text(1),"seven hills"),"beat 0 text names the largest park on one of the seven hills");
 require(!m.interact(1,1,1),"a second press cannot start while one is active");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(!m.active,"the interaction clears after 240 ticks");
 require(m.interact(0,1,1) && m.step==1,"the second press is beat 1");
 require(contains(m.text(1),"1754") && contains(m.text(1),"180 acres"),"beat 1 text names 1754 and the 180 acres");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(1,1,3) && m.step==2,"the third press is beat 2");
 require(contains(m.text(3),"PLAYER 2"),"beat 2 in multiplayer carries the companion line");
 require(contains(m.text(3),"Central Park"),"beat 2 multiplayer text names Central Park");
 require(contains(m.text(2),"1857"),"beat 2 solo text names 1857");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(0,1,1) && m.step==3,"the fourth press is beat 3");
 require(contains(m.text(1),"1905") && contains(m.text(1),"$104,900"),"beat 3 text names 1905 and the $104,900 price");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(0,1,1) && m.step==4,"the fifth press is beat 4");
 require(m.sequenceComplete,"the fifth press completes the sequence");
 require(contains(m.text(1),"Green Hill Pond"),"beat 4 text names Green Hill Pond");
 require(!contains(m.text(1),"COMPANION"),"beat 4 solo omits phantom companion line");
 require(contains(m.text(3),"PLAYER 2"),"beat 4 multiplayer carries the second player line");
 for(int i=0;i<240;i++) m.stepInteraction();
 // A sixth press in the same visit stays on the final beat.
 require(m.interact(0,1,1) && m.step==4,"a later press in the same visit repeats the final beat");
 for(int i=0;i<240;i++) m.stepInteraction();
 // A new visit restarts the sequence.
 require(m.interact(0,2,1) && m.step==0 && m.interactionsThisVisit==1,"a new visit restarts at beat 0");
 require(m.totalInteractions==7,"the total counts every press across visits");
 // Validation rejects bad state.
 GreenHillPark bad=m; bad.x=99.f; require(!validGreenHillPark(bad),"an out-of-bounds park position is rejected");
 bad=m; bad.interactionsThisVisit=-1; require(!validGreenHillPark(bad),"a negative interaction count is rejected");
 bad=m; bad.step=5; require(!validGreenHillPark(bad),"a step past the sequence is rejected");
 bad=m; bad.activePlayer=12; require(!validGreenHillPark(bad),"an impossible active player is rejected");
 // Save/load round-trips and rejects corruption.
 const auto saved=saveGreenHillPark(m);
 require(saved.rfind("RTGREENHILL 1 ",0)==0,"the record carries the RTGREENHILL 1 magic");
 GreenHillPark restored;
 require(loadGreenHillPark(saved,restored),"the record restores");
 require(restored.x==m.x && restored.z==m.z && restored.interactionsThisVisit==m.interactionsThisVisit && restored.totalInteractions==m.totalInteractions && restored.sequenceComplete==m.sequenceComplete && restored.lastVisit==m.lastVisit,"the restored state matches");
 require(!restored.active,"a mid-interaction save loads inactive");
 std::string tampered=saved; tampered[tampered.size()-1]='9';
 require(!loadGreenHillPark(tampered,restored),"a tampered payload is rejected");
 require(!loadGreenHillPark("RTGREENHILL 2 0\n0",restored),"a wrong-version record is rejected");
 require(!loadGreenHillPark("RTBANCROFT 1 0\n0",restored),"the Bancroft Tower record's magic is rejected");
 require(!loadGreenHillPark("RTGREENHILL 1 0",restored),"a record without a payload is rejected");
 std::cout<<"green-hill-park checks="<<checks<<" PASS; 5 park beats, registry-tied, RTGREENHILL 1 round-trip\n";
 return 0;
}
