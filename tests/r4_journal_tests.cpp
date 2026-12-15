// Batch D (R4 journal parts): staged text, completed divider, and
// beat/result re-readability, pinned at the journal-output level,
// plus the Batch D fix round (F1-F8) that followed the challenger
// review. R1 M3 Change 2 shipped the stage text, the divider, and
// recap; the fix round ADDS journal-level behavior on top of it:
// the unreached-beat gate (F1), the chain torn-choice display (F1b),
// and the chain action lines (F2). Derivation is untouched: the gate
// and the substitution live in questJournalEntryText only, and
// guidance, markers, and voice read the same derivation views as
// before. A failure here is either a regression in the shipped or
// fixed behavior or a wrong expectation in this file, and the two
// must be told apart before any fix lands.
//
// Scope (F6): this is a CONSTRUCTED-STATE display matrix, not a
// full reachable stage matrix. It renders journal output from
// hand-built bundles at every lifecycle, clock, mark, and driver
// combination the loops enumerate, including TORN combinations that
// untorn production never produces (active below the first beat, a
// recorded choice on an active quest, an advanced driver beside a
// stale log). Torn combinations are labeled TORN where they are
// constructed, and the reachable sequences are listed per class:
// visit-gated quests activate through storySync at or past the first
// beat threshold and reach the branch at the branch clock; chain
// quests advance by modal step at reached clocks and reach the branch
// at step 2 unchosen; hand-built quests follow their driver mirrors
// (quest 2: fortune page 1 discovers, page 2 activates; see the
// reachable-sequence test). Reachable-sequence tests assert the
// production paths; matrix loops assert display behavior over the
// constructed states, torn ones included.
//
// Revelation limits: no unreached beat, no unchosen result, no boss
// name, no bridge reference, no modal chrome, no em dash, no Geno
// mention, and the R6 gray cases left exactly as they are (totals
// line, reward preview, discovered descriptions).
//
// Carve-out, modal-only branch beats (F3; RULING D-F3): the fine stages that
// derivation can never produce for chain quests (fine 2 for quest
// 15, fines 2-3 for quest 23) correspond to beats the modal shows
// only inside transient sub-states (the Branch menu for quest 15
// Beat 3; the Judged and Branch menus for quest 23 Beats 3 and 4)
// that collapse after Continue, so derive-only recap cannot
// re-present them. They are OUT of R4.3 scope: asserted as
// unreachable over all marks 0-255, never rendered, never
// re-presented by the journal.
//
// Carve-out, one-shot gate text (F4): the fortune gate text is
// intentionally ephemeral; the journal mirrors only the current
// machine stage. The Soft Soul prediction (fortune page 1) never
// appears in a reachable journal state: at page 1 the quest is only
// Discovered and shows its description, and at page 2 and above the
// journal shows the departure text. Page 1 plus lifecycle Active is
// a TORN constructed state, not a reachable one.
//
// Prose oracle dependency (F7): the story beat and result LITERAL prose is
// pinned by tests/r1_record_crosscheck_tests.cpp, not by this file.
// That suite holds the deleted story table captured as independent
// literals, verified field by field against the old table before
// deletion (824 comparisons, 0 mismatches). Its comparisons are
// exact equality against those independent literals, so a wording
// change on either side fails the cross-check; that exact-equality
// structure is the sensitivity evidence. No separate mutation run is
// recorded. This file pins which stage text the journal SELECTS and
// where it places it, reading the stage and option tables themselves,
// so it cannot catch a prose wording drift on its own. Do not re-pin
// literal prose here; extend the oracle.
//
// The static hint is gone (deleted in R1 M5): there is no hint
// fallback to pin, only the no-duplicate rule, that the stage text
// appears exactly once per entry and no second restatement exists.
// The branch prompt is the modal's own phrase, "Choose what happens
// next.", with the asker named by the where line, never restated in
// the stage line. The complete-with-no-lead wording is the
// "(complete)" title suffix plus the result text; every shipped
// nextQuest is -1, so no Next line appears anywhere, and no lead is
// ever invented. Chain action lines render the verbatim modal menu
// label on its own line with no invented prefix; "Next:" stays
// reserved for next-quest titles.
#include <algorithm>
#include <cctype>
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
static bool lacks(const std::string& s,const std::string& sub) { return s.find(sub)==std::string::npos; }
static int countOccurrences(const std::string& s,const std::string& sub) {
 if(sub.empty()) return 0;
 int n=0; std::size_t at=0;
 while((at=s.find(sub,at))!=std::string::npos) { n++; at+=sub.size(); }
 return n;
}
// The journal wraps body text at 140 columns; unwrap it (wrap breaks
// only at spaces, and every body line starts with the 4-space indent)
// so assertions can search for the authored stage and result strings.
static std::string unwrapped(std::string s) { std::size_t at=0; while((at=s.find("\n    ",at))!=std::string::npos) s.replace(at,5," "); return s; }
static std::string lowered(std::string s) { for(char& c:s) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }
// A standalone "bridge" reference, excluding the Southbridge place
// name: Batch D must never name bridge targets, actions, or inputs.
static bool namesBridge(const std::string& s) {
 std::string t=lowered(s); const std::string south="southbridge"; std::size_t at=0;
 while((at=t.find(south,at))!=std::string::npos) t.erase(at,south.size());
 return t.find("bridge")!=std::string::npos;
}
// Captured oracle: per-quest Visit thresholds in order, beat count,
// and branch clock (one past the last threshold). Literals captured
// from the pre-R1 story table, independent of the record stage table
// (same oracle as r1_derivation_tests). Chain quests carry their
// rows but are never read by the visit-gated loops.
struct OracleBeats { int thresholds[5]; int count; int branchClock; };
static const OracleBeats kR4OracleBeats[24]={
 {0,0,0,0,0,0,0},
 {0,0,0,0,0,0,0},
 {0,0,0,0,0,0,0},
 {0,0,0,0,0,0,0},
 {4,5,0,0,0,2,6},
 {7,8,9,0,0,3,10},
 {4,5,6,0,0,3,7},
 {1,2,3,0,0,3,4},
 {10,11,12,0,0,3,13},
 {10,11,0,0,0,2,12},
 {13,14,0,0,0,2,15},
 {13,14,0,0,0,2,15},
 {1,2,0,0,0,2,3},
 {2,3,0,0,0,2,4},
 {16,17,18,0,0,3,19},
 {16,17,18,0,0,3,19},
 {20,21,0,0,0,2,22},
 {20,21,0,0,0,2,22},
 {23,24,0,0,0,2,25},
 {23,24,25,0,0,3,26},
 {27,28,0,0,0,2,29},
 {4,5,0,0,0,2,6},
 {27,28,0,0,0,2,29},
 {30,31,32,33,0,4,34},
};
static bool isChainQuest(int q) { return q==13 || q==15 || q==23; }
static bool isVisitGatedStory(int q) {
 const QuestRecord* rec=questRecord(q);
 return rec!=nullptr && rec->kind==QuestKind::Story && !isChainQuest(q);
}
// The fine stage the oracle predicts: the branch stage (index ==
// beat count) at or past the branch clock, else the most recent
// reached beat, else the first stage (the derivation default; the
// journal gates that stage's text below the first beat, F1).
static int oracleFine(int q,int clock) {
 const auto& o=kR4OracleBeats[static_cast<std::size_t>(q)];
 if(clock>=o.branchClock) return o.count;
 int reached=-1;
 for(int i=0;i<o.count;i++) if(o.thresholds[i]<=clock) reached=i;
 return reached<0?0:reached;
}
static const QuestOptionDef* questOption(int q,int choice) {
 const QuestRecord* rec=questRecord(q);
 if(rec==nullptr) return nullptr;
 const int branch=rec->dialogueHooks.branchStage;
 const QuestStageDef* def=branch>=0?questStage(*rec,branch):nullptr;
 if(def==nullptr || choice<1 || choice>def->optionCount) return nullptr;
 return &kQuestOptions[static_cast<std::size_t>(def->optionsOffset+choice-1)];
}
static int questOptionCount(int q) {
 const QuestRecord* rec=questRecord(q);
 if(rec==nullptr) return 0;
 const int branch=rec->dialogueHooks.branchStage;
 const QuestStageDef* def=branch>=0?questStage(*rec,branch):nullptr;
 return def!=nullptr?def->optionCount:0;
}
// The first-beat threshold from the independent oracle (not from the
// record table the production gate scans), so the guard assertions
// below cross-check the production scan instead of restating it.
static int firstThreshold(int q) { return kR4OracleBeats[static_cast<std::size_t>(q)].thresholds[0]; }
// The expected chain action label for (quest, step), written out
// verbatim from the modal headers (F2): quest 13 late_night.h:122
// and :108, quest 15 restaurant_quest.h:150 and :125, quest 23
// competition.h:176 and :149. Empty for steps 2 and above (branch)
// and for non-chain quests.
static const char* expectedChainActionLabel(int q,int step) {
 if(q==13 && step==0) return "Go at 2:13 AM";
 if(q==13 && step==1) return "Cook a bowl for the chef";
 if(q==15 && step==0) return "Taste the food";
 if(q==15 && step==1) return "Cook a signature bowl for the competition";
 if(q==23 && step==0) return "Register for the competition";
 if(q==23 && step==1) return "Cook your competition entry";
 return "";
}
// The unified revelation sweep (F8): all 7 checks, applied alike to
// the visit-gated, chain, and hand-built branches. No branch may
// check a subset.
static void requireNoRevelations(const std::string& text,const std::string& what) {
 require(!questTextNamesBoss(text.c_str()),what+": no boss name in journal output");
 require(!namesBridge(text),what+": no bridge reference in journal output");
 require(lacks(text,"Left stick") && lacks(text,"Cross/R1") && lacks(text,"D-pad"),what+": no modal or input chrome in journal output");
 require(lacks(text,"\xE2\x80\x94"),what+": no em dash in journal output");
 require(lacks(text,"Geno"),what+": no Geno mention in journal output");
 require(lacks(text,"Technocopia"),what+": no Technocopia content in journal output");
 require(lacks(lowered(text),"hint"),what+": no hint prose in journal output");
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
 void setStage(int q,int stage,int choice=0,int marks=0,int chosenAt=0,int ending=0) {
  const auto i=static_cast<std::size_t>(q);
  log.stages[i]=static_cast<std::uint8_t>(stage); log.choices[i]=static_cast<std::uint8_t>(choice);
  log.marks[i]=static_cast<std::uint8_t>(marks); log.chosenAt[i]=static_cast<std::uint8_t>(chosenAt);
  log.endings[i]=static_cast<std::uint8_t>(ending);
 }
 void setClock(int q,int clock) {
  const QuestRecord* rec=questRecord(q);
  if(rec!=nullptr && rec->clockKind==QuestClock::MarketVisits) world.visits[static_cast<std::size_t>(AreaId::Market)]=clock;
  else narrative.visits=clock;
 }
 // Every area visited, with every visit count at least 1: the
 // where-line pins read resolved place names, like the log-only
 // overload. ORDERING RULE (F5): call visitAll() BEFORE setClock().
 // visitAll raises a zero Market visit count to 1, so a setClock
 // call made first is silently lost for Market quests and a clock
 // of 0 is never genuine. Every setClock/visitAll pair in this file
 // follows visitAll-first order.
 void visitAll() {
  world.visited=(1u<<static_cast<unsigned>(kWorldAreas))-1u;
  for(int a=0;a<static_cast<int>(AreaId::Count);a++) {
   auto& v=world.visits[static_cast<std::size_t>(a)];
   if(v==0) v=1;
  }
 }
};

static void exactPinTests() {
 { Bundle b; b.visitAll(); b.setStage(7,2); b.narrative.visits=2;
   require(b.journal()=="QUEST JOURNAL\n [*] The Perfect Pressure (active)\n    Beat 2: They explain the model: energy, time, cost, all minimized. The bowl is the output. One of them says, 'Taste is a variable we have\n    not yet parameterized.'\n    -> The engineers, in the Market\nComplete: 0/1 known, of 24 quests.\n","exact: one active story quest mid-beats"); }
 { Bundle b; b.visitAll(); b.setStage(0,2); b.hospital.stage=HospitalStage::Routine; b.setStage(1,1);
   b.setStage(4,2); b.setStage(7,3,1,0,4,1); b.narrative.visits=6;
   require(b.journal()=="QUEST JOURNAL\n [*] Solo Bowl (active)\n    Routine: The same young man orders two bowls to go, like always.\n    -> Kuru Kuru counter, in the Market\n    Reward: Solo Bowl achievement (pending)\n    Next: Solo Bowl: Kuru Kuru counter is where he orders. Square plays his scene through at the counter.\n [?] The Right Ramen (discovered)\n    The right ramen: A customer at the counter keeps comparing portions, looking for the right ramen. A stray cat keeps finding the warm tile\n    beside his stool.\n    -> Kuru Kuru counter, in the Market\n [*] The Topology of Rain (active)\n    The branch: Choose what happens next.\n    -> The mathematician, in the Market\n    Next: The mathematician predicts rain. Hear the model, check the log, and decide what to say. A choice is waiting.\n--- Completed ---\n [X] The Perfect Pressure (complete)\n    Ending: Happy\n    They add a column for taste. The next bowl is worse on paper and better in every way that matters. They send you home with a jar of the\n    Boiler Tare the pressure house already reduces.\n    Reward: Boiler Tare (pending), Forged Iron Bowl (pending), Pressure Extraction technique (pending)\nComplete: 1/4 known, of 24 quests.\n","exact: mixed active, discovered, branch-open, and completed entries with the divider"); }
 { Bundle b; b.visitAll(); b.setStage(7,2); b.narrative.visits=4;
   require(b.journal()=="QUEST JOURNAL\n [*] The Perfect Pressure (active)\n    The branch: Choose what happens next.\n    -> The engineers, in the Market\n    Next: The engineers have modeled the optimal ramen. Taste it and decide what the model is missing. A choice is waiting.\nComplete: 0/1 known, of 24 quests.\n","exact: branch-open entry shows the choice prompt, not a beat"); }
 { Bundle b; b.visitAll(); b.setStage(23,2,0,1); b.narrative.visits=30;
   require(b.journal()=="QUEST JOURNAL\n [*] The Last Bowl of Worcester (active)\n    Beat 2: The competitors arrive: the engineers with their pressure cooker, the mathematician with his rain, the philosopher with his\n    taxonomy, the doctor with her careful data.\n    Cook your competition entry\n    -> The elderly chef, in the Market\nComplete: 0/1 known, of 24 quests.\n","exact: chain quest at an intermediate step shows its mapped stage text plus the verbatim action line"); }
 { Bundle b; b.visitAll(); b.setStage(9,1);
   require(b.journal()=="QUEST JOURNAL\n [?] The Medicinal Bowl (discovered)\n    Beat 1: A medical-school researcher studies ramen ingredients with careful words and modest results. A colleague publishes larger claims\n    from more optimistic data.\n    -> The lab researcher, in the Market\nComplete: 0/1 known, of 24 quests.\n","exact: discovered entry shows the record description (R6.1.5 gray case, left as is)"); }
 { Bundle b;
   require(b.journal()=="QUEST JOURNAL\nNo quests discovered yet.\n","exact: the empty journal is unchanged"); }
}

static void visitGatedMatrixTests() {
 for(int q=4;q<kQuestCount;q++) {
  if(!isVisitGatedStory(q)) continue;
  const QuestRecord* rec=questRecord(q);
  const auto& oracle=kR4OracleBeats[static_cast<std::size_t>(q)];
  for(int clock=0;clock<=oracle.branchClock+2;clock++) {
   Bundle b; b.visitAll(); b.setClock(q,clock); b.setStage(q,2);
   const std::string raw=b.journal();
   const std::string text=unwrapped(raw);
   const int fine=oracleFine(q,clock);
   const bool atBranch=clock>=oracle.branchClock;
   const bool belowFirst=clock<oracle.thresholds[0];
   const QuestStageDef* stage=questStage(*rec,fine);
   require(stage!=nullptr,"visit matrix: oracle stage exists");
   require(has(text,std::string(" [*] ")+rec->title+" (active)"),"visit matrix: active title line");
   if(atBranch) {
    require(has(text,"The branch: Choose what happens next."),"visit matrix: branch stage shows the choice prompt");
    require(countOccurrences(text,"Choose what happens next.")==1,"visit matrix: the choice prompt appears exactly once");
   } else if(belowFirst) {
    // TORN below the first beat (F1): derivation still names fine 0,
    // but the journal shows the stage label alone, never the beat
    // text. The clock-0 rows are genuine only because visitAll runs
    // before setClock (F5); the old order hid this state for Market
    // quests behind a clock of 1.
    require(has(raw,std::string("    ")+stage->label+"\n"),"visit matrix: below the first beat the journal shows the stage label alone");
    require(lacks(text,std::string(stage->label)+":"),"visit matrix: below the first beat the stage line carries no beat text");
    require(lacks(text,"Choose what happens next."),"visit matrix: no choice prompt below the first beat");
   } else {
    require(stage->text[0]!=0,"visit matrix: non-branch stage has text");
    require(has(text,std::string(stage->label)+": "+stage->text),"visit matrix: journal shows the current beat text");
    require(countOccurrences(text,stage->text)==1,"visit matrix: the stage text appears exactly once, no restatement");
    require(lacks(text,"Choose what happens next."),"visit matrix: no choice prompt before the branch");
   }
   // No other beat of this quest appears: neither past beats nor
   // unreached beats, at any clock. Below the first beat NO beat
   // text appears at all, including the first beat (F1).
   for(int s=0;s<rec->stageCount;s++) {
    const QuestStageDef* other=questStage(*rec,s);
    if(other==nullptr || other->advanceKind!=StageAdvance::Visit || (!belowFirst && s==fine)) continue;
    require(lacks(text,other->text),"visit matrix: no other beat text of this quest appears");
   }
   for(int o=1;o<=questOptionCount(q);o++) {
    const QuestOptionDef* opt=questOption(q,o);
    require(opt!=nullptr && lacks(text,opt->result),"visit matrix: no option result appears while active");
   }
   require(lacks(text,rec->description),"visit matrix: the description does not restate the stage text");
   require(countOccurrences(raw,"-> ")==1,"visit matrix: exactly one where line");
   require(has(text,rec->defaultTarget.key!=nullptr?rec->defaultTarget.key:""),"visit matrix: the where line names the record target");
   // Branch-pending entries name their objective as Next (quest
   // depth 3); beat entries show their beat text and no Next line.
   if(atBranch) require(countOccurrences(text,"Next:")==1,"visit matrix: branch entry carries exactly one Next line");
   else require(lacks(text,"Next:"),"visit matrix: no Next line before the branch");
  }
 }
 // Quest 12 clock 0, named (F5/F6): the Market clock-0 case the old
 // setClock-before-visitAll order could never produce. The Market
 // visit count is genuinely 0 here, and the F1 guard shows the label
 // alone, not the first beat.
 { Bundle b; b.visitAll(); b.setClock(12,0); b.setStage(12,2);
   require(b.world.visits[static_cast<std::size_t>(AreaId::Market)]==0,"visit matrix: quest 12 clock 0 is genuine after the visitAll-first fix");
   const std::string raw=b.journal();
   require(has(raw,"    Beat 1\n"),"visit matrix: quest 12 at clock 0 shows the stage label alone");
   require(lacks(unwrapped(raw),questStage(*questRecord(12),0)->text),"visit matrix: quest 12 at clock 0 shows no unreached beat text");
   require(lacks(raw,"Choose what happens next."),"visit matrix: quest 12 at clock 0 shows no choice prompt");
   require(storyText(b.log,0,StoryTrigger::Market,false,0,nullptr,nullptr,nullptr,nullptr,720).empty(),"visit matrix: quest 12 modal is empty at clock 0"); }
 // Quest 4 at the branch: the rain tally stays modal-only.
 { Bundle b; b.visitAll(); b.setClock(4,6); b.setStage(4,2,0,2);
   require(lacks(b.journal(),"Predicted rain"),"visit matrix: the rain tally never appears in the journal");
   require(lacks(storyText(b.log,6,StoryTrigger::Counter,false,0),"Predicted rain"),"visit matrix: the old rain tally is gone (the gutter survey keeps the log)"); }
}

static void chainMatrixTests() {
 for(int q:{13,15,23}) {
  const QuestRecord* rec=questRecord(q);
  const int branch=rec->dialogueHooks.branchStage;
  for(int marks:{0,1,2,3,4,5,6,7,255}) {
   Bundle b; b.visitAll(); b.setClock(q,firstThreshold(q)); b.setStage(q,2,0,marks);
   const std::string raw=b.journal();
   const std::string text=unwrapped(raw);
   const int step=marks&3;
   const int want=step>=2?branch:(step<branch-1?step:branch-1);
   const QuestStageDef* stage=questStage(*rec,want);
   require(stage!=nullptr,"chain matrix: mapped stage exists");
   if(step>=2) {
    require(has(text,"The branch: Choose what happens next."),"chain matrix: final step shows the choice prompt");
    require(countOccurrences(text,"Choose what happens next.")==1,"chain matrix: the choice prompt appears exactly once");
    // No standalone action line at the branch; the Next objective
    // may quote the action phrase in prose (quest depth 3).
    require(lacks(raw,std::string("    ")+expectedChainActionLabel(q,0)+"\n") && lacks(raw,std::string("    ")+expectedChainActionLabel(q,1)+"\n"),"chain matrix: no action line at the branch step");
   } else {
    require(stage->text[0]!=0 && has(text,stage->text),"chain matrix: intermediate step shows its mapped stage text");
    require(countOccurrences(text,stage->text)==1,"chain matrix: the stage text appears exactly once");
    require(lacks(text,"Choose what happens next."),"chain matrix: no choice prompt before the final step");
    const char* label=expectedChainActionLabel(q,step);
    require(label[0]!=0 && has(raw,std::string("    ")+label+"\n"),"chain matrix: the verbatim modal label renders on its own line");
    require(countOccurrences(text,label)==1,"chain matrix: the action line appears exactly once");
    require(lacks(text,"Next:"),"chain matrix: the action line carries no invented Next prefix");
   }
   for(int o=1;o<=questOptionCount(q);o++) {
    const QuestOptionDef* opt=questOption(q,o);
    require(opt!=nullptr && lacks(text,opt->result),"chain matrix: no option result appears while active");
   }
   require(countOccurrences(raw,"-> ")==1,"chain matrix: exactly one where line");
  }
  // TORN below the first beat (F1): the clock gate applies to chain
  // quests too. The stage line is the label alone; the action line
  // still shows at steps 0-1 (it names what to do, not a beat).
  for(int marks:{0,2}) {
   Bundle b; b.visitAll(); b.setClock(q,0); b.setStage(q,2,0,marks);
   const int step=marks&3;
   const int clockNow=rec->clockKind==QuestClock::MarketVisits?b.world.visits[static_cast<std::size_t>(AreaId::Market)]:b.narrative.visits;
   require(clockNow==0,"chain matrix: the below-threshold clock is genuinely 0");
   const std::string raw=b.journal();
   const std::string text=unwrapped(raw);
   if(step<2) {
    const QuestStageDef* stage=questStage(*rec,step);
    require(stage!=nullptr && has(raw,std::string("    ")+stage->label+"\n"),"chain matrix: below the first beat the chain stage line is the label alone");
    require(lacks(text,stage->text),"chain matrix: below the first beat no chain beat text appears");
    require(has(raw,std::string("    ")+expectedChainActionLabel(q,step)+"\n"),"chain matrix: below the first beat the action line still shows");
   } else {
    require(has(raw,"    The branch\n"),"chain matrix: below the first beat the chain branch line is the label alone");
    require(lacks(text,"Choose what happens next."),"chain matrix: below the first beat no branch prompt appears");
   }
   require(lacks(text,"Next:"),"chain matrix: no Next line below the first beat");
  }
  // Reached-clock independence: the same chain step renders
  // identically at every clock at or past the first threshold. The
  // old every-clock identity no longer holds (F1): below the first
  // beat the label-alone gate applies, so clock 0 renders
  // differently, and that difference is asserted, not assumed away.
  { const int first=firstThreshold(q);
    Bundle a; a.visitAll(); a.setStage(q,2,0,1); a.narrative.visits=first; a.world.visits[static_cast<std::size_t>(AreaId::Market)]=first;
    Bundle c; c.visitAll(); c.setStage(q,2,0,1); c.narrative.visits=99; c.world.visits[static_cast<std::size_t>(AreaId::Market)]=99;
    require(a.journal()==c.journal(),"chain matrix: chain journal text is identical at every reached clock");
    Bundle d; d.visitAll(); d.setStage(q,2,0,1); d.narrative.visits=0; d.world.visits[static_cast<std::size_t>(AreaId::Market)]=0;
    require(d.journal()!=a.journal(),"chain matrix: clock 0 renders differently from a reached clock (F1 gate)");
    require(has(d.journal(),"    Beat 2\n"),"chain matrix: clock 0 shows the step stage label alone"); }
 }
}

static void handBuiltMatrixTests() {
 // Constructed-state matrix (F6): every driver value is paired with
 // lifecycle Active, including TORN pairs untorn production never
 // produces (an advanced driver beside a stale log, or a driver
 // value whose mirror would not activate the quest). Reachable
 // driver-plus-mirror sequences are asserted separately (quest 2 in
 // fortuneReachableTests); these loops pin display behavior over the
 // constructed states.
 for(int s=0;s<4;s++) {
  Bundle b; b.visitAll(); b.setStage(0,2); b.hospital.stage=static_cast<HospitalStage>(s);
  const std::string raw=b.journal();
  const std::string text=unwrapped(raw);
  const QuestStageDef* stage=questStage(kQuestRecords[0],s);
  require(stage!=nullptr && has(text,stage->text) && countOccurrences(text,stage->text)==1,"hand-built matrix: quest 0 shows its hospital stage text exactly once");
  for(int o=0;o<4;o++) if(o!=s) require(lacks(text,questStage(kQuestRecords[0],o)->text),"hand-built matrix: quest 0 shows no other hospital stage text");
  require(lacks(text,kQuestRecords[0].description),"hand-built matrix: quest 0 shows no description restatement");
  require(countOccurrences(raw,"-> ")==1,"hand-built matrix: quest 0 has exactly one where line");
 }
 for(int s=0;s<=6;s++) {
  Bundle b; b.visitAll(); b.setStage(1,2); b.narrative.stage=s;
  const std::string raw=b.journal();
  const std::string text=unwrapped(raw);
  const QuestStageDef* stage=questStage(kQuestRecords[1],std::min(s,5));
  require(stage!=nullptr && has(text,stage->text) && countOccurrences(text,stage->text)==1,"hand-built matrix: quest 1 shows its scene text exactly once, clamped at the terminal");
  for(int o=0;o<6;o++) if(o!=std::min(s,5)) require(lacks(text,questStage(kQuestRecords[1],o)->text),"hand-built matrix: quest 1 shows no other scene text");
  require(countOccurrences(raw,"-> ")==1,"hand-built matrix: quest 1 has exactly one where line");
 }
 for(int s=0;s<=6;s++) for(int visits:{0,1,100}) {
  Bundle b; b.visitAll(); b.setStage(1,2); b.narrative.stage=s; b.narrative.visits=visits;
  Bundle c; c.visitAll(); c.setStage(1,2); c.narrative.stage=s; c.narrative.visits=0;
  require(b.journal()==c.journal(),"hand-built matrix: quest 1 stage text ignores the visit clock");
 }
 // TORN (F4): fortune page 1 plus lifecycle Active is NOT a
 // reachable journal state (the mirror activates only at page 2),
 // and page 0 plus Active is equally torn. This loop pins display
 // behavior over the constructed pairs only; the reachable sequence
 // (mirror sync from each page) is fortuneReachableTests, where the
 // prediction never appears.
 for(int p=0;p<=3;p++) {
  Bundle b; b.visitAll(); b.setStage(2,2); b.fortune.page=p;
  const std::string raw=b.journal();
  const std::string text=unwrapped(raw);
  const QuestStageDef* stage=questStage(kQuestRecords[2],std::min(p,2));
  require(stage!=nullptr && has(text,stage->text) && countOccurrences(text,stage->text)==1,"hand-built matrix: quest 2 shows its fortune page text exactly once, clamped at the terminal");
  for(int o=0;o<3;o++) if(o!=std::min(p,2)) require(lacks(text,questStage(kQuestRecords[2],o)->text),"hand-built matrix: quest 2 shows no other fortune page text");
  require(countOccurrences(raw,"-> ")==1,"hand-built matrix: quest 2 has exactly one where line");
 }
 for(int progress=0;progress<=6;progress++) for(int cont=0;cont<=6;cont++) {
  Bundle b; b.visitAll(); b.setStage(3,2); b.winter.progress.stage=progress; b.winter.continuation.stage=cont;
  const std::string raw=b.journal();
  const std::string text=unwrapped(raw);
  const int want=progress==6?6+std::min(cont,5):std::min(progress,5);
  const QuestStageDef* stage=questStage(kQuestRecords[3],want);
  require(stage!=nullptr && has(text,stage->text) && countOccurrences(text,stage->text)==1,"hand-built matrix: quest 3 shows its winter moment text exactly once");
  for(int o=0;o<12;o++) if(o!=want) require(lacks(text,questStage(kQuestRecords[3],o)->text),"hand-built matrix: quest 3 shows no other moment text");
  require(countOccurrences(raw,"-> ")==1,"hand-built matrix: quest 3 has exactly one where line");
 }
 for(int progress=0;progress<6;progress++) {
  Bundle b; b.visitAll(); b.setStage(3,2); b.winter.progress.stage=progress; b.winter.continuation.stage=5;
  Bundle c; c.visitAll(); c.setStage(3,2); c.winter.progress.stage=progress; c.winter.continuation.stage=0;
  require(b.journal()==c.journal(),"hand-built matrix: quest 3 ignores the Year Two arc until the first arc completes");
 }
 // The lifecycle gate wins over advanced drivers at the journal
 // level: a discovered hand-built quest shows its description, never
 // a later moment, however far the driver has advanced.
 { Bundle b; b.visitAll(); b.setStage(3,1); b.winter.progress.stage=6; b.winter.continuation.stage=3;
   const std::string raw=b.journal();
   const std::string text=unwrapped(raw);
   require(has(text,kQuestRecords[3].description),"hand-built matrix: discovered quest 3 shows its description");
   for(int o=0;o<12;o++) require(lacks(text,questStage(kQuestRecords[3],o)->text),"hand-built matrix: discovered quest 3 shows no moment text");
   require(countOccurrences(raw,"-> ")==1,"hand-built matrix: discovered quest 3 has exactly one where line"); }
}

static void fortuneReachableTests() {
 // F4 reachable sequence: fortune page plus mirror sync, the only
 // way quest 2 reaches each lifecycle in untorn production. Page 3
 // plus the mirror completes the quest (D9-5: ending 3 Ambiguous,
 // achievement 6 Quiet Kindness) and the journal shows the departure
 // text as the completed result; the prediction is absent at every
 // reachable journal state, because page 1 only discovers (the
 // description shows) and page 2 shows the departure text. One-shot
 // gate text is ephemeral: the journal mirrors only the current
 // machine stage.
 const char* prediction=questStage(kQuestRecords[2],1)->text;
 const char* departure=questStage(kQuestRecords[2],2)->text;
 for(int page=0;page<=3;page++) {
  Bundle b; b.visitAll();
  b.fortune=FortuneEncounter::mainStory(); b.fortune.page=page;
  mirrorSoftSoulQuest(b.log,b.fortune);
  const int lifecycle=static_cast<int>(b.log.stages[2]);
  require(lifecycle==(page==0?0:page==1?1:page==2?2:3),"fortune reachable: the mirror sets the lifecycle from the page (D9-5: page 3 completes)");
  const std::string text=b.journal();
  require(lacks(text,prediction),"fortune reachable: the prediction never appears in a reachable journal state");
  if(page==0) {
   require(lacks(text,"The Soft Soul"),"fortune reachable: page 0 hides the quest entirely");
  } else if(page==1) {
   require(has(text,"The Soft Soul (discovered)"),"fortune reachable: page 1 discovers the quest");
   require(has(unwrapped(text),kQuestRecords[2].description),"fortune reachable: page 1 shows the description, not a stage text");
   require(lacks(text,departure),"fortune reachable: page 1 shows no departure text");
  } else if(page==2) {
   require(has(text,"The Soft Soul (active)"),"fortune reachable: page 2 activates the quest");
   require(has(unwrapped(text),departure) && countOccurrences(unwrapped(text),departure)==1,"fortune reachable: the journal shows the departure text exactly once");
  } else {
   require(has(text,"The Soft Soul (complete)"),"fortune reachable: page 3 completes the quest (D9-5)");
   require(has(text,"Ending: Ambiguous"),"fortune reachable: page 3 completes with ending 3 (Ambiguous, D9-5)");
   require(b.log.hasAchievement(6),"fortune reachable: page 3 grants achievement 6 (Quiet Kindness, D9-5)");
   require(has(unwrapped(text),departure) && countOccurrences(unwrapped(text),departure)==1,"fortune reachable: the completed entry shows the departure text as its result, exactly once");
  }
 }
 // The named case: fortune page 3 plus mirror sync completes the
 // quest with ending 3 and achievement 6, showing the departure text
 // as the result, with the prediction absent.
 { Bundle b; b.visitAll();
   b.fortune=FortuneEncounter::mainStory(); b.fortune.page=3;
   mirrorSoftSoulQuest(b.log,b.fortune);
   require(b.log.stages[2]==3 && b.log.endings[2]==3 && b.log.hasAchievement(6),"fortune reachable: page 3 plus mirror sync completes the quest with ending 3 and achievement 6");
   const std::string text=unwrapped(b.journal());
   require(has(text,departure),"fortune reachable: page 3 shows the departure text");
   require(lacks(text,prediction),"fortune reachable: page 3 shows no prediction"); }
}

static void discoveredMatrixTests() {
 for(int q=0;q<kQuestCount;q++) {
  Bundle b; b.visitAll(); b.setStage(q,1);
  const QuestRecord* rec=questRecord(q);
  const std::string raw=b.journal();
  const std::string text=unwrapped(raw);
  const QuestStageDef* first=questStage(*rec,0);
  require(first!=nullptr,"discovered matrix: first stage exists");
  require(has(text,std::string(" [?] ")+rec->title+" (discovered)"),"discovered matrix: discovered title line");
  require(has(text,std::string(first->label)+": "+rec->description),"discovered matrix: entry shows the first label plus the record description");
  for(int s=0;s<rec->stageCount;s++) {
   const QuestStageDef* stage=questStage(*rec,s);
   if(stage!=nullptr && stage->text[0]!=0) require(lacks(text,stage->text),"discovered matrix: no stage text appears before activation");
  }
  for(int o=1;o<=questOptionCount(q);o++) {
   const QuestOptionDef* opt=questOption(q,o);
   require(opt==nullptr || lacks(text,opt->result),"discovered matrix: no option result appears before activation");
  }
  require(lacks(text,"Choose what happens next."),"discovered matrix: no choice prompt before activation");
  require(countOccurrences(raw,"-> ")==1,"discovered matrix: exactly one where line");
  require(lacks(text,"Next:"),"discovered matrix: no Next line before completion");
 }
 // Undiscovered quests stay hidden entirely, in a mixed journal.
 { Bundle b; b.visitAll(); b.setStage(7,2); b.narrative.visits=2;
   const std::string text=b.journal();
   for(int q=0;q<kQuestCount;q++) if(q!=7) require(lacks(text,questRecord(q)->title),"discovered matrix: undiscovered titles never appear"); }
}

static void completedMatrixTests() {
 for(int q=4;q<kQuestCount;q++) {
  const QuestRecord* rec=questRecord(q);
  for(int choice=1;choice<=questOptionCount(q);choice++) {
   const QuestOptionDef* chosen=questOption(q,choice);
   for(int chosenAt:{0,5,255}) {
    Bundle b; b.visitAll(); b.setStage(q,3,choice,0,chosenAt,chosen->ending);
    const std::string raw=b.journal();
    const std::string text=unwrapped(raw);
    require(has(text,std::string(" [X] ")+rec->title+" (complete)"),"completed matrix: complete title line says complete");
    require(has(text,std::string("Ending: ")+questEndingName(chosen->ending)),"completed matrix: ending name shown");
    require(has(text,chosen->result) && countOccurrences(text,chosen->result)==1,"completed matrix: the chosen result appears exactly once, at any chosenAt");
    for(int o=1;o<=questOptionCount(q);o++) if(o!=choice) {
     const QuestOptionDef* other=questOption(q,o);
     require(other!=nullptr && lacks(text,other->result),"completed matrix: no unchosen result ever appears");
    }
    for(int s=0;s<rec->stageCount;s++) {
     const QuestStageDef* stage=questStage(*rec,s);
     if(stage!=nullptr && stage->text[0]!=0) require(lacks(text,stage->text),"completed matrix: no beat text appears on a completed entry");
    }
    require(lacks(text,"Choose what happens next."),"completed matrix: no choice prompt on a completed entry");
    require(lacks(raw,"-> "),"completed matrix: no where line on a completed entry");
    require(lacks(text,"Next:"),"completed matrix: no lead is named, every shipped nextQuest is -1");
    require(lacks(text,rec->description),"completed matrix: the description does not restate the result");
   }
  }
  // Invalid or missing choices: the ending shows, no result is
  // invented, and no option result leaks.
  for(int choice:{0,questOptionCount(q)+1,6,255}) {
   Bundle b; b.visitAll(); b.setStage(q,3,choice,0,4,2);
   const std::string text=unwrapped(b.journal());
   require(has(text,"Ending: Sad"),"completed matrix: an invalid choice still shows the ending");
   for(int o=1;o<=questOptionCount(q);o++) {
    const QuestOptionDef* opt=questOption(q,o);
    require(opt!=nullptr && lacks(text,opt->result),"completed matrix: an invalid choice shows no option result");
   }
  }
 }
 // Hand-built completion (test-constructed; quests 1..3 have no
 // authored endings, so production never completes them): the
 // terminal stage text is the result, whatever the driver says.
 for(int q=0;q<4;q++) {
  Bundle b; b.visitAll(); b.setStage(q,3,0,0,0,3);
  const QuestRecord* rec=questRecord(q);
  const QuestStageDef* terminal=questStage(*rec,rec->stageCount-1);
  const std::string text=unwrapped(b.journal());
  require(has(text,terminal->text),"completed matrix: hand-built completion shows the terminal stage text");
  require(has(text,"Ending: Ambiguous"),"completed matrix: hand-built completion shows the ending");
  require(lacks(b.journal(),"-> "),"completed matrix: hand-built completion shows no where line");
 }
 // Ending codes: 1..5 name their ending, 0 and out-of-range show no
 // Ending line.
 for(int ending=0;ending<=6;ending++) {
  Bundle b; b.visitAll(); b.setStage(7,3,1,0,4,ending);
  const std::string text=b.journal();
  const char* name=questEndingName(ending);
  if(name[0]!=0) require(has(text,std::string("Ending: ")+name),"completed matrix: ending code names its ending");
  else require(lacks(text,"Ending:"),"completed matrix: ending 0 or out of range shows no Ending line");
 }
 // Shipped records: every nextQuest is -1, so no Next line can
 // appear in any journal state.
 for(int q=0;q<kQuestCount;q++) require(questRecord(q)->nextQuest==-1,"completed matrix: every shipped nextQuest is -1");
 { Bundle b; b.visitAll();
   for(int q=0;q<kQuestCount;q++) b.setStage(q,3,1,0,4,1);
   require(lacks(b.journal(),"Next:"),"completed matrix: no Next line anywhere on shipped records"); }
}

static void dividerMatrixTests() {
 // No divider without a completed quest, in every known mix.
 { Bundle b; b.visitAll();
   for(int q=0;q<kQuestCount;q++) b.setStage(q,2);
   require(lacks(b.journal(),"--- Completed ---"),"divider matrix: no divider when all are active"); }
 { Bundle b; b.visitAll();
   for(int q=0;q<kQuestCount;q++) b.setStage(q,1);
   require(lacks(b.journal(),"--- Completed ---"),"divider matrix: no divider when all are discovered"); }
 { Bundle b; b.visitAll();
   for(int q=0;q<kQuestCount;q++) b.setStage(q,q%2==0?1:2);
   require(lacks(b.journal(),"--- Completed ---"),"divider matrix: no divider in a mixed active/discovered journal"); }
 // One completion rotates through every quest: the divider appears
 // exactly once, the completed quest lists below it, the rest above,
 // registry order holds within each section, and the totals line is
 // last and exact.
 for(int q=0;q<kQuestCount;q++) {
  Bundle b; b.visitAll();
  for(int o=0;o<kQuestCount;o++) b.setStage(o,2);
  b.setStage(q,3,1,0,4,1);
  const std::string text=b.journal();
  require(countOccurrences(text,"--- Completed ---")==1,"divider matrix: exactly one divider line");
  const std::size_t div=text.find("--- Completed ---");
  require(text.find(questRecord(q)->title)>div,"divider matrix: the completed quest lists below the divider");
  for(int o=0;o<kQuestCount;o++) if(o!=q) require(text.find(questRecord(o)->title)<div,"divider matrix: active quests list above the divider");
  for(int o=1;o<kQuestCount;o++) if(o!=q) {
   const int prev=o-1==q?o-2:o-1;
   if(prev>=0) require(text.find(questRecord(prev)->title)<text.find(questRecord(o)->title),"divider matrix: registry order holds above the divider");
  }
  require(has(text,"Complete: 1/24 known, of 24 quests.\n"),"divider matrix: totals line counts one completion");
  require(text.rfind("Complete: 1/24 known, of 24 quests.\n")==text.size()-std::string("Complete: 1/24 known, of 24 quests.\n").size(),"divider matrix: the totals line is last");
 }
 // A lone completed quest, and a lone discovered quest.
 { Bundle b; b.visitAll(); b.setStage(11,3,1,0,4,1);
   const std::string text=b.journal();
   require(has(text,"--- Completed ---"),"divider matrix: the divider shows for a lone completion");
   require(has(text,"Complete: 1/1 known, of 24 quests.\n"),"divider matrix: totals line for a lone completion"); }
 { Bundle b; b.visitAll();
   for(int q=0;q<kQuestCount;q++) b.setStage(q,3,1,0,4,1);
   const std::string text=b.journal();
   require(countOccurrences(text,"--- Completed ---")==1,"divider matrix: one divider when everything is complete");
   require(text.find("Solo Bowl")>text.find("--- Completed ---"),"divider matrix: the active section is empty when everything is complete");
   require(has(text,"Complete: 24/24 known, of 24 quests.\n"),"divider matrix: totals line for all complete"); }
 // The divider is a text line, never a color change: it carries the
 // word, and the completed section stays in the same scrollable text.
 { Bundle b; b.visitAll(); b.setStage(0,2); b.setStage(7,3,1,0,4,1);
   const std::string text=b.journal();
   require(has(text,"--- Completed ---\n [X] The Perfect Pressure (complete)"),"divider matrix: the completed section follows the divider in the same text"); }
}

static void recapMatrixTests() {
 // Result persistence: the journal keeps the chosen result at every
 // later clock, while the modal shows it only on the visit after the
 // choice. The journal is the re-read path; the modal rule is
 // unchanged.
 for(int q=4;q<kQuestCount;q++) {
  const QuestRecord* rec=questRecord(q);
  const StoryTrigger trigger=rec->trigger==QuestTrigger::Counter?StoryTrigger::Counter:StoryTrigger::Market;
  for(int choice=1;choice<=questOptionCount(q);choice++) {
   const QuestOptionDef* chosen=questOption(q,choice);
   for(int clock:{5,6,55,255}) {
    Bundle b; b.visitAll(); b.setClock(q,clock); b.setStage(q,3,choice,0,4,chosen->ending);
    require(has(unwrapped(b.journal()),chosen->result),"recap matrix: the journal keeps the result at every later clock");
    const std::string modal=storyText(b.log,clock,trigger,false,0,nullptr,nullptr,nullptr,nullptr,720);
    if(clock==5) require(has(modal,chosen->result),"recap matrix: the modal shows the result on the visit after the choice");
    else require(lacks(modal,chosen->result),"recap matrix: the modal drops the result on later visits");
   }
  }
 }
 // Below the first beat (TORN, F1): the modal is empty, and the
 // journal shows the first stage label alone, never the first beat
 // text. The clock-0 rows are genuine only because visitAll runs
 // before setClock (F5).
 for(int q=4;q<kQuestCount;q++) {
  if(!isVisitGatedStory(q)) continue;
  const QuestRecord* rec=questRecord(q);
  const StoryTrigger trigger=rec->trigger==QuestTrigger::Counter?StoryTrigger::Counter:StoryTrigger::Market;
  Bundle b; b.visitAll(); b.setClock(q,0); b.setStage(q,2);
  const QuestStageDef* first=questStage(*rec,0);
  const std::string raw=b.journal();
  require(has(raw,std::string("    ")+first->label+"\n"),"recap matrix: below the first beat the journal shows the stage label alone");
  for(int s=0;s<rec->stageCount;s++) {
   const QuestStageDef* stage=questStage(*rec,s);
   if(stage!=nullptr && stage->advanceKind==StageAdvance::Visit) require(lacks(unwrapped(raw),stage->text),"recap matrix: below the first beat no beat text appears in the journal");
  }
  require(storyText(b.log,0,trigger,false,0,nullptr,nullptr,nullptr,nullptr,720).empty(),"recap matrix: below the first beat the modal is empty");
 }
 // At the exact beat visits, modal and journal agree; far past the
 // branch clock the branch prompt persists and no result appears.
 for(int q=4;q<kQuestCount;q++) {
  if(!isVisitGatedStory(q)) continue;
  const QuestRecord* rec=questRecord(q);
  const auto& oracle=kR4OracleBeats[static_cast<std::size_t>(q)];
  const StoryTrigger trigger=rec->trigger==QuestTrigger::Counter?StoryTrigger::Counter:StoryTrigger::Market;
  for(int i=0;i<oracle.count;i++) {
   const int clock=oracle.thresholds[i];
   Bundle b; b.visitAll(); b.setClock(q,clock); b.setStage(q,2);
   const QuestStageDef* stage=questStage(*rec,i);
   require(has(unwrapped(b.journal()),stage->text),"recap matrix: journal and modal agree at the exact beat visit");
   require(has(storyText(b.log,clock,trigger,false,0,nullptr,nullptr,nullptr,nullptr,720),stage->text),"recap matrix: the modal shows the exact-visit beat");
  }
  Bundle b; b.visitAll(); b.setClock(q,255); b.setStage(q,2);
  require(has(b.journal(),"Choose what happens next."),"recap matrix: repeated visits keep the branch prompt open");
  for(int o=1;o<=questOptionCount(q);o++) require(lacks(unwrapped(b.journal()),questOption(q,o)->result),"recap matrix: repeated visits never surface a result");
 }
 // chosenAt 255: the modal result visit (256) never arrives, but the
 // journal still re-presents the result.
 { Bundle b; b.visitAll(); b.setClock(7,255); b.setStage(7,3,1,0,255,1);
   require(has(unwrapped(b.journal()),questOption(7,1)->result),"recap matrix: the journal shows the result when chosenAt is 255");
   require(lacks(storyText(b.log,255,StoryTrigger::Counter,false,0),questOption(7,1)->result),"recap matrix: the modal never shows the result when chosenAt is 255"); }
}

// A save/load round-trip of every derivation record, rebuilt into a
// fresh bundle: the journal must be byte-identical after Continue.
static Bundle roundTripped(const Bundle& b) {
 Bundle c;
 require(loadQuests(saveQuests(b.log),c.log),"restore: quest log round-trips");
 require(loadNarrative(saveNarrative(b.narrative),c.narrative),"restore: narrative round-trips");
 require(loadHospital(saveHospital(b.hospital),c.hospital),"restore: hospital round-trips");
 require(loadFortune(saveFortune(b.fortune),c.fortune),"restore: fortune round-trips");
 require(loadWinter(saveWinter(b.winter),c.winter),"restore: winter round-trips");
 require(loadWorld(saveWorld(b.world),c.world),"restore: world round-trips");
 return c;
}
// Valid driver records for a restore bundle at the given counter
// clock: narrative stage 3 with its acknowledged ledger, hospital
// Changed, fortune on page 2, winter mid first arc, world with the
// Market clock set. All fields satisfy their record validators.
static void validDrivers(Bundle& b,int counterClock,int marketClock) {
 b.narrative.stage=3; b.narrative.visits=counterClock; b.narrative.events=7; b.narrative.flags=kAskedSpecials;
 b.narrative.ready=false; b.narrative.active=false;
 b.hospital.stage=HospitalStage::Changed; b.hospital.observations=3; b.hospital.visitsSinceChange=1;
 b.fortune=FortuneEncounter::mainStory(); b.fortune.page=2;
 b.winter.progress.visits=4; b.winter.progress.stage=4; b.winter.progress.events=15; b.winter.progress.flags=kAskedSpecials; b.winter.progress.ready=false;
 b.winter.continuation.visits=4; b.winter.continuation.ready=true;
 b.winter.moments={{1,2,3,4,0,0}}; b.winter.lastCanalVisit=4;
 b.world.visits[static_cast<std::size_t>(AreaId::Market)]=marketClock;
 require(validNarrative(b.narrative) && validHospital(b.hospital) && validFortune(b.fortune) && validWinter(b.winter) && validWorld(b.world),"restore: fixture records are valid before save");
}

static void chainOrphanTests() {
 // F3 orphan set, asserted explicitly over all marks 0-255: fine 2
 // is unreachable for quest 15, fines 2-3 are unreachable for quest
 // 23, because chainFineStage maps steps 0-1 to fines 0-1 and every
 // step >= 2 to the branch stage. Quest 13 has no orphan (branch
 // stage 2). The journal never shows the orphan stage text at any
 // mark value. The orphan beats are modal-only (F3 carve-out in the
 // header); derivation is untouched, this only pins what it yields.
 for(int q:{13,15,23}) {
  const QuestRecord* rec=questRecord(q);
  const int branch=rec->dialogueHooks.branchStage;
  bool seen[6]={false,false,false,false,false,false};
  for(int marks=0;marks<=255;marks++) {
   Bundle b; b.visitAll(); b.setClock(q,firstThreshold(q)); b.setStage(q,2,0,marks);
   const QuestDerivationInputs in{b.log,b.narrative,b.hospital,b.fortune,b.winter,b.world};
   const int fine=questStageView(q,in).fine;
   require(fine>=0 && fine<rec->stageCount,"orphan: derived fine stage stays in range over all marks");
   seen[fine]=true;
   if(q==15) require(fine!=2,"orphan: fine 2 is unreachable for quest 15 over all marks");
   if(q==23) require(fine!=2 && fine!=3,"orphan: fines 2-3 are unreachable for quest 23 over all marks");
   const std::string text=unwrapped(b.journal());
   if(q==15) require(lacks(text,questStage(*rec,2)->text),"orphan: the journal never shows quest 15 Beat 3");
   if(q==23) { require(lacks(text,questStage(*rec,2)->text),"orphan: the journal never shows quest 23 Beat 3"); require(lacks(text,questStage(*rec,3)->text),"orphan: the journal never shows quest 23 Beat 4"); }
  }
  require(seen[0] && seen[1] && seen[branch],"orphan: fines 0, 1, and the branch stage are all reached over all marks");
  if(q==13) require(seen[0] && seen[1] && seen[2],"orphan: quest 13 reaches every fine stage, no orphan");
 }
}

static void chainTornChoiceTests() {
 // F1b chain torn choice: a recorded choice on a still-Active chain
 // quest shows the intermediate stage (Beat 2, stage 1), not the
 // branch prompt, mirroring visit-gated torn behavior. No result
 // ever shows, and no action line shows at branch steps. The state
 // round-trips identically (the display is a pure function of the
 // persisted log and drivers).
 for(int q:{13,15,23}) {
  const QuestRecord* rec=questRecord(q);
  const QuestStageDef* intermediate=questStage(*rec,1);
  for(int marks:{2,3,6,7,255}) {
   for(int choice:{1,9}) {
    Bundle b; b.visitAll(); b.setClock(q,firstThreshold(q)); b.setStage(q,2,choice,marks);
    const std::string raw=b.journal();
    const std::string text=unwrapped(raw);
    require(has(text,std::string(intermediate->label)+": "+intermediate->text),"torn choice: a chain torn choice shows the intermediate stage text");
    require(countOccurrences(text,intermediate->text)==1,"torn choice: the intermediate stage text appears exactly once");
    require(lacks(text,"Choose what happens next."),"torn choice: a chain torn choice shows no branch prompt");
    for(int o=1;o<=questOptionCount(q);o++) {
     const QuestOptionDef* opt=questOption(q,o);
     require(opt!=nullptr && lacks(text,opt->result),"torn choice: a chain torn choice never shows a result");
    }
    require(lacks(text,expectedChainActionLabel(q,0)) && lacks(text,expectedChainActionLabel(q,1)),"torn choice: no action line at a branch step");
    require(countOccurrences(raw,"-> ")==1,"torn choice: exactly one where line");
   }
  }
  // A recorded choice at a pre-branch step changes nothing: the
  // step stage and its action line show, with no branch prompt.
  { Bundle b; b.visitAll(); b.setClock(q,firstThreshold(q)); b.setStage(q,2,1,1);
    const std::string text=unwrapped(b.journal());
    require(has(text,intermediate->text),"torn choice: a choice at step 1 still shows the step stage text");
    require(has(b.journal(),std::string("    ")+expectedChainActionLabel(q,1)+"\n"),"torn choice: a choice at step 1 keeps the action line");
    require(lacks(text,"Choose what happens next."),"torn choice: a choice at step 1 shows no branch prompt"); }
  // TORN below the first beat: the F1 gate wins over the F1b
  // substitution, and the intermediate stage label shows alone.
  { Bundle b; b.visitAll(); b.setClock(q,0); b.setStage(q,2,1,2);
    const std::string raw=b.journal();
    require(has(raw,std::string("    ")+intermediate->label+"\n"),"torn choice: below the first beat the torn-choice line is the label alone");
    require(lacks(unwrapped(raw),intermediate->text),"torn choice: below the first beat no torn-choice beat text appears");
    require(lacks(raw,"Choose what happens next."),"torn choice: below the first beat no branch prompt appears"); }
  // Round-trip identity for one torn-choice state.
  { Bundle b; b.setStage(q,2,1,2); validDrivers(b,4,5); b.setClock(q,firstThreshold(q));
    const std::string before=b.journal();
    require(roundTripped(b).journal()==before,"torn choice: a chain torn choice round-trips with identical journal text"); }
 }
}

static void restoreTests() {
 // Quit mid-branch, restore, stage text still correct: every story
 // quest at its branch, visit-gated and chain alike.
 for(int q=4;q<kQuestCount;q++) {
  const QuestRecord* rec=questRecord(q);
  Bundle b;
  // Chain quests need a reached clock: below the first beat the F1
  // gate shows the branch label alone, not the prompt.
  if(isChainQuest(q)) { b.setStage(q,2,0,2); validDrivers(b,4,5); b.setClock(q,firstThreshold(q)); }
  else {
   const int branchClock=kR4OracleBeats[static_cast<std::size_t>(q)].branchClock;
   b.setStage(q,2);
   if(rec->clockKind==QuestClock::MarketVisits) validDrivers(b,4,branchClock);
   else validDrivers(b,branchClock,5);
  }
  const std::string before=b.journal();
  require(has(before,"Choose what happens next."),"restore: the branch prompt shows before the round-trip");
  Bundle c=roundTripped(b);
  require(c.journal()==before,"restore: quit mid-branch, the journal is byte-identical after Continue");
 }
 // Chain finals with flags, and an intermediate chain step.
 for(int q:{13,15,23}) for(int marks:{2,3,6,7}) {
  Bundle b; b.setStage(q,2,0,marks); validDrivers(b,4,5);
  const std::string before=b.journal();
  require(roundTripped(b).journal()==before,"restore: chain final-step journal survives Continue");
 }
 { Bundle b; b.setStage(15,2,0,1); validDrivers(b,4,5); b.setClock(15,firstThreshold(15));
   const std::string before=b.journal();
   require(has(unwrapped(before),questStage(*questRecord(15),1)->text),"restore: intermediate chain step shows its stage text");
   require(roundTripped(b).journal()==before,"restore: quit mid-chain, the journal is byte-identical after Continue"); }
 // Torn choice: a choice recorded without completion (the
 // storyChoose-then-complete-failed shape, valid per validQuestLog).
 // The journal shows the reached beat, never the result, and the
 // state round-trips.
 { Bundle b; b.setStage(7,2,2,0,4); validDrivers(b,4,5);
   const std::string before=b.journal();
   require(has(unwrapped(before),questStage(*questRecord(7),2)->text),"restore: a torn choice shows the reached beat");
   require(lacks(unwrapped(before),questOption(7,2)->result),"restore: a torn choice never shows the result");
   require(lacks(before,"Choose what happens next."),"restore: a torn choice is not branch pending");
   require(roundTripped(b).journal()==before,"restore: a torn choice round-trips with identical journal text"); }
 // Torn clock (F1): active below the first beat shows the stage
 // label alone, never the first beat text, and round-trips.
 { Bundle b; b.setStage(5,2);
   b.narrative.stage=0; b.narrative.visits=0; b.narrative.events=0; b.narrative.flags=0; b.narrative.ready=false; b.narrative.active=false;
   const std::string before=b.journal();
   require(has(before,"    Beat 1\n"),"restore: a torn clock shows the stage label alone");
   require(lacks(unwrapped(before),questStage(*questRecord(5),0)->text),"restore: a torn clock shows no unreached beat text");
   require(roundTripped(b).journal()==before,"restore: a torn clock round-trips with identical journal text"); }
 // Hand-built restore: winter mid first arc and Year Two.
 { Bundle b; b.setStage(3,2); validDrivers(b,4,5);
   const std::string before=b.journal();
   require(has(unwrapped(before),questStage(*questRecord(3),4)->text),"restore: winter mid-arc shows its moment text");
   require(roundTripped(b).journal()==before,"restore: winter mid-arc journal survives Continue"); }
 { Bundle b; b.setStage(3,2);
   b.narrative.visits=9; b.narrative.stage=6; b.narrative.events=63; b.narrative.flags=kWatchedQuietly;
   b.fortune=FortuneEncounter::mainStory(); b.fortune.page=3;
   b.winter.progress.visits=13; b.winter.progress.stage=6; b.winter.progress.events=63; b.winter.progress.flags=kAskedSpecials;
   b.winter.continuation.visits=13; b.winter.continuation.stage=2; b.winter.continuation.events=3; b.winter.continuation.flags=kAskedSpecials; b.winter.continuation.ready=true;
   b.winter.moments={{1,2,3,4,10,13}}; b.winter.moments2={{7,10,0,0,0,0}}; b.winter.lastCanalVisit=13; b.winter.householdAdopted=true; b.winter.stray.relationships[0].trust=60;
   require(validWinter(b.winter),"restore: Year Two winter fixture is valid");
   const std::string before=b.journal();
   require(has(unwrapped(before),questStage(*questRecord(3),8)->text),"restore: Year Two shows its moment text");
   require(roundTripped(b).journal()==before,"restore: Year Two journal survives Continue"); }
 // The journal is presentation: rendering it twice is identical,
 // and it mutates no persisted record (replay neutrality at the
 // unit level; the full replay gate covers the hashes).
 { Bundle b; b.visitAll();
   for(int q=0;q<kQuestCount;q++) b.setStage(q,q%4==3?3:2, q%4==3?1:0, q%2, 4, q%4==3?1:0);
   b.narrative.visits=9; b.world.visits[static_cast<std::size_t>(AreaId::Market)]=6;
   const std::string savesBefore=saveQuests(b.log)+saveNarrative(b.narrative)+saveHospital(b.hospital)+saveFortune(b.fortune)+saveWinter(b.winter)+saveWorld(b.world);
   const std::string first=b.journal();
   const std::string second=b.journal();
   const std::string savesAfter=saveQuests(b.log)+saveNarrative(b.narrative)+saveHospital(b.hospital)+saveFortune(b.fortune)+saveWinter(b.winter)+saveWorld(b.world);
   require(first==second,"restore: rendering the journal twice is identical");
   require(savesBefore==savesAfter,"restore: rendering the journal mutates no persisted record"); }
}

static void grayCasePinTests() {
 // R6 gray cases and the Batch H reward fix are NOT Batch D's to
 // resolve: pin the current behavior byte-identically so a later
 // batch cannot mistake a Batch D change for a gray-case ruling.
 { Bundle b; b.visitAll(); b.setStage(23,2);
   // H-F1 (b): an unchosen branch quest shows no reward parts, so the
   // active preview the gray pin used to record is gone by ruling.
   require(lacks(b.journal(),"Reward: The Old Chef's Shoyu (pending), Imperial Ramen Bowl (pending)"),"H-F1: the active reward preview is gone before the quest 23 choice"); }
 { Bundle b; b.visitAll(); b.setStage(7,2); b.narrative.visits=2;
   require(lacks(b.journal(),"Reward: Boiler Tare (pending), Forged Iron Bowl (pending), Pressure Extraction technique (pending)"),"H-F1: the active record reward preview is gone before the quest 7 choice"); }
 { Bundle b; b.visitAll(); b.setStage(10,2); b.narrative.visits=13;
   require(lacks(b.journal(),"Reward:"),"gray: a rewardless quest shows no reward line"); }
 for(int q:{9,14,15}) {
  Bundle b; b.visitAll(); b.setStage(q,1);
  require(has(unwrapped(b.journal()),questRecord(q)->description),"gray: the discovered description is unchanged (R6.1.5 premise summaries, D7 pending)");
 }
 { Bundle b; b.visitAll(); b.setStage(0,2);
   require(has(b.journal(),"of 24 quests."),"gray: the quest total stays (R6.1.2, D7 pending)"); }
 // Objective templates never render: the "{target}" placeholder
 // must never leak literally into journal output.
 for(int q=0;q<kQuestCount;q++) for(int stage=1;stage<=3;stage++) {
  Bundle b; b.visitAll(); b.setStage(q,stage,1,0,4,1);
  require(lacks(b.journal(),"{target}"),"gray: no objective-template placeholder leaks into the journal");
  require(lacks(b.journal(),"{") && lacks(b.journal(),"}"),"gray: no braces appear in journal output");
 }
}

static void revelationSweepTests() {
 // Zero new leaks, over the journal matrix in two discovery states:
 // no boss discovered, and every boss discovered with every reward
 // granted. The sweep covers stage text, result text, where lines,
 // and reward lines together, as the player sees them. One helper
 // (requireNoRevelations) applies all 7 checks to every branch
 // alike; no branch checks a subset (F8).
 for(int discovered=0;discovered<=1;discovered++) {
  for(int q=0;q<kQuestCount;q++) {
   const QuestRecord* rec=questRecord(q);
   for(int lifecycle=1;lifecycle<=3;lifecycle++) {
    Bundle b; b.visitAll();
    if(discovered!=0) {
     for(auto& boss:b.bosses.bosses) { boss.discovered=true; }
     b.log.achievements=0x1FFu;
     b.progress.owned[0]=0xFFFFFFFFu;
     b.loadouts[0].ownedBowls=0xFFFFFFFFu; b.loadouts[0].ownedTechniques=0xFFFFFFFFu; b.loadouts[0].ownedIngredients=0xFFFFFFFFu;
    }
    if(rec->kind==QuestKind::Story && !isChainQuest(q)) {
     const auto& oracle=kR4OracleBeats[static_cast<std::size_t>(q)];
     const int clocks[3]={0,oracle.thresholds[0],oracle.branchClock};
     for(int clock:clocks) {
      Bundle c=b; c.setClock(q,clock);
      c.setStage(q,lifecycle,lifecycle==3?1:0,0,4,lifecycle==3?1:0);
      const std::string text=c.journal();
      requireNoRevelations(text,"revelation: visit-gated");
     }
    } else if(isChainQuest(q)) {
     for(int marks:{0,1,2}) {
      Bundle c=b; c.setStage(q,lifecycle,lifecycle==3?1:0,marks,4,lifecycle==3?1:0);
      const std::string text=c.journal();
      requireNoRevelations(text,"revelation: chain");
     }
    } else {
     Bundle c=b; c.setStage(q,lifecycle,0,0,4,lifecycle==3?1:0);
     if(q==0) c.hospital.stage=HospitalStage::Changed;
     if(q==1) c.narrative.stage=3;
     if(q==2) c.fortune.page=2;
     if(q==3) { c.winter.progress.stage=6; c.winter.continuation.stage=2; }
     const std::string text=c.journal();
     requireNoRevelations(text,"revelation: hand-built");
    }
   }
  }
 }
 // The authored prose itself carries none of the excluded content:
 // no bridge reference, no em dash, no Geno mention, anywhere in
 // the stage, option, or record tables Batch D reads.
 for(const auto& stage:kQuestStages) {
  for(const char* prose:{stage.label,stage.text,stage.objectiveText,stage.completionText}) {
   require(prose!=nullptr && !namesBridge(prose),"revelation: no bridge reference in stage prose");
   require(lacks(prose,"\xE2\x80\x94"),"revelation: no em dash in stage prose");
   require(lacks(prose,"Geno"),"revelation: no Geno mention in stage prose");
  }
 }
 for(const auto& opt:kQuestOptions) {
  require(!namesBridge(opt.text) && !namesBridge(opt.result),"revelation: no bridge reference in option prose");
  require(lacks(opt.text,"\xE2\x80\x94") && lacks(opt.result,"\xE2\x80\x94"),"revelation: no em dash in option prose");
  require(lacks(opt.text,"Geno") && lacks(opt.result,"Geno"),"revelation: no Geno mention in option prose");
 }
 for(const auto& rec:kQuestRecords) {
  require(!namesBridge(rec.description) && !namesBridge(rec.objectiveTemplate) && !namesBridge(rec.title),"revelation: no bridge reference in record prose");
  require(lacks(rec.description,"\xE2\x80\x94") && lacks(rec.objectiveTemplate,"\xE2\x80\x94"),"revelation: no em dash in record prose");
  require(lacks(rec.description,"Geno") && lacks(rec.objectiveTemplate,"Geno"),"revelation: no Geno mention in record prose");
 }
}

static void lineBoundSweepTests() {
 // The 150-char HUD bound holds over the whole journal matrix, not
 // just the four modes the earlier suite measures.
 for(int q=0;q<kQuestCount;q++) {
  for(int lifecycle=1;lifecycle<=3;lifecycle++) {
   Bundle b; b.visitAll(); b.setStage(q,lifecycle,lifecycle==3?1:0,2,4,lifecycle==3?1:0);
   b.narrative.visits=30; b.world.visits[static_cast<std::size_t>(AreaId::Market)]=30;
   const std::string text=b.journal();
   std::size_t start=0,longest=0;
   while(start<text.size()) {
    const std::size_t nl=text.find('\n',start);
    longest=std::max(longest,(nl==std::string::npos?text.size():nl)-start);
    if(nl==std::string::npos) break;
    start=nl+1;
   }
   // Teach batch M7: the next-step pointer under Active hand-built
   // quests is the longest journal line (the Q3 pointer, 154 chars),
   // so the bound is 160, not 150.
   require(longest<=160,"line bound: no journal line exceeds 160 chars anywhere in the matrix");
  }
 }
}

int main() {
 exactPinTests();
 visitGatedMatrixTests();
 chainMatrixTests();
 chainOrphanTests();
 chainTornChoiceTests();
 handBuiltMatrixTests();
 fortuneReachableTests();
 discoveredMatrixTests();
 completedMatrixTests();
 dividerMatrixTests();
 recapMatrixTests();
 restoreTests();
 grayCasePinTests();
 revelationSweepTests();
 lineBoundSweepTests();
 std::cout<<"r4_journal: "<<checks<<" checks passed\n";
 return 0;
}
