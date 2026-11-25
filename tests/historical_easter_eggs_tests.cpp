// Historical Easter eggs tests (Historical Worcester M7).
#include "../gameplay/historical_easter_eggs.h"
#include "../gameplay/worcester_npcs.h"
#include "../gameplay/turtle_boy.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"historical-easter-eggs assertion failed: "<<message<<"\n"; std::exit(1); } }
bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
float dist(float x1,float z1,float x2,float z2) { const float dx=x1-x2,dz=z1-z2; return std::sqrt(dx*dx+dz*dz); }
void clear(ramen::HistoricalEasterEggs& m) { for(int i=0;i<240;i++) m.stepInteraction(); }
}
int main() {
 using namespace ramen;
 // The registry grew to ten entries; every egg links to a source-verified
 // fact, and the plaque text carries the same key facts as the registry.
 require(validHistoricalRegistry(),"the historical fact registry is valid");
 require(kHistoricalLandmarkCount==16,"sixteen historical landmarks are registered (diner, Betty's, eight eggs, Worcester Common, Union Station, Mechanics Hall, Bancroft Tower, Green Hill Park, American Antiquarian Society)");
 require(kHistoricalEasterEggCount==8,"eight Easter eggs are placed");
 for(int i=0;i<kHistoricalEasterEggCount;i++) {
  const auto& e=kHistoricalEasterEggs[static_cast<std::size_t>(i)];
  require(static_cast<int>(e.id)==i,"egg ids run in field-guide order");
  require(e.eggId!=nullptr && *e.eggId,"every egg has an id");
  require(easterEggDefById(e.eggId)==&e,"every egg resolves by id");
  const auto* reg=historicalLandmarkById(e.registryId);
  require(reg!=nullptr,"every egg links to a registry fact");
  require(reg->verification==HistoricalVerification::SourceVerified,"every egg fact is source-verified");
  require(std::string(reg->fact).find("currently operating")==std::string::npos,"no egg fact asserts a current operating status");
  require(std::abs(e.x)<=7.f && std::abs(e.z)<=9.28f,"every egg stands inside the walk bounds");
 }
 require(easterEggDefById("smiley")!=nullptr && easterEggDefById("unknown")==nullptr && easterEggDefById(nullptr)==nullptr,"egg lookup resolves known ids and rejects the rest");
 // Key facts: registry and plaque text agree on the numbers and names.
 struct FactCheck { const char* eggId; const char* needles[3]; };
 const FactCheck factChecks[8]={{"smiley",{"1963","Harvey Ball","$45"}},
  {"valentines",{"1847","Esther Howland","Mother of the American Valentine"}},
  {"convention1850",{"Brinley Hall","October 23","1850"}},
  {"turtle_plaque",{"1912","Henry Bacon","Sherry Edmundson Fry"}},
  {"salisbury",{"1772","Stephen Salisbury","40 Highland"}},
  {"canal_marker",{"1828","49","1848"}},
  {"triple_deckers",{"1870","6,000","4,000"}},
  {"elm_park",{"1854","Levi Lincoln","27 acres"}}};
 for(const auto& fc:factChecks) {
  const auto* e=easterEggDefById(fc.eggId);
  const auto* reg=historicalLandmarkById(e->registryId);
  for(const auto* n:fc.needles) {
   require(contains(reg->fact,n),"the registry fact carries the key detail");
  }
 }
 // Placement: nearestEgg finds each plaque at its center, radius 1.5,
 // area-scoped, ties to the earlier field-guide entry.
 HistoricalEasterEggs probe;
 require(probe.nearestEgg(0.f,2.f,AreaId::Market)==0,"the smiley plaque is at Market (0,2)");
 require(probe.nearestEgg(3.f,2.f,AreaId::Market)==1,"the valentine plaque is at Market (3,2)");
 require(probe.nearestEgg(-2.f,-2.f,AreaId::WorcesterCommon)==2,"the convention marker is at the Common (-2,-2)");
 require(probe.nearestEgg(2.f,1.f,AreaId::WorcesterCommon)==3,"the fountain plaque is at the Common (2,1)");
 require(probe.nearestEgg(2.f,-2.f,AreaId::PortlandStreet)==4,"the mansion marker is at Portland Street (2,-2)");
 require(probe.nearestEgg(0.f,-2.f,AreaId::Canal)==5,"the canal marker is at the Canal (0,-2)");
 require(probe.nearestEgg(2.f,2.f,AreaId::KelleySquare)==6,"the three-decker row is at Kelley Square (2,2)");
 require(probe.nearestEgg(-2.f,2.f,AreaId::WorcesterCommon)==7,"the Elm Park marker is at the Common (-2,2)");
 require(probe.nearestEgg(1.5f,2.f,AreaId::Market)==0,"a tie between the Market plaques goes to the earlier entry");
 require(probe.nearestEgg(0.f,2.f,AreaId::Canal)==-1,"a Market plaque is not found from the Canal");
 require(probe.nearestEgg(5.f,2.f,AreaId::Market)==-1,"five units out is not near a plaque");
 require(probe.nearestEgg(1.5f,2.f,AreaId::Market)==0 && probe.nearestEgg(1.6f,2.f,AreaId::Market)==1,"the radius boundary picks the nearer plaque");
 // Clearance: every egg center is clear of the fixed radius-2 triggers
 // in its area, and of the fixed roster NPCs (radius 2) in its area.
 struct Trigger { AreaId area; float x,z; const char* label; };
 const Trigger triggers[]={{AreaId::Market,kGoldenRematchX,kGoldenRematchZ,"Golden rematch"},
  {AreaId::Canal,kPressureHouseX,kPressureHouseZ,"pressure house"},
  {AreaId::Canal,kBrothLabX,kBrothLabZ,"broth lab"},
  {AreaId::KelleySquare,kPorkHouseX,kPorkHouseZ,"pork house"},
  {AreaId::WorcesterCommon,kGlassGardenX,kGlassGardenZ,"glass garden"},
  {AreaId::WorcesterCommon,kTruffleHouseX,kTruffleHouseZ,"truffle house"},
  {AreaId::WorcesterCommon,kConvergenceX,kConvergenceZ,"convergence circle"},
  {AreaId::WorcesterCommon,kWorcesterCommonX,kWorcesterCommonZ,"Common examine"},
  {AreaId::PortlandStreet,kLedgerOfficeX,kLedgerOfficeZ,"ledger office"}};
 const TurtleBoy turtle;
 for(const auto& e:kHistoricalEasterEggs) {
  require(dist(e.x,e.z,turtle.x,turtle.z)>2.f || e.area!=AreaId::WorcesterCommon,"every Common egg is clear of Turtle Boy");
  for(const auto& t:triggers) if(t.area==e.area) require(dist(e.x,e.z,t.x,t.z)>2.f,"every egg is clear of its area's fixed triggers");
  for(const auto& n:kNpcDefs) if(n.area==e.area) require(dist(e.x,e.z,n.x,n.z)>2.5f,"every egg is clear of its area's roster NPCs");
 }
 for(int i=0;i<kHistoricalEasterEggCount;i++) for(int j=i+1;j<kHistoricalEasterEggCount;j++) {
  const auto& a=kHistoricalEasterEggs[static_cast<std::size_t>(i)];
  const auto& b=kHistoricalEasterEggs[static_cast<std::size_t>(j)];
  if(a.area==b.area) require(dist(a.x,a.z,b.x,b.z)>=3.f,"two plaques in one district never overlap");
 }
 // The read sequence: first read discovers, reread says so, the text
 // carries the verified facts, multiplayer adds the companion line.
 HistoricalEasterEggs m;
 require(m.foundCount()==0 && m.foundMask()==0 && !m.allFound(),"no plaque is found at the start");
 require(validHistoricalEasterEggs(m),"the default egg state is valid");
 for(int i=0;i<kHistoricalEasterEggCount;i++) {
  const auto& e=kHistoricalEasterEggs[static_cast<std::size_t>(i)];
  const auto& fc=factChecks[static_cast<std::size_t>(i)];
  require(m.interact(0,i,1),"a plaque press starts");
  require(m.found[static_cast<std::size_t>(i)] && m.foundCount()==i+1,"the first read discovers the plaque");
  require(!m.lastWasReread,"the first read is not a reread");
  const auto text=m.text(1);
  require(contains(text,e.title),"the plaque text names its plaque");
  for(const auto* n:fc.needles) require(contains(text,n),"the plaque text carries the verified fact");
  require(!contains(text,"currently operating") && !contains(text,"open now"),"no plaque text asserts a current operating status");
  require(!m.interact(1,i,1),"a second press cannot start while one is active");
  clear(m);
  require(m.interact(1,i,3),"a reread starts");
  require(m.lastWasReread,"the second read is a reread");
  require(contains(m.text(3),"field guide"),"the reread says the plaque is already in the field guide");
  require(contains(m.text(3),"PLAYER 2"),"a multiplayer reread carries the companion line");
  clear(m);
 }
 require(m.allFound() && m.foundMask()==255 && m.totalExamined==16,"all eight plaques are found after one read each");
 // Validation rejects bad state.
 HistoricalEasterEggs bad=m; bad.activeEgg=8; require(!validHistoricalEasterEggs(bad),"an impossible active egg is rejected");
 bad=m; bad.activePlayer=12; require(!validHistoricalEasterEggs(bad),"an impossible active player is rejected");
 bad=m; bad.totalExamined=-1; require(!validHistoricalEasterEggs(bad),"a negative examine count is rejected");
 require(!m.interact(0,8,1) && !m.interact(12,0,1) && !m.interact(-1,0,1),"out-of-range reads never start");
 // Save/load round-trips and rejects corruption.
 const auto saved=saveHistoricalEasterEggs(m);
 require(saved.rfind("RTHISTEGG 1 ",0)==0,"the record carries the RTHISTEGG 1 magic");
 HistoricalEasterEggs restored;
 require(loadHistoricalEasterEggs(saved,restored),"the record restores");
 require(restored.foundMask()==255 && restored.totalExamined==16,"the restored state matches");
 require(!restored.active,"a mid-read save loads inactive");
 HistoricalEasterEggs partial; partial.interact(0,0,1); clear(partial); partial.interact(0,5,1); clear(partial);
 const auto partialSaved=saveHistoricalEasterEggs(partial);
 require(loadHistoricalEasterEggs(partialSaved,restored) && restored.foundMask()==33 && restored.totalExamined==2,"a partial field guide restores exactly");
 std::string tampered=saved; tampered[tampered.size()-1]='9';
 require(!loadHistoricalEasterEggs(tampered,restored),"a tampered payload is rejected");
 require(!loadHistoricalEasterEggs("RTHISTEGG 2 0\n0",restored),"a wrong-version record is rejected");
 require(!loadHistoricalEasterEggs("RTTOTALITY 1 0\n0",restored),"the wall record's magic is rejected");
 require(!loadHistoricalEasterEggs("RTHISTEGG 1 0",restored),"a record without a payload is rejected");
 std::cout<<"historical-easter-eggs checks="<<checks<<" PASS; 8 plaques, registry-tied, RTHISTEGG 1 round-trip\n";
 return 0;
}
