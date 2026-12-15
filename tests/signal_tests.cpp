// Batch F (R5 local signals, Surfaces 1+2): signal derivation and prompt
// lines. The vocabulary is defined once in Session (storySignalFor /
// storySignalLine) and derived from persisted record state at display
// time: RTQUEST stages/choices/chosenAt, storyPending, and the visit
// clocks. No parallel "has new content" flag exists anywhere, so these
// tests pin the derivation against the records directly, including the
// undiscovered-giver rule (U0: nothing shows for undiscovered content),
// the Ready > New > Done priority, the Market-area scoping of prompt
// signals, and the no-boss-spot rule.
#include <iostream>
#include <string>
#include <memory>
#include "gameplay/session.h"
#include "gameplay/voice_text.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool contains(const std::string& hay,const char* needle) { return hay.find(needle)!=std::string::npos; }
static int countOccurrences(const std::string& hay,const char* needle) {
 int n=0; std::size_t pos=0;
 while((pos=hay.find(needle,pos))!=std::string::npos) { n++; pos+=std::string(needle).size(); }
 return n;
}
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
// Counter clock at `visits`, synced: discovers/activates every story
// quest whose first beat has been reached, exactly as a counter visit does.
static void counterAt(Session& s,int visits) { s.story.visits=visits; storySync(s.quests,visits,StoryTrigger::Counter); }
static void marketAt(Session& s,int visits) { s.world.visits[0]=visits; storySync(s.quests,visits,StoryTrigger::Market); }
static bool hasSignalMark(const std::string& text) {
 return contains(text,"[!] New") || contains(text,"[?] Ready") || contains(text,"[x] Done");
}
int main() {
 // --- No quests, no signal anywhere. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  require(s.counterSignalLine().empty(),"no counter signal with no quests");
  require(s.marketSignalLine().empty(),"no Market signal with no quests");
  require(s.promptSignalSuffix().empty(),"no prompt signal with no quests");
  require(!hasSignalMark(s.explorationGuideText(1)),"no signal mark in the guide with no quests");
 }
 // --- New: first beat this visit is a new story; a later beat is a beat. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  counterAt(s,1); // quest 7 (Perfect Pressure) first beat at visit 1
  require(s.counterSignalLine()=="[!] New at the counter: a new story is waiting.","visit 1 signals a new story at the counter");
  counterAt(s,2); // quest 7 second beat
  require(s.counterSignalLine()=="[!] New at the counter: a new story beat is waiting.","visit 2 signals a new beat at the counter");
  counterAt(s,3); // quest 7 third beat
  require(contains(s.counterSignalLine(),"[!] New"),"visit 3 still signals New");
  // No beat at a gap visit: quest 7's branch is visit 4, quest 6's first
  // beat is visit 4, so visit 3 is the last New visit before the branch.
  // (Visit 4 is covered by the Ready test below.)
 }
 // --- Ready: a pending branch beats a new beat (priority). ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  counterAt(s,4); // quest 7 at branch (last beat 3 + 1); quest 6 first beat also lands
  require(storyPendingQuest(s.quests,4,StoryTrigger::Counter)==7,"quest 7 is pending at visit 4");
  require(s.counterSignalLine()=="[?] Ready at the counter: a story choice is waiting.","a pending choice signals Ready, winning over the new beat");
 }
 // --- Ready: an event-gated chain quest is pending without any clock. ---
 // Resolve every quest that precedes 15 in the order (7, 6, 4, 5, 8, 9)
 // so none of them can mask the chain case; their result visit (2) is
 // long past, so no Done line interferes either. Quest 14's first beat
 // is also visit 16, but it is not a branch yet.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  for(const int q:{7,6,4,5,8,9}) { s.quests.stages[q]=3; s.quests.choices[q]=1; s.quests.chosenAt[q]=1; }
  counterAt(s,16); // quest 15 (struggling restaurant) activates; its chain is pending from activation
  require(storyPendingQuest(s.quests,16,StoryTrigger::Counter)==15,"quest 15 is the pending quest at visit 16 once earlier quests resolve");
  require(s.counterSignalLine()=="[?] Ready at the counter: a story choice is waiting.","a chain quest signals Ready from activation, with no clock gate");
 }
 // --- Done: a finished story's result is readable on exactly one visit. ---
 // Direct record state (no sync cascade): quest 4 resolved at visit 6,
 // so its result shows on visit 7 only. Quest 5's first beat is also
 // visit 7, which pins the New-over-Done priority below.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  s.quests.stages[4]=3; s.quests.choices[4]=1; s.quests.chosenAt[4]=6;
  s.story.visits=7;
  require(s.counterSignalLine()=="[x] Done at the counter: a finished story has a result to read.","the result visit signals Done");
  s.story.visits=8;
  require(s.counterSignalLine().empty(),"the Done signal clears after the result visit");
  // Priority: a new beat on the result visit wins over Done.
  s.quests.stages[5]=2; // quest 5 first beat is visit 7
  s.story.visits=7;
  require(contains(s.counterSignalLine(),"[!] New"),"a new beat wins over Done on the same visit");
 }
 // --- Undiscovered: nothing shows, even on a beat visit. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  s.story.visits=1; // quest 7's first beat is visit 1, but no sync ran
  require(s.quests.stages[7]==0,"quest 7 is undiscovered without a sync");
  require(s.counterSignalLine().empty(),"an undiscovered quest shows no signal on its beat visit");
  counterAt(s,1); // discover quest 7 only
  // Resolve quest 7 as if chosen at its branch (visit 4), so nothing
  // stays pending to mask the undiscovered check below.
  s.quests.stages[7]=3; s.quests.choices[7]=1; s.quests.chosenAt[7]=4;
  s.story.visits=13; // quests 10/11 first beat at 13, undiscovered
  require(s.counterSignalLine().empty(),"quests whose first beat is a later visit show nothing before discovery");
 }
 // --- Market trigger: the venue names the Market, not the counter. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  marketAt(s,1); // quest 12 (the cat) first beat at Market visit 1
  require(s.marketSignalLine()=="[!] New at the Market: a new story is waiting.","Market visit 1 signals a new story at the Market");
  require(s.counterSignalLine().empty(),"the counter line stays silent for a Market story");
  require(s.promptSignalSuffix().empty(),"the prompt suffix carries the counter signal only; the Market line lives in the guide head");
  marketAt(s,3); // quest 12 at branch (last beat 2 + 1): a walking event, so the line says where it starts
  require(s.marketSignalLine()=="[?] Ready at the Market: the Chairman, a cat by the side door. Press Confirm at the regulars' crate by the west wall.","Market visit 3 signals the Chairman and where its crate is");
 }
 // --- Market signal, exactly once: the guide head carries the Market
 // line and the prompt suffix no longer repeats it, so with a Market
 // signal live and a talk prompt non-empty the line appears once in
 // the visual guide and once in voice (voice has no head to carry it).
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  s.step(idle(),1); // roster schedules settle (Geno 08:00-18:00)
  marketAt(s,1); // [!] New at the Market
  s.world.walkers[0]={-3.f,4.f}; // Chef Geno roster spot
  require(contains(s.npcPromptLines(1),"Press Confirm to talk to Chef Geno"),"the Geno prompt shows for the Market-signal regression");
  const std::string guide=s.explorationGuideText(1);
  require(countOccurrences(guide,"[!] New at the Market: a new story is waiting.")==1,"the Market line appears exactly once in the guide with a talk prompt live");
  const std::string voice=voiceGuideText(s,1);
  require(countOccurrences(voice,"[!] New at the Market: a new story is waiting.")==1,"the Market line appears exactly once in voice with a talk prompt live");
 }
 // --- Counter signal, exactly once, two players: the Tess+Geno case
 // (coherence HOLD F1). With P0 at Tess's chat spot and P1 at Geno's
 // roster spot, the chat block and the roster block each carry the
 // counter suffix, so the assembled guide and voice repeated the line
 // once per live block. The helpers keep their suffix (pinned below);
 // the assembly sites dedupe it, keeping the first occurrence.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,3);
  s.step(idle(),1); // roster schedules settle (Geno 08:00-18:00)
  counterAt(s,4); // Ready at the counter
  { auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::BrothBroker)]; r.discovered=true; r.encountered=true; r.bestPhase=1; r.defeated=true; }
  s.world.walkers[0]={5.f,2.f}; // Tess the bowl runner, chat spot
  s.world.walkers[1]={-3.f,4.f}; // Chef Geno roster spot
  require(contains(s.chatPromptLines(3),"Press Confirm to chat with Tess - bowl runner."),"two-player: the Tess prompt shows for P0");
  require(contains(s.npcPromptLines(3),"Press Confirm to talk to Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen)."),"two-player: the Geno prompt shows for P1");
  require(contains(s.chatPromptLines(3),"[?] Ready at the counter: a story choice is waiting."),"two-player: the chat block still carries the Ready signal");
  require(contains(s.npcPromptLines(3),"[?] Ready at the counter: a story choice is waiting."),"two-player: the roster block still carries the Ready signal");
  const std::string guide=s.explorationGuideText(3);
  require(countOccurrences(guide,"[?] Ready at the counter: a story choice is waiting.")==1,"two-player: the counter line appears exactly once in the guide with two prompt blocks live");
  const std::string voice=voiceGuideText(s,3);
  require(countOccurrences(voice,"[?] Ready at the counter: a story choice is waiting.")==1,"two-player: the counter line appears exactly once in voice with two prompt blocks live");
 }
 // --- Prompt suffix: rides talk prompts in the Market only. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  s.step(idle(),1); // roster schedules settle (Geno 08:00-18:00)
  counterAt(s,4); // Ready at the counter
  // Chat: Tess the bowl runner at (5,2), once the Broth Broker is
  // beaten (her spot shares the Broker trigger; undefeated, the boss
  // branch claims the press). The cook spot (0,-2.4) cannot serve
  // here: Mara stands 0.4 away, so selection replaces the single
  // chat prompt there.
  { auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::BrothBroker)]; r.discovered=true; r.encountered=true; r.bestPhase=1; r.defeated=true; }
  s.world.walkers[0]={5.f,2.f};
  require(contains(s.chatPromptLines(1),"Press Confirm to chat with Tess - bowl runner."),"the Tess prompt shows at her spot");
  require(contains(s.chatPromptLines(1),"[?] Ready at the counter: a story choice is waiting."),"the cook prompt carries the Ready signal");
  // Roster: Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen) at (-3,4).
  s.world.walkers[0]={-3.f,4.f};
  require(contains(s.npcPromptLines(1),"Press Confirm to talk to Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen)."),"the Geno prompt shows at his spot");
  require(contains(s.npcPromptLines(1),"[?] Ready at the counter: a story choice is waiting."),"the Geno prompt carries the Ready signal");
  // Walk-up: Vera (sidewalk stall) at (6,-3).
  s.world.walkers[0]={6.f,-3.f};
  require(contains(s.walkupPromptLines(1),"Press Confirm to talk to Vera."),"the Vera prompt shows at her spot");
  require(contains(s.walkupPromptLines(1),"[?] Ready at the counter: a story choice is waiting."),"the Vera prompt carries the Ready signal");
  // The guide head carries the same signal line (via the Geno prompt
  // block: the cook spot would select instead of prompting, so the
  // single-candidate Geno spot carries it here).
  s.world.walkers[0]={-3.f,4.f};
  require(contains(s.explorationGuideText(1),"[?] Ready at the counter: a story choice is waiting."),"the Market guide carries the signal line");
  // Outside the Market, the same live signal shows nowhere.
  s.world.area=AreaId::Canal;
  s.world.walkers[0]={3.f,2.f}; // Bram's chat spot
  require(s.promptSignalSuffix().empty(),"no prompt signal outside the Market");
  require(!hasSignalMark(s.chatPromptLines(1)),"no signal on a Canal chat prompt");
  require(!hasSignalMark(s.walkupPromptLines(1)),"no signal on a Canal walk-up prompt");
  require(!hasSignalMark(s.npcPromptLines(1)),"no signal on a Canal roster prompt");
  require(!hasSignalMark(s.explorationGuideText(1)),"no signal in the Canal guide");
 }
 // --- Counter signal in voice: the default view speaks it; a panel or
 // modal owning the display silences it (coherence HOLD F2). The
 // counter JNI appends counterSignalLine after the handoff in the
 // default view only; voiceCounterText mirrors that ladder exactly.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  s.meal.counterOpen=true;
  counterAt(s,1); // [!] New at the counter; no pending branch, so no modal
  require(s.counterSignalLine()=="[!] New at the counter: a new story is waiting.","counter voice: visit 1 signals a new story at the counter");
  require(contains(voiceCounterText(s,15),"[!] New at the counter: a new story is waiting."),"counter voice: the default view speaks the New signal");
  // Modal owns the display: Ready at visit 4 opens the generic branch
  // modal, so the signal stays out of voice with it.
  counterAt(s,4); // [?] Ready at the counter
  require(s.counterSignalLine()=="[?] Ready at the counter: a story choice is waiting.","counter voice: visit 4 signals Ready at the counter");
  const std::string modalVoice=voiceCounterText(s,15);
  require(!modalVoice.empty(),"counter voice: the open modal speaks alone");
  require(!contains(modalVoice,"[?] Ready at the counter: a story choice is waiting."),"counter voice: the signal stays silent under the open modal");
  // Customer panel owns the display: the New signal stays out of voice
  // with it (fresh session, so the panel rung is the one taken).
  HEAP_SESSION(p); exploreIn(p,AreaId::Market,1);
  p.meal.counterOpen=true;
  counterAt(p,1);
  p.customer.open=true;
  const std::string panelVoice=voiceCounterText(p,15);
  require(contains(panelVoice,"MABEL"),"counter voice: the customer panel speaks under the panel");
  require(!contains(panelVoice,"[!] New at the counter: a new story is waiting."),"counter voice: the signal stays silent under the customer panel");
 }
 // --- No boss-spot signal: a discovered boss prompt never carries one. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1);
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered=true;
  s.world.walkers[0]={5.f,-2.f}; // pressure house trigger
  const auto guide=s.explorationGuideText(1);
  require(contains(guide,"Kettle"),"the discovered boss prompt names the Kettle Warden");
  require(!hasSignalMark(guide),"no signal mark rides a boss prompt");
 }
 // --- Derivation is pure: reading signals mutates nothing, and the
 // signal is identical for any presence (quests are party-wide). ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  counterAt(s,4);
  const auto before=saveQuests(s.quests);
  require(s.counterSignalLine()==s.counterSignalLine(),"reading the signal twice gives the same line");
  require(saveQuests(s.quests)==before,"reading signals leaves the quest record byte-identical");
  require(s.promptSignalSuffix()==s.promptSignalSuffix(),"the prompt suffix is stable across reads");
 }
 // --- Restore: a signal re-derives from the restored record. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  counterAt(s,4); // Ready
  const auto saved=saveQuests(s.quests);
  HEAP_SESSION(r); exploreIn(r,AreaId::Market,1);
  require(r.counterSignalLine().empty(),"a fresh session shows no signal before restore");
  require(loadQuests(saved,r.quests),"the quest record restores");
  r.story.visits=4;
  require(r.counterSignalLine()=="[?] Ready at the counter: a story choice is waiting.","the Ready signal re-derives after restore");
 }
 std::cout<<"signal: "<<checks<<" checks passed\n";
 return 0;
}
