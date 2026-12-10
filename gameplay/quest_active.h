// Batch C (R2): the single active objective. The player-picked active
// quest is a layer on top of the pure campaign derivation: with no
// pick, every surface reads the campaign derivation byte-identically.
// The pick is transient Session state (two fields, never written to
// any save writer, invisible to replayStateHash); this header holds
// the pure derivation so it is host-testable without Session.
//
// Validation, evaluated on every read, in order: (1) the pick is in
// 0..23; (2) the picked quest lifecycle is Discovered (1) or Active
// (2), so completion (3) and undiscovered (0) invalidate without any
// completion hook; (3) the defeats count at set time still equals the
// live count, so any defeat invalidates without any defeat hook. No
// host-slot, map-owner, disconnect, or phase check lives here: phase
// handling (Recovery dormancy) lives in the caller, so the pick
// survives Recovery dormant and reactivates when the phase leaves
// Recovery. The pick stores no chooser, so disconnect can never clear
// it: the pick is party-wide display state.
//
// This header introduces no new target computation: resolution calls
// questStageView, questViewTarget, and resolveQuestTarget, and the
// direction clause is computed by Session::directionClause and passed
// in, never recomputed here. The effective map area follows the same
// precedence the map already uses (manual destination first); the
// pick supplies the default only when the manual destination is
// unset, the phase is not Recovery, and the target has an area, and
// an unvisited target area lands the map on the current area.
#pragma once
#include <string>
#include "quest_markers.h"
#include "quest_targets.h"
#include "quest_views.h"
namespace ramen {
// The transient pick, as stored in Session (two fields, never saved).
struct ActiveQuestPick { int quest{-1}; int defeatsSeen{0}; };
// The validated pick: the quest index, or -1 when the pick is absent
// or fails any validation rule. Re-derived on every read.
inline int validateActivePick(const ActiveQuestPick& pick,int defeats,const QuestDerivationInputs& in) {
 if(pick.quest<0 || pick.quest>=kQuestCount) return -1;
 const QuestStageView view=questStageView(pick.quest,in);
 if(view.lifecycle!=1 && view.lifecycle!=2) return -1;
 if(pick.defeatsSeen!=defeats) return -1;
 return pick.quest;
}
// One resolution of the picked quest: its stage view, its resolved
// target, and whether the target area is visited, all computed from
// the same resolver context, so the area and the visited verdict
// cannot disagree. Directed resolution names unvisited areas in the
// guidance line (matching the Recovery/NextSeal precedent); the map
// default resolves non-directed. Both read the same target.
struct ActiveQuestResolution {
 QuestStageView view;
 ResolvedTarget resolved;
 bool areaVisited;
};
inline ActiveQuestResolution resolveActiveQuest(int quest,const QuestDerivationInputs& in,const BossProgress* bosses,bool directed) {
 const QuestStageView view=questStageView(quest,in);
 if(view.record==nullptr) return {view,ResolvedTarget{},false};
 const QuestTargetContext ctx{&in.world,bosses,questTriggerArea(*view.record),directed};
 const ResolvedTarget resolved=resolveQuestTarget(questViewTarget(*view.record,view),ctx);
 return {view,resolved,targetAreaVisited(ctx,resolved.area)};
}
// The effective map destination with a pick in play. Manual first
// (unchanged precedence); then, when the pick is effective, the
// target area, except that an unvisited target area lands on the
// current area (first-hop text only, the map never names the
// unvisited area) and a target without an area falls back to the
// campaign area. When the pick is not effective (no valid pick, or
// Recovery dormancy), the campaign area is the default, exactly as
// today. pickEffective already folds validation and the Recovery
// check; this function never re-derives either.
inline AreaId activeEffectiveMapDestination(AreaId manualDestination,bool pickEffective,AreaId targetArea,bool targetVisited,AreaId currentArea,AreaId campaignArea) {
 // Corrupt areas fail closed at every precedence level: an invalid
 // manual destination is ignored, an invalid target or current area
 // falls to the campaign area, and an invalid campaign area is no
 // destination at all.
 const auto valid=[](AreaId a){ return static_cast<int>(a)>=0 && static_cast<int>(a)<kWorldAreas; };
 if(valid(manualDestination)) return manualDestination;
 if(!pickEffective || !valid(targetArea)) return valid(campaignArea)?campaignArea:AreaId::Count;
 if(!targetVisited) return valid(currentArea)?currentArea:(valid(campaignArea)?campaignArea:AreaId::Count);
 return targetArea;
}
// The quest line: title, current objective with {target} filled from
// the resolved target, and the direction clause supplied by the
// caller (Session::directionClause, never called with a Count area:
// from the Technocopia interiors it would emit an exit clause for no
// destination). The objective sentence keeps its own ending; a
// missing ending is added, so the clause never glues onto prose.
inline std::string composeActiveQuestLine(const char* title,const std::string& objective,const std::string& directionClauseText) {
 std::string line="Next: ";
 if(title!=nullptr) line+=title;
 line+=".";
 if(!objective.empty()) {
  line+=" "+objective;
  const char last=objective.back();
  if(last!='.' && last!='!' && last!='?') line+=".";
 }
 if(!directionClauseText.empty()) line+=" "+directionClauseText;
 return line;
}
inline std::string activeQuestLine(const QuestRecord& rec,const QuestStageView& view,const ResolvedTarget& resolved,const std::string& directionClauseText) {
 return composeActiveQuestLine(rec.title,questObjectiveText(rec,view,resolved),directionClauseText);
}
} // namespace ramen
