// American Antiquarian Society tests (Historical Worcester M14).
#include "../gameplay/antiquarian_society.h"
#include "../gameplay/historical_landmarks.h"
#include <cstdlib>
#include <iostream>
#include <string>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"antiquarian-society assertion failed: "<<message<<"\n"; std::exit(1); } }
bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
}
int main() {
 using namespace ramen;
 AntiquarianSociety m;
 require(m.x==kAntiquarianX && m.z==kAntiquarianZ,"the hall is examined from Norwich Street's north-center (0,-2)");
 require(AntiquarianSociety::stepCount()==5,"five hall beats, one per press");
 require(validAntiquarianSociety(m),"the default hall state is valid");
 // The beats are the 1812 founding, Thomas's gift and the fleet, the three homes, the 1910 hall, the four-million-item collection.
 require(contains(AntiquarianSociety::hallBeat(0),"1812"),"beat 0 is the 1812 founding by Isaiah Thomas");
 require(contains(AntiquarianSociety::hallBeat(1),"8,000"),"beat 1 is Thomas's 8,000 books");
 require(contains(AntiquarianSociety::hallBeat(2),"1820"),"beat 2 is the 1820 first hall");
 require(contains(AntiquarianSociety::hallBeat(3),"185 Salisbury"),"beat 3 is Antiquarian Hall at 185 Salisbury Street");
 require(contains(AntiquarianSociety::hallBeat(4),"Four million"),"beat 4 is the four-million-item collection");
 // Fact check: every beat is a verified registry fact.
 const auto* hall=historicalLandmarkById("antiquarian_society");
 require(hall!=nullptr,"the registry holds the American Antiquarian Society");
 require(std::string(hall->realName)=="American Antiquarian Society","the registry names the Society");
 require(hall->verification==HistoricalVerification::SourceVerified,"the hall facts are source-verified");
 require(contains(hall->fact,"October 24, 1812") && contains(hall->fact,"Isaiah Thomas"),"the registry fact carries the October 24, 1812 founding by Isaiah Thomas");
 require(contains(hall->fact,"third") && contains(hall->fact,"first national"),"the registry fact carries the third society in America, first national in scope");
 require(contains(hall->fact,"8,000 books") && contains(hall->fact,"$20,000"),"the registry fact carries the 8,000 books and the $20,000 endowment");
 require(contains(hall->fact,"British fleet") && contains(hall->fact,"War of 1812"),"the registry fact carries the British fleet and the War of 1812");
 require(contains(hall->fact,"1820") && contains(hall->fact,"1853"),"the registry fact carries the 1820 and 1853 halls");
 require(contains(hall->fact,"185 Salisbury Street") && contains(hall->fact,"1910"),"the registry fact carries 185 Salisbury Street and the 1910 hall");
 require(contains(hall->fact,"Winslow") && contains(hall->fact,"Georgian Revival"),"the registry fact carries Winslow, Bigelow & Wadsworth and Georgian Revival");
 require(contains(hall->fact,"Stephen Salisbury") && contains(hall->fact,"$200,000"),"the registry fact carries Stephen Salisbury and the $200,000 bequest");
 require(contains(hall->fact,"National Historic Landmark"),"the registry fact carries the National Historic Landmark designation");
 require(contains(hall->fact,"four million") && contains(hall->fact,"1876"),"the registry fact carries the four million items printed through 1876");
 require(contains(hall->fact,"before 1821"),"the registry fact carries more than half of all books before 1821");
 require(contains(hall->fact,"Esther Howland"),"the registry fact carries the Howland valentine collection");
 require(contains(hall->fact,"National Humanities Medal"),"the registry fact carries the National Humanities Medal");
 require(contains(hall->realLocation,"185 Salisbury Street"),"the registry places the hall at 185 Salisbury Street");
 require(!landmarkExemptFromRamenRule("antiquarian_society"),"the hall is not exempt from the ramen rule");
 // nearHall: radius 2 around the hall, players 0-3 only.
 std::array<WorldWalker,12> walkers{};
 walkers[0]={0.f,-2.f}; require(m.nearHall(walkers,0),"standing at the hall is near it");
 walkers[0]={-2.f,-2.f}; require(m.nearHall(walkers,0),"two units west is still near it");
 walkers[0]={2.f,-2.f}; require(m.nearHall(walkers,0),"two units east is still near it");
 walkers[0]={0.f,0.f}; require(m.nearHall(walkers,0),"two units south is still near it");
 walkers[0]={0.f,-4.f}; require(m.nearHall(walkers,0),"two units north is still near it");
 walkers[0]={2.1f,-2.f}; require(!m.nearHall(walkers,0),"past two units east is not near it");
 walkers[0]={0.f,1.f}; require(!m.nearHall(walkers,0),"three units south is not near it");
 walkers[0]={6.5f,0.f}; require(!m.nearHall(walkers,0),"the east gate is not near the hall examine");
 require(!m.nearHall(walkers,12),"player 12 does not exist");
 // The examine sequence walks the beats in order across a visit.
 require(m.interact(0,1,1),"the first hall press starts");
 require(m.step==0 && m.interactionsThisVisit==1 && m.totalInteractions==1,"the first press is beat 0");
 require(contains(m.text(1),"1812") && contains(m.text(1),"Isaiah Thomas"),"beat 0 text names the 1812 founding by Isaiah Thomas");
 require(!m.interact(1,1,1),"a second press cannot start while one is active");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(!m.active,"the interaction clears after 240 ticks");
 require(m.interact(0,1,1) && m.step==1,"the second press is beat 1");
 require(contains(m.text(1),"8,000") && contains(m.text(1),"British fleet"),"beat 1 text names the 8,000 books and the British fleet");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(1,1,3) && m.step==2,"the third press is beat 2");
 require(contains(m.text(3),"PLAYER 2"),"beat 2 in multiplayer carries the companion line");
 require(contains(m.text(3),"third home"),"beat 2 multiplayer text names the third home");
 require(contains(m.text(2),"1820"),"beat 2 solo text names 1820");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(0,1,1) && m.step==3,"the fourth press is beat 3");
 require(contains(m.text(1),"185 Salisbury") && contains(m.text(1),"1910"),"beat 3 text names 185 Salisbury Street and 1910");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(0,1,1) && m.step==4,"the fifth press is beat 4");
 require(m.sequenceComplete,"the fifth press completes the sequence");
 require(contains(m.text(1),"four million"),"beat 4 text names the four million items");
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
 AntiquarianSociety bad=m; bad.x=99.f; require(!validAntiquarianSociety(bad),"an out-of-bounds hall position is rejected");
 bad=m; bad.interactionsThisVisit=-1; require(!validAntiquarianSociety(bad),"a negative interaction count is rejected");
 bad=m; bad.step=5; require(!validAntiquarianSociety(bad),"a step past the sequence is rejected");
 bad=m; bad.activePlayer=12; require(!validAntiquarianSociety(bad),"an impossible active player is rejected");
 // Save/load round-trips and rejects corruption.
 const auto saved=saveAntiquarianSociety(m);
 require(saved.rfind("RTANTIQUARIAN 1 ",0)==0,"the record carries the RTANTIQUARIAN 1 magic");
 AntiquarianSociety restored;
 require(loadAntiquarianSociety(saved,restored),"the record restores");
 require(restored.x==m.x && restored.z==m.z && restored.interactionsThisVisit==m.interactionsThisVisit && restored.totalInteractions==m.totalInteractions && restored.sequenceComplete==m.sequenceComplete && restored.lastVisit==m.lastVisit,"the restored state matches");
 require(!restored.active,"a mid-interaction save loads inactive");
 std::string tampered=saved; tampered[tampered.size()-1]='9';
 require(!loadAntiquarianSociety(tampered,restored),"a tampered payload is rejected");
 require(!loadAntiquarianSociety("RTANTIQUARIAN 2 0\n0",restored),"a wrong-version record is rejected");
 require(!loadAntiquarianSociety("RTBANCROFT 1 0\n0",restored),"the Bancroft Tower record's magic is rejected");
 require(!loadAntiquarianSociety("RTANTIQUARIAN 1 0",restored),"a record without a payload is rejected");
 std::cout<<"antiquarian-society checks="<<checks<<" PASS; 5 hall beats, registry-tied, RTANTIQUARIAN 1 round-trip\n";
 return 0;
}
