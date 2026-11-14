#include "gameplay/session.h"
#include "gameplay/npc_memory.h"
#include "gameplay/hospital.h"
#include "gameplay/narrative.h"
#include "gameplay/winter_romance.h"
#include "gameplay/conversations.h"
#include <iostream>
#include <cstdlib>
#include <sstream>
#include <string>
namespace {
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"npc_memory assertion failed: "<<why<<'\n'; std::exit(1); } }
using Inputs=std::array<ramen::Input,12>;
Inputs idle() { Inputs in{}; for(auto& p:in) p.connected=true; return in; }
ramen::Session ready() { ramen::Session s; s.opening=ramen::MarketOpening::afterOrder(); s.arena.setPresence(15); for(auto& p:s.arena.players) p.health=0; s.fortune.campaign=true; s.fortune.page=3; s.beginExploration(15); return s; }
}
int main() {
 using namespace ramen;
 // Tiers and the stable registry: 18 authored subjects, unique ids, no
 // Background subject (Tier 0 creates no record by construction).
 for(int i=0;i<kMemorySubjectCount;i++) {
  const auto s=static_cast<MemorySubject>(i);
  const std::string id=memorySubjectId(s);
  require(id.rfind("npc.",0)==0,"every subject has a stable npc. id");
  for(int j=i+1;j<kMemorySubjectCount;j++) require(id!=memorySubjectId(static_cast<MemorySubject>(j)),"stable ids are unique");
  require(memorySubjectTier(s)!=NpcMemoryTier::Background,"no authored subject is Background");
 }
 require(std::string(memorySubjectId(MemorySubject::Count)).empty(),"Count is not a subject");
 require(memorySubjectTier(MemorySubject::Mira)==NpcMemoryTier::StoryCritical,"Mira is story-critical");
 require(memorySubjectTier(MemorySubject::Eli)==NpcMemoryTier::StoryCritical,"Eli is story-critical");
 require(memorySubjectTier(MemorySubject::Cook)==NpcMemoryTier::Familiar,"the Steam Lantern cook is familiar");
 require(memorySubjectTier(MemorySubject::Stuggle)==NpcMemoryTier::Familiar,"the Stuggle Brother is familiar");
 require(memorySubjectTier(MemorySubject::EmbeddedEngineer)==NpcMemoryTier::Significant,"the Technocopia engineer is significant");
 require(memorySubjectTier(MemorySubject::Okafor)==NpcMemoryTier::Significant,"Chef Okafor is significant");
 require(memorySubjectTier(MemorySubject::Vance)==NpcMemoryTier::Significant,"Vance is significant");
 require(memorySubjectTier(MemorySubject::Mara)==NpcMemoryTier::Familiar,"Mara is familiar");
 require(factIsSingleKnownBit(NpcFact::Introduced),"a single known fact bit validates");
 require(!factIsSingleKnownBit(NpcFact::None),"None is not a recordable fact");
 require(!factIsSingleKnownBit(static_cast<NpcFact>(1u<<16)),"an unknown fact bit is rejected");
 require(factSourceMask(NpcFact::None)==0 && factSourceMask(NpcFact::KnowsAdoption)==0,"None and derived facts have no recordable source");
 // Facts and events: valid records, wrong sources, derived facts, rumors.
 NpcMemoryStore store;
 require(!knowsFact(store,MemorySubject::Cook,NpcFact::Introduced),"an empty store knows nothing");
 require(recordFact(store,MemorySubject::Cook,NpcFact::Introduced,NpcKnowledgeSource::Direct,0,1),"record Introduced for P1");
 require(knowsFact(store,MemorySubject::Cook,NpcFact::Introduced),"the Introduced fact is known");
 require(introducedTo(store,MemorySubject::Cook,0),"P1 is introduced");
 require(!introducedTo(store,MemorySubject::Cook,1),"P2 is not introduced by P1's introduction");
 const auto dupBefore=saveNpcMemory(store);
 require(recordFact(store,MemorySubject::Cook,NpcFact::Introduced,NpcKnowledgeSource::Direct,0,1),"a duplicate record is accepted");
 require(saveNpcMemory(store)==dupBefore,"a duplicate record changes nothing");
 require(!recordFact(store,MemorySubject::Cook,NpcFact::Introduced,NpcKnowledgeSource::Quest,0,1),"Introduced cannot come from a quest");
 require(!recordFact(store,MemorySubject::Cook,NpcFact::HelpedResearch,NpcKnowledgeSource::Direct,0,1),"HelpedResearch cannot come from direct talk");
 require(!recordFact(store,MemorySubject::Mira,NpcFact::KnowsAdoption,NpcKnowledgeSource::Direct,-1,1),"the derived adoption fact is never stored");
 require(!recordFact(store,MemorySubject::Mira,NpcFact::KnowsHousehold,NpcKnowledgeSource::Direct,-1,1),"the derived household fact is never stored");
 require(!recordFact(store,MemorySubject::Cook,static_cast<NpcFact>(1u<<16),NpcKnowledgeSource::Direct,-1,1),"an unknown fact bit is never stored");
 require(!recordFact(store,MemorySubject::Cook,NpcFact::None,NpcKnowledgeSource::Direct,-1,1),"None is never stored");
 require(!recordFact(store,MemorySubject::Count,NpcFact::Introduced,NpcKnowledgeSource::Direct,-1,1),"an invalid subject is rejected");
 require(!recordFact(store,MemorySubject::Cook,NpcFact::Introduced,NpcKnowledgeSource::Direct,12,1),"player 12 does not exist");
 require(!recordFact(store,MemorySubject::Cook,NpcFact::Introduced,NpcKnowledgeSource::Direct,-2,1),"player -2 does not exist");
 require(!recordFact(store,MemorySubject::Cook,NpcFact::Introduced,NpcKnowledgeSource::Direct,-1,-1),"a negative day is rejected");
 require(recordFact(store,MemorySubject::Cook,NpcFact::SawGoldenVictory,NpcKnowledgeSource::Rumor,-1,1),"a rumor records as a belief");
 require(believesFact(store,MemorySubject::Cook,NpcFact::SawGoldenVictory),"a rumored victory is believed, not known");
 require(!knowsFact(store,MemorySubject::Cook,NpcFact::SawGoldenVictory),"a rumored victory is not known");
 NpcDialogueSnapshot noSnap{};
 require(memoryDialogue(store,MemorySubject::Cook,noSnap).line==nullptr,"a rumored victory alone never triggers the victory line");
 require(recordFact(store,MemorySubject::Cook,NpcFact::SawGoldenVictory,NpcKnowledgeSource::Witnessed,-1,1),"a witnessed victory overwrites the rumor");
 require(knowsFact(store,MemorySubject::Cook,NpcFact::SawGoldenVictory),"the established victory is known");
 require(!believesFact(store,MemorySubject::Cook,NpcFact::SawGoldenVictory),"the established fact clears the rumor flag");
 require(!acknowledgedFact(store,MemorySubject::Cook,NpcFact::SawGoldenVictory),"the victory is not yet acknowledged");
 require(acknowledgeFact(store,MemorySubject::Cook,NpcFact::SawGoldenVictory),"acknowledge the known victory");
 require(acknowledgedFact(store,MemorySubject::Cook,NpcFact::SawGoldenVictory),"the victory is acknowledged");
 require(!acknowledgeFact(store,MemorySubject::Cook,NpcFact::KnowsUsualOrder),"an unknown fact cannot be acknowledged");
 // Dialogue selection: Vance, the engineer, the cook, the Stuggle Brother.
 NpcMemoryStore d;
 require(memoryDialogue(d,MemorySubject::Vance,noSnap).line==nullptr,"Vance has no evidence line before the investigation");
 NpcDialogueSnapshot evSnap{}; evSnap.ownerEvidence=true;
 const auto vLine=memoryDialogue(d,MemorySubject::Vance,evSnap);
 require(vLine.line!=nullptr && std::string(vLine.line)==kVanceEvidenceLine && vLine.priority==DialoguePriority::Unresolved && vLine.factUsed==NpcFact::ExposedDeception,"the Vance evidence line fires from the authoritative roster state");
 NpcMemoryStore d2;
 require(recordFact(d2,MemorySubject::Vance,NpcFact::ExposedDeception,NpcKnowledgeSource::Quest,-1,1),"record the Vance evidence fact");
 require(memoryDialogue(d2,MemorySubject::Vance,noSnap).line!=nullptr,"the stored evidence fact fires the line too");
 require(acknowledgeFact(d2,MemorySubject::Vance,NpcFact::ExposedDeception),"acknowledge the evidence line");
 require(memoryDialogue(d2,MemorySubject::Vance,noSnap).line==nullptr,"the acknowledged Vance line falls through to the roster rotation");
 // Feel Alive D2: Dev's aftermath line. It needs the exposure recorded
 // for Dev AND Vance's line already acknowledged, and it falls through
 // once Dev's own acknowledgement lands. A new day re-arms both, so
 // the ordering (Vance first, then Dev) is preserved across days.
 NpcMemoryStore dd0;
 require(memoryDialogue(dd0,MemorySubject::Dev,noSnap).line==nullptr,"Dev has no aftermath line before the investigation");
 require(recordFact(dd0,MemorySubject::Dev,NpcFact::ExposedDeception,NpcKnowledgeSource::Quest,-1,1),"record the exposure for Dev");
 require(memoryDialogue(dd0,MemorySubject::Dev,noSnap).line==nullptr,"Dev stays quiet until Vance has been confronted");
 require(recordFact(dd0,MemorySubject::Vance,NpcFact::ExposedDeception,NpcKnowledgeSource::Quest,-1,1),"record the exposure for Vance");
 require(memoryDialogue(dd0,MemorySubject::Dev,noSnap).line==nullptr,"Dev stays quiet until Vance's line has been heard");
 require(acknowledgeFact(dd0,MemorySubject::Vance,NpcFact::ExposedDeception),"acknowledge Vance's line");
 const auto devLine=memoryDialogue(dd0,MemorySubject::Dev,noSnap);
 require(devLine.line!=nullptr && std::string(devLine.line)==kDevEvidenceLine && devLine.priority==DialoguePriority::QuestOutcome && devLine.factUsed==NpcFact::ExposedDeception,"Dev's aftermath line fires after the confrontation");
 require(acknowledgeFact(dd0,MemorySubject::Dev,NpcFact::ExposedDeception),"acknowledge Dev's line");
 require(memoryDialogue(dd0,MemorySubject::Dev,noSnap).line==nullptr,"the acknowledged Dev line falls through to the roster rotation");
 advanceMemoryDay(dd0,2);
 require(memoryDialogue(dd0,MemorySubject::Dev,noSnap).line==nullptr,"a new day re-arms both lines, so Dev waits for Vance again");
 require(acknowledgeFact(dd0,MemorySubject::Vance,NpcFact::ExposedDeception),"Vance's line is heard again on the new day");
 require(memoryDialogue(dd0,MemorySubject::Dev,noSnap).line!=nullptr,"Dev's aftermath line re-arms after Vance is heard again");
 NpcMemoryStore e;
 require(recordFact(e,MemorySubject::EmbeddedEngineer,NpcFact::QuestCompleted,NpcKnowledgeSource::Quest,-1,1),"record the completed research");
 NpcDialogueSnapshot engSnap{}; engSnap.ramenExeStage=3;
 const auto eLine=memoryDialogue(e,MemorySubject::EmbeddedEngineer,engSnap);
 require(eLine.line!=nullptr && std::string(eLine.line)==kEngineerFixedLine && eLine.variantToNote==1,"engineer line A: the controller is fixed");
 require(acknowledgeFact(e,MemorySubject::EmbeddedEngineer,NpcFact::QuestCompleted),"acknowledge line A");
 require(noteMemoryVariant(e,MemorySubject::EmbeddedEngineer,1),"note variant 1");
 require(memoryDialogue(e,MemorySubject::EmbeddedEngineer,engSnap).line==nullptr,"acknowledged line A stays silent until a new day");
 advanceMemoryDay(e,2);
 const auto eLine2=memoryDialogue(e,MemorySubject::EmbeddedEngineer,engSnap);
 require(eLine2.line!=nullptr && std::string(eLine2.line)==kEngineerRecipeLine && eLine2.variantToNote==2,"engineer line B on the next day");
 require(acknowledgeFact(e,MemorySubject::EmbeddedEngineer,NpcFact::QuestCompleted),"acknowledge line B");
 require(noteMemoryVariant(e,MemorySubject::EmbeddedEngineer,2),"note variant 2");
 advanceMemoryDay(e,3);
 require(memoryDialogue(e,MemorySubject::EmbeddedEngineer,engSnap).line==nullptr,"the engineer has nothing new after line B");
 require(knowsFact(e,MemorySubject::EmbeddedEngineer,NpcFact::QuestCompleted),"permanent facts survive a day advance");
 NpcMemoryStore c; NpcDialogueSnapshot cookSnap{}; cookSnap.goldenVictory=true;
 const auto cLine=memoryDialogue(c,MemorySubject::Cook,cookSnap);
 require(cLine.line!=nullptr && std::string(cLine.line)==kCookVictoryLine && cLine.priority==DialoguePriority::QuestOutcome,"the cook victory line fires after the opening win");
 require(recordFact(c,MemorySubject::Cook,NpcFact::SawGoldenVictory,NpcKnowledgeSource::Witnessed,-1,1),"record the witnessed victory");
 require(recordFact(c,MemorySubject::Cook,NpcFact::KnowsUsualOrder,NpcKnowledgeSource::Direct,-1,1),"record the usual order");
 require(recordFact(c,MemorySubject::Cook,NpcFact::MetBefore,NpcKnowledgeSource::Direct,-1,1),"record the meeting");
 require(acknowledgeFact(c,MemorySubject::Cook,NpcFact::SawGoldenVictory),"acknowledge the victory line");
 const auto cLine2=memoryDialogue(c,MemorySubject::Cook,cookSnap);
 require(cLine2.line!=nullptr && std::string(cLine2.line)==kCookUsualLine && cLine2.priority==DialoguePriority::Recent,"the cook usual-order line follows the victory line");
 require(acknowledgeFact(c,MemorySubject::Cook,NpcFact::KnowsUsualOrder),"acknowledge the usual-order line");
 require(memoryDialogue(c,MemorySubject::Cook,cookSnap).line==nullptr,"the cook returns to the ordinary rotation after both lines");
 NpcMemoryStore st;
 require(memoryDialogue(st,MemorySubject::Stuggle,noSnap).line==nullptr,"the Stuggle Brother has no memory line before meeting");
 require(recordFact(st,MemorySubject::Stuggle,NpcFact::MetBefore,NpcKnowledgeSource::Direct,-1,1),"record the meeting");
 const auto stLine=memoryDialogue(st,MemorySubject::Stuggle,noSnap);
 require(stLine.line!=nullptr && std::string(stLine.line)==kStuggleRepeatLine,"the Stuggle repeat line fires on a later encounter");
 require(acknowledgeFact(st,MemorySubject::Stuggle,NpcFact::MetBefore),"acknowledge the repeat line");
 require(memoryDialogue(st,MemorySubject::Stuggle,noSnap).line==nullptr,"the acknowledged repeat line falls through");
 // Phase 7: AttendedPerformance is witnessed, never direct, and its line
 // fires before the repeat line (the more specific memory first).
 NpcMemoryStore perf;
 require(!recordFact(perf,MemorySubject::Stuggle,NpcFact::AttendedPerformance,NpcKnowledgeSource::Direct,-1,1),"attending is witnessed, not direct");
 require(recordFact(perf,MemorySubject::Stuggle,NpcFact::AttendedPerformance,NpcKnowledgeSource::Witnessed,-1,1),"record attending the VIBE CHECK");
 require(recordFact(perf,MemorySubject::Stuggle,NpcFact::MetBefore,NpcKnowledgeSource::Direct,-1,1),"record the meeting");
 const auto perfLine=memoryDialogue(perf,MemorySubject::Stuggle,noSnap);
 require(perfLine.line!=nullptr && std::string(perfLine.line)==kStugglePerformanceLine && perfLine.priority==DialoguePriority::Recent && perfLine.factUsed==NpcFact::AttendedPerformance,"the performance line fires before the repeat line");
 require(acknowledgeFact(perf,MemorySubject::Stuggle,NpcFact::AttendedPerformance),"acknowledge the performance line");
 const auto perfLine2=memoryDialogue(perf,MemorySubject::Stuggle,noSnap);
 require(perfLine2.line!=nullptr && std::string(perfLine2.line)==kStuggleRepeatLine,"the repeat line follows the performance line");
 require(acknowledgeFact(perf,MemorySubject::Stuggle,NpcFact::MetBefore),"acknowledge the repeat line");
 require(memoryDialogue(perf,MemorySubject::Stuggle,noSnap).line==nullptr,"both Stuggle lines acknowledged, the ordinary rotation resumes");
 require(memoryDialogue(d,MemorySubject::Mara,noSnap).line==nullptr,"Mara's roster rotation stands; no memory override");
 require(memoryDialogue(d,MemorySubject::Okafor,noSnap).line==nullptr,"Okafor has no memory override");
 require(memoryDialogue(d,MemorySubject::Priya,noSnap).line==nullptr,"Priya has no memory override");
 NpcDialogueSnapshot midSnap{}; midSnap.coupleMidConversation=true;
 const auto mLine=memoryDialogue(d,MemorySubject::Mira,midSnap);
 require(mLine.line==nullptr && mLine.silent && mLine.priority==DialoguePriority::RequiredStory,"Mira and Eli stay silent mid-conversation");
 require(memoryDialogue(d,MemorySubject::Mira,noSnap).line==nullptr && !memoryDialogue(d,MemorySubject::Mira,noSnap).silent,"Mira's winter module owns her text otherwise");
 require(memoryDialogue(d,MemorySubject::Eli,midSnap).silent,"Eli stays silent mid-conversation too");
 // Multiplayer: party-wide facts versus character-specific introductions.
 NpcMemoryStore mp;
 require(recordFact(mp,MemorySubject::Mara,NpcFact::Introduced,NpcKnowledgeSource::Direct,0,1),"P1 introduces herself to Mara");
 require(introducedTo(mp,MemorySubject::Mara,0),"P1 is introduced");
 require(!introducedTo(mp,MemorySubject::Mara,1),"P2 is not introduced by P1's introduction");
 require(knowsFact(mp,MemorySubject::Mara,NpcFact::Introduced),"the party-wide Introduced fact is set");
 require(recordFact(mp,MemorySubject::Mara,NpcFact::Introduced,NpcKnowledgeSource::Direct,1,1),"P2 introduces himself too");
 require(introducedTo(mp,MemorySubject::Mara,1),"P2 is introduced after his own introduction");
 require(recordFact(mp,MemorySubject::EmbeddedEngineer,NpcFact::HelpedResearch,NpcKnowledgeSource::Quest,2,1),"P3 helped the engineer");
 require((mp.records[static_cast<std::size_t>(MemorySubject::EmbeddedEngineer)].helpedMask&(1u<<2))!=0,"P3 is recorded as the helper");
 require((mp.records[static_cast<std::size_t>(MemorySubject::EmbeddedEngineer)].helpedMask&(1u<<0))==0,"P1 did not help");
 // Persistence: RTNPCMEM 1 roundtrip, corruption, bounds.
 NpcMemoryStore p;
 recordFact(p,MemorySubject::Mara,NpcFact::Introduced,NpcKnowledgeSource::Direct,0,1);
 recordFact(p,MemorySubject::Mara,NpcFact::MetBefore,NpcKnowledgeSource::Direct,-1,1);
 recordFact(p,MemorySubject::Vance,NpcFact::ExposedDeception,NpcKnowledgeSource::Quest,-1,3);
 acknowledgeFact(p,MemorySubject::Vance,NpcFact::ExposedDeception);
 noteMemoryVariant(p,MemorySubject::EmbeddedEngineer,2);
 const auto saved=saveNpcMemory(p);
 NpcMemoryStore loaded;
 require(loadNpcMemory(saved,loaded),"RTNPCMEM roundtrip loads");
 require(saveNpcMemory(loaded)==saved,"RTNPCMEM roundtrip is exact");
 NpcMemoryStore fresh;
 require(loadNpcMemory(saveNpcMemory(fresh),loaded),"an empty record loads");
 require(!knowsFact(loaded,MemorySubject::Mara,NpcFact::Introduced),"an empty record knows nothing");
 for(std::size_t i=0;i<saved.size();i++) { auto bad=saved; bad[i]=bad[i]=='8'?'7':'8'; NpcMemoryStore dst=p; require(!loadNpcMemory(bad,dst) && saveNpcMemory(dst)==saved,"corrupt RTNPCMEM rejected without mutating the store"); }
 require(!loadNpcMemory("",loaded),"an empty record is rejected");
 require(!loadNpcMemory("RTNPCMEM 2 0\n",loaded),"a wrong version is rejected");
 require(!loadNpcMemory(std::string(4097,'x'),loaded),"an oversized record is rejected");
 require(!loadNpcMemory("RTNPCMEM 1 0\n0",loaded),"a truncated record is rejected");
 { std::ostringstream bad; bad.imbue(std::locale::classic()); for(int i=0;i<18;i++) bad<<"65536 0 0 0 0 0 0 "; const auto payload=bad.str(); require(!loadNpcMemory("RTNPCMEM 1 "+std::to_string(mealHash(payload))+"\n"+payload,loaded),"an unknown fact bit is rejected on load"); }
 { std::ostringstream bad; bad.imbue(std::locale::classic()); for(int i=0;i<18;i++) bad<<"0 0 4096 0 0 0 0 "; const auto payload=bad.str(); require(!loadNpcMemory("RTNPCMEM 1 "+std::to_string(mealHash(payload))+"\n"+payload,loaded),"a mask of 4096 is rejected on load"); }
 { std::ostringstream bad; bad.imbue(std::locale::classic()); for(int i=0;i<18;i++) bad<<"0 0 0 0 0 0 3 "; const auto payload=bad.str(); require(!loadNpcMemory("RTNPCMEM 1 "+std::to_string(mealHash(payload))+"\n"+payload,loaded),"a lastVariant of 3 is rejected on load"); }
 { std::ostringstream bad; bad.imbue(std::locale::classic()); for(int i=0;i<19;i++) bad<<"0 0 0 0 0 0 0 "; const auto payload=bad.str(); require(!loadNpcMemory("RTNPCMEM 1 "+std::to_string(mealHash(payload))+"\n"+payload,loaded),"trailing tokens are rejected on load"); }
 NpcMemoryStore badStore; badStore.records[0].facts=65536;
 require(!validNpcMemoryStore(badStore),"an unknown fact bit fails validation");
 require(sizeof(NpcMemoryStore)<=512,"the memory store is small and bounded");
 require(saveNpcMemory(p).size()<2048,"the serialized record stays under the JNI cap");
 // Canon continuity (M12): Solo Bowl, the Right Ramen, Mira and Eli.
 HospitalVisitor h;
 require(hospitalText(h).find("two bowls")!=std::string::npos,"the visitor starts on two bowls");
 for(int i=0;i<3;i++) require(!h.observeCounterVisit(),"observations accumulate without changing the order");
 require(h.stage==HospitalStage::Routine,"three observations establish the routine");
 require(h.observeCounterVisit(),"the order changes exactly once");
 require(h.stage==HospitalStage::Changed,"the visitor is in the changed stage");
 require(hospitalText(h).find("Just one today.")!=std::string::npos,"the changed stage orders just one bowl");
 require(hospitalText(h).find("two bowls")==std::string::npos,"the changed stage never returns to two bowls");
 h.observeCounterVisit(); h.observeCounterVisit();
 require(h.stage==HospitalStage::Epilogue,"two more visits reach the epilogue");
 require(hospitalText(h).find("one bowl quietly")!=std::string::npos,"the epilogue eats one bowl quietly");
 require(hospitalText(h).find("two bowls")==std::string::npos,"the epilogue never returns to two bowls");
 Narrative n;
 for(int i=0;i<5;i++) { require(n.emit(StoryEvent::CounterVisit),"a counter visit opens the next scene"); n.talk(); require(n.emit(StoryEvent::Acknowledge),"acknowledging advances the story"); }
 require(n.stage==5,"five acknowledgements reach stage five");
 require((n.events&(1u<<4))!=0,"the cat-sharing scene is in the durable ledger");
 require(n.emit(StoryEvent::CounterVisit),"one more visit opens the familiar-place scene"); n.talk();
 require(narrativeText(n).find("Leave that space")!=std::string::npos,"stage five is the familiar-place scene");
 require(narrativeText(n).find("Cats? Not for me.")==std::string::npos,"the first scene never replays as new progression");
 require(tier3DerivedFacts(3,false)==0,"before the shared home, neither fact is derived");
 require(tier3DerivedFacts(4,false)==static_cast<std::uint32_t>(NpcFact::KnowsHousehold),"the shared home derives at stage four");
 require(tier3DerivedFacts(5,true)==(static_cast<std::uint32_t>(NpcFact::KnowsHousehold)|static_cast<std::uint32_t>(NpcFact::KnowsAdoption)),"stage five with adoption derives both facts");
 WinterRomance w; w.progress.stage=4; w.householdAdopted=false;
 require((tier3DerivedFacts(w.progress.stage,w.householdAdopted)&static_cast<std::uint32_t>(NpcFact::KnowsHousehold))!=0,"the derivation reads the real winter state");
 require((tier3DerivedFacts(w.progress.stage,w.householdAdopted)&static_cast<std::uint32_t>(NpcFact::KnowsAdoption))==0,"no adoption is derived before Pip is adopted");
 // Session integration: Mara, Vance, Dev, the cook, the engineer, the Stuggle Brother, Mira and Eli.
 // A10: Mara is talked to from the ring outside the cook chat disc.
 Session s=ready(); s.world.walkers[0]={0,-0.5f};
 s.step(idle(),15); // release the confirm hold set by world.enter
 { auto in=idle(); in[0].interact=true; s.step(in,15); }
 require(s.ambientText.find("Mara")!=std::string::npos && s.ambientText.find("usual")!=std::string::npos,"talking to Mara shows her rotation");
 require(introducedTo(s.npcMemory,MemorySubject::Mara,0),"talking to Mara records P1's introduction");
 require(!introducedTo(s.npcMemory,MemorySubject::Mara,1),"P2 was not introduced by P1's talk");
 require(knowsFact(s.npcMemory,MemorySubject::Mara,NpcFact::MetBefore),"the party has met Mara");
 const auto memSaved=saveNpcMemory(s.npcMemory);
 Session restored=ready(); restored.beginNpcMemoryRestore();
 require(restored.restoreNpcMemory(memSaved),"RTNPCMEM restores through the Session");
 require(saveNpcMemory(restored.npcMemory)==memSaved,"the restored memory serializes identically");
 require(introducedTo(restored.npcMemory,MemorySubject::Mara,0),"the introduction survives save and restore");
 { auto bad=memSaved; bad[bad.size()-1]='8'; const auto before=saveNpcMemory(restored.npcMemory); require(!restored.restoreNpcMemory(bad) && saveNpcMemory(restored.npcMemory)==before,"a corrupt RTNPCMEM is rejected without mutating the Session store"); }
 // A10: Vance stands on Bram's chat spot, so he is talked to from the
 // ring outside the chat disc (the chat wins inside it).
 Session v=ready(); v.world.area=AreaId::Canal; v.clock.minuteOfDay=600; v.world.walkers[0]={3,0.5f};
 v.step(idle(),15); // release the confirm hold set by world.enter
 { auto in=idle(); in[0].interact=true; v.step(in,15); }
 require(v.ambientText.find("Vance")!=std::string::npos && v.ambientText.find("asking questions")==std::string::npos,"Vance rotates his ordinary line before the investigation");
 v.npcs.recordEvent(NpcId::ExploitativeOwner,NpcEvent::SawExhaustion);
 v.npcs.recordEvent(NpcId::ExploitativeOwner,NpcEvent::HeardScheduling);
 v.npcs.recordEvent(NpcId::ExploitativeOwner,NpcEvent::HeardFormerEmployee);
 require(v.npcs.ownerExploitationEstablished(),"all three Vance facts establish the exploitation");
 { auto in=idle(); v.step(in,15); in=idle(); in[0].interact=true; v.step(in,15); }
 require(v.ambientText.find("asking questions")!=std::string::npos,"Vance confronts the player once the evidence is established");
 require(knowsFact(v.npcMemory,MemorySubject::Vance,NpcFact::ExposedDeception),"the evidence fact is recorded in NPC memory");
 { auto in=idle(); v.step(in,15); in=idle(); in[0].interact=true; v.step(in,15); }
 require(v.ambientText.find("asking questions")==std::string::npos,"the evidence line fires once, then the ordinary rotation resumes");
 Session dv=ready(); dv.world.area=AreaId::Canal; dv.clock.minuteOfDay=600; dv.world.walkers[0]={-3,0};
 dv.step(idle(),15); // release the confirm hold set by world.enter
 { auto in=idle(); in[0].interact=true; dv.step(in,15); }
 require(dv.npcs.knows(NpcId::ExploitativeOwner,NpcEvent::SawExhaustion),"talking to Dev records the first Vance evidence fact in play");
 // Feel Alive D2: the full Dev route through live play. Talk to Dev,
 // complete the chain through Rosa and Tomas, return to Dev (nothing
 // new yet), hear Vance's deflection, then return to Dev: the
 // aftermath line fires once and the ordinary rotation resumes.
 Session dd=ready(); dd.world.area=AreaId::Canal; dd.clock.minuteOfDay=720; dd.world.walkers[0]={-3,0};
 dd.step(idle(),15);
 { auto in=idle(); in[0].interact=true; dd.step(in,15); }
 require(dd.ambientText.find("Thanks for asking")==std::string::npos,"Dev rotates his ordinary line before the confrontation");
 dd.world.area=AreaId::SouthbridgeStreet; dd.step(idle(),15);
 dd.world.walkers[0]={2.5f,-2.f};
 { auto in=idle(); in[0].interact=true; dd.step(in,15); }
 require(dd.npcs.knows(NpcId::ExploitativeOwner,NpcEvent::HeardFormerEmployee),"Rosa wires the second fact on the Dev route");
 dd.step(idle(),15); dd.world.walkers[0]={-4.f,1.f};
 { auto in=idle(); in[0].interact=true; dd.step(in,15); }
 require(dd.npcs.knows(NpcId::ExploitativeOwner,NpcEvent::HeardScheduling),"Tomas wires the third fact on the Dev route");
 require(dd.npcs.ownerExploitationEstablished(),"the chain is established on the Dev route");
 dd.world.area=AreaId::Canal; dd.step(idle(),15); dd.world.walkers[0]={-3,0};
 { auto in=idle(); in[0].interact=true; dd.step(in,15); }
 require(dd.ambientText.find("Thanks for asking")==std::string::npos,"Dev says nothing new before Vance is confronted");
 require(!knowsFact(dd.npcMemory,MemorySubject::Dev,NpcFact::ExposedDeception),"no Dev exposure fact is recorded before the confrontation");
 dd.step(idle(),15); dd.world.walkers[0]={3,0.5f};
 { auto in=idle(); in[0].interact=true; dd.step(in,15); }
 require(dd.ambientText.find("asking questions")!=std::string::npos,"Vance confronts the player on the Dev route");
 require(acknowledgedFact(dd.npcMemory,MemorySubject::Vance,NpcFact::ExposedDeception),"Vance's line is acknowledged once shown");
 dd.step(idle(),15); dd.world.walkers[0]={-3,0};
 { auto in=idle(); in[0].interact=true; dd.step(in,15); }
 require(dd.ambientText.find("Thanks for asking")!=std::string::npos,"Dev's aftermath line fires after the confrontation");
 require(knowsFact(dd.npcMemory,MemorySubject::Dev,NpcFact::ExposedDeception),"the exposure is recorded for Dev by the talk");
 require(acknowledgedFact(dd.npcMemory,MemorySubject::Dev,NpcFact::ExposedDeception),"Dev's line is acknowledged once shown");
 dd.step(idle(),15);
 { auto in=idle(); in[0].interact=true; dd.step(in,15); }
 require(dd.ambientText.find("Thanks for asking")==std::string::npos,"Dev's aftermath line fires once, then the ordinary rotation resumes");
 Session ck=ready(); ck.progress.openingVictory=true; ck.world.walkers[0]={0,-2.4f};
 require(ck.openNpcChat(15),"the cook chat opens at the counter");
 require(chatText(ck.chats).find("After the chicken")!=std::string::npos,"the cook victory line fires after the opening win");
 ck.chats.close();
 require(ck.openNpcChat(15),"the cook chat reopens");
 require(chatText(ck.chats).find("Four ajitama again?")!=std::string::npos && chatText(ck.chats).find("After the chicken")==std::string::npos,"the cook usual-order line follows the victory line");
 ck.chats.close();
 require(ck.openNpcChat(15),"the cook chat opens a third time");
 require(chatText(ck.chats).find("separate bowl")!=std::string::npos,"the cook returns to the ordinary rotation after both memory lines");
 Session en=ready(); en.world.area=AreaId::TechnocopiaResearch; en.technocopia.ramenExeStage=3;
 en.step(idle(),15);
 require(en.ambientText.find("It's fixed")!=std::string::npos,"the engineer remembers the repaired controller on the research floor");
 require(knowsFact(en.npcMemory,MemorySubject::EmbeddedEngineer,NpcFact::QuestCompleted),"the completed research is recorded in NPC memory");
 require(knowsFact(en.npcMemory,MemorySubject::EmbeddedEngineer,NpcFact::HelpedRepair),"the repair itself is recorded as HelpedRepair");
 require(en.npcMemory.records[static_cast<std::size_t>(MemorySubject::EmbeddedEngineer)].helpedMask==15,"every present player is credited with the repair");
 Session wn=ready(); wn.world.area=AreaId::Canal; wn.world.visits[1]=1; wn.world.walkers[2]={-3,2.4f};
 wn.winter.progress.stage=1; wn.winter.progress.events=1; wn.winter.progress.flags=kAskedSpecials; wn.winter.progress.visits=1; wn.winter.moments[0]=1; wn.winter.lastCanalVisit=1;
 require(wn.openWinter(15),"the winter modal opens for Mira and Eli");
 require(wn.winter.modalActive(),"the winter modal is active");
 for(int i=0;i<4;i++) { require(introducedTo(wn.npcMemory,MemorySubject::Mira,i),"every present player is introduced to Mira"); require(introducedTo(wn.npcMemory,MemorySubject::Eli,i),"every present player is introduced to Eli"); }
 Session sg=ready(); sg.world.area=AreaId::KelleySquare; sg.clock.minuteOfDay=720;
 sg.world.walkers[0]={sg.stuggle.x,sg.stuggle.z};
 sg.step(idle(),15);
 require(sg.ambientText.find("VIBE CHECK")!=std::string::npos,"the mandatory VIBE CHECK still fires on the first encounter");
 require(knowsFact(sg.npcMemory,MemorySubject::Stuggle,NpcFact::MetBefore),"the first VIBE CHECK records the meeting");
 require(knowsFact(sg.npcMemory,MemorySubject::Stuggle,NpcFact::AttendedPerformance),"Phase 7: the first VIBE CHECK records attending the performance");
 for(int t=0;t<150;t++) sg.step(idle(),15);
 require(sg.ambientText.find("software update")!=std::string::npos,"the first follow-up is the generic line");
 sg.world.visits[2]++; sg.stuggle.cooldownTicks=0;
 sg.world.walkers[0]={sg.stuggle.x,sg.stuggle.z};
 sg.step(idle(),15);
 require(sg.ambientText.find("VIBE CHECK")!=std::string::npos,"the mandatory VIBE CHECK still fires on a repeat encounter");
 for(int t=0;t<150;t++) sg.step(idle(),15);
 require(sg.ambientText.find("soup index noticed")!=std::string::npos,"Phase 7: the second follow-up is the performance line, before the repeat line");
 require(acknowledgedFact(sg.npcMemory,MemorySubject::Stuggle,NpcFact::AttendedPerformance),"the performance line is acknowledged once shown");
 sg.world.visits[2]++; sg.stuggle.cooldownTicks=0;
 sg.world.walkers[0]={sg.stuggle.x,sg.stuggle.z};
 sg.step(idle(),15);
 require(sg.ambientText.find("VIBE CHECK")!=std::string::npos,"the mandatory VIBE CHECK still fires on a third encounter");
 for(int t=0;t<150;t++) sg.step(idle(),15);
 require(sg.ambientText.find("YOU AGAIN")!=std::string::npos,"the third follow-up is the repeat line");
 require(acknowledgedFact(sg.npcMemory,MemorySubject::Stuggle,NpcFact::MetBefore),"the repeat line is acknowledged once shown");
 std::cout<<"npc_memory checks="<<checks<<" PASS; four tiers, stable ids, fact sources, rumors, dialogue priority, recency, party vs character memory, RTNPCMEM 1, canon continuity, Session slice\n";
}
