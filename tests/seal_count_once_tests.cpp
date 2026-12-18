// Seal count once: on the device a first seal win showed the seal count
// twice (beaten line and SEAL CLAIMED line); the beaten line drops it.
#include <algorithm>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "gameplay/opening.h"
#include "gameplay/moves_tutorial.h"
#include "gameplay/pause_menu.h"
#include "gameplay/session.h"
#include "gameplay/world_map.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& s,const char* frag) { return s.find(frag)!=std::string::npos; }
static bool has(const std::string& s,const std::string& frag) { return s.find(frag)!=std::string::npos; }
static bool lacks(const std::string& s,const char* frag) { return s.find(frag)==std::string::npos; }
static bool lacks(const std::string& s,const std::string& frag) { return s.find(frag)==std::string::npos; }
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static void defeatRecord(Session& s,BossId id,bool discovered=true) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(id)];
 r.discovered=discovered; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
}
static void grantSeals(Session& s,int count=14) {
 int n=0;
 for(const auto& def:kBossDefs) {
  if(std::string(def.tier)!="regional" || n>=count) continue;
  defeatRecord(s,def.id); ++n;
 }
}
[[maybe_unused]] static void grantGoldenDefeat(Session& s) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
 r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=3; r.victoryCount=1;
}
static void resolveIntro(Session& s,unsigned presence) {
 int qt=0; for(;qt<1500 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.step(idle(),presence);
 require(s.cinematic.state==QteState::AwaitingInput,"the intro prompt opens");
 auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,presence);
 qt=0; for(;qt<1000 && s.cinematicDef!=nullptr;qt++) s.step(idle(),presence);
 require(s.cinematicDef==nullptr,"the intro finishes");
}
// Land the killing egg on a grounded Golden Chicken (golden_rematch
// pattern): wait for it to land, pin it on the egg's path, re-pin.
[[maybe_unused]] static void killGoldenWithEgg(Session& s,unsigned presence) {
 s.regional->setBossHealth(5);
 int t=0;
 for(;t<400 && s.regionalActive();t++) {
  auto& boss=std::get<GoldenChickenEncounter>(s.regional->enc).boss;
  s.regional->setBossPos(0,-2);
  auto& p0=s.regional->arena().players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto in=idle();
  bool eggActive=false;
  for(const auto& e:s.regional->arena().eggs) if(e.active) eggActive=true;
  if(boss.height<=1.3f && !eggActive) in[0].fire=true;
  s.step(in,presence);
 }
 require(!s.regionalActive(),"the rematch ends on the killing egg");
}
// Kill a regional/pig fight through the production step path: 1 HP,
// boss pinned on the egg's path, re-aimed and re-fired until the
// fight ends (the Golden pattern, minus the phase handling).
static void killRegional(Session& s,unsigned presence) {
 s.regional->setBossHealth(1);
 int t=0;
 for(;t<600 && s.regionalActive();t++) {
  s.regional->setBossPos(0,-2);
  auto& p0=s.regional->arena().players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto in=idle();
  bool eggActive=false;
  for(const auto& e:s.regional->arena().eggs) if(e.active) eggActive=true;
  if(s.regional->bossHeight()<=1.3f && !eggActive) in[0].fire=true;
  s.step(in,presence);
 }
 require(!s.regionalActive(),"the regional fight ends on the killing egg");
}
static std::string winKettle(Session& s,bool rematch=false) {
 require(rematch?s.startOpenWorldRematch(BossId::KettleWarden,1):s.startRegionalFight(BossId::KettleWarden,1),"the Kettle Warden fight starts");
 resolveIntro(s,1);
 killRegional(s,1);
 return s.ambientText;
}
int main() {
 {
  // Device (complete-game mode), first seal: the count shows once, on the SEAL line.
  HEAP_SESSION(s); s.setCompleteGameMode(true); exploreIn(s,AreaId::Canal,1); s.progress.openingVictory=true;
  const auto t=winKettle(s);
  require(has(t,"\nThe Kettle Warden is beaten.\n"),"the beaten line stands alone");
  require(lacks(t,"Seals 1/14."),"the beaten line drops its seal count");
  require(has(t,"SEAL 1/14 CLAIMED, "),"the SEAL line carries the count");
  // A sparring re-win has no SEAL line, so its beaten line keeps the count.
  for(int i=0;i<400 && s.ambientTextTicks>0;i++) s.step(idle(),1);
  const auto r=winKettle(s,true);
  require(has(r,"The Kettle Warden is beaten. Seals 1/14.") && lacks(r,"CLAIMED"),"a re-win keeps the count on the beaten line");
 }
 {
  // Seventh seal: the halfway clause stays on the beaten line.
  HEAP_SESSION(s); s.setCompleteGameMode(true); exploreIn(s,AreaId::Canal,1); s.progress.openingVictory=true;
  int n=0; for(const auto& def:kBossDefs) { if(std::string(def.tier)!="regional" || def.id==BossId::KettleWarden || n>=6) continue; defeatRecord(s,def.id); ++n; }
  const auto t=winKettle(s);
  require(has(t,"The Kettle Warden is beaten. Halfway there: seven seals remain."),"halfway clause follows the beaten line");
  require(has(t,"SEAL 7/14 CLAIMED, ") && lacks(t,"Seals 7/14."),"count shows once at seven");
 }
 {
  // Host default (no complete-game summary): the beaten line keeps its count.
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1); s.progress.openingVictory=true;
  const auto t=winKettle(s);
  require(has(t,"The Kettle Warden is beaten. Seals 1/14.") && lacks(t,"CLAIMED"),"without the summary the count stays");
 }
 std::cout<<"seal_count_once_tests: "<<checks<<"/"<<checks<<" PASS\n";
 return 0;
}
