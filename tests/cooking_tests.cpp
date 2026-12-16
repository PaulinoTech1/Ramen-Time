// MAKE WORCESTER PLAYABLE Phase 1: first playable ramen recipe.
// Broth foundations (indices 22-26), their build effects, the synergy
// corrections, the cooking state machine (five stages, live heat control,
// bounded evaluation), the RTCOOK record, and the Session integration:
// counter Cook action, first-bowl Chintan grant, one-time 25 XP per
// broth, no double grant across saves, co-op input isolation.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static CharacterLevel atLevel(int level) { CharacterLevel c; c.level=level; return c; }
static Inputs idle(unsigned presence=15) { Inputs in{}; for(unsigned i=0;i<4;i++) in[i].connected=(presence&(1u<<i))!=0; return in; }
static Inputs withConfirm(unsigned player,unsigned presence=15) { auto in=idle(presence); in[player].interact=true; return in; }
static Inputs withDown(unsigned player,unsigned presence=15) { auto in=idle(presence); in[player].z=1.f; return in; }
static Inputs withLeft(unsigned player,unsigned presence=15) { auto in=idle(presence); in[player].x=-1.f; return in; }
// One confirm press on a Cooking modal: release, press, release.
static void pressConfirm(Cooking& c,unsigned presence=1) {
 c.step(idle(presence),presence);
 c.step(withConfirm(0,presence),presence);
 c.step(idle(presence),presence);
}
static void pressDown(Cooking& c,unsigned presence=1) {
 c.step(withDown(0,presence),presence);
 c.step(idle(presence),presence);
}
static void pressLeft(Cooking& c,unsigned presence=1) {
 c.step(withLeft(0,presence),presence);
 c.step(idle(presence),presence);
}
// Feather the heat: hold while below 88, release above, so the broth
// hovers inside the band until doneness completes.
static void driveHeat(Cooking& c,unsigned presence=1) {
 int guard=0;
 while(c.stage==CookingStage::Heat && guard++<2000) {
  auto in=idle(presence);
  if(c.temperature<88) in[0].interact=true;
  c.step(in,presence);
 }
 require(c.stage==CookingStage::Tare,"heat completes into the tare stage");
 require(c.doneness>=100,"doneness reaches 100 in the band");
}
int main() {
 // --- Broth foundations: append-only indices 22-26, Broth category ---
 require(kIngredients.size()==29,"the catalog has 29 ingredients with the five broth foundations plus the pressure broth and the emperor chashu");
 require(ingredientIndex("chintan_broth")==22,"Chintan is index 22");
 require(ingredientIndex("paitan_broth")==23,"Paitan is index 23");
 require(ingredientIndex("tonkotsu_broth")==24,"Tonkotsu is index 24");
 require(ingredientIndex("chicken_broth")==25,"Chicken Broth is index 25");
 require(ingredientIndex("vegetable_broth")==26,"Vegetable Broth is index 26");
 for(int i=22;i<27;i++) {
  const auto& d=kIngredients[static_cast<std::size_t>(i)];
  require(d.category==IngredientCategory::Broth,"every foundation is a Broth");
  require(d.capacityCost==2,"every foundation costs 2 capacity");
 }
 require(validIngredients(),"the 29-ingredient catalog validates");
 // --- Build effects: one broth, one effect, no stacking surprises ---
 {
  CharacterLevel one=atLevel(1);
  auto withIng=[&](const char* id) { Loadout l; l.ingredientIds={id}; return computeBuild(one,l); };
  require(withIng("chintan_broth").eggSpeedPercent==110,"Chintan Broth adds +10% egg speed");
  require(withIng("paitan_broth").maxHealth==105,"Paitan Broth adds +5 max health");
  require(withIng("tonkotsu_broth").bossDamagePercent==95,"Tonkotsu Broth cuts boss damage by 5%");
  require(withIng("chicken_broth").chargePercent==105,"Chicken Broth adds +5% charge speed");
  require(withIng("vegetable_broth").walkPercent==105,"Vegetable Broth adds +5% walk speed");
  require(validBuild(withIng("chintan_broth")),"a Chintan build validates");
 }
 // --- Level grants: four foundations by level, Chintan is not one ---
 {
  Session s;
  s.grantLevelRewards(0,9);
  require((s.loadouts[0].ownedIngredients&(1u<<23))==0,"no Paitan before level 10");
  s.grantLevelRewards(0,10);
  require((s.loadouts[0].ownedIngredients&(1u<<23))!=0,"level 10 grants Paitan Broth");
  s.grantLevelRewards(0,15);
  require((s.loadouts[0].ownedIngredients&(1u<<24))!=0,"level 15 grants Tonkotsu Broth");
  s.grantLevelRewards(0,20);
  require((s.loadouts[0].ownedIngredients&(1u<<25))!=0,"level 20 grants Chicken Broth");
  s.grantLevelRewards(0,25);
  require((s.loadouts[0].ownedIngredients&(1u<<26))!=0,"level 25 grants Vegetable Broth");
  require((s.loadouts[0].ownedIngredients&(1u<<22))==0,"no level grants Chintan: it is the cooking lesson");
 }
 // --- Evaluation: bounded, and no globally optimal recipe ---
 {
  const auto chintanShio=evaluateBowl("chintan_broth","thin_alkaline_noodles",0,"shio_tare",true,true,0,100,100);
  const auto paitanMiso=evaluateBowl("paitan_broth","thick_wavy_noodles",2,"miso_tare",true,true,0,100,100);
  require(chintanShio.balance==85 && paitanMiso.balance==85,"two different harmonious pairings score the same balance");
  require(chintanShio.overall==paitanMiso.overall && chintanShio.overall>=90,"two different styles reach the same Exceptional overall: no global optimum");
  const auto wrongTare=evaluateBowl("chintan_broth","thin_alkaline_noodles",0,"miso_tare",true,true,0,100,100);
  require(wrongTare.balance==70,"a non-harmonious tare scores lower on balance");
  require(wrongTare.overall>=75,"a non-harmonious tare still cooks a good bowl");
  const auto sloppy=evaluateBowl("chintan_broth","thin_alkaline_noodles",0,"shio_tare",false,false,60,40,100);
  require(sloppy.temperature==40 && sloppy.technique==40,"scorch and poor control read in their own dimensions");
  require(sloppy.overall<75,"a sloppy cook lands below Good");
  require(sloppy.overall>=40,"a sloppy cook still makes an edible bowl");
  for(int v:{chintanShio.texture,chintanShio.balance,chintanShio.temperature,chintanShio.composition,chintanShio.technique,chintanShio.overall})
   require(v>=0 && v<=100,"every evaluation dimension is bounded 0-100");
  require(std::string(cookingGrade(95))=="Exceptional" && std::string(cookingGrade(80))=="Good bowl" && std::string(cookingGrade(65))=="Solid bowl" && std::string(cookingGrade(45))=="Edible" && std::string(cookingGrade(20))=="Needs work","grade bands read in order");
 }
 // --- Cooking flow (unit): house lesson, five stages, heat, finish ---
 {
  std::array<PlayerLoadout,12> loads{startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout()};
  Cooking c; c.openCooking(loads,1);
  require(c.open && c.brothOptions.size()==1 && c.brothOptions[0]==22,"a fresh party is offered only the house Chintan lesson");
  require(c.houseLesson,"the listed Chintan is the cook's lesson, not an owned broth");
  require(c.tareOptions.size()==1 && c.tareOptions[0]==0,"the tare list is the owned shoyu only");
  require(c.oilOptions.size()==1 && c.oilOptions[0]==-1,"no owned oils means the oil choice is none");
  require(c.toppingOptions.size()==2 && c.toppingOptions[0]==-1 && c.toppingOptions[1]==10,"the topping list is none plus the owned nori");
  // Two players pressing confirm on the same tick advance exactly one stage.
  c.step(idle(1),1);
  auto both=idle(1); both[0].interact=true; both[1].interact=true;
  c.step(both,1);
  require(c.stage==CookingStage::Noodles,"two simultaneous confirms advance exactly one stage");
  require(c.chosenBroth==22,"the chosen broth is recorded on leaving the stage");
  // A disconnect mid-cook does not softlock the modal: the other player drives.
  pressLeft(c,1);
  pressConfirm(c,1);
  require(c.stage==CookingStage::Heat,"confirm advances to heat");
  auto in=idle(3); in[0].connected=false; in[1].interact=true; // player 0 gone, player 1 holds
  c.step(in,3);
  require(c.temperature>=80,"the remaining player still heats the pot");
  driveHeat(c,1);
  require(c.notice==1,"doneness completion reports noodles ready");
  pressConfirm(c,1); // tare (cursor 0: shoyu)
  require(c.stage==CookingStage::Assembly,"confirm advances to assembly");
  pressDown(c,1); // none -> nori
  c.step(idle(1),1);
  const auto done=c.step(withConfirm(0,1),1); // finish
  require(c.stage==CookingStage::Done,"confirm finishes the bowl");
  require(done==CookingOutcome::Completed,"finishing returns Completed exactly once");
  require(c.completedBroth==22 && c.completedWasHouseLesson,"the finished bowl used the house Chintan lesson");
  require(c.evaluation.texture==90 && c.evaluation.balance==85 && c.evaluation.temperature==100,"the finished bowl evaluates from its real choices");
  require(c.evaluation.overall>=75,"the default bowl is a good bowl");
  const auto again=c.step(idle(1),1);
  require(again==CookingOutcome::None,"Completed fires once, not every tick");
  // Dodge closes from the Done screen.
  auto dodge=idle(1); dodge[0].dodge=true;
  require(c.step(dodge,1)==CookingOutcome::Closed,"dodge closes the modal");
  require(!c.open,"the modal is closed");
 }
 // --- Phase 2: roles, input isolation, shared heat, explicit handoff ---
 {
  std::array<PlayerLoadout,12> loads{startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout()};
  // Roles: the Cook opener drives; the other player's navigation and confirms are ignored.
  Cooking c; c.openCooking(loads,3,1); // P2 opened Cook
  require(c.open && c.headCook==1,"the Cook opener becomes the head cook");
  require(cookingText(c,3).find("P2 (Theo)")!=std::string::npos,"the modal names the head cook");
  Cooking fallback; fallback.openCooking(loads,3,3); // opener outside the party
  require(fallback.headCook==0,"an opener outside the party falls back to the lowest present player");
  c.step(withDown(0,3),3); c.step(idle(3),3);
  require(c.cursor==0 && c.stage==CookingStage::Broth,"a non-head-cook cannot move the cursor");
  c.step(withConfirm(0,3),3); c.step(idle(3),3);
  require(c.stage==CookingStage::Broth,"a non-head-cook cannot advance a stage");
  c.step(withConfirm(1,3),3); c.step(idle(3),3);
  require(c.stage==CookingStage::Noodles && c.chosenBroth==22,"the head cook advances to the noodles");
  // Simultaneous opposite inputs: P1 down, P2 up, both confirm on one tick.
  // The cursor follows the head cook only, and the stage advances exactly once.
  auto clash=idle(3); clash[0].z=1.f; clash[1].z=-1.f; clash[0].interact=true; clash[1].interact=true;
  c.step(clash,3); c.step(idle(3),3);
  require(c.cursor==3,"simultaneous navigation follows the head cook only (up from 0 wraps to 3)");
  require(c.stage==CookingStage::Heat && c.chosenNoodle==19,"simultaneous confirms advance exactly one stage, the head cook's choice");
  // Shared heat: a helper holding cooks the pot; two holders cook no faster than one.
  const int before=c.doneness;
  for(int i=0;i<20;i++) { auto h=idle(3); h[0].interact=true; c.step(h,3); }
  require(c.doneness==before+20,"a helper holding heat cooks the pot at the same rate");
  Cooking d; d.openCooking(loads,3,0);
  pressConfirm(d,3); // broth (release, press, release: the open requireRelease swallows the first press)
  pressConfirm(d,3); // noodles -> heat
  require(d.stage==CookingStage::Heat,"the second modal reaches heat");
  const int dBefore=d.doneness;
  for(int i=0;i<20;i++) { auto h=idle(3); h[0].interact=true; h[1].interact=true; d.step(h,3); }
  require(d.doneness==dBefore+20,"two holders heat no faster than one: heating is binary, more controllers never cook better ramen");
  // Explicit handoff: the head cook disconnects mid-heat, the role passes with a notice.
  Cooking e; e.openCooking(loads,3,0);
  pressConfirm(e,3); // broth
  pressConfirm(e,3); // noodles -> heat
  require(e.stage==CookingStage::Heat && e.headCook==0,"the handoff modal reaches heat with P1 as head cook");
  auto gone=idle(2); // P1 gone, P2 present
  e.step(gone,2);
  require(e.headCook==1 && e.notice==3,"the head cook disconnecting hands the role to the next present player");
  require(cookingText(e,2).find("takes over the pot")!=std::string::npos,"the handoff is announced in the modal text");
  int guard=0;
  while(e.stage==CookingStage::Heat && guard++<2000) { auto h=idle(2); if(e.temperature<88) h[1].interact=true; e.step(h,2); }
  require(e.stage==CookingStage::Tare,"the new head cook finishes the heat");
  e.step(idle(2),2); e.step(withConfirm(1,2),2); e.step(idle(2),2); // tare
  require(e.stage==CookingStage::Assembly,"the new head cook advances to assembly");
  e.step(idle(2),2); e.step(withConfirm(1,2),2); e.step(idle(2),2); // finish
  require(e.stage==CookingStage::Done && e.completedBroth==22,"the handed-off bowl finishes");
  // A helper disconnecting changes nothing: the head cook keeps the role.
  Cooking f; f.openCooking(loads,3,0);
  pressConfirm(f,3); // broth
  auto helperGone=idle(1); // only P1 present now
  f.step(helperGone,1);
  require(f.headCook==0 && f.notice!=3,"a helper disconnecting leaves the head cook in place");
  f.step(withConfirm(0,1),1); f.step(idle(1),1); // noodles -> heat
  require(f.stage==CookingStage::Heat,"the solo head cook continues after a helper leaves");
  // Everyone disconnects: the modal waits, reconnecting resumes it, no softlock.
  Cooking g; g.openCooking(loads,3,0);
  pressConfirm(g,3); // broth
  pressConfirm(g,3); // noodles -> heat
  for(int i=0;i<10;i++) g.step(idle(0),0);
  require(g.open && g.stage==CookingStage::Heat,"with nobody present the modal waits instead of softlocking");
  driveHeat(g,1); // P1 reconnects and finishes the heat alone
  require(g.stage==CookingStage::Tare,"reconnecting resumes the cook");
  // Four players: the opener drives, the other three can only heat.
  Cooking four; four.openCooking(loads,15,2); // P3 opened Cook
  require(four.headCook==2,"with four players the opener still becomes the head cook");
  four.step(withConfirm(0,15),15); four.step(idle(15),15);
  require(four.stage==CookingStage::Broth,"with four players a non-head-cook still cannot advance");
  four.step(withConfirm(2,15),15); four.step(idle(15),15);
  require(four.stage==CookingStage::Noodles,"with four players the head cook advances");
 }
 // --- Phase 2: no duplicate rewards with two players (Session level) ---
 {
  Session s;
  s.cooking.completedBroth=22; s.cooking.completedWasHouseLesson=true; s.cooking.evaluation.overall=90;
  s.grantCookingRewards(3);
  require(s.levels[0].xp==25 && s.levels[1].xp==25,"one first bowl pays both present players once");
  require(s.levels[2].xp==0 && s.levels[3].xp==0,"absent players earn nothing");
  require(s.cooking.bowlsCooked==1 && s.cooking.firstCookedMask==1 && s.cooking.bestScore==90,"the first bowl is recorded once");
  s.cooking.completedBroth=22; s.cooking.completedWasHouseLesson=false; s.cooking.evaluation.overall=80;
  s.grantCookingRewards(3);
  require(s.levels[0].xp==25 && s.levels[1].xp==25,"the second bowl with the same broth pays nobody");
  require(s.cooking.bowlsCooked==2 && s.cooking.bestScore==90,"the second bowl counts but does not beat the best score");
 }
 // --- Heat boundaries: no doneness below the band, scorch recovers, ruin restarts ---
 {
  std::array<PlayerLoadout,12> loads{startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout()};
  Cooking c; c.openCooking(loads,1);
  pressConfirm(c,1); pressConfirm(c,1); // broth, noodles (Standard texture)
  require(c.stage==CookingStage::Heat,"the modal reaches heat");
  require(c.temperature==80,"the pot starts simmering at 80, in the band");
  { // Gauge-above-prose pin (2026-11-28 device finding: gauge below the fold at font 1.3)
   const std::string heatText=cookingText(c,1);
   const std::size_t gaugeAt=heatText.find("Heat [");
   const std::size_t proseAt=heatText.find("Keep the broth in the band");
   require(gaugeAt!=std::string::npos && proseAt!=std::string::npos && gaugeAt<proseAt,"the live heat gauge sits above the instruction prose");
  }
  for(int i=0;i<20;i++) c.step(idle(1),1); // release: the pot cools below the band
  require(c.temperature<80,"releasing cools the pot below the band");
  const int coldDoneness=c.doneness;
  for(int i=0;i<10;i++) c.step(idle(1),1);
  require(c.doneness==coldDoneness,"below the band the noodles do not cook");
  for(int i=0;i<300;i++) c.step(idle(1),1);
  require(c.temperature==65,"released cooling settles at a simmer (65), not cold (9935d934)");
  require(c.stage==CookingStage::Heat,"a cold pot never ruins the bowl");
  // Hold forever: the pot scorches to ruin and restarts at the noodles.
  int guard=0;
  while(c.stage==CookingStage::Heat && guard++<2000) c.step(withConfirm(0,1),1);
  require(c.stage==CookingStage::Noodles && c.notice==2,"a scorched pot restarts at the noodles with the ruin notice");
  require(c.doneness==0 && c.scorch==0 && c.temperature==80,"the restart resets the heat state");
  // Scorch recovers: push into scorch, then cool back down before ruin.
  pressConfirm(c,1); // noodles again
  for(int i=0;i<120;i++) c.step(withConfirm(0,1),1); // heat hard into scorch
  require(c.scorch>0,"holding too long scorches the pot");
  const int scorched=c.scorch;
  for(int i=0;i<200;i++) c.step(idle(1),1); // cool it down
  require(c.scorch<scorched,"cooling recovers scorch");
  require(c.stage==CookingStage::Heat,"recovering scorch does not ruin the bowl");
 }
 // --- RTCOOK: roundtrip, corruption, bad version, missing record ---
 {
  Cooking c; c.firstBowlDone=true; c.firstCookedMask=5; c.bowlsCooked=3; c.bestScore=91;
  const auto text=saveCooking(c);
  Cooking restored; require(loadCooking(text,restored),"a saved RTCOOK record loads");
  require(restored.firstBowlDone && restored.firstCookedMask==5 && restored.bowlsCooked==3 && restored.bestScore==91,"the roundtrip preserves the persistent fields");
  require(!restored.open,"a restored record never reopens the modal: interrupted cooking restarts safely");
  Cooking bad;
  require(!loadCooking("RTCOOK 1 0\n0 0 0 0",bad),"a bad hash is rejected");
  require(!loadCooking("RTCOOK 2 "+std::to_string(mealHash("0 0 0 0"))+"\n0 0 0 0",bad),"a bad version is rejected");
  require(!loadCooking(text+" trailing",bad),"trailing data is rejected");
  Cooking fresh; require(!loadCooking("",fresh),"a missing record loads nothing (defaults stand)");
  Cooking overflow; overflow.firstCookedMask=99; require(!validCooking(overflow),"an out-of-range mask fails validation");
 }
 // --- Session integration: counter Cook action to finished bowl ---
 {
  Session s;
  s.opening.stage=OpeningStage::Fight; // reach fightReady without playing the opening
  s.progress.beginRun(RunKind::Opening);
  s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
  s.meal.beginFight();
  s.progress.result=RunResult::Victory; // encounter ended, counter allowed
  auto in=idle(1); in[0].collect=true; s.step(in,1);
  require(s.meal.counterOpen,"collect after the fight opens the counter");
  for(int i=0;i<25;i++) s.step(idle(1),1); // past the counter anti-mash clock
  // Navigate the counter cursor to Cook and open the modal.
  const int start=s.meal.diners[0].cursor;
  const int downs=(kActionCook-start+kCounterActions)%kCounterActions;
  for(int i=0;i<downs;i++) { auto d=idle(1); d[0].z=1.f; s.step(d,1); s.step(idle(1),1); }
  require(s.meal.diners[0].cursor==kActionCook,"the cursor reaches the Cook action");
  s.step(idle(1),1);
  auto conf=idle(1); conf[0].interact=true; s.step(conf,1); s.step(idle(1),1);
  require(s.cooking.open,"the Cook action opens the cooking modal");
  require(s.meal.counterOpen,"the counter stays open underneath the modal");
  // Drive the bowl through the Session (same choices as the unit driver).
  auto stepCook=[&](Inputs tick) { s.step(tick,1); };
  auto press=[&]() { stepCook(idle(1)); stepCook(withConfirm(0,1)); stepCook(idle(1)); };
  press(); // broth
  auto left=idle(1); left[0].x=-1.f; stepCook(left); stepCook(idle(1)); // Firm
  press(); // noodles -> heat
  require(s.cooking.stage==CookingStage::Heat,"the Session modal reaches heat");
  int guard=0;
  while(s.cooking.stage==CookingStage::Heat && guard++<2000) {
   auto h=idle(1); if(s.cooking.temperature<88) h[0].interact=true; stepCook(h);
  }
  require(s.cooking.stage==CookingStage::Tare,"heat completes in the Session modal");
  press(); // tare
  auto dn=idle(1); dn[0].z=1.f; stepCook(dn); stepCook(idle(1)); // nori
  const int xpBefore=s.levels[0].xp;
  press(); // finish
  require(s.cooking.stage==CookingStage::Done,"the Session modal finishes the bowl");
  require(s.levels[0].xp==xpBefore+kCookingFirstBowlXp,"the first Chintan bowl pays 25 XP once");
  require(s.cooking.firstBowlDone && s.cooking.bowlsCooked==1,"the first bowl is recorded");
  require(s.cooking.firstCookedMask==1,"the Chintan bit is set");
  require(s.cooking.bestScore==s.cooking.evaluation.overall,"the best score tracks the bowl");
  for(int p=0;p<4;p++) require((s.loadouts[p].ownedIngredients&(1u<<22))!=0,"the house lesson grants Chintan to every loadout");
  // Close the modal, cook the same broth again: no second XP.
  auto dodge=idle(1); dodge[0].dodge=true; stepCook(dodge);
  require(!s.cooking.open && s.meal.counterOpen,"closing the modal returns to the open counter");
  stepCook(idle(1));
  auto conf2=idle(1); conf2[0].interact=true; stepCook(conf2); stepCook(idle(1)); // Cook again (cursor still 12)
  require(s.cooking.open,"the Cook action reopens the modal");
  require(!s.cooking.houseLesson,"Chintan is owned now, so there is no second house lesson");
  press(); // broth (chintan, owned)
  stepCook(idle(1));
  auto left2=idle(1); left2[0].x=-1.f; stepCook(left2); stepCook(idle(1));
  press(); // noodles -> heat
  guard=0;
  while(s.cooking.stage==CookingStage::Heat && guard++<2000) {
   auto h=idle(1); if(s.cooking.temperature<88) h[0].interact=true; stepCook(h);
  }
  press(); // tare
  auto dn2=idle(1); dn2[0].z=1.f; stepCook(dn2); stepCook(idle(1));
  press(); // finish
  require(s.levels[0].xp==xpBefore+kCookingFirstBowlXp,"the second Chintan bowl pays no XP");
  require(s.cooking.bowlsCooked==2,"the second bowl still counts");
  // Save and restore: the mask persists, so a third Chintan bowl still pays nothing.
  const std::string cookText=saveCooking(s.cooking);
  const std::string levelText=saveLevels(s.levels);
  const std::string loadoutText=saveLoadouts(s.loadouts);
  Session s2;
  s2.beginCookingRestore(); require(s2.restoreCooking(cookText),"RTCOOK restores into a fresh session");
  s2.beginLevelRestore(); require(s2.restoreLevels(levelText),"levels restore");
  s2.beginLoadoutRestore(); require(s2.restoreLoadouts(loadoutText),"loadouts restore");
  require(s2.cooking.firstCookedMask==1 && s2.levels[0].xp==xpBefore+kCookingFirstBowlXp,"the restored mask and XP agree");
  s2.opening.stage=OpeningStage::Fight;
  s2.progress.beginRun(RunKind::Opening);
  s2.arena=makeOpeningFight(); s2.applyBuilds(); s2.arena.setPresence(1);
  s2.meal.beginFight();
  s2.progress.result=RunResult::Victory;
  auto in2=idle(1); in2[0].collect=true; s2.step(in2,1);
  for(int i=0;i<25;i++) s2.step(idle(1),1);
  const int start2=s2.meal.diners[0].cursor;
  const int downs2=(kActionCook-start2+kCounterActions)%kCounterActions;
  for(int i=0;i<downs2;i++) { auto d=idle(1); d[0].z=1.f; s2.step(d,1); s2.step(idle(1),1); }
  s2.step(idle(1),1);
  auto conf3=idle(1); conf3[0].interact=true; s2.step(conf3,1); s2.step(idle(1),1);
  require(s2.cooking.open,"the restored session opens the modal again");
  auto press2=[&]() { s2.step(idle(1),1); s2.step(withConfirm(0,1),1); s2.step(idle(1),1); };
  press2();
  auto left3=idle(1); left3[0].x=-1.f; s2.step(left3,1); s2.step(idle(1),1);
  press2();
  guard=0;
  while(s2.cooking.stage==CookingStage::Heat && guard++<2000) {
   auto h=idle(1); if(s2.cooking.temperature<88) h[0].interact=true; s2.step(h,1);
  }
  press2();
  auto dn3=idle(1); dn3[0].z=1.f; s2.step(dn3,1); s2.step(idle(1),1);
  press2();
  require(s2.levels[0].xp==xpBefore+kCookingFirstBowlXp,"a restored mask pays no XP for a repeat broth");
  require(s2.cooking.bowlsCooked==3,"the restored session still counts bowls");
 }
 std::cout<<"cooking_tests: "<<checks<<" checks passed\n";
 return 0;
}
