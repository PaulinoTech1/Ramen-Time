// Batch F, leveling option A (Boss decision 2026-11-20 ~18:10 EST): the
// Miss Ramen errand pays 50 XP on completion, through the existing
// Session::awardXp entry point, keyed to the already-persisted monotonic
// RTMISSIN sequenceComplete flag. The grant fires exactly once, at the
// false-to-true transition in the Session Miss Ramen interact branch:
// errand 50 + first Chintan cook 25 + Mabel first service 25 = 100 XP =
// level 2 before the rematch. No save-format change: no new persisted
// field, no version bump, no migration. Curve, 1-point rule, D6, and the
// 400 stored-damage cap are untouched.
#include <algorithm>
#include <iostream>
#include <string>
#include <memory>
#include "gameplay/session.h"
#include "gameplay/miss_ramen_interior.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool ownsTechnique(const Session& s,int p,const char* id) { const int i=techniqueIndex(id); return i>=0 && (s.loadouts[static_cast<std::size_t>(p)].ownedTechniques&(1u<<static_cast<unsigned>(i)))!=0; }
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
// One Confirm press at the diner, with idle frames around it for the
// interact edge to re-arm (the exploration-guide test pattern).
static void pressAtDiner(Session& s,unsigned presence=1) {
 auto go=idle(); go[0].interact=true; s.step(go,presence);
 s.step(idle(),presence); s.step(idle(),presence);
}
// Playtest fix 2026-12-12: step inside, walk to June's counter, open
// the menu. The tour is the first menu item while incomplete.
static void enterMissMenu(Session& s,unsigned presence=1) {
 pressAtDiner(s,presence);
 require(s.shopVisit.active && s.shopVisit.isMiss(),"Confirm steps inside Miss Ramen");
 for(int t=0;t<400 && !s.shopVisit.nearCounter(0);t++) {
  auto in=idle(); in[0].z=-1.f; in[0].x=std::clamp(-s.shopVisit.x[0],-1.f,1.f); s.step(in,presence);
 }
 require(s.shopVisit.nearCounter(0),"walk to the counter inside");
 pressAtDiner(s,presence);
 require(s.shopVisit.menuOpen,"counter menu opens inside");
}
static void tourBeat(Session& s,unsigned presence=1) {
 // Cursor rests on the tour item (0) while the tour is incomplete.
 require(s.shopVisit.menuOpen && s.shopVisit.menuCursor==0,"tour item selected at the counter");
 pressAtDiner(s,presence);
}
// A session standing at the Miss Ramen diner with the exterior sequence
// done and the Chimney Rooster defeated (so no boss branch claims the
// press). The walker starts at the diner spot (-5,-2).
static void atDiner(Session& s,unsigned presence=1) {
 exploreIn(s,AreaId::SouthbridgeStreet,presence);
 s.missRamen.sequenceComplete=true;
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::ChimneyRooster)];
 r.discovered=true; r.encountered=true; r.bestPhase=1; r.defeated=true;
 s.world.walkers[0]={-5.f,-2.f};
 s.step(idle(),presence); // settle step: the first Confirm after
 // exploreIn is swallowed by the entry release hold (pre-existing;
 // every existing suite steps idle once before pressing).
}
int main() {
 // --- The errand pays 50 XP exactly once, to present players only. ---
 {
  HEAP_SESSION(s); atDiner(s,1);
  require(!s.missInterior.sequenceComplete,"the interior sequence starts incomplete");
  enterMissMenu(s,1);
  for(int i=0;i<4;i++) { tourBeat(s,1); require(s.levels[0].xp==0,"no XP before the fifth interior beat"); }
  require(s.missInterior.interactionsThisVisit==4,"four tour selections banked four beats");
  tourBeat(s,1);
  require(s.missInterior.sequenceComplete,"the fifth tour selection completes the interior sequence");
  require(s.levels[0].xp==50 && s.levels[0].level==1,"completion pays 50 XP to the present player");
  require(s.levels[1].xp==0,"an absent player earns nothing");
  // Ordering is already open at the counter; it pays nothing more.
  require(s.shopVisit.menuOpen,"the counter menu stays open for ordering after the tour");
  require(s.levels[0].xp==50,"ordering after the tour pays no XP");
  for(int i=0;i<10;i++) s.step(idle(),1);
  require(s.levels[0].xp==50,"idle frames after completion pay no XP");
 }
 // --- Presence: every present player earns, absent players earn nothing. ---
 {
  HEAP_SESSION(s); atDiner(s,15);
  enterMissMenu(s,15);
  for(int i=0;i<5;i++) tourBeat(s,15);
  require(s.missInterior.sequenceComplete,"the errand completes for a four-player party");
  for(int p=0;p<4;p++) require(s.levels[static_cast<std::size_t>(p)].xp==50,"each present player banks 50 XP");
  for(int p=4;p<12;p++) require(s.levels[static_cast<std::size_t>(p)].xp==0,"absent slots bank nothing");
  HEAP_SESSION(t); atDiner(t,5); // players 0 and 2 only
  enterMissMenu(t,5);
  for(int i=0;i<5;i++) tourBeat(t,5);
  require(t.levels[0].xp==50 && t.levels[2].xp==50 && t.levels[1].xp==0 && t.levels[3].xp==0,"a sparse presence pays only its own players");
 }
 // --- The full entry path totals 100 XP: errand + Chintan + Mabel. ---
 {
  HEAP_SESSION(s); atDiner(s,1);
  enterMissMenu(s,1);
  for(int i=0;i<5;i++) tourBeat(s,1);
  require(s.levels[0].xp==50,"the errand pays the first 50 XP");
  // First Chintan bowl (house lesson): 25 XP, once per broth.
  s.cooking.completedBroth=22; // chintan_broth
  s.cooking.completedWasHouseLesson=true;
  s.cooking.evaluation.overall=90;
  s.grantCookingRewards(1);
  require(s.levels[0].xp==75 && s.levels[0].level==1,"the first Chintan cook adds 25 XP");
  // Mabel's first satisfied service (Chintan + Shio, Solid or better): 25 XP.
  s.customer.orderState=2; // clarified order
  s.lastCookedBroth=22; s.lastCookedTare=1; // Chintan + Shio
  s.cooking.evaluation.overall=90;
  s.serveCustomerBowl(1);
  require(s.levels[0].level==2 && s.levels[0].xp==0,"errand + cook + serve total 100 XP: level 2");
  require(ownsTechnique(s,0,"tare_reduction"),"level 2 unlocks Tare Reduction through the errand path");
  require(ownsTechnique(s,0,"broth_emulsification"),"level 2 unlocks Broth Emulsification through the errand path");
 }
 // --- Restore: a completed errand never re-grants on load or stepping. ---
 {
  MissRamenInterior done;
  for(int i=0;i<5;i++) require(done.interact(0,0,1),"the fixture interior takes five beats");
  require(done.sequenceComplete,"the fixture interior completed");
  const auto saved=saveMissRamenInterior(done);
  HEAP_SESSION(s); atDiner(s,1);
  require(s.restoreMissInterior(saved),"the completed interior record restores");
  require(s.missInterior.sequenceComplete,"the restored interior is complete");
  for(int i=0;i<10;i++) s.step(idle(),1);
  require(s.levels[0].xp==0,"stepping a restored completed errand pays no XP");
  pressAtDiner(s,1);
  require(s.levels[0].xp==0,"pressing a restored completed errand pays no XP");
 }
 // --- Restore: a pre-completion save still grants when completed after. ---
 {
  MissRamenInterior almost;
  for(int i=0;i<4;i++) require(almost.interact(0,0,1),"the fixture interior takes four beats");
  require(!almost.sequenceComplete,"the fixture interior is one beat short");
  const auto saved=saveMissRamenInterior(almost);
  HEAP_SESSION(s); atDiner(s,1);
  require(s.restoreMissInterior(saved),"the almost-done interior record restores");
  require(s.missInterior.interactionsThisVisit==4,"the restored interior keeps its four beats");
  enterMissMenu(s,1);
  tourBeat(s,1);
  require(s.missInterior.sequenceComplete && s.levels[0].xp==50,"completing after a restore pays the 50 XP once");
  require(s.levels[0].xp==50,"no second grant after the restored completion");
 }
 // --- The grant amount is the named constant, and the arithmetic holds. ---
 {
  require(kMissRamenErrandXp==50,"the errand grant is 50 XP");
  require(kMissRamenErrandXp+kCookingFirstBowlXp+kCustomerFirstServiceXp==100,"errand + Chintan + Mabel total exactly 100 XP");
  require(xpForLevel(1)==100,"level 2 costs exactly 100 XP");
 }
 std::cout<<"errand_xp: "<<checks<<" checks passed\n";
 return 0;
}
