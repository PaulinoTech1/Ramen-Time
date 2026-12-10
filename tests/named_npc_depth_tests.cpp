// Named NPC depth (2026-12-09): repeat-talk recognition and Wave 2
// prompt/press agreement.
//
// Audit denominator: 73 named people (9 roster, 4 Southbridge locals,
// 38 walk-up speakers, 8 Wave 2 residents, 6 chat speakers, 8 counter
// regulars), 278 authored lines. No duplicate names, no duplicate
// lines. Gaps fixed here:
//  1. Familiarity (roster/Southbridge) was tracked and persisted but
//     never changed a word: the fifth conversation read exactly like
//     the first. The talk that raises familiarity to 5 now appends a
//     recognition coda in the NPC's voice, once per save, rotation
//     not consumed.
//  2. Walk-up speakers and Wave 2 residents cycled 2-3 lines forever
//     with no acknowledgment. After a player hears the whole rotation
//     and returns, that talk appends a recognition coda, once per
//     session (transient, like the liberation lines).
//  3. Wave 2 prompt/press disagreement: resident lenses overlap the
//     plaque and WooBox lenses, routing talks to the resident first,
//     but the guide prompted "read the plaque" / "inspect WooBox".
//     The prompt now names the resident, matching the press.
//  4. Em dashes in Wave 2 resident and counter-regular lines removed;
//     pinned absent across all named NPC lines below.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include <vector>
#include "gameplay/session.h"
#include "gameplay/counter_regulars.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(1);
 s.world.area=area;
}
static void settle(Session& s) { s.step(idle(),1); s.step(idle(),1); }
static void press(Session& s) { auto go=idle(); go[0].interact=true; s.step(go,1); }
static bool hasEmDash(const std::string& s) { return s.find("\xE2\x80\x94")!=std::string::npos; }
int main() {
 // --- Recognition tables: present, distinct, no em dashes. ---
 {
  std::set<std::string> seen;
  for(int i=0;i<kNpcCount;i++) {
   const char* r=npcRecognitionLine(static_cast<NpcId>(i));
   require(r!=nullptr && *r,"every roster NPC has a recognition line");
   require(!hasEmDash(r),"roster recognition has no em dash");
   require(seen.insert(r).second,"roster recognition lines are distinct");
  }
  require(std::string(npcRecognitionLine(NpcId::Count)).empty(),"out-of-range roster recognition is empty");
  for(int i=0;i<kSouthbridgeNpcCount;i++) {
   const char* r=southbridgeRecognitionLine(static_cast<SouthbridgeNpcId>(i));
   require(r!=nullptr && *r,"every Southbridge local has a recognition line");
   require(!hasEmDash(r),"Southbridge recognition has no em dash");
   require(seen.insert(r).second,"Southbridge recognition lines are distinct");
  }
  for(int i=0;i<kWalkupSpeakerCount;i++) {
   const char* r=walkupRecognitionLine(i);
   require(r!=nullptr && *r,"every walk-up speaker has a recognition line");
   require(!hasEmDash(r),"walk-up recognition has no em dash");
   require(seen.insert(r).second,"walk-up recognition lines are distinct");
  }
  require(std::string(walkupRecognitionLine(-1)).empty() && std::string(walkupRecognitionLine(38)).empty(),"out-of-range walk-up recognition is empty");
  for(int i=0;i<kWave2ResidentCount;i++) {
   const char* r=kWave2RecognitionLines[static_cast<std::size_t>(i)];
   require(r!=nullptr && *r,"every Wave 2 resident has a recognition line");
   require(!hasEmDash(r),"Wave 2 recognition has no em dash");
   require(seen.insert(r).second,"Wave 2 recognition lines are distinct");
  }
  require(static_cast<int>(seen.size())==9+4+38+8,"59 recognition lines, all distinct");
 }
 // --- Roster: recognition on the familiarity-5 talk only. ---
 for(int i=0;i<kNpcCount;i++) {
  const auto id=static_cast<NpcId>(i);
  NpcRoster r;
  for(int t=1;t<=8;t++) {
   const std::string line=r.talk(id);
   const bool has=line.find(npcRecognitionLine(id))!=std::string::npos;
   require(has==(t==5),"roster recognition fires exactly on the fifth talk");
   require(line.find(npcDef(id).lines[(t-1)%4])!=std::string::npos,"roster rotation line is never skipped");
  }
  require(r.npcs[static_cast<std::size_t>(i)].rel.familiarity==8,"familiarity still grows per talk");
  require(r.npcs[static_cast<std::size_t>(i)].lineIndex==0,"rotation index unchanged by recognition");
 }
 // A restored save past familiarity 5 does not re-fire recognition.
 {
  // NPC depth 4 records the told coda (NpcEvent::Recognized); a save
  // that already heard it never hears it again.
  NpcRoster r; r.npcs[0].rel.familiarity=7; r.npcs[0].lineIndex=2; r.npcs[0].knownEvents|=static_cast<std::uint32_t>(NpcEvent::Recognized);
  const std::string line=r.talk(NpcId::KindEmployee);
  require(line.find(npcRecognitionLine(NpcId::KindEmployee))==std::string::npos,"no recognition re-fire after restore past 5");
 }
 // --- Southbridge: same contract. ---
 for(int i=0;i<kSouthbridgeNpcCount;i++) {
  const auto id=static_cast<SouthbridgeNpcId>(i);
  SouthbridgeNpcs s;
  for(int t=1;t<=8;t++) {
   const std::string line=s.talk(id);
   const bool has=line.find(southbridgeRecognitionLine(id))!=std::string::npos;
   require(has==(t==5),"Southbridge recognition fires exactly on the fifth talk");
   require(line.find(southbridgeNpcDef(id).lines[(t-1)%4])!=std::string::npos,"Southbridge rotation line is never skipped");
  }
 }
 // --- Walk-up: recognition on the first return after the rotation. ---
 for(int i=0;i<kWalkupSpeakerCount;i++) {
  WalkupState w;
  const int count=walkupLineCount(i);
  for(int t=1;t<=count+3;t++) {
   require(w.recognitionDue(i)==(t==count+1),"recognitionDue peeks the return talk");
   const std::string line=w.talk(i);
   const bool has=line.find(walkupRecognitionLine(i))!=std::string::npos;
   require(has==(t==count+1),"walk-up recognition fires exactly on the return talk");
   require(line.find(walkupLine(i,(t-1)%count))!=std::string::npos,"walk-up rotation line is never skipped");
  }
  require(validWalkupState(w),"walk-up state stays valid after recognition");
 }
 // Liberation talk does not count toward recognition.
 {
  WalkupState w;
  const std::string lib=w.talk(0,true);
  require(lib==walkupLiberatedLine(0),"liberation line still first in a liberated area");
  require(w.talkCount[0]==0,"liberation talk does not count toward recognition");
  for(int t=1;t<=4;t++) {
   const std::string line=w.talk(0);
   require((line.find(walkupRecognitionLine(0))!=std::string::npos)==(t==4),"recognition still lands after the full rotation");
  }
 }
 require(WalkupState{}.talk(-1).empty() && WalkupState{}.talk(38).empty(),"bad walk-up index stays silent");
 // --- Wave 2 residents: recognition on the fourth talk. ---
 for(int i=0;i<kWave2ResidentCount;i++) {
  Wave2ResidentsState w;
  for(int t=1;t<=6;t++) {
   const std::string line=w.talk(i,false);
   const bool has=line.find(kWave2RecognitionLines[static_cast<std::size_t>(i)])!=std::string::npos;
   require(has==(t==4),"Wave 2 recognition fires exactly on the fourth talk");
   require(line.find(kWave2Residents[static_cast<std::size_t>(i)].lines[(t-1)%3])!=std::string::npos,"Wave 2 rotation line is never skipped");
  }
 }
 // --- No em dashes in any named NPC line (73 people). ---
 {
  for(const auto& d:kNpcDefs) for(const char* l:d.lines) require(!hasEmDash(l),"roster line has no em dash");
  for(const auto& d:kSouthbridgeNpcDefs) for(const char* l:d.lines) require(!hasEmDash(l),"Southbridge line has no em dash");
  for(int i=0;i<kWalkupSpeakerCount;i++) {
   for(int l=0;l<walkupLineCount(i);l++) require(!hasEmDash(walkupLine(i,l)),"walk-up line has no em dash");
   require(!hasEmDash(walkupLiberatedLine(i)),"liberation line has no em dash");
  }
  for(const auto& r:kWave2Residents) {
   for(const char* l:r.lines) require(!hasEmDash(l),"Wave 2 line has no em dash");
   require(!hasEmDash(r.liberatedLine),"Wave 2 liberated line has no em dash");
  }
  for(const auto& lines:kChatLines) for(const char* l:lines) require(!hasEmDash(l),"chat line has no em dash");
  for(const auto& r:kCounterRegulars) {
   require(!hasEmDash(r.orderLine) && !hasEmDash(r.praiseLine) && !hasEmDash(r.missLine),"counter regular line has no em dash");
  }
 }
 // --- Wave 2 prompt/press agreement in the overlap lenses. ---
 // Each point sits inside both a resident lens (r=1.5) and a plaque
 // or WooBox lens (r=1.5): routing talks to the resident, so the
 // guide must prompt the talk, not the plaque or box.
 struct Lens { AreaId area; float x,z; const char* resident; const char* notPrompt; };
 const Lens lenses[]={
  {AreaId::ShrewsburyStreet,-3.35f,3.7f,"Valerie","read East Park Griffins"},   // Valerie / griffins plaque
  {AreaId::ShrewsburyStreet,3.5f,-4.15f,"Dante","inspect WooBox"},              // Dante / Shrewsbury WooBox
  {AreaId::ElmPark,-3.4f,3.9f,"Jules","read Elm Park Red Bridges"},             // Jules / bridges plaque
  {AreaId::ElmPark,3.4f,4.1f,"Tessa","inspect WooBox"},                         // Tessa / Elm Park WooBox
 };
 for(const auto& lens:lenses) {
  HEAP_SESSION(s); exploreIn(s,lens.area);
  s.world.walkers[0].x=lens.x; s.world.walkers[0].z=lens.z;
  settle(s);
  const std::string guide=s.explorationGuideText(1);
  require(guide.find(std::string("Press Confirm to talk to ")+lens.resident+".")!=std::string::npos,"overlap prompt names the resident the press talks to");
  require(guide.find(lens.notPrompt)==std::string::npos,"overlap prompt does not name the plaque or WooBox");
  press(s);
  std::string upper=lens.resident; for(auto& c:upper) c=static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  require(s.ambientText.rfind(upper+":",0)==0,"overlap press talks to the resident");
 }
 // Plaque-only and WooBox-only points still prompt and read/inspect.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::ShrewsburyStreet);
  s.world.walkers[0].x=-4.2f; s.world.walkers[0].z=4.2f; // griffins plaque, outside Valerie lens
  settle(s);
  require(s.explorationGuideText(1).find("Press Confirm to read East Park Griffins")!=std::string::npos,"plaque-only prompt still reads the plaque");
  press(s);
  require(s.ambientText.find("East Park Griffins")!=std::string::npos,"plaque-only press still examines the plaque");
 }
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::ElmPark);
  s.world.walkers[0].x=4.2f; s.world.walkers[0].z=4.8f; // Elm Park WooBox, outside Tessa lens
  settle(s);
  require(s.explorationGuideText(1).find("Press Confirm to inspect WooBox")!=std::string::npos,"WooBox-only prompt still inspects the box");
  press(s);
  require(s.ambientText.find("WOOBOX")!=std::string::npos,"WooBox-only press still inspects the box");
 }
 // --- Session drive: recognition reaches the ambient banner. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon);
  s.world.walkers[0].x=3.5f; s.world.walkers[0].z=-0.5f; // Ruth
  settle(s);
  for(int t=1;t<=5;t++) {
   press(s);
   const bool has=s.ambientText.find(walkupRecognitionLine(0))!=std::string::npos;
   require(has==(t==4),"Ruth recognition reaches the banner on the return talk");
   s.step(idle(),1);
  }
 }
 std::cout<<"named_npc_depth checks="<<checks<<"\n";
 return 0;
}
