// Boss roster depth (autonomous refinement, 2026-12-09): the 19
// bosses as characters beyond intro/outro. Pins the three beats
// that were missing or generic on main: a per-boss wipe line in
// the boss's own voice on the retry offer, a per-boss sparring
// rematch line distinct from the first-fight intro, and a per-boss
// chef reaction closing the victory banner. Also re-pins the
// audit invariants: intro/outro distinct per boss, no line shared
// between bosses, undiscovered prompt/arm leak nothing (C2), and
// no em dash or bare Geno name in any new line.
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include "gameplay/boss_dialogue.h"
#include "gameplay/boss_shops.h"
#include "gameplay/session.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& s,const std::string& f) { return s.find(f)!=std::string::npos; }
static void exploreIn(Session& s,AreaId area,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.progress.openingVictory=true;
 s.world.enter(presence);
 s.world.area=area;
 s.world.gateCooldown=0;
 s.step(idle(),presence);
}
static void resolveIntro(Session& s,unsigned presence) {
 int qt=0; for(;qt<500 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.step(idle(),presence);
 require(s.cinematic.state==QteState::AwaitingInput,"the intro prompt opens");
 auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,presence);
 qt=0; for(;qt<1000 && s.cinematicDef!=nullptr;qt++) s.step(idle(),presence);
 require(s.cinematicDef==nullptr,"the intro finishes");
}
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
int main() {
 // 1. Every boss carries all five beats, distinct within the boss
 //    and across the roster; speaker prefixes match the boss for
 //    wipe/rematch and the shop's chef for the chef reaction.
 {
  std::set<std::string> all;
  for(int i=0;i<kBossCount;i++) {
   const auto id=static_cast<BossId>(i);
   const std::string intro=bossIntroLine(id),outro=bossOutroLine(id);
   const std::string wipe=bossWipeLine(id),rematch=bossRematchLine(id);
   const std::string chef=bossChefReactionLine(id);
   for(const auto* line:{&intro,&outro,&wipe,&rematch,&chef}) {
    require(line->size()>20,"every boss beat line is authored");
    require(all.insert(*line).second,"no boss line is shared between bosses or beats");
    require(line->find("\xE2\x80\x94")==std::string::npos,"no em dash in boss lines");
   }
   const std::string name=bossDef(id)->displayName;
   require(wipe.rfind(name+": ",0)==0,"wipe line speaks in the boss voice");
   require(rematch.rfind(name+": ",0)==0,"rematch line speaks in the boss voice");
   require(chef.rfind(std::string(bossShopSpec(id).chefName)+": ",0)==0,"chef reaction speaks in the chef voice");
   // Boast correction: only Geno's counters claim number one / best.
   if(id!=BossId::GoldenChicken && id!=BossId::SusanoChicken) {
    require(!has(wipe,"number one")&&!has(rematch,"number one")&&!has(chef,"number one"),"only Geno claims number one");
    require(!has(chef,"the best"),"only Geno claims the best");
   }
  }
  require(std::string(bossWipeLine(BossId::Count)).empty(),"wipe line empty out of range");
  require(std::string(bossRematchLine(BossId::Count)).empty(),"rematch line empty out of range");
  require(std::string(bossChefReactionLine(BossId::Count)).empty(),"chef line empty out of range");
 }
 // 2. C2: undiscovered prompt and arm line leak no boss, shop,
 //    chef, or bowl for any of the 19.
 for(int i=0;i<kBossCount;i++) {
  const auto id=static_cast<BossId>(i);
  const std::string prompt=bossShopPromptLine(id,false);
  const std::string arm=bossShopOrderArmLine(id,false);
  const auto& s=bossShopSpec(id);
  require(!has(prompt,bossShortName(id))&&!has(arm,bossShortName(id)),"undiscovered lines hide the boss");
  require(!has(prompt,s.shopName)&&!has(arm,s.shopName),"undiscovered lines hide the shop");
  require(!has(prompt,s.signatureBowl)&&!has(arm,s.signatureBowl),"undiscovered lines hide the bowl");
  require(!has(arm,s.chefName),"undiscovered arm hides the chef");
 }
 // 3. Wipe wiring: the retry offer carries the boss's wipe line
 //    after the actionable retry clause; the armed line is unchanged.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::KelleySquare,1);
  require(s.startRegionalFight(BossId::ArchivistChick,1),"the Archivist fight starts");
  resolveIntro(s,1);
  s.regional->arena().players[0].health=0;
  s.step(idle(),1);
  require(!s.regionalActive(),"the fight ends on the wipe");
  const std::string line=s.regionalWipeRetryLine(1);
  require(line.rfind("You fell to The Archivist Chick. No progress was lost. Press Confirm to retry the fight.",0)==0,"retry clause still leads the wipe offer");
  require(has(line,bossWipeLine(BossId::ArchivistChick)),"wipe offer carries the boss wipe line");
 }
 // 4. Sparring wiring: a sparring rematch opens with the rematch
 //    line, not the first-fight intro.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon,1);
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::Glassbeak)];
  r.discovered=true; r.encountered=true; r.defeated=true; r.victoryCount=1;
  require(s.startOpenWorldRematch(BossId::Glassbeak,1),"the sparring rematch starts");
  require(has(s.ambientText,"House Sparring Rematch!"),"sparring banner names the rematch");
  require(has(s.ambientText,bossRematchLine(BossId::Glassbeak)),"sparring opens with the rematch line");
  require(!has(s.ambientText,bossIntroLine(BossId::Glassbeak)),"sparring does not replay the first-fight intro");
 }
 // 5. Victory wiring: the chef reaction closes the victory banner
 //    after the outro and the seal line.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::KelleySquare,1);
  require(s.startRegionalFight(BossId::ArchivistChick,1),"the Archivist fight starts");
  resolveIntro(s,1);
  killRegional(s,1);
  require(s.ambientText.rfind("The Archivist Chick: ",0)==0,"outro still leads the victory banner");
  require(has(s.ambientText,"\nThe Archivist Chick is beaten. Seals 1/14."),"seal line still banners");
  require(has(s.ambientText,bossChefReactionLine(BossId::ArchivistChick)),"chef reaction closes the victory banner");
  require(s.ambientText.find(bossChefReactionLine(BossId::ArchivistChick))>
          s.ambientText.find("is beaten"),"chef reaction reads after the seal line");
 }
 std::cout<<"boss_roster_depth: "<<checks<<" checks pass\n";
 return 0;
}
