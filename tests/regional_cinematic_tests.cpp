// Regional boss entrance cinematics (Cinematic M17): each playable
// regional boss opens its fight with an intro QTE (a group Dodge, 60
// ticks). The encounter is frozen while the QTE runs; success takes no
// damage, failure takes 20 (never lethal, floored at 1 HP); each present
// player resolves independently; a disconnected player takes no damage.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void awaitPrompt(Session& s,unsigned presence) {
 int qt=0; for(;qt<500 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.step(idle(),presence);
 require(s.cinematic.state==QteState::AwaitingInput,"the prompt opens");
}
static void awaitFinish(Session& s,unsigned presence) {
 int qt=0; for(;qt<1000 && s.cinematicDef!=nullptr;qt++) s.step(idle(),presence);
 require(s.cinematicDef==nullptr,"the QTE finishes and the cinematic is consumed");
}
static void pressDodge(Session& s,unsigned presence,unsigned pressMask) {
 auto in=idle();
 for(int i=0;i<4;i++) if((pressMask&(1u<<i))!=0) in[static_cast<std::size_t>(i)].dodge=true;
 s.step(in,presence);
}
int main() {
 // --- The registry: twenty-seven defs, six timelines, every regional boss has an intro ---
 {
  require(validCinematicRegistry(),"the cinematic registry validates with the regional intros");
  require(kCinematicDefs.size()==27,"the registry holds twenty-seven cinematics");
  require(kCameraTimelines.size()==6,"the registry holds six camera timelines");
  require(regionalIntroDef(BossId::KettleWarden)!=nullptr && std::string(regionalIntroDef(BossId::KettleWarden)->id)=="kettle_warden_intro","the Kettle Warden has an intro def");
  require(regionalIntroDef(BossId::CensusHen)!=nullptr && std::string(regionalIntroDef(BossId::CensusHen)->id)=="census_hen_intro","the Census Hen has an intro def");
  require(regionalIntroDef(BossId::Glassbeak)!=nullptr && std::string(regionalIntroDef(BossId::Glassbeak)->id)=="glassbeak_intro","Glassbeak has an intro def");
  require(regionalIntroDef(BossId::RailConductor)!=nullptr && std::string(regionalIntroDef(BossId::RailConductor)->id)=="rail_conductor_intro","the Rail Conductor has an intro def");
  require(regionalIntroDef(BossId::BrineMatriarch)!=nullptr && std::string(regionalIntroDef(BossId::BrineMatriarch)->id)=="brine_matriarch_intro","the Brine Matriarch has an intro def");
  require(regionalIntroDef(BossId::ChashuEmperor)!=nullptr && std::string(regionalIntroDef(BossId::ChashuEmperor)->id)=="chashu_emperor_intro","the Chashu Emperor has an intro def");
  require(regionalIntroDef(BossId::TonkotsuTitan)!=nullptr && std::string(regionalIntroDef(BossId::TonkotsuTitan)->id)=="tonkotsu_titan_intro","the Tonkotsu Titan has an intro def");
  require(regionalIntroDef(BossId::TruffleTyrant)!=nullptr && std::string(regionalIntroDef(BossId::TruffleTyrant)->id)=="truffle_tyrant_intro","the Truffle Tyrant has an intro def");
  require(regionalIntroDef(BossId::GoldenChicken)!=nullptr && std::string(regionalIntroDef(BossId::GoldenChicken)->id)=="golden_chicken_intro","the Golden Chicken has a rematch intro def (Susano M9)");
  require(regionalIntroDef(BossId::SusanoChicken)==nullptr,"Susano has no wired regional intro yet (M18 data carries the pre-wiring id susano_entrance; see susano_cinematics_tests.cpp)");
  QteSequence q;
  require(cinematicDisplay(q,*regionalIntroDef(BossId::KettleWarden)).empty(),"no display text when no prompt is visible");
 }
 // --- The intro starts when the fight starts; the encounter is frozen while it runs ---
 {
  Session s;
  require(s.startRegionalFight(BossId::KettleWarden,1),"the Kettle Warden fight starts");
  require(s.regional->arena().ticks==0,"the encounter has not stepped yet");
  s.step(idle(),1);
  require(s.cinematicActive(),"the Kettle Warden intro starts when the fight starts");
  require(s.cinematicDef!=nullptr && std::string(s.cinematicDef->id)=="kettle_warden_intro","the active cinematic is the Kettle Warden intro");
  require(s.regional->arena().ticks==0,"the encounter is frozen while the intro QTE runs");
  require(s.regionalCinematicDoneThisFight,"the intro is marked done at trigger time");
  for(int i=0;i<40;i++) s.step(idle(),1);
  require(s.regional->arena().ticks==0,"the encounter stays frozen through the intro prelude");
  require(s.camera.frame().zoom>1.0f,"the camera moves in on the boss during the intro");
 }
 // --- Success: dodge, no damage, the encounter proceeds ---
 {
  Session s;
  require(s.startRegionalFight(BossId::KettleWarden,1),"the Kettle Warden fight starts");
  s.step(idle(),1);
  awaitPrompt(s,1);
  pressDodge(s,1,1);
  require(s.cinematic.results[0].success,"the intro Dodge press succeeds");
  awaitFinish(s,1);
  require(s.regional->arena().players[0].health==100,"a successful dodge takes no damage");
  s.step(idle(),1);
  require(s.regional->arena().ticks>0,"the encounter proceeds after the intro");
  require(!s.cinematicActive(),"the intro does not re-trigger during the fight");
 }
 // --- Failure: no input, 20 damage, still nonlethal, the camera shakes ---
 {
  Session s;
  require(s.startRegionalFight(BossId::Glassbeak,1),"the Glassbeak fight starts");
  s.step(idle(),1);
  require(std::string(s.cinematicDef->id)=="glassbeak_intro","the active cinematic is the Glassbeak intro");
  awaitPrompt(s,1);
  int qt=0; for(;qt<200 && s.cinematic.state==QteState::AwaitingInput;qt++) s.step(idle(),1); // no dodge: the deadline expires
  require(s.cinematic.state==QteState::ResultAnimation,"the intro prompt resolves on its deadline");
  awaitFinish(s,1);
  require(s.regional->arena().players[0].health==80,"a failed intro takes exactly 20 damage");
  require(s.camera.shakeTicks>0,"the intro strike shakes the camera");
 }
 // --- Group: one dodger, two bystanders; each resolves independently ---
 {
  Session s;
  require(s.startRegionalFight(BossId::CensusHen,7),"the Census Hen fight starts");
  s.step(idle(),7);
  awaitPrompt(s,7);
  pressDodge(s,7,1); // only player 0 dodges; players 1 and 2 let the deadline expire
  int qt=0; for(;qt<200 && s.cinematic.state==QteState::AwaitingInput;qt++) s.step(idle(),7);
  awaitFinish(s,7);
  require(s.regional->arena().players[0].health==100,"the dodger takes no damage");
  require(s.regional->arena().players[1].health==80 && s.regional->arena().players[2].health==80,"each bystander takes exactly 20 damage");
 }
 // --- Every regional boss opens with its own intro (pig bosses included) ---
 {
  const BossId ids[7]={BossId::KettleWarden,BossId::CensusHen,BossId::Glassbeak,BossId::RailConductor,BossId::ChashuEmperor,BossId::TonkotsuTitan,BossId::TruffleTyrant};
  const char* want[7]={"kettle_warden_intro","census_hen_intro","glassbeak_intro","rail_conductor_intro","chashu_emperor_intro","tonkotsu_titan_intro","truffle_tyrant_intro"};
  for(int b=0;b<7;b++) {
   Session s;
   require(s.startRegionalFight(ids[static_cast<std::size_t>(b)],1),"a regional fight starts");
   s.step(idle(),1);
   require(s.cinematicDef!=nullptr && std::string(s.cinematicDef->id)==want[static_cast<std::size_t>(b)],"each regional boss opens with its own intro");
   require(std::string(s.cinematicDef->bossId)==bossDef(ids[static_cast<std::size_t>(b)])->idStr,"the intro def names the boss it belongs to");
  }
 }
 std::cout<<"regional-cinematic: ALL GREEN ("<<checks<<" checks)\n";
 return 0;
}
