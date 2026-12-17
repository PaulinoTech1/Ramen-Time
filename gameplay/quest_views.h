// R1 step M2 (Option A): driver mirrors, fine-stage derivation, and the
// single stage view accessor. No save format change: mirrors write only
// QuestLog.stages through the existing discover/activate writers, and
// derivation reads only persisted records, so no save writer, loader,
// version, JNI stride, or replay hash moves.
//
// Mirrors (design section 4.2 step M2, extended by D9-5): quests 1, 2,
// and 3 follow the quest 0 pattern in Session::openCounter: they
// DISCOVER, ACTIVATE, and COMPLETE. Completion carries Boss's ending
// codes (Q1 Happy=1, Q2 Ambiguous=3, Q3 Romantic=5), each within the
// record's allowed endings; Q2 grants achievement 6 (Quiet Kindness)
// and Q3 grants achievement 1 (Warmth for Two) before completing,
// matching their record rewards (QuestReward{-1,6,...} / {-1,1,...}).
// Q1 carries kNoReward, so no achievement is granted for it. A fully
// advanced driver therefore leaves its quest Complete (3) with the
// ruled ending, which the validator accepts.
//
// Mirrors are forward-only (discover/activate/complete refuse
// regressions), like quest 0. A torn bundle with an advanced driver
// and a stale log heals upward on the next sync, discover -> activate
// -> complete in one call; a stale-high log (stages ahead of the
// driver, possible only when a newer RTQUEST loads beside an older
// driver record) is left alone, because downgrading stages without
// clearing endings could produce a log the loader rejects. The single
// writer rule holds: in production only these functions write stages
// 1..3.
//
// Derivation (design section 5A, rules A1-A5 and A7): deriveFineStage
// is a pure function over persisted inputs only. It never reads
// transient runtime state (StoryQuestRuntime, deferredAt, closedAt,
// selection, lastPending). Rule A6 (campaign records) is phase 2 / M7
// and is NOT implemented here. Loadout ownership is an H4-only input
// and derivation never reads it; H4 (derivePressureChallengePending)
// is untouched.
//
// Fine stage indexing is 0 based within each quest's stage range in
// kQuestStages, using the M1 as-built counts (quest 0 = 4 stages,
// quest 1 = 6, quest 2 = 3, quest 3 = 12). Native driver values that
// run past the last rendered stage (Narrative stage 6, Fortune page 3,
// winter arc stage 6) map to the terminal fine stage: completion is
// the lifecycle stage, not a fine stage.
#pragma once
#include <algorithm>
#include <string>
#include "fortune.h"
#include "hospital.h"
#include "narrative.h"
#include "quest_records.h"
#include "story_event_step.h"
#include "story_quests.h"
#include "winter_romance.h"
#include "world.h"
namespace ramen {
// --- Driver mirrors: quest 1 from Narrative, quest 2 from Fortune,
// quest 3 from WinterRomance. Each writes only its own QuestLog stage,
// only forward, to Discovered (1), Active (2), or Complete (3) with
// the D9-5 ending code. ---
inline void mirrorRightRamenQuest(QuestLog& log,const Narrative& narrative) {
 if(narrative.visits>0 || narrative.stage>0) log.discover(1);
 if(narrative.stage>0) log.activate(1);
 if(narrative.complete()) log.complete(1,1); // D9-5: Happy, no achievement (kNoReward)
}
inline void mirrorSoftSoulQuest(QuestLog& log,const FortuneEncounter& fortune) {
 if(fortune.page>=1) log.discover(2);
 if(fortune.page>=2) log.activate(2);
 if(fortune.complete()) { log.unlockAchievement(6); log.complete(2,3); } // D9-5: Ambiguous + Quiet Kindness
}
inline void mirrorWinterQuest(QuestLog& log,const WinterRomance& winter) {
 if(winter.progress.visits>0 || winter.progress.stage>0) log.discover(3);
 if(winter.progress.stage>0) log.activate(3);
 if(winter.progress.complete()) { log.unlockAchievement(1); log.complete(3,5); } // D9-5: Romantic + Warmth for Two; Year Two continues after Q3 completes (Q0 precedent)
}
inline void mirrorHandBuiltQuests(QuestLog& log,const Narrative& narrative,const FortuneEncounter& fortune,const WinterRomance& winter) {
 mirrorRightRamenQuest(log,narrative);
 mirrorSoftSoulQuest(log,fortune);
 mirrorWinterQuest(log,winter);
}
// --- Derivation inputs: the persisted records rules A1-A5 read. ---
// DistrictWorld contributes visits/visited only; the derivation never
// reads walker positions, area, or any other world field. Campaign
// inputs (BossProgress, DomainState, CampaignProgress, Convergence,
// MissRamenInterior, WorldClock) arrive with rule A6 in M7.
struct QuestDerivationInputs {
 const QuestLog& log;
 const Narrative& narrative;
 const HospitalVisitor& hospital;
 const FortuneEncounter& fortune;
 const WinterRomance& winter;
 const DistrictWorld& world;
};
struct FineStageResult {
 int fine;
 const QuestStageDef* def;
 bool branchPending;
 bool resultAvailable;
};
struct QuestStageView {
 int quest;
 int lifecycle;
 int fine;
 const QuestRecord* record;
 const QuestStageDef* stage;
 bool branchPending;
 bool resultAvailable;
 // The branch is taken as an event that still waits in the world
 // (story_event_step.h). Only ever true with branchPending.
 bool eventUnderway{false};
};
inline int questClockForRecord(const QuestRecord& rec,const QuestDerivationInputs& in) {
 switch(rec.clockKind) {
  case QuestClock::CounterVisits: return in.narrative.visits;
  case QuestClock::MarketVisits: return in.world.visits[static_cast<std::size_t>(AreaId::Market)];
  default: return 0;
 }
}
// Rule A5: hand-built fine stage from the native driver stage.
inline int handBuiltFineStage(int quest,const QuestRecord& rec,const QuestDerivationInputs& in) {
 const int terminal=rec.stageCount-1;
 switch(quest) {
  case 0: return std::clamp(static_cast<int>(in.hospital.stage),0,terminal);
  case 1: return std::clamp(in.narrative.stage,0,terminal);
  case 2: return std::clamp(in.fortune.page,0,terminal);
  case 3: {
   if(in.winter.progress.complete()) return std::clamp(6+in.winter.continuation.stage,6,terminal);
   return std::clamp(in.winter.progress.stage,0,5);
  }
  default: return 0;
 }
}
// Rule A3: chain quests 13, 15, 23. The chain step comes from the
// existing marks accessors only; no new meaning is assigned to any
// marks bit, and the solid bowl (15) and praise (23) flags do not move
// the fine stage. Step 0 is the entry stage, step 1 is the
// intermediate chain stage, and the final step (2 or more, the
// accessor mask allows 3) with no choice yet is the branch stage.
// Note the deliberate split from storyAtBranch: for these quests that
// predicate means "chain modal pending" and holds at every step while
// active, while branchPending here means "the fine stage IS the branch
// stage", which holds only at the final step.
inline int chainFineStage(int quest,const QuestRecord& rec,const QuestDerivationInputs& in,bool& branchPending) {
 const int branch=rec.dialogueHooks.branchStage;
 const int step=quest==13?lateNightChainStep(in.log):quest==15?restaurantChainStep(in.log):competitionChainStep(in.log);
 const bool unchosen=in.log.choices[static_cast<std::size_t>(quest)]==0;
 if(step>=2) {
  branchPending=unchosen;
  return branch;
 }
 branchPending=false;
 return std::clamp(step,0,std::max(0,branch-1));
}
// Rules A2/A4: visit-gated story quests. The clock is the record's
// clock (CounterVisits from Narrative.visits, MarketVisits from the
// Market visit count). At or past the branch clock the fine stage is
// the branch stage; otherwise it is the most recent reached beat (the
// last Visit stage whose threshold the clock has reached), or stage 0
// when no beat is reached. Quest 6 (debate) and quest 4 (rain) follow
// this rule: the debate modal's transient position and the rain tally
// are not derivation inputs.
inline int visitGatedFineStage(int quest,const QuestRecord& rec,const QuestDerivationInputs& in,bool& branchPending) {
 branchPending=false;
 if(storyAtBranch(quest,questClockForRecord(rec,in),in.log)) {
  branchPending=true;
  return rec.dialogueHooks.branchStage;
 }
 const int clock=questClockForRecord(rec,in);
 int fine=0;
 for(int s=0;s<rec.stageCount;s++) {
  const auto& stage=kQuestStages[static_cast<std::size_t>(rec.stageOffset+s)];
  if(stage.advanceKind==StageAdvance::Visit && stage.advanceParam<=clock) fine=s;
 }
 return fine;
}
inline FineStageResult deriveFineStage(int quest,const QuestDerivationInputs& in) {
 const QuestRecord* rec=questRecord(quest);
 if(rec==nullptr) return {-1,nullptr,false,false};
 const int lifecycle=static_cast<int>(in.log.stages[static_cast<std::size_t>(quest)]);
 const int terminal=rec->stageCount-1;
 // Rule A1: the lifecycle gate. Undiscovered and discovered quests
 // show the first stage; completed quests show the terminal stage.
 if(lifecycle==0 || lifecycle==1) return {0,questStage(*rec,0),false,false};
 if(lifecycle==3) {
  bool resultAvailable=true;
  if(rec->kind==QuestKind::Story) {
   const int choice=static_cast<int>(in.log.choices[static_cast<std::size_t>(quest)]);
   const int branch=rec->dialogueHooks.branchStage;
   const QuestStageDef* branchDef=branch>=0?questStage(*rec,branch):nullptr;
   const int options=branchDef!=nullptr?branchDef->optionCount:0;
   resultAvailable=choice>=1 && choice<=options;
  }
  return {terminal,questStage(*rec,terminal),false,resultAvailable};
 }
 if(lifecycle!=2) return {0,questStage(*rec,0),false,false}; // unreachable post-load; total fallback
 bool branchPending=false;
 int fine=0;
 if(rec->kind==QuestKind::HandBuilt) {
  fine=handBuiltFineStage(quest,*rec,in);
 } else if(quest==13 || quest==15 || quest==23) {
  fine=chainFineStage(quest,*rec,in,branchPending);
 } else {
  fine=visitGatedFineStage(quest,*rec,in,branchPending);
 }
 fine=std::clamp(fine,0,terminal);
 return {fine,questStage(*rec,fine),branchPending,false};
}
// The single stage view accessor: lifecycle stage, fine stage, and
// current stage definition together. Surfaces read stage state
// through this function, never through the QuestLog arrays directly.
// Out-of-range quests yield a null view (lifecycle -1, fine -1).
inline QuestStageView questStageView(int quest,const QuestDerivationInputs& in) {
 const QuestRecord* rec=questRecord(quest);
 if(rec==nullptr) return {quest,-1,-1,nullptr,nullptr,false,false};
 const FineStageResult derived=deriveFineStage(quest,in);
 return {quest,static_cast<int>(in.log.stages[static_cast<std::size_t>(quest)]),derived.fine,rec,derived.def,derived.branchPending,derived.resultAvailable,derived.branchPending && storyEventUnderway(quest,in.log)};
}
// The target a view points at: the current stage's target when the
// stage overrides one, else the record default target. Single home
// for both consumers (the journal in pause_menu.h and the markers in
// quest_markers.h); all shipped stage targets are None, so every
// entry uses its default target today, and the rule is implemented,
// not assumed.
inline QuestTarget questViewTarget(const QuestRecord& rec,const QuestStageView& view) {
 if(view.stage!=nullptr && view.stage->target.kind!=TargetKind::None) return view.stage->target;
 return rec.defaultTarget;
}
// The area a quest's trigger lives in. Counter and Market quests
// resolve at the Market; every other trigger carries no area, so a
// legacy target under it resolves with no place.
inline AreaId questTriggerArea(const QuestRecord& rec) {
 if(rec.trigger==QuestTrigger::Counter || rec.trigger==QuestTrigger::Market) return AreaId::Market;
 return AreaId::Count;
}
// Stage-gated roster dialogue nudges (design 2.6, pattern P15):
// the first nudge line for this NPC across all discovered quests,
// in registry order, at each quest's current fine stage. The
// quest-stage check lives here: undiscovered quests cannot nudge,
// because a line naming a quest the player has not discovered
// would leak it. With zero entries this always returns null, so
// roster talk is unchanged. Session appends a returned line after
// the person's own rotating line. The conversation stays theirs;
// the quest is one encouragement, and rotation is consumed.
// A quest nudge rides after the person's own line. Empty nudge
// leaves the talk unchanged.
inline void appendQuestNudge(std::string& talk,std::string_view nudge) {
 if(nudge.empty()) return;
 if(!talk.empty() && talk.back()!='\n') talk.push_back('\n');
 talk.append(nudge);
}
inline const char* questDialogueOverrideForNpc(NpcId npc,const QuestDerivationInputs& in) {
 for(int q=0;q<kQuestCount;q++) {
  const QuestStageView view=questStageView(q,in);
  if(view.record==nullptr || view.lifecycle<1) continue;
  if(const char* line=questDialogueOverride(npc,q,view.fine)) return line;
 }
 return nullptr;
}
// Rule A7: the transient active-quest default. First quest in registry
// order at lifecycle Active (2); else the campaign objective when one
// is live (no campaign record index exists until M7, so the fallback
// is reported as campaign=true with quest -1); else none. Transient
// only: the caller never persists this value. The campaign flag comes
// from the existing objective derivation (Session::objectiveState),
// never from a second derivation here.
struct ActiveQuestDefault {
 int quest;
 bool campaign;
};
inline ActiveQuestDefault defaultActiveQuest(const QuestLog& log,bool campaignObjectiveAvailable) {
 for(int q=0;q<kQuestCount;q++) if(log.stages[static_cast<std::size_t>(q)]==2) return {q,false};
 if(campaignObjectiveAvailable) return {-1,true};
 return {-1,false};
}
} // namespace ramen
