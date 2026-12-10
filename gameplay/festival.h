#pragma once
// The Super Bowl Ramen Festival (Part XX): a larger optional community
// event at the Market, reusing the cooking, competition, and tasting
// systems. No separate festival engine: the hub is a modal, the amateur
// competition reuses the Phase 8 judging (same three judges, same
// transparent criteria), the tasting reuses the counter tasting's
// first-unowned grant, and the chicken comedy is a dialogue. The festival
// is a standing event at the Market (always available, no narrow clock
// window, per the no-arbitrary-waiting rule); the 2:13 AM shop is the
// clock-gated event, not this one.
//
// Activities (the exit condition: several working activities, not merely
// event descriptions):
// - Amateur competition: cook a bowl, judged by the three judges. A win
//   (competition score 75 or better) grants the next unowned tasting
//   ingredient (naturally bounded: once the pool is owned, nothing more
//   to grant). The cooking itself grants XP through the existing cooking
//   system. A weak bowl can be re-cooked.
// - Ingredient tasting: taste the next unowned ingredient from the
//   tasting order (the same pool as the counter tasting).
// - The chicken and the director: a chicken attempts to enforce the
//   three-ajitama limit; the organizers insist it register as a
//   participant first; it demands the director; the director is another
//   chicken; the two disagree about the rules. The player picks a side.
//   A dialogue, repeatable, no reward.
// The modal is transient: the only persistent effects are the ingredient
// grants (already in the loadout save) and the cooking XP (already in
// RTLEVEL). No new save record.
#include <array>
#include <string>
#include "arena.h"
#include "competition.h"
namespace ramen {
// The tasting pool, shared with the counter tasting: the first unowned
// ingredient is granted. Bounded by the pool itself.
inline constexpr std::array<const char*,8> kFestivalTastingOrder{{
 "shio_tare","chicken_fat_oil","scallion_oil","sesame_oil","menma","ajitama","narutomaki","wood_ear",
}};
enum class FestivalStage { Closed, Hub, Tasting, Chicken, Competition, CompetitionResult };
enum class FestivalOutcome { Open, CookRequested, Tasted, Closed };
struct FestivalModal {
 FestivalStage stage{FestivalStage::Closed};
 int selection{};
 int chickenChoice{-1}; // the chicken dialogue choice (0 side with the chicken, 1 side with the organizers, 2 ask for the director)
 CompetitionJudging pending{}; // the judging for the bowl just cooked (set by the Session)
 bool hasPending{false}; // a bowl was cooked and judged, awaiting the CompetitionResult stage
 bool openCooking{false}; // the player chose to cook; the caller opens the cooking modal
 std::string lastTasted{}; // the ingredient id just tasted (set by the Session; empty if none new)
 std::string lastTastedName{};
 std::string lastReward{}; // the ingredient id just won in the competition (set by the Session; empty if none)
 std::string lastRewardName{};
 std::string lastTastedNames{}; // every distinct ingredient just tasted, joined (diverged loadouts taste different things)
 std::string lastRewardNames{};
 // Living-city context, refreshed by the Session: the festival is a
 // place in the city, so its words read the hour, the weather, the
 // seals, the Shell Shock, and completion instead of standing still.
 int contextHour{12}; bool contextRaining{}; int contextSeals{};
 bool contextComplete{}; bool contextShellShock{};
 int tastingPoolLeft{-1}; // pool ingredients at least one loadout still lacks (-1 unknown)
 std::string nextTastingNames{}; // distinct next ingredient per loadout, named before commitment
 int contextParty{1}; // present party size, refreshed by the Session
 std::array<bool,12> confirmHeld{}, navHeld{}, dodgeHeld{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); dodgeHeld.fill(true); }
 bool open() const { return stage!=FestivalStage::Closed; }
 void begin(FestivalStage s) { stage=s; selection=0; chickenChoice=-1; openCooking=false; requireRelease(); }
 void close() { stage=FestivalStage::Closed; openCooking=false; hasPending=false; requireRelease(); } // leave means leave: a pending result must not reopen behind the player
 FestivalOutcome step(const std::array<Input,12>& in,unsigned presence) {
  bool confirm=false; int nav=0; bool dodge=false;
  for(unsigned i=0;i<12;i++) {
   const bool connected=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
   if(!connected) { confirmHeld[i]=true; navHeld[i]=true; dodgeHeld[i]=true; continue; } // joiner rule: an absent slot must release first, so joining holding Confirm/Dodge/stick never acts unread
   const bool down=in[i].interact || in[i].fire;
   confirm=confirm || (down && !confirmHeld[i]); confirmHeld[i]=down;
   // A16: Dodge closes the festival, like cooking, the builder, and
   // the challenge. Edge-triggered, not the cooking level trigger:
   // the festival reopens at the CompetitionResult stage after the
   // cooking modal closes, and a dodge held through that close must
   // not instantly dismiss the judging. Any player may leave.
   const bool dodgeDown=in[i].dodge;
   dodge=dodge || (dodgeDown && !dodgeHeld[i]); dodgeHeld[i]=dodgeDown;
   const float z=Arena::safe(in[i].z);
   const int direction=z<-.5f?-1:z>.5f?1:0;
   if(direction!=0 && !navHeld[i] && nav==0) nav=direction;
   navHeld[i]=std::abs(z)>.3f;
  }
  if(stage==FestivalStage::Closed) return FestivalOutcome::Closed;
  if(stage!=FestivalStage::Hub && stage!=FestivalStage::Tasting && stage!=FestivalStage::Chicken && stage!=FestivalStage::Competition && stage!=FestivalStage::CompetitionResult) { close(); return FestivalOutcome::Closed; } // corrupt stage fails closed, never falls into the result branch
  if(chickenChoice>2) chickenChoice=-1; // corrupt choice re-asks, never reads as the director
  if(dodge) { close(); return FestivalOutcome::Closed; }
  const int count=stage==FestivalStage::Hub?4:stage==FestivalStage::Chicken && chickenChoice<0?3:2;
  selection=((selection%count)+count)%count; // corrupt selection wraps into the shown lines
  if(nav!=0 && (stage==FestivalStage::Hub || (stage==FestivalStage::Chicken && chickenChoice<0) || stage==FestivalStage::Competition || stage==FestivalStage::CompetitionResult)) {
   selection=(selection+nav+count)%count;
   return FestivalOutcome::Open; // nav+confirm same tick moves only: never confirm a line scrolled unread this tick
  }
  if(!confirm) return FestivalOutcome::Open;
  if(stage==FestivalStage::Hub) {
   if(selection==0) { stage=FestivalStage::Competition; selection=0; requireRelease(); return FestivalOutcome::Open; }
   if(selection==1) { stage=FestivalStage::Tasting; selection=0; requireRelease(); return FestivalOutcome::Tasted; }
   if(selection==2) { stage=FestivalStage::Chicken; selection=0; chickenChoice=-1; requireRelease(); return FestivalOutcome::Open; }
   close(); return FestivalOutcome::Closed;
  }
  if(stage==FestivalStage::Tasting) { stage=FestivalStage::Hub; selection=1; requireRelease(); return FestivalOutcome::Open; }
  if(stage==FestivalStage::Chicken) {
   if(chickenChoice<0) { chickenChoice=selection; requireRelease(); return FestivalOutcome::Open; }
   stage=FestivalStage::Hub; selection=2; chickenChoice=-1; requireRelease(); return FestivalOutcome::Open;
  }
  if(stage==FestivalStage::Competition) {
   if(selection==0) { close(); openCooking=true; return FestivalOutcome::CookRequested; }
   stage=FestivalStage::Hub; selection=0; requireRelease(); return FestivalOutcome::Open;
  }
  // CompetitionResult: see the judging, then back to the Hub or re-cook.
  if(selection==0) { stage=FestivalStage::Hub; selection=0; hasPending=false; requireRelease(); return FestivalOutcome::Open; }
  hasPending=false; close(); openCooking=true; return FestivalOutcome::CookRequested;
 }
 std::string text() const {
  if(stage!=FestivalStage::Closed && stage!=FestivalStage::Hub && stage!=FestivalStage::Tasting && stage!=FestivalStage::Chicken && stage!=FestivalStage::Competition && stage!=FestivalStage::CompetitionResult) return "";
  const int count=stage==FestivalStage::Hub || stage==FestivalStage::Closed?4:stage==FestivalStage::Chicken && chickenChoice<0?3:2;
  const int sel=((selection%count)+count)%count;
  const int hour=contextHour<0?0:contextHour>23?23:contextHour;
  const int party=contextParty<1?1:contextParty>12?12:contextParty;
  const int poolLeft=tastingPoolLeft<-1?-1:tastingPoolLeft>8?8:tastingPoolLeft;
  std::string out="[Super Bowl Ramen Festival] ";
  if(stage==FestivalStage::Tasting) {
   out+="The tasting stall. A row of small bowls, each one a lesson.";
   if(contextRaining) out+=" Rain drums on the stall awning; the bowls steam underneath it.";
   else if(hour>=22 || hour<6) out+=" The row of bowls is lit by lanterns at this hour.";
   out+="\n";
   if(lastTasted.empty()) out+="You have tasted them all. The stall has nothing new to teach.";
   else out+="You taste the "+(lastTastedNames.empty()?lastTastedName:lastTastedNames)+". It is yours now, on every loadout.";
   out+="\nCross/R1: back to the festival. Circle: leave.";
   return out;
  }
  if(stage==FestivalStage::Chicken) {
   out+="A chicken is trying to enforce the three-ajitama limit. The organizers insist it register as a participant before making announcements. The chicken demands to speak to the tournament director.";
   if(contextRaining) out+=" Rain drips off the chicken; it does not blink.";
   else if(hour>=22 || hour<6) out+=" By lantern light, the chicken is still on duty.";
   if(contextShellShock) out+=" Since the Shell Shock, it has brought paperwork.";
   if(contextComplete) out+=" In the settled city it still insists the limit holds.";
   else if(contextSeals>=7) out+=" It has heard of your seals and is unimpressed.";
   out+="\n";
   if(chickenChoice<0 || chickenChoice>2) {
    out+=std::string(sel==0?"> ":"  ")+"Side with the chicken (the rule is the rule)\n";
    out+=std::string(sel==1?"> ":"  ")+"Side with the organizers (it must register first)\n";
    out+=std::string(sel==2?"> ":"  ")+"Ask for the director\n";
    out+="Left stick up/down: choose | Cross/R1: decide | Circle: leave.";
    return out;
   }
   if(chickenChoice==0) out+="The chicken puffs up. 'SEE? The rule is the rule.' The organizers sigh. The director, also a chicken, nods solemnly.";
   else if(chickenChoice==1) out+="The chicken deflates. 'Fine. FINE. I will register.' It pecks at a form. The director, also a chicken, stamps it.";
   else out+="The director arrives. It is another chicken. The two chickens disagree about the rules. The organizers take notes.";
   out+="\nCross/R1: back to the festival. Circle: leave.";
   return out;
  }
  if(stage==FestivalStage::Competition) {
   out+="The amateur competition. Anyone can enter.";
   if(contextRaining) out+=" The judges sit dry under the awning, scorecards weighted against the rain.";
   else if(hour>=22 || hour<6) out+=" The judges keep festival hours by lanterns.";
   out+=" Overall 75 or better earns the highest praise";
   if(poolLeft==0) out+=", but the tasting pool is already yours: no ingredient remains to win";
   else if(!nextTastingNames.empty()) out+=" and you win the "+nextTastingNames;
   else out+=" and the next tasting ingredient";
   out+=". The judges, and what each values:\n";
   for(const auto& j:kCompetitionJudges) out+=std::string(" - ")+j.name+": "+j.priority+".\n";
   out+=std::string(sel==0?"> ":"  ")+"Cook your entry\n";
   out+=std::string(sel==1?"> ":"  ")+"Not now\n";
   out+="Left stick up/down: choose | Cross/R1: decide | Circle: leave.";
   return out;
  }
  if(stage==FestivalStage::CompetitionResult) {
   out+="The judges score your bowl:\n";
   for(int i=0;i<3;i++) out+=std::string(" - ")+kCompetitionJudges[static_cast<std::size_t>(i)].name+": "+std::to_string(pending.scores[static_cast<std::size_t>(i)])+"\n";
   out+="Overall: "+std::to_string(pending.overall)+".";
   if(pending.remember) {
    out+=" The highest praise.";
    if(!lastReward.empty()) out+=" You win the "+(lastRewardNames.empty()?lastRewardName:lastRewardNames)+", on every loadout.";
    else out+=" You have won everything there is to win here.";
   } else out+=" Not the highest praise. 75 earns it. Cook another entry and try again.";
   out+="\n";
   out+=std::string(sel==0?"> ":"  ")+"Back to the festival\n";
   out+=std::string(sel==1?"> ":"  ")+"Cook another entry\n";
   out+="Left stick up/down: choose | Cross/R1: decide | Circle: leave.";
   return out;
  }
  // Hub (or Closed, the entry menu).
  if(contextComplete) { out+="The festival goes on in the settled city. Stalls, steam, and everyone who has ever cooked ramen in this city, celebrating without anything left to fear.";
   if(contextRaining) out+=" Rain on the Market, and nobody minds; the stalls carry on under the awnings.";
   else if(hour>=22 || hour<6) out+=" The stalls glow by lanterns at this hour.";
   out+="\n"; }
  else if(contextRaining) out+="Rain on the Market, and the festival carries on under the stall awnings. Steam rises into the wet air.\n";
  else if(hour>=22 || hour<6) out+="The festival by lanterns. The stalls are quieter at this hour, but the steam and the regulars remain.\n";
  else out+="The Market is a festival today. Stalls, steam, and everyone who has ever cooked ramen in this city.\n";
  if(contextSeals>=7 && !contextComplete) out+="Word of your seals has reached the stalls; more than one cook nods as you pass.\n";
  if(party>1) out+="The stalls make room for the party of "+std::to_string(party)+".\n";
  out+=std::string(sel==0?"> ":"  ")+"Amateur competition: cook a bowl\n";
  out+=std::string(sel==1?"> ":"  ")+"Ingredient tasting";
  if(poolLeft>0) { out+=" ("+std::to_string(poolLeft)+" of 8 still to taste"; if(!nextTastingNames.empty()) out+="; next: "+nextTastingNames; out+=")"; }
  else if(poolLeft==0) out+=" (all 8 tasted)";
  out+="\n";
  out+=std::string(sel==2?"> ":"  ")+"The chicken and the director\n";
  out+=std::string(sel==3?"> ":"  ")+"Leave the festival\n";
  out+="Left stick up/down: choose | Cross/R1: decide | Circle: leave.";
  return out;
 }
};
}
