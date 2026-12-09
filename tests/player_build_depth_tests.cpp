// Player build and progression depth: growing stronger is legible and chosen.
// Audits the XP curve against the campaign ledger, attribute/build diversity
// at campaign levels, and the synergy-effectiveness promise: Culinary
// Mastery, Kombu, Double Soup, Layered Umami, and the synergy bowls all
// advertise "+synergy effectiveness", so synergyPercent must actually scale
// synergy effects (it had zero consumers; every one of those picks was dead).
// Also: mastery tier-ups are announced, and the Emperor Chashu trophy says
// plainly that it has no combat effect before a player slots it.
#include <iostream>
#include <string>
#include "gameplay/session.h"
#include "gameplay/boss_xp.h"
#include "gameplay/bowl_builder.h"
using namespace ramen;
static int failures=0,checks=0;
static void require(bool ok,const std::string& msg) { ++checks; if(!ok) { ++failures; std::cout<<"FAIL: "<<msg<<"\n"; } }
static CharacterLevel atLevel(int level) { CharacterLevel c; c.level=level; return c; }
int main() {
 // --- XP curve vs campaign ledger (progression V2 amounts) ---
 {
  int bossXp=0;
  for(int i=0;i<static_cast<int>(BossId::Count);i++) {
   const auto id=static_cast<BossId>(i);
   bossXp+=bossVictoryXp(id,0,false); // Golden counted as the rematch
  }
  require(bossXp==10400,"19 first-time boss wins bank 10400 XP, got "+std::to_string(bossXp));
  const int ledger=bossXp+24*kStoryQuestCompletionXp+10*kDistrictShopFirstXp;
  require(ledger==17400,"thorough campaign ledger is 17400 XP, got "+std::to_string(ledger));
  CharacterLevel c;
  addXp(c,ledger,false);
  require(c.level==19 && c.xp==300,"thorough campaign reaches level 19 (300/1900 to 20), got level "+
   std::to_string(c.level)+" xp "+std::to_string(c.xp));
  require(attributePoints(c)==18,"level 19 grants 18 discretionary points");
  CharacterLevel bossesOnly; addXp(bossesOnly,bossXp,false);
  require(bossesOnly.level==14,"bosses-only path reaches level 14, got "+std::to_string(bossesOnly.level));
 }
 // --- Synergy effectiveness is real, not a dead number ---
 {
  // Umami Concentration (Kombu + Shoyu Tare): +15% egg damage, scaled by
  // the +25% synergy effectiveness Kombu itself grants: 15*125/100=18.
  Loadout umami; umami.bowlId="artisan";
  umami.ingredientIds={"shoyu_tare","kombu"};
  const auto plain=computeBuild(atLevel(1),umami);
  require(plain.synergyPercent==125,"Kombu grants 125% synergy effectiveness");
  require(plain.eggDamagePercent==100+5+10+18,
   "Umami Concentration scales with synergy effectiveness (egg 133), got "+std::to_string(plain.eggDamagePercent));
  // Culinary Mastery points move the same number: 10 points = +20%.
  CharacterLevel cook=atLevel(20);
  cook.attributes[static_cast<std::size_t>(Attribute::CulinaryMastery)]=10;
  const auto mastered=computeBuild(cook,umami);
  require(mastered.synergyPercent==145,"10 Culinary Mastery points reach 145% synergy");
  require(mastered.eggDamagePercent==100+5+10+21,
   "Culinary Mastery points strengthen synergy effects (egg 136), got "+std::to_string(mastered.eggDamagePercent));
  // Identity at 100%: no synergy sources, no change from the base values.
  Loadout base; base.bowlId="artisan"; base.ingredientIds={"shoyu_tare","nori"};
  const auto identity=computeBuild(atLevel(1),base);
  require(identity.synergyPercent==100 && identity.eggDamagePercent==115 && identity.dodgeCooldownPercent==90,
   "synergy scaling is the identity at 100%");
  // Impact-time synergy magnitudes scale through the same helper the arena
  // and regional encounter read (Dark Tare 15, Grand Emulsion 25, flat 5).
  BuildModifiers m; m.synergyPercent=100;
  require(m.synergyBonus(15)==15 && m.synergyBonus(25)==25 && m.synergyBonus(5)==5,
   "synergyBonus is the identity at 100%");
  m.synergyPercent=145;
  require(m.synergyBonus(15)==21 && m.synergyBonus(25)==36 && m.synergyBonus(5)==7,
   "synergyBonus scales impact-time synergy magnitudes at 145%");
  // Defensive synergy parts scale too: Braised Fortress -10% boss damage
  // at 125% synergy (Kombu slotted alongside) becomes -12%.
  Loadout fortress; fortress.bowlId="master_chef";
  fortress.ingredientIds={"chashu","menma","kombu"};
  const auto fort=computeBuild(atLevel(1),fortress);
  require(fort.synergyPercent==135,"Kombu + Master Chef Bowl reach 135% synergy");
  require(fort.bossDamagePercent==100-10-13,
   "Braised Fortress scales with synergy effectiveness (boss dmg 77), got "+std::to_string(fort.bossDamagePercent));
 }
 // --- Build diversity at level 20 (19 points): no build dominates ---
 {
  auto buildWith=[&](int vit,int str,int agi,int tech,int end,int prec,int cm) {
   CharacterLevel c=atLevel(20);
   c.attributes={vit,str,agi,tech,end,prec,cm};
   Loadout l; return computeBuild(c,l);
  };
  const auto aggressive=buildWith(0,10,0,4,0,5,0);
  const auto defensive=buildWith(10,0,4,0,5,0,0);
  const auto support=buildWith(4,0,5,0,0,0,10);
  require(aggressive.eggDamagePercent==120 && aggressive.chargePercent==108 && aggressive.eggSpeedPercent==110,
   "aggressive build: +20% egg, +8% charge, +10% egg speed");
  require(defensive.maxHealth==140 && defensive.stunPercent==90 && defensive.walkPercent==108,
   "defensive build: 140 HP, -10% stun, +8% walk");
  require(support.synergyPercent==120 && support.maxHealth==116 && support.walkPercent==110,
   "support build: 120% synergy, 116 HP, +10% walk");
  require(aggressive.eggDamagePercent>defensive.eggDamagePercent &&
          defensive.maxHealth>aggressive.maxHealth &&
          support.synergyPercent>aggressive.synergyPercent &&
          support.synergyPercent>defensive.synergyPercent,
   "each build leads on its own axis; none dominates");
 }
 // --- Builder derived-stats line states synergy effectiveness ---
 {
  BowlBuilder b; b.openBuilder();
  std::array<CharacterLevel,12> levels{}; std::array<PlayerLoadout,12> loadouts{};
  for(auto& l:loadouts) l=startingLoadout();
  grantIngredient(loadouts[0],"kombu");
  loadouts[0].ingredients[1]=ingredientIndex("kombu");
  const std::string text=bowlBuilderText(b,levels,loadouts,1u);
  require(text.find("Synergy +25%")!=std::string::npos,
   "builder derived stats state synergy effectiveness, got: "+text);
 }
 // --- Emperor Chashu: a trophy must say so before it costs a slot ---
 {
  const auto* emperor=ingredientById("emperor_chashu");
  require(emperor && std::string(emperor->effect).find("no combat effect")!=std::string::npos,
   "Emperor Chashu effect text states it has no combat effect");
 }
 // --- Mastery tier-up is announced, not silent ---
 {
  Session s;
  s.arena.masteryXp[0][kTechWokHei]=10;
  s.drainMasteryXp();
  require(s.ambientText.find("Wok Hei")!=std::string::npos &&
          s.ambientText.find("Competent")!=std::string::npos,
   "mastery tier-up announces technique and new tier, got: "+s.ambientText);
  require(s.ambientTextTicks>0,"mastery announcement carries banner ticks");
 }
 std::cout<<"player_build_depth: "<<checks<<" checks, "<<failures<<" failures\n";
 return failures?1:0;
}
