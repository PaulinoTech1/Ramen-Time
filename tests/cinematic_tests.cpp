// Cinematic registry tests (Cinematic Combat and Visual Overhaul,
// Sections 10, 36): the three Golden Chicken cinematics are valid,
// unique, and within the QTE window bounds; the tutorial Fourth Egg is
// never lethal; camera timelines interpolate and clamp; no Susano
// cinematic exists yet (M18: only when the boss stages exist).
#include <iostream>
#include <string>
#include "../gameplay/cinematic.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
int main() {
 require(validCinematicRegistry(),"the cinematic registry is valid");
 require(kCinematicDefs.size()==21,"twenty-one cinematics are defined (the Golden Chicken's three plus seventeen regional intros plus the final-rematch intro)");
 // --- The Fourth Egg (Section 6) ---
 {
  const auto* d=cinematicDefById("fourth_egg");
  require(d!=nullptr,"the Fourth Egg cinematic exists");
  require(std::string(d->bossId)=="golden_chicken" && std::string(d->trigger)=="opening_entrance","the Fourth Egg triggers on the opening entrance");
  require(d->promptCount==1 && d->prompts[0].action==QteAction::Dodge,"the Fourth Egg is one Dodge prompt");
  require(d->prompts[0].targetPlayer==-1,"the Fourth Egg is a group prompt: every present player dodges");
  require(d->prompts[0].windowTicks==60,"the Fourth Egg window is 60 ticks (1.0 s, Standard)");
  require(!d->lethalOnFailure,"the tutorial Fourth Egg is never lethal");
  require(cameraTimelineById(kCameraTimelines.data(),static_cast<int>(kCameraTimelines.size()),d->cameraTimeline)!=nullptr,"the Fourth Egg has a camera timeline");
 }
 // --- The Phoenix Awakens (Section 7) ---
 {
  const auto* d=cinematicDefById("phoenix_awakening");
  require(d!=nullptr,"the Phoenix Awakening cinematic exists");
  require(std::string(d->trigger)=="phase_1_to_2","the Phoenix Awakening triggers on phase 1 -> 2");
  require(d->promptCount==2,"the Phoenix Awakening has two sequential prompts");
  require(d->prompts[0].action==QteAction::Dodge && d->prompts[0].windowTicks==72,"first: dodge the expanding ring (72 ticks, 1.2 s)");
  require(d->prompts[1].action==QteAction::Confirm && d->prompts[1].windowTicks==57,"second: confirm against the follow-up strike (57 ticks, 0.95 s)");
  require(d->lethalOnFailure,"the Phoenix second failure may be lethal at advanced difficulty");
 }
 // --- Poltriumph (Section 8) ---
 {
  const auto* d=cinematicDefById("poltriumph");
  require(d!=nullptr,"the Poltriumph cinematic exists");
  require(std::string(d->trigger)=="phase_2_to_3","the Poltriumph cinematic triggers on phase 2 -> 3");
  require(d->promptCount==2 && d->prompts[0].runtimeTarget,"the Poltriumph prompt targets the ricochet victim at runtime");
  require(d->prompts[1].rescueOnly && d->prompts[1].action==QteAction::Confirm && d->prompts[1].windowTicks==45,"the Poltriumph cinematic has a 45-tick rescue Confirm for a second player (M4)");
  require(d->lethalOnFailure,"the Poltriumph impact can defeat an unprotected character");
 }
 // --- No Susano cinematic exists yet ---
 {
  require(cinematicDefById("susano_stage_1")==nullptr,"no Susano stage 1 cinematic exists yet (M18)");
  require(cinematicDefById("susano_stage_5")==nullptr,"no Susano stage 5 cinematic exists yet (M18)");
 }
 // --- Camera timelines interpolate and clamp ---
 {
  const auto* tl=cameraTimelineById(kCameraTimelines.data(),static_cast<int>(kCameraTimelines.size()),"fourth_egg_reveal");
  require(tl!=nullptr && tl->keyCount==3,"the Fourth Egg timeline has three keyframes");
  require(cameraTimelineTotalTicks(*tl)==180,"the Fourth Egg timeline totals 180 ticks (3 s)");
  const auto at0=cameraAt(*tl,0);
  require(at0.x==0 && at0.y==8.f && at0.z==12.f,"tick 0 is the neutral gameplay pose");
  const auto at30=cameraAt(*tl,30); // halfway through the first 60-tick keyframe
  require(at30.y==6.5f && at30.z==9.f && at30.zoom==1.2f,"tick 30 is the midpoint of the first dolly-in");
  const auto at60=cameraAt(*tl,60);
  require(at60.x==0 && at60.y==5.f && at60.z==6.f,"tick 60 reaches the second keyframe (close on the chicken)");
  const auto atEnd=cameraAt(*tl,9999);
  require(atEnd.y==6.f && atEnd.z==9.f,"ticks past the end clamp to the last keyframe");
  CameraTimeline single{"single",{{CameraPose{1,2,3,0,0,0,1},60}},1};
  const auto s=cameraAt(single,500);
  require(s.x==1 && s.y==2.f && s.z==3.f,"a one-key timeline holds its pose");
  CameraTimeline empty{"empty",{},0};
  const auto e=cameraAt(empty,10);
  require(e.y==8.f && e.z==12.f,"an empty timeline returns the neutral gameplay pose");
 }
 // --- Prompt text emits actions, not hardcoded buttons ---
 {
  require(std::string(QteSequence::promptText(QteAction::Dodge))=="DODGE!","the Dodge prompt text is DODGE!");
  require(std::string(QteSequence::promptText(QteAction::HoldRelease))=="HOLD, THEN RELEASE!","the HoldRelease prompt text names the mechanic");
 }
 // --- The HUD display: TITLE / ACTION / SECONDS ---
 {
  const auto* d=cinematicDefById("fourth_egg");
  QteSequence q; require(q.begin(d->prompts, d->promptCount, true),"the Fourth Egg sequence begins (prelude skipped)");
  require(cinematicDisplay(q,*d)=="THE GOLDEN CHICKEN IS ABOUT TO STRIKE\nDODGE!\n1.0","PromptPreparation shows the full 1.0 s window before the deadline starts");
  std::array<Input,4> in{}; for(auto& i:in) i.connected=true;
  for(int i=0;i<15;i++) q.step(in,1); // -> AwaitingInput
  require(cinematicDisplay(q,*d)=="THE GOLDEN CHICKEN IS ABOUT TO STRIKE\nDODGE!\n1.0","the countdown starts at the full window");
  for(int i=0;i<30;i++) q.step(in,1);
  require(cinematicDisplay(q,*d)=="THE GOLDEN CHICKEN IS ABOUT TO STRIKE\nDODGE!\n0.5","30 ticks in, the countdown reads 0.5 s");
  auto dodge=in; dodge[0].dodge=true; q.step(dodge,1);
  require(cinematicDisplay(q,*d)=="THE GOLDEN CHICKEN IS ABOUT TO STRIKE\nDODGED!","success shows the outcome, not a countdown");
  QteSequence idleQ;
  require(cinematicDisplay(idleQ,*d).empty(),"an inactive cinematic displays nothing");
 }
 std::cout<<"cinematic tests: "<<checks<<" checks passed\n";
 return 0;
}
