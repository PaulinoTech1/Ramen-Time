// Totality wall tests (Art of Worcester M3).
#include "../gameplay/totality_wall.h"
#include "../gameplay/public_art.h"
#include <cstdlib>
#include <iostream>
#include <string>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"totality-wall assertion failed: "<<message<<"\n"; std::exit(1); } }
bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
}
int main() {
 using namespace ramen;
 TotalityWall m;
 require(m.x==kTotalityWallX && m.z==kTotalityWallZ,"the wall stands on George's Coney Counter, center of Southbridge Street (0,-2)");
 require(TotalityWall::stepCount()==5,"five wall beats, one per press");
 require(validTotalityWall(m),"the default wall state is valid");
 // The beats are the faces, the surreal detail, the artists, the year and studio, the address.
 require(contains(TotalityWall::wallBeat(0),"geometric faces"),"beat 0 is the geometric faces");
 require(contains(TotalityWall::wallBeat(1),"surreal detail"),"beat 1 is the surreal detail");
 require(contains(TotalityWall::wallBeat(2),"Kai Griffiths"),"beat 2 names the artists");
 require(contains(TotalityWall::wallBeat(3),"Artifakt"),"beat 3 names the studio");
 require(contains(TotalityWall::wallBeat(4),"158 Southbridge"),"beat 4 names the address");
 // Fact check: every beat is a verified registry fact, and the registry
 // carries the wall as LICENSE_PENDING (a reference, not a reproduction).
 const auto* art=artworkById("totality_coney");
 require(art!=nullptr,"the registry still holds Totality");
 require(std::string(art->title)=="Totality","the registry title is Totality");
 require(art->artistCount==2 && std::string(art->artists[0])=="Kai Griffiths" && std::string(art->artists[1])=="Ryan Gardell","the registry names Kai Griffiths and Ryan Gardell");
 require(art->year==2017,"the registry dates the wall to 2017");
 require(art->assetStatus==ArtAssetStatus::LicensePending,"the wall is LICENSE_PENDING: reference, not reproduction");
 require(art->gameArea==AreaId::SouthbridgeStreet,"the wall is placed on Southbridge Street");
 require(art->interaction==ArtInteraction::Inspect,"the wall interaction is Inspect");
 require(contains(art->realLocation,"158 Southbridge"),"the registry address is 158 Southbridge Street");
 // nearWall: radius 2 around the wall, players 0-3 only.
 std::array<WorldWalker,12> walkers{};
 walkers[0]={0.f,-2.f}; require(m.nearWall(walkers,0),"standing at the wall is near it");
 walkers[0]={2.f,-2.f}; require(m.nearWall(walkers,0),"two units east is still near it");
 walkers[0]={2.1f,-2.f}; require(!m.nearWall(walkers,0),"past two units is not near it");
 walkers[0]={5.f,-2.f}; require(!m.nearWall(walkers,0),"Hurricane Betty's side is not near the wall");
 walkers[0]={-5.f,-2.f}; require(!m.nearWall(walkers,0),"Miss Ramen side is not near the wall");
 require(!m.nearWall(walkers,12),"player 12 does not exist");
 // The wall sequence walks the beats in order across a visit.
 require(m.interact(0,1,1),"the first wall press starts");
 require(m.step==0 && m.interactionsThisVisit==1 && m.totalInteractions==1,"the first press is beat 0");
 require(contains(m.text(1),"faces"),"beat 0 text names the faces");
 require(!contains(m.text(1),"reproduced"),"beat 0 makes no reproduction claim");
 require(!m.interact(1,1,1),"a second press cannot start while one is active");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(!m.active,"the interaction clears after 240 ticks");
 require(m.interact(0,1,1) && m.step==1,"the second press is beat 1");
 require(contains(m.text(1),"surreal"),"beat 1 text names the surreal detail");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(1,1,3) && m.step==2,"the third press is beat 2");
 require(contains(m.text(3),"PLAYER 2"),"beat 2 in multiplayer carries the companion line");
 require(contains(m.text(3),"Kai Griffiths"),"beat 2 text names the artists");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(0,1,1) && m.step==3,"the fourth press is beat 3");
 require(contains(m.text(1),"2017"),"beat 3 text dates the wall to 2017");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(0,1,1) && m.step==4,"the fifth press is beat 4");
 require(m.sequenceComplete,"the fifth press completes the sequence");
 require(contains(m.text(1),"158 Southbridge"),"beat 4 text names the address");
 require(contains(m.text(1),"George's Coney Island"),"beat 4 text names the host building");
 for(int i=0;i<240;i++) m.stepInteraction();
 // A sixth press in the same visit stays on the final beat.
 require(m.interact(0,1,1) && m.step==4,"a later press in the same visit repeats the final beat");
 for(int i=0;i<240;i++) m.stepInteraction();
 // A new visit restarts the sequence.
 require(m.interact(0,2,1) && m.step==0 && m.interactionsThisVisit==1,"a new visit restarts at beat 0");
 require(m.totalInteractions==7,"the total counts every press across visits");
 // Validation rejects bad state.
 TotalityWall bad=m; bad.x=99.f; require(!validTotalityWall(bad),"an out-of-bounds wall position is rejected");
 bad=m; bad.interactionsThisVisit=-1; require(!validTotalityWall(bad),"a negative interaction count is rejected");
 bad=m; bad.step=5; require(!validTotalityWall(bad),"a step past the sequence is rejected");
 bad=m; bad.activePlayer=12; require(!validTotalityWall(bad),"an impossible active player is rejected");
 // Save/load round-trips and rejects corruption.
 const auto saved=saveTotalityWall(m);
 require(saved.rfind("RTTOTALITY 1 ",0)==0,"the record carries the RTTOTALITY 1 magic");
 TotalityWall restored;
 require(loadTotalityWall(saved,restored),"the record restores");
 require(restored.x==m.x && restored.z==m.z && restored.interactionsThisVisit==m.interactionsThisVisit && restored.totalInteractions==m.totalInteractions && restored.sequenceComplete==m.sequenceComplete && restored.lastVisit==m.lastVisit,"the restored state matches");
 require(!restored.active,"a mid-interaction save loads inactive");
 std::string tampered=saved; tampered[tampered.size()-1]='9';
 require(!loadTotalityWall(tampered,restored),"a tampered payload is rejected");
 require(!loadTotalityWall("RTTOTALITY 2 0\n0",restored),"a wrong-version record is rejected");
 require(!loadTotalityWall("RTMISSRAMEN 1 0\n0",restored),"the exterior record's magic is rejected");
 require(!loadTotalityWall("RTTOTALITY 1 0",restored),"a record without a payload is rejected");
 std::cout<<"totality-wall checks="<<checks<<" PASS; 5 wall beats, registry-tied, RTTOTALITY 1 round-trip\n";
 return 0;
}
