#pragma once
// Data-driven story quests (Living Worcester Phases C-G). The 20 narrative
// quests that are not hand-built state machines (Solo Bowl, Right Ramen,
// Winter Romance, Soft Soul) are authored in the stage and option tables
// (gameplay/quest_records.h): visit-gated beats and a branch choice,
// driven by one engine. The old story table is gone (deleted in
// R1 M5 step 5); the renderer and the choice engine read the stage
// and option tables, and the per-quest order lives in
// kStoryQuestOrder below.
//
// Clock: the story clock is the Narrative's counter-visit count for Counter
// quests and the Market visit count for Market quests. Each beat shows on
// exactly the visit its minVisits names; the branch opens on the visit
// after the last beat and stays open until the player chooses; the result
// shows on the next visit after the choice (chosenAt). The text is a pure
// function of (log, clock); only the choice mutates state. Rewards are
// per-option: the typed option reward grants the sauce or unlocks
// the achievement, or grants nothing. A reward is never combat
// power for witnessing suffering; the sauce rewards here are for a
// distinct gameplay or culinary achievement (the experiment, the debate
// victory, the delivery, the performance).
#include <array>
#include <string>
#include "arena.h"
#include "competition.h"
#include "broth_orchestra.h"
#include "debate.h"
#include "debate_floor.h"
#include "late_night.h"
#include "progression.h"
#include "quest_records.h"
#include "quests.h"
#include "restaurant_quest.h"
#include "soy.h"
#include "storm_delivery.h"
#include "fourth_egg_march.h"
#include "recipe_trail.h"
#include "stolen_broth_case.h"
#include "unclaimed_bowl.h"
#include "noodle_samples.h"
#include "rain_survey.h"
#include "medicinal_trial.h"
#include "listening_bowl.h"
#include "unfinished_table.h"
#include "impossible_order.h"
#include "fourth_chair.h"
#include "pressure_panel.h"
#include "chicken_sitin.h"
#include "alley_chairman.h"
namespace ramen {
enum class StoryTrigger { Counter, Market };
// Ending codes: 1 Happy, 2 Sad, 3 Ambiguous, 4 Crazy, 5 Romantic.
// R1 M5 step 1: the story engine reads the stage and option tables
// (gameplay/quest_records.h). The order below is the render and
// pending priority order the old table carried: the first pending
// quest in this order owns the modal frame, and storyText
// concatenates quests in this order. It is engine order, not
// authored content, and the M0 pins prove it (quests 7, 6, 4 render
// in that order at clock 4, not in registry order).
inline constexpr std::array<int,20> kStoryQuestOrder{{7,6,4,5,8,9,15,10,11,12,13,14,16,17,18,19,20,21,22,23}};
inline bool storyTriggerMatches(const QuestRecord& rec,StoryTrigger trigger) {
 return (rec.trigger==QuestTrigger::Counter && trigger==StoryTrigger::Counter) || (rec.trigger==QuestTrigger::Market && trigger==StoryTrigger::Market);
}
// Branch clock: one past the last Visit threshold in the quest's
// stage range. Non-story quests have no branch clock.
inline int storyBranchClock(int quest) {
 const QuestRecord* rec=questRecord(quest);
 if(rec==nullptr || rec->kind!=QuestKind::Story) return 0;
 int last=0;
 for(int s=0;s<rec->stageCount;s++) {
  const QuestStageDef* stage=questStage(*rec,s);
  if(stage!=nullptr && stage->advanceKind==StageAdvance::Visit && stage->advanceParam>last) last=stage->advanceParam;
 }
 // The branch opens on the visit after the last beat, so every beat is
 // seen before the choice. Wave 2 (32890c9) halved this clock without
 // moving the beats, which put the choice before beats 2-3 (and, for
 // late-starting quests, before beat 1).
 return last+1;
}
// Option count: the branch stage's option range size. Zero when the
// quest has no branch stage.
inline int storyOptionCount(int quest) {
 const QuestRecord* rec=questRecord(quest);
 if(rec==nullptr) return 0;
 const int branch=rec->dialogueHooks.branchStage;
 const QuestStageDef* branchDef=branch>=0?questStage(*rec,branch):nullptr;
 return branchDef!=nullptr?branchDef->optionCount:0;
}
// One branch option from the shared option table, or nullptr when
// the quest or the option index is out of range.
inline const QuestOptionDef* storyOption(int quest,int option) {
 const QuestRecord* rec=questRecord(quest);
 if(rec==nullptr || option<0) return nullptr;
 const int branch=rec->dialogueHooks.branchStage;
 const QuestStageDef* branchDef=branch>=0?questStage(*rec,branch):nullptr;
 if(branchDef==nullptr || option>=branchDef->optionCount) return nullptr;
 return &kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset+option)];
}
// A branch option is locked when it needs an opening victory the party
// has not earned. Only Liberation (quest 11, option 0) is locked
// anywhere in the option table, so every branch has a selectable
// option; the cursor must never rest on a locked one (F4: the branch
// opened with the cursor on Liberation, and Confirm on it did nothing).
inline bool storyOptionLocked(int quest,int option,bool canLiberate) {
 const QuestOptionDef* opt=storyOption(quest,option);
 return opt!=nullptr && opt->needsVictory && !canLiberate;
}
// First selectable branch option, for the opening cursor and for nav.
// 0 is the unreachable fallback (no branch is all-locked).
inline int storyFirstSelectableOption(int quest,bool canLiberate) {
 const int count=storyOptionCount(quest);
 for(int i=0;i<count;i++) if(!storyOptionLocked(quest,i,canLiberate)) return i;
 return 0;
}
// Chain modal pending: the branch choice is on offer. Quest 15 (the
// struggling restaurant), quest 23 (the Last Bowl competition), and
// quest 13 (the shop at 2:13 AM) are event-gated: pending whenever
// active and unchosen, however many visits have passed. The clock
// gate (2:13 AM) lives inside the modal, not here. Every other quest
// is visit-gated on its branch clock. This predicate holds at every
// chain step while active; derivation branchPending ("the fine stage
// IS the branch stage", final step only) is the separate rule in
// gameplay/quest_views.h. Never conflate the two (A3 split).
inline bool storyAtBranch(int quest,int clock,const QuestLog& log) {
 if(quest<0 || quest>=kQuestCount) return false;
 const auto q=static_cast<std::size_t>(quest);
 if(quest==15 || quest==23 || quest==13) return log.stages[q]==2 && log.choices[q]==0;
 const QuestRecord* rec=questRecord(quest);
 if(rec==nullptr || rec->kind!=QuestKind::Story) return false;
 return log.stages[q]==2 && log.choices[q]==0 && clock>=storyBranchClock(quest);
}
inline int storyPendingQuest(const QuestLog& log,int clock,StoryTrigger trigger) {
 for(int quest:kStoryQuestOrder) {
  const QuestRecord* rec=questRecord(quest);
  if(rec==nullptr || !storyTriggerMatches(*rec,trigger)) continue;
  if(storyAtBranch(quest,clock,log)) return quest;
 }
 return -1;
}
inline void storySync(QuestLog& log,int clock,StoryTrigger trigger) {
 for(int quest:kStoryQuestOrder) {
  const QuestRecord* rec=questRecord(quest);
  if(rec==nullptr || rec->kind!=QuestKind::Story || !storyTriggerMatches(*rec,trigger)) continue;
  int firstBeat=-1;
  for(int s=0;s<rec->stageCount;s++) {
   const QuestStageDef* stage=questStage(*rec,s);
   if(stage!=nullptr && stage->advanceKind==StageAdvance::Visit) { firstBeat=stage->advanceParam; break; }
  }
  if(firstBeat<0 || firstBeat>clock) continue;
  log.discover(quest); log.activate(quest);
 }
}
// The choice grant reads the typed option reward: a soy index grants
// the sauce, an achievement index unlocks the achievement, neither
// grants nothing. This reproduces the old name resolution exactly:
// the M1 cross-check proves every option reward resolves back to its
// old reward string, and option rewards carry no bowl, technique,
// ingredient, or seal part (the record reward and the loadout switch
// own those; the single grant function that unifies them is M6).
inline bool storyChoose(QuestLog& log,CampaignProgress& progress,int quest,int option,int clock,bool canLiberate) {
 if(quest<0 || quest>=kQuestCount) return false;
 if(option<0 || option>=storyOptionCount(quest)) return false;
 const QuestOptionDef* opt=storyOption(quest,option);
 if(opt==nullptr) return false;
 if(opt->needsVictory && !canLiberate) return false;
 const auto q=static_cast<std::size_t>(quest);
 if(log.choices[q]!=0 || log.stages[q]!=2) return false;
 // The branch gate lives in the engine, not only in the modal
 // callers: choosing before the branch clock completed the quest
 // and skipped every beat, and a negative clock wrapped chosenAt
 // so the result visit never came due. Refuse both, mutating
 // nothing; the choice is recorded only once completion succeeds.
 if(clock<0 || !storyAtBranch(quest,clock,log)) return false;
 if(!log.complete(quest,opt->ending)) return false;
 log.choices[q]=static_cast<std::uint8_t>(option+1);
 log.chosenAt[q]=static_cast<std::uint8_t>(std::min(clock,255));
 if(opt->reward.soy!=-1) progress.grantSoy(static_cast<Soy>(opt->reward.soy));
 else if(opt->reward.achievement!=-1) log.unlockAchievement(opt->reward.achievement);
 return true;
}
// The Great Ramen Debate: holding the floor in the courtyard settles
// quest 6 with the position argued at the counter (debate_floor.h).
// Only a floor that is live and waiting can be carried.
inline bool storyDebateFloorWon(QuestLog& log,CampaignProgress& progress,int clock,bool canLiberate) {
 if(!debateOnFloor(log)) return false;
 return storyChoose(log,progress,kDebateQuest,debateFloorPosition(log),clock,canLiberate);
}
// The one place the dialogue renderer reads quest state: lifecycle,
// choice, choice time, the marks scratch byte, branch state, and
// result timing, read once here. The renderer reads only this view
// plus the stage and option tables; it never indexes the QuestLog
// arrays. (storyAtBranch and the chain accessors are the derivation
// layer's own reads; questStageView reads the same arrays in
// gameplay/quest_views.h.)
struct StoryQuestState { int lifecycle; int choice; int chosenAt; int marks; bool atBranch; bool resultDue; };
inline StoryQuestState storyQuestState(const QuestLog& log,int quest,int clock) {
 if(quest<0 || quest>=kQuestCount) return {0,0,0,0,false,false};
 const auto q=static_cast<std::size_t>(quest);
 const int lifecycle=static_cast<int>(log.stages[q]);
 const int choice=static_cast<int>(log.choices[q]);
 const int chosenAt=static_cast<int>(log.chosenAt[q]);
 return {lifecycle,choice,chosenAt,static_cast<int>(log.marks[q]),storyAtBranch(quest,clock,log),lifecycle==3 && clock==chosenAt+1 && choice>=1 && choice<=storyOptionCount(quest)};
}
// The single modal-branch renderer, shared by the full story text
// and the open-modal-only entry. It renders one quest's modal content
// from the stage and option tables: the modal text while open or at
// its entry menu, the deferral line after a same-visit dismissal in
// full mode. It returns false (out untouched) when the quest has no
// modal branch, the modal pointer is null, or (open-only mode) the
// modal is closed. In full mode the output carries the leading
// newline the full text puts before every quest block; in open-only
// mode the modal text renders bare, exactly as the deleted mirror
// renderer did. The beat and option arrays are built here, once, from
// the Visit stages and the branch option range.
// The generic branch block: the header, the quest 4 rain tally, the
// options with the selection marker and the victory suffix, and the nav
// hint. One home for the block: the full renderer and the open-modal
// entry both read it, so the branch looks the same wherever it shows.
// Subject-verb agreement for the branch header: "The engineers ask", "The
// student asks". Every plural quest NPC key ends in "s" and no singular
// one does (story_tests checks all 20 records), so the last letter decides.
inline const char* storyAskVerb(const std::string& npc) {
 return !npc.empty() && npc.back()=='s'?"ask":"asks";
}
// Branch consequence note (quest depth pass 2): a branch choice is
// one-shot and permanent, and in 8 of the 20 story quests the option
// picked permanently decides whether a soy sauce or achievement is
// granted. Neither fact was stated anywhere the player chooses. The
// note states finality always and reward variance only where the
// options actually differ; it never names the reward (the journal's
// H-F1 outcome-undiscovered rule stands).
inline bool storyBranchRewardsVary(int quest) {
 const int count=storyOptionCount(quest);
 for(int i=1;i<count;i++) {
  const QuestOptionDef* a=storyOption(quest,0);
  const QuestOptionDef* b=storyOption(quest,i);
  if(a!=nullptr && b!=nullptr && (a->reward.soy!=b->reward.soy || a->reward.achievement!=b->reward.achievement)) return true;
 }
 return false;
}
inline std::string storyBranchConsequenceNote(int quest) {
 return storyBranchRewardsVary(quest)?"The choice is final. Some endings carry a reward.":"The choice is final.";
}
// Modal texts end with their nav hint; the consequence note reads
// before it, matching the generic branch block's order.
inline void storyInsertConsequenceNote(std::string& out,const std::string& note) {
 const std::size_t pos=out.rfind("\nLeft stick");
 if(pos==std::string::npos) { out+="\n"+note; return; }
 out.insert(pos,"\n"+note);
}
inline void storyBranchBlockText(const QuestLog& /*log*/,int quest,int /*clock*/,int selection,std::string& out) {
 const QuestRecord* rec=questRecord(quest);
 const std::string title=rec!=nullptr && rec->title!=nullptr?rec->title:"";
 const int branch=rec!=nullptr?rec->dialogueHooks.branchStage:-1;
 const QuestStageDef* branchDef=branch>=0?questStage(*rec,branch):nullptr;
 const std::string npc=rec!=nullptr && rec->defaultTarget.key!=nullptr?rec->defaultTarget.key:"";
 out="\n["+title+"] "+npc+" "+storyAskVerb(npc)+". Choose what happens next:";
 const int count=branchDef!=nullptr?branchDef->optionCount:0;
 for(int i=0;i<count;i++) {
  const auto& opt=kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset+i)];
  out+="\n"+std::string(i==selection?"> ":"  ")+opt.text;
  if(opt.needsVictory) out+=" (win the opening fight first)";
  // Quest 21 option 2 resolves into an immediate fight
  // (Session::storyChoiceFight); the menu names that before commitment.
  if(quest==21 && i==2) out+=" (starts a fight)";
 }
 out+="\n"+storyBranchConsequenceNote(quest);
 out+="\nLeft stick up/down: choose | Cross/R1: decide.";
}
inline bool storyModalBranchText(const QuestLog& log,int quest,int clock,const Debate* debate,const RestaurantModal* restaurant,const CompetitionModal* competition,const LateNightModal* lateNight,int minuteOfDay,bool openOnly,int selection,std::string& out,const StormModal* storm=nullptr,const BrothModal* broth=nullptr,const EggModal* egg=nullptr,const RecipeModal* recipe=nullptr,const BrothCaseModal* brothCase=nullptr,const BowlModal* bowl=nullptr,const NoodleModal* noodle=nullptr,const RainModal* rain=nullptr,const MedicinalModal* medicinal=nullptr,const ListeningModal* listening=nullptr,const TableModal* table=nullptr,const OrderModal* order=nullptr,const ChairModal* chair=nullptr,const PanelModal* panel=nullptr) {
 const QuestRecord* rec=questRecord(quest);
 if(rec==nullptr || rec->kind!=QuestKind::Story) return false;
 const int branch=rec->dialogueHooks.branchStage;
 const QuestStageDef* branchDef=branch>=0?questStage(*rec,branch):nullptr;
 if(branchDef==nullptr) return false;
 std::array<const char*,5> beats{{"","","","",""}}; int beatCount=0;
 for(int s=0;s<rec->stageCount && beatCount<5;s++) {
  const QuestStageDef* stage=questStage(*rec,s);
  if(stage!=nullptr && stage->advanceKind==StageAdvance::Visit && stage->text[0]!=0) beats[static_cast<std::size_t>(beatCount++)]=stage->text;
 }
 const std::string title=rec->title!=nullptr?rec->title:"";
 if(quest==6 && debate!=nullptr) {
  if(branchDef->optionCount<3) return false;
  // A sound argument earned the floor (debate_floor.h): the counter
  // only points at the chalk square until the room has heard it.
  if(debateOnFloor(log) && !debate->open()) {
   if(openOnly) return false;
   out="\n["+title+"] Your argument holds. The moderator is holding the floor for you: step onto the podium at the front of the chalk square in the courtyard, stay in the lamp's light and dodge the objections.";
   return true;
  }
  if(openOnly) { if(!debate->open()) return false; }
  else if(!debate->open() && debate->closedAt==clock) { out="\n["+title+"] The debate continues. Come back on another visit."; return true; }
  const std::array<const char*,3> positions{{kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset)].text,kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset+1)].text,kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset+2)].text}};
  out=(openOnly?"":std::string("\n"))+debate->text(positions);
  // A sound argument earns the floor, and holding it settles the debate
  // for good, but only the best
  // reasoning (one of the three positions) grants Clear Table Shoyu; a
  // collapse earns nothing and retries next visit. Both stated
  // before arguing, without naming which position is best.
  if(debate->stage!=DebateStage::Collapsed) storyInsertConsequenceNote(out,"A sound argument earns you the floor; hold it in the courtyard to settle the debate. You take the Clear Table Shoyu that was already on the table.");
  return true;
 }
 if(quest==15 && restaurant!=nullptr) {
  if(beatCount<3 || branchDef->optionCount<4) return false;
  if(openOnly) { if(!restaurant->open()) return false; }
  else if(!restaurant->open() && restaurant->deferredAt==clock) { out="\n["+title+"] The struggling restaurant waits. Come back on another visit."; return true; }
  const std::array<const char*,3> b{{beats[0],beats[1],beats[2]}};
  const std::array<const char*,4> o{{kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset)].text,kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset+1)].text,kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset+2)].text,kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset+3)].text}};
  out=(openOnly?"":std::string("\n"))+restaurant->text(b,o,restaurantEntrySolid(log));
  if(restaurant->stage==RestaurantStage::Branch) storyInsertConsequenceNote(out,storyBranchConsequenceNote(quest));
  return true;
 }
 if(quest==23 && competition!=nullptr) {
  if(beatCount<4 || branchDef->optionCount<5) return false;
  if(openOnly) { if(!competition->open()) return false; }
  else if(!competition->open() && competition->deferredAt==clock) { out="\n["+title+"] The competition waits. Come back on another visit."; return true; }
  const std::array<const char*,4> b{{beats[0],beats[1],beats[2],beats[3]}};
  const std::array<const char*,5> o{{kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset)].text,kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset+1)].text,kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset+2)].text,kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset+3)].text,kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset+4)].text}};
  out=(openOnly?"":std::string("\n"))+competition->text(b,o,competitionEarnedPraise(log));
  if(competition->stage==CompetitionStage::Branch) storyInsertConsequenceNote(out,storyBranchConsequenceNote(quest));
  return true;
 }
 if(quest==kBrothQuest && broth!=nullptr) {
  if(beatCount<2 || branchDef->optionCount<3) return false;
  if(openOnly) { if(!broth->open()) return false; }
  else if(!broth->open() && broth->deferredAt==clock) { out="\n["+title+"] The student is rewriting the score. Come back on another visit."; return true; }
  const std::array<const char*,2> b{{beats[0],beats[1]}};
  const std::array<const char*,3> o{{kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset)].text,kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset+1)].text,kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset+2)].text}};
  out=(openOnly?"":std::string("\n"))+broth->text(b,o);
  return true;
 }
 if(quest==13 && lateNight!=nullptr) {
  if(beatCount<2 || branchDef->optionCount<3) return false;
  if(openOnly) { if(!lateNight->open()) return false; }
  else if(!lateNight->open() && lateNight->deferredAt==clock) { out="\n["+title+"] The shop at 2:13 AM waits. Come back on another visit."; return true; }
  const std::array<const char*,2> b{{beats[0],beats[1]}};
  const std::array<const char*,3> o{{kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset)].text,kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset+1)].text,kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset+2)].text}};
  out=(openOnly?"":std::string("\n"))+lateNight->text(b,o,minuteOfDay);
  if(lateNight->stage==LateNightStage::Branch) storyInsertConsequenceNote(out,storyBranchConsequenceNote(quest));
  return true;
 }
 if(quest==kStormQuest && storm!=nullptr) {
  if(beatCount<2 || branchDef->optionCount<3) return false;
  if(openOnly) { if(!storm->open()) return false; }
  else if(!storm->open() && storm->deferredAt==clock) { out="\n["+title+"] The riders are still out in the storm. Come back on another visit."; return true; }
  const std::array<const char*,2> b{{beats[0],beats[1]}};
  out=(openOnly?"":std::string("\n"))+storm->text(b,log);
  return true;
 }
 if(quest==kEggQuest && egg!=nullptr) {
  if(beatCount<2 || branchDef->optionCount<3) return false;
  if(openOnly) { if(!egg->open()) return false; }
  else if(!egg->open() && egg->deferredAt==clock) { out="\n["+title+"] The activists are repainting their banners. Come back on another visit."; return true; }
  const std::array<const char*,2> b{{beats[0],beats[1]}};
  const std::array<const char*,3> o{{storyOption(quest,0)->text,storyOption(quest,1)->text,storyOption(quest,2)->text}};
  out=(openOnly?"":std::string("\n"))+egg->text(b,o,log);
  return true;
 }
 if(quest==kRecipeQuest && recipe!=nullptr) {
  if(beatCount<2 || branchDef->optionCount<3) return false;
  if(openOnly) { if(!recipe->open()) return false; }
  else if(!recipe->open() && recipe->deferredAt==clock) { out="\n["+title+"] "+(recipeSearching(log)?std::string("She has written the four places on a napkin for you. Go and look, and come back to the counter when you are ready."):std::string("The chef is at the stove, working from memory. Come back on another visit.")); return true; }
  const std::array<const char*,2> b{{beats[0],beats[1]}};
  out=(openOnly?"":std::string("\n"))+recipe->text(b,log);
  return true;
 }
 if(quest==kBrothCaseQuest && brothCase!=nullptr) {
  if(beatCount<3 || branchDef->optionCount<4) return false;
  if(openOnly) { if(!brothCase->open()) return false; }
  else if(!brothCase->open() && brothCase->deferredAt==clock) { out="\n["+title+"] "+(brothCaseInvestigating(log)?std::string("He has written the three leads on the back of a receipt. Gather what you can, and bring it to the counter when you are ready."):std::string("He is staring at his stockpot. Come back on another visit.")); return true; }
  const std::array<const char*,3> b{{beats[0],beats[1],beats[2]}};
  out=(openOnly?"":std::string("\n"))+brothCase->text(b,log);
  return true;
 }
 if(quest==kBowlQuest && bowl!=nullptr) {
  if(beatCount<2 || branchDef->optionCount<3) return false;
  if(openOnly) { if(!bowl->open()) return false; }
  else if(!bowl->open() && bowl->deferredAt==clock) { out="\n["+title+"] "+(bowlFollowing(log)?std::string("She has copied the ticket onto a napkin for you: 31, and the place on the slip. Follow it, and come back to the counter when you are ready."):std::string("The bowl is still on the counter, under a plate to keep it warm. Come back on another visit.")); return true; }
  const std::array<const char*,2> b{{beats[0],beats[1]}};
  out=(openOnly?"":std::string("\n"))+bowl->text(b,log);
  return true;
 }
 if(quest==kNoodleQuest && noodle!=nullptr) {
  if(beatCount<3 || branchDef->optionCount<3) return false;
  if(openOnly) { if(!noodle->open()) return false; }
  else if(!noodle->open() && noodle->deferredAt==clock) { out="\n["+title+"] "+(noodleCollecting(log)?std::string("She has labelled four empty sample bags for you. Collect from the noodle makers, and come back to the counter when you are ready."):std::string("She is renumbering the categories. Come back on another visit.")); return true; }
  const std::array<const char*,3> b{{beats[0],beats[1],beats[2]}};
  out=(openOnly?"":std::string("\n"))+noodle->text(b,log);
  return true;
 }
 if(quest==kRainQuest && rain!=nullptr) {
  if(beatCount<2 || branchDef->optionCount<3) return false;
  if(openOnly) { if(!rain->open()) return false; }
  else if(!rain->open() && rain->deferredAt==clock) { out="\n["+title+"] "+(rainSurveying(log)?std::string("He has turned to a fresh page. When it rains, stand at the awning edge in the Market with his bowl, and come back to the counter with the log."):std::string("He is redrawing a curve. Come back on another visit.")); return true; }
  const std::array<const char*,2> b{{beats[0],beats[1]}};
  out=(openOnly?"":std::string("\n"))+rain->text(b,log);
  return true;
 }
 if(quest==kMedicinalQuest && medicinal!=nullptr) {
  if(beatCount<2 || branchDef->optionCount<3) return false;
  if(openOnly) { if(!medicinal->open()) return false; }
  else if(!medicinal->open() && medicinal->deferredAt==clock) { out="\n["+title+"] "+(trialRunning(log)?std::string("Her bowls are on the trestle table in the Market's south-east corner. Step onto the chalk X to run the blind trial, and come back to the counter with the log."):std::string("She is rereading her colleague's paper with a pencil. Come back on another visit.")); return true; }
  const std::array<const char*,2> b{{beats[0],beats[1]}};
  out=(openOnly?"":std::string("\n"))+medicinal->text(b,log);
  return true;
 }
 if(quest==kListeningQuest && listening!=nullptr) {
  if(beatCount<2 || branchDef->optionCount<3) return false;
  if(openOnly) { if(!listening->open()) return false; }
  else if(!listening->open() && listening->deferredAt==clock) { out="\n["+title+"] "+(listenSitting(log)?std::string("She and the regular are on the bench in the Market's north-west corner. Sit on the empty stool beside them, and come back to the counter with what you heard."):std::string("She is sitting with her tea, listening to the room. Come back on another visit.")); return true; }
  const std::array<const char*,2> b{{beats[0],beats[1]}};
  out=(openOnly?"":std::string("\n"))+listening->text(b,log);
  return true;
 }
 if(quest==kTableQuest && table!=nullptr) {
  if(beatCount<3 || branchDef->optionCount<3) return false;
  if(openOnly) { if(!table->open()) return false; }
  else if(!table->open() && table->deferredAt==clock) { out="\n["+title+"] "+(tableSitting(log)?std::string("He is at the small table by the front door, her bowl across from him. Sit on the stool at the end of his table, and come back to the counter after."):std::string("He is at his table with the two bowls. Come back on another visit.")); return true; }
  const std::array<const char*,3> b{{beats[0],beats[1],beats[2]}};
  out=(openOnly?"":std::string("\n"))+table->text(b,log);
  return true;
 }
 if(quest==kPanelQuest && panel!=nullptr) {
  if(beatCount<3 || branchDef->optionCount<3) return false;
  if(openOnly) { if(!panel->open()) return false; }
  else if(!panel->open() && panel->deferredAt==clock) { out="\n["+title+"] "+(panelRunning(log)?std::string("The engineers' cooker is on a table in the middle of the Market. Run a batch, and come back to the counter after."):std::string("The engineers are recalibrating. Come back on another visit.")); return true; }
  const std::array<const char*,3> b{{beats[0],beats[1],beats[2]}};
  out=(openOnly?"":std::string("\n"))+panel->text(b,log);
  return true;
 }
 if(quest==kChairQuest && chair!=nullptr) {
  if(beatCount<3 || branchDef->optionCount<4) return false;
  if(openOnly) { if(!chair->open()) return false; }
  else if(!chair->open() && chair->deferredAt==clock) { out="\n["+title+"] "+(chairSitting(log)?std::string("Ines, Bo and Pell are at the four-top by the counter's west end. Sit in the empty chair, and come back to the counter after."):std::string("The three of them are eating. Come back on another visit.")); return true; }
  const std::array<const char*,3> b{{beats[0],beats[1],beats[2]}};
  out=(openOnly?"":std::string("\n"))+chair->text(b,log);
  return true;
 }
 if(quest==kOrderQuest && order!=nullptr) {
  if(beatCount<2 || branchDef->optionCount<3) return false;
  if(openOnly) { if(!order->open()) return false; }
  else if(!order->open() && order->deferredAt==clock) { out="\n["+title+"] "+(orderSitting(log)?std::string("He is at the two-top in the middle of the Market's north half with his list. Sit on the stool across from him, and come back to the counter after."):std::string("He is rewriting his list. Come back on another visit.")); return true; }
  const std::array<const char*,2> b{{beats[0],beats[1]}};
  out=(openOnly?"":std::string("\n"))+order->text(b,log);
  return true;
 }
 // Quest 21 (the sit-in) opens only on Confirm at the protesters'
 // ring, and the Session renders its modal (sitInModalText). Here it
 // only says where the ring is, so a concatenated Market text never
 // lists a menu the player cannot pick from.
 // Quest 12 (the Chairman) works the same way: the approach opens on
 // Confirm at the regulars' crate, and the line says where that is.
 if(quest==kChairmanQuest) {
  if(openOnly) return false;
  if(chairmanTried(log)) out="\n["+title+"] "+std::string(chairmanEarnedOption(log)==0?"The Chairman took your saucer.":"The Chairman did not take your saucer.")+" Press Confirm at the regulars' crate by the west wall to tell them.";
  else out="\n["+title+"] The Chairman is watching the Market's side door. Press Confirm at the regulars' crate by the west wall to take a saucer of broth to it.";
  return true;
 }
 if(quest==kSitInQuest) {
  if(openOnly) return false;
  if(sitInSat(log)) out="\n["+title+"] The sit-in is over: "+std::to_string(sitInSaved(log))+" of "+std::to_string(kSitInEggs)+" eggs saved. Press Confirm at the protesters' ring in front of the Market's counter to tell them.";
  else out="\n["+title+"] The protesters are sitting in front of the Market's counter, and the chicken has started rolling its eggs toward the restaurant. Press Confirm at their ring to sit with them.";
  return true;
 }
 // Generic branches (every other story quest): the same block the full
 // renderer shows, so a pending branch owns the display alone instead of
 // trailing the counter text below the visible scroll, where the player
 // cannot see it (F4). Open-only: the modal entry renders it only while
 // the branch is pending; full mode never reaches this arm (the full
 // renderer calls the shared block directly). The leading newline is
 // stripped so the modal starts on its title like the other modals, and
 // the back hint names the Circle exit the branch now has.
 if(openOnly) {
  if(!storyAtBranch(quest,clock,log)) return false;
  std::string block; storyBranchBlockText(log,quest,clock,selection,block);
  out=(block.size()>0 && block[0]=='\n'?block.substr(1):block)+"\nCircle: back.";
  return true;
 }
 return false;
}
// The single story renderer: the full story text, read from the
// stage and option tables through the per-quest state view above.
// Output is identical to the old storyText, byte for byte: the
// result shows only on the visit after the choice, a beat shows only
// when the clock equals its Visit threshold exactly (the modal rule;
// the journal recap re-shows the most recent beat, which is
// derivation, not this renderer), the branch menu lists the branch
// options with the selection marker and the victory suffix, and the
// four modal branches render through the shared renderer above.
// storyText below delegates here, keeping its signature and output.
inline std::string storyTextFromStages(const QuestLog& log,int clock,StoryTrigger trigger,bool /*raining*/,int selection,const Debate* debate=nullptr,const RestaurantModal* restaurant=nullptr,const CompetitionModal* competition=nullptr,const LateNightModal* lateNight=nullptr,int minuteOfDay=480,const StormModal* storm=nullptr,const BrothModal* broth=nullptr,const EggModal* egg=nullptr,const RecipeModal* recipe=nullptr,const BrothCaseModal* brothCase=nullptr,const BowlModal* bowl=nullptr,const NoodleModal* noodle=nullptr,const RainModal* rain=nullptr,const MedicinalModal* medicinal=nullptr,const ListeningModal* listening=nullptr,const TableModal* table=nullptr,const OrderModal* order=nullptr,const ChairModal* chair=nullptr,const PanelModal* panel=nullptr) {
 std::string text;
 for(int quest:kStoryQuestOrder) {
  const QuestRecord* rec=questRecord(quest);
  if(rec==nullptr || rec->kind!=QuestKind::Story || !storyTriggerMatches(*rec,trigger)) continue;
  const StoryQuestState st=storyQuestState(log,quest,clock);
  const std::string title=rec->title!=nullptr?rec->title:"";
  const int branch=rec->dialogueHooks.branchStage;
  const QuestStageDef* branchDef=branch>=0?questStage(*rec,branch):nullptr;
  if(st.resultDue) {
   const char* result="";
   if(branchDef!=nullptr && st.choice>=1 && st.choice<=branchDef->optionCount) result=kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset+st.choice-1)].result;
   text+="\n["+title+"] "+result;
   continue;
  }
  if(st.lifecycle!=2) continue;
  if(st.atBranch) {
   std::string modal;
   if(storyModalBranchText(log,quest,clock,debate,restaurant,competition,lateNight,minuteOfDay,false,selection,modal,storm,broth,egg,recipe,brothCase,bowl,noodle,rain,medicinal,listening,table,order,chair,panel)) { text+=modal; continue; }
   std::string block; storyBranchBlockText(log,quest,clock,selection,block); text+=block;
   continue;
  }
  // Quest 15 renders its beats inside the restaurant modal, quest 23
  // inside the competition modal, and quest 13 inside the late-night
  // modal; none renders them here.
  if(quest!=15 && quest!=23 && quest!=13) for(int s=0;s<rec->stageCount;s++) {
   const QuestStageDef* stage=questStage(*rec,s);
   if(stage!=nullptr && stage->advanceKind==StageAdvance::Visit && stage->text[0]!=0 && clock==stage->advanceParam) text+="\n["+title+"] "+stage->text;
  }
 }
 return text;
}
inline std::string storyText(const QuestLog& log,int clock,StoryTrigger trigger,bool /*raining*/,int selection,const Debate* debate=nullptr,const RestaurantModal* restaurant=nullptr,const CompetitionModal* competition=nullptr,const LateNightModal* lateNight=nullptr,int minuteOfDay=480,const StormModal* storm=nullptr,const BrothModal* broth=nullptr,const EggModal* egg=nullptr,const RecipeModal* recipe=nullptr,const BrothCaseModal* brothCase=nullptr,const BowlModal* bowl=nullptr,const NoodleModal* noodle=nullptr,const RainModal* rain=nullptr,const MedicinalModal* medicinal=nullptr,const ListeningModal* listening=nullptr,const TableModal* table=nullptr,const OrderModal* order=nullptr,const ChairModal* chair=nullptr,const PanelModal* panel=nullptr) {
 return storyTextFromStages(log,clock,trigger,false,selection,debate,restaurant,competition,lateNight,minuteOfDay,storm,broth,egg,recipe,brothCase,bowl,noodle,rain,medicinal,listening,table,order,chair,panel);
}
// The open-modal-only entry: the first pending quest's modal text
// alone, through the single renderer. Empty unless the first pending
// quest is at branch: a modal quest renders its open modal, a generic
// quest renders its branch block with the selection marker and the
// Circle back hint. Voice and the counter ladder call this; it replaces
// the deleted mirror renderer. Callers that know the branch cursor pass
// it as selection; the default 0 keeps the older modal-only callers
// (whose modals carry their own selection) unchanged.
inline std::string storyModalText(const QuestLog& log,int clock,StoryTrigger trigger,const Debate* debate=nullptr,const RestaurantModal* restaurant=nullptr,const CompetitionModal* competition=nullptr,const LateNightModal* lateNight=nullptr,int minuteOfDay=480,int selection=0,const StormModal* storm=nullptr,const BrothModal* broth=nullptr,const EggModal* egg=nullptr,const RecipeModal* recipe=nullptr,const BrothCaseModal* brothCase=nullptr,const BowlModal* bowl=nullptr,const NoodleModal* noodle=nullptr,const RainModal* rain=nullptr,const MedicinalModal* medicinal=nullptr,const ListeningModal* listening=nullptr,const TableModal* table=nullptr,const OrderModal* order=nullptr,const ChairModal* chair=nullptr,const PanelModal* panel=nullptr) {
 const int quest=storyPendingQuest(log,clock,trigger);
 if(quest<0) return "";
 std::string out;
 if(!storyModalBranchText(log,quest,clock,debate,restaurant,competition,lateNight,minuteOfDay,true,selection,out,storm,broth,egg,recipe,brothCase,bowl,noodle,rain,medicinal,listening,table,order,chair,panel)) return "";
 return out;
}
struct StoryQuestRuntime {
 int selection{}; std::array<bool,12> confirmHeld{}, navHeld{};
 int lastMarketVisit{}; int lastPending{-1}; int lastChoiceQuest{-1}; int lastChoiceOption{};
 int lastChoicePlayer{-1}; // slot that resolved the last choice (-1: unknown / legacy any-player path)
 // F1 (Canal retreat softlock): a Market story branch with no input
 // progress defers itself after kMarketStoryIdleLimit ticks instead of
 // holding the frame forever. Transient only, never saved; the quest
 // stays pending and re-opens on the next Market visit.
 // Fix-round (challenger hole): the idle counter resets on ANY nav edge
 // (generic path) or ANY selection/stage change (late-night path), so a
 // trapped player mashing the D-pad/stick starves the escape hatch.
 // marketOpenTicks counts every tick the branch has been open and is
 // never reset by nav/selection/stage changes; past
 // kMarketStoryOpenLimit it defers regardless of input activity.
 int marketIdleTicks{}; int marketDeferredQuest{-1}; int marketDeferredAt{-1}; int marketOpenTicks{};
 // D13 (hardware 2026-12-11): ticks a present player has held the
 // stick off-centre while a Market branch is open. Holding the stick
 // is walking, never navigation (nav needs a release between steps),
 // so past kMarketStoryWalkAwayTicks the branch defers to the next
 // visit and the player walks on. marketWalkedAway reports that defer
 // to the Session for one tick. Transient only, never saved.
 int marketWalkTicks{}; bool marketWalkedAway{};
 Debate debate; // quest 6 (the Great Ramen Debate) runs its own modal; the rest use selection
 RestaurantModal restaurant; // quest 15 (the struggling restaurant) runs its own modal chain
 CompetitionModal competition; // quest 23 (the Last Bowl competition) runs its own modal chain
 BrothModal broth; // quest 18 (the Broth Orchestra) runs a rhythm rehearsal at the counter
 LateNightModal lateNight; // quest 13 (the shop at 2:13 AM) runs its own modal chain
 StormModal storm; // quest 17 (the storm ride) runs its own brief and debrief
 EggModal egg; // quest 11 (the march) runs its own brief and debrief
 RecipeModal recipe; // quest 20 (the recipe) runs its own brief and debrief; the search is in the world
 PanelModal panel; // quest 7 (the perfect pressure) runs its own brief and debrief; the batch runs at the engineers' table in the middle of the Market
 ChairModal chair; // quest 19 (the fourth chair) runs its own brief and debrief; the meal runs at the four-top by the counter's west end
 OrderModal order; // quest 16 (the impossible order) runs its own brief and debrief; the tasting run starts at his two-top in the Market's north half
 TableModal table; // quest 14 (the unfinished table) runs its own brief and debrief; the sitting runs at the small table by the Market's front door
 ListeningModal listening; // quest 10 (the listening bowl) runs its own brief and debrief; the sitting runs at the Market's north-west bench
 MedicinalModal medicinal; // quest 9 (the medicinal bowl) runs its own brief and debrief; the blind trial runs at the Market's trestle table
 RainModal rain; // quest 4 (the topology of rain) runs its own brief and debrief; the gutter survey runs in the Market rain
 NoodleModal noodle; // quest 5 (the last noodle) runs its own brief and debrief; the samples come from the pantry vendors
 BowlModal bowl; // quest 22 (the ramen that never arrived) runs its own brief and debrief; the trail is in the world
 BrothCaseModal brothCase; // quest 8 (the stolen broth) runs its own brief and lab-bench debrief; the evidence is in the world
 SitInModal sitIn; // quest 21 (the sit-in) opens on Confirm at the ring; the eggs roll in the Market
 ChairmanModal chairman; // quest 12 (the Chairman) opens on Confirm at the regulars' crate; the approach runs in the Market
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); }
};
// F1: a Market story branch with no input progress for this many
// ticks (20 s at 60 ticks/s) defers to the next Market visit instead
// of holding the exploration frame forever. The quest stays pending;
// nothing is skipped or resolved.
inline constexpr int kMarketStoryIdleLimit=1200;
// Fix-round: absolute open-tick cap for the same defer (60 s at
// 60 ticks/s). The idle limit above resets on any nav edge or
// selection/stage change, so sustained nav waggle would starve it
// forever; this cap fires regardless of input activity. Three times
// the idle limit, so normal play still defers on the fast path.
inline constexpr int kMarketStoryOpenLimit=3600;
// D13 (hardware 2026-12-11): arriving in the Market through a gate
// opened a pending branch that took the stick, so a player still
// walking stood frozen for the full 20 s idle limit with nothing on
// screen saying why. A stick held off-centre for this long (0.75 s at
// 60 ticks/s) is a player walking away: the branch defers to the next
// Market visit, exactly like the idle defer. A tap to move the cursor
// is far shorter, and the quest stays pending; nothing is resolved.
inline constexpr int kMarketStoryWalkAwayTicks=45;
inline bool marketLeaveStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence) {
 bool holding=false,collect=false;
 for(unsigned i=0;i<12;i++) {
  if((presence&(1u<<i))==0 || !in[i].connected) continue;
  if(std::abs(Arena::safe(in[i].x))>.5f || std::abs(Arena::safe(in[i].z))>.5f) holding=true;
  if(in[i].collect && !in[i].cancel) collect=true;
 }
 // D20: Collect (Square) in the Market opens the counter. The branch
 // used to swallow it, so the counter only opened once the branch was
 // gone. A Collect press is the player choosing the counter: the branch
 // defers for this visit and the Session's Collect routing opens it on
 // the same tick. Collect is a one-shot in the native frame.
 if(collect) { runtime.marketWalkTicks=0; return true; }
 if(!holding) { runtime.marketWalkTicks=0; return false; }
 if(runtime.marketWalkTicks<100000) ++runtime.marketWalkTicks;
 return runtime.marketWalkTicks>kMarketStoryWalkAwayTicks;
}
// Quest 13's chain is event-gated and clock-gated: the player must be at
// the Market at 2:13 AM (minuteOfDay 133 to 180) to see the shop. The
// modal opens at the stage matching the chain step. CookRequested closes
// the story modal so the Session can open the cooking modal; the bowl is
// recorded by the Session and the modal reopens at Branch. Only a cooked
// bowl reaches storyChoose.
inline bool lateNightStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,int quest,int clock,int minuteOfDay,bool canLiberate,int hostSlot=-1,bool marketTrigger=false) {
 auto& modal=runtime.lateNight;
 if(!modal.open() && modal.deferredAt==clock) return false;
 if(runtime.lastPending!=quest) { runtime.marketIdleTicks=0; runtime.marketOpenTicks=0; runtime.lastPending=quest; }
 if(!modal.open()) {
  if(lateNightChainStep(log)==0) modal.begin(LateNightStage::Rumor);
  else if(lateNightChainStep(log)==1) modal.begin(LateNightStage::Shop);
  else modal.begin(LateNightStage::Branch);
 }
 // F1: snapshot the modal before the step so no-input progress can be
 // told from a stage/option change below.
 const auto prevStage=modal.stage; const bool prevNotHere=modal.notHere; const int prevSelection=modal.selection; const int prevOption=modal.option;
 const auto outcome=modal.step(in,presence,clock,minuteOfDay,log,hostSlot);
 if(outcome==LateNightOutcome::CookRequested) { runtime.lastPending=-1; return false; }
 if(outcome==LateNightOutcome::Resolved) {
  if(storyChoose(log,progress,quest,modal.option,clock,canLiberate)) {
   runtime.lastChoiceQuest=quest; runtime.lastChoiceOption=modal.option; runtime.lastChoicePlayer=hostSlot;
   modal.close(); runtime.lastPending=-1; return true;
  }
  return true; // choice failed at branch (should not happen): stay on the modal
 }
 if(outcome==LateNightOutcome::Closed) { runtime.lastPending=-1; return false; }
 if(marketTrigger) {
  const bool progressed=modal.stage!=prevStage || modal.notHere!=prevNotHere || modal.selection!=prevSelection || modal.option!=prevOption;
  if(progressed) runtime.marketIdleTicks=0;
  else if(++runtime.marketIdleTicks>kMarketStoryIdleLimit) { modal.close(); modal.deferredAt=clock; runtime.lastPending=-1; runtime.marketIdleTicks=0; runtime.marketOpenTicks=0; return false; }
  // Fix-round: absolute open-tick cap. Nav/selection/stage changes reset
  // the idle counter above but never this one, so sustained waggle
  // cannot starve the escape hatch. Same defer as the idle path: the
  // modal closes, the quest stays pending, it re-opens next visit.
  if(++runtime.marketOpenTicks>kMarketStoryOpenLimit) { modal.close(); modal.deferredAt=clock; runtime.lastPending=-1; runtime.marketIdleTicks=0; runtime.marketOpenTicks=0; return false; }
 }
 return true; // Open: the modal consumes the frame
}
// Quest 23's chain is event-gated: register, cook an entry, see the
// judging. The modal opens at the stage matching the chain step (and a
// pending judging). CookRequested closes the story modal so the Session can
// open the cooking modal; the bowl's judging is recorded by the Session
// and the modal reopens at Judged. Only a judged entry reaches storyChoose.
// Quest 18's branch is the rehearsal: the ending is what the
// performance earned (broth_orchestra.h), decided after the run.
inline bool brothStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,int quest,int clock,bool canLiberate,int hostSlot=-1) {
 auto& modal=runtime.broth;
 if(!modal.open() && modal.deferredAt==clock) return false;
 if(!modal.open()) modal.begin();
 const auto outcome=modal.step(in,presence,clock,hostSlot);
 if(outcome==BrothOutcome::Resolved) {
  if(storyChoose(log,progress,quest,modal.option,clock,canLiberate)) {
   runtime.lastChoiceQuest=quest; runtime.lastChoiceOption=modal.option; runtime.lastChoicePlayer=hostSlot;
   modal.close(); runtime.lastPending=-1; return true;
  }
  return true; // choice failed at branch (should not happen): stay on the modal
 }
 if(outcome==BrothOutcome::Closed) { runtime.lastPending=-1; return false; }
 return true; // Open: the modal consumes the frame
}
inline bool competitionStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,int quest,int clock,bool canLiberate,int hostSlot=-1) {
 auto& modal=runtime.competition;
 if(!modal.open() && modal.deferredAt==clock) return false;
 if(!modal.open()) {
  if(competitionChainStep(log)==0) modal.begin(CompetitionStage::Register);
  else if(competitionChainStep(log)==1) modal.begin(modal.hasPending?CompetitionStage::Judged:CompetitionStage::Cook);
  else modal.begin(CompetitionStage::Branch);
 }
 const auto outcome=modal.step(in,presence,clock,log,hostSlot);
 if(outcome==CompetitionOutcome::CookRequested) { runtime.lastPending=-1; return false; }
 if(outcome==CompetitionOutcome::Resolved) {
  if(storyChoose(log,progress,quest,modal.option,clock,canLiberate)) {
   runtime.lastChoiceQuest=quest; runtime.lastChoiceOption=modal.option; runtime.lastChoicePlayer=hostSlot;
   modal.close(); runtime.lastPending=-1; return true;
  }
  return true; // choice failed at branch (should not happen): stay on the modal
 }
 if(outcome==CompetitionOutcome::Closed) { runtime.lastPending=-1; return false; }
 return true; // Open: the modal consumes the frame
}
// Quest 15's chain is event-gated: taste, cook a signature bowl, enter the
// competition. The modal opens at the stage matching the chain step (and a
// pending bowl). CookRequested closes the story modal so the Session can
// open the cooking modal; the bowl's overall is recorded by the Session
// and the modal reopens at Enter. Only a sound entry reaches storyChoose.
inline bool restaurantStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,int quest,int clock,bool canLiberate,int hostSlot=-1) {
 auto& modal=runtime.restaurant;
 if(!modal.open() && modal.deferredAt==clock) return false;
 if(!modal.open()) {
  if(restaurantChainStep(log)==0) modal.begin(RestaurantStage::Taste);
  else if(restaurantChainStep(log)==1) modal.begin(modal.pendingOverall>=0?RestaurantStage::Enter:RestaurantStage::Help);
  else modal.begin(RestaurantStage::Branch);
 }
 const auto outcome=modal.step(in,presence,clock,log,hostSlot);
 if(outcome==RestaurantOutcome::CookRequested) { runtime.lastPending=-1; return false; }
 if(outcome==RestaurantOutcome::Resolved) {
  if(storyChoose(log,progress,quest,modal.option,clock,canLiberate)) {
   runtime.lastChoiceQuest=quest; runtime.lastChoiceOption=modal.option; runtime.lastChoicePlayer=hostSlot;
   modal.close(); runtime.lastPending=-1; return true;
  }
  return true; // choice failed at branch (should not happen): stay on the modal
 }
 if(outcome==RestaurantOutcome::Closed) { runtime.lastPending=-1; return false; }
 return true; // Open: the modal consumes the frame
}
// Quest 17's branch is the storm ride: the brief offers the run (alone
// or with the rally), the Session runs the ride in the world, and the
// debrief resolves the option the ride earned. RunRequested closes the
// story modal so the Session can close the counter and start the ride.
// Only a ridden chain reaches storyChoose, and only with the earned
// option: the ending is never a free menu pick.
inline bool stormStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,int quest,int clock,bool canLiberate,int hostSlot=-1) {
 auto& modal=runtime.storm;
 if(!modal.open() && modal.deferredAt==clock) return false;
 if(!modal.open()) modal.begin(stormRidden(log)?StormStage::Debrief:StormStage::Brief);
 const auto outcome=modal.step(in,presence,clock,log,hostSlot);
 if(outcome==StormOutcome::RunRequested) { runtime.lastPending=-1; return false; }
 if(outcome==StormOutcome::Resolved) {
  if(storyChoose(log,progress,quest,modal.option,clock,canLiberate)) {
   runtime.lastChoiceQuest=quest; runtime.lastChoiceOption=modal.option; runtime.lastChoicePlayer=hostSlot;
   modal.close(); runtime.lastPending=-1; return true;
  }
  return true; // choice failed at branch (should not happen): stay on the modal
 }
 if(outcome==StormOutcome::Closed) { runtime.lastPending=-1; return false; }
 return true; // Open: the modal consumes the frame
}
// Quest 11's branch is the march: the brief offers it, the Session runs
// it in the world, and the debrief resolves the option the march
// earned. MarchRequested closes the story modal so the Session can
// close the counter and start the march. Only the fallback (after a
// march went home) or a marched chain reaches storyChoose: the ending
// is never a free menu pick.
inline bool eggStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,int quest,int clock,bool canLiberate,int hostSlot=-1) {
 auto& modal=runtime.egg;
 if(!modal.open() && modal.deferredAt==clock) return false;
 if(!modal.open()) modal.begin(eggMarched(log)?EggStage::Debrief:EggStage::Brief);
 const auto outcome=modal.step(in,presence,clock,log,hostSlot);
 if(outcome==EggOutcome::MarchRequested) { runtime.lastPending=-1; return false; }
 if(outcome==EggOutcome::Resolved) {
  if(storyChoose(log,progress,quest,modal.option,clock,canLiberate)) {
   runtime.lastChoiceQuest=quest; runtime.lastChoiceOption=modal.option; runtime.lastChoicePlayer=hostSlot;
   modal.close(); modal.lastMarchDispersed=false; runtime.lastPending=-1; return true;
  }
  return true; // choice refused (should not happen): stay on the modal
 }
 if(outcome==EggOutcome::Closed) { runtime.lastPending=-1; return false; }
 return true; // Open: the modal consumes the frame
}
// Quest 21's branch is the sit-in: Confirm at the protesters' ring
// opens the brief (Session), the Session runs the eggs in the Market,
// and the debrief resolves the option the eggs earned. A closed modal
// never consumes the frame: the pending branch waits at the ring and
// never takes the stick from a walking player.
inline bool sitInStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,int quest,int clock,bool canLiberate,int hostSlot=-1) {
 auto& modal=runtime.sitIn;
 if(!modal.open()) { runtime.lastPending=-1; runtime.marketWalkTicks=0; return false; }
 const auto outcome=modal.step(in,presence,log,hostSlot);
 if(outcome==SitInOutcome::SitRequested) { runtime.lastPending=-1; return false; }
 if(outcome==SitInOutcome::Resolved) {
  if(storyChoose(log,progress,quest,modal.option,clock,canLiberate)) {
   runtime.lastChoiceQuest=quest; runtime.lastChoiceOption=modal.option; runtime.lastChoicePlayer=hostSlot;
   modal.close(); runtime.lastPending=-1; return true;
  }
  return true; // choice refused (should not happen): stay on the modal
 }
 if(outcome==SitInOutcome::Closed) { runtime.lastPending=-1; return false; }
 return true; // Open: the modal consumes the frame
}
// Quest 12's branch is the approach to the Chairman, built like the
// sit-in: the crate opens the brief (Session), the Session runs the
// approach, and the debrief resolves the earned option or "just a cat".
inline bool chairmanStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,int quest,int clock,bool canLiberate,int hostSlot=-1) {
 auto& modal=runtime.chairman;
 if(!modal.open()) { runtime.lastPending=-1; runtime.marketWalkTicks=0; return false; }
 const auto outcome=modal.step(in,presence,log,hostSlot);
 if(outcome==ChairmanOutcome::ApproachRequested) { runtime.lastPending=-1; return false; }
 if(outcome==ChairmanOutcome::Resolved) {
  if(storyChoose(log,progress,quest,modal.option,clock,canLiberate)) {
   runtime.lastChoiceQuest=quest; runtime.lastChoiceOption=modal.option; runtime.lastChoicePlayer=hostSlot;
   modal.close(); runtime.lastPending=-1; return true;
  }
  return true;
 }
 if(outcome==ChairmanOutcome::Closed) { runtime.lastPending=-1; return false; }
 return true;
}
inline std::string chairmanModalText(const QuestLog& log,const ChairmanModal& modal) {
 const QuestRecord* rec=questRecord(kChairmanQuest);
 std::array<const char*,2> beats{{"",""}}; int n=0;
 if(rec!=nullptr) for(int s=0;s<rec->stageCount && n<2;s++) {
  const QuestStageDef* stage=questStage(*rec,s);
  if(stage!=nullptr && stage->advanceKind==StageAdvance::Visit && stage->text[0]!=0) beats[static_cast<std::size_t>(n++)]=stage->text;
 }
 return modal.text(beats,log);
}
inline std::string sitInModalText(const QuestLog& log,const SitInModal& modal) {
 const QuestRecord* rec=questRecord(kSitInQuest);
 std::array<const char*,2> beats{{"",""}}; int n=0;
 if(rec!=nullptr) for(int s=0;s<rec->stageCount && n<2;s++) {
  const QuestStageDef* stage=questStage(*rec,s);
  if(stage!=nullptr && stage->advanceKind==StageAdvance::Visit && stage->text[0]!=0) beats[static_cast<std::size_t>(n++)]=stage->text;
 }
 return modal.text(beats,log);
}
// Quest 20's branch is the search for the recipe: the brief starts it,
// the traces are found in the world, and the debrief resolves the
// option the traces earned. Only the debrief reaches storyChoose: the
// ending is never a free menu pick.
inline bool recipeStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,int quest,int clock,bool canLiberate,int hostSlot=-1) {
 auto& modal=runtime.recipe;
 if(!modal.open() && modal.deferredAt==clock) return false;
 if(!modal.open()) modal.begin(recipeSearching(log)?RecipeStage::Debrief:RecipeStage::Brief);
 const auto outcome=modal.step(in,presence,clock,log,hostSlot);
 if(outcome==RecipeOutcome::SearchStarted) { runtime.lastPending=-1; return true; }
 if(outcome==RecipeOutcome::Resolved) {
  if(storyChoose(log,progress,quest,modal.option,clock,canLiberate)) {
   runtime.lastChoiceQuest=quest; runtime.lastChoiceOption=modal.option; runtime.lastChoicePlayer=hostSlot;
   modal.close(); runtime.lastPending=-1; return true;
  }
  return true; // choice refused (should not happen): stay on the modal
 }
 if(outcome==RecipeOutcome::Closed) { runtime.lastPending=-1; return false; }
 return true; // Open: the modal consumes the frame
}
// Quest 8's branch is the broth case: the brief starts it, the evidence
// is gathered in the world, and the lab-bench debrief resolves the
// option the evidence earned. Only the debrief reaches storyChoose.
inline bool brothCaseStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,int quest,int clock,bool canLiberate,int hostSlot=-1) {
 auto& modal=runtime.brothCase;
 if(!modal.open() && modal.deferredAt==clock) return false;
 if(!modal.open()) modal.begin(brothCaseInvestigating(log)?BrothCaseStage::Debrief:BrothCaseStage::Brief);
 const auto outcome=modal.step(in,presence,clock,log,hostSlot);
 if(outcome==BrothCaseOutcome::Started) { runtime.lastPending=-1; return true; }
 if(outcome==BrothCaseOutcome::Resolved) {
  if(storyChoose(log,progress,quest,modal.option,clock,canLiberate)) {
   runtime.lastChoiceQuest=quest; runtime.lastChoiceOption=modal.option; runtime.lastChoicePlayer=hostSlot;
   modal.close(); runtime.lastPending=-1; return true;
  }
  return true; // choice refused (should not happen): stay on the modal
 }
 if(outcome==BrothCaseOutcome::Closed) { runtime.lastPending=-1; return false; }
 return true; // Open: the modal consumes the frame
}
// Quest 5's branch is the field samples: the brief starts them, the
// noodle makers hand them over in the world, and the debrief resolves
// the option the samples earned. Only the debrief reaches storyChoose.
inline bool noodleStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,int quest,int clock,bool canLiberate,int hostSlot=-1) {
 auto& modal=runtime.noodle;
 if(!modal.open() && modal.deferredAt==clock) return false;
 if(!modal.open()) modal.begin(noodleCollecting(log)?NoodleStage::Debrief:NoodleStage::Brief);
 const auto outcome=modal.step(in,presence,clock,log,hostSlot);
 if(outcome==NoodleOutcome::Started) { runtime.lastPending=-1; return true; }
 if(outcome==NoodleOutcome::Resolved) {
  if(storyChoose(log,progress,quest,modal.option,clock,canLiberate)) {
   runtime.lastChoiceQuest=quest; runtime.lastChoiceOption=modal.option; runtime.lastChoicePlayer=hostSlot;
   modal.close(); runtime.lastPending=-1; return true;
  }
  return true;
 }
 if(outcome==NoodleOutcome::Closed) { runtime.lastPending=-1; return false; }
 return true;
}
// Quest 4's branch is the gutter survey: the brief hands over the
// bowl, the survey runs in the Market rain, and the debrief resolves
// the option the log earned. Only the debrief reaches storyChoose.
inline bool rainStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,int quest,int clock,bool canLiberate,int hostSlot=-1) {
 auto& modal=runtime.rain;
 if(!modal.open() && modal.deferredAt==clock) return false;
 if(!modal.open()) modal.begin(rainChainStep(log)==0?RainStage::Brief:RainStage::Debrief);
 const auto outcome=modal.step(in,presence,clock,log,hostSlot);
 if(outcome==RainOutcome::Started) { runtime.lastPending=-1; return true; }
 if(outcome==RainOutcome::Resolved) {
  if(storyChoose(log,progress,quest,modal.option,clock,canLiberate)) {
   runtime.lastChoiceQuest=quest; runtime.lastChoiceOption=modal.option; runtime.lastChoicePlayer=hostSlot;
   modal.close(); runtime.lastPending=-1; return true;
  }
  return true;
 }
 if(outcome==RainOutcome::Closed) { runtime.lastPending=-1; return false; }
 return true;
}
// Quest 9's branch is the blind trial: the brief starts it, the trial
// runs at the Market's trestle table, and the debrief resolves the
// option the log earned. Only the debrief reaches storyChoose.
inline bool medicinalStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,int quest,int clock,bool canLiberate,int hostSlot=-1) {
 auto& modal=runtime.medicinal;
 if(!modal.open() && modal.deferredAt==clock) return false;
 if(!modal.open()) modal.begin(trialChainStep(log)==0?TrialStage::Brief:TrialStage::Debrief);
 const auto outcome=modal.step(in,presence,clock,log,hostSlot);
 if(outcome==TrialOutcome::Started) { runtime.lastPending=-1; return true; }
 if(outcome==TrialOutcome::Resolved) {
  if(storyChoose(log,progress,quest,modal.option,clock,canLiberate)) {
   runtime.lastChoiceQuest=quest; runtime.lastChoiceOption=modal.option; runtime.lastChoicePlayer=hostSlot;
   modal.close(); runtime.lastPending=-1; return true;
  }
  return true;
 }
 if(outcome==TrialOutcome::Closed) { runtime.lastPending=-1; return false; }
 return true;
}
// Quest 10's branch is the sitting: the brief starts it, the regular
// tells his week on the Market's north-west bench, and the debrief
// resolves the option the sitting earned. Only the debrief reaches
// storyChoose.
inline bool listeningStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,int quest,int clock,bool canLiberate,int hostSlot=-1) {
 auto& modal=runtime.listening;
 if(!modal.open() && modal.deferredAt==clock) return false;
 if(!modal.open()) modal.begin(listenChainStep(log)==0?ListenStage::Brief:ListenStage::Debrief);
 const auto outcome=modal.step(in,presence,clock,log,hostSlot);
 if(outcome==ListenOutcome::Started) { runtime.lastPending=-1; return true; }
 if(outcome==ListenOutcome::Resolved) {
  if(storyChoose(log,progress,quest,modal.option,clock,canLiberate)) {
   runtime.lastChoiceQuest=quest; runtime.lastChoiceOption=modal.option; runtime.lastChoicePlayer=hostSlot;
   modal.close(); runtime.lastPending=-1; return true;
  }
  return true;
 }
 if(outcome==ListenOutcome::Closed) { runtime.lastPending=-1; return false; }
 return true;
}
// Quest 7's branch is the batch: the brief starts it, the party works
// the cooker's valve and may take spoons to the engineers' panel or to
// Chef Geno, and the debrief resolves the option the batch earned. Only
// the debrief reaches storyChoose. Once chosen, marks[7] goes back to
// zero: after the choice it means "the cooker challenge was scrapped".
inline bool panelStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,int quest,int clock,bool canLiberate,int hostSlot=-1) {
 auto& modal=runtime.panel;
 if(!modal.open() && modal.deferredAt==clock) return false;
 if(!modal.open()) modal.begin(panelChainStep(log)==0?PanelStage::Brief:PanelStage::Debrief);
 const auto outcome=modal.step(in,presence,clock,log,hostSlot);
 if(outcome==PanelOutcome::Started) { runtime.lastPending=-1; return true; }
 if(outcome==PanelOutcome::Resolved) {
  if(storyChoose(log,progress,quest,modal.option,clock,canLiberate)) {
   log.marks[static_cast<std::size_t>(kPanelQuest)]=0;
   runtime.lastChoiceQuest=quest; runtime.lastChoiceOption=modal.option; runtime.lastChoicePlayer=hostSlot;
   modal.close(); runtime.lastPending=-1; return true;
  }
  return true;
 }
 if(outcome==PanelOutcome::Closed) { runtime.lastPending=-1; return false; }
 return true;
}
// Quest 19's branch is the meal: the brief starts it, the party keeps
// the friends' tea going and may bring June to the fourth chair, and the
// debrief resolves the option the meal earned. Only the debrief reaches
// storyChoose.
inline bool chairStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,int quest,int clock,bool canLiberate,int hostSlot=-1) {
 auto& modal=runtime.chair;
 if(!modal.open() && modal.deferredAt==clock) return false;
 if(!modal.open()) modal.begin(chairChainStep(log)==0?ChairStage::Brief:ChairStage::Debrief);
 const auto outcome=modal.step(in,presence,clock,log,hostSlot);
 if(outcome==ChairOutcome::Started) { runtime.lastPending=-1; return true; }
 if(outcome==ChairOutcome::Resolved) {
  if(storyChoose(log,progress,quest,modal.option,clock,canLiberate)) {
   runtime.lastChoiceQuest=quest; runtime.lastChoiceOption=modal.option; runtime.lastChoicePlayer=hostSlot;
   modal.close(); runtime.lastPending=-1; return true;
  }
  return true;
 }
 if(outcome==ChairOutcome::Closed) { runtime.lastPending=-1; return false; }
 return true;
}
// Quest 16's branch is the tasting run: the brief starts it, he reads
// his list at the two-top while the party carries his bowl between the
// heat lamp and the ice chest, and the debrief resolves the option the
// run earned. Only the debrief reaches storyChoose.
inline bool orderStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,int quest,int clock,bool canLiberate,int hostSlot=-1) {
 auto& modal=runtime.order;
 if(!modal.open() && modal.deferredAt==clock) return false;
 if(!modal.open()) modal.begin(orderChainStep(log)==0?OrderStage::Brief:OrderStage::Debrief);
 const auto outcome=modal.step(in,presence,clock,log,hostSlot);
 if(outcome==OrderOutcome::Started) { runtime.lastPending=-1; return true; }
 if(outcome==OrderOutcome::Resolved) {
  if(storyChoose(log,progress,quest,modal.option,clock,canLiberate)) {
   runtime.lastChoiceQuest=quest; runtime.lastChoiceOption=modal.option; runtime.lastChoicePlayer=hostSlot;
   modal.close(); runtime.lastPending=-1; return true;
  }
  return true;
 }
 if(outcome==OrderOutcome::Closed) { runtime.lastPending=-1; return false; }
 return true;
}
// Quest 14's branch is the sitting: the brief starts it, he remembers
// her at the small table by the front door while the party brings her
// things, and the debrief resolves the option the sitting earned. Only
// the debrief reaches storyChoose.
inline bool tableStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,int quest,int clock,bool canLiberate,int hostSlot=-1) {
 auto& modal=runtime.table;
 if(!modal.open() && modal.deferredAt==clock) return false;
 if(!modal.open()) modal.begin(tableChainStep(log)==0?TableStage::Brief:TableStage::Debrief);
 const auto outcome=modal.step(in,presence,clock,log,hostSlot);
 if(outcome==TableOutcome::Started) { runtime.lastPending=-1; return true; }
 if(outcome==TableOutcome::Resolved) {
  if(storyChoose(log,progress,quest,modal.option,clock,canLiberate)) {
   runtime.lastChoiceQuest=quest; runtime.lastChoiceOption=modal.option; runtime.lastChoicePlayer=hostSlot;
   modal.close(); runtime.lastPending=-1; return true;
  }
  return true;
 }
 if(outcome==TableOutcome::Closed) { runtime.lastPending=-1; return false; }
 return true;
}
// Quest 22's branch is the courier's trail: the brief starts it, the
// sightings are followed in the world in order, and the debrief
// resolves the option the trail earned. Only the debrief reaches
// storyChoose.
inline bool bowlStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,int quest,int clock,bool canLiberate,int hostSlot=-1) {
 auto& modal=runtime.bowl;
 if(!modal.open() && modal.deferredAt==clock) return false;
 if(!modal.open()) modal.begin(bowlFollowing(log)?BowlStage::Debrief:BowlStage::Brief);
 const auto outcome=modal.step(in,presence,clock,log,hostSlot);
 if(outcome==BowlOutcome::Started) { runtime.lastPending=-1; return true; }
 if(outcome==BowlOutcome::Resolved) {
  if(storyChoose(log,progress,quest,modal.option,clock,canLiberate)) {
   runtime.lastChoiceQuest=quest; runtime.lastChoiceOption=modal.option; runtime.lastChoicePlayer=hostSlot;
   modal.close(); runtime.lastPending=-1; return true;
  }
  return true;
 }
 if(outcome==BowlOutcome::Closed) { runtime.lastPending=-1; return false; }
 return true;
}
// Quest 6's branch is the debate modal: position, then the evidence that
// supports it. A sound argument earns the floor (debate_floor.h); the
// choice is recorded when the floor is held (Session::stepDebateFloor),
// and storyChoose still guards the reward against a second grant. A
// collapsed argument leaves the branch open and is not re-offered until
// the next visit; two collapses lose the debate here, without a floor.
inline bool debateStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,int quest,int clock,bool canLiberate,int hostSlot=-1) {
 auto& debate=runtime.debate;
 // A dismissed collapse is not re-offered until the next visit. While the
 // modal is open (including the collapse notice) the step still runs.
 if(!debate.open() && debate.closedAt==clock) return false;
 // The argument is made; the floor waits in the courtyard.
 if(!debate.open() && debateOnFloor(log)) { runtime.lastPending=-1; return false; }
 if(!debate.open()) debate.begin();
 const auto outcome=debate.step(in,presence,clock,hostSlot);
 if(outcome==DebateOutcome::Resolved && !debate.failedOut) {
  // A sound argument earns the floor instead of settling the debate:
  // the choice is recorded when the room has heard it.
  if(debate.position>=0 && debate.position<3 && storyAtBranch(quest,clock,log) && debateFloorLive(log)) {
   debateTakeFloor(log,debate.position);
   runtime.lastChoicePlayer=hostSlot>=0?hostSlot:debate.confirmSlot;
   debate.close(); runtime.lastPending=-1; return true;
  }
  return true;
 }
 if(outcome==DebateOutcome::Resolved) {
  if(storyChoose(log,progress,quest,debate.position,clock,canLiberate)) {
   // Governed: the host presented it. Ungoverned: attribute the slot
   // whose Confirm presented the evidence, like the generic path.
   runtime.lastChoiceQuest=quest; runtime.lastChoiceOption=debate.position; runtime.lastChoicePlayer=hostSlot>=0?hostSlot:debate.confirmSlot;
   debate.close(); runtime.lastPending=-1; return true;
  }
  return true; // choice failed at branch (should not happen): stay on the modal
 }
 if(outcome==DebateOutcome::Closed) { runtime.lastPending=-1; return false; }
 return true; // Open or Collapsed: the modal consumes the frame
}
// Host authority (Phase F): hostSlot>=0 names the slot whose confirm
// resolves a story choice; other slots may navigate but never resolve.
// hostSlot<0 is the legacy any-player rule. The resolving slot is
// recorded in runtime.lastChoicePlayer (attribution).
inline bool storyStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,int clock,StoryTrigger trigger,bool canLiberate,int minuteOfDay=480,int hostSlot=-1) {
 const int quest=storyPendingQuest(log,clock,trigger);
 if(quest<0) { runtime.lastPending=-1; runtime.marketWalkTicks=0; return false; }
 // F1: a Market branch deferred this visit stays deferred until the
 // next visit; the quest stays pending and re-opens then.
 if(trigger==StoryTrigger::Market && quest==runtime.marketDeferredQuest && clock==runtime.marketDeferredAt) return false;
 // The sit-in opens on Confirm at the ring, so walking never defers it.
 if(quest==kSitInQuest) return sitInStep(runtime,in,presence,log,progress,quest,clock,canLiberate,hostSlot);
 if(quest==kChairmanQuest) return chairmanStep(runtime,in,presence,log,progress,quest,clock,canLiberate,hostSlot);
 // D13: walking away from any Market branch, the modal chains
 // included, defers it for this visit. The chains close their modal
 // so the next visit re-opens at the chain step, as their own Not now
 // does; quest 13 also records its deferredAt, which the world view's
 // modal-open test reads.
 if(trigger==StoryTrigger::Market && marketLeaveStep(runtime,in,presence)) {
  if(quest==13) { runtime.lateNight.close(); runtime.lateNight.deferredAt=clock; }
  else if(quest==6) runtime.debate.close();
  else if(quest==15) { runtime.restaurant.close(); runtime.restaurant.deferredAt=clock; }
  else if(quest==23) { runtime.competition.close(); runtime.competition.deferredAt=clock; }
  runtime.marketDeferredQuest=quest; runtime.marketDeferredAt=clock; runtime.lastPending=-1;
  runtime.marketIdleTicks=0; runtime.marketOpenTicks=0; runtime.marketWalkTicks=0; runtime.marketWalkedAway=true;
  return false;
 }
 if(quest==6) return debateStep(runtime,in,presence,log,progress,quest,clock,canLiberate,hostSlot);
 if(quest==15) return restaurantStep(runtime,in,presence,log,progress,quest,clock,canLiberate,hostSlot);
 if(quest==23) return competitionStep(runtime,in,presence,log,progress,quest,clock,canLiberate,hostSlot);
 if(quest==kStormQuest) return stormStep(runtime,in,presence,log,progress,quest,clock,canLiberate,hostSlot);
 if(quest==kBrothQuest) return brothStep(runtime,in,presence,log,progress,quest,clock,canLiberate,hostSlot);
 if(quest==kEggQuest) return eggStep(runtime,in,presence,log,progress,quest,clock,canLiberate,hostSlot);
 if(quest==kRecipeQuest) return recipeStep(runtime,in,presence,log,progress,quest,clock,canLiberate,hostSlot);
 if(quest==kRainQuest) return rainStep(runtime,in,presence,log,progress,quest,clock,canLiberate,hostSlot);
 if(quest==kPanelQuest) return panelStep(runtime,in,presence,log,progress,quest,clock,canLiberate,hostSlot);
 if(quest==kChairQuest) return chairStep(runtime,in,presence,log,progress,quest,clock,canLiberate,hostSlot);
 if(quest==kOrderQuest) return orderStep(runtime,in,presence,log,progress,quest,clock,canLiberate,hostSlot);
 if(quest==kTableQuest) return tableStep(runtime,in,presence,log,progress,quest,clock,canLiberate,hostSlot);
 if(quest==kListeningQuest) return listeningStep(runtime,in,presence,log,progress,quest,clock,canLiberate,hostSlot);
 if(quest==kMedicinalQuest) return medicinalStep(runtime,in,presence,log,progress,quest,clock,canLiberate,hostSlot);
 if(quest==kNoodleQuest) return noodleStep(runtime,in,presence,log,progress,quest,clock,canLiberate,hostSlot);
 if(quest==kBowlQuest) return bowlStep(runtime,in,presence,log,progress,quest,clock,canLiberate,hostSlot);
 if(quest==kBrothCaseQuest) return brothCaseStep(runtime,in,presence,log,progress,quest,clock,canLiberate,hostSlot);
 if(quest==13) return lateNightStep(runtime,in,presence,log,progress,quest,clock,minuteOfDay,canLiberate,hostSlot,trigger==StoryTrigger::Market);
 if(runtime.lastPending!=quest) { runtime.selection=storyFirstSelectableOption(quest,canLiberate); runtime.requireRelease(); runtime.lastPending=quest; runtime.marketIdleTicks=0; runtime.marketOpenTicks=0; }
 bool confirm=false; int nav=0; int confirmer=-1; bool dodge=false;
 for(unsigned i=0;i<12;i++) {
  if((presence&(1u<<i))==0) continue;
  const auto& input=in[i];
  const bool down=input.connected && (input.interact || input.fire);
  const bool edge=down && !runtime.confirmHeld[i];
  if(edge && (hostSlot<0 || static_cast<int>(i)==hostSlot) && !confirm) { confirm=true; confirmer=static_cast<int>(i); }
  runtime.confirmHeld[i]=down;
  const float z=Arena::safe(input.z);
  const int direction=z<-.5f?-1:z>.5f?1:0;
  if(direction!=0 && !runtime.navHeld[i] && nav==0) nav=direction;
  runtime.navHeld[i]=std::abs(z)>.3f;
  // Dodge is a one-shot (the native frame clears it after one step), so
  // no held latch is needed: a true level here is a fresh Circle press.
  if(input.connected && input.dodge) dodge=true;
 }
 // Circle backs out of the branch (F4): do not consume the frame, so it
 // falls through to the counter, where Dodge closes it, or to the world,
 // where Dodge rolls. No choice is recorded, and the branch stays pending
 // for the next visit. No story branch may trap the player: the modal
 // quests all offer Not now, and the generic branch offers this exit.
 // Dodge wins over a same-tick Confirm: backing out is the safe,
 // non-destructive action, and a mash artifact must never resolve a
 // story choice by accident.
 if(dodge) return false;
 const int count=storyOptionCount(quest);
 // Nav skips locked options, so the cursor can never rest on one: the
 // opening cursor is already the first selectable option, and stepping
 // past a locked option lands on the next selectable one. (All-locked
 // cannot happen: only Liberation is locked anywhere in the table, so
 // the loop always finds a selectable option within one wrap.)
 if(nav!=0 && count>0) {
  int next=runtime.selection;
  for(int step=0;step<count;step++) { next=(next+nav+count)%count; if(!storyOptionLocked(quest,next,canLiberate)) break; }
  runtime.selection=next;
 }
 if(confirm && count>0) {
  if(storyChoose(log,progress,quest,runtime.selection,clock,canLiberate)) {
   runtime.lastChoiceQuest=quest; runtime.lastChoiceOption=runtime.selection; runtime.lastChoicePlayer=confirmer;
   runtime.selection=0; runtime.lastPending=-1; return true;
  }
  return true; // disabled option (needs a victory): consume the input, stay on the choice
 }
 // F1: a Market branch with no nav or Confirm progress for
 // kMarketStoryIdleLimit ticks defers to the next Market visit. The
 // Counter trigger path is unchanged: it never reaches this block.
 if(trigger==StoryTrigger::Market) {
  if(nav!=0) runtime.marketIdleTicks=0;
  else if(++runtime.marketIdleTicks>kMarketStoryIdleLimit) { runtime.marketDeferredQuest=quest; runtime.marketDeferredAt=clock; runtime.lastPending=-1; runtime.marketIdleTicks=0; runtime.marketOpenTicks=0; return false; }
  // Fix-round: absolute open-tick cap (see kMarketStoryOpenLimit). Nav
  // edges reset the idle counter above but never this one, so a trapped
  // player mashing the D-pad/stick still escapes within 60 s.
  if(++runtime.marketOpenTicks>kMarketStoryOpenLimit) { runtime.marketDeferredQuest=quest; runtime.marketDeferredAt=clock; runtime.lastPending=-1; runtime.marketIdleTicks=0; runtime.marketOpenTicks=0; return false; }
 }
 return true; // a choice is pending: the modal consumes the frame
}
}
