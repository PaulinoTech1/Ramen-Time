#pragma once
#include "opening.h"
#include "restaurant.h"
#include "narrative.h"
#include "cats.h"
#include "weather.h"
#include "world.h"
#include "winter_romance.h"
#include "fortune.h"
#include "conversations.h"
#include "progression.h"
#include "quests.h"
#include "hospital.h"
#include "story_quests.h"
#include "loadouts.h"
namespace ramen {
// A fight is over when the final phase is beaten or every present player is down.
inline bool fightOver(const Arena& a) {
 if(!a.combat) return false;
 if(a.targetHealth==0) return true;
 bool any=false,living=false; for(const auto& p:a.players) if(p.present) { any=true; living=living||p.health>0; }
 return any && !living;
}
// Game flow: guided Market opening (arrival can be skipped) -> fight -> after the fight, the ramen counter loop.
struct Session {
 MarketOpening opening; Arena arena{makeOpeningFight()}; Restaurant meal; Narrative story; MarketCat cat; Weather weather; DistrictWorld world; WinterRomance winter; FortuneEncounter fortune; NpcChats chats; CampaignProgress progress; QuestLog quests; HospitalVisitor hospital; StoryQuestRuntime storyQuests;
 // Culinary Power Progression: per-player levels and Bowl Builder loadouts.
 // The opening fight is level 1 with the starting loadout, so the baseline
 // build (all 100s) is what a fresh Session fights with.
 std::array<CharacterLevel,4> levels{};
 std::array<PlayerLoadout,4> loadouts{startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout()};
 void applyBuilds() { for(unsigned i=0;i<4;i++) arena.build[i]=computePlayerBuild(levels[i],loadouts[i]); }
 // A boss win grants 100 XP to each present player; a repeat win (the same
 // player has already beaten a boss) grants half. The first win levels a
 // level-1 player to level 2. Called exactly once per victory: observe()
 // only returns true on the Active -> Victory transition.
 void awardVictoryXp(unsigned presence) {
  for(unsigned i=0;i<4;i++) if((presence&(1u<<i))!=0) {
   auto& c=levels[i];
   const bool repeat=c.bossWins>0;
   addXp(c,100,repeat);
   if(repeat) c.repeatWins=std::min(100000,c.repeatWins+1);
   else c.bossWins=std::min(100000,c.bossWins+1);
  }
  applyBuilds();
 }
 // Restore helpers for the RTLEVEL / RTLOADOUT records. Loadouts validate
 // against the current levels, so restore levels before loadouts.
 void beginLevelRestore() { levels={}; }
 void beginLoadoutRestore() { loadouts={startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout()}; }
 bool restoreLevels(const std::string& text) { std::array<CharacterLevel,4> c; if(!loadLevels(text,c)) return false; levels=c; applyBuilds(); return true; }
 bool restoreLoadouts(const std::string& text) { std::array<PlayerLoadout,4> l; if(!loadLoadouts(text,levels,l)) return false; loadouts=l; applyBuilds(); return true; }
 void beginProgressRestore() { progress=CampaignProgress{}; if(opening.fightReady()) progress.kind=RunKind::Legacy; }
 bool openSoy() {
  if(progress.shopOpen) { progress.close(); meal.requireRelease(); return true; }
  if(fortuneBlocking() || !counterAllowed() || !meal.counterOpen || story.active || cat.menuOpen) return false;
  progress.open(); return true;
 }
 bool fortuneBlocking() const { return fortune.blocking() && opening.stage!=OpeningStage::OutsideMarket; }
 // The counter is never reachable during the opening or while a fight is still in progress.
 void prepareFortuneRestore() { fortune.campaign=false; } // restore transaction only; no gameplay frame runs here
 void beginFortuneRestore() { fortune=FortuneEncounter::mainStory(); }
 void beginQuestRestore() { quests=QuestLog{}; }
 void beginHospitalRestore() { hospital=HospitalVisitor{}; }
 void beginChatRestore() { chats=NpcChats{}; chats.close(); }
 bool openNpcChat(unsigned presence) { if(fortuneBlocking() || !counterAllowed() || !world.exploring || winter.progress.active) return false; return chats.request(world,presence&15u,winter.progress.stage>0,fortune.complete()); }
 bool encounterEnded() const { return fightOver(arena) || progress.result!=RunResult::Active; }
 bool counterAllowed() const { return opening.fightReady() && encounterEnded(); }
 // Once per Activity restore, before loading RTSTORY. Missing/invalid story records keep safe defaults.
 void beginStoryRestore() { story=Narrative{}; if(meal.counterOpen && counterAllowed()) story.emit(StoryEvent::CounterVisit); }
 bool outdoors() const { return !meal.counterOpen && !fortuneBlocking() && (opening.stage==OpeningStage::OutsideMarket || world.exploring); }
 Weather localWeather() const { return outdoors()?weather:Weather{}; }
 CatWeather catWeather() const { return localWeather().raining()?CatWeather::Inclement:CatWeather::Calm; }
 void prepareArenaFrame(const std::array<Input,4>& in,unsigned presence) { if(fortuneBlocking() || world.exploring) return; for(int i=0;i<4;i++) if(in[static_cast<std::size_t>(i)].cancel) arena.cancelActions(i); arena.setPresence(presence&15u); }
 bool beginExploration(unsigned presence) { if(progress.shopOpen || fortuneBlocking() || !counterAllowed() || story.active || cat.menuOpen || winter.progress.active || chats.active() || storyPending(quests,story.visits,StoryTrigger::Counter)!=nullptr) return false; if(!world.exploring) { meal.counterOpen=false; story.close(); cat.close(); world.enter(presence); } return true; }
 bool restoreWorldState(const std::string& text) { DistrictWorld candidate; if(!loadWorld(text,candidate)) return false; if(candidate.exploring && (!counterAllowed() || meal.counterOpen || story.active || cat.menuOpen)) return false; world=candidate; return true; }
 void beginWinterRestore() { winter=WinterRomance{}; }
 bool openWinter(unsigned presence) { if(progress.shopOpen || fortuneBlocking() || chats.active() || !counterAllowed() || !world.exploring || world.area!=AreaId::Canal) return false; winter.arrive(world.visits[1]); return winter.open(world,presence&15u); }
 void beginWorldRestore() { world=DistrictWorld{}; }
 void beginWeatherRestore() { weather=Weather{}; }
 void beginCatRestore() { cat=MarketCat{}; }
 bool openCat() { if(progress.shopOpen || fortuneBlocking() || chats.active() || !meal.counterOpen || !counterAllowed()) return false; if(cat.menuOpen) { cat.close(); meal.requireRelease(); story.requireRelease(); return true; } return cat.open(story); }
 bool openCounter() { if(progress.shopOpen || fortuneBlocking() || chats.active() || !counterAllowed() || (world.exploring && world.area!=AreaId::Market)) return false; if(world.exploring) world.returnMarket(); if(!meal.counterOpen) { meal.open(); story.emit(StoryEvent::CounterVisit);
  // Solo Bowl (Quest 01): each counter opening is one observed day. The quest
  // log mirrors the visitor's stage; the achievement unlocks exactly once,
  // on the visit the order changes, with no combat reward attached.
  const bool changed=hospital.observeCounterVisit();
  if(hospital.observations>0) quests.discover(0);
  if(hospital.stage==HospitalStage::Routine) quests.activate(0);
  if(changed) { quests.unlockAchievement(0); quests.complete(0,3); }
  // Data-driven story quests (Phases C-G): the counter-visit clock is the
  // Narrative's visit count. Sync discovers/activates the quests whose
  // first beat has been reached, and record the Topology of Rain's
  // prediction against the actual outdoor weather.
  storySync(quests,story.visits,StoryTrigger::Counter);
  storyObserveRain(quests,story.visits,weather.raining());
 } return true; }
 void storyChoiceFight(unsigned presence) { if(storyQuests.lastChoiceQuest==21 && storyQuests.lastChoiceOption==2) { storyQuests.lastChoiceQuest=-1; startHungryFight(presence); } }
 void startHungryFight(unsigned presence) { if(fortuneBlocking()) return; progress.beginRun(RunKind::Rematch); chats.close(); winter.progress.close(); world.returnMarket(); arena=makeOpeningFight(); applyBuilds(); arena.setPresence(presence); meal.applyHunger(arena); meal.beginFight(); story.close(); cat.close(); }
 // RESTART FIGHT: resets only the fight (with current hunger). During the opening it only resets the hidden fight.
 void restartFight(unsigned presence) { if(fortuneBlocking()) return; if(!opening.fightReady()) { arena=makeOpeningFight(); meal.counterOpen=false; return; } startHungryFight(presence); }
 void step(const std::array<Input,4>& in,unsigned presence,Profiler* profiler=nullptr) {
  ProfileSpan simulation(profiler,ProfileMetric::CpuSimulation);
  presence&=15u;
  weather.step(); // One active fixed tick; opening/dialogue included, Android pause excluded.
  if(fortuneBlocking()) {
   if(fortune.step(in,presence)) {
    opening.requireRelease(); meal.requireRelease(); story.requireRelease(); cat.requireRelease();
    world.requireRelease(); winter.progress.requireRelease();
   }
   return; // No ordering/combat/economy/story/care/travel can run through the mandatory encounter.
  }
  if(progress.shopOpen) { progress.stepShop(in,presence,meal); if(!progress.shopOpen) meal.requireRelease(); return; }
  if(!opening.fightReady()) {
   // The opening's own fight is the unmodified standard fight: hunger never changes it.
   if(opening.step(in,presence)) { progress.beginRun(RunKind::Opening); arena=makeOpeningFight(); applyBuilds(); arena.setPresence(presence); meal.beginFight(); story.close(); cat.close(); }
   return;
  }
  if(world.exploring) {
   if(chats.active()) { chats.step(in,presence); if(!chats.active()) world.requireRelease(); return; }
   if(!winter.progress.active && chats.route(in,presence,world,winter.progress.stage>0,fortune.complete())) { world.requireRelease(); return; }
   if(world.area==AreaId::Canal) {
    winter.arrive(world.visits[1]); const bool wasWinter=winter.progress.active;
    winter.step(in,presence,world); // covered by CPU Simulation; preserve original counter-only NPC metric scope
    if(wasWinter || winter.progress.active) { world.requireRelease(); return; }
   }
   if(world.area==AreaId::Market && world.visits[0]!=storyQuests.lastMarketVisit) { storyQuests.lastMarketVisit=world.visits[0]; storySync(quests,world.visits[0],StoryTrigger::Market); }
   if(storyPending(quests,world.visits[0],StoryTrigger::Market)!=nullptr && storyStep(storyQuests,in,presence,quests,progress,world.visits[0],StoryTrigger::Market,progress.openingVictory)) { storyChoiceFight(presence); world.requireRelease(); return; }
   bool counter=false; for(unsigned i=0;i<4;i++) if(world.area==AreaId::Market && (presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel && in[i].collect) counter=true;
   if(counter) openCounter(); else world.step(in,presence,profiler);
   if(world.exploring && world.area==AreaId::Canal) winter.arrive(world.visits[1]); return;
  }
  // The counter anti-mash clock measures frames spent at the counter, not meal.step calls:
  // the cat menu, the customer story, and a pending story branch all consume the frame,
  // and a Leave pressed right after resolving a branch must not be swallowed for lack of meal ticks.
  if(meal.counterOpen) {
   { ProfileSpan npc(profiler,ProfileMetric::Npc); cat.tick(story); }
   if(cat.menuOpen) { cat.stepMenu(in,presence,story,meal); meal.requireRelease(); story.requireRelease(); if(meal.openTicks<100000) ++meal.openTicks; return; }
   const bool wasStory=story.active;
   { ProfileSpan npc(profiler,ProfileMetric::Npc); story.step(in,presence); }
   if(wasStory || story.active) { meal.requireRelease(); if(meal.openTicks<100000) ++meal.openTicks; return; }
   if(storyPending(quests,story.visits,StoryTrigger::Counter)!=nullptr && storyStep(storyQuests,in,presence,quests,progress,story.visits,StoryTrigger::Counter,progress.openingVictory)) { storyChoiceFight(presence); meal.requireRelease(); if(meal.openTicks<100000) ++meal.openTicks; return; }
   const auto action=meal.step(in,presence);
   if(action==CounterAction::Leave) { story.close(); progress.requireRelease(); }
   if(action==CounterAction::FightAgain) startHungryFight(presence);
   return;
  }
  if(encounterEnded()) for(unsigned i=0;i<4;i++) if((presence&(1u<<i))!=0 && in[i].connected && in[i].collect && !in[i].cancel) { openCounter(); return; }
  if(encounterEnded() && progress.result!=RunResult::Active) {
   for(unsigned i=0;i<4;i++) { bool down=(presence&(1u<<i)) && in[i].connected && !in[i].cancel && in[i].interact; bool edge=down&&!progress.confirmHeld[i]; progress.confirmHeld[i]=down;
    if(edge) { startHungryFight(presence); return; }
   }
  }
  if(progress.result==RunResult::Defeat) return; // Joining cannot silently resume a resolved encounter.
  for(unsigned i=0;i<4;i++) arena.soy[i]=progress.combatSoy(i);
  const bool active=!fightOver(arena);
  { ProfileSpan physics(profiler,ProfileMetric::Physics); arena.step(in); }
  if(active) meal.hungerTick(presence);
  if(progress.observe(arena,presence)) {
   if(progress.result==RunResult::Victory) awardVictoryXp(presence);
   else if(progress.result==RunResult::Defeat) {
    arena.boss.orbActive=false; arena.boss.impact=false; for(auto& egg:arena.eggs) egg.active=false;
    for(int i=0;i<4;i++) arena.cancelActions(i);
   }
  }
  if(arena.poltriumphDefeated && !meal.fightRewarded) meal.reward(presence);
 }
};
}
