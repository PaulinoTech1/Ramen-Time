// Worcester Common tests (Historical Worcester M9).
#include "../gameplay/worcester_common.h"
#include "../gameplay/historical_landmarks.h"
#include <cstdlib>
#include <iostream>
#include <string>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"worcester-common assertion failed: "<<message<<"\n"; std::exit(1); } }
bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
}
int main() {
 using namespace ramen;
 WorcesterCommon m;
 require(m.x==kWorcesterCommonX && m.z==kWorcesterCommonZ,"the Common is examined from the City Hall steps, west side north (-5,-2)");
 require(WorcesterCommon::stepCount()==5,"five Common beats, one per press");
 require(validWorcesterCommon(m),"the default Common state is valid");
 // The beats are the green, the brass star, City Hall, the Oval, the memorials.
 require(contains(WorcesterCommon::commonBeat(0),"1669"),"beat 0 is the 1669 green");
 require(contains(WorcesterCommon::commonBeat(1),"1776"),"beat 1 is the 1776 reading");
 require(contains(WorcesterCommon::commonBeat(2),"1896"),"beat 2 is City Hall, cornerstone 1896");
 require(contains(WorcesterCommon::commonBeat(3),"2012"),"beat 3 is the Oval, first skated 2012");
 require(contains(WorcesterCommon::commonBeat(4),"memorials"),"beat 4 is the war memorials");
 // Fact check: every beat is a verified registry fact.
 const auto* common=historicalLandmarkById("worcester_common");
 require(common!=nullptr,"the registry holds Worcester Common");
 require(std::string(common->realName)=="Worcester Common (City Hall Common)","the registry names the Common");
 require(common->verification==HistoricalVerification::SourceVerified,"the Common facts are source-verified");
 require(contains(common->fact,"1669") && contains(common->fact,"20 acres") && contains(common->fact,"4.4 acres"),"the registry fact carries the 1669 green, 20 acres then, 4.4 now");
 require(contains(common->fact,"July 14, 1776") && contains(common->fact,"Isaiah Thomas") && contains(common->fact,"first public reading in New England"),"the registry fact carries the brass-star reading");
 require(contains(common->fact,"1896") && contains(common->fact,"1719") && contains(common->fact,"1722"),"the registry fact carries City Hall 1896 and the 1719 meeting house");
 require(contains(common->fact,"12,000") && contains(common->fact,"November 30, 2012"),"the registry fact carries the Oval, 12,000 square feet, first skated November 30, 2012");
 require(contains(common->fact,"Soldiers' Memorial") && contains(common->fact,"1993"),"the registry fact carries the war memorials and the 1993 state monument");
 require(contains(common->realLocation,"Worcester Common"),"the registry places the Common downtown");
 require(!landmarkExemptFromRamenRule("worcester_common"),"the Common is not exempt from the ramen rule");
 // nearCommon: radius 2 around the City Hall steps, players 0-3 only.
 std::array<WorldWalker,12> walkers{};
 walkers[0]={-5.f,-2.f}; require(m.nearCommon(walkers,0),"standing at the steps is near the Common");
 walkers[0]={-3.f,-2.f}; require(m.nearCommon(walkers,0),"two units east is still near it");
 walkers[0]={-2.9f,-2.f}; require(!m.nearCommon(walkers,0),"past two units is not near it");
 walkers[0]={5.f,-2.f}; require(!m.nearCommon(walkers,0),"the Convergence circle side is not near the Common examine");
 walkers[0]={-5.f,2.f}; require(!m.nearCommon(walkers,0),"the truffle house side is not near the Common examine");
 walkers[0]={0.f,0.f}; require(!m.nearCommon(walkers,0),"Turtle Boy at the center is not near the Common examine");
 require(!m.nearCommon(walkers,12),"player 12 does not exist");
 // The examine sequence walks the beats in order across a visit.
 require(m.interact(0,1,1),"the first Common press starts");
 require(m.step==0 && m.interactionsThisVisit==1 && m.totalInteractions==1,"the first press is beat 0");
 require(contains(m.text(1),"1669"),"beat 0 text names 1669");
 require(!m.interact(1,1,1),"a second press cannot start while one is active");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(!m.active,"the interaction clears after 240 ticks");
 require(m.interact(0,1,1) && m.step==1,"the second press is beat 1");
 require(contains(m.text(1),"July 14, 1776") && contains(m.text(1),"Isaiah Thomas"),"beat 1 text names the brass-star reading");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(1,1,3) && m.step==2,"the third press is beat 2");
 require(contains(m.text(3),"PLAYER 2"),"beat 2 in multiplayer carries the companion line");
 require(contains(m.text(3),"1896"),"beat 2 text names City Hall 1896");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(0,1,1) && m.step==3,"the fourth press is beat 3");
 require(contains(m.text(1),"12,000") && contains(m.text(1),"November 30, 2012"),"beat 3 text names the Oval, 12,000 square feet, first skated November 30, 2012");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(0,1,1) && m.step==4,"the fifth press is beat 4");
 require(m.sequenceComplete,"the fifth press completes the sequence");
 require(contains(m.text(1),"war memorials"),"beat 4 text names the war memorials");
 require(contains(m.text(1),"1993"),"beat 4 text names the 1993 state monument");
 for(int i=0;i<240;i++) m.stepInteraction();
 // A sixth press in the same visit stays on the final beat.
 require(m.interact(0,1,1) && m.step==4,"a later press in the same visit repeats the final beat");
 for(int i=0;i<240;i++) m.stepInteraction();
 // A new visit restarts the sequence.
 require(m.interact(0,2,1) && m.step==0 && m.interactionsThisVisit==1,"a new visit restarts at beat 0");
 require(m.totalInteractions==7,"the total counts every press across visits");
 // Validation rejects bad state.
 WorcesterCommon bad=m; bad.x=99.f; require(!validWorcesterCommon(bad),"an out-of-bounds Common position is rejected");
 bad=m; bad.interactionsThisVisit=-1; require(!validWorcesterCommon(bad),"a negative interaction count is rejected");
 bad=m; bad.step=5; require(!validWorcesterCommon(bad),"a step past the sequence is rejected");
 bad=m; bad.activePlayer=12; require(!validWorcesterCommon(bad),"an impossible active player is rejected");
 // Save/load round-trips and rejects corruption.
 const auto saved=saveWorcesterCommon(m);
 require(saved.rfind("RTCOMMON 1 ",0)==0,"the record carries the RTCOMMON 1 magic");
 WorcesterCommon restored;
 require(loadWorcesterCommon(saved,restored),"the record restores");
 require(restored.x==m.x && restored.z==m.z && restored.interactionsThisVisit==m.interactionsThisVisit && restored.totalInteractions==m.totalInteractions && restored.sequenceComplete==m.sequenceComplete && restored.lastVisit==m.lastVisit,"the restored state matches");
 require(!restored.active,"a mid-interaction save loads inactive");
 std::string tampered=saved; tampered[tampered.size()-1]='9';
 require(!loadWorcesterCommon(tampered,restored),"a tampered payload is rejected");
 require(!loadWorcesterCommon("RTCOMMON 2 0\n0",restored),"a wrong-version record is rejected");
 require(!loadWorcesterCommon("RTTOTALITY 1 0\n0",restored),"the wall record's magic is rejected");
 require(!loadWorcesterCommon("RTCOMMON 1 0",restored),"a record without a payload is rejected");
 std::cout<<"worcester-common checks="<<checks<<" PASS; 5 Common beats, registry-tied, RTCOMMON 1 round-trip\n";
 return 0;
}
