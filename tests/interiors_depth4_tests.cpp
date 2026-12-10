// Interiors depth pass 4: shops as shops, honestly. The order arm
// must read as armed and walking away must cancel it; district shop
// results must state the party's actual heal and a buff replacement
// before it happens; the Miss Ramen eat label must not claim the
// ordering player's tray for whoever confirms; the Kuru counter
// states its controls; Betty's return prompt and the Technocopia
// elevator return name their state.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }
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
static void press(Session& s,unsigned slot,unsigned presence=1) {
 auto in=idle(); in[slot].interact=true; s.step(in,presence);
}
int main() {
 // 1. Order arm: prompt reads armed for the arming player only, and
 //    walking out of the shop trigger cancels the arm (the arm line
 //    promises "or walk away"), so a later press re-arms instead of
 //    starting a fight the player thought they declined.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon,3);
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::Glassbeak)].discovered=true;
  s.world.walkers[0]={kGlassGardenX,kGlassGardenZ};
  s.world.walkers[1]={kGlassGardenX,kGlassGardenZ};
  press(s,0,3);
  require(s.pendingBossChallenge.has_value(),"first Confirm arms the order");
  const std::string prompt=s.bossPromptLines(3);
  require(has(prompt,"Order armed"),"armed prompt says the order is armed");
  require(has(prompt,"walk away"),"armed prompt names the walk-away cancel");
  s.step(idle(),3);
  s.world.walkers[0]={-6.f,-6.f}; // arming player leaves the shop
  s.step(idle(),3);
  require(!s.pendingBossChallenge.has_value(),"walking away cancels the armed order");
  s.world.walkers[0]={kGlassGardenX,kGlassGardenZ};
  s.step(idle(),3); press(s,0,3);
  require(!s.regionalActive(),"press after walk-away re-arms, never starts the fight");
  require(s.pendingBossChallenge.has_value(),"press after walk-away arms again");
 }
 // 2. District shop heal note: the party's actual gains, not the
 //    pressing player's. Full presser plus hurt party is not
 //    "HP already full".
 require(districtShopHealNote(0,0)=="HP already full","all-full party reads full");
 require(districtShopHealNote(35,35)=="Party HP +35","uniform party heal stated once");
 require(districtShopHealNote(0,35)=="Party HP +0 to +35","mixed party heal states the range");
 require(districtShopHealNote(10,35)=="Party HP +10 to +35","capped party heal states the range");
 // 3. Buff replacement is stated before commitment: eating at a
 //    second shop silently replaced the active buff.
 require(districtShopBuffReplaceNote(ShopBuffKind::None,0,ShopBuffKind::GuardShield).empty(),"no active buff, no replacement note");
 require(districtShopBuffReplaceNote(ShopBuffKind::GuardShield,18000,ShopBuffKind::GuardShield).empty(),"same buff refresh needs no warning");
 const std::string note=districtShopBuffReplaceNote(ShopBuffKind::BonusXp,7200,ShopBuffKind::GuardShield);
 require(has(note,"replaces"),"replacement is named");
 require(has(note,"+20% XP Gain"),"the buff being lost is named");
 require(has(note,"2 min"),"the time being given up is named");
 // 4. Miss Ramen eat label: any present player confirms on their own
 //    tray, so the shared cursor label must not claim the ordering
 //    player's count. Tray lines above already list per-player counts.
 {
  Restaurant r; MissRamenInterior m;
  require(m.beginOrder(0),"miss order menu opens");
  r.diners[0].missTray[0]=2; r.diners[1].missTray[0]=0;
  m.orderCursor=MissRamenInterior::missLeaveAction()-kMissMenuCount; // eat item 0
  const std::string text=m.orderText(r,3);
  require(!has(text,"(have 2)"),"eat label does not claim the ordering player's tray count");
  require(has(text,"your tray"),"eat label says the confirming player's tray");
 }
 // 5. Kuru counter states its controls like the Miss menu does:
 //    stick chooses, Confirm acts, Dodge leaves.
 {
  Restaurant r;
  const std::string text=restaurantText(r,1);
  require(has(text,"Stick"),"counter names stick navigation");
  require(has(text,"Dodge"),"counter names the dodge exit");
 }
 // 6. Counter act() bounds: an invalid player or action is a no-op,
 //    never an out-of-bounds diner or a negative menu index.
 {
  Restaurant r; CounterAction out=CounterAction::None;
  require(r.act(-1,0,out)==MealResult::BadItem,"negative player rejected");
  require(r.act(12,0,out)==MealResult::BadItem,"player past the party rejected");
  require(r.act(0,-1,out)==MealResult::BadItem,"negative action rejected");
  require(r.act(0,kCounterActions+1,out)==MealResult::BadItem,"action past the menu rejected (kCounterActions is the Kaedama order)");
  require(out==CounterAction::None,"rejected actions fire nothing");
 }
 // 7. Betty's door prompt after the tour is a return visit, matching
 //    what the press actually does.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::SouthbridgeStreet);
  s.bettysExterior.sequenceComplete=true;
  s.bettysInterior.sequenceComplete=true;
  s.world.walkers[0]={kHurricaneBettysX,kHurricaneBettysZ};
  require(has(s.doorPromptLines(1),"return visit"),"Betty prompt names the return visit after the tour");
 }
 // 8. Technocopia elevator return notices night and completion like
 //    the lobby and floor 6 lines, and always names the lobby.
 require(has(technocopiaLobbyReturnLine(12,false),"lobby"),"elevator return names the lobby by day");
 require(has(technocopiaLobbyReturnLine(2,false),"night"),"elevator return notices the night");
 require(has(technocopiaLobbyReturnLine(12,true),"settled"),"elevator return names the settled city");
 std::cout<<"interiors_depth4: "<<checks<<" checks passed\n";
 return 0;
}
