// Journal and inventory clarity (autonomous refinement, 2026-12-09):
// the records a player trusts state progress, effects, and equipped
// state in text, never color alone, and never leak undiscovered
// bosses or quests.
#include <array>
#include <cstdlib>
#include <iostream>
#include <string>
#include "gameplay/pause_menu.h"
#include "gameplay/session.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"journal/inventory assertion failed: "<<what<<"\n"; std::exit(1); } }
bool has(const std::string& s,const std::string& sub) { return s.find(sub)!=std::string::npos; }
using namespace ramen;
} // namespace
int main() {
 // --- Character sheet: XP progress, title, points, effects, equipped ---
 {
  std::array<CharacterLevel,12> levels{}; std::array<PlayerLoadout,12> loadouts{}; std::array<TechniqueMastery,12> mastery{};
  levels[0].level=5; levels[0].xp=450; levels[0].attributes[1]=3;
  loadouts[0]=startingLoadout();
  loadouts[0].bowl=3; loadouts[0].ownedBowls|=1u<<3; // Forged Iron
  const auto text=characterText(levels,loadouts,mastery);
  require(has(text,"XP 450/500 to Lv 6"),"sheet states XP progress to the next level");
  require(has(text,"Beginning cook"),"sheet states the level title");
  require(has(text,"Points 1 unspent (spend in the Bowl Builder)"),"sheet says where unspent points go");
  require(has(text,"Vitality +4 HP"),"sheet explains attribute effects in plain terms");
  require(has(text,"Culinary Mastery"),"sheet uses the Builder/manual attribute name");
  require(has(text,"Forged Iron Bowl (5 slots, capacity 9)"),"sheet states bowl slots and capacity");
  require(has(text,"10% less boss damage"),"sheet states the bowl specialization");
  require(has(text,"Equipped ingredients: Shoyu Tare, Nori"),"sheet names equipped ingredients, not only a count");
  require(has(text,"2 owned"),"sheet still states the owned ingredient count");
  // Max level reads as max, not a phantom next level.
  levels[0].level=kMaxLevel; levels[0].xp=4900;
  const auto maxed=characterText(levels,loadouts,mastery);
  require(has(maxed,"XP 4900 (max level)"),"sheet states max level instead of a next threshold");
  require(!has(maxed,"to Lv 51"),"sheet never promises level 51");
  // Hidden-builds sheet leaks none of it.
  const auto hidden=characterText(levels,loadouts,mastery,false);
  require(!has(hidden,"Bowl:") && !has(hidden,"Equipped ingredients"),"hidden sheet leaks no build systems");
 }
 // --- Journal campaign line: seals and roster counts, no leaks ---
 {
  Session s;
  const QuestDerivationInputs in{s.quests,s.story,s.hospital,s.fortune,s.winter,s.world};
  QuestJournalContext ctx{in,&s.bossProgress,&s.progress,&s.loadouts,true,-1,false,AreaId::Count,""};
  ctx.showCampaignProgress=true;
  const auto fresh=questJournalText(ctx);
  require(has(fresh,"Seals: 0/14"),"journal states seal progress");
  require(has(fresh,"Bosses defeated: 0/19"),"journal states roster progress as counts");
  // No undiscovered boss is named by the campaign line.
  for(int b=0;b<kBossCount;b++) {
   const auto* def=bossDef(static_cast<BossId>(b));
   if(def && def->displayName && std::string(def->displayName).size()>3)
    require(!has(fresh,def->displayName),"fresh journal names no undiscovered boss");
  }
  // Default context stays byte-identical for existing pins.
  QuestJournalContext plain{in,&s.bossProgress,&s.progress,&s.loadouts,true,-1,false,AreaId::Count,""};
  require(!has(questJournalText(plain),"Seals:"),"campaign line is opt-in for production");
 }
 // --- Inventory catalogs: every item states what it does ---
 {
  for(const auto& b:kBowls) require(b.specialization && *b.specialization,"every bowl states its specialization");
  for(const auto& i:kIngredients) require(i.effect && *i.effect,"every ingredient states its effect");
  for(const auto& t:kTechniques) require(t.effect && *t.effect,"every technique states its effect");
  for(const auto& s:kSoy) require(s.effect && *s.effect,"every soy states its effect");
  require(validBowls() && validIngredients(),"catalogs valid");
 }
 std::cout<<"journal_inventory: "<<checks<<" checks passed\n";
 return 0;
}
