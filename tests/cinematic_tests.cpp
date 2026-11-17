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
 require(kCinematicDefs.size()==27,"twenty-seven cinematics are defined (the Golden Chicken's three plus seventeen regional intros plus the final-rematch intro plus the six Susano beats)");
 // --- The Fourth Egg (Section 6) ---
 {
  const auto* d=cinematicDefById("fourth_egg");
  require(d!=nullptr,"the Fourth Egg cinematic exists");
  require(std::string(d->bossId)=="golden_chicken" && std::string(d->trigger)=="opening_entrance","the Fourth Egg triggers on the opening entrance");
  require(d->promptCount==1 && d->prompts[0].action==QteAction::Dodge,"the Fourth Egg is one Dodge prompt");
  require(d->prompts[0].targetPlayer==-1,"the Fourth Egg is a group prompt: every present player dodges");
  require(d->prompts[0].windowTicks==78,"the Fourth Egg window is 78 ticks (1.3 s, Standard; +30% by Boss device verdict 2026-11-15)");
  require(!d->lethalOnFailure,"the tutorial Fourth Egg is never lethal");
  require(cameraTimelineById(kCameraTimelines.data(),static_cast<int>(kCameraTimelines.size()),d->cameraTimeline)!=nullptr,"the Fourth Egg has a camera timeline");
 }
 // --- The Phoenix Awakens (Section 7) ---
 {
  const auto* d=cinematicDefById("phoenix_awakening");
  require(d!=nullptr,"the Phoenix Awakening cinematic exists");
  require(std::string(d->trigger)=="phase_1_to_2","the Phoenix Awakening triggers on phase 1 -> 2");
  require(d->promptCount==2,"the Phoenix Awakening has two sequential prompts");
  require(d->prompts[0].action==QteAction::Dodge && d->prompts[0].windowTicks==94,"first: dodge the expanding ring (94 ticks, 1.57 s; +30%)");
  require(d->prompts[1].action==QteAction::Confirm && d->prompts[1].windowTicks==74,"second: confirm against the follow-up strike (74 ticks, 1.23 s; +30%)");
  require(d->lethalOnFailure,"the Phoenix second failure may be lethal at advanced difficulty");
 }
 // --- Poltriumph (Section 8) ---
 {
  const auto* d=cinematicDefById("poltriumph");
  require(d!=nullptr,"the Poltriumph cinematic exists");
  require(std::string(d->trigger)=="phase_2_to_3","the Poltriumph cinematic triggers on phase 2 -> 3");
  require(d->promptCount==2 && d->prompts[0].runtimeTarget,"the Poltriumph prompt targets the ricochet victim at runtime");
  require(d->prompts[1].rescueOnly && d->prompts[1].action==QteAction::Confirm && d->prompts[1].windowTicks==59,"the Poltriumph cinematic has a 59-tick rescue Confirm for a second player (M4; +30%)");
  require(d->lethalOnFailure,"the Poltriumph impact can defeat an unprotected character");
 }
 // --- Susano cinematics (M18) live in their own suite ---
 {
  require(cinematicDefById("susano_entrance")!=nullptr,"the Susano entrance def exists (M18; see susano_cinematics_tests.cpp)");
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
  require(std::string(QteSequence::promptText(QteAction::Mash))=="MASH DODGE!","the Mash prompt text names the mash");
 }
 // --- The mash display: TITLE / ACTION / SECONDS / PROGRESS ---
 {
  const CinematicDef mashDef{"black_hole_mash","golden_chicken","black_hole","",
   {{QteAction::Mash,-1,150,0,false,false,12}},1,"escape","void","resume",true};
  QteSequence q; require(q.begin(mashDef.prompts,mashDef.promptCount,true),"the mash sequence begins (prelude skipped)");
  std::array<Input,12> in{}; for(auto& i:in) i.connected=true;
  q.step(in,1); // presence is learned from the first step; the prompt is still in preparation
  require(cinematicDisplay(q,mashDef)=="ESCAPE THE BLACK HOLE\nMASH DODGE!\n2.5\nP1 0/12","PromptPreparation shows the title, the mash action, the full 2.5 s window, and zero presses");
  for(int i=0;i<14;i++) q.step(in,1); // -> AwaitingInput
  require(q.state==QteState::AwaitingInput,"the mash prompt opens");
  for(int m=0;m<5;m++) { auto press=in; press[0].dodge=true; q.step(press,1); q.step(in,1); } // 5 presses, 10 ticks
  require(cinematicDisplay(q,mashDef)=="ESCAPE THE BLACK HOLE\nMASH DODGE!\n2.3\nP1 5/12","ten ticks in, the countdown reads 2.3 s and the progress reads 5 of 12");
  for(int m=0;m<7;m++) { auto press=in; press[0].dodge=true; q.step(press,1); q.step(in,1); } // 12 total: resolved
  require(cinematicDisplay(q,mashDef)=="ESCAPE THE BLACK HOLE\nDODGED!\n\nP1 SAFE","a completed mash shows the outcome plus the per-player result");
 }
 {
  // Group mash progress names every targeted player.
  const CinematicDef mashDef{"black_hole_mash","golden_chicken","black_hole","",
   {{QteAction::Mash,-1,150,0,false,false,12}},1,"escape","void","resume",true};
  QteSequence q; q.begin(mashDef.prompts,mashDef.promptCount,true);
  std::array<Input,12> in{}; for(auto& i:in) i.connected=true;
  for(int i=0;i<15;i++) q.step(in,3);
  require(q.state==QteState::AwaitingInput,"the group mash prompt opens");
  for(int m=0;m<2;m++) { auto press=in; press[0].dodge=true; q.step(press,3); q.step(in,3); }
  { auto press=in; press[1].dodge=true; q.step(press,3); q.step(in,3); }
  const std::string shown=cinematicDisplay(q,mashDef);
  require(shown.find("\nP1 2/12 P2 1/12")!=std::string::npos,"the progress line names each player's presses");
 }
 // --- The HUD display: TITLE / ACTION / SECONDS ---
 {
  const auto* d=cinematicDefById("fourth_egg");
  QteSequence q; require(q.begin(d->prompts, d->promptCount, true),"the Fourth Egg sequence begins (prelude skipped)");
  require(cinematicDisplay(q,*d)=="THE GOLDEN CHICKEN IS ABOUT TO STRIKE\nDODGE!\n1.3","PromptPreparation shows the full 1.3 s window before the deadline starts");
  std::array<Input,12> in{}; for(auto& i:in) i.connected=true;
  for(int i=0;i<15;i++) q.step(in,1); // -> AwaitingInput
  require(cinematicDisplay(q,*d)=="THE GOLDEN CHICKEN IS ABOUT TO STRIKE\nDODGE!\n1.3\nP1 WAIT","the countdown starts at the full window and the status line names the waiting player");
  for(int i=0;i<30;i++) q.step(in,1);
  require(cinematicDisplay(q,*d)=="THE GOLDEN CHICKEN IS ABOUT TO STRIKE\nDODGE!\n0.8\nP1 WAIT","30 ticks in, the countdown reads 0.8 s and the player still waits");
  auto dodge=in; dodge[0].dodge=true; q.step(dodge,1);
  require(cinematicDisplay(q,*d)=="THE GOLDEN CHICKEN IS ABOUT TO STRIKE\nDODGED!\n\nP1 SAFE","success shows the outcome plus the per-player result, not a countdown");
  QteSequence idleQ;
  require(cinematicDisplay(idleQ,*d).empty(),"an inactive cinematic displays nothing");
 }
 // --- Per-player status (Batch B/A7): DONE/WAIT/OFF while live, SAFE/HIT at the outcome ---
 {
  const auto* d=cinematicDefById("fourth_egg");
  QteSequence q; require(q.begin(d->prompts,d->promptCount,true),"the status sequence begins (prelude skipped)");
  std::array<Input,12> in{}; for(auto& i:in) i.connected=true;
  for(int i=0;i<15;i++) q.step(in,7); // -> AwaitingInput, three players
  require(cinematicDisplay(q,*d)=="THE GOLDEN CHICKEN IS ABOUT TO STRIKE\nDODGE!\n1.3\nP1 WAIT P2 WAIT P3 WAIT","three waiting players are all named");
  auto dodge=in; dodge[0].dodge=true; q.step(dodge,7);
  require(cinematicDisplay(q,*d).find("\nP1 DONE P2 WAIT P3 WAIT")!=std::string::npos,"the player who pressed reads DONE while the others wait");
  auto drop=in; drop[1].connected=false; q.step(drop,7);
  const std::string off=cinematicDisplay(q,*d);
  require(off.find("P2 OFF")!=std::string::npos,"a disconnected player reads OFF, not WAIT");
  require(off.find("P1 DONE")!=std::string::npos,"the resolved player stays DONE across the disconnect");
 }
 {
  // A player who joins after the deadline started is never judged and never shown (G-028 A-M2, display side).
  const auto* d=cinematicDefById("fourth_egg");
  QteSequence q; require(q.begin(d->prompts,d->promptCount,true),"the late-join sequence begins (prelude skipped)");
  std::array<Input,12> in{}; for(auto& i:in) i.connected=true;
  for(int i=0;i<15;i++) q.step(in,1); // -> AwaitingInput, one player
  q.step(in,7); // two more players join mid-prompt
  const std::string shown=cinematicDisplay(q,*d);
  require(shown.find("\nP1 WAIT")!=std::string::npos,"the original player is still shown");
  require(shown.find("P2")==std::string::npos && shown.find("P3")==std::string::npos,"late joiners are never shown as waiting");
 }
 {
  // Mixed outcomes: the player who pressed is SAFE, the player who let the deadline expire is HIT.
  const auto* d=cinematicDefById("fourth_egg");
  QteSequence q; require(q.begin(d->prompts,d->promptCount,true),"the mixed-outcome sequence begins (prelude skipped)");
  std::array<Input,12> in{}; for(auto& i:in) i.connected=true;
  for(int i=0;i<15;i++) q.step(in,3); // -> AwaitingInput, two players (mask 3)
  auto dodge=in; dodge[0].dodge=true; q.step(dodge,3);
  for(int i=0;i<200 && q.state!=QteState::ResultAnimation;i++) q.step(in,3);
  require(q.state==QteState::ResultAnimation,"the deadline expires into the result animation");
  require(cinematicDisplay(q,*d)=="THE GOLDEN CHICKEN IS ABOUT TO STRIKE\nSTRUCK!\n\nP1 SAFE P2 HIT","the outcome names who dodged and who was hit");
 }
 {
  // A targeted prompt names only its target.
  const CinematicDef targeted{"fourth_egg","golden_chicken","phase_1_to_2","",
   {{QteAction::Dodge,1,60,0,false,false,0}},1,"escape","void","resume",true};
  QteSequence q; require(q.begin(targeted.prompts,targeted.promptCount,true),"the targeted sequence begins (prelude skipped)");
  std::array<Input,12> in{}; for(auto& i:in) i.connected=true;
  for(int i=0;i<15;i++) q.step(in,7); // -> AwaitingInput, three players present
  require(cinematicDisplay(q,targeted)=="THE GOLDEN CHICKEN IS ABOUT TO STRIKE\nDODGE!\n1.0\nP2 WAIT","a targeted prompt names only its target");
 }
 {
  // Longer prompts: the HUD seconds show the EFFECTIVE window (78+30
  // = 108 ticks = 1.8 s) both before the deadline starts and while it
  // counts down, with no jump at the deadline start.
  const auto* d=cinematicDefById("fourth_egg");
  QteSequence q; require(q.begin(d->prompts,d->promptCount,true),"the bonused display sequence begins (prelude skipped)");
  q.windowBonus=30; // after begin, mirroring stepCinematic
  require(cinematicDisplay(q,*d)=="THE GOLDEN CHICKEN IS ABOUT TO STRIKE\nDODGE!\n1.8","PromptPreparation shows the full effective window, 1.8 s");
  std::array<Input,12> in{}; for(auto& i:in) i.connected=true;
  for(int i=0;i<15;i++) q.step(in,1); // -> AwaitingInput
  require(cinematicDisplay(q,*d)=="THE GOLDEN CHICKEN IS ABOUT TO STRIKE\nDODGE!\n1.8\nP1 WAIT","the countdown starts at the effective window with no jump");
  for(int i=0;i<30;i++) q.step(in,1);
  require(cinematicDisplay(q,*d)=="THE GOLDEN CHICKEN IS ABOUT TO STRIKE\nDODGE!\n1.3\nP1 WAIT","30 ticks in, the bonused countdown reads 1.3 s");
 }
 std::cout<<"cinematic tests: "<<checks<<" checks passed\n";
 return 0;
}
