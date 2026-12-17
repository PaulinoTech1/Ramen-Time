#pragma once
// Story events under way (guidance fix, 2026-12-17).
//
// Twelve story quests turn their branch into an event: the counter
// brief is taken, then the party does something in the world (sits on
// a bench, follows a bowl, waits for rain, collects samples), and only
// the debrief after it settles the choice. While that event waits, the
// QuestLog still reads "at the branch, unchosen", so every objective
// line (story guide, map marker, journal) said "A choice is waiting."
// and sent a player back to a counter that had nothing new for them.
//
// storyEventUnderway names that window: brief taken, the event not yet
// done. The objective then says the player's part comes first. It
// reads only each quest's own marks accessor; no new marks bit.
#include "debate_floor.h"
#include "fourth_chair.h"
#include "impossible_order.h"
#include "listening_bowl.h"
#include "medicinal_trial.h"
#include "noodle_samples.h"
#include "pressure_panel.h"
#include "quests.h"
#include "rain_survey.h"
#include "recipe_trail.h"
#include "stolen_broth_case.h"
#include "unclaimed_bowl.h"
#include "unfinished_table.h"
namespace ramen {
inline bool storyEventUnderway(int quest,const QuestLog& log) {
 if(quest<0 || quest>=kQuestCount) return false;
 const auto q=static_cast<std::size_t>(quest);
 if(log.stages[q]!=2 || log.choices[q]!=0) return false;
 switch(quest) {
  case kRainQuest: return rainSurveying(log);
  case kNoodleQuest: return noodleCollecting(log);
  case kDebateQuest: return debateOnFloor(log);
  case kPanelQuest: return panelRunning(log);
  case kBrothCaseQuest: return brothCaseInvestigating(log);
  case kMedicinalQuest: return trialRunning(log);
  case kListeningQuest: return listenSitting(log);
  case kTableQuest: return tableSitting(log);
  case kOrderQuest: return orderSitting(log);
  case kChairQuest: return chairSitting(log);
  case kRecipeQuest: return recipeSearching(log);
  case kBowlQuest: return bowlFollowing(log);
  default: return false;
 }
}
// The clause an objective ends with while its event waits.
inline constexpr const char* kStoryEventUnderwayClause=" Your part comes first; the choice waits until it is done.";
}
