// R1 M5 tests: the single story renderer, chain accessor equivalence,
// voice re-point equivalence, and the deletion audit pins.
//
// The renderer reads the stage and option tables plus the per-quest
// state view; this suite proves it against an INDEPENDENT oracle
// recomputed from the stage and option tables with the modal rules
// spelled out separately (exact-visit beats, result only on
// chosenAt+1, branch menu shape, rain tally). It is not a tautology:
// the oracle below re-derives every string from the tables, and the
// M0 pins in r1_journal_story_tests pin the same output as literals.
//
// Chain accessors: marks sweeps 0..255 per chain quest prove the
// accessors, flag readers, and setters behave identically to the
// literal marks encoding (step = marks & 3, flag = marks & 4), and
// that the encoding values now come from the stage definitions.
//
// Voice: the counter voice output for a matrix of story states must
// carry the same story fragments as the single renderer (the voice
// shaping rules themselves are pinned by tests/voice_tests.cpp).
//
// Deletion completeness and the direct-read audit are grep-verified
// (see the M5 report): no production file references a deleted
// symbol, and no dialogue renderer indexes QuestLog arrays directly.
// This suite compiles against the post-deletion headers, which is
// itself proof that no test helper here needs the old table.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/quest_records.h"
#include "gameplay/quest_views.h"
#include "gameplay/session.h"
#include "gameplay/story_quests.h"
#include "gameplay/voice_text.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& s,const std::string& frag) { return s.find(frag)!=std::string::npos; }
static bool lacks(const std::string& s,const std::string& frag) { return s.find(frag)==std::string::npos; }

// --- Independent oracle: recompute the expected full story text
// from the stage and option tables, spelling out the modal rules
// without calling the renderer. Modal quests render the generic
// branch menu here (null modals), so the oracle covers beats,
// branch menus, results, and the rain tally; modal branches are
// covered by the correspondence checks below. ---
static std::string oracleStoryText(const QuestLog& log,int clock,StoryTrigger trigger,int selection) {
 std::string text;
 for(int quest:kStoryQuestOrder) {
  const QuestRecord* rec=questRecord(quest);
  if(rec==nullptr || rec->kind!=QuestKind::Story) continue;
  const bool triggerOk=(rec->trigger==QuestTrigger::Counter && trigger==StoryTrigger::Counter) || (rec->trigger==QuestTrigger::Market && trigger==StoryTrigger::Market);
  if(!triggerOk) continue;
  const auto q=static_cast<std::size_t>(quest);
  const int lifecycle=static_cast<int>(log.stages[q]);
  const int choice=static_cast<int>(log.choices[q]);
  const int chosenAt=static_cast<int>(log.chosenAt[q]);
  const std::string title=rec->title;
  const QuestStageDef* branchDef=questStage(*rec,rec->dialogueHooks.branchStage);
  if(lifecycle==3 && clock==chosenAt+1 && choice>0) {
   const char* result="";
   if(branchDef!=nullptr && choice>=1 && choice<=branchDef->optionCount) result=kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset+choice-1)].result;
   text+="\n["+title+"] "+result;
   continue;
  }
  if(lifecycle!=2) continue;
  // Branch predicate, spelled out independently: chain quests are
  // pending whenever active and unchosen; the rest need the branch
  // clock (one past the last Visit threshold).
  bool atBranch=false;
  if(choice==0) {
   if(quest==13 || quest==15 || quest==23) atBranch=true;
   else {
    int last=0;
    for(int s=0;s<rec->stageCount;s++) { const auto* st=questStage(*rec,s); if(st->advanceKind==StageAdvance::Visit && st->advanceParam>last) last=st->advanceParam; }
    atBranch=clock>=last+1;
   }
  }
  if(atBranch && quest==12) {
   // The Alleyway Chairman is an event: its branch renders only where
   // the regulars' crate is (marks: low two bits 2 = tried, bits 2-3 =
   // the earned ending, 0 accepted), never a menu.
   const int m=static_cast<int>(log.marks[q]);
   if((m&3)==2) text+="\n["+title+"] "+std::string(((m>>2)&3)==0?"The Chairman took your saucer.":"The Chairman did not take your saucer.")+" Press Confirm at the regulars' crate by the west wall to tell them.";
   else text+="\n["+title+"] The Chairman is watching the Market's side door. Press Confirm at the regulars' crate by the west wall to take a saucer of broth to it.";
   continue;
  }
  if(atBranch && quest==21) {
   // The Great Chicken Sit-In is an event: its branch renders only
   // where the protesters' ring is (marks: low two bits 2 = sat in,
   // high four bits = eggs saved), never a menu.
   const int m=static_cast<int>(log.marks[q]);
   if((m&3)==2) text+="\n["+title+"] The sit-in is over: "+std::to_string(std::min(m>>4,8))+" of 8 eggs saved. Press Confirm at the protesters' ring in front of the Market's counter to tell them.";
   else text+="\n["+title+"] The protesters are sitting in front of the Market's counter, and the chicken has started rolling its eggs toward the restaurant. Press Confirm at their ring to sit with them.";
   continue;
  }
  if(atBranch) {
   // Subject-verb agreement (d8a6eeb): a plural NPC key, which ends in
   // "s", takes "ask"; a singular one takes "asks".
   const std::string npc=rec->defaultTarget.key!=nullptr?rec->defaultTarget.key:"";
   text+="\n["+title+"] "+npc+(!npc.empty() && npc[npc.size()-1]=='s'?" ask":" asks")+". Choose what happens next:";
   if(quest==4) text+="\nPredicted rain "+std::to_string(std::max(0,clock-3))+" times. It rained "+std::to_string(static_cast<int>(log.marks[q]))+" times.";
   if(branchDef!=nullptr) for(int i=0;i<branchDef->optionCount;i++) {
    const auto& opt=kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset+i)];
    text+="\n"+std::string(i==selection?"> ":"  ")+opt.text;
    if(opt.needsVictory) text+=" (win the opening fight first)";
   }
   // Quest depth pass 2 consequence note, derived from the option
   // rewards independently: finality always, variance only when the
   // options pay differently.
   bool vary=false;
   if(branchDef!=nullptr) for(int i=1;i<branchDef->optionCount;i++) {
    const auto& a0=kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset)];
    const auto& ai=kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset+i)];
    if(a0.reward.soy!=ai.reward.soy || a0.reward.achievement!=ai.reward.achievement) vary=true;
   }
   text+=vary?"\nThe choice is final. Some endings carry a reward.":"\nThe choice is final.";
   text+="\nLeft stick up/down: choose | Cross/R1: decide.";
   continue;
  }
  if(quest!=15 && quest!=23 && quest!=13) for(int s=0;s<rec->stageCount;s++) {
   const auto* st=questStage(*rec,s);
   if(st->advanceKind==StageAdvance::Visit && st->text[0]!=0 && clock==st->advanceParam) text+="\n["+title+"] "+st->text;
  }
 }
 return text;
}

static QuestLog logWith(int q,int stage,int choice=0,int chosenAt=0,int marks=0,int ending=0) {
 QuestLog l;
 const auto i=static_cast<std::size_t>(q);
 l.stages[i]=static_cast<std::uint8_t>(stage); l.choices[i]=static_cast<std::uint8_t>(choice);
 l.chosenAt[i]=static_cast<std::uint8_t>(chosenAt); l.marks[i]=static_cast<std::uint8_t>(marks); l.endings[i]=static_cast<std::uint8_t>(ending);
 return l;
}

int main() {
 require(validQuestRecords(),"M5: record table valid");
 // --- 1. Single-renderer equivalence: the full (quest, lifecycle,
 // choice, clock, selection, trigger) matrix vs the oracle. Null
 // modals, so modal quests render generic branch menus here. ---
 for(int quest:kStoryQuestOrder) {
  const QuestRecord* rec=questRecord(quest);
  const StoryTrigger trigger=rec->trigger==QuestTrigger::Counter?StoryTrigger::Counter:StoryTrigger::Market;
  const StoryTrigger other=trigger==StoryTrigger::Counter?StoryTrigger::Market:StoryTrigger::Counter;
  for(int lifecycle=0;lifecycle<=3;lifecycle++) for(int clock=0;clock<=40;clock++) for(int selection=0;selection<5;selection++) {
   for(int variant=0;variant<3;variant++) {
    int choice=0,chosenAt=0,marks=0,ending=0;
    if(variant==1) { choice=1; chosenAt=clock-1; ending=1; }
    if(variant==2) { choice=2; chosenAt=clock-1; marks=3; ending=4; }
    if(lifecycle==3 && variant==0) { choice=1; chosenAt=clock-1; ending=1; }
    const QuestLog log=logWith(quest,lifecycle,choice,chosenAt,marks,ending);
    const std::string got=storyText(log,clock,trigger,false,selection);
    const std::string want=oracleStoryText(log,clock,trigger,selection);
    require(got==want,"M5: renderer equals the independent oracle across the matrix");
    require(got==storyTextFromStages(log,clock,trigger,false,selection),"M5: storyText delegates to the single renderer");
    // The wrong trigger renders nothing for a lone quest.
    require(storyText(log,clock,other,false,selection).empty(),"M5: wrong trigger renders nothing");
   }
  }
 }
 // Torn choice: a completed quest whose choice exceeds the option
 // range is never result-due (quest depth 6), so it renders nothing
 // instead of the old header with an empty result line.
 { const QuestLog tornLog=logWith(7,3,5,4,0,1);
   require(storyText(tornLog,5,StoryTrigger::Counter,false,0).empty(),"M5: torn choice renders no empty result"); }
 // Choice 255 is loader-unreachable (validQuestLog caps choices at 5)
 // and must render the same as any torn choice (nothing), never index
 // out of range.
 { const QuestLog torn255=logWith(7,3,255,4,0,1);
   require(storyText(torn255,5,StoryTrigger::Counter,false,0).empty(),"M5: choice 255 renders no empty result"); }
 // Multi-quest concatenation follows the story order, with several
 // quests active at once, over the clock sweep.
 for(int clock=0;clock<=40;clock++) {
  QuestLog log;
  for(int quest:kStoryQuestOrder) log.stages[static_cast<std::size_t>(quest)]=2;
  require(storyText(log,clock,StoryTrigger::Counter,false,0)==oracleStoryText(log,clock,StoryTrigger::Counter,0),"M5: all-active Counter concatenation matches the oracle");
  require(storyText(log,clock,StoryTrigger::Market,false,0)==oracleStoryText(log,clock,StoryTrigger::Market,0),"M5: all-active Market concatenation matches the oracle");
 }
 // --- 2. Modal correspondence: with exactly one modal quest
 // contributing, the full text is exactly "\n" + the open-modal-only
 // text, across modal stages, selections, minutes, and deferrals. ---
 {
  for(int stage=0;stage<=3;stage++) for(int sel=0;sel<4;sel++) for(int pos=-1;pos<3;pos++) {
   QuestLog log; log.stages[6]=2;
   Debate d; d.stage=static_cast<DebateStage>(stage); d.selection=sel; d.position=pos; d.support=1; d.closedAt=-1;
   const std::string modal=storyModalText(log,7,StoryTrigger::Counter,&d);
   const std::string full=storyText(log,7,StoryTrigger::Counter,false,0,&d);
   if(stage==0) require(modal.empty(),"M5: closed debate renders nothing open-only");
   else require(full=="\n"+modal,"M5: debate full text is the open-modal text plus its newline");
  }
  for(int stage=0;stage<=4;stage++) for(int sel=0;sel<4;sel++) for(int marks:{0,2,4,6}) {
   QuestLog log; log.stages[15]=2; log.marks[15]=static_cast<std::uint8_t>(marks);
   RestaurantModal r; r.stage=static_cast<RestaurantStage>(stage); r.selection=sel; r.option=1; r.deferredAt=-1;
   const std::string modal=storyModalText(log,1,StoryTrigger::Counter,nullptr,&r);
   const std::string full=storyText(log,1,StoryTrigger::Counter,false,0,nullptr,&r);
   if(stage==0) require(modal.empty(),"M5: closed restaurant renders nothing open-only");
   else require(full=="\n"+modal,"M5: restaurant full text is the open-modal text plus its newline");
  }
  for(int stage=0;stage<=4;stage++) for(int sel=0;sel<5;sel++) for(int marks:{0,1,2,4,8,255}) {
   QuestLog log; log.stages[23]=2; log.marks[23]=static_cast<std::uint8_t>(marks);
   CompetitionModal c; c.stage=static_cast<CompetitionStage>(stage); c.selection=sel; c.option=2; c.deferredAt=-1;
   const std::string modal=storyModalText(log,1,StoryTrigger::Counter,nullptr,nullptr,&c);
   const std::string full=storyText(log,1,StoryTrigger::Counter,false,0,nullptr,nullptr,&c);
   if(stage==0) require(modal.empty(),"M5: closed competition renders nothing open-only");
   else require(full=="\n"+modal,"M5: competition full text is the open-modal text plus its newline");
  }
  for(int stage=0;stage<=3;stage++) for(int sel=0;sel<3;sel++) for(int minute:{0,132,133,150,180,181,480}) for(int nh=0;nh<2;nh++) {
   QuestLog log; log.stages[13]=2;
   LateNightModal l; l.stage=static_cast<LateNightStage>(stage); l.selection=sel; l.option=1; l.notHere=nh!=0; l.deferredAt=-1;
   const std::string modal=storyModalText(log,1,StoryTrigger::Market,nullptr,nullptr,nullptr,&l,minute);
   const std::string full=storyText(log,1,StoryTrigger::Market,false,0,nullptr,nullptr,nullptr,&l,minute);
   if(stage==0) require(modal.empty(),"M5: closed late-night renders nothing open-only");
   else require(full=="\n"+modal,"M5: late-night full text is the open-modal text plus its newline");
  }
  // First pending wins for the open-only entry; the full text still
  // concatenates both modals.
  { QuestLog log; log.stages[6]=2; log.stages[15]=2;
    Debate d; d.begin(); RestaurantModal r; r.begin(RestaurantStage::Taste);
    const std::string modal=storyModalText(log,7,StoryTrigger::Counter,&d,&r);
    require(has(modal,"[The Great Ramen Debate] ") && lacks(modal,"The Ramen That Saved the Restaurant"),"M5: open-only returns the first pending quest's modal");
    const std::string full=storyText(log,7,StoryTrigger::Counter,false,0,&d,&r);
    require(has(full,"The Great Ramen Debate") && has(full,"The Ramen That Saved the Restaurant"),"M5: full text concatenates both modals"); }
  // F2+F3+F4 batch, F4: a non-modal pending quest renders alone
  // open-only. The branch used to sit below the visible scroll of the
  // full counter text, where the cursor could not reach it.
  { QuestLog log; log.stages[7]=2; Debate d; d.begin();
    require(storyModalText(log,4,StoryTrigger::Counter,&d)=="[The Perfect Pressure] The engineers ask. Choose what happens next:\n> Add tasting data to the objective\n  Tell them the model is the achievement\n  Ask a chef to taste it\nThe choice is final.\nLeft stick up/down: choose | Cross/R1: decide.\nCircle: back.","M5: non-modal pending quest renders alone open-only"); }
  // Deferrals render nothing open-only and the deferral line in full.
  { QuestLog log; log.stages[6]=2; Debate d; d.closedAt=7;
    require(storyModalText(log,7,StoryTrigger::Counter,&d).empty(),"M5: deferred debate renders nothing open-only");
    require(has(storyText(log,7,StoryTrigger::Counter,false,0,&d),"Come back on another visit."),"M5: deferred debate renders the deferral in full"); }
 }
 // --- 3. Chain-modal accessor equivalence: marks sweep 0..255 per
 // chain quest. Step, flags, setters, and the stage-table encoding
 // all agree with the literal marks encoding. ---
 {
  // The encoding values live in the stage definitions: the branch
  // stage advanceParam is the step mask, the result stage
  // advanceParam is the flag bit (0 when the quest has no flag).
  const auto* rec13=questRecord(13); const auto* rec15=questRecord(15); const auto* rec23=questRecord(23);
  require(questStage(*rec13,rec13->dialogueHooks.branchStage)->advanceParam==3,"M5: quest 13 branch stage carries the step mask");
  require(questStage(*rec13,rec13->dialogueHooks.resultStage)->advanceParam==0,"M5: quest 13 result stage carries no flag bit");
  require(questStage(*rec15,rec15->dialogueHooks.branchStage)->advanceParam==3,"M5: quest 15 branch stage carries the step mask");
  require(questStage(*rec15,rec15->dialogueHooks.resultStage)->advanceParam==4,"M5: quest 15 result stage carries the solid flag bit");
  require(questStage(*rec23,rec23->dialogueHooks.branchStage)->advanceParam==3,"M5: quest 23 branch stage carries the step mask");
  require(questStage(*rec23,rec23->dialogueHooks.resultStage)->advanceParam==4,"M5: quest 23 result stage carries the praise flag bit");
  for(int marks=0;marks<=255;marks++) {
   QuestLog log;
   log.marks[13]=static_cast<std::uint8_t>(marks);
   require(lateNightChainStep(log)==(marks&3),"M5: late-night step equals marks masked, full sweep");
   log.marks[15]=static_cast<std::uint8_t>(marks);
   require(restaurantChainStep(log)==(marks&3),"M5: restaurant step equals marks masked, full sweep");
   require(restaurantEntrySolid(log)==((marks&4)!=0),"M5: restaurant solid flag equals the flag bit, full sweep");
   log.marks[23]=static_cast<std::uint8_t>(marks);
   require(competitionChainStep(log)==(marks&3),"M5: competition step equals marks masked, full sweep");
   require(competitionEarnedPraise(log)==((marks&4)!=0),"M5: competition praise flag equals the flag bit, full sweep");
  }
  { QuestLog log; lateNightSetSawLight(log); require(log.marks[13]==1,"M5: late-night setter writes step 1");
    lateNightSetCooked(log); require(log.marks[13]==2,"M5: late-night setter writes step 2"); }
  { QuestLog log; restaurantSetTasted(log); require(log.marks[15]==1,"M5: restaurant setter writes step 1");
    restaurantSetEntered(log,true); require(log.marks[15]==6,"M5: restaurant setter writes step 2 plus the solid flag");
    restaurantSetEntered(log,false); require(log.marks[15]==2,"M5: restaurant setter writes step 2 without the flag"); }
  { QuestLog log; competitionSetRegistered(log); require(log.marks[23]==1,"M5: competition setter writes step 1");
    competitionSetJudged(log,true); require(log.marks[23]==6,"M5: competition setter writes step 2 plus the praise flag");
    competitionSetJudged(log,false); require(log.marks[23]==2,"M5: competition setter writes step 2 without the flag"); }
  require(validRestaurantQuest(),"M5: restaurant chain encoding still fits the one scratch byte");
 }
 // --- 4. Choice engine equivalence: every quest and option resolves
 // through the typed rewards exactly as the old name resolution did
 // (soy names and achievement names from the option table). ---
 for(int quest:kStoryQuestOrder) {
  const QuestRecord* rec=questRecord(quest);
  const QuestStageDef* branchDef=questStage(*rec,rec->dialogueHooks.branchStage);
  for(int o=0;o<branchDef->optionCount;o++) {
   const QuestOptionDef* opt=storyOption(quest,o);
   require(opt!=nullptr && opt==&kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset+o)],"M5: storyOption reads the branch option range");
   QuestLog log; CampaignProgress progress;
   log.stages[static_cast<std::size_t>(quest)]=2;
   const bool canLiberate=true;
   const unsigned beforeAch=log.achievements;
   require(storyChoose(log,progress,quest,o,40,canLiberate),"M5: every option chooses through the typed engine");
   require(log.choices[static_cast<std::size_t>(quest)]==o+1 && log.stages[static_cast<std::size_t>(quest)]==3 && log.endings[static_cast<std::size_t>(quest)]==opt->ending,"M5: choice records option, completion, and ending");
   if(opt->reward.soy!=-1) {
    const unsigned bit=1u<<static_cast<unsigned>(opt->reward.soy);
    bool granted=false; for(const auto& owned:progress.owned) if((owned&bit)!=0) granted=true;
    require(granted,"M5: soy option reward grants the sauce");
   }
   if(opt->reward.achievement!=-1) require((log.achievements&~beforeAch)==(1u<<static_cast<unsigned>(opt->reward.achievement)),"M5: achievement option reward unlocks the achievement");
   if(opt->reward.soy==-1 && opt->reward.achievement==-1) require(log.achievements==beforeAch,"M5: rewardless option grants nothing");
   require(!storyChoose(log,progress,quest,o,40,canLiberate),"M5: a completed quest cannot be chosen again");
  }
  require(storyOption(quest,-1)==nullptr && storyOption(quest,branchDef->optionCount)==nullptr,"M5: storyOption rejects out-of-range options");
  require(storyOption(-1,0)==nullptr && storyOption(kQuestCount,0)==nullptr,"M5: storyOption rejects out-of-range quests");
 }
 // The victory gate: quest 11 option 0 needs a victory.
 { QuestLog log; CampaignProgress progress; log.stages[11]=2;
   require(!storyChoose(log,progress,11,0,15,false),"M5: liberation rejected without a victory");
   require(storyChoose(log,progress,11,0,15,true),"M5: liberation accepted with a victory"); }
 // --- 5. Voice re-point equivalence: the counter voice speaks
 // exactly the shaped single-renderer output for the same state, and
 // the open modal alone when a modal is open. (Queue, pacing, and
 // interruption rules are pinned by voice_tests.)
 for(int quest:kStoryQuestOrder) {
  const QuestRecord* rec=questRecord(quest);
  if(rec->trigger!=QuestTrigger::Counter) continue;
  for(int clock:{1,4,7,16,30,40}) {
   auto heap=std::make_unique<Session>();
   Session& s=*heap;
   s.meal.counterOpen=true; s.opening.stage=OpeningStage::Fight;
   s.story.visits=clock;
   s.quests.stages[static_cast<std::size_t>(quest)]=2;
   const std::string rendered=storyTextFromStages(s.quests,clock,StoryTrigger::Counter,false,0,&s.storyQuests.debate,&s.storyQuests.restaurant,&s.storyQuests.competition,&s.storyQuests.lateNight,s.clock.minuteOfDay);
   const std::string shaped=voiceShapeModalText(rendered,false);
   const std::string spoken=voiceCounterText(s,15);
   if(!shaped.empty()) require(has(spoken,shaped),"M5: voice speaks the shaped single-renderer output verbatim");
   else require(!has(spoken,rec->title),"M5: silent renderer means a silent story piece in voice");
  }
 }
 { auto heap=std::make_unique<Session>();
   Session& s=*heap;
   s.meal.counterOpen=true; s.opening.stage=OpeningStage::Fight;
   s.story.visits=7; s.quests.stages[6]=2; s.storyQuests.debate.begin();
   const std::string modal=storyModalText(s.quests,7,StoryTrigger::Counter,&s.storyQuests.debate);
   require(!modal.empty(),"M5: open debate modal has open-only text");
   require(voiceCounterText(s,15)==voiceShapeModalText(modal,false),"M5: voice speaks the open modal alone"); }
 // Voice dialogue branch: an open modal silences the counter
 // dialogue (modal text is not dialogue), matching pre-M5 behavior.
 { auto heap=std::make_unique<Session>();
   Session& s=*heap;
   s.meal.counterOpen=true; s.opening.stage=OpeningStage::Fight;
   s.story.visits=7; s.quests.stages[6]=2; s.storyQuests.debate.begin();
   require(voiceCounterDialogue(s,15).empty(),"M5: open story modal silences counter dialogue");
   s.storyQuests.debate.close();
   require(!voiceCounterDialogue(s,15).empty(),"M5: closed modal restores the cook greeting"); }
 std::cout<<"r1_m5: "<<checks<<" checks passed\n";
 return 0;
}
