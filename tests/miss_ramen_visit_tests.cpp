// Miss Ramen interior visit (playtest fix 2026-12-12): Boss complaint
// verbatim: "Ms. Ramen doesn't feel like a ramen shop. You should be
// able to enter inside". Confirm at the diner after the exterior
// sequence steps into a walkable interior (bossShopInterior geometry,
// June behind the counter); the player walks to the counter, orders
// from the menu cursor, and walks out the south door to leave.
// Ordering is available after the exterior sequence with the tour
// optional (design default b); errand XP still pays 50 exactly at
// tour completion. Transient state only: street walkers never move
// while inside, so a save mid-visit loads on the street.
#include <cmath>
#include <bit>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/voice_text.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }
static void exploreIn(Session& s,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.progress.openingVictory=true;
 s.world.enter(presence);
 s.world.area=AreaId::SouthbridgeStreet;
 s.world.gateCooldown=0;
 s.missRamen.sequenceComplete=true;
 s.bossProgress.bosses[static_cast<std::size_t>(BossId::ChimneyRooster)].defeated=true;
 s.world.walkers[0]={kMissRamenX,kMissRamenZ};
 s.step(idle(),presence);
}
static void press(Session& s,unsigned slot=0,unsigned presence=1) {
 auto in=idle(); in[slot].interact=true; s.step(in,presence); s.step(idle(),presence);
}
static void walk(Session& s,float x,float z,int ticks,unsigned slot=0,unsigned presence=1) {
 for(int t=0;t<ticks && s.shopVisit.active;t++) { auto in=idle(); in[slot].x=x; in[slot].z=z; s.step(in,presence); }
}
static void walkToCounter(Session& s,unsigned slot=0,unsigned presence=1) {
 for(int t=0;t<400 && s.shopVisit.active && !s.shopVisit.nearCounter(slot);t++) {
  auto in=idle();
  in[slot].x=std::clamp(-s.shopVisit.x[slot],-1.f,1.f);
  in[slot].z=-1.f;
  s.step(in,presence);
 }
}
static void navTo(Session& s,int cursor,unsigned presence=1) {
 for(int t=0;t<40 && s.shopVisit.menuOpen && s.shopVisit.menuCursor!=cursor;t++) {
  auto in=idle(); in[0].z=1.f; s.step(in,presence); s.step(idle(),presence);
 }
}
// Play-test 2026-12-13: the errand is cooking June's #812, not a tour. Drives the cooking modal:
// Confirm through each choice, hold Confirm to keep the pot in the band, Confirm on Done to close.
static void cookOpenBowl(Session& s,unsigned presence=1) {
 const auto tap=[&]() { auto in=idle(); in[0].interact=true; s.step(in,presence); s.step(idle(),presence); };
 for(int guard=0;guard<4000 && s.cooking.open && s.cooking.stage!=CookingStage::Done;guard++) {
  if(s.cooking.stage==CookingStage::Heat) { auto h=idle(); if(s.cooking.temperature<88) h[0].interact=true; s.step(h,presence); }
  else tap();
 }
 if(s.cooking.open && s.cooking.stage==CookingStage::Done) tap();
}
int main() {
 // 1. Entry: one Confirm steps inside; street position untouched;
 //    spawn inside the door, clear of furniture, June named behind
 //    the counter; the room carries counter/menu/stools/shopkeeper.
 {
  HEAP_SESSION(s); exploreIn(s);
  const float streetX=s.world.walkers[0].x,streetZ=s.world.walkers[0].z;
  press(s);
  require(s.shopVisit.active && s.shopVisit.isMiss(),"Confirm at the diner steps inside Miss Ramen");
  require(s.world.walkers[0].x==streetX && s.world.walkers[0].z==streetZ,"street walker untouched while inside (save loads on street)");
  require(s.shopVisit.z[0]>3.f && s.shopVisit.z[0]<kShopVisitDoorZ,"spawn just inside the south door");
  require(has(s.ambientText,"June is behind the counter"),"June behind the counter on entry");
  require(speakableText(s,1).empty(),"walking into the diner does not speak June?s greeting");
  require(has(s.ambientText,"Walk to the counter"),"entry prompt teaches walk-to-counter");
  const auto boxes=shopVisitInteriorBoxes(s.shopVisit);
  bool counter=false,menu=false,stool=false,keeper=false;
  for(const auto& b:boxes) {
   counter|=b.kind==ShopInteriorKind::Counter;
   menu|=b.kind==ShopInteriorKind::MenuBoard;
   stool|=b.kind==ShopInteriorKind::Stool;
   keeper|=b.kind==ShopInteriorKind::Shopkeeper && b.z<-4.6f;
  }
  require(counter&&menu&&stool&&keeper,"interior geometry: counter, menu board, stools, shopkeeper behind counter");
  require(s.inInterior() && !s.outdoors(),"inside reads as interior (no rain indoors)");
  require(s.bossPromptLines(1).empty() && s.doorPromptLines(1).empty(),"street prompts suppressed inside");
 }
 // 2. Walkable space + collision: the counter blocks the kitchen;
 //    walls clamp; tables block; the whole floor is reachable.
 {
  HEAP_SESSION(s); exploreIn(s); press(s);
  walkToCounter(s);
  require(s.shopVisit.nearCounter(0),"player walks from door to counter");
  require(s.shopVisit.walkCycles[0].weight>0.f && s.shopVisit.walkCycles[0].facingZ<0.f,"steps indoors drive the walking pose");
  const float stoppedPhase=s.shopVisit.walkCycles[0].phase;
  for(int tick=0;tick<6;tick++) s.step(idle(),1);
  require(s.shopVisit.walkCycles[0].weight==0.f && s.shopVisit.walkCycles[0].phase==stoppedPhase,"standing still settles the pose without advancing the stride");
  walk(s,0.f,-1.f,120);
  require(s.shopVisit.z[0]>-4.2f,"counter collision keeps the player out of the kitchen");
  walk(s,-1.f,0.f,300);
  require(s.shopVisit.x[0]>=-kShopVisitHalfWidth-0.001f,"west wall clamps");
  walk(s,1.f,1.f,40); walk(s,1.f,-1.f,200);
  require(s.shopVisit.x[0]<=kShopVisitHalfWidth+0.001f && s.shopVisit.z[0]>-4.2f,"east side reachable, kitchen still blocked");
 }
 // 3. Ordering before the tour (default b): menu at counter, order
 //    the #812, eat it, tour still incomplete, no XP moved.
 {
  HEAP_SESSION(s); exploreIn(s); press(s); walkToCounter(s);
  press(s);
  require(s.shopVisit.menuOpen,"Confirm at the counter opens the menu cursor");
  require(has(s.ambientText,"Cook the #812 with June"),"tour offered as an optional menu item");
  require(has(s.ambientText,"JUNE"),"June speaks at the counter");
  announceVoiceFrame(s,1);
  require(s.voice.text==s.shopVisitGreeting(1),"Confirm at the counter reads June?s greeting without the menu");
  const auto greetingSequence=s.voice.sequence;
  announceVoiceFrame(s,1);
  require(s.voice.sequence==greetingSequence,"idle frames do not repeat June?s greeting");
  const int tickets0=s.meal.diners[0].tickets;
  navTo(s,1); // order #812 (tour item is cursor 0)
  require(has(s.ambientText,"Order"),"cursor label names the order action");
  press(s);
  // 46c833ce: ordering eats the bowl at once, so nothing reaches the tray.
  require(s.meal.diners[0].missTray[0]==0 && s.meal.diners[0].tickets==tickets0-4 && s.meal.diners[0].fullness>0,"ordering the #812 at the counter eats it at once for 4 tickets");
  require(!s.missInterior.sequenceComplete && s.levels[0].xp==0,"ordering before the tour pays no errand XP and skips no tour state");
  // 46c833ce: eating is part of the order, so there is no separate eat step.
  // Dodge backs away from the counter without leaving the shop.
  auto dg=idle(); dg[0].dodge=true; s.step(dg,1); s.step(idle(),1);
  require(s.shopVisit.active && !s.shopVisit.menuOpen,"Dodge closes the menu, stays inside");
 }
 // 4. Cooking the #812 with June (play-test 2026-12-13) completes the errand and pays the
 //    errand's 50 XP exactly once, on the finished bowl.
 {
  HEAP_SESSION(s); exploreIn(s); press(s); walkToCounter(s); press(s);
  navTo(s,0); press(s);
  require(s.cooking.open && s.cooking.missRamenEntry,"the menu item opens June's stove");
  require(has(cookingText(s.cooking,1),"COOKING AT MISS RAMEN"),"the stove is June's, not the Kuru Kuru counter");
  require(!s.missInterior.sequenceComplete && s.levels[0].xp==0,"no errand credit before the bowl is finished");
  cookOpenBowl(s);
  require(!s.cooking.open && s.shopVisit.active,"the finished bowl closes the stove; the party is still inside");
  require(s.missInterior.sequenceComplete,"the finished #812 completes the errand");
  require(s.levels[0].xp==kMissRamenErrandXp+kCookingFirstBowlXp,"errand 50 XP plus the first-bowl 25 XP");
  require(has(s.shopVisit.note,"Errand complete"),"completion named at the counter");
  walkToCounter(s); press(s);
  require(s.shopVisit.menuOpen && !has(s.ambientText,"Cook the #812 with June"),"the cooking item leaves the menu once complete");
  const int xp=s.levels[0].xp; s.finishMissRamenErrand(1);
  require(s.levels[0].xp==xp,"the errand never pays twice");
 }
 // 5. Exit: walk out the south door; street restored; re-entry works
 //    with the tour complete and ordering first on the menu.
 {
  HEAP_SESSION(s); exploreIn(s);
  s.missInterior.sequenceComplete=true;
  const float streetX=s.world.walkers[0].x,streetZ=s.world.walkers[0].z;
  press(s); walkToCounter(s);
  walk(s,0.f,1.f,300);
  require(!s.shopVisit.active,"walking out the south door leaves the shop");
  require(s.world.walkers[0].x==streetX && s.world.walkers[0].z==streetZ,"exit restores the street position exactly");
  require(has(s.ambientText,"step back outside"),"exit named");
  s.step(idle(),1); s.step(idle(),1); // release cycle after the exit hold
  press(s);
  require(s.shopVisit.active,"re-entry works after walking out");
  walkToCounter(s); press(s);
  require(has(s.ambientText,"Order") && !has(s.ambientText,"Cook the #812 with June"),"returning menu orders first, no tour replay");
  navTo(s,MissRamenInterior::missLeaveAction()); // step outside (46c833ce: orders, then leave; no separate eat block)
  press(s);
  require(!s.shopVisit.active,"menu Step outside leaves the shop");
 }
 // 6. Party formation + companions: 4 humans spawn in formation;
 //    crew companions enter, follow, and never confirm/order/leave.
 {
  HEAP_SESSION(s); exploreIn(s,15);
  for(unsigned i=1;i<4;i++) s.world.walkers[i]={kMissRamenX+0.5f*float(i),kMissRamenZ};
  press(s,0,15);
  require(s.shopVisit.active,"party entry");
  for(unsigned i=0;i<4;i++)
   require(std::abs(s.shopVisit.x[i])<=kShopVisitHalfWidth && s.shopVisit.z[i]>2.f && s.shopVisit.z[i]<kShopVisitDoorZ,"party spawns in formation inside the door");
  walk(s,0.f,1.f,300,0,15);
  require(!s.shopVisit.active,"one human walking out takes the party out");
 }
 {
  HEAP_SESSION(s); s.setSoloOptions(true,false); exploreIn(s,1);
  require(s.companions.mask!=0u,"crew active");
  press(s);
  require(s.shopVisit.active,"solo+crew entry");
  const unsigned comp=static_cast<unsigned>(std::countr_zero(s.companions.mask));
  require(s.shopVisit.z[comp]>2.f,"companion spawns inside with the party");
  walkToCounter(s);
  for(int t=0;t<120;t++) s.step(idle(),1);
  const float dx=s.shopVisit.x[comp]-s.shopVisit.x[0],dz=s.shopVisit.z[comp]-s.shopVisit.z[0];
  require(dx*dx+dz*dz<9.f,"companion follows to the counter area");
  require(s.shopVisit.walkCycles[comp].phase!=0.f,"crew movement advances the indoor stride");
  // Companion-slot Confirm/Dodge input never opens or leaves.
  auto in=idle(); in[comp].interact=true; s.step(in,1); s.step(idle(),1);
  require(s.shopVisit.active && !s.shopVisit.menuOpen,"companion Confirm never opens the menu");
  auto dg=idle(); dg[comp].dodge=true; s.step(dg,1); s.step(idle(),1);
  require(s.shopVisit.active,"companion Dodge never leaves");
 }
 // 7. Living Worcester PR4: no exterior gate. A fresh save steps
 //    straight inside; entry awards no XP, marks the door open,
 //    and the tour content survives as optional inspection.
 {
  HEAP_SESSION(s); exploreIn(s);
  s.missRamen.sequenceComplete=false;
  require(has(s.doorPromptLines(1),"Press Confirm to step inside Miss Ramen."),"fresh prompt names stepping inside, not examining");
  press(s);
  require(s.shopVisit.active && s.shopVisit.isMiss(),"Confirm enters directly with no examine sequence");
  require(s.missRamen.sequenceComplete && !s.missInterior.sequenceComplete && s.levels[0].xp==0,"entry marks the door open, errand untouched, no XP");
  walkToCounter(s); press(s);
  require(s.shopVisit.menuOpen,"counter menu opens on first visit");
  // Defect (46c833ce): the count still held the removed eat block, so three dead rows followed look-around.
  require(s.missVisitMenuCount()==1+kMissMenuCount+2,"visit menu: tour item, three orders, leave, look around, and nothing after");
  navTo(s,s.missVisitMenuCount()-1);
  require(has(s.ambientText,"Look around the diner"),"look-around inspection is on the menu");
  press(s);
  require(has(s.shopVisit.note,"1948 Worcester Lunch Car Company diner #812"),"first look preserves the first exterior feature");
  press(s);
  require(has(s.shopVisit.note,"blue pillar") && s.levels[0].xp==0 && !s.missInterior.sequenceComplete,"inspection cycles content, moves no progression");
  // Interior arrangement differs from the shared boss geometry
  // while June and the counter stay readable.
  const auto boxes=shopVisitInteriorBoxes(s.shopVisit);
  const auto golden=bossShopInterior(BossId::GoldenChicken);
  int differ=0; bool keeper=false,counter=false,booth=false;
  for(std::size_t i=0;i<boxes.size();i++) {
   const auto& a=boxes[i]; const auto& b=golden[i];
   if(a.x!=b.x||a.y!=b.y||a.z!=b.z||a.hx!=b.hx||a.hy!=b.hy) ++differ;
   keeper|=a.kind==ShopInteriorKind::Shopkeeper && a.z<-4.6f;
   counter|=a.kind==ShopInteriorKind::Counter && a.x==b.x && a.z==b.z;
   booth|=a.kind==ShopInteriorKind::Table && a.hy>b.hy && a.x==b.x && a.z==b.z;
  }
  require(differ>=8 && keeper && counter && booth,"lunch-car interior: booths and compact kitchen, June and counter readable");
 }
 std::cout<<"miss_ramen_visit: "<<checks<<" checks passed\n";
 return 0;
}
