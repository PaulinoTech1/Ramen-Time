#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <locale>
#include <sstream>
#include <string>
#include <vector>
#include "arena.h"
#include "ingredients.h"
#include "loadouts.h"
#include "players.h"
namespace ramen {
// MAKE WORCESTER PLAYABLE Phase 1: the first playable ramen recipe.
//
// The Kuru Kuru counter could only sell bowls. Now the cook teaches the
// player to prepare one. Four stages, one live mechanic, one evaluation:
//
//   1. Broth: pick a broth foundation the party owns. Before the party
//      owns Chintan, the cook offers a house Chintan lesson; finishing a
//      bowl with it grants Chintan to every loadout (the Technocopia
//      reward rule: ingredients go to all four players).
//   2. Noodles: pick a noodle and a target texture (Firm / Standard /
//      Soft). The counter pantry stocks all four noodle types, so the
//      choice is live from the first bowl; the player's own pantry
//      (broths, tares, oils, toppings) gates the other stages.
//   3. Heat: the one live mechanic. Hold Confirm to heat, release to
//      cool. Doneness rises only while the broth sits in the band
//      [80, 95]; above 95 the pot scorches, and scorch recovers when the
//      broth cools back down. No frame-perfect input: the band is 15
//      wide, the gauge moves one unit every other tick, and scorch takes
//      100 ticks to ruin a bowl. Doneness 100 moves on to tare.
//   4. Tare and assembly: pick a tare (left/right picks an optional
//      aromatic oil), then a topping (or none), then confirm to finish.
//
// Evaluation is a pure function of the actual choices and the heat
// performance (see evaluateBowl): TEXTURE / BALANCE / TEMPERATURE /
// COMPOSITION / TECHNIQUE, each 0-100, overall the mean. There is no
// globally optimal recipe: every broth reaches the same ceiling through
// a different harmonious tare pairing, and a non-harmonious pairing
// still cooks a good bowl. Taste is not presented as science: the
// numbers are the cook's judgment of technique and balance, not a
// measurement of flavor.
//
// Progression is options, not passive bonuses: cooking never raises a
// score by level. Rewards are one-time milestones, 25 XP for the first
// bowl with each broth foundation (bounded 125 XP total, provisional
// pending the full content-budget doc), granted by the Session through
// the RTCOOK mask, never twice. Cooking consumes no loadout ingredients
// and no tickets; the counter pantry supplies the pot.
//
// The modal consumes the frame like the Bowl Builder and the Perfect
// Pressure challenge. Phase 2 roles: the player who confirmed Cook at
// the counter is the head cook and drives selection (cursor + confirm
// advances); everyone present holds Confirm to heat the pot. Heating is
// binary, so more controllers never heat faster or cook better ramen.
// If the head cook leaves the party or disconnects, the role passes
// explicitly to the lowest present, connected player and the modal says
// so (notice 3). Any player can still dodge out: leaving is not
// selection, and that matches the Bowl Builder and Pressure modals.
// Interrupted cooking is a safe restart: only the four persistent
// RTCOOK fields are saved, the modal itself is never persisted, and an
// abandoned bowl grants nothing.
inline constexpr int kCookingBrothCount=6;
inline constexpr const char* kCookingBrothIds[kCookingBrothCount]={"chintan_broth","paitan_broth","tonkotsu_broth","chicken_broth","vegetable_broth","pressure_broth"};
inline constexpr int kCookingHeatBandMin=80,kCookingHeatBandMax=95;
// Phase 4: the pressure broth is consistent, so the heat band is wider
// when cooking with it (75-97). The band is a property of the chosen
// broth, not a global: every other broth keeps 80-95. The wider band is
// forgiving but not risk-free: above 97 the pot still scorches.
inline int cookingHeatBandMin(int broth) { return broth==27?75:kCookingHeatBandMin; }
inline int cookingHeatBandMax(int broth) { return broth==27?97:kCookingHeatBandMax; }
inline constexpr int kCookingDonenessTarget=100;
inline constexpr int kCookingFirstBowlXp=25;
inline int cookingBrothBit(const std::string& id) {
 for(int i=0;i<kCookingBrothCount;i++) if(id==kCookingBrothIds[static_cast<std::size_t>(i)]) return i;
 return -1;
}
// Each broth pairs harmoniously with exactly two tares. The third tare
// still cooks; it scores lower on BALANCE, not zero.
inline bool cookingHarmonious(const std::string& broth,const std::string& tare) {
 if(broth=="chintan_broth") return tare=="shio_tare" || tare=="shoyu_tare";
 if(broth=="paitan_broth") return tare=="miso_tare" || tare=="shoyu_tare";
 if(broth=="tonkotsu_broth") return tare=="shoyu_tare" || tare=="miso_tare";
 if(broth=="chicken_broth") return tare=="shio_tare" || tare=="shoyu_tare";
 if(broth=="vegetable_broth") return tare=="shio_tare" || tare=="miso_tare";
 if(broth=="pressure_broth") return tare=="shoyu_tare" || tare=="shio_tare"; // the clean, consistent broth pairs with the clean tares
 return false;
}
// Noodle ideal texture (game rules, not culinary claims): 0 firm,
// 1 standard, 2 soft. Thin noodles overcook fast, thick noodles need
// time, high-hydration is balanced, firm low-hydration holds firm.
inline int cookingNoodleIdeal(const std::string& noodle) {
 if(noodle=="thin_alkaline_noodles") return 0;
 if(noodle=="thick_wavy_noodles") return 2;
 if(noodle=="high_hydration_noodles") return 1;
 if(noodle=="firm_low_hydration_noodles") return 0;
 return 1;
}
inline const char* cookingTextureName(int target) { return target==0?"Firm":target==1?"Standard":"Soft"; }
struct BowlEvaluation { int texture{},balance{},temperature{},composition{},technique{},overall{}; const char* grade{""}; };
inline const char* cookingGrade(int overall) {
 if(overall>=90) return "Exceptional";
 if(overall>=75) return "Good bowl";
 if(overall>=60) return "Solid bowl";
 if(overall>=40) return "Edible";
 return "Needs work";
}
inline BowlEvaluation evaluateBowl(const std::string& broth,const std::string& noodle,int textureTarget,const std::string& tare,bool hasOil,bool hasTopping,int peakScorch,int inBandTicks,int heatTicks) {
 BowlEvaluation e;
 const int ideal=cookingNoodleIdeal(noodle);
 const int target=std::clamp(textureTarget,0,2);
 const int scorchPeak=std::clamp(peakScorch,0,100);
 const int match=target==ideal?30:(std::abs(target-ideal)==1?15:0);
 const int clean=scorchPeak<30?10:0; // a clean cook (never badly scorched) reads in the texture
 e.texture=std::clamp(50+match+clean,0,100);
 e.balance=std::clamp(60+(cookingHarmonious(broth,tare)?25:10),0,100);
 e.temperature=std::clamp(100-scorchPeak,0,100); // the worst scorch of the cook, not the final reading
 e.composition=std::clamp(60+(hasTopping?15:0)+(hasOil?10:0)+((hasTopping&&hasOil)?15:0),0,100);
 e.technique=heatTicks>0?static_cast<int>(std::clamp<long long>(static_cast<long long>(inBandTicks)*100/std::max(1,heatTicks),0,100)):0; // control quality, not level
 e.overall=(e.texture+e.balance+e.temperature+e.composition+e.technique)/5;
 e.grade=cookingGrade(e.overall);
 return e;
}
enum class CookingStage { Broth=0, Noodles=1, Heat=2, Tare=3, Assembly=4, Done=5 };
enum class CookingOutcome { None=0, Completed=1, Closed=2, Served=3 };
struct Cooking {
 bool open{};
 CookingStage stage{CookingStage::Broth};
 int cursor{};
 // Selection lists, snapshotted at open from the present party's owned
 // ingredients (union across present players). -1 in the oil/topping
 // lists means "none". The broth list never holds -1.
 std::vector<int> brothOptions{},tareOptions{},oilOptions{},toppingOptions{};
 bool houseLesson{}; // the listed Chintan is the cook's lesson, owned by nobody present yet
 int oilCursor{}; // Tare stage secondary choice (left/right); 0 is "none"
 int textureTarget{1}; // Noodles stage secondary choice (left/right); 0 firm, 1 standard, 2 soft
 // Heat stage (live, transient). The pot is already simmering at 80 when
 // the noodles go in, so the band is reachable immediately and the
 // technique score measures control, not the ramp from cold.
 int temperature{80},doneness{},scorch{},peakScorch{},inBandTicks{},heatTicks{},heatParity{};
 int notice{}; // 0 none, 1 noodles ready, 2 bowl ruined (scorched), start over at the noodles, 3 head-cook handoff (Phase 2)
 int headCook{-1}; // Phase 2: slot driving selection + confirm advances; everyone present holds Confirm to heat
 // Completion (transient): read once by the Session when step() returns
 // Completed, then the modal shows the evaluation until it is closed.
 int completedBroth{-1}; // ingredient index of the finished bowl's broth
 int completedTare{-1}; // ingredient index of the finished bowl's tare (Phase 3: the serve path reads it)
 bool completedWasHouseLesson{};
 bool serveOffered{}; // Phase 3: an order is active, so the Done screen offers to serve the bowl
 std::string orderHint{}; // Phase 3: the active order, shown at the top of the modal (set at openCooking)
 std::string serveTo{"Mabel"}; // who the Done screen serves: Mabel, or the day's counter regular once her order is done
 bool restaurantEntry{}; // Phase 6: this bowl is the struggling restaurant's competition entry; the Session records its overall on completion
 bool competitionEntry{}; // Phase 8: this bowl is the Last Bowl competition entry; the Session judges it on completion
 bool festivalEntry{}; // Phase 9: this bowl is a festival amateur competition entry; the Session judges it on completion
 bool lateNightEntry{}; // Phase 9: this bowl is for the chef at 2:13 AM; the Session records it as cooked on completion
 bool missRamenEntry{}; // play-test 2026-12-13: the Miss Ramen errand, cooking the house #812 with June; the Session finishes the errand on completion
 BowlEvaluation evaluation{};
 // Choices, recorded as each stage is left: the cursor is shared across
 // stages, so the finished bowl reads these, never the live cursor.
 int chosenBroth{-1},chosenNoodle{-1},chosenTare{-1},chosenOil{-1},chosenTopping{-1};
 std::string grantNote{}; // set by the Session on Completed: what the bowl actually granted, shown on the Done screen
 std::array<bool,12> confirmHeld{},navHeld{},xHeld{},dodgeHeld{},seen{};
 // Persistent state (RTCOOK 1). The modal itself is never saved.
 bool firstBowlDone{};
 int firstCookedMask{}; // one bit per broth foundation in kCookingBrothIds order
 int bowlsCooked{};
 int bestScore{-1};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); xHeld.fill(true); dodgeHeld.fill(false); }
 void openCooking(const std::array<PlayerLoadout,12>& loadouts,unsigned presence,int opener=-1) {
  brothOptions.clear(); tareOptions.clear(); oilOptions.clear(); toppingOptions.clear();
  auto owns=[&](int idx) {
   for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && (loadouts[i].ownedIngredients&(1u<<static_cast<unsigned>(idx)))!=0) return true;
   return false;
  };
  houseLesson=false;
  for(int b=0;b<kCookingBrothCount;b++) {
   const int i=ingredientIndex(kCookingBrothIds[static_cast<std::size_t>(b)]);
   if(i<0) continue;
   if(owns(i)) brothOptions.push_back(i);
   else if(i==22) { brothOptions.push_back(i); houseLesson=true; } // the cook's Chintan lesson
  }
  for(int i=0;i<3;i++) if(owns(i)) tareOptions.push_back(i);
  oilOptions.push_back(-1);
  for(int i=3;i<8;i++) if(owns(i)) oilOptions.push_back(i);
  toppingOptions.push_back(-1);
  // Category scan, not a fixed range: the Emperor Chashu (index 28) is a
  // Topping and a culinary trophy, so owning it must offer it here.
  for(int i=0;i<static_cast<int>(kIngredients.size());i++)
   if(kIngredients[static_cast<std::size_t>(i)].category==IngredientCategory::Topping && owns(i)) toppingOptions.push_back(i);
  // The starting loadout owns Shoyu Tare and Nori, so the tare and topping
  // lists are never empty; the pantry stocks every noodle. The broth list
  // always holds at least the house Chintan. Guard anyway: a modal with an
  // empty list cannot advance, so refuse to open instead of softlocking.
  if(brothOptions.empty() || tareOptions.empty() || toppingOptions.empty()) { open=false; serveOffered=false; orderHint.clear(); restaurantEntry=false; competitionEntry=false; festivalEntry=false; lateNightEntry=false; missRamenEntry=false; return; }
  // Phase 2 roles: the player who confirmed Cook at the counter drives
  // selection; anyone present can heat. Fall back to the lowest present
  // slot when the opener is not in the party (defensive; the counter
  // only fires Cook from a present player).
  headCook=-1;
  if(opener>=0 && opener<12 && (presence&(1u<<static_cast<unsigned>(opener)))!=0) headCook=opener;
  else for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) { headCook=static_cast<int>(i); break; }
  stage=CookingStage::Broth; cursor=0; oilCursor=0; textureTarget=1;
  temperature=80; doneness=0; scorch=0; peakScorch=0; inBandTicks=0; heatTicks=0; heatParity=0;
  notice=0; completedBroth=-1; completedTare=-1; completedWasHouseLesson=false; evaluation=BowlEvaluation{};
  chosenBroth=-1; chosenNoodle=-1; chosenTare=-1; chosenOil=-1; chosenTopping=-1; grantNote.clear();
  seen.fill(false);
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) seen[i]=true;
  open=true; requireRelease();
 }
 void close() { open=false; serveOffered=false; orderHint.clear(); restaurantEntry=false; competitionEntry=false; festivalEntry=false; lateNightEntry=false; missRamenEntry=false; requireRelease(); }
 static int wrapIndex(int cursorValue,std::size_t size) { const int n=static_cast<int>(size); return ((cursorValue%n)+n)%n; }
 int selectedBroth() const { return brothOptions.empty()?-1:brothOptions[static_cast<std::size_t>(wrapIndex(cursor,brothOptions.size()))]; }
 int selectedTare() const { return tareOptions.empty()?-1:tareOptions[static_cast<std::size_t>(wrapIndex(cursor,tareOptions.size()))]; }
 int selectedTopping() const { return toppingOptions.empty()?-1:toppingOptions[static_cast<std::size_t>(wrapIndex(cursor,toppingOptions.size()))]; }
 int selectedOil() const { return oilOptions.empty()?-1:oilOptions[static_cast<std::size_t>(wrapIndex(oilCursor,oilOptions.size()))]; }
 // One heat tick: the gauge drifts toward the band only while Confirm is
 // held, and only every other tick, so the band takes real feathering.
 // Returns true when the stage just completed or just ruined the bowl.
 bool heatTick(bool heating) {
  if(heatTicks<100000) heatTicks++; // saturate like the other modal tick counters: the heat stage can sit below the band indefinitely
  heatParity=((heatParity%2)+2)%2;
  heatParity=(heatParity+1)%2;
  temperature=std::clamp(temperature,0,100);
  if(heatParity==0) temperature=std::clamp(temperature+(heating?1:(temperature>65?-1:0)),0,100); // the pot sits on a lit stove: releasing cools to a simmer, not to cold
  if(temperature>=cookingHeatBandMin(chosenBroth) && temperature<=cookingHeatBandMax(chosenBroth)) { if(inBandTicks<100000) inBandTicks++; if(doneness<kCookingDonenessTarget) doneness++; }
  else if(temperature>cookingHeatBandMax(chosenBroth)) { if(scorch<100) scorch++; peakScorch=std::max(std::clamp(peakScorch,0,100),scorch); }
  else if(scorch>0) scorch--; // the pot recovers when it cools back down
  if(doneness>=kCookingDonenessTarget) { stage=CookingStage::Tare; cursor=0; notice=1; return true; }
  if(scorch>=100) {
   // Ruined: no ingredient or reward is lost (the pantry supplies the
   // pot), the player starts over at the noodle choice.
   stage=CookingStage::Noodles; cursor=0; temperature=80; doneness=0; scorch=0; peakScorch=0; inBandTicks=0; heatTicks=0; heatParity=0; notice=2;
   return true;
  }
  return false;
 }
 void finishBowl() {
  const int broth=chosenBroth;
  const int noodle=chosenNoodle;
  completedBroth=broth;
  completedTare=chosenTare;
  completedWasHouseLesson=houseLesson && broth==22;
  chosenOil=selectedOil(); chosenTopping=selectedTopping();
  const int catalog=static_cast<int>(kIngredients.size());
  // Category, not just catalog range: a broth in the topping slot is
  // not a topping and earns no composition credit.
  if(chosenOil<0 || chosenOil>=catalog || kIngredients[static_cast<std::size_t>(chosenOil)].category!=IngredientCategory::AromaOil) chosenOil=-1;
  if(chosenTopping<0 || chosenTopping>=catalog || kIngredients[static_cast<std::size_t>(chosenTopping)].category!=IngredientCategory::Topping) chosenTopping=-1;
  if(broth<0 || broth>=catalog || noodle<16 || noodle>19 || chosenTare<0 || chosenTare>2 ||
     cookingBrothBit(kIngredients[static_cast<std::size_t>(broth)].id)<0) { evaluation=BowlEvaluation{}; evaluation.grade=cookingGrade(0); stage=CookingStage::Done; return; }
  const auto& brothDef=kIngredients[static_cast<std::size_t>(broth)];
  const auto& noodleDef=kIngredients[static_cast<std::size_t>(noodle)];
  const auto& tareDef=kIngredients[static_cast<std::size_t>(chosenTare)];
  evaluation=evaluateBowl(brothDef.id,noodleDef.id,textureTarget,tareDef.id,chosenOil>=0,chosenTopping>=0,peakScorch,inBandTicks,heatTicks);
  stage=CookingStage::Done;
 }
 // Step the modal. The head cook's confirm edges advance stages; in the
 // Heat stage Confirm is a hold (heat), not an edge, and anyone present
 // can hold it. Dodge closes (abandons the bowl, grants nothing) for any
 // player. Other players' navigation and confirms are ignored, so two
 // players pressing at once never fight over one cursor; the head cook's
 // edge is the only advance in a tick. If the head cook disconnects, the
 // role passes to the lowest present, connected player (notice 3).
 CookingOutcome step(const std::array<Input,12>& in,unsigned presence) {
  if(!open) return CookingOutcome::None;
  if(stage<CookingStage::Broth || stage>CookingStage::Done) { close(); return CookingOutcome::Closed; } // corrupt stage: fail closed, never softlock
  // Phase 2 explicit handoff: the head cook drives selection. If the head
  // cook is gone (left the party or disconnected), the role passes to the
  // lowest present, connected player and the modal says so (notice 3).
  // Nobody is unseated for holding cancel: cancel only gates input.
  // Nobody present and connected means the modal waits; reconnecting
  // resumes it. There is no softlock here: the role is recomputed every
  // tick from presence + connected, never from a stale assignment.
  const bool headActive=headCook>=0 && headCook<12 && (presence&(1u<<static_cast<unsigned>(headCook)))!=0 && in[static_cast<std::size_t>(headCook)].connected;
  if(!headActive) {
   for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && in[i].connected) {
    if(static_cast<int>(i)!=headCook) { headCook=static_cast<int>(i); notice=3; }
    break;
   }
  }
  bool heating=false;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel && (in[i].interact || in[i].fire)) heating=true;
  const auto stageBeforeHeat=stage;
  if(stage==CookingStage::Heat) heatTick(heating);
  if(stageBeforeHeat==CookingStage::Heat && stage!=CookingStage::Heat) {
   // Doneness completed (or the pot ruined) on this tick: the press that
   // was heating must not land as an advance in the new stage. Force a
   // release first, like openCooking does.
   confirmHeld.fill(true);
  }
  for(unsigned i=0;i<12;i++) {
   // Joiner rule: an absent, disconnected, or cancel-gated slot latches
   // every held flag, so joining (or releasing cancel) while holding a
   // button manufactures no first-tick edge. Release-then-press acts.
   // A slot first seen mid-modal latches its actual inputs that tick.
   if((presence&(1u<<i))==0 || !in[i].connected) {
    confirmHeld[i]=navHeld[i]=xHeld[i]=dodgeHeld[i]=true; seen[i]=false;
    continue;
   }
   if(in[i].cancel) {
    confirmHeld[i]=navHeld[i]=xHeld[i]=dodgeHeld[i]=true;
    continue;
   }
   if(!seen[i]) {
    seen[i]=true;
    confirmHeld[i]=in[i].interact || in[i].fire;
    navHeld[i]=std::abs(Arena::safe(in[i].z))>.3f;
    xHeld[i]=std::abs(Arena::safe(in[i].x))>.3f;
    dodgeHeld[i]=in[i].dodge;
    continue;
   }
   const bool active=true;
   if(in[i].dodge && !dodgeHeld[i]) { close(); return CookingOutcome::Closed; }
   dodgeHeld[i]=in[i].dodge;
   const bool down=active && (in[i].interact || in[i].fire), edge=down && !confirmHeld[i];
   confirmHeld[i]=down;
   // Phase 2 input isolation: only the head cook moves the cursor or
   // advances stages. Everyone's held state is still tracked, so an
   // edge is never manufactured by a later handoff. Dodge above stays
   // open to every player: leaving is not selection.
   const bool isHead=static_cast<int>(i)==headCook;
   const float x=active?Arena::safe(in[i].x):0.f;
   const int xDirection=x<-.5f?-1:x>.5f?1:0;
   if(isHead && xDirection!=0 && !xHeld[i]) {
    if(stage==CookingStage::Noodles) textureTarget=(((textureTarget%3)+3)%3+xDirection+3)%3;
    else if(stage==CookingStage::Tare && !oilOptions.empty()) oilCursor=(wrapIndex(oilCursor,oilOptions.size())+xDirection+static_cast<int>(oilOptions.size()))%static_cast<int>(oilOptions.size());
    notice=0;
   }
   xHeld[i]=std::abs(x)>.3f;
   const float z=active?Arena::safe(in[i].z):0.f;
   const int zDirection=z<-.5f?-1:z>.5f?1:0;
   std::size_t listSize=0;
   if(stage==CookingStage::Broth) listSize=brothOptions.size();
   else if(stage==CookingStage::Noodles) listSize=4;
   else if(stage==CookingStage::Tare) listSize=tareOptions.size();
   else if(stage==CookingStage::Assembly) listSize=toppingOptions.size();
   if(isHead && zDirection!=0 && !navHeld[i] && listSize>0) { cursor=(wrapIndex(cursor,listSize)+zDirection+static_cast<int>(listSize))%static_cast<int>(listSize); notice=0; }
   navHeld[i]=std::abs(z)>.3f;
   if(edge) {
    if(stage==CookingStage::Done) {
     if(!isHead) continue; // serving is the head cook's commitment; anyone may still dodge out (keep it)
     // Phase 3: with an order active, Confirm serves the bowl to the
     // customer (the Session evaluates it); Dodge keeps it and closes.
     // Without an order, Confirm just closes, as before.
     if(serveOffered) { close(); return CookingOutcome::Served; }
     close(); return CookingOutcome::Closed;
    }
    if(stage==CookingStage::Heat) continue; // Confirm is the heat hold here, not an advance
    if(!isHead) continue; // selection advances belong to the head cook
    if(stage==CookingStage::Assembly) {
     finishBowl();
     return CookingOutcome::Completed;
    }
    if(stage==CookingStage::Broth) { chosenBroth=selectedBroth(); stage=CookingStage::Noodles; cursor=0; }
    else if(stage==CookingStage::Noodles) { chosenNoodle=16+wrapIndex(cursor,4); stage=CookingStage::Heat; }
    else if(stage==CookingStage::Tare) { chosenTare=selectedTare(); stage=CookingStage::Assembly; cursor=0; }
    notice=0;
    return CookingOutcome::None; // first edge wins the tick
   }
  }
  return CookingOutcome::None;
 }
};
inline bool validCooking(const Cooking& c) {
 if(c.firstCookedMask<0 || c.firstCookedMask>=64 || c.bowlsCooked<0 || c.bowlsCooked>100000 || c.bestScore<-1 || c.bestScore>100) return false;
 // Consistency the grant path maintains: a cooked bowl sets the first
 // flag, a broth bit, and a best score together.
 if(c.bowlsCooked==0) return !c.firstBowlDone && c.firstCookedMask==0 && c.bestScore==-1;
 return c.firstBowlDone && c.firstCookedMask!=0 && c.bestScore>=0;
}
inline std::string saveCooking(const Cooking& c) {
 std::ostringstream s; s.imbue(std::locale::classic());
 s<<(c.firstBowlDone?1:0)<<' '<<c.firstCookedMask<<' '<<c.bowlsCooked<<' '<<c.bestScore;
 const auto payload=s.str();
 return "RTCOOK 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadCooking(const std::string& text,Cooking& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTCOOK" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 Cooking c; int first{-1};
 if(!(s>>first>>c.firstCookedMask>>c.bowlsCooked>>c.bestScore)) return false;
 if(first!=0 && first!=1) return false;
 c.firstBowlDone=first==1;
 s>>std::ws; if(!s.eof() || !validCooking(c)) return false;
 // Canonical payload only: a plus-signed or leading-zero spelling with
 // a matching hash is not a record this game wrote.
 std::ostringstream canon; canon.imbue(std::locale::classic());
 canon<<(c.firstBowlDone?1:0)<<' '<<c.firstCookedMask<<' '<<c.bowlsCooked<<' '<<c.bestScore;
 if(canon.str()!=payload) return false;
 destination=c; return true;
}
inline std::string cookingText(const Cooking& c,unsigned presence) {
 if(!c.open) return "";
 if(c.stage<CookingStage::Broth || c.stage>CookingStage::Done) return ""; // corrupt stage renders nothing
 std::string text=c.missRamenEntry
  ?"COOKING AT MISS RAMEN | June shows you the house #812 at her stove. No tickets, no ingredients spent; her pantry supplies the pot.\n"
  :"COOKING AT THE KURU KURU COUNTER | The cook shows you the pot. No tickets, no ingredients spent; the pantry supplies the pot.\n";
 if(!c.orderHint.empty()) text+="ORDER: "+c.orderHint+"\n";
 if(c.restaurantEntry) text+="Signature bowl for the struggling restaurant's competition entry.\n";
 if(c.competitionEntry) text+="Competition entry for the Last Bowl.\n";
 if(c.festivalEntry) text+="Festival amateur competition entry.\n";
 if(c.lateNightEntry) text+="A bowl for the chef at 2:13 AM.\n";
 int presentCount=0; for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) ++presentCount;
 if(c.headCook>=0 && c.headCook<12) text+="Head cook: "+playerLabel(static_cast<unsigned>(c.headCook))+(presentCount<=1?" drives the choices. Hold Confirm to heat the pot.\n":" drives the choices. Everyone present holds Confirm to heat the pot.\n");
 if(c.notice==3 && c.headCook>=0 && c.headCook<12) text+="Handoff: "+playerLabel(static_cast<unsigned>(c.headCook))+" takes over the pot.\n";
 auto listLine=[&](const std::vector<int>& options,int cursorIndex,const char* noneLabel=nullptr) {
  std::string out;
  const int wrapped=options.empty()?-1:Cooking::wrapIndex(cursorIndex,options.size());
  for(std::size_t i=0;i<options.size();i++) {
   out+=(static_cast<int>(i)==wrapped?"> ":"  ");
   const int idx=options[i];
   if(idx<0) out+=noneLabel!=nullptr?noneLabel:"None";
   else if(idx>=static_cast<int>(kIngredients.size())) out+="Unknown";
   else { const auto& d=kIngredients[static_cast<std::size_t>(idx)]; out+=d.name; out+=" | "; out+=d.effect; }
   if(i+1<options.size()) out+="\n";
  }
  return out;
 };
 if(c.stage==CookingStage::Broth) {
  text+=presentCount<=1
   ?"STAGE 1 OF 5: BROTH | Up/Down: choose | Confirm: next | Circle: leave\nPick the broth foundation. Your owned broths are listed"
   :"STAGE 1 OF 5: BROTH | Up/Down: choose | Confirm: next | Circle: leave\nPick the broth foundation. The party's owned broths are listed";
  text+=c.houseLesson?" (the cook offers a house Chintan lesson for your first bowl; finishing with it teaches you Chintan).":".";
  // Milestone stated before commitment: the first finished bowl with a
  // broth foundation pays 25 XP to each present player, once per broth.
  text+="\n";
  for(std::size_t i=0;i<c.brothOptions.size();i++) {
   const int idx=c.brothOptions[i];
   if(idx<0 || idx>=static_cast<int>(kIngredients.size())) { text+=(static_cast<int>(i)==Cooking::wrapIndex(c.cursor,c.brothOptions.size())?"> ":"  ")+std::string("Unknown\n"); continue; }
   const auto& d=kIngredients[static_cast<std::size_t>(idx)];
   text+=(static_cast<int>(i)==Cooking::wrapIndex(c.cursor,c.brothOptions.size())?"> ":"  ")+std::string(d.name)+" | "+d.effect;
   const int bit=cookingBrothBit(d.id);
   if(bit>=0 && (c.firstCookedMask&(1<<bit))==0) text+=" | first bowl +25 XP";
   text+="\n";
  }
 } else if(c.stage==CookingStage::Noodles) {
  text+="STAGE 2 OF 5: NOODLES | Up/Down: noodle | Left/Right: target texture | Confirm: next | Circle: leave\nThe pantry stocks every noodle. Pick one, then pick how you want it cooked.\nTarget texture: "+std::string(cookingTextureName(c.textureTarget))+"\n";
  std::string noodles;
  static constexpr const char* names[4]={"Thin Alkaline Noodles","Thick Wavy Noodles","High-Hydration Noodles","Firm Low-Hydration Noodles"};
  static constexpr const char* ids[4]={"thin_alkaline_noodles","thick_wavy_noodles","high_hydration_noodles","firm_low_hydration_noodles"};
  // Ideal texture stated per noodle: Texture is judged against it, so
  // the target choice is informed, not a guess.
  for(int i=0;i<4;i++) { noodles+=(i==Cooking::wrapIndex(c.cursor,4)?"> ":"  ")+std::string(names[i])+" | cooks best "+cookingTextureName(cookingNoodleIdeal(ids[i])); if(i<3) noodles+="\n"; }
  text+=noodles+"\n";
  if(c.notice==2) text+="The last pot scorched past saving. The cook shakes her head, tips it out, and hands you fresh noodles. Try again.\n";
 } else if(c.stage==CookingStage::Heat) {
  std::string bar; for(int i=0;i<20;i++) bar+=c.temperature>=i*5+5?'#':'-';
  text+="STAGE 3 OF 5: HEAT | Hold Confirm to heat, release to cool | Circle: leave\n";
  // Gauge first: at font 1.3 the instruction prose pushed the live
  // gauge below the fold (2026-11-28 device finding), so the line the
  // player must watch sits directly under the stage header.
  text+="Heat ["+bar+"] "+std::to_string(c.temperature)+" | Band "+std::to_string(cookingHeatBandMin(c.chosenBroth))+"-"+std::to_string(cookingHeatBandMax(c.chosenBroth))+" | Doneness "+std::to_string(c.doneness)+"% | Scorch "+std::to_string(c.scorch)+"%\n";
  text+="Keep the broth in the band while the noodles cook. Doneness rises only in the band; above the band the pot scorches (cool below the band to recover scorch; sitting in the band does not).\n";
 } else if(c.stage==CookingStage::Tare) {
  text+="STAGE 4 OF 5: TARE AND SEASONING | Up/Down: tare | Left/Right: aromatic oil | Confirm: next | Circle: leave\nPick the tare. Left/Right picks an oil from your pantry, or none.\n";
  // Pairing stated before commitment: Balance is judged on the broth
  // and tare pairing, and the cook says which pairings she favors.
  if(c.chosenBroth>=0 && c.chosenBroth<static_cast<int>(kIngredients.size())) {
   const auto& brothDef=kIngredients[static_cast<std::size_t>(c.chosenBroth)];
   std::string favored;
   for(int tareIdx:{1,0,2}) {
    const auto& tareDef=kIngredients[static_cast<std::size_t>(tareIdx)];
    if(cookingHarmonious(brothDef.id,tareDef.id)) { if(!favored.empty()) favored+=" or "; favored+=tareDef.name; }
   }
   if(!favored.empty()) text+="The cook: "+std::string(brothDef.name)+" pairs best with "+favored+". Any tare still cooks; the pairing is judged on Balance.\n";
  }
  text+=listLine(c.tareOptions,c.cursor)+"\nOil: ";
  const int oil=c.selectedOil();
  if(oil<0) text+="none";
  else if(oil>=static_cast<int>(kIngredients.size())) text+="Unknown";
  else { const auto& d=kIngredients[static_cast<std::size_t>(oil)]; text+=std::string(d.name)+" | "+d.effect; }
  text+="\n";
  if(c.notice==1) text+="Noodles ready. The cook nods at the pot.\n";
 } else if(c.stage==CookingStage::Assembly) {
  text+="STAGE 5 OF 5: ASSEMBLY | Up/Down: topping | Confirm: finish the bowl | Circle: leave\nPick a topping, or none, then finish. The bowl is judged on what you actually chose.\nComposition rises with an oil and a topping together; none is a plainer bowl, not a failed one.\n";
  { // Restate the pot so the topping choice is made against the actual bowl, oil included.
   auto nameOf=[](int idx,const char* none){ return idx>=0 && idx<static_cast<int>(kIngredients.size())?kIngredients[static_cast<std::size_t>(idx)].name:none; };
   text+="In the pot: "+std::string(nameOf(c.chosenBroth,"no broth"))+", "+nameOf(c.chosenNoodle,"no noodles")+" ("+cookingTextureName(c.textureTarget)+"), "+nameOf(c.chosenTare,"no tare")+", oil: "+nameOf(c.selectedOil(),"none")+".\n";
  }
  text+=listLine(c.toppingOptions,c.cursor,"No topping")+"\n";
 } else {
  const auto& e=c.evaluation;
  text+="YOUR BOWL | "+std::string(e.grade)+" | Overall "+std::to_string(e.overall)+"/100\n";
  text+="Texture "+std::to_string(e.texture)+" | Balance "+std::to_string(e.balance)+" | Temperature "+std::to_string(e.temperature)+" | Composition "+std::to_string(e.composition)+" | Technique "+std::to_string(e.technique)+"\n";
  text+="Bowls cooked: "+std::to_string(c.bowlsCooked)+" | Best score: "+(c.bestScore<0?"none":std::to_string(c.bestScore))+"\n";
  { auto nameOf=[](int idx,const char* none){ return idx>=0 && idx<static_cast<int>(kIngredients.size())?kIngredients[static_cast<std::size_t>(idx)].name:none; };
    text+="The bowl: "+std::string(nameOf(c.chosenBroth,"no broth"))+", "+nameOf(c.chosenNoodle,"no noodles")+" ("+cookingTextureName(c.textureTarget)+"), "+nameOf(c.chosenTare,"no tare")+", oil: "+nameOf(c.chosenOil,"none")+", topping: "+nameOf(c.chosenTopping,"none")+".\n"; }
  if(!c.grantNote.empty()) text+=c.grantNote+"\n";
  text+=e.overall>=75?"The cook tastes it, nods once, and writes nothing down. That is high praise here.\n"
       :e.overall>=40?"The cook tastes it and shrugs, kindly. It eats fine; the pot can do better.\n"
       :"The cook tastes it, winces, and reaches for the water. The next pot starts clean.\n";
  text+=c.serveOffered?"Confirm: serve it to "+c.serveTo+" | Circle: keep it, back to the counter.\n":"Confirm or Circle: back to the counter.\n";
 }
 (void)presence;
 return text;
}
}
