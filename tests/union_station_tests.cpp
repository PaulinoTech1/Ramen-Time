// Union Station tests (Historical Worcester M10).
#include "../gameplay/union_station.h"
#include "../gameplay/historical_landmarks.h"
#include <cstdlib>
#include <iostream>
#include <string>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"union-station assertion failed: "<<message<<"\n"; std::exit(1); } }
bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
}
int main() {
 using namespace ramen;
 UnionStation m;
 require(m.x==kUnionStationX && m.z==kUnionStationZ,"the station is examined from Portland Street's east side north (5,-2)");
 require(UnionStation::stepCount()==5,"five station beats, one per press");
 require(validUnionStation(m),"the default station state is valid");
 // The beats are the 1911 opening, Watson & Huckel, the towers, the restoration, the Grand Hall.
 require(contains(UnionStation::stationBeat(0),"1911"),"beat 0 is the June 4, 1911 opening");
 require(contains(UnionStation::stationBeat(1),"Watson"),"beat 1 is Watson & Huckel");
 require(contains(UnionStation::stationBeat(2),"1926"),"beat 2 is the towers, removed 1926");
 require(contains(UnionStation::stationBeat(3),"2000"),"beat 3 is the July 2000 reopening");
 require(contains(UnionStation::stationBeat(4),"Grand Hall"),"beat 4 is the Grand Hall");
 // Fact check: every beat is a verified registry fact.
 const auto* station=historicalLandmarkById("union_station");
 require(station!=nullptr,"the registry holds Union Station");
 require(std::string(station->realName)=="Union Station","the registry names the station");
 require(station->verification==HistoricalVerification::SourceVerified,"the station facts are source-verified");
 require(contains(station->fact,"June 4, 1911") && contains(station->fact,"212-foot clock tower"),"the registry fact carries the 1911 opening and the 1875 station's 212-foot clock tower");
 require(contains(station->fact,"Watson & Huckel") && contains(station->fact,"French Renaissance Revival") && contains(station->fact,"Boston and Albany Railroad"),"the registry fact carries Watson & Huckel, French Renaissance Revival, and the Boston and Albany Railroad");
 require(contains(station->fact,"175-foot towers") && contains(station->fact,"1926") && contains(station->fact,"fiberglass"),"the registry fact carries the 175-foot towers, removed 1926, rebuilt in fiberglass");
 require(contains(station->fact,"1980") && contains(station->fact,"$32 million") && contains(station->fact,"July 2000"),"the registry fact carries the 1980 listing, the $32 million restoration, and the July 2000 reopening");
 require(contains(station->fact,"stained-glass ceiling") && contains(station->fact,"most beautiful building in Massachusetts"),"the registry fact carries the Grand Hall and the most-beautiful-building claim");
 require(contains(station->realLocation,"Washington Square"),"the registry places the station on Washington Square");
 require(!landmarkExemptFromRamenRule("union_station"),"the station is not exempt from the ramen rule");
 // nearStation: radius 2 around the station, players 0-3 only.
 std::array<WorldWalker,12> walkers{};
 walkers[0]={5.f,-2.f}; require(m.nearStation(walkers,0),"standing at the station is near it");
 walkers[0]={3.f,-2.f}; require(m.nearStation(walkers,0),"two units west is still near it");
 walkers[0]={2.9f,-2.f}; require(!m.nearStation(walkers,0),"past two units is not near it");
 walkers[0]={-5.f,2.f}; require(!m.nearStation(walkers,0),"the ledger office side is not near the station examine");
 walkers[0]={5.f,2.f}; require(!m.nearStation(walkers,0),"the south side is not near the station examine");
 walkers[0]={0.f,0.f}; require(!m.nearStation(walkers,0),"the street center is not near the station examine");
 require(!m.nearStation(walkers,12),"player 12 does not exist");
 // The examine sequence walks the beats in order across a visit.
 require(m.interact(0,1,1),"the first station press starts");
 require(m.step==0 && m.interactionsThisVisit==1 && m.totalInteractions==1,"the first press is beat 0");
 require(contains(m.text(1),"June 4, 1911"),"beat 0 text names the June 4, 1911 opening");
 require(!m.interact(1,1,1),"a second press cannot start while one is active");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(!m.active,"the interaction clears after 240 ticks");
 require(m.interact(0,1,1) && m.step==1,"the second press is beat 1");
 require(contains(m.text(1),"Watson") && contains(m.text(1),"French Renaissance"),"beat 1 text names Watson & Huckel and the French Renaissance style");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(1,1,3) && m.step==2,"the third press is beat 2");
 require(contains(m.text(3),"PLAYER 2"),"beat 2 in multiplayer carries the companion line");
 require(contains(m.text(3),"1926"),"beat 2 text names 1926");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(0,1,1) && m.step==3,"the fourth press is beat 3");
 require(contains(m.text(1),"1980") && contains(m.text(1),"July 2000"),"beat 3 text names the 1980 listing and the July 2000 reopening");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(0,1,1) && m.step==4,"the fifth press is beat 4");
 require(m.sequenceComplete,"the fifth press completes the sequence");
 require(contains(m.text(1),"Grand Hall"),"beat 4 text names the Grand Hall");
 require(contains(m.text(1),"most beautiful building in Massachusetts"),"beat 4 text names the most-beautiful-building claim");
 for(int i=0;i<240;i++) m.stepInteraction();
 // A sixth press in the same visit stays on the final beat.
 require(m.interact(0,1,1) && m.step==4,"a later press in the same visit repeats the final beat");
 for(int i=0;i<240;i++) m.stepInteraction();
 // A new visit restarts the sequence.
 require(m.interact(0,2,1) && m.step==0 && m.interactionsThisVisit==1,"a new visit restarts at beat 0");
 require(m.totalInteractions==7,"the total counts every press across visits");
 // Validation rejects bad state.
 UnionStation bad=m; bad.x=99.f; require(!validUnionStation(bad),"an out-of-bounds station position is rejected");
 bad=m; bad.interactionsThisVisit=-1; require(!validUnionStation(bad),"a negative interaction count is rejected");
 bad=m; bad.step=5; require(!validUnionStation(bad),"a step past the sequence is rejected");
 bad=m; bad.activePlayer=12; require(!validUnionStation(bad),"an impossible active player is rejected");
 // Save/load round-trips and rejects corruption.
 const auto saved=saveUnionStation(m);
 require(saved.rfind("RTUNION 1 ",0)==0,"the record carries the RTUNION 1 magic");
 UnionStation restored;
 require(loadUnionStation(saved,restored),"the record restores");
 require(restored.x==m.x && restored.z==m.z && restored.interactionsThisVisit==m.interactionsThisVisit && restored.totalInteractions==m.totalInteractions && restored.sequenceComplete==m.sequenceComplete && restored.lastVisit==m.lastVisit,"the restored state matches");
 require(!restored.active,"a mid-interaction save loads inactive");
 std::string tampered=saved; tampered[tampered.size()-1]='9';
 require(!loadUnionStation(tampered,restored),"a tampered payload is rejected");
 require(!loadUnionStation("RTUNION 2 0\n0",restored),"a wrong-version record is rejected");
 require(!loadUnionStation("RTCOMMON 1 0\n0",restored),"the Common record's magic is rejected");
 require(!loadUnionStation("RTUNION 1 0",restored),"a record without a payload is rejected");
 std::cout<<"union-station checks="<<checks<<" PASS; 5 station beats, registry-tied, RTUNION 1 round-trip\n";
 return 0;
}
