// Post-fight carry-through (area-access audit D3). A regional fight
// ends back in live exploration with the walkers exactly where the
// fight started and the gate cooldown frozen at whatever it was
// (normally 0: it never ticks during a fight). The victory tail only
// required release, so the next exploration tick travelled a party
// standing in a freshly opened gate zone with zero input; the Chalk
// Comb trigger fully covers the Common south gate, so this was the
// default outcome there. The fix re-arms travel()'s own 30-tick gate
// cooldown in both stepRegionalFight tails (victory and wipe), the
// same disarm every other transition uses. Gates now also require a
// fresh Confirm press to cross, so zero-input travel is gone by
// construction; the window still matters because it blocks a Confirm
// press during the window, and travel after the window needs the
// press. These tests pin the fix through the real fight paths: the
// audit repro, a lens gate, both tails, the Golden rematch and Susano
// (same tails), the double guard, restore and disconnect interplay,
// and the preserved behaviors (a Confirm press travels after the
// window, the opening-fight and Convergence exclusions, which need no
// change and get none).
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
// Session is 16680 bytes; heap-allocate every test Session (C9-2).
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static void grantSeals(Session& s) {
 for(const auto& def:kBossDefs) if(std::string(def.tier)=="regional") { auto& r=s.bossProgress.bosses[static_cast<std::size_t>(def.id)]; r.defeated=true; r.encountered=true; r.bestPhase=1; }
}
// Force a victory through the real stepRegionalFight tail: bypass the
// entrance cinematic (the boss_scaling precedent), drop the boss to 0
// HP, and step until the fight ends. Players are topped up each tick so
// a multi-phase transition cannot wipe the party first; the test forces
// the victory tail, not a fair fight.
static void winFight(Session& s,unsigned presence) {
 s.regionalCinematicDoneThisFight=true;
 for(int t=0;t<300 && s.regionalActive();t++) {
  s.regional->setBossHealth(0);
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) s.regional->arena().players[i].health=100;
  s.step(idle(),presence);
 }
 require(!s.regionalActive(),"the forced victory ends the fight");
}
// Force a wipe through the real tail: every present player at 0 HP.
static void wipeFight(Session& s,unsigned presence) {
 s.regionalCinematicDoneThisFight=true;
 for(int t=0;t<5 && s.regionalActive();t++) {
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) s.regional->arena().players[i].health=0;
  s.step(idle(),presence);
 }
 require(!s.regionalActive(),"the forced wipe ends the fight");
}
// Step idle ticks and require the area to hold for exactly the grace
// window: 29 ticks at cooldown 30..2, then the 30th tick (cooldown 0)
// travels on a Confirm press from a player standing at a gate, and
// re-arms the cooldown. A Confirm press mid-window must not travel:
// the window holds against a press, not just against idle input.
// The press comes only from players standing in a gate zone, so a
// second walker elsewhere (the convergence circle, the shallows)
// cannot spend it on an interaction instead. Returns true when the
// party travelled on the 30th tick.
static bool holdsWindowThenTravels(Session& s,unsigned presence,AreaId start,AreaId dest) {
 auto gatePress=[&]() {
  auto go=idle();
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && s.world.gateSide(i)!=0) go[i].interact=true;
  return go;
 };
 for(int t=0;t<29;t++) {
  // The mid-window press replaces one idle tick, so the window is
  // still exactly 29 steps before the cooldown check below.
  if(t==14) s.step(gatePress(),presence);
  else s.step(idle(),presence);
  if(s.world.area!=start) { std::cerr<<"holdsWindow: travelled early at t="<<t<<" cooldown="<<s.world.gateCooldown<<"\n"; return false; }
 }
 if(s.world.gateCooldown!=1) { std::cerr<<"holdsWindow: cooldown="<<s.world.gateCooldown<<" pos="<<s.world.walkers[0].x<<","<<s.world.walkers[0].z<<" gateSide="<<s.world.gateSide(0)<<"\n"; return false; }
 s.step(gatePress(),presence);
 // A street-gate crossing re-arms 15 ticks (4607abd); the fight-end
 // tail above it still re-arms 30.
 if(!(s.world.area==dest && s.world.gateCooldown==15)) std::cerr<<"holdsWindow: final area="<<static_cast<int>(s.world.area)<<" cooldown="<<s.world.gateCooldown<<" pos="<<s.world.walkers[0].x<<","<<s.world.walkers[0].z<<" gateSide="<<s.world.gateSide(0)<<"\n";
 return s.world.area==dest && s.world.gateCooldown==15;
}
int main() {
 // --- The audit repro: Chalk Comb victory at the Common south gate ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::WorcesterCommon,1);
  s.step(idle(),1); // clear the post-enter hold
  s.world.walkers[0]={0.f,9.28f};
  require(s.world.nearGeometryHall(0) && s.world.nearGate(0),"the walker stands in the trigger and the gate zone at once");
  auto press=idle(); press[0].interact=true; s.step(press,1); // step inside the shop
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
  s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // counter menu, order
  require(s.regionalActive() && s.regional->id()==BossId::ChalkComb,"the press starts the Chalk Comb fight from the gate zone");
  winFight(s,1);
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::ChalkComb)].defeated,"victory records the Chalk Comb defeat");
  require(s.world.area==AreaId::WorcesterCommon,"the victory step itself does not travel");
  require(s.world.gateCooldown==30,"the victory tail re-arms the 30-tick gate cooldown");
  require(holdsWindowThenTravels(s,1,AreaId::WorcesterCommon,AreaId::NorwichStreet),"29 idle ticks hold the party; a Confirm press on the 30th travels and re-arms the cooldown");
 }
 // --- A lens gate: the Kettle Warden at the Canal east gate ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::Canal,1);
  s.step(idle(),1);
  s.world.walkers[0]={6.f,-0.8f};
  require(s.world.nearPressureHouse(0) && s.world.nearGate(0),"the walker stands in the trigger/gate lens");
  auto press=idle(); press[0].interact=true; s.step(press,1); // step inside the shop
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
  s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // counter menu, order
  require(s.regionalActive() && s.regional->id()==BossId::KettleWarden,"the press starts the Kettle fight from the lens");
  winFight(s,1);
  require(s.world.gateCooldown==30,"the lens victory re-arms the cooldown");
  require(holdsWindowThenTravels(s,1,AreaId::Canal,AreaId::KelleySquare),"the lens victory holds the window, then travels");
 }
 // --- The wipe tail: the guard still holds its gate after the window ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::WorcesterCommon,1);
  s.world.walkers[0]={0.f,9.28f};
  require(s.startRegionalFight(BossId::ChalkComb,1),"the Chalk Comb fight starts");
  wipeFight(s,1);
  require(!s.bossProgress.bosses[static_cast<std::size_t>(BossId::ChalkComb)].defeated,"a wipe records no defeat");
  require(s.world.gateCooldown==30,"the wipe tail re-arms the cooldown");
  for(int t=0;t<60;t++) s.step(idle(),1);
  require(s.world.area==AreaId::WorcesterCommon,"a wipe never carries the party through a living guard's gate");
  require((s.world.gateBlockMask&(1u<<2))!=0,"the south-gate block survives the wipe");
 }
 // --- The wipe tail matters beyond the guard's own gate: a second
 // walker in an open gate would have travelled on the wipe tick. ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::QuinsigamondLake,3);
  s.world.walkers[0]={kLakeShallowsX,kLakeShallowsZ};
  s.world.walkers[1]={-6.5f,0.f};
  require(s.world.nearLakeShallows(0),"player 1 stands in the shallows");
  require(s.world.gateSide(1)==-1,"player 2 stands in the open west gate zone");
  require(s.startRegionalFight(BossId::BrineMatriarch,3),"the Brine fight starts");
  wipeFight(s,3);
  require(s.world.gateCooldown==30,"the non-guard wipe re-arms the cooldown");
  require(holdsWindowThenTravels(s,3,AreaId::QuinsigamondLake,AreaId::SouthbridgeStreet),"the wipe holds the window; the open gate then carries the party");
 }
 // --- The Golden rematch rides the same tail. Its trigger overlaps
 // the open Market west gate, and since 61ff314 (the west-gate
 // soft-lock fix) the overlap belongs to the gate: the rematch starts
 // from its trigger clear of the gate zone. ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::Market,1);
  grantSeals(s);
  s.step(idle(),1);
  s.world.walkers[0]={-6.2f,-0.6f};
  require(s.world.nearGoldenRematch(0) && s.world.nearGate(0),"the walker stands in the rematch/gate lens");
  require(s.bossChallengeAt(0)==BossId::Count,"in the lens the gate wins: no rematch challenge");
  s.world.walkers[0]={kGoldenRematchX,kGoldenRematchZ};
  require(s.world.nearGoldenRematch(0) && !s.world.nearGate(0),"the rematch trigger centre is clear of the gate zone");
  auto press=idle(); press[0].interact=true; s.step(press,1); // step inside the shop
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
  s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // counter menu, order
  require(s.regionalActive() && s.regional->id()==BossId::GoldenChicken,"the press starts the Golden rematch from its trigger");
  require(s.regional->bossHealth()==1200,"solo rematch has 1200 HP");
  winFight(s,1);
  const auto& gold=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
  require(gold.defeated && gold.bestPhase==3,"the rematch victory records defeat at phase 3");
  require(s.world.gateCooldown==30,"the rematch victory re-arms the cooldown");
  // The rematch is repeatable by design (startGoldenRematch), so a
  // Confirm press inside its trigger would start it again instead of
  // travelling. Step clear of the trigger, staying in the gate zone,
  // so the window test presses a gate, not a fight.
  s.world.walkers[0]={-6.5f,0.f};
  require(s.world.nearGate(0) && !s.world.nearGoldenRematch(0),"the walker stands in the gate zone, clear of the rematch trigger");
  require(holdsWindowThenTravels(s,1,AreaId::Market,AreaId::PortlandStreet),"the rematch victory holds the window, then travels");
 }
 // --- Susano rides the same tail; the shape arrives via a second
 // walker in an open gate (the circle itself is clear of gates). ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::WorcesterCommon,3);
  grantSeals(s);
  { auto& gld=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)]; gld.defeated=true; gld.encountered=true; gld.bestPhase=3; }
  s.domain.domainUnlocked=true; s.domain.domainActivatedOnFinalGolden=true; s.domain.domainLastSpentDay=1;
  require(susanoGateOpen(s.bossProgress,s.domain),"the secret gate is open");
  s.world.walkers[0]={5.f,-2.f};
  s.world.walkers[1]={6.5f,0.f};
  require(s.world.gateSide(1)==1,"player 2 stands in the east gate zone (Glassbeak beaten, gate open)");
  require(s.startSusanoFight(3),"the Susano fight starts");
  winFight(s,3);
  require(s.bossProgress.susanoDefeated,"the Susano victory records the defeat");
  require(s.world.gateCooldown==30,"the Susano victory re-arms the cooldown");
  // The Fifth Bowl epilogue (LIVING-WORCESTER-2 Phase 6) holds the world
  // until the party leaves it; Dodge returns to Worcester. The window
  // starts once exploration resumes.
  require(s.epilogue.active,"the Susano victory opens the Fifth Bowl epilogue");
  s.step(idle(),3); // release the buttons held when it opened
  { auto back=idle(); back[0].dodge=true; s.step(back,3); }
  require(!s.epilogue.active && s.world.gateCooldown==30,"Dodge closes the epilogue; the world waited behind it");
  require(holdsWindowThenTravels(s,3,AreaId::WorcesterCommon,AreaId::PortlandStreet),"the Susano victory holds the window, then travels");
  // A Susano wipe records the best stage and re-arms too.
  HEAP_SESSION(w);
  exploreIn(w,AreaId::WorcesterCommon,1);
  grantSeals(w);
  { auto& gld=w.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)]; gld.defeated=true; gld.encountered=true; gld.bestPhase=3; }
  w.domain.domainUnlocked=true; w.domain.domainActivatedOnFinalGolden=true; w.domain.domainLastSpentDay=1;
  require(w.startSusanoFight(1),"the Susano fight starts for the wipe");
  wipeFight(w,1);
  require(!w.bossProgress.susanoDefeated && w.world.gateCooldown==30,"a Susano wipe re-arms the cooldown with no defeat recorded");
 }
 // --- The double guard: Census victory still faces the Lantern Fowl;
 // the Lantern victory opens the gate after the window. ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::PortlandStreet,1);
  s.step(idle(),1);
  s.world.walkers[0]={-6.2f,0.8f};
  require(s.world.nearLedgerOffice(0) && s.world.nearGate(0),"the walker stands in the Census/gate lens");
  auto press=idle(); press[0].interact=true; s.step(press,1); // step inside the shop
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
  s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // counter menu, order
  require(s.regionalActive() && s.regional->id()==BossId::CensusHen,"the press starts the Census Hen fight");
  winFight(s,1);
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::CensusHen)].defeated,"the Census Hen falls");
  require(s.world.gateCooldown==30,"the Census victory re-arms the cooldown");
  for(int t=0;t<60;t++) s.step(idle(),1);
  require(s.world.area==AreaId::PortlandStreet,"the Lantern Fowl still holds the gate after the window");
  require((s.world.gateBlockMask&1u)!=0,"the west-gate block survives the Census victory");
  s.world.walkers[0]={-6.2f,-0.8f};
  require(s.world.nearLanternHouse(0) && s.world.nearGate(0),"the walker stands in the Lantern/gate lens");
  s.step(idle(),1);
  press=idle(); press[0].interact=true; s.step(press,1); // step inside the shop
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
  s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // counter menu, order
  require(s.regionalActive() && s.regional->id()==BossId::LanternFowl,"the press starts the Lantern Fowl fight");
  winFight(s,1);
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::LanternFowl)].defeated,"the Lantern Fowl falls");
  require(holdsWindowThenTravels(s,1,AreaId::PortlandStreet,AreaId::WorcesterCommon),"the second victory holds the window, then opens the gate");
 }
 // --- Restore interplay: the cooldown is transient, never saved, and
 // every restore re-arms it; a victory save restores disarmed. ---
 {
  DistrictWorld w; w.enter(1); w.walkers[0]={6.5f,0.f}; w.gateCooldown=0;
  const std::string unsaved=saveWorld(w);
  w.gateCooldown=30;
  require(saveWorld(w)==unsaved,"the gate cooldown is not serialized");
  DistrictWorld loaded;
  require(loadWorld(unsaved,loaded),"the world record loads");
  require(loaded.gateCooldown==30,"a restore always re-arms the 30-tick cooldown");
  require(loaded.walkers[0].x==6.5f && loaded.walkers[0].z==0.f,"a restore keeps the walker in the gate zone");
  // A lone restored world holds the window, then travels on a Confirm
  // press once the window expires.
  for(int t=0;t<29;t++) { loaded.step(idle(),1); require(loaded.area==AreaId::Market,"a restored party holds the window"); }
  { auto go=idle(); go[0].interact=true; loaded.step(go,1); }
  require(loaded.area==AreaId::Canal && loaded.gateCooldown==15,"a restored party travels on a Confirm press once the window expires");
  // Victory, then save, then restore through the production restore
  // path: still disarmed, guard state rebuilt from the records.
  HEAP_SESSION(s);
  exploreIn(s,AreaId::WorcesterCommon,1);
  s.world.walkers[0]={0.f,9.28f};
  require(s.startRegionalFight(BossId::ChalkComb,1),"the Chalk Comb fight starts for the restore case");
  winFight(s,1);
  // exploreIn teleports without marking the area visited; travel would
  // mark it, and a save must be valid to restore. Mark it as travel does.
  s.world.visited|=(1u<<static_cast<unsigned>(AreaId::WorcesterCommon)); s.world.visits[static_cast<std::size_t>(AreaId::WorcesterCommon)]=1;
  const std::string saved=saveWorld(s.world);
  const std::string savedBoss=saveBossProgress(s.bossProgress);
  HEAP_SESSION(r);
  exploreIn(r,AreaId::WorcesterCommon,1);
  require(r.restoreWorldState(saved),"the post-victory world record restores");
  require(r.restoreBossProgress(savedBoss),"the post-victory boss record restores");
  require(r.world.gateCooldown==30,"the restored post-victory world is disarmed");
  require((r.world.gateBlockMask&(1u<<2))==0,"the restored south gate is rebuilt open (Chalk beaten)");
  require((r.world.gateBlockMask&(1u<<1))==(1u<<1),"the restored living Glassbeak still holds the east gate (RT-13 grid: the Common has no west gate)");
  for(int t=0;t<29;t++) { r.step(idle(),1); require(r.world.area==AreaId::WorcesterCommon,"the restored party holds the window"); }
  { auto go=idle(); go[0].interact=true; r.step(go,1); }
  require(r.world.area==AreaId::NorwichStreet,"the restored party travels on a Confirm press once the window expires");
 }
 // --- Disconnect interplay: a disconnected teammate neither triggers
 // travel nor clears the window; reconnecting mid-window keeps the
 // countdown running. ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::WorcesterCommon,3);
  s.world.walkers[0]={0.f,9.28f};
  s.world.walkers[1]={0.f,0.f};
  require(s.startRegionalFight(BossId::ChalkComb,3),"the Chalk Comb fight starts at 2 players");
  s.regionalCinematicDoneThisFight=true;
  s.regional->setBossHealth(0);
  Inputs fightIn=idle(); fightIn[1].connected=false;
  for(unsigned i=0;i<12;i++) s.regional->arena().players[i].health=100;
  s.step(fightIn,3);
  require(!s.regionalActive() && s.world.gateCooldown==30,"victory with a disconnected player re-arms the cooldown");
  for(int t=0;t<10;t++) { s.step(fightIn,3); require(s.world.area==AreaId::WorcesterCommon,"the disconnected window holds"); }
  require(s.world.gateCooldown==20,"ten disconnected ticks count the cooldown down to 20");
  Inputs back=idle();
  s.step(back,3);
  require(s.world.gateCooldown==19,"reconnecting mid-window keeps the countdown running");
  for(int t=0;t<18;t++) s.step(idle(),3);
  require(s.world.area==AreaId::WorcesterCommon,"the reconnected party holds the rest of the window");
  { auto go=idle(); go[0].interact=true; s.step(go,3); }
  require(s.world.area==AreaId::NorwichStreet,"the reconnected party travels on a Confirm press once the window expires");
 }
 // --- The fix delays travel, it never disables it: walking away and
 // back across a freshly opened gate still travels on a Confirm press. ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::WorcesterCommon,1);
  s.world.walkers[0]={0.f,9.28f};
  require(s.startRegionalFight(BossId::ChalkComb,1),"the Chalk Comb fight starts");
  winFight(s,1);
  s.world.walkers[0]={0.f,0.f}; // walk away during the window
  for(int t=0;t<30;t++) s.step(idle(),1);
  require(s.world.area==AreaId::WorcesterCommon && s.world.gateCooldown==0,"walking away holds the party and the window expires");
  s.world.walkers[0]={0.f,9.28f}; // walk back into the open gate
  { auto go=idle(); go[0].interact=true; s.step(go,1); }
  require(s.world.area==AreaId::NorwichStreet,"pressing Confirm back in an open gate travels");
  // Plain world travel is untouched: enter, drain, walk in, press Confirm, travel.
  DistrictWorld w; w.enter(1);
  for(int t=0;t<20;t++) w.step(idle(),1);
  require(w.gateCooldown==0,"the enter cooldown drains");
  w.walkers[0]={6.5f,0.f};
  { auto go=idle(); go[0].interact=true; w.step(go,1); }
  require(w.area==AreaId::Canal && w.gateCooldown==15,"pressing Confirm in an open gate travels and re-arms the 15-tick street-gate cooldown");
 }
 // --- Exclusions, pinned unchanged. The opening fight starts from
 // returnMarket (exploring=false, cooldown 12) and exploration resumes
 // only through enter (cooldown 12), so no next-tick shape exists. ---
 {
  DistrictWorld w; w.enter(1);
  w.returnMarket();
  require(!w.exploring && w.gateCooldown==12,"returnMarket disarms with a 12-tick cooldown");
  w.enter(1);
  require(w.exploring && w.gateCooldown==12,"enter disarms with a 12-tick cooldown");
  HEAP_SESSION(s);
  s.startHungryFight(1);
  require(!s.world.exploring && s.world.gateCooldown==12,"the hungry rematch starts from returnMarket");
 }
 // --- The Convergence is no fight: offering a bowl touches neither
 // the cooldown nor the area, and starts no encounter. ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::WorcesterCommon,1);
  grantSeals(s);
  { auto& gld=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)]; gld.defeated=true; gld.encountered=true; gld.bestPhase=3; }
  for(int t=0;t<25;t++) s.step(idle(),1); // drain the enter cooldown
  require(s.world.gateCooldown==0,"the enter cooldown is drained");
  { float dx,dz; Convergence::seatOffset(0,dx,dz); s.world.walkers[0]={5.f+dx,-2.f+dz}; } // E3: first bowl seat
  require(s.world.nearConvergenceCircle(0),"the walker stands at the convergence circle");
  auto press=idle(); press[0].interact=true; s.step(press,1); // step inside the shop
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
  s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // counter menu, order
  require(s.convergence.stepsDone==1,"the press offers the first Convergence bowl");
  require(s.world.gateCooldown==0 && s.world.area==AreaId::WorcesterCommon,"the Convergence touches neither the cooldown nor the area");
  require(!s.regionalActive(),"the Convergence starts no fight");
 }
 std::cout<<"fight_end_travel checks="<<checks<<" PASS\n";
 return 0;
}
