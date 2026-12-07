// Blackstone Canal tests (Historical Worcester M12).
#include "../gameplay/blackstone_canal.h"
#include "../gameplay/historical_landmarks.h"
#include <cstdlib>
#include <iostream>
#include <string>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"blackstone-canal assertion failed: "<<message<<"\n"; std::exit(1); } }
bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
}
int main() {
 using namespace ramen;
 BlackstoneCanal c;
 require(c.x==kBlackstoneCanalX && c.z==kBlackstoneCanalZ,"the canal is examined from the Harding Street trace on the Canal District's west side south (-5,2)");
 require(BlackstoneCanal::stepCount()==5,"five canal beats, one per press");
 require(validBlackstoneCanal(c),"the default canal state is valid");
 // The beats are the 1828 opening, the locks, the Worcester route, the working canal, the burial.
 require(contains(BlackstoneCanal::canalBeat(0),"1828"),"beat 0 is the October 7, 1828 opening");
 require(contains(BlackstoneCanal::canalBeat(1),"49"),"beat 1 is the 49 granite locks");
 require(contains(BlackstoneCanal::canalBeat(2),"Harding Street"),"beat 2 is the Thomas Street to Harding Street route");
 require(contains(BlackstoneCanal::canalBeat(3),"72-foot"),"beat 3 is the 72-foot barges");
 require(contains(BlackstoneCanal::canalBeat(4),"1890s"),"beat 4 is the 1890s arching-over");
 // Fact check: every beat is a verified registry fact. The canal was
 // already registered for the M7 marker; M12 extends that entry with the
 // opening, the engineers, the Worcester route, the working life, and
 // the burial, all verified by web search 2026-11-08.
 const auto* canal=historicalLandmarkById("blackstone_canal");
 require(canal!=nullptr,"the registry holds the Blackstone Canal");
 require(std::string(canal->realName)=="Blackstone Canal","the registry names the canal");
 require(canal->verification==HistoricalVerification::SourceVerified,"the canal facts are source-verified");
 require(contains(canal->fact,"October 7, 1828") && contains(canal->fact,"Lady Carrington"),"the registry fact carries the October 7, 1828 opening and the Lady Carrington");
 require(contains(canal->fact,"$750,000"),"the registry fact carries the $750,000 cost");
 require(contains(canal->fact,"49 granite locks") && contains(canal->fact,"451"),"the registry fact carries the 49 granite locks and the 451-foot rise");
 require(contains(canal->fact,"Benjamin Wright") && contains(canal->fact,"Holmes Hutchinson"),"the registry fact carries Benjamin Wright and Holmes Hutchinson");
 require(contains(canal->fact,"Thomas Street") && contains(canal->fact,"Harding Street") && contains(canal->fact,"Mill Brook") && contains(canal->fact,"The Island"),"the registry fact carries the Worcester route: Thomas Street, Harding Street, Mill Brook, The Island");
 require(contains(canal->fact,"two-day") && contains(canal->fact,"72-foot") && contains(canal->fact,"Irish immigrant"),"the registry fact carries the two-day trips, the 72-foot barges, and the Irish immigrant labor");
 require(contains(canal->fact,"last toll in 1848") && contains(canal->fact,"1890s") && contains(canal->fact,"beneath Harding Street"),"the registry fact carries the 1848 last toll, the 1890s arching-over, and the water still flowing beneath Harding Street");
 require(!contains(canal->fact,"currently operating") && !contains(canal->fact,"open now"),"the registry asserts no current operating status for the canal");
 require(contains(canal->realLocation,"Canal District"),"the registry places the canal in the Canal District");
 require(!landmarkExemptFromRamenRule("blackstone_canal"),"the canal is not exempt from the ramen rule");
 // nearCanal: radius 2 around the trace, players 0-3 only.
 std::array<WorldWalker,12> walkers{};
 walkers[0]={-5.f,2.f}; require(c.nearCanal(walkers,0),"standing at the trace is near it");
 walkers[0]={-7.f,2.f}; require(c.nearCanal(walkers,0),"two units west is still near it");
 walkers[0]={-5.f,0.f}; require(c.nearCanal(walkers,0),"two units north is still near it");
 walkers[0]={-7.1f,2.f}; require(!c.nearCanal(walkers,0),"past two units west is not near it");
 walkers[0]={-5.f,-2.f}; require(!c.nearCanal(walkers,0),"the broth lab is not near the canal examine");
 walkers[0]={3.f,2.f}; require(!c.nearCanal(walkers,0),"Vance is not near the canal examine");
 walkers[0]={0.f,2.f}; require(!c.nearCanal(walkers,0),"Priya is not near the canal examine");
 walkers[0]={0.f,-2.f}; require(!c.nearCanal(walkers,0),"the canal marker is not near the canal examine");
 walkers[0]={-6.5f,0.f}; require(!c.nearCanal(walkers,0),"the west gate is not near the canal examine");
 require(!c.nearCanal(walkers,12),"player 12 does not exist");
 // The examine sequence walks the beats in order across a visit.
 require(c.interact(0,1,1),"the first canal press starts");
 require(c.step==0 && c.interactionsThisVisit==1 && c.totalInteractions==1,"the first press is beat 0");
 require(contains(c.text(1),"October 7, 1828"),"beat 0 text names the October 7, 1828 opening");
 require(!c.interact(1,1,1),"a second press cannot start while one is active");
 for(int i=0;i<240;i++) c.stepInteraction();
 require(!c.active,"the interaction clears after 240 ticks");
 require(c.interact(0,1,1) && c.step==1,"the second press is beat 1");
 require(contains(c.text(1),"451") && contains(c.text(1),"Benjamin Wright"),"beat 1 text names the 451-foot rise and Benjamin Wright");
 for(int i=0;i<240;i++) c.stepInteraction();
 require(c.interact(1,1,3) && c.step==2,"the third press is beat 2");
 require(contains(c.text(3),"PLAYER 2"),"beat 2 in multiplayer carries the companion line");
 require(contains(c.text(3),"Harding Street"),"beat 2 text names Harding Street");
 for(int i=0;i<240;i++) c.stepInteraction();
 require(c.interact(0,1,1) && c.step==3,"the fourth press is beat 3");
 require(contains(c.text(1),"72-foot") && contains(c.text(1),"Irish immigrant"),"beat 3 text names the 72-foot barges and the Irish immigrant labor");
 for(int i=0;i<240;i++) c.stepInteraction();
 require(c.interact(0,1,1) && c.step==4,"the fifth press is beat 4");
 require(c.sequenceComplete,"the fifth press completes the sequence");
 require(contains(c.text(1),"1890s"),"beat 4 text names the 1890s arching-over");
 require(!contains(c.text(1),"COMPANION"),"beat 4 solo omits phantom companion line");
 require(contains(c.text(3),"PLAYER 2"),"beat 4 multiplayer carries the second player line");
 require(contains(c.text(1),"no open waterway"),"beat 4 text says there is no open waterway anymore");
 for(int i=0;i<240;i++) c.stepInteraction();
 // A sixth press in the same visit stays on the final beat.
 require(c.interact(0,1,1) && c.step==4,"a later press in the same visit repeats the final beat");
 for(int i=0;i<240;i++) c.stepInteraction();
 // A new visit restarts the sequence.
 require(c.interact(0,2,1) && c.step==0 && c.interactionsThisVisit==1,"a new visit restarts at beat 0");
 require(c.totalInteractions==7,"the total counts every press across visits");
 // Validation rejects bad state.
 BlackstoneCanal bad=c; bad.x=99.f; require(!validBlackstoneCanal(bad),"an out-of-bounds canal position is rejected");
 bad=c; bad.interactionsThisVisit=-1; require(!validBlackstoneCanal(bad),"a negative interaction count is rejected");
 bad=c; bad.step=5; require(!validBlackstoneCanal(bad),"a step past the sequence is rejected");
 bad=c; bad.activePlayer=12; require(!validBlackstoneCanal(bad),"an impossible active player is rejected");
 // Save/load round-trips and rejects corruption.
 const auto saved=saveBlackstoneCanal(c);
 require(saved.rfind("RTBLACKSTONE 1 ",0)==0,"the record carries the RTBLACKSTONE 1 magic");
 BlackstoneCanal restored;
 require(loadBlackstoneCanal(saved,restored),"the record restores");
 require(restored.x==c.x && restored.z==c.z && restored.interactionsThisVisit==c.interactionsThisVisit && restored.totalInteractions==c.totalInteractions && restored.sequenceComplete==c.sequenceComplete && restored.lastVisit==c.lastVisit,"the restored state matches");
 require(!restored.active,"a mid-interaction save loads inactive");
 std::string tampered=saved; tampered[tampered.size()-1]='9';
 require(!loadBlackstoneCanal(tampered,restored),"a tampered payload is rejected");
 require(!loadBlackstoneCanal("RTBLACKSTONE 2 0\n0",restored),"a wrong-version record is rejected");
 require(!loadBlackstoneCanal("RTMECH 1 0\n0",restored),"the Mechanics Hall record's magic is rejected");
 require(!loadBlackstoneCanal("RTBLACKSTONE 1 0",restored),"a record without a payload is rejected");
 std::cout<<"blackstone-canal checks="<<checks<<" PASS; 5 canal beats, registry-tied, RTBLACKSTONE 1 round-trip\n";
 return 0;
}
