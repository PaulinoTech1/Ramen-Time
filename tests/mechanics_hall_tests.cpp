// Mechanics Hall tests (Historical Worcester M11).
#include "../gameplay/mechanics_hall.h"
#include "../gameplay/historical_landmarks.h"
#include <cstdlib>
#include <iostream>
#include <string>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"mechanics-hall assertion failed: "<<message<<"\n"; std::exit(1); } }
bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
}
int main() {
 using namespace ramen;
 MechanicsHall m;
 require(m.x==kMechanicsHallX && m.z==kMechanicsHallZ,"the hall is examined from Worcester Common's north-center-east (2,-2)");
 require(MechanicsHall::stepCount()==5,"five hall beats, one per press");
 require(validMechanicsHall(m),"the default hall state is valid");
 // The beats are the 1857 dedication, Boyden, the Hook Organ, the speakers and festival, 321 Main Street.
 require(contains(MechanicsHall::hallBeat(0),"1857"),"beat 0 is the March 19, 1857 dedication");
 require(contains(MechanicsHall::hallBeat(1),"Boyden"),"beat 1 is Elbridge Boyden");
 require(contains(MechanicsHall::hallBeat(2),"1864"),"beat 2 is the 1864 Hook Organ");
 require(contains(MechanicsHall::hallBeat(3),"Dickens"),"beat 3 is Dickens to Susan B. Anthony");
 require(contains(MechanicsHall::hallBeat(4),"321 Main Street"),"beat 4 is 321 Main Street");
 // Fact check: every beat is a verified registry fact.
 const auto* hall=historicalLandmarkById("mechanics_hall");
 require(hall!=nullptr,"the registry holds Mechanics Hall");
 require(std::string(hall->realName)=="Mechanics Hall","the registry names the hall");
 require(hall->verification==HistoricalVerification::SourceVerified,"the hall facts are source-verified");
 require(contains(hall->fact,"March 19, 1857") && contains(hall->fact,"1842"),"the registry fact carries the March 19, 1857 dedication and the 1842 Association");
 require(contains(hall->fact,"Elbridge Boyden") && contains(hall->fact,"Renaissance Revival") && contains(hall->fact,"third floor"),"the registry fact carries Boyden, Renaissance Revival, and the third-floor Great Hall");
 require(contains(hall->fact,"52 stops") && contains(hall->fact,"3,504 pipes") && contains(hall->fact,"1864"),"the registry fact carries the 1864 Hook Organ, 52 stops, 3,504 pipes");
 require(contains(hall->fact,"Charles Dickens") && contains(hall->fact,"Susan B. Anthony") && contains(hall->fact,"Enrico Caruso") && contains(hall->fact,"Ella Fitzgerald"),"the registry fact carries Dickens, Susan B. Anthony, Caruso, and Ella Fitzgerald");
 require(contains(hall->fact,"Worcester Music Festival") && contains(hall->fact,"1859"),"the registry fact carries the Worcester Music Festival since 1859");
 require(contains(hall->fact,"321 Main Street") && contains(hall->fact,"1977") && contains(hall->fact,"National Register of Historic Places"),"the registry fact carries 321 Main Street, the 1977 restoration, and the National Register listing");
 require(!contains(hall->fact,"1972") && !contains(hall->fact,"1973"),"the registry deliberately does not assert a National Register listing year");
 require(contains(hall->realLocation,"321 Main Street"),"the registry places the hall at 321 Main Street");
 require(!landmarkExemptFromRamenRule("mechanics_hall"),"the hall is not exempt from the ramen rule");
 // nearHall: radius 2 around the hall, players 0-3 only.
 std::array<WorldWalker,12> walkers{};
 walkers[0]={2.f,-2.f}; require(m.nearHall(walkers,0),"standing at the hall is near it");
 walkers[0]={0.f,-2.f}; require(m.nearHall(walkers,0),"two units west is still near it");
 walkers[0]={4.f,-2.f}; require(m.nearHall(walkers,0),"two units east is still near it");
 walkers[0]={-0.1f,-2.f}; require(!m.nearHall(walkers,0),"past two units west is not near it");
 walkers[0]={-2.f,-2.f}; require(!m.nearHall(walkers,0),"the convention marker spot is not near the hall examine");
 walkers[0]={2.f,1.f}; require(!m.nearHall(walkers,0),"the Burnside plaque spot is not near the hall examine");
 walkers[0]={0.f,0.f}; require(!m.nearHall(walkers,0),"Turtle Boy is not near the hall examine");
 walkers[0]={5.f,-2.f}; require(!m.nearHall(walkers,0),"the Convergence circle is not near the hall examine");
 require(!m.nearHall(walkers,12),"player 12 does not exist");
 // The examine sequence walks the beats in order across a visit.
 require(m.interact(0,1,1),"the first hall press starts");
 require(m.step==0 && m.interactionsThisVisit==1 && m.totalInteractions==1,"the first press is beat 0");
 require(contains(m.text(1),"March 19, 1857"),"beat 0 text names the March 19, 1857 dedication");
 require(!m.interact(1,1,1),"a second press cannot start while one is active");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(!m.active,"the interaction clears after 240 ticks");
 require(m.interact(0,1,1) && m.step==1,"the second press is beat 1");
 require(contains(m.text(1),"Boyden") && contains(m.text(1),"Renaissance"),"beat 1 text names Boyden and the Renaissance style");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(1,1,3) && m.step==2,"the third press is beat 2");
 require(contains(m.text(3),"PLAYER 2"),"beat 2 in multiplayer carries the companion line");
 require(contains(m.text(3),"1864"),"beat 2 text names 1864");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(0,1,1) && m.step==3,"the fourth press is beat 3");
 require(contains(m.text(1),"Dickens") && contains(m.text(1),"Susan B. Anthony"),"beat 3 text names Dickens and Susan B. Anthony");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(0,1,1) && m.step==4,"the fifth press is beat 4");
 require(m.sequenceComplete,"the fifth press completes the sequence");
 require(contains(m.text(1),"321 Main Street"),"beat 4 text names 321 Main Street");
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
 MechanicsHall bad=m; bad.x=99.f; require(!validMechanicsHall(bad),"an out-of-bounds hall position is rejected");
 bad=m; bad.interactionsThisVisit=-1; require(!validMechanicsHall(bad),"a negative interaction count is rejected");
 bad=m; bad.step=5; require(!validMechanicsHall(bad),"a step past the sequence is rejected");
 bad=m; bad.activePlayer=12; require(!validMechanicsHall(bad),"an impossible active player is rejected");
 // Save/load round-trips and rejects corruption.
 const auto saved=saveMechanicsHall(m);
 require(saved.rfind("RTMECH 1 ",0)==0,"the record carries the RTMECH 1 magic");
 MechanicsHall restored;
 require(loadMechanicsHall(saved,restored),"the record restores");
 require(restored.x==m.x && restored.z==m.z && restored.interactionsThisVisit==m.interactionsThisVisit && restored.totalInteractions==m.totalInteractions && restored.sequenceComplete==m.sequenceComplete && restored.lastVisit==m.lastVisit,"the restored state matches");
 require(!restored.active,"a mid-interaction save loads inactive");
 std::string tampered=saved; tampered[tampered.size()-1]='9';
 require(!loadMechanicsHall(tampered,restored),"a tampered payload is rejected");
 require(!loadMechanicsHall("RTMECH 2 0\n0",restored),"a wrong-version record is rejected");
 require(!loadMechanicsHall("RTUNION 1 0\n0",restored),"the Union Station record's magic is rejected");
 require(!loadMechanicsHall("RTMECH 1 0",restored),"a record without a payload is rejected");
 std::cout<<"mechanics-hall checks="<<checks<<" PASS; 5 hall beats, registry-tied, RTMECH 1 round-trip\n";
 return 0;
}
