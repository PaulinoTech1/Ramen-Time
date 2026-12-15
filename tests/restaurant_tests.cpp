#include "gameplay/session.h"
#include "gameplay/checkpoint.h"
#include <cstdlib>
#include <iostream>
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"restaurant assertion failed: "<<what<<"\n"; std::exit(1); } }
using Inputs=std::array<ramen::Input,12>;
using ramen::MealResult; using ramen::HungerTier; using ramen::CounterAction;
Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
void tick(ramen::Session& s,const Inputs& in,unsigned presence=15) { s.arena.setPresence(presence); s.step(in,presence); }
void press(ramen::Session& s,int p,unsigned presence=15) { auto in=idle(); in[static_cast<std::size_t>(p)].interact=true; tick(s,in,presence); tick(s,idle(),presence); }
void nav(ramen::Session& s,int p,float z) { auto in=idle(); in[static_cast<std::size_t>(p)].z=z; tick(s,in); tick(s,idle()); }
void moveCursor(ramen::Session& s,int p,int target) { int guard=0; while(s.meal.diners[static_cast<std::size_t>(p)].cursor!=target && guard++<100) nav(s,p,1.f); if(s.meal.diners[static_cast<std::size_t>(p)].cursor!=target) std::cerr<<"[diag] p="<<p<<" target="<<target<<" cur="<<s.meal.diners[static_cast<std::size_t>(p)].cursor<<" open="<<s.meal.counterOpen<<" story="<<s.story.active<<" pending="<<ramen::storyPendingQuest(s.quests,s.story.visits,ramen::StoryTrigger::Counter)<<" geno="<<s.genoScene.active<<" dom="<<s.domainShowScene.active<<" fortune="<<s.fortuneBlocking()<<"\n"; require(s.meal.diners[static_cast<std::size_t>(p)].cursor==target,"moveCursor reached target"); }
void finishOpening(ramen::Session& s) {
 int guard=0;
 while(!s.opening.fightReady() && guard++<100000) { auto in=idle(); for(int t=0;t<ramen::kOpeningMinLineTicks;t++) tick(s,in); in[0].interact=true; tick(s,in); tick(s,idle()); }
}
void winFight(ramen::Session& s) { s.arena.targetHealth=0; s.arena.boss.phase=3; s.arena.poltriumphDefeated=true; s.arena.boss.defeat(); s.arena.boss.ordinary=true; tick(s,idle()); }

void acknowledgeGeno(ramen::Session& s,unsigned mask=15) {
 std::array<ramen::Input,12> input{};for(auto& p:input)p.connected=true;
 if(s.genoScene.active) {
  for(int t=0;t<390;t++)s.step(input,mask);
  input[0].interact=true;s.step(input,mask);input[0].interact=false;s.step(input,mask);
 }
 // The first win plays the domain show instead of the lesson; the same
 // acknowledgement clears it so the counter can open after the win.
 if(s.domainShowScene.active) {
  for(int t=0;t<600;t++)s.step(input,mask);
  input[0].interact=true;s.step(input,mask);input[0].interact=false;s.step(input,mask);
 }
}
void openCounter(ramen::Session& s,int p=0) { acknowledgeGeno(s); auto in=idle(); in[static_cast<std::size_t>(p)].collect=true; tick(s,in); for(int t=0;t<ramen::kCounterMinTicks;t++) tick(s,idle()); int guard=0; while(s.meal.counterOpen && (s.story.active || ramen::storyPendingQuest(s.quests,s.story.visits,ramen::StoryTrigger::Counter)!=-1 || s.cooking.open || s.challenge.open) && guard++<40) { if(s.cooking.open || s.challenge.open) { auto d=idle(); d[0].dodge=true; tick(s,d); tick(s,idle()); } else if(s.story.active) press(s,0); else { nav(s,0,1.f); press(s,0); } } }
}
int main() {
 { // Menu is fictional and examinable; every item has a positive cost and fullness.
  require(std::string(ramen::kCounterName).find("RAMEN")!=std::string::npos,"counter is a ramen shop");
  for(const auto& f:ramen::kMenu) require(f.cost>0 && f.cost<=ramen::kStartTickets && f.fullness>0 && f.fullness<=ramen::kMaxFullness,"menu values sane");
  ramen::Restaurant r; const auto text=ramen::restaurantText(r,1);
  require(text.find("(fictional)")==std::string::npos && text.find("noodle tickets")!=std::string::npos,"menu stays in world with noodle ticket currency");
  for(const auto& f:ramen::kMenu) require(text.find(f.name)!=std::string::npos,"menu lists every item");
  require(text.find("$")==std::string::npos,"no real-world prices");
  require(text.find("Woostah")!=std::string::npos && text.find("508")!=std::string::npos,"counter header names Woostah and the 508");
  for(int a=0;a<ramen::kCounterActions;a++) require(!ramen::actionLabel(r.diners[0],a).empty(),"every action has a label");
 }
 { // Feel Alive D3: the greeting branches. Hunger dominates; the
  // victory lines replace only the branches that tell a victorious
  // party to go fight a chicken they already beat.
  ramen::Restaurant r;
  require(ramen::cookGreeting(r,1).find("Back again! Look at the menu board")!=std::string::npos,"the default greeting is unchanged without the victory");
  require(ramen::cookGreeting(r,1,true).find("regulars are still talking")!=std::string::npos,"the victory greeting fires with the victory flag");
  require(ramen::restaurantText(r,1).find("regulars are still talking")==std::string::npos,"restaurantText defaults to the pre-victory greeting");
  require(ramen::restaurantText(r,1,true).find("regulars are still talking")!=std::string::npos,"restaurantText forwards the victory flag");
  r.diners[0].fullness=10;
  require(ramen::cookGreeting(r,1,true).find("starving")!=std::string::npos,"hunger dominates: the starving line is unchanged after the victory");
  r.diners[0].fullness=100;
  require(ramen::cookGreeting(r,1).find("go settle things with that chicken")!=std::string::npos,"the pre-victory all-full line is unchanged");
  require(ramen::cookGreeting(r,1,true).find("quiet minute after that chicken")!=std::string::npos,"the victory all-full line replaces the stale instruction");
  require(ramen::cookGreeting(r,1,true).find("go settle things")==std::string::npos,"the victory all-full line never sends the party back to a beaten fight");
 }
 { // Inventory: ordering deducts tickets and adds to the tray; failures change nothing.
  ramen::Diner d; require(d.tickets==ramen::kStartTickets && d.fullness==ramen::kStartFullness && d.trayCount()==0,"fresh diner");
  require(ramen::order(d,1)==MealResult::Ordered && d.tickets==4 && d.tray[1]==1,"order shoyu");
  require(ramen::order(d,2)==MealResult::Ordered && d.tickets==0 && d.tray[2]==1,"order miso");
  auto before=d; require(ramen::order(d,0)==MealResult::NoTickets && d.tickets==before.tickets && d.tray==before.tray,"not enough tickets: unchanged");
  require(ramen::order(d,-1)==MealResult::BadItem && ramen::order(d,ramen::kFoodCount)==MealResult::BadItem && d.tray==before.tray,"bad item rejected");
  ramen::Diner rich; rich.tickets=ramen::kMaxTickets;
  for(int i=0;i<ramen::kTrayCapacity;i++) require(ramen::order(rich,0)==MealResult::Ordered,"fill tray");
  const int tickets=rich.tickets; require(ramen::order(rich,4)==MealResult::TrayFull && rich.tickets==tickets && rich.trayCount()==ramen::kTrayCapacity,"tray capacity enforced, no charge");
 }
 { // Combined tray cap (6 bowls total) is enforced across BOTH restaurants.
  ramen::Diner d; d.tickets=ramen::kMaxTickets;
  // Fill with Miss Ramen bowls, then the Kuru Kuru must refuse.
  for(int i=0;i<ramen::kTrayCapacity;i++) require(ramen::orderMiss(d,0)==MealResult::Ordered,"fill tray with Miss Ramen bowls");
  require(d.trayCount()+d.missTrayCount()==ramen::kTrayCapacity,"combined tray is full");
  const int tickets=d.tickets; require(ramen::order(d,0)==MealResult::TrayFull && d.tickets==tickets && d.trayCount()+d.missTrayCount()==ramen::kTrayCapacity,"Kuru Kuru refuses when the Miss Ramen tray is full");
  // Reverse: fill with Kuru Kuru bowls, then Miss Ramen must refuse.
  ramen::Diner e; e.tickets=ramen::kMaxTickets;
  for(int i=0;i<ramen::kTrayCapacity;i++) require(ramen::order(e,0)==MealResult::Ordered,"fill tray with Kuru Kuru bowls");
  require(e.trayCount()+e.missTrayCount()==ramen::kTrayCapacity,"combined tray is full");
  const int tickets2=e.tickets; require(ramen::orderMiss(e,0)==MealResult::TrayFull && e.tickets==tickets2 && e.trayCount()+e.missTrayCount()==ramen::kTrayCapacity,"Miss Ramen refuses when the Kuru Kuru tray is full");
 }
 { // Eating: consumes one item, raises fullness, capped; refused when full (item kept) or nothing held.
  ramen::Diner d; d.tickets=ramen::kMaxTickets;
  require(ramen::eat(d,1)==MealResult::NothingToEat && d.fullness==ramen::kStartFullness,"cannot eat what you do not hold");
  ramen::order(d,1); ramen::order(d,2); ramen::order(d,0); d.decayTicks=300;
  require(ramen::eat(d,1)==MealResult::Ate && d.fullness==75 && d.tray[1]==0 && d.decayTicks==0,"eat shoyu: +35, decay timer resets");
  require(ramen::tierOf(d.fullness)==HungerTier::Satisfied,"satisfied tier");
  require(ramen::eat(d,2)==MealResult::Ate && d.fullness==ramen::kMaxFullness && d.tray[2]==0,"fullness capped at 100");
  require(ramen::eat(d,0)==MealResult::TooFull && d.tray[0]==1 && d.fullness==100,"too full: ajitama stays on tray");
  ramen::Diner edge; edge.fullness=ramen::kTooFullToEat-1; edge.tray[4]=1; require(ramen::eat(edge,4)==MealResult::Ate && edge.fullness==92,"may eat just below Full");
  require(ramen::eat(edge,-3)==MealResult::BadItem,"bad eat item");
 }
 { // Hunger tiers and their (gentle) fight effects.
  require(ramen::tierOf(0)==HungerTier::Starving && ramen::tierOf(19)==HungerTier::Starving && ramen::tierOf(20)==HungerTier::Peckish && ramen::tierOf(59)==HungerTier::Peckish && ramen::tierOf(60)==HungerTier::Satisfied && ramen::tierOf(89)==HungerTier::Satisfied && ramen::tierOf(90)==HungerTier::Full && ramen::tierOf(100)==HungerTier::Full,"tier boundaries");
  require(ramen::tierOf(ramen::kStartFullness)==HungerTier::Peckish,"default is neutral");
  const auto standard=ramen::makeOpeningFight();
  const auto neutral=ramen::fightStartFor(HungerTier::Peckish); require(neutral.health==standard.players[0].health && neutral.eggs==standard.players[0].inventory,"peckish = standard fight start");
  int lastEggs=0; for(int t=0;t<4;t++) { const auto s=ramen::fightStartFor(static_cast<HungerTier>(t)); require(s.health>=90 && s.health<=100 && s.eggs>=9 && s.eggs<=24 && s.eggs>lastEggs,"effects monotonic, bounded, not excessive"); lastEggs=s.eggs; }
  ramen::Restaurant r; r.diners[0].fullness=5; r.diners[1].fullness=40; r.diners[2].fullness=70; r.diners[3].fullness=100;
  auto a=ramen::makeOpeningFight(); r.applyHunger(a);
  require(a.players[0].health==90 && a.players[0].inventory==9 && a.players[1].health==100 && a.players[1].inventory==12 && a.players[2].inventory==14 && a.players[3].inventory==16,"per-player hunger applied");
  require(ramen::validState(a),"hungry fight passes checkpoint validation");
  ramen::Arena copy; require(ramen::loadArenaState(ramen::saveArenaState(a),copy) && copy.players[0].health==90 && copy.players[3].inventory==16,"hungry fight checkpoint roundtrip (RTARENA 3)");
 }
 { // Per-encounter hunger: -15 per encounter, present only, floored at 0, returns tier drops.
  ramen::Restaurant r; r.diners[0].fullness=70; r.diners[1].fullness=25; r.diners[2].fullness=10; r.diners[3].fullness=40;
  const unsigned dropped=r.encounterEnded(0b0111);
  require(r.diners[0].fullness==55 && r.diners[1].fullness==10 && r.diners[2].fullness==0 && r.diners[3].fullness==40,"-15 to present diners only, floored at 0");
  require(dropped==0b0011,"tier drops reported: Satisfied->Peckish and Peckish->Starving; Starving->Starving is not a drop");
  require(r.encounterEnded(0)==0u && r.diners[0].fullness==55,"empty mask changes nothing");
  require(r.encounterEnded(1u<<12)==0u,"bits past slot 11 ignored");
  for(const auto& d:r.diners) require(ramen::validDiner(d),"stepped diner valid");
  ramen::Diner legacy; legacy.decayTicks=599; require(ramen::validDiner(legacy),"old save decayTicks still validates");
 }
 { // Rewards: once per won fight, capped; 1e6 wins never overflow.
  ramen::Restaurant r; r.reward(0b0011); require(r.diners[0].tickets==14 && r.diners[1].tickets==14 && r.diners[2].tickets==8,"win reward to present players");
  r.reward(15); require(r.diners[2].tickets==8,"reward only once per fight");
  for(int i=0;i<1000000;i++) { r.beginFight(); r.reward(4095); } for(const auto& d:r.diners) require(d.tickets==ramen::kMaxTickets,"tickets capped at 99");
 }
 { // Opening still forced (the order cannot be skipped; A24 lets only the entrance cinematic skip, on a fresh Confirm); the counter cannot be opened during it; its fight is the unmodified standard fight.
  ramen::Session s; s.meal.diners[0].fullness=0; s.meal.diners[1].fullness=100; // hunger must not touch the opening fight
  require(!s.openCounter() && !s.meal.counterOpen,"no counter on fresh session");
  Inputs mash{}; for(auto& i:mash) { i.connected=true; i.collect=true; i.dodge=true; i.cancel=false; }
  for(int t=0;t<5000;t++) { tick(s,mash); require(!s.meal.counterOpen,"collect mash cannot open the counter in the opening"); require(!s.openCounter(),"button cannot open counter in the opening"); }
  require(s.opening.line==0 && s.opening.stage==ramen::OpeningStage::Dialogue,"collect/dodge cannot skip the opening");
  int confirms=0; while(s.opening.stage==ramen::OpeningStage::Dialogue) { auto in=idle(); for(int t=0;t<ramen::kOpeningMinLineTicks;t++) tick(s,in); in[static_cast<std::size_t>(confirms%4)].interact=true; tick(s,in); tick(s,idle()); confirms++; require(!s.openCounter(),"no counter mid-order"); }
  require(confirms==ramen::kOpeningLineCount && s.opening.ajitama==4,"still forces four ajitama");
  int entrance=0; while(!s.opening.fightReady()) { tick(s,mash); entrance++; require(!s.openCounter(),"no counter during entrance"); require(entrance<=ramen::kOpeningEntranceTicks+ramen::kQtePromptPreparationTicks+ramen::kQteMaxWindowTicks+ramen::kQteResultAnimationTicks+1,"entrance bounded (240 ticks plus the Fourth Egg QTE at most)"); }
  require(entrance>=ramen::kOpeningEntranceTicks-2,"entrance not shortened by mashing");
  const auto standard=ramen::makeOpeningFight();
  require(s.arena.combat && s.arena.finalPhase==3 && s.arena.boss.phase==1 && s.arena.targetHealth==600,"opening starts the three-phase fight");
  // The mash holds Dodge through the entrance, so the held Dodge is stale
  // and the Fourth Egg fails: 20 damage, never lethal. Hunger still does
  // not touch the fight (inventory unchanged, health is exactly 100-20).
  for(std::size_t i=0;i<4;i++) require(s.arena.players[i].health==standard.players[i].health-20 && s.arena.players[i].inventory==standard.players[i].inventory,"opening fight ignores hunger (health is 100-20 from the failed Fourth Egg, not hunger)");
  require(!s.openCounter(),"no counter while the fight is active");
  auto in=idle(); in[0].collect=true; tick(s,in); require(!s.meal.counterOpen,"Square during the active fight picks up, never opens the counter");
  // Active fight does not drain hunger.
  const int before=s.meal.diners[1].fullness; for(int t=0;t<1200;t++) { for(auto& p:s.arena.players) p.health=100; tick(s,idle()); } require(s.meal.diners[1].fullness==before,"fight ticks no longer drain hunger");
 }
 { // Full loop after the fight: win -> reward -> Square opens counter -> order -> eat -> fight again with buff.
  ramen::Session s; finishOpening(s); require(s.opening.fightReady(),"opening done");
  winFight(s); require(ramen::fightOver(s.arena) && s.meal.fightRewarded && s.meal.diners[0].tickets==ramen::kStartTickets+ramen::kWinTickets,"win rewards tickets");
  for(int t=0;t<5000;t++) tick(s,idle()); require(s.meal.diners[0].tickets==14,"reward granted once");
  const int fullness=s.meal.diners[0].fullness; for(int t=0;t<5000;t++) tick(s,idle()); require(s.meal.diners[0].fullness==fullness,"no hunger decay after the fight");
  { ramen::Session held=s; acknowledgeGeno(held); auto h=idle(); h[0].interact=true; h[0].collect=true; tick(held,h); h[0].collect=false; for(int t=0;t<200;t++) tick(held,h); require(held.meal.counterOpen && held.meal.diners[0].trayCount()==0 && held.meal.diners[0].tickets==14,"held Cross across opening the counter does nothing"); }
  openCounter(s); require(s.meal.counterOpen && s.counterAllowed(),"Square opens the counter after the win");
  const auto text=ramen::restaurantText(s.meal,15); require(text.find("P4")!=std::string::npos && text.find("Order Ajitama")!=std::string::npos,"counter HUD per player");
  require(text.find("\n  ")==std::string::npos && text.find("| > Order Ajitama")!=std::string::npos,"each player status, tray, cursor, and result rides one line (A26)");
  press(s,0); require(s.meal.diners[0].tray[0]==1 && s.meal.diners[0].tickets==13 && s.meal.diners[0].last==MealResult::Ordered,"P1 orders ajitama via Cross");
  moveCursor(s,1,1); auto fire=idle(); fire[1].fire=true; tick(s,fire); tick(s,idle()); require(s.meal.diners[1].tray[1]==1 && s.meal.diners[1].tickets==10,"P2 orders shoyu via R1");
  moveCursor(s,1,ramen::kFoodCount+1); press(s,1); require(s.meal.diners[1].fullness==75 && s.meal.diners[1].tray[1]==0,"P2 eats shoyu");
  nav(s,2,-1.f); require(s.meal.diners[2].cursor==ramen::kActionRest,"cursor wraps upward to Rest (the last counter action)");
  nav(s,2,-1.f); require(s.meal.diners[2].cursor==ramen::kActionAntidote,"one more upward nav reaches Antidote");
  // Absent, disconnected and cancelling players cannot act.
  { auto a=idle(); a[3].interact=true; tick(s,a,0b0111); tick(s,idle(),0b0111); auto dc=idle(); dc[2].connected=false; dc[2].interact=true; tick(s,dc); tick(s,idle()); auto c=idle(); c[2].cancel=true; c[2].interact=true; tick(s,c); tick(s,idle());
    require(s.meal.counterOpen && s.meal.diners[3].trayCount()==0,"absent/disconnected/cancel inputs ignored"); }
  moveCursor(s,0,ramen::kActionFightAgain); press(s,0);
  require(!s.meal.counterOpen && !ramen::fightOver(s.arena) && s.arena.boss.phase==1 && s.arena.targetHealth==s.arena.phaseMaxHealth && !s.meal.fightRewarded,"Fight again starts a fresh three-phase fight");
  require(s.arena.players[1].inventory==14 && s.arena.players[0].inventory==12 && s.arena.players[0].health==100,"hunger buff applied to the new fight");
  require(!s.openCounter(),"counter closed again while fighting");
  // Leave returns to the finished fight; Square reopens.
  winFight(s); require(s.meal.diners[0].tickets==19,"second win rewards again"); openCounter(s); moveCursor(s,3,ramen::kActionLeave); press(s,3);
  require(!s.meal.counterOpen && ramen::fightOver(s.arena),"Leave returns to the finished fight"); openCounter(s); require(s.meal.counterOpen,"counter reopens");
  // Team wipe also allows the counter; restart fight closes it.
  ramen::Session wipe; finishOpening(wipe); for(auto& p:wipe.arena.players) p.health=0; tick(wipe,idle()); require(ramen::fightOver(wipe.arena) && !wipe.meal.fightRewarded,"team down: over, no reward");
  wipe.meal.diners[0].fullness=10; openCounter(wipe); require(wipe.meal.counterOpen && ramen::restaurantText(wipe.meal,15).find("starving")!=std::string::npos,"cook reacts to starving party");
  wipe.restartFight(15); require(!wipe.meal.counterOpen && wipe.arena.players[0].health==90 && wipe.arena.players[0].inventory==9,"restart applies hunger, closes counter");
  ramen::Session early; early.meal.diners[0].fullness=100; early.restartFight(15); require(!early.opening.fightReady() && early.opening.line==0 && early.arena.players[0].inventory==12,"restart during opening resets only the hidden fight and does not skip the opening");
 }
 { // Feel Alive D3: the greeting route. The same counter call reads
  // the Session's openingVictory before and after the real victory
  // transition, and the greeting changes on the return visit.
  ramen::Session s; finishOpening(s); require(s.opening.fightReady(),"opening done on the greeting route");
  require(!s.progress.openingVictory,"no opening victory before the fight");
  const auto before=ramen::restaurantText(s.meal,15,s.progress.openingVictory);
  require(before.find("regulars are still talking")==std::string::npos && before.find("Back again! Look at the menu board")!=std::string::npos,"the cook greets a new party with the ordinary line");
  winFight(s); require(s.progress.openingVictory,"the opening victory is recorded");
  openCounter(s); require(s.meal.counterOpen,"the counter opens after the victory");
  const auto after=ramen::restaurantText(s.meal,15,s.progress.openingVictory);
  require(after.find("regulars are still talking")!=std::string::npos,"the cook remembers the victory on the return visit");
  require(after.find("508 special")!=std::string::npos,"the victory greeting keeps the menu-board content");
 }
 { // RTMEAL 4 save: roundtrip, transactional rejection, bounds, v1/v2 migration.
  ramen::Restaurant r; r.diners[0].tray={2,1,0,0,0}; r.diners[0].missTray={1,0,2}; r.diners[1].tickets=99; r.diners[2].fullness=0; r.diners[3].decayTicks=599; r.fightRewarded=true; r.open();
  const auto text=ramen::saveMealState(r); require(text.rfind("RTMEAL 4 ",0)==0,"versioned header");
  ramen::Restaurant copy; require(ramen::loadMealState(text,copy) && ramen::saveMealState(copy)==text && copy.counterOpen && copy.fightRewarded,"roundtrip");
  require(copy.diners[0].missTrayCount()==3 && copy.diners[0].missTray[0]==1 && copy.diners[0].missTray[2]==2,"roundtrip preserves the Miss Ramen tray");
  auto in=idle(); in[0].interact=true; for(int t=0;t<100;t++) copy.step(in,15); require(copy.counterOpen && copy.diners[0].trayCount()==3,"held button across restore does not act");
  ramen::Restaurant untouched; auto corrupt=text; corrupt.back()=corrupt.back()=='1'?'2':'1';
  require(!ramen::loadMealState(corrupt,untouched) && ramen::saveMealState(untouched)==ramen::saveMealState(ramen::Restaurant{}),"checksum rejection transactional");
  auto forged=[](const std::string& payload) { return "RTMEAL 1 "+std::to_string(ramen::mealHash(payload))+"\n"+payload; };
  const std::string base=" 40 8 0 0 0 0 0 0 40 8 0 0 0 0 0 0 40 8 0 0 0 0 0 0";
  require(ramen::loadMealState(forged("0 0 40 8 0 0 0 0 0 0"+base),untouched),"forged valid payload accepted");
  require(!ramen::loadMealState(forged("0 0 40 100 0 0 0 0 0 0"+base),untouched),"tickets above cap rejected");
  require(!ramen::loadMealState(forged("0 0 101 8 0 0 0 0 0 0"+base),untouched),"fullness above cap rejected");
  require(!ramen::loadMealState(forged("0 0 40 8 0 4 3 0 0 0"+base),untouched),"tray over capacity rejected");
  require(!ramen::loadMealState(forged("0 0 40 8 0 -1 0 0 0 0"+base),untouched),"negative item rejected");
  require(!ramen::loadMealState(forged("0 0 40 8 600 0 0 0 0 0"+base),untouched),"decay out of range rejected");
  require(!ramen::loadMealState(forged("2 0 40 8 0 0 0 0 0 0"+base),untouched),"bad flag rejected");
  require(!ramen::loadMealState(forged("0 0 40 2147483648 0 0 0 0 0 0"+base),untouched),"int overflow rejected");
  require(!ramen::loadMealState(forged("0 0 40 8 0 0 0 0 0 0"+base+" 7"),untouched),"trailing data rejected");
  require(!ramen::loadMealState("RTMEAL 2 0\n0",untouched) && !ramen::loadMealState("RTMEAL 4 0\n0",untouched) && !ramen::loadMealState(std::string(5000,'x'),untouched),"version and size bounds");
  // v2 migration: a v2 record (antidotes, no Miss Ramen tray) loads with an empty missTray.
  auto forged2=[](const std::string& payload) { return "RTMEAL 2 "+std::to_string(ramen::mealHash(payload))+"\n"+payload; };
  ramen::Restaurant migrated;
  require(ramen::loadMealState(forged2("0 0 40 8 0 0 0 0 0 0"+base+" 0 0 0 0"),migrated),"v2 record loads");
  require(migrated.diners[0].missTrayCount()==0 && migrated.diners[0].missTray[0]==0,"v2 migration leaves the Miss Ramen tray empty");
  // v3 rejects a Miss Ramen tray that breaks the combined capacity.
  auto forged3=[](const std::string& payload) { return "RTMEAL 3 "+std::to_string(ramen::mealHash(payload))+"\n"+payload; };
  require(!ramen::loadMealState(forged3("0 0 40 8 0 2 2 2 0 0"+base+" 0 0 0 0 2 2 2 0 0 0 0 0 0 0 0 0"),untouched),"combined tray over capacity rejected");
 }
 { // Fight Again restarts the fight from the counter, deterministically.
  // (SB4a: the fuzz below used to cover this by accident; its fights>0
  // check is seed-fragile (the pre-SB4a code scores fights=0 on seeds
  // 12345/777777/42), so the restart path gets a scripted route here.)
  ramen::Session s; finishOpening(s); winFight(s); openCounter(s);
  require(s.meal.counterOpen,"the counter opens after the win");
  for(int i=0;i<7;i++) nav(s,0,-1.f); // wrap down: Rest, Antidote, Festival, Talk, Cook, Leave, Fight Again
  require(s.meal.diners[0].cursor==ramen::kActionFightAgain,"the cursor lands on Fight Again");
  press(s,0);
  require(!s.meal.counterOpen && !ramen::fightOver(s.arena) && s.arena.targetHealth==1275,"Fight Again closes the counter and restarts the fight"); // 4-player presence: 600+225*3
 }
 { // 200000-tick four-player fuzz over the whole session: invariants always hold.
  std::uint32_t seed=987654321u; auto next=[&seed]() { seed=seed*1664525u+1013904223u; return seed>>8; };
  ramen::Session s; finishOpening(s); int opens=0,fights=0,orders=0,eats=0;
  for(int t=0;t<200000;t++) {
   acknowledgeGeno(s); Inputs in{}; auto fill=[&](int k) { auto& i=in[static_cast<std::size_t>(k)]; const auto r=next(); i.connected=(r&1)!=0; i.interact=(r&6)==6; i.fire=(r&24)==24; i.cancel=(r&224)==224; i.collect=(r&768)==768; i.dodge=(r&114688)==114688; i.z=static_cast<float>(static_cast<int>(r>>10)%3-1); i.x=static_cast<float>(static_cast<int>(r>>12)%3-1); };
   for(int k=0;k<4;k++) fill(k); // slots 0-3 draw first: the fuzz keeps its original 4-player random stream (presence is the 5th draw, as before the expansion)
   const auto presence=next()&15u;
   for(int k=4;k<12;k++) fill(k); /* slots 4-11 draw from the tail; presence-gated, so they cannot affect this 1-4 fuzz */ const bool wasOpen=s.meal.counterOpen; int trays=0; for(const auto& d:s.meal.diners) trays+=d.trayCount();
   if(t%3000==0 && !s.meal.counterOpen) { s.arena.targetHealth=0; s.arena.poltriumphDefeated=true; s.arena.boss.defeat(); }
   tick(s,in,presence);
   if(!wasOpen && s.meal.counterOpen) opens++;
   if(wasOpen && !s.meal.counterOpen && !ramen::fightOver(s.arena)) fights++;
   int after=0; for(const auto& d:s.meal.diners) after+=d.trayCount(); if(after>trays) orders++; if(after<trays) eats++;
   for(const auto& d:s.meal.diners) require(ramen::validDiner(d),"fuzzed diner valid");
   if(!wasOpen && s.meal.counterOpen) require(s.counterAllowed(),"counter only opens after a fight");
   require(s.opening.fightReady() && s.opening.ajitama==4,"opening stays complete");
   if(t%211==0) { ramen::Restaurant copy; require(ramen::loadMealState(ramen::saveMealState(s.meal),copy) && ramen::saveMealState(copy)==ramen::saveMealState(s.meal),"fuzz roundtrip"); require(ramen::validState(s.arena),"fuzzed fight valid"); }
  }
  // The restart path is covered deterministically above; the fuzz
  // coverage check keeps the states the random walk reliably visits.
  require(opens>0 && orders>0 && eats>0,"fuzz exercised the loop");
  std::cout<<"Restaurant fuzz: counter opened "<<opens<<"x, fights restarted "<<fights<<"x, orders "<<orders<<", meals "<<eats<<"\n";
 }
 std::cout<<"Restaurant loop: "<<checks<<" checks; fictional menu, tray inventory/tickets, eating rules, hunger tiers/decay/fight effects, capped rewards, opening still forced and starts the standard fight, counter only after the fight, RTMEAL 4 save validation, 200000-tick session fuzz PASS\n";
}
