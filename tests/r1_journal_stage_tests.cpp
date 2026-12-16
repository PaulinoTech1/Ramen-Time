// R1 M3 Change 2: stage-text display + completed divider.
// The journal entry carries the current stage text, which rewrites as
// the quest advances (derivation state only), and completed quests
// stay listed below a divider with ending + result text. No save,
// JNI, combat, canon, or mission-structure change; the pin literals
// in r1_journal_story_tests.cpp are the byte-exact record of the
// resulting shapes.
#include <iostream>
#include <string>
#include "gameplay/pause_menu.h"
#include "gameplay/quest_views.h"
#include "gameplay/quest_records.h"
#include "gameplay/session.h"

using namespace ramen;

static int checks=0;
static void require(bool ok,const std::string& what) { if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } checks++; }
static bool has(const std::string& s,const std::string& sub) { return s.find(sub)!=std::string::npos; }
// The journal wraps body text at 140 columns; unwrap it (wrap breaks
// only at spaces, and every body line starts with the 4-space indent)
// so assertions can search for the authored stage and result strings.
static std::string unwrapped(std::string s) { std::size_t at=0; while((at=s.find("\n    ",at))!=std::string::npos) s.replace(at,5," "); return s; }

// The branch option for a 1-based choice, through the flat option
// table (branch stage optionsOffset/optionCount), or nullptr.
static const QuestOptionDef* questOption(int q,int choice) {
 const QuestRecord& rec=kQuestRecords[static_cast<std::size_t>(q)];
 const int branch=rec.dialogueHooks.branchStage;
 const QuestStageDef* def=branch>=0?questStage(rec,branch):nullptr;
 if(def==nullptr || choice<1 || choice>def->optionCount) return nullptr;
 return &kQuestOptions[static_cast<std::size_t>(def->optionsOffset+choice-1)];
}

struct Bundle {
 QuestLog log;
 Narrative narrative;
 HospitalVisitor hospital;
 FortuneEncounter fortune;
 WinterRomance winter;
 DistrictWorld world;
 BossProgress bosses;
 CampaignProgress progress;
 std::array<PlayerLoadout,12> loadouts;
 QuestJournalContext ctx() {
  QuestDerivationInputs in{log,narrative,hospital,fortune,winter,world};
  return QuestJournalContext{in,&bosses,&progress,&loadouts};
 }
 std::string journal() { return questJournalText(ctx()); }
 void activate(int q) { log.stages[static_cast<std::size_t>(q)]=2; }
 void complete(int q,int ending=1,int choice=0) { log.stages[static_cast<std::size_t>(q)]=3; log.endings[static_cast<std::size_t>(q)]=static_cast<std::uint8_t>(ending); log.choices[static_cast<std::size_t>(q)]=static_cast<std::uint8_t>(choice); }
 void discover(int q) { log.stages[static_cast<std::size_t>(q)]=1; }
 void setClock(int q,int clock) {
  const QuestRecord& rec=kQuestRecords[static_cast<std::size_t>(q)];
  if(rec.clockKind==QuestClock::CounterVisits) narrative.visits=clock;
  else if(rec.clockKind==QuestClock::MarketVisits) world.visits[0]=clock;
  else if(rec.clockKind==QuestClock::Driver) narrative.visits=clock;
 }
 int clockOf(int q) const {
  const QuestRecord& rec=kQuestRecords[static_cast<std::size_t>(q)];
  if(rec.clockKind==QuestClock::CounterVisits || rec.clockKind==QuestClock::Driver) return narrative.visits;
  return world.visits[0];
 }
};

static void wrapTests() {
 require(wrapJournalText("","    ",140)=="","wrap: empty text wraps to empty");
 require(wrapJournalText("one","    ",140)=="    one","wrap: short text is one indented line");
 const std::string two="Beat 1: A chef has lost a recipe. Not misplaced it: lost it. The notebook is gone, and the dish exists only in her memory, which is good but not perfect.";
 const std::string wrapped=wrapJournalText(two,"    ",140);
 std::size_t longest=0,lines=1;
 for(char c:wrapped) { if(c=='\n') lines++; }
 std::size_t start=0;
 while(start<wrapped.size()) { const std::size_t nl=wrapped.find('\n',start); const std::size_t len=(nl==std::string::npos?wrapped.size():nl)-start; longest=std::max(longest,len); if(nl==std::string::npos) break; start=nl+1; }
 require(lines==2,"wrap: the 157-char regression text breaks into two lines");
 require(longest<=144,"wrap: no wrapped line exceeds indent + width (regression: unsigned room underflow made 157- and 170-char lines)");
 const std::string result="The cook makes him a bowl that meets most of the requirements. He eats it, considers, and says, 'It is technically ramen.' It is the highest praise he has ever given.";
 require(wrapJournalText(result,"    ",140).find('\n')!=std::string::npos,"wrap: the 170-char regression result text breaks");
 const std::string longWord(300,'x');
 const std::string split=wrapJournalText(longWord,"    ",140);
 require(split.find('\n')!=std::string::npos,"wrap: a word longer than the width hard-splits across lines");
 std::size_t maxSplit=0; start=0;
 while(start<split.size()) { const std::size_t nl=split.find('\n',start); const std::size_t len=(nl==std::string::npos?split.size():nl)-start; maxSplit=std::max(maxSplit,len); if(nl==std::string::npos) break; start=nl+1; }
 require(maxSplit==144,"wrap: hard-split lines fill the full width");
 require(wrapJournalText("a  b","    ",140)=="    a b","wrap: runs of spaces collapse");
 require(wrapJournalText("word","    ",4)=="    word","wrap: a word exactly filling the width fits on one line");
 require(wrapJournalText("word word","    ",4)=="    word\n    word","wrap: the second word at the cap starts a new line");
}

static void discoveredTextTests() {
 for(int q=0;q<kQuestCount;q++) {
  Bundle b; b.discover(q);
  const QuestRecord& rec=kQuestRecords[static_cast<std::size_t>(q)];
  const std::string text=b.journal();
  const QuestStageDef* first=questStage(rec,0);
  require(first!=nullptr,"discovered: first stage exists");
  require(has(text,first->label),"discovered: entry shows the first stage label");
  require(has(text,wrapJournalText(std::string(first->label)+": "+rec.description,"    ",140)),"discovered: entry shows the record description, wrapped, not a later stage");
 }
}

static void storyRewriteTests() {
 // Visit-gated story quests: the journal stage text rewrites as the
 // clock advances, agreeing with the modal at every reachable clock
 // (M2 A2 boundary: beat minVisits are consecutive, branch clock is
 // last beat + 1, so no beat-level recap divergence exists). Below
 // the first beat the journal shows the stage label alone (Batch D
 // fix F1: the journal never shows a beat the player has not
 // reached); derivation still names fine 0 there, and the modal is
 // empty, so the journal and the modal diverge only in that the
 // journal names the unreached stage instead of staying silent.
 for(int q=0;q<kQuestCount;q++) {
  const QuestRecord& rec=kQuestRecords[static_cast<std::size_t>(q)];
  if(rec.kind!=QuestKind::Story) continue;
  if(q==13 || q==15 || q==23) continue; // chain quests: marks-driven, covered by chainSplitTests (quest_views.h hardcodes the same three)
  if(rec.stageCount<=0) continue;
  const int branchClock=storyBranchClock(q);
  const int maxClock=branchClock+1;
  const int firstBeat=questStage(rec,0)->advanceParam;
  for(int clock=0;clock<=maxClock;clock++) {
   Bundle b; b.activate(q); b.setClock(q,clock);
   const QuestDerivationInputs in{b.log,b.narrative,b.hospital,b.fortune,b.winter,b.world};
   const QuestStageView view=questStageView(q,in);
   const std::string text=b.journal();
   const StoryTrigger modalTrigger=rec.trigger==QuestTrigger::Counter?StoryTrigger::Counter:StoryTrigger::Market;
   const std::string modal=storyText(b.log,b.clockOf(q),modalTrigger,false,0,nullptr,nullptr,nullptr,nullptr,720);
   if(view.branchPending) {
    require(has(text,"Choose what happens next."),"story: branch stage shows the choice prompt in the journal");
    // Walking-event Market quests (12, the Alleyway Chairman; 21, the
    // Great Chicken Sit-In) open no
    // menu at the branch clock: the modal line names where the event
    // starts, and the choice comes after it, in the debrief.
    const bool walkingEvent=q==12 || q==21;
    require(walkingEvent?has(modal,"Press Confirm at"):has(modal,"Choose what happens next"),"story: modal agrees at the branch clock (A2 boundary)");
   } else {
    const QuestStageDef* st=view.stage;
    require(st!=nullptr && st->text[0]!=0,"story: active non-branch stage has text");
    if(clock<firstBeat) {
     require(has(text,std::string("    ")+st->label+"\n"),"story: below the first beat the journal shows the stage label alone, not the beat");
     require(!has(unwrapped(text),st->text),"story: below the first beat the journal shows no unreached beat text");
    } else {
     require(has(unwrapped(text),st->text),"story: journal shows the current stage text");
    }
    require(!has(text,"Choose what happens next."),"story: no choice prompt before the branch stage");
    if(!modal.empty()) require(has(modal,st->text),"story: modal agrees with the journal at this clock (A2 boundary)");
    else require(clock<firstBeat,"story: an empty modal means no beat is reached yet; the journal shows the label alone");
   }
  }
 }
 // Clock 0: the modal has nothing to say yet, and the journal shows
 // the first stage label alone (Batch D fix F1; derivation still
 // defaults to the first stage, the journal gates its text).
 { Bundle b; b.activate(7); b.setClock(7,0);
   const std::string text=b.journal();
   require(has(text,"    Beat 1\n"),"story: clock 0 journal shows the first stage label alone");
   require(!has(unwrapped(text),questStage(kQuestRecords[7],0)->text),"story: clock 0 journal shows no unreached beat text");
   require(storyText(b.log,0,StoryTrigger::Counter,false,0,nullptr,nullptr,nullptr,nullptr,720).empty(),"story: clock 0 modal is empty, the journal is not a modal copy");
 }
}

static void chainSplitTests() {
 // A3 semantic split: storyAtBranch is "chain modal pending" and
 // holds at every chain step while active; derivation branchPending
 // is "fine stage IS the branch stage" and holds only at the final
 // step. The journal follows derivation only, at reached clocks:
 // every bundle here sets the quest clock to its first beat
 // threshold, because below the first beat the Batch D F1 gate shows
 // the stage label alone instead of the step text.
 for(int q:{13,15,23}) {
  const QuestRecord& rec=kQuestRecords[static_cast<std::size_t>(q)];
  for(int step=0;step<=3;step++) {
   Bundle b; b.activate(q);
   b.setClock(q,questStage(rec,0)->advanceParam);
   b.log.marks[static_cast<std::size_t>(q)]=static_cast<std::uint8_t>(step);
   const QuestDerivationInputs in{b.log,b.narrative,b.hospital,b.fortune,b.winter,b.world};
   const QuestStageView view=questStageView(q,in);
   require(storyAtBranch(q,0,b.log),"chain: storyAtBranch holds at every chain step while active");
   const std::string text=b.journal();
   if(step>=2) {
    require(view.branchPending,"chain: derivation branchPending holds only at the final step");
    require(has(text,"Choose what happens next."),"chain: journal shows the choice prompt at the final step");
   } else {
    require(!view.branchPending,"chain: derivation branchPending is false before the final step");
    require(!has(text,"Choose what happens next."),"chain: journal shows stage text, not the choice prompt, before the final step");
    require(view.stage!=nullptr && has(unwrapped(text),view.stage->text),"chain: journal shows the current step text");
   }
   require(view.fine>=0 && view.fine<rec.stageCount,"chain: fine stage stays in range at every step");
  }
 }
}

static void handBuiltTests() {
 { // Q0 hospital stages 0..3 map to stages 0..3 verbatim.
  for(int s=0;s<4;s++) {
   Bundle b; b.activate(0); b.hospital.stage=static_cast<HospitalStage>(s);
   const std::string text=b.journal();
   const QuestStageDef* st=questStage(kQuestRecords[0],s);
   require(st!=nullptr && has(unwrapped(text),st->text),"hand-built: Q0 hospital stage shows its stage text");
  }
 }
 { // Q1 narrative stage 0..6 clamps to terminal stage 5.
  for(int s=0;s<=6;s++) {
   Bundle b; b.activate(1); b.narrative.stage=s;
   const std::string text=b.journal();
   const QuestStageDef* st=questStage(kQuestRecords[1],std::min(s,5));
   require(st!=nullptr && has(unwrapped(text),st->text),"hand-built: Q1 narrative stage shows its stage text, clamped at the terminal");
  }
 }
 { // Q2 fortune pages 0..3: page 3 is the terminal, clamped to stage 2.
  for(int p=0;p<=3;p++) {
   Bundle b; b.activate(2); b.fortune.page=p;
   const std::string text=b.journal();
   const QuestStageDef* st=questStage(kQuestRecords[2],std::min(p,2));
   require(st!=nullptr && has(unwrapped(text),st->text),"hand-built: Q2 fortune page shows its stage text, clamped at the terminal");
  }
 }
 { // Q3 winter: first arc stages 0..5, then Year Two stages 6..11.
  for(int s=0;s<=5;s++) {
   Bundle b; b.activate(3); b.winter.progress.stage=s;
   const std::string text=b.journal();
   const QuestStageDef* st=questStage(kQuestRecords[3],s);
   require(st!=nullptr && has(unwrapped(text),st->text),"hand-built: Q3 first arc shows its stage text");
  }
  for(int s=0;s<=5;s++) {
   Bundle b; b.activate(3); b.winter.progress.stage=6; b.winter.continuation.stage=s;
   const std::string text=b.journal();
   const QuestStageDef* st=questStage(kQuestRecords[3],6+s);
   require(st!=nullptr && has(unwrapped(text),st->text),"hand-built: Q3 Year Two shows its stage text");
  }
  Bundle b; b.activate(3); b.winter.progress.stage=6; b.winter.continuation.stage=9;
  const QuestStageDef* st=questStage(kQuestRecords[3],11);
  require(st!=nullptr && has(unwrapped(b.journal()),st->text),"hand-built: Q3 Year Two clamps at the terminal stage");
 }
}

static void dividerTests() {
 { Bundle b; b.activate(0); b.activate(1);
   const std::string text=b.journal();
   require(!has(text,"--- Completed ---"),"divider: no divider when nothing is complete");
   require(text.find("Solo Bowl")<text.find("The Right Ramen"),"divider: active entries stay in registry order");
 }
 { Bundle b; b.complete(0,3); b.activate(1); b.discover(2); b.complete(3,1);
   const std::string text=b.journal();
   const std::size_t div=text.find("--- Completed ---");
   require(div!=std::string::npos,"divider: shown when at least one quest is complete");
   require(text.find("The Right Ramen")<div && text.find("The Soft Soul")<div,"divider: active and discovered entries list above it");
   require(text.find("Solo Bowl")>div && text.find("Two Bowls in Winter")>div,"divider: completed entries list below it");
   require(text.find("Solo Bowl")<text.find("Two Bowls in Winter"),"divider: completed entries keep registry order within the section");
   require(text.find("Solo Bowl")>text.find("The Soft Soul"),"divider: completion reorders below active entries, it does not hide them");
 }
 { Bundle b; for(int q=0;q<kQuestCount;q++) b.complete(q,1);
   const std::string text=b.journal();
   require(has(text,"--- Completed ---"),"divider: shown when everything is complete");
   require(text.find("Solo Bowl")>text.find("--- Completed ---"),"divider: all-complete journals have an empty active section");
 }
 { Bundle b; const std::string text=b.journal();
   require(text=="QUEST JOURNAL\nNo quests discovered yet.\n","divider: the empty journal is unchanged");
 }
}

static void endingResultTests() {
 { // Story quest with a valid choice: ending + chosen option result.
  Bundle b; b.complete(7,1,2);
  const std::string text=b.journal();
  require(has(text,"Ending: Happy"),"ending: story completion shows the ending name");
  const QuestOptionDef* chosen=questOption(7,2);
  require(chosen!=nullptr && has(unwrapped(text),chosen->result),"ending: story completion shows the chosen option result");
  require(!has(text,"Choose what happens next."),"ending: no choice prompt on a completed entry");
  require(!has(text,"-> "),"ending: no where line on a completed entry");
 }
 { // Invalid choice: ending shows, result line omitted, nothing invented.
  Bundle b; b.complete(7,2,9);
  const std::string text=b.journal();
  require(has(text,"Ending: Sad"),"ending: invalid choice still shows the ending name");
  for(int o=1;o<=4;o++) { const QuestOptionDef* opt=questOption(7,o); require(opt==nullptr || !has(unwrapped(text),opt->result),"ending: invalid choice shows no option result"); }
  Bundle b2; b2.complete(7,2,0);
  for(int o=1;o<=4;o++) { const QuestOptionDef* opt=questOption(7,o); require(opt==nullptr || !has(unwrapped(b2.journal()),opt->result),"ending: unchosen completion shows no option result"); }
 }
 { // Ending 0: no Ending line.
  Bundle b; b.complete(7,0,2);
  require(!has(b.journal(),"Ending:"),"ending: ending 0 shows no Ending line");
 }
 { // Hand-built completion: terminal stage text is the result.
  Bundle b; b.complete(0,3); b.hospital.stage=HospitalStage::Epilogue;
  const std::string text=b.journal();
  require(has(text,"Ending: Ambiguous"),"ending: hand-built completion shows the ending name");
  require(has(unwrapped(text),questStage(kQuestRecords[0],3)->text),"ending: hand-built completion shows the terminal stage text as its result");
  Bundle b2; b2.complete(0,3); b2.hospital.stage=HospitalStage::Unseen;
  require(has(unwrapped(b2.journal()),questStage(kQuestRecords[0],3)->text),"ending: hand-built result uses the terminal stage even when the driver lags");
 }
 { // Branch-stage option text is never shown as a result for a
  // quest whose choice is invalid.
  Bundle b; b.complete(13,5,0);
  require(has(b.journal(),"Ending: Romantic"),"ending: ending 5 names Romantic");
 }
}

static void rewardNextTests() {
 { // Reward lines render in the journal only once the branch choice
  // is recorded (H-F1); an active quest with no choice shows none.
  Bundle b; b.activate(23);
  require(!has(b.journal(),"Reward: The Old Chef's Shoyu"),"H-F1: an active quest with no choice shows no reward line");
  require(!has(b.journal(),"Bowl bowl"),"reward: bowl names are not suffixed twice (regression)");
  const QuestRecord& rec=kQuestRecords[23];
  require(rec.reward.soy>=0,"reward: Q23 names a soy reward");
  b.log.choices[23]=1; // the choice is recorded: the chosen reward shows
  require(has(b.journal(),"Reward: The Old Chef's Shoyu (pending), Imperial Ramen Bowl (pending)"),"H-F1: after the choice the journal shows the chosen reward with pending state");
  b.progress.owned[0]|=1u<<static_cast<unsigned>(rec.reward.soy);
  require(has(b.journal(),"The Old Chef's Shoyu (granted)"),"reward: granting the soy flips the journal state to granted");
 }
 { // Completed entry carries its reward line too: the chosen
  // option reward for a valid choice, the record reward otherwise.
  Bundle b; b.complete(7,1,2);
  require(has(b.journal(),"Reward: Boiler Tare (pending)"),"reward: completed entries carry the chosen option reward");
  Bundle b2; b2.complete(7,1,0);
  require(has(b2.journal(),"Reward: Boiler Tare (pending), Forged Iron Bowl (pending), Pressure Extraction technique (pending)"),"reward: an unchosen completion falls back to the record reward");
 }
 { // Synthetic chained record: the next-QUEST title shows only on
  // completion; the next-STEP pointer (teach batch M7) shows while
  // the quest is active, so the two "Next:" lines are pinned apart.
  QuestRecord chained=kQuestRecords[0];
  chained.nextQuest=1;
  Bundle b; b.activate(0);
  QuestDerivationInputs in{b.log,b.narrative,b.hospital,b.fortune,b.winter,b.world};
  QuestStageView view=questStageView(0,in);
  view.record=&chained;
  require(!has(questJournalEntryText(chained,view,b.ctx()),"Next: The Right Ramen"),"next: no next-quest title while the quest is active");
  require(has(questJournalEntryText(chained,view,b.ctx()),"Next: Solo Bowl: Kuru Kuru counter is where he orders."),"next: the active quest still shows its next-step pointer (teach batch M7; 35ca6b2f wording)");
  Bundle b2; b2.complete(0,1);
  QuestDerivationInputs in2{b2.log,b2.narrative,b2.hospital,b2.fortune,b2.winter,b2.world};
  QuestStageView view2=questStageView(0,in2);
  view2.record=&chained;
  require(has(questJournalEntryText(chained,view2,b2.ctx()),"Next: The Right Ramen"),"next: completion shows the gated next-quest title");
  chained.nextQuest=0; // self-chain is gated out
  require(!has(questJournalEntryText(chained,view2,b2.ctx()),"Next:"),"next: a self-chain shows no Next line");
 }
 { // Shipped records: all nextQuest are -1, so no Next line anywhere.
  Bundle b; for(int q=0;q<kQuestCount;q++) b.complete(q,1,1);
  require(!has(b.journal(),"Next:"),"next: shipped records show no Next line");
 }
}

static void c2SweepTests() {
 // Change 2 output (stage text, result text, reward lines) must not
 // leak an undiscovered boss name in any lifecycle or discovery state.
 for(int q=0;q<kQuestCount;q++) {
  for(int stage=0;stage<4;stage++) {
   Bundle b;
   b.log.stages[static_cast<std::size_t>(q)]=static_cast<std::uint8_t>(stage);
   if(stage==3) { b.log.endings[static_cast<std::size_t>(q)]=1; b.log.choices[static_cast<std::size_t>(q)]=1; }
   const std::string text=b.journal();
   require(!questTextNamesBoss(text.c_str()),"C2: journal output never names an undiscovered boss (M1 display + short name rule)");
  }
 }
}

using Inputs=std::array<Input,12>;
static Inputs idleInputs() { Inputs in{}; for(auto& p:in) p.connected=true; return in; }

// Drives a WinterRomance through the first arc and three Year Two
// moments with the existing arrive/open/step protocol (the mirror
// suite's idiom), so the reload test exercises a valid mid-progress
// winter state instead of a hand-built one.
static WinterRomance drivenWinter() {
 WinterRomance winter; auto world=DistrictWorld{}; world.exploring=true; world.area=AreaId::Canal; world.visited=3; world.walkers[0]={-3,2.4f};
 for(int serial=1;serial<=40 && winter.continuation.stage<3;serial++) { world.visits[1]=serial; winter.arrive(serial); if(winter.eligible() || winter.eligibleYearTwo()) { require(winter.open(world,1),"driven winter moment opens"); for(int t=0;t<kCounterMinTicks;t++) winter.step(idleInputs(),1,world); auto in=idleInputs(); in[0].interact=true; winter.step(in,1,world); } }
 return winter;
}

static void reloadIdentityTests() {
 // Save/reload of every derivation driver leaves the context
 // journal byte-identical: the journal reads persisted state only.
 Bundle b;
 for(int q=0;q<kQuestCount;q++) { const int stage=q%4; b.log.stages[static_cast<std::size_t>(q)]=static_cast<std::uint8_t>(stage); b.log.endings[static_cast<std::size_t>(q)]=static_cast<std::uint8_t>(stage==3?(q%5)+1:0); b.log.choices[static_cast<std::size_t>(q)]=static_cast<std::uint8_t>(stage>=2?q%3:0) /* quest depth 6: a choice exists only once a quest is active */; b.log.marks[static_cast<std::size_t>(q)]=static_cast<std::uint8_t>(q%2); }
 b.narrative.visits=7; b.narrative.stage=4; b.narrative.events=15; b.narrative.flags=kAskedSpecials; // a valid acknowledged narrative: events == (1<<stage)-1
 b.hospital.stage=HospitalStage::Changed; b.hospital.observations=3; // Changed requires at least 3 observations
 b.fortune.page=2;
 b.winter=drivenWinter();
 require(b.winter.progress.complete() && b.winter.continuation.stage==3,"reload: driven winter reaches Year Two stage 3");
 require(validWinter(b.winter),"reload: driven winter is a valid save state");
 for(int a=0;a<static_cast<int>(AreaId::Count);a++) b.world.visits[static_cast<std::size_t>(a)]=a+1;
 b.world.visited=(1u<<static_cast<unsigned>(AreaId::Count))-1u; b.world.exploring=true; // visited bits must match the visit counts exactly (all 12 areas since Wave 2)
 b.world.area=AreaId::Market;
 const std::string before=b.journal();
 Bundle c;
 require(loadQuests(saveQuests(b.log),c.log),"reload: quest log round-trips");
 require(loadNarrative(saveNarrative(b.narrative),c.narrative),"reload: narrative round-trips");
 require(loadHospital(saveHospital(b.hospital),c.hospital),"reload: hospital round-trips");
 require(loadFortune(saveFortune(b.fortune),c.fortune),"reload: fortune round-trips");
 require(loadWinter(saveWinter(b.winter),c.winter),"reload: winter round-trips");
 require(loadWorld(saveWorld(b.world),c.world),"reload: world round-trips");
 c.bosses=b.bosses; c.progress=b.progress; c.loadouts=b.loadouts;
 require(c.journal()==before,"reload: the context journal is byte-identical after a save/reload round-trip");
}

static void lineBoundTests() {
 // The 150-char HUD bound holds over the same four modes the
 // text-focus suite measures, with the Change 2 content included.
 for(int mode=0;mode<4;mode++) {
  Bundle b;
  for(int q=0;q<kQuestCount;q++) { if(mode==1) b.log.stages[static_cast<std::size_t>(q)]=2; else if(mode==2) { b.log.stages[static_cast<std::size_t>(q)]=3; b.log.choices[static_cast<std::size_t>(q)]=1; b.log.endings[static_cast<std::size_t>(q)]=2; } else if(mode==3) { b.log.stages[static_cast<std::size_t>(q)]=static_cast<std::uint8_t>(q%4); b.log.choices[static_cast<std::size_t>(q)]=static_cast<std::uint8_t>(q%5); } }
  b.log.achievements=0xFFFFFFFFu;
  const std::string text=b.journal();
  std::size_t start=0,longest=0;
  while(start<text.size()) { const std::size_t nl=text.find('\n',start); const std::size_t len=(nl==std::string::npos?text.size():nl)-start; longest=std::max(longest,len); if(nl==std::string::npos) break; start=nl+1; }
  require(longest<=150,"line bound: no journal line exceeds 150 chars in any mode");
 }
}

int main() {
 wrapTests();
 discoveredTextTests();
 storyRewriteTests();
 chainSplitTests();
 handBuiltTests();
 dividerTests();
 endingResultTests();
 rewardNextTests();
 c2SweepTests();
 reloadIdentityTests();
 lineBoundTests();
 std::cout<<"r1_journal_stage: "<<checks<<" checks passed\n";
 return 0;
}
