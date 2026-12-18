// Historical NPCs tests (Historical Worcester M16): the Southbridge
// Street locals know their street (a comment for a discovered site,
// told once, else a hint for an undiscovered one), the RTHISTNPC 1
// record, the Session wiring, and the RecognizedMural memory fact:
// talking to a roster NPC after examining the Totality wall records it
// and the mural dialogue line fires once, below every subject-specific
// line.
#include "../gameplay/historical_npcs.h"
#include "../gameplay/npc_memory.h"
#include "../gameplay/session.h"
#include "../gameplay/conversations.h"
#include <cstdlib>
#include <iostream>
#include <string>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"historical-npcs assertion failed: "<<message<<"\n"; std::exit(1); } }
bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
using namespace ramen;
using Inputs=std::array<Input,12>;
Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
Session ready() { Session s; s.opening=MarketOpening::afterOrder(); s.arena.setPresence(15); for(auto& p:s.arena.players) p.health=0; s.fortune.campaign=true; s.fortune.page=3; s.beginExploration(15); return s; }
void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
void talkTo(Session& s,float x,float z) {
 s.world.walkers[0].x=x; s.world.walkers[0].z=z;
 // D18: Confirm on a paged line turns the page; these talks test the next line, so the last one has run out.
 if(s.ambientPaging()) { s.ambientText.clear(); s.ambientTextTicks=0; }
 auto talk=idle(); talk[0].interact=true; s.step(talk,15);
 for(int i=0;i<5;i++) s.step(idle(),15); // release the button, clear the hold
}
void completeWall(Session& s) {
 s.world.walkers[0].x=0.f; s.world.walkers[0].z=-2.f; // stand at the wall
 for(int e=0;e<5;e++) {
  if(e>0) {
   // Confirm where you pressed reads the rest of a wall fact before the next examine.
   for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); }
   for(int i=0;i<250;i++) s.step(idle(),15);
  }
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
 }
}
} // namespace
int main() {
 // --- The knowledge table: every site resolves, every local knows one or two sites, every site is known ---
 require(validHistoricalNpcKnowledge(),"the knowledge table is valid: resolvable sites, one or two sites per local, every site known, comments carry their fact anchor, hints never give it away");
 require(kHistoricalNpcKnowledgeCount==8,"eight knowledge entries: four locals, two sites each");
 require(historicalNpcKnowledgeCount(SouthbridgeNpcId::JuneCook)==2 && historicalNpcKnowledgeCount(SouthbridgeNpcId::RosaFormer)==2 && historicalNpcKnowledgeCount(SouthbridgeNpcId::TomasLineCook)==2 && historicalNpcKnowledgeCount(SouthbridgeNpcId::EddieRegular)==2,"every local knows exactly two sites");
 require(historicalNpcSiteKnowerCount("miss_ramen")==3,"three locals know the diner");
 require(historicalNpcSiteKnowerCount("totality")==3,"three locals know the wall");
 require(historicalNpcSiteKnowerCount("bettys")==2,"two locals know Betty's");
 require(historicalNpcSiteKnowerCount("nope")==0 && historicalNpcSiteKnowerCount(nullptr)==0,"an unknown site has no knowers");
 // Every comment carries its verified fact anchor, and no hint gives the fact away.
 for(const auto& k:kHistoricalNpcKnowledge) {
  require(contains(k.comment,k.factAnchor),"the comment carries its verified fact anchor");
  require(!contains(k.hint,k.factAnchor),"the hint never gives the fact away");
  require(!contains(k.hint,"1948") && !contains(k.hint,"2017") && !contains(k.hint,"350"),"no hint carries any site's verified fact");
 }
 require(contains(kHistoricalNpcKnowledge[0].comment,"1948"),"June's diner comment carries 1948");
 require(contains(kHistoricalNpcKnowledge[1].comment,"2017"),"June's wall comment carries 2017");
 require(contains(kHistoricalNpcKnowledge[3].comment,"350 Southbridge"),"Rosa's Betty's comment carries the address");
 // --- remarkFor: comments first, told once, then hints, then silence ---
 {
  HistoricalNpcs h; HistoricalMap m;
  const char* juneHint=h.remarkFor(SouthbridgeNpcId::JuneCook,m);
  require(juneHint!=nullptr && contains(juneHint,"car yet"),"June hints at the undiscovered diner");
  const char* juneHintAgain=h.remarkFor(SouthbridgeNpcId::JuneCook,m);
  require(juneHintAgain!=nullptr && contains(juneHintAgain,"car yet"),"the hint repeats while nothing is discovered");
  require(h.toldMask==0,"a hint never marks anything told");
  m.discover("totality");
  const char* first=h.remarkFor(SouthbridgeNpcId::JuneCook,m);
  require(first!=nullptr && contains(first,"2017"),"a discovered site gets its comment before any hint");
  require(h.told(1),"June's wall comment is marked told");
  const char* second=h.remarkFor(SouthbridgeNpcId::JuneCook,m);
  require(second!=nullptr && contains(second,"car yet"),"the comment is told once; the next talk hints at the undiscovered diner");
  m.discover("miss_ramen");
  const char* third=h.remarkFor(SouthbridgeNpcId::JuneCook,m);
  require(third!=nullptr && contains(third,"1948"),"the diner comment follows once the diner is discovered");
  require(h.remarkFor(SouthbridgeNpcId::JuneCook,m)==nullptr,"June has nothing left to say about the street once both comments are told");
  // Per-local independence: June's told bits do not touch Rosa.
  const char* rosa=h.remarkFor(SouthbridgeNpcId::RosaFormer,m);
  require(rosa!=nullptr && contains(rosa,"1948"),"Rosa still owes her own diner comment");
  m.discover("bettys");
  const char* eddie=h.remarkFor(SouthbridgeNpcId::EddieRegular,m);
  require(eddie!=nullptr && contains(eddie,"350 Southbridge"),"Eddie comments on Betty's once it is discovered");
  const char* eddieWall=h.remarkFor(SouthbridgeNpcId::EddieRegular,m);
  require(eddieWall!=nullptr && contains(eddieWall,"2017"),"Eddie's second comment is the wall, discovered but not yet told");
  require(h.remarkFor(SouthbridgeNpcId::EddieRegular,m)==nullptr,"Eddie has nothing left once both his comments are told");
 }
 // --- RTHISTNPC 1: round-trip, tamper, wrong version/magic, bounds ---
 {
  HistoricalNpcs h; HistoricalMap m; m.discover("totality");
  h.remarkFor(SouthbridgeNpcId::JuneCook,m); // tells the wall comment, bit 1
  const auto saved=saveHistoricalNpcs(h);
  require(saved.rfind("RTHISTNPC 1 ",0)==0,"the record carries the RTHISTNPC 1 magic");
  HistoricalNpcs restored;
  require(loadHistoricalNpcs(saved,restored),"the record restores");
  require(restored.toldMask==h.toldMask && restored.told(1) && !restored.told(0),"the restored mask matches");
  const char* afterRestore=restored.remarkFor(SouthbridgeNpcId::JuneCook,m);
  require(afterRestore!=nullptr && contains(afterRestore,"car yet") && !contains(afterRestore,"2017"),"the restored state hints at the undiscovered diner instead of repeating the told wall comment");
  std::string tampered=saved; tampered[tampered.size()-1]=tampered[tampered.size()-1]=='9'?'8':'9';
  require(!loadHistoricalNpcs(tampered,restored),"a tampered payload is rejected");
  require(!loadHistoricalNpcs("RTHISTNPC 2 0\n0",restored),"a wrong-version record is rejected");
  require(!loadHistoricalNpcs("RTSBNPC 1 0\n0",restored),"the locals record's magic is rejected");
  require(!loadHistoricalNpcs("RTHISTNPC 1 0",restored),"a record without a payload is rejected");
  const std::string outOfRange="RTHISTNPC 1 "+std::to_string(mealHash("256"))+"\n256";
  require(!loadHistoricalNpcs(outOfRange,restored),"a mask past the eighth entry is rejected");
  require(!loadHistoricalNpcs(std::string(2000,'x'),restored),"an oversized record is rejected");
  HistoricalNpcs fresh;
  require(loadHistoricalNpcs(saveHistoricalNpcs(fresh),restored) && restored.toldMask==0,"an empty record restores empty");
 }
 // --- memoryDialogue: the mural line fires once, below subject-specific lines ---
 {
  const NpcDialogueSnapshot noSnap{};
  NpcMemoryStore d;
  require(recordFact(d,MemorySubject::Vance,NpcFact::ExposedDeception,NpcKnowledgeSource::Quest,-1,1),"the Vance evidence fact records");
  require(recordFact(d,MemorySubject::Vance,NpcFact::RecognizedMural,NpcKnowledgeSource::Direct,-1,1),"the mural fact records for Vance");
  const auto vLine=memoryDialogue(d,MemorySubject::Vance,noSnap);
  require(vLine.line!=nullptr && contains(vLine.line,"asking questions"),"the Vance evidence line still wins over the mural line");
  NpcMemoryStore c;
  require(recordFact(c,MemorySubject::Cook,NpcFact::RecognizedMural,NpcKnowledgeSource::Direct,-1,1),"the mural fact records for the cook");
  const auto cLine=memoryDialogue(c,MemorySubject::Cook,noSnap);
  require(cLine.line!=nullptr && cLine.priority==DialoguePriority::Recent && contains(cLine.line,"Totality"),"the mural line fires for the cook when nothing else applies");
  require(cLine.factUsed==NpcFact::RecognizedMural,"the mural line names its fact");
  acknowledgeFact(c,MemorySubject::Cook,NpcFact::RecognizedMural);
  require(memoryDialogue(c,MemorySubject::Cook,noSnap).line==nullptr,"the acknowledged mural line falls through to the roster rotation");
  NpcMemoryStore cv;
  require(recordFact(cv,MemorySubject::Cook,NpcFact::SawGoldenVictory,NpcKnowledgeSource::Witnessed,-1,1),"the victory fact records");
  require(recordFact(cv,MemorySubject::Cook,NpcFact::RecognizedMural,NpcKnowledgeSource::Direct,-1,1),"the mural fact records alongside the victory");
  require(contains(memoryDialogue(cv,MemorySubject::Cook,noSnap).line,"After the chicken"),"the cook victory line still wins over the mural line");
  NpcMemoryStore st;
  require(recordFact(st,MemorySubject::Stuggle,NpcFact::MetBefore,NpcKnowledgeSource::Direct,-1,1),"the Stuggle meeting records");
  require(recordFact(st,MemorySubject::Stuggle,NpcFact::RecognizedMural,NpcKnowledgeSource::Direct,-1,1),"the mural fact records for Stuggle");
  require(contains(memoryDialogue(st,MemorySubject::Stuggle,noSnap).line,"APPEAL"),"the Stuggle repeat line still wins over the mural line");
  acknowledgeFact(st,MemorySubject::Stuggle,NpcFact::MetBefore);
  require(contains(memoryDialogue(st,MemorySubject::Stuggle,noSnap).line,"Totality"),"the mural line fires for Stuggle once the repeat line is acknowledged");
  NpcMemoryStore me;
  require(recordFact(me,MemorySubject::Mira,NpcFact::RecognizedMural,NpcKnowledgeSource::Direct,-1,1),"the mural fact can be stored for Mira");
  const NpcDialogueSnapshot midSnap{}; // coupleMidConversation false
  require(memoryDialogue(me,MemorySubject::Mira,midSnap).line==nullptr,"Mira never gets a mural line: the winter silence stays intact");
  NpcDialogueSnapshot busySnap{}; busySnap.coupleMidConversation=true;
  const auto silent=memoryDialogue(me,MemorySubject::Mira,busySnap);
  require(silent.line==nullptr && silent.silent,"Mira stays silent mid-conversation");
  NpcMemoryStore e;
  require(recordFact(e,MemorySubject::EmbeddedEngineer,NpcFact::RecognizedMural,NpcKnowledgeSource::Direct,-1,1),"the mural fact records for the engineer");
  require(contains(memoryDialogue(e,MemorySubject::EmbeddedEngineer,noSnap).line,"Totality"),"the engineer gets the mural line when no quest line applies");
 }
 // --- Session: June hints, then comments once the wall is examined ---
 {
  Session s; exploreIn(s,AreaId::SouthbridgeStreet);
  s.clock.minuteOfDay=12*60; s.step(idle(),15); // noon, clear the post-enter hold
  talkTo(s,-2.5f,-2.f);
  require(contains(s.ambientText,"June (Miss Ramen cook)") && contains(s.ambientText,"#812"),"June's line is shown");
  require(contains(s.ambientText,"haven't really looked at the car"),"June hints at the undiscovered diner on the first talk");
  talkTo(s,-2.5f,-2.f);
  require(contains(s.ambientText,"haven't really looked at the car"),"the hint repeats while the diner stays undiscovered");
  completeWall(s);
  require(s.totalityWall.sequenceComplete,"five examines complete the wall sequence");
  s.step(idle(),15); // the map sync runs before the press is routed, so discovery lands on the next frame
  require(s.historicalMap.discovered("totality"),"the completed wall is on the historical map");
  s.clock.minuteOfDay=12*60; s.step(idle(),15); // the wall sequence took hours; back to noon so June is present
  talkTo(s,-2.5f,-2.f);
  require(contains(s.ambientText,"2017"),"June comments on the wall once it is discovered");
  require(contains(s.ambientText,"Kai Griffiths"),"the comment names the verified artists");
  talkTo(s,-2.5f,-2.f);
  require(!contains(s.ambientText,"2017"),"the wall comment is told once; the next talk falls back to the diner hint");
  require(contains(s.ambientText,"haven't really looked at the car"),"the fallback is the undiscovered diner's hint");
  // RTHISTNPC round-trips through the Session restore trio.
  const auto saved=saveHistoricalNpcs(s.historicalNpcs);
  s.beginHistoricalNpcsRestore();
  require(s.restoreHistoricalNpcs(saved),"the Session restore trio accepts the record");
  require(s.historicalNpcs.told(1) && !s.historicalNpcs.told(0),"the restored record keeps the told wall comment");
 }
 // --- Session: talking to Mara after the wall records RecognizedMural and shows the line once ---
 {
  Session s; exploreIn(s,AreaId::SouthbridgeStreet);
  s.clock.minuteOfDay=12*60; s.step(idle(),15);
  completeWall(s);
  require(s.totalityWall.sequenceComplete,"the wall is complete before the Market talk");
  s.step(idle(),15);
  s.world.area=AreaId::Market; s.clock.minuteOfDay=12*60; s.step(idle(),15); // Mara is present 08:00-16:00
  talkTo(s,0.f,-0.5f); // A10: the ring outside the cook chat disc
  require(contains(s.ambientText,"Mara"),"talking to Mara shows her line");
  require(contains(s.ambientText,"Totality"),"Mara recognizes the mural on the first talk after the wall");
  require(knowsFact(s.npcMemory,MemorySubject::Mara,NpcFact::RecognizedMural),"talking to Mara after the wall records RecognizedMural");
  talkTo(s,0.f,-0.5f); // A10: the ring outside the cook chat disc
  require(!contains(s.ambientText,"Totality"),"the mural line fires once; the next talk is Mara's ordinary rotation");
  require(knowsFact(s.npcMemory,MemorySubject::Mara,NpcFact::RecognizedMural),"the fact stays recorded after the line is acknowledged");
 }
 // --- Session: the wall must be examined first; no mural line without it ---
 {
  Session s; exploreIn(s,AreaId::Market);
  s.clock.minuteOfDay=12*60; s.step(idle(),15);
  talkTo(s,0.f,-0.5f); // A10: the ring outside the cook chat disc
  require(!contains(s.ambientText,"Totality"),"Mara has no mural line before the wall is examined");
  require(!knowsFact(s.npcMemory,MemorySubject::Mara,NpcFact::RecognizedMural),"no mural fact is recorded before the wall is examined");
 }
 // --- Session: the cook chat records RecognizedMural and shows it after the victory and usual lines ---
 {
  Session ck=ready(); ck.progress.openingVictory=true; ck.totalityWall.sequenceComplete=true; ck.world.walkers[0]={0,-2.4f};
  require(ck.openNpcChat(15),"the cook chat opens at the counter");
  require(contains(chatText(ck.chats),"After the chicken"),"the cook victory line still fires first");
  ck.chats.close();
  require(ck.openNpcChat(15),"the cook chat reopens");
  require(contains(chatText(ck.chats),"Four ajitama again?") && !contains(chatText(ck.chats),"After the chicken"),"the cook usual-order line follows the victory line");
  ck.chats.close();
  require(ck.openNpcChat(15),"the cook chat opens a third time");
  require(contains(chatText(ck.chats),"Totality"),"the mural line fires once the victory and usual lines are acknowledged");
  require(knowsFact(ck.npcMemory,MemorySubject::Cook,NpcFact::RecognizedMural),"the cook chat records RecognizedMural");
  ck.chats.close();
  require(ck.openNpcChat(15),"the cook chat opens a fourth time");
  require(!contains(chatText(ck.chats),"Totality"),"the mural line fires once in the cook chat too");
 }
 std::cout<<"historical_npcs: "<<checks<<" checks passed\n";
 return 0;
}
