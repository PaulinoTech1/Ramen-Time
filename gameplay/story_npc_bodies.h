#pragma once
#include <array>
#include <string>
#include "story_quests.h"
#include "world.h"
namespace ramen {
// STORY-QUEST NPC WORLD BODIES, mandatory-spine subset (Boss
// 2026-12-15 02:49 EST: YES, subset first). The 20 story quests
// (4..23, gameplay/quest_records.h) name their givers as legacy
// string targets (table 4): people who exist only as counter text.
// This header gives the first four in kStoryQuestOrder, the
// earliest Counter spine (quest 7 beat visit 1, quests 6 and 4
// visit 4, quest 5 visit 7), a standing body in the Market hall at
// a counter-adjacent table, so the player can find the person the
// counter text is about. 4 of 20; the other 16 stay counter text
// until a later pass. The earlier Market quests need no body here:
// quest 12 already has the Chairman cat and the regulars' crate,
// quest 21 the protesters' ring, and quest 13 is a clock-gated
// shop, not a person.
//
// Like Professor Anselm Crowe (crazy_npc_monologue.h), a body is
// deliberately NOT a roster NPC (no NpcId, no memory record, no
// save state) and NOT a walk-up speaker (the 38-speaker tables and
// their pinned counts are untouched): a transient talk spot,
// repeatable, player-initiated, never forced. The bodies stand in
// the Market whether or not their quest has started; they are
// people in the hall first. Talking derives its line from the
// existing story engine state (QuestLog lifecycle plus the counter
// clock) and mutates nothing: it never advances the clock, never
// discovers or activates the quest, never chooses a branch, and
// grants nothing. Beats still land at the counter on their visit,
// the branch choice stays in the counter modal, and the result
// still reads at the counter. The body is a face and a status
// recap, never a second trigger.
struct StoryNpcBody {
 int quest;
 const char* displayName; // prompt form: "talk to the engineers"
 float x, z;
 const char* ambient; // before the first beat: in character, no quest claim
 const char* closing; // after completion
};
// Placement: counter-adjacent tables on the hall's north side,
// south of the counter seats (z=-7.78) and the counter AABB
// (|x|<2.95 at z<-8.38), clear by more than the 2.0 talk radius
// of every Market roster NPC (Mara 0,-2; Okafor 3,-2; Abernathy
// -4,2; Silas 5,0; Geno -3,4), Vera the walk-up (6,-3), the
// Golden rematch (-5,-2), the sit-in ring (-0.5,-5.6), the
// sparring mat (-4.6,-3.6), the ajitama booth (4.6,-3.6), the
// cook (0,-3.3), the story customer (4.1,-2.8), the regular
// (5,2), and every gate, so a Confirm press at a body talks to
// that body and nothing else claims it first (pinned in the test
// against live positions). Bodies are also more than 2.0 from
// each other; nearest body wins where talk discs overlap.
inline constexpr std::array<StoryNpcBody,4> kStoryNpcBodies{{
 {7,"the engineers",-4.9f,-6.3f,
  "\"We are optimizing lunch. The spreadsheet says the bowl is perfect. Nobody has checked with the bowl.\"",
  "\"We taste first now. The spreadsheet has a new column, and it is winning.\""},
 {6,"the debate teams",4.9f,-6.3f,
  "\"We are rehearsing an argument about eggs. All three sides. The chicken has not sent a representative.\"",
  "\"The debate is settled, or at least adjourned. The diagram of the chicken stays. It earned its place.\""},
 {4,"the mathematician",-2.6f,-5.2f,
  "\"Rain tomorrow. My model is very confident. My model is always very confident.\"",
  "\"I check the base rate now. The notebook is thinner and the forecasts are better.\""},
 {5,"the student",2.6f,-5.2f,
  "\"Forty categories of noodle, and every bowl here fits at least three. I am not eating until the taxonomy behaves.\"",
  "\"The taxonomy is done, or done enough. The map is not the meal, so I ordered the meal.\""},
}};
inline constexpr int kStoryNpcBodyCount=static_cast<int>(kStoryNpcBodies.size());
// Nearest body within talk radius 2 in the Market, or -1. Pure.
inline int nearestStoryNpcBody(AreaId area,float x,float z) {
 if(area!=AreaId::Market) return -1;
 int best=-1; float bestD=4.f;
 for(int i=0;i<kStoryNpcBodyCount;i++) {
  const auto& body=kStoryNpcBodies[static_cast<std::size_t>(i)];
  const float dx=x-body.x,dz=z-body.z,d=dx*dx+dz*dz;
  if(d<=bestD) { bestD=d; best=i; }
 }
 return best;
}
inline bool nearStoryNpcBody(AreaId area,float x,float z) {
 return nearestStoryNpcBody(area,x,z)>=0;
}
// The talk line for one body, derived from story engine state at
// the counter clock. Read-only: takes the log by const reference
// and returns text; the caller shows it on the transient banner
// exactly like roster talk. The person speaks first. A live quest
// adds one short encouragement toward the counter; it never
// replaces the line, and the body never opens the modal.
// States:
//  - undiscovered, discovered-not-active, or active before the
//    first beat: the ambient line alone.
//  - active, beats in progress or branch pending: ambient, then
//    one encouragement naming the quest and the counter.
//  - complete: the closing line; on the result visit, a pointer
//    to the result waiting at the counter.
inline std::string storyNpcBodyTalkText(int bodyIndex,const QuestLog& log,int clock) {
 if(bodyIndex<0 || bodyIndex>=kStoryNpcBodyCount) return "";
 const auto& body=kStoryNpcBodies[static_cast<std::size_t>(bodyIndex)];
 const QuestRecord* rec=questRecord(body.quest);
 const std::string title=rec!=nullptr && rec->title!=nullptr?rec->title:"";
 const std::string speaker=rec!=nullptr && rec->defaultTarget.key!=nullptr?rec->defaultTarget.key:body.displayName;
 const StoryQuestState st=storyQuestState(log,body.quest,clock);
 if(st.lifecycle==3) {
  std::string out="["+title+"] "+speaker+": "+body.closing;
  if(st.resultDue) out+="\nThe result of your choice is waiting to be read at the counter.";
  return out;
 }
 if(st.lifecycle!=2) return speaker+": "+body.ambient;
 // Active: their own voice, then one encouragement. The beat prose
 // stays in the journal; repeating it here replaced the person.
 std::string out=speaker+": "+body.ambient;
 if(st.atBranch) {
  // The Topology of Rain's branch is the gutter survey (rain_survey.h):
  // with his bowl handed over, he points at the awning, not the counter.
  if(body.quest==kRainQuest && rainSurveying(log)) { out+="\n["+title+"] \"Wait for rain. Stand at the awning edge. I will call the spouts.\""; return out; }
  if(body.quest==kRainQuest && rainLogged(log)) { out+="\n["+title+"] \"You have a log? Bring it to the counter. I have a pen ready.\""; return out; }
  // The Great Ramen Debate's floor (debate_floor.h): the argument is
  // made, so the teams point at the courtyard, not the counter.
  if(body.quest==kDebateQuest && debateOnFloor(log)) { out+="\n["+title+"] \"The moderator has your name on the board. Take the podium in the courtyard. We have paper.\""; return out; }
  out+="\n["+title+"] When you want to choose, the counter is ready.";
  return out;
 }
 bool beatLanded=false;
 if(rec!=nullptr) for(int s=0;s<rec->stageCount;s++) {
  const QuestStageDef* stage=questStage(*rec,s);
  if(stage!=nullptr && stage->advanceKind==StageAdvance::Visit && stage->text[0]!=0 && clock>=stage->advanceParam) beatLanded=true;
 }
 if(!beatLanded) return out;
 out+="\n["+title+"] The next part is at the counter, whenever you visit again.";
 return out;
}
} // namespace ramen
