// Hurricane Betty's exterior tests (Historical Worcester M5).
#include "../gameplay/hurricane_bettys_exterior.h"
#include "../gameplay/historical_landmarks.h"
#include <cstdlib>
#include <iostream>
#include <string>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"hurricane-bettys-exterior assertion failed: "<<message<<"\n"; std::exit(1); } }
bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
}
int main() {
 using namespace ramen;
 HurricaneBettysExterior m;
 require(m.x==kHurricaneBettysX && m.z==kHurricaneBettysZ,"the storefront stands at the M2 Betty's spot (5,-2)");
 require(HurricaneBettysExterior::stepCount()==5,"five exterior beats, one per press");
 require(validHurricaneBettysExterior(m),"the default exterior state is valid");
 // The beats are the sign, the address, the door, the chalkboard, the open door.
 require(contains(HurricaneBettysExterior::exteriorBeat(0),"SAVING THE WORLD ONE BOWL AT A TIME"),"beat 0 is the sign slogan");
 require(contains(HurricaneBettysExterior::exteriorBeat(1),"350 Southbridge"),"beat 1 is the address");
 require(contains(HurricaneBettysExterior::exteriorBeat(2),"door"),"beat 2 is the wide door");
 require(contains(HurricaneBettysExterior::exteriorBeat(3),"chalkboard"),"beat 3 is the chalkboard in the window");
 require(contains(HurricaneBettysExterior::exteriorBeat(4),"open"),"beat 4 is the door standing open");
 // Fact/fiction: only the address and the slogan are verified facts; the
 // rest of the exterior is game fiction, and the registry says so.
 const auto* bettys=historicalLandmarkById("hurricane_bettys");
 require(bettys!=nullptr,"the registry still holds Hurricane Betty's");
 require(bettys->verification!=HistoricalVerification::SourceVerified,"no current operating status is asserted for Hurricane Betty's");
 bool exteriorListed=false;
 for(int c=0;c<bettys->fictionalChangeCount;c++) if(std::string(bettys->fictionalChanges[c]).find("exterior")!=std::string::npos) exteriorListed=true;
 require(exteriorListed,"the registry lists the exterior among the fictional changes");
 require(landmarkExemptFromRamenRule("hurricane_bettys"),"Betty's is the sole non-ramen commercial establishment");
 // No exterior line asserts a current operating status or references any
 // real recent events.
 HurricaneBettysExterior probe;
 require(probe.interact(0,1,1),"the probe examine starts");
 require(!contains(probe.text(1),"currently operating") && !contains(probe.text(1),"open now"),"beat 0 asserts no operating status");
 for(int i=0;i<240;i++) probe.stepInteraction();
 // nearBettys: radius 2 around the storefront, players 0-3 only.
 std::array<WorldWalker,12> walkers{};
 walkers[0]={5.f,-2.f}; require(m.nearBettys(walkers,0),"standing at the storefront is near it");
 walkers[0]={3.f,-2.f}; require(m.nearBettys(walkers,0),"two units west is still near it");
 walkers[0]={2.9f,-2.f}; require(!m.nearBettys(walkers,0),"past two units is not near it");
 walkers[0]={-5.f,-2.f}; require(!m.nearBettys(walkers,0),"Miss Ramen's side is not near Betty's");
 require(!m.nearBettys(walkers,12),"player 12 does not exist");
 // The exterior sequence walks the beats in order across a visit.
 require(m.interact(0,1,1),"the first exterior press starts");
 require(m.step==0 && m.interactionsThisVisit==1 && m.totalInteractions==1,"the first press is beat 0");
 require(contains(m.text(1),"SAVING THE WORLD ONE BOWL AT A TIME"),"beat 0 text carries the exact slogan");
 require(!m.interact(1,1,1),"a second press cannot start while one is active");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(!m.active,"the interaction clears after 240 ticks");
 require(m.interact(0,1,1) && m.step==1,"the second press is beat 1");
 require(contains(m.text(1),"350 Southbridge"),"beat 1 text names the address");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(1,1,3) && m.step==2,"the third press is beat 2");
 require(contains(m.text(3),"PLAYER 2"),"beat 2 in multiplayer carries the companion line");
 require(contains(m.text(3),"door"),"beat 2 text names the door");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(0,1,1) && m.step==3,"the fourth press is beat 3");
 require(contains(m.text(1),"ONE BOWL"),"beat 3 text names the one bowl");
 for(int i=0;i<240;i++) m.stepInteraction();
 require(m.interact(0,1,1) && m.step==4,"the fifth press is beat 4");
 require(m.sequenceComplete,"the fifth press completes the sequence");
 require(contains(m.text(1),"door stands open"),"beat 4 text notes the door stands open");
 require(contains(m.text(1),"not ramen"),"the final beat names the non-ramen room inside");
 for(int i=0;i<240;i++) m.stepInteraction();
 // A sixth press in the same visit stays on the final beat.
 require(m.interact(0,1,1) && m.step==4,"a later press in the same visit repeats the final beat");
 for(int i=0;i<240;i++) m.stepInteraction();
 // A new visit restarts the sequence.
 require(m.interact(0,2,1) && m.step==0 && m.interactionsThisVisit==1,"a new visit restarts at beat 0");
 require(m.totalInteractions==7,"the total counts every press across visits");
 // Validation rejects bad state.
 HurricaneBettysExterior bad=m; bad.x=99.f; require(!validHurricaneBettysExterior(bad),"an out-of-bounds storefront position is rejected");
 bad=m; bad.interactionsThisVisit=-1; require(!validHurricaneBettysExterior(bad),"a negative interaction count is rejected");
 bad=m; bad.step=5; require(!validHurricaneBettysExterior(bad),"a step past the sequence is rejected");
 bad=m; bad.activePlayer=12; require(!validHurricaneBettysExterior(bad),"an impossible active player is rejected");
 // Save/load round-trips and rejects corruption.
 const auto saved=saveHurricaneBettysExterior(m);
 require(saved.rfind("RTBETTYS 1 ",0)==0,"the record carries the RTBETTYS 1 magic");
 HurricaneBettysExterior restored;
 require(loadHurricaneBettysExterior(saved,restored),"the record restores");
 require(restored.x==m.x && restored.z==m.z && restored.interactionsThisVisit==m.interactionsThisVisit && restored.totalInteractions==m.totalInteractions && restored.sequenceComplete==m.sequenceComplete && restored.lastVisit==m.lastVisit,"the restored state matches");
 require(!restored.active,"a mid-interaction save loads inactive");
 std::string tampered=saved; tampered[tampered.size()-1]='9';
 require(!loadHurricaneBettysExterior(tampered,restored),"a tampered payload is rejected");
 require(!loadHurricaneBettysExterior("RTBETTYS 2 0\n0",restored),"a wrong-version record is rejected");
 require(!loadHurricaneBettysExterior("RTMISSRAMEN 1 0\n0",restored),"the diner record's magic is rejected");
 require(!loadHurricaneBettysExterior("RTBETTYS 1 0",restored),"a record without a payload is rejected");
 // Physical inspection: five distinct feature spots inside the
 // trigger disc, each next feature reachable only at its spot.
 {
  HurricaneBettysExterior phys;
  float spots[5][2];
  for(int s2=0;s2<5;s2++) {
   HurricaneBettysExterior::featureSpot(s2,spots[s2][0],spots[s2][1]);
   const float dx=spots[s2][0]-kHurricaneBettysX,dz=spots[s2][1]-kHurricaneBettysZ;
   require(dx*dx+dz*dz<=4.f,"feature spot stands inside the trigger disc");
   for(int t=0;t<s2;t++) {
    const float ox=spots[s2][0]-spots[t][0],oz=spots[s2][1]-spots[t][1];
    require(ox*ox+oz*oz>0.30f,"feature spots are physically distinct places");
   }
  }
  std::array<WorldWalker,12> w{};
  w[0]={kHurricaneBettysX,kHurricaneBettysZ};
  require(phys.nearBettys(w,0) && !phys.nearNextFeature(w,0,1),
   "standing at the trigger centre is not inspecting the sign");
  w[0]={spots[0][0],spots[0][1]};
  require(phys.nearNextFeature(w,0,1),"standing at the sign inspects the sign");
  require(phys.nextStepForVisit(1)==0,"a fresh visit starts at the sign");
  phys.lastVisit=1; phys.interactionsThisVisit=2;
  require(phys.nextStepForVisit(1)==2 && phys.nextStepForVisit(2)==0,
   "next feature follows the visit count and restarts on a new visit");
 }
 std::cout<<"hurricane-bettys-exterior checks="<<checks<<" PASS; 5 exterior beats, entry gate in Session, RTBETTYS 1 round-trip\n";
 return 0;
}
