// Lived-in Worcester remarks (2026-12-14): one aside per entry of the
// owner's Worcester research doc, carried by every third rotating talk
// in a district. Pinned here: the table (every district has a pool,
// ids unique, lines short), the content rules (no living person named,
// real businesses described not named, no tragedy or war-memorial
// material), the cadence and per-district rotation, and the live
// routing through walk-up talk (authored one-shots stay clean).
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include "gameplay/session.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const std::string& what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static void press(Session& s,unsigned player,unsigned presence) { auto go=idle(); go[player].interact=true; s.step(go,presence); }
static void releaseTick(Session& s,unsigned presence) { s.step(idle(),presence); }
static void settle(Session& s,unsigned presence) { s.step(idle(),presence); s.step(idle(),presence); }
static std::string lower(const std::string& t) { std::string o; for(char c:t) o+=static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return o; }
static bool endsWith(const std::string& s,const std::string& tail) { return s.size()>=tail.size() && s.compare(s.size()-tail.size(),tail.size(),tail)==0; }
int main() {
 // --- The table. ---
 require(validWorcesterRemarks(),"remark table valid: ids unique, lines present and short");
 for(int a=0;a<static_cast<int>(AreaId::Count);a++)
  require(worcesterRemarkPoolSize(static_cast<AreaId>(a))>=8,"every district has at least eight asides");
 int total=0; for(int a=0;a<static_cast<int>(AreaId::Count);a++) total+=worcesterRemarkPoolSize(static_cast<AreaId>(a));
 require(total==kWorcesterRemarkCount,"every remark belongs to a real district");
 // --- Content rules. ---
 // Living people are never named; they get described or a fictional stand-in.
 const char* livingPeople[]={"cousy","mello","mcavey","kachadoorian","baumgartner","mcdivitt","borgatti"};
 // Real businesses are described, not named (the Miss Ramen rule).
 const char* businessNames[]={"spag","table talk","george's","coney island","rotman","suney","elwood","owl shop","palladium","hanover",
  "dcu","centrum","polar","weintraub","golemo","widoff","mrs. mack","hathaway","talbert","priscilla","boulevard","miss worcester",
  "ralph's","perry's","sprague","norton","wyman","david clark","building 19","galleria","kimball","icecats","hotel vernon"};
 // Tragedies and war memorials get quiet places, never a passing aside.
 const char* quietOnly[]={"tornado","state hospital","cold storage","firefighter","korean","roll of honor","verdun","killed","died"};
 for(const auto& r:kWorcesterRemarks) {
  const std::string l=lower(r.line);
  for(const char* n:livingPeople) require(l.find(n)==std::string::npos,std::string("no living person named: ")+r.id);
  for(const char* n:businessNames) require(l.find(n)==std::string::npos,std::string("no real business named: ")+r.id);
  for(const char* n:quietOnly) require(l.find(n)==std::string::npos,std::string("no tragedy or memorial material: ")+r.id);
  require(l.find('\n')==std::string::npos,std::string("an aside is one line: ")+r.id);
 }
 // A handful of the owner's asks are present by subject.
 std::set<std::string> ids; for(const auto& r:kWorcesterRemarks) ids.insert(r.id);
 for(const char* want:{"cousy_court","sunday_junk_hall","lake_park_gift","tivnan_field","coburn_court","suit_mill_girdle","suit_mill_gemini","route_9_store","crompton_park_field"})
  require(ids.count(want)==1,std::string("doc entry carried: ")+want);
 // --- Cadence and rotation. ---
 {
  WorcesterRemarkState st{};
  require(st.onTalk(AreaId::Market)==nullptr && st.onTalk(AreaId::Market)==nullptr,"the first two talks in a district are clean");
  const char* third=st.onTalk(AreaId::Market);
  require(third!=nullptr && std::string(third)==worcesterRemarkAt(AreaId::Market,0),"the third talk carries the district's first aside");
  require(st.onTalk(AreaId::Canal)==nullptr,"districts count separately");
  st.onTalk(AreaId::Market); st.onTalk(AreaId::Market);
  const char* sixth=st.onTalk(AreaId::Market);
  require(sixth!=nullptr && std::string(sixth)==worcesterRemarkAt(AreaId::Market,1),"the sixth talk moves to the next aside");
  const int n=worcesterRemarkPoolSize(AreaId::Market);
  require(std::string(worcesterRemarkAt(AreaId::Market,n))==worcesterRemarkAt(AreaId::Market,0),"the pool wraps");
  require(st.onTalk(AreaId::Count)==nullptr,"a bad district is silent and safe");
 }
 // --- Live routing: walk-up talk in the Common (Ruth). ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::WorcesterCommon,1);
  s.world.walkers[0]={3.5f,-0.5f}; // Ruth
  settle(s,1);
  press(s,0,1);
  require(s.ambientText.find('\n')==std::string::npos || s.ambientText.find(worcesterRemarkAt(AreaId::WorcesterCommon,0))==std::string::npos,"first talk has no aside");
  releaseTick(s,1); press(s,0,1);
  releaseTick(s,1); press(s,0,1);
  const std::string third=s.ambientText;
  require(third.rfind("Ruth: ",0)==0,"the third talk is still Ruth's line");
  require(third.find(std::string("\n")+worcesterRemarkAt(AreaId::WorcesterCommon,0))!=std::string::npos,"the third talk carries the Common's first aside under Ruth's line");
  require(s.ambientTextTicks==ajitamaLoreDwellTicks(s.ambientText),"the dwell covers the aside too");
  require(s.worcesterRemarks.talks[static_cast<std::size_t>(AreaId::WorcesterCommon)]==3,"three rotating talks counted");
 }
 // --- Live routing: Shrewsbury Street resident, and the one-shots stay clean. ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::ShrewsburyStreet,1);
  const auto& r=kWave2Residents[0];
  s.world.walkers[0]={r.x,r.z};
  settle(s,1);
  for(int i=0;i<3;i++) { press(s,0,1); releaseTick(s,1); }
  require(s.ambientText.find(worcesterRemarkAt(AreaId::ShrewsburyStreet,0))!=std::string::npos,"Shrewsbury residents carry the East Side asides");
  // Liberation: the first liberated talk is authored and never counted.
  HEAP_SESSION(t);
  exploreIn(t,AreaId::ShrewsburyStreet,1);
  t.bossProgress.bosses[static_cast<std::size_t>(BossId::BrothBroker)].defeated=true;
  t.world.walkers[0]={r.x,r.z};
  settle(t,1);
  press(t,0,1);
  require(endsWith(t.ambientText,r.liberatedLine) || t.ambientText.find(r.liberatedLine)!=std::string::npos,"the liberation line plays");
  require(t.worcesterRemarks.talks[static_cast<std::size_t>(AreaId::ShrewsburyStreet)]==0,"the liberation talk is not counted");
 }
 std::cout<<"worcester_remarks_tests: "<<checks<<" checks passed\n";
 return 0;
}
