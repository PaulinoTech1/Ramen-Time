// Bancroft Tower tests (Historical Worcester M13).
#include "../gameplay/bancroft_tower.h"
#include "../gameplay/historical_landmarks.h"
#include <cstdlib>
#include <iostream>
#include <string>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"bancroft-tower assertion failed: "<<message<<"\n"; std::exit(1); } }
bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
}
int main() {
 using namespace ramen;
 BancroftTower m;
 require(m.x==kBancroftTowerX && m.z==kBancroftTowerZ,"the tower is examined from Worcester Common's west side center (-4,0)");
 require(BancroftTower::stepCount()==5,"five tower beats, one per press");
 require(validBancroftTower(m),"the default tower state is valid");
 // The beats are the 1900 plaque, Salisbury and Earle & Fisher, the 56-foot castle, Salisbury Park, the 1912 deed and 1980 listing.
 require(contains(BancroftTower::towerBeat(0),"1900"),"beat 0 is the 1900 plaque for George Bancroft");
 require(contains(BancroftTower::towerBeat(1),"Salisbury"),"beat 1 is Stephen Salisbury III");
 require(contains(BancroftTower::towerBeat(2),"56 feet"),"beat 2 is the 56-foot granite tower");
 require(contains(BancroftTower::towerBeat(3),"Prospect Hill"),"beat 3 is Salisbury Park atop Prospect Hill");
 require(contains(BancroftTower::towerBeat(4),"1912"),"beat 4 is the 1912 Parks Department deed");
 // Fact check: every beat is a verified registry fact.
 const auto* tower=historicalLandmarkById("bancroft_tower");
 require(tower!=nullptr,"the registry holds Bancroft Tower");
 require(std::string(tower->realName)=="Bancroft Tower","the registry names the tower");
 require(tower->verification==HistoricalVerification::SourceVerified,"the tower facts are source-verified");
 require(contains(tower->fact,"1900") && contains(tower->fact,"George Bancroft"),"the registry fact carries the 1900 memorial to George Bancroft");
 require(contains(tower->fact,"Stephen Salisbury III"),"the registry fact carries Stephen Salisbury III");
 require(contains(tower->fact,"Earle and Fisher") && contains(tower->fact,"$15,000"),"the registry fact carries Earle and Fisher and the $15,000 cost");
 require(contains(tower->fact,"56 feet"),"the registry fact carries the 56-foot height");
 require(contains(tower->fact,"Salisbury Park") && contains(tower->fact,"Prospect Hill"),"the registry fact carries Salisbury Park atop Prospect Hill");
 require(contains(tower->fact,"only one remaining"),"the registry fact carries the only-one-remaining of three towers");
 require(contains(tower->fact,"1912") && contains(tower->fact,"March 5, 1980"),"the registry fact carries the 1912 deed and the March 5, 1980 listing");
 require(contains(tower->fact,"Secretary of the Navy") && contains(tower->fact,"Naval Academy"),"the registry fact carries Bancroft as Secretary of the Navy and Naval Academy founder");
 require(!contains(tower->fact,"1905") && !contains(tower->fact,"1907"),"the registry deliberately does not assert Salisbury's death year");
 require(contains(tower->realLocation,"Salisbury Park"),"the registry places the tower in Salisbury Park");
 require(!landmarkExemptFromRamenRule("bancroft_tower"),"the tower is not exempt from the ramen rule");
 // nearTower: radius 2 around the tower, players 0-3 only.
 std::array<WorldWalker,12> walkers{};
 walkers[0]={-4.f,0.f}; require(m.nearTower(walkers,0),"standing at the tower is near it");
 walkers[0]={-2.f,0.f}; require(m.nearTower(walkers,0),"two units east is still near it");
 walkers[0]={-6.f,0.f}; require(m.nearTower(walkers,0),"two units west is still near it");
 walkers[0]={-4.f,-2.f}; require(m.nearTower(walkers,0),"two units north is still near it");
 walkers[0]={-4.f,2.f}; require(m.nearTower(walkers,0),"two units south is still near it");
 walkers[0]={-6.1f,0.f}; require(!m.nearTower(walkers,0),"past two units west is not near it");
 walkers[0]={-2.f,2.f}; require(!m.nearTower(walkers,0),"the Elm Park marker spot is not near the tower examine");
 walkers[0]={0.f,0.f}; require(!m.nearTower(walkers,0),"Turtle Boy is not near the tower examine");
 walkers[0]={-5.f,-2.f}; require(!m.nearTower(walkers,0),"the Common examine spot is not near the tower examine");
 walkers[0]={-5.f,2.f}; require(!m.nearTower(walkers,0),"the truffle house is not near the tower examine");
 require(!m.nearTower(walkers,12),"player 12 does not exist");
 // The examine sequence walks the beats in order across a visit.
 require(m.interact(0,1,1),"the first tower press starts");
 require(m.step==0 && m.interactionsThisVisit==1 && m.totalInteractions==1,"the first press is beat 0");
 require(contains(m.text(1),"1900") && contains(m.text(1),"George Bancroft"),"beat 0 text names the 1900 plaque for George Bancroft");
 require(!m.interact(1,1,1),"a second press cannot start while one is active");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(!m.active,"the interaction clears after 240 ticks");
 require(m.interact(0,1,1) && m.step==1,"the second press is beat 1");
 require(contains(m.text(1),"Salisbury") && contains(m.text(1),"$15,000"),"beat 1 text names Salisbury and the $15,000 cost");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(1,1,3) && m.step==2,"the third press is beat 2");
 require(contains(m.text(3),"PLAYER 2"),"beat 2 in multiplayer carries the companion line");
 require(contains(m.text(3),"Fifty-six"),"beat 2 multiplayer text names the fifty-six-foot height");
 require(contains(m.text(2),"56 feet"),"beat 2 solo text names the 56-foot height");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(0,1,1) && m.step==3,"the fourth press is beat 3");
 require(contains(m.text(1),"Prospect Hill") && contains(m.text(1),"only one"),"beat 3 text names Prospect Hill and the only one remaining");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(0,1,1) && m.step==4,"the fifth press is beat 4");
 require(m.sequenceComplete,"the fifth press completes the sequence");
 require(contains(m.text(1),"1912"),"beat 4 text names the 1912 deed");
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
 BancroftTower bad=m; bad.x=99.f; require(!validBancroftTower(bad),"an out-of-bounds tower position is rejected");
 bad=m; bad.interactionsThisVisit=-1; require(!validBancroftTower(bad),"a negative interaction count is rejected");
 bad=m; bad.step=5; require(!validBancroftTower(bad),"a step past the sequence is rejected");
 bad=m; bad.activePlayer=12; require(!validBancroftTower(bad),"an impossible active player is rejected");
 // Save/load round-trips and rejects corruption.
 const auto saved=saveBancroftTower(m);
 require(saved.rfind("RTBANCROFT 1 ",0)==0,"the record carries the RTBANCROFT 1 magic");
 BancroftTower restored;
 require(loadBancroftTower(saved,restored),"the record restores");
 require(restored.x==m.x && restored.z==m.z && restored.interactionsThisVisit==m.interactionsThisVisit && restored.totalInteractions==m.totalInteractions && restored.sequenceComplete==m.sequenceComplete && restored.lastVisit==m.lastVisit,"the restored state matches");
 require(!restored.active,"a mid-interaction save loads inactive");
 std::string tampered=saved; tampered[tampered.size()-1]='9';
 require(!loadBancroftTower(tampered,restored),"a tampered payload is rejected");
 require(!loadBancroftTower("RTBANCROFT 2 0\n0",restored),"a wrong-version record is rejected");
 require(!loadBancroftTower("RTMECH 1 0\n0",restored),"the Mechanics Hall record's magic is rejected");
 require(!loadBancroftTower("RTBANCROFT 1 0",restored),"a record without a payload is rejected");
 std::cout<<"bancroft-tower checks="<<checks<<" PASS; 5 tower beats, registry-tied, RTBANCROFT 1 round-trip\n";
 return 0;
}
