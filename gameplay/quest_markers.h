// Quest markers and the story-quest guidance line (R1 data model,
// step M4 Change 2, Option A). Both surfaces read the quest record
// table plus the single stage view accessor, and every name, place,
// and marker shape comes from the target resolver. No surface here
// reads a naming table, a district string, or a boss record for
// display: gating lives in the resolver, and these helpers only
// decide whether a resolved target earns a line.
//
// The story line (design 3.3): when the party stands in a story
// quest's trigger area and the quest is at its branch or has a
// current beat, the guide shows ONE line naming the quest and its
// current stage objective. "Current beat" is the Option A reading
// of the design's "unviewed beat": no seen ledger persists (design
// L1), so a beat counts when it is the current fine stage and its
// clock threshold has been reached, the same recap semantics the
// journal uses (rule A2). The first due quest in registry order
// wins; the line never appears twice.
//
// Quest markers (design 3.2): each active quest with a resolvable,
// discovered target contributes one marker. Markers for targets in
// unvisited areas are suppressed, not question-marked. Every marker
// names the quest and its current objective, shape plus text, never
// hue alone, reusing the resolver marker vocabulary. All R1 markers
// share one small shape class: no emphasis or pinning
// differentiation, which R2 decides. Markers are additive: the map
// places them under their areas and the boss lines are untouched.
//
// No save, JNI, combat, canon, or mission change: both helpers are
// pure display derivation over persisted state.
#pragma once
#include <string>
#include <vector>
#include "quest_targets.h"
#include "quest_views.h"
#include "world_map.h"
namespace ramen {
// questViewTarget and questTriggerArea live in quest_views.h (their
// single home); both consumers include it.
// The current stage objective with {target} filled from the resolved
// target name. The stage objectiveText wins when present, else the
// record objectiveTemplate. The name only fills the placeholder:
// the template grammar expects a subject ("The mathematician
// predicts rain"), and the place rides the marker's area section or
// the guide's location, never inside the sentence.
inline std::string questObjectiveText(const QuestRecord& rec,const QuestStageView& view,const ResolvedTarget& resolved) {
 const char* tmpl=nullptr;
 if(view.stage!=nullptr && view.stage->objectiveText!=nullptr && view.stage->objectiveText[0]!=0) tmpl=view.stage->objectiveText;
 else tmpl=rec.objectiveTemplate;
 if(tmpl==nullptr || *tmpl==0) return "";
 std::string out=tmpl;
 const std::string key="{target}";
 std::size_t pos=0;
 while((pos=out.find(key,pos))!=std::string::npos) { out.replace(pos,key.size(),resolved.name); pos+=resolved.name.size(); }
 // Quest depth pass 2: a waiting branch choice is not an ordinary
 // beat. The objective names it wherever the objective rides (guide
 // line, map marker, active-quest line), so the player knows a
 // decision, not another visit, is what the quest waits on.
 // While the branch is an event still waiting in the world, the
 // counter has nothing new: the player's part comes first.
 if(view.branchPending) {
  if(!out.empty() && out.back()!='.' && out.back()!='!' && out.back()!='?') out+=".";
  out+=view.eventUnderway?kStoryEventUnderwayClause:" A choice is waiting.";
 }
 return out;
}
// Teach batch (H-FH-2, M7(c)): the shared next-step pointer for the
// hand-built arc quests 0-3. One helper serves the counter view
// (Session::counterQuestHandoffText) and the journal
// (questJournalEntryText in pause_menu.h), so the two views cannot
// drift apart: the returned line is "<title>: <objective>" in both.
// Terminal guards keep completed quests pointer-free (q0 hospital
// Changed/Epilogue, q1 Narrative complete, q2 Fortune complete, q3
// Winter first arc complete). Fallback: when the target does not
// resolve or is gated, the stage objective text renders with an empty
// place (no invented name, never "???"): the {target} substitution
// yields a gap where the place stood, trimmed and collapsed here.
// Story quests 4-23 are out of this mechanism (the journal-to-map
// bridge covers them).
inline std::string questNextStepLine(int quest,const QuestDerivationInputs& in,const BossProgress* bosses) {
 if(quest<0 || quest>3) return "";
 const QuestStageView view=questStageView(quest,in);
 if(view.record==nullptr || view.lifecycle!=2) return "";
 if(quest==0 && (in.hospital.stage==HospitalStage::Changed || in.hospital.stage==HospitalStage::Epilogue)) return "";
 if(quest==1 && in.narrative.complete()) return "";
 if(quest==2 && in.fortune.complete()) return "";
 if(quest==3 && in.winter.progress.complete()) return "";
 const QuestTargetContext ctx{&in.world,bosses,questTriggerArea(*view.record),false};
 const ResolvedTarget resolved=resolveQuestTarget(questViewTarget(*view.record,view),ctx);
 std::string objective;
 if(resolved.resolved && !resolved.gated) {
  objective=questObjectiveText(*view.record,view,resolved);
 } else {
  const ResolvedTarget empty{};
  objective=questObjectiveText(*view.record,view,empty);
  std::string cleaned;
  bool lastSpace=true;
  for(char c:objective) {
   if(c==' ') { if(!lastSpace) cleaned+=' '; lastSpace=true; }
   else { cleaned+=c; lastSpace=false; }
  }
  if(!cleaned.empty() && cleaned.back()==' ') cleaned.pop_back();
  objective=cleaned;
 }
 if(objective.empty()) return "";
 return std::string(view.record->title)+": "+objective;
}
// Whether the story-quest guidance line is due for one quest:
// a story quest, active, the party standing in its trigger area,
// and the quest at its branch (the view's branchPending) or with a
// current beat (the fine stage is a Visit stage whose threshold the
// clock has reached). Hand-built quests never qualify: the design
// names story quests only.
inline bool storyQuestLineDue(const QuestRecord& rec,const QuestStageView& view,int clock,AreaId currentArea) {
 if(rec.kind!=QuestKind::Story) return false;
 if(view.lifecycle!=2) return false;
 const AreaId trigger=questTriggerArea(rec);
 if(trigger==AreaId::Count || currentArea!=trigger) return false;
 if(view.branchPending) return true;
 if(view.stage!=nullptr && view.stage->advanceKind==StageAdvance::Visit && view.stage->advanceParam<=clock) return true;
 return false;
}
// The story-quest guidance line, or "" when no story quest is due.
// The target resolves with standard (not directed) gating, and a
// gated or unresolved target skips the quest: the line never names
// a suppressed place. The objective is the current stage objective
// resolved from the record, identical in shape at a branch and at a
// beat: the branch choice itself is the modal's content, not the
// guide's.
inline std::string storyQuestGuidanceLine(const QuestDerivationInputs& in,const BossProgress* bosses,AreaId currentArea) {
 for(int q=0;q<kQuestCount;q++) {
  const QuestStageView view=questStageView(q,in);
  if(view.record==nullptr) continue;
  if(!storyQuestLineDue(*view.record,view,questClockForRecord(*view.record,in),currentArea)) continue;
  const QuestTargetContext ctx{&in.world,bosses,questTriggerArea(*view.record),false};
  const ResolvedTarget resolved=resolveQuestTarget(questViewTarget(*view.record,view),ctx);
  if(!resolved.resolved || resolved.gated) continue;
  const std::string objective=questObjectiveText(*view.record,view,resolved);
  if(objective.empty()) continue;
  return std::string("Story quest: ")+view.record->title+". "+objective;
 }
 return "";
}
// Marker eligibility: active, resolvable, discovered. A gated
// resolution (an undiscovered boss, an unvisited area, a scrubbed
// name) suppresses the marker entirely, and a target with no area
// has no place on the map. areaVisited is the resolver's own visit
// predicate, evaluated by the caller over the resolved area.
inline bool questMarkerEligible(const QuestStageView& view,const ResolvedTarget& resolved,bool areaVisited) {
 if(view.lifecycle!=2) return false;
 if(!resolved.resolved || resolved.gated) return false;
 if(resolved.area==AreaId::Count || !areaVisited) return false;
 return true;
}
// One marker line, shape plus text, never hue alone. The shape is
// the resolver's marker vocabulary; the text names the quest and
// its current objective. "" when the objective is empty: no marker
// without a referent. The map adds the indent when it places the
// line under its area.
inline std::string questMarkerText(const QuestRecord& rec,const QuestStageView& view,const ResolvedTarget& resolved) {
 if(rec.title==nullptr || *rec.title==0) return ""; // corrupt record: no marker without a name
 const std::string objective=questObjectiveText(rec,view,resolved);
 if(objective.empty()) return "";
 std::string line=std::string(resolved.marker)+" "+rec.title+": "+objective;
 // Quest depth 4: questObjectiveText already appends the waiting
 // choice clause; appending it here said it twice on every marker.
 return line;
}
// All quest markers for the map, in registry order. Each active
// quest contributes at most one marker, positioned by its resolved
// target area. Batch C (R2): when activeQuest names a marker quest,
// that marker line gains a " [ACTIVE]" suffix (text emphasis, no new
// shape, no color); the default -1 keeps no-pick output
// byte-identical. The caller passes the validated pick; a pick that
// names a quest with no marker (discovered, gated, unvisited, or
// no-area) changes nothing.
inline std::vector<MapQuestMarker> questMapMarkers(const QuestDerivationInputs& in,const BossProgress* bosses,int activeQuest=-1,AreaId recoveryArea=AreaId::Count,const std::string& recoveryObjective="") {
 std::vector<MapQuestMarker> markers;
 // Intuitiveness (F1): the Recovery campaign marker, derived by
 // Session::objectiveState/recoveryObjectiveShort and passed in.
 // Same eligibility as quest markers: a marker for an unvisited
 // area is suppressed (the map destination already plots the
 // errand); defaults keep existing callers byte-identical.
 if(recoveryArea!=AreaId::Count && !recoveryObjective.empty()) {
  const QuestTargetContext recoveryCtx{&in.world,bosses,AreaId::Count,false};
  if(targetAreaVisited(recoveryCtx,recoveryArea)) markers.push_back(MapQuestMarker{recoveryArea,"* The errand: "+recoveryObjective});
 }
 for(int q=0;q<kQuestCount;q++) {
  const QuestStageView view=questStageView(q,in);
  if(view.record==nullptr || view.lifecycle!=2) continue;
  const QuestTargetContext ctx{&in.world,bosses,questTriggerArea(*view.record),false};
  const ResolvedTarget resolved=resolveQuestTarget(questViewTarget(*view.record,view),ctx);
  if(!questMarkerEligible(view,resolved,targetAreaVisited(ctx,resolved.area))) continue;
  const std::string text=questMarkerText(*view.record,view,resolved);
  if(text.empty()) continue;
  markers.push_back(MapQuestMarker{resolved.area,q==activeQuest?text+" [ACTIVE]":text});
 }
 return markers;
}
} // namespace ramen
