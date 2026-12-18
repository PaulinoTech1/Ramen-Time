// Boss roster depth pass 2: bosses as characters in fights.
// Audit findings pinned here: the Susano fight started with no intro
// line (every regional boss and the Golden rematch announce theirs);
// regional phase/stage transitions (Golden rematch phases 2-3, Susano
// stages 2-5) and the Golden enrage onset were silent outside the HUD
// phase line and the model change; BossRecord::defeatCount was never
// incremented anywhere and bestPhase was only written on victory, so
// no boss remembered a prior attempt and every intro read as a first
// meeting.
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include "../gameplay/boss_dialogue.h"
#include "../gameplay/session.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static long checks=0;
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
static void grantSeals(Session& s) {
 for(const auto& def:kBossDefs) {
  if(std::string(def.tier)!="regional") continue;
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(def.id)];
  r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
 }
}
static void openSusanoGate(Session& s) {
 grantSeals(s);
 s.domain.domainUnlocked=true; s.domain.domainActivatedOnFinalGolden=true; s.domain.domainLastSpentDay=1;
}
static void skipIntro(Session& s,unsigned presence) {
 int t=0;
 for(;t<60 && s.cinematicDef==nullptr;++t) s.step(idle(),presence);
 if(s.cinematicDef==nullptr) return;
 t=0; for(;t<500 && s.cinematic.state!=QteState::AwaitingInput;++t) s.step(idle(),presence);
 auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,presence);
 t=0; for(;t<1000 && s.cinematicDef!=nullptr;++t) s.step(idle(),presence);
}
int main() {
 // --- Phase/stage/enrage lines: exist exactly where mechanics exist ---
 {
  require(has(bossPhaseLine(BossId::GoldenChicken,2),"Phase 2"),"Golden phase 2 announces itself");
  require(has(bossPhaseLine(BossId::GoldenChicken,3),"Phase 3"),"Golden phase 3 announces itself");
  // Phase 3 poison ignores Blanch and Shock's dodge cure (arena.h skips it
  // when boss.phase==3), so the announcement names the cure that works.
  require(has(bossPhaseLine(BossId::GoldenChicken,3),"Dodging won't clear this poison") && has(bossPhaseLine(BossId::GoldenChicken,3),"Guard + Confirm to drink an antidote"),"Golden phase 3 says dodging won't cure its poison and names the antidote");
  require(bossPhaseLine(BossId::GoldenChicken,2)!=bossPhaseLine(BossId::GoldenChicken,3),"Golden phase lines differ");
  for(int stage=2;stage<=5;++stage) {
   const std::string line=bossPhaseLine(BossId::SusanoChicken,stage);
   require(has(line,("Stage "+std::to_string(stage)).c_str()),"every Susano stage announces itself");
  }
  std::set<std::string> susanoLines;
  for(int stage=2;stage<=5;++stage) susanoLines.insert(bossPhaseLine(BossId::SusanoChicken,stage));
  require(susanoLines.size()==4,"Susano stage lines are distinct, no shared filler");
  require(has(bossPhaseLine(BossId::SusanoChicken,5),"ENRAGED"),"Susano stage 5 names the enrage it fights with");
  // Single-phase bosses never claim a phase; phase 1 is the intro.
  for(const auto& def:kBossDefs) {
   if(def.id==BossId::GoldenChicken||def.id==BossId::SusanoChicken) continue;
   for(int p=1;p<=5;++p) require(bossPhaseLine(def.id,p).empty(),"single-phase bosses have no phase line");
  }
  require(bossPhaseLine(BossId::GoldenChicken,1).empty(),"Golden phase 1 is the intro, not a transition");
  require(bossPhaseLine(BossId::SusanoChicken,1).empty(),"Susano stage 1 is the intro, not a transition");
  require(has(bossEnrageLine(BossId::GoldenChicken),"ENRAGED"),"Golden enrage onset announces itself");
  for(const auto& def:kBossDefs) if(def.id!=BossId::GoldenChicken)
   require(bossEnrageLine(def.id).empty(),"only the Golden Chicken has a mid-fight enrage onset");
 }
 // --- Memory lines: every boss, distinct, only after a defeat ---
 {
  std::set<std::string> lines;
  for(const auto& def:kBossDefs) {
   require(bossMemoryLine(def.id,0).empty(),"no memory line before any defeat");
   const std::string line=bossMemoryLine(def.id,1);
   require(!line.empty(),"every boss remembers a prior defeat");
   require(has(line,"Attempt 2"),"the memory line names the attempt number");
   lines.insert(line);
   require(has(bossMemoryLine(def.id,4),"Attempt 5"),"the attempt number tracks defeats");
  }
  require(lines.size()==static_cast<std::size_t>(kBossCount),"memory lines are distinct per boss, no shared filler");
 }
 // --- Susano start announces its intro like every other boss ---
 {
  HEAP_SESSION(s); openSusanoGate(s);
  require(s.startSusanoFight(1),"the Susano fight starts");
  require(has(s.ambientText,"The Susano Chicken:"),"the Susano intro line is announced at fight start");
  require(!has(s.ambientText,"Attempt"),"a first Susano attempt carries no memory line");
 }
 // --- A wipe records the defeat; the retry intro remembers it ---
 {
  HEAP_SESSION(s);
  require(s.startRegionalFight(BossId::KettleWarden,1),"the Kettle fight starts");
  require(!has(s.ambientText,"Attempt"),"a first attempt carries no memory line");
  skipIntro(s,1);
  s.regional->arena().players[0].health=0;
  s.step(idle(),1);
  require(!s.regionalActive(),"the wipe ends the fight");
  const auto& rec=s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)];
  require(rec.defeatCount==1,"the wipe records the defeat");
  require(!rec.defeated && rec.victoryCount==0,"a wipe records no victory");
  require(s.startRegionalFight(BossId::KettleWarden,1),"the retry starts");
  require(has(s.ambientText,"Attempt 2"),"the retry intro remembers the prior defeat");
 }
 // --- Golden wipe records best phase reached, not only victory ---
 {
  HEAP_SESSION(s); grantSeals(s);
  require(s.startGoldenRematch(1),"the rematch starts");
  skipIntro(s,1);
  // Drive the boss into phase 2 through damage, then wipe.
  s.regional->setBossHealth(s.regional->bossMaxHealth()/2);
  for(int t=0;t<200 && s.regionalActive() && s.regional->bossPhase()<2;++t) s.step(idle(),1);
  require(s.regionalActive() && s.regional->bossPhase()==2,"the rematch reaches phase 2");
  require(has(s.ambientText,"Phase 2"),"the phase transition is announced in the fight");
  s.regional->arena().players[0].health=0;
  s.step(idle(),1);
  require(!s.regionalActive(),"the wipe ends the rematch");
  const auto& rec=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
  require(rec.defeatCount==1,"the rematch wipe records the defeat");
  require(rec.bestPhase>=2,"best phase reached is recorded on a wipe, not only on victory");
 }
 std::cout<<"boss_roster_depth2: "<<checks<<" checks passed\n";
 return 0;
}
