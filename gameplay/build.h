#pragma once
#include <algorithm>
#include <array>
#include <string>
#include <vector>
#include "levels.h"
#include "bowls.h"
#include "ingredients.h"
#include "techniques.h"
#include "synergies.h"
namespace ramen {
// The per-player combat build: pure computation. The main agent wires this
// into the arena; nothing here touches arena state, input, or saves.
// Loadout validation (inside computeBuild, so the function is total and safe
// for any input):
//  * unknown ingredient/technique ids are ignored (treated as not equipped);
//  * unknown bowl ids fall back to the starting bowl (ordinary_ceramic);
//  * only the first N ingredients by loadout order count, where N is the
//    bowl's slot count; a repeated ingredient keeps only its first slot;
//  * ingredients whose total capacityCost exceeds the bowl's capacity are
//    dropped from the end of the list until it fits;
//  * technique-slot enforcement (techniqueSlotsForLevel) is the loadout
//    editor's job, not this function's: extra techniques here are ignored
//    only if their ids are unknown.
// Equilibrium (Ajitama Equilibrium): all equipped ingredient effects are
// 25% stronger. Implemented by computing each percent as base + attribute
// part + bowl part + technique part + ingredient/synergy part, then scaling
// ONLY the ingredient/synergy part by 1.25 (integer math, truncating) when
// equilibrium is equipped. Bowl and technique parts are never scaled.
// Dark Tare (+15% charged egg damage) is deliberately NOT folded into
// eggDamagePercent: it applies only to charged eggs, so the arena applies it
// at impact from activeSynergies(). Likewise the impact-time synergies
// (Smoked Inferno, Spicy Miso Burst, Thundering Shoyu, Midnight Tonkotsu,
// Grand Emulsion's +25% next charged egg) are arena-side; this struct only
// carries the percent/flag effects listed below.
// Resistance ceiling: bossDamagePercent floors at 30 (about 70% resistance).
struct BuildModifiers {
 int maxHealth{100};
 int eggDamagePercent{100};
 int walkPercent{100};
 int dodgeCooldownPercent{100};
 int chargePercent{100};
 int stunPercent{100};
 int bossDamagePercent{100};
 int eggSpeedPercent{100};
 int synergyPercent{100};
 int pickupBonus{0};
 int healOnPickup{0};
 bool ricochet{false};
 bool pressureDouble{false};
 bool garlicMark{false};
 bool chiliBurn{false};
 bool dodgeCuresPoison{false};
 bool chargeShield{false};
 int chargeShieldPercent{25};
 bool tareReduction{false};
 bool miseEnPlace{false};
 bool equilibrium{false};
};
struct Loadout {
 const char* bowlId{"ordinary_ceramic"};
 std::vector<std::string> ingredientIds;
 std::vector<std::string> techniqueIds;
};
inline BuildModifiers computeBuild(const CharacterLevel& level,const Loadout& loadout) {
 BuildModifiers m;
 // Bowl: unknown ids fall back to the starting bowl.
 const BowlDef* bowl=loadout.bowlId?bowlById(loadout.bowlId):nullptr;
 if(!bowl) bowl=bowlById("ordinary_ceramic");
 const std::string bowlId=bowl->id;
 // Ingredients: drop unknown ids, dedupe keeping the first occurrence, keep
 // only the first bowl->slots entries, then drop from the end until the
 // total capacityCost fits bowl->capacity.
 std::vector<const IngredientDef*> ings;
 for(const auto& id:loadout.ingredientIds) {
  const IngredientDef* def=ingredientById(id);
  if(!def) continue;
  bool seen=false;
  for(const auto* d:ings) if(d==def) { seen=true; break; }
  if(!seen) ings.push_back(def);
 }
 if(static_cast<int>(ings.size())>bowl->slots) ings.resize(static_cast<std::size_t>(bowl->slots));
 auto totalCost=[&] { int c=0; for(const auto* d:ings) c+=d->capacityCost; return c; };
 while(!ings.empty() && totalCost()>bowl->capacity) ings.pop_back();
 // Techniques: unknown ids are ignored.
 std::vector<const TechniqueDef*> techs;
 for(const auto& id:loadout.techniqueIds) {
  const TechniqueDef* def=techniqueById(id);
  if(def) techs.push_back(def);
 }
 auto hasIng=[&](const char* id) { for(const auto* d:ings) if(std::string(d->id)==id) return true; return false; };
 auto hasTech=[&](const char* id) { for(const auto* t:techs) if(std::string(t->id)==id) return true; return false; };
 std::vector<std::string> ingIds;
 for(const auto* d:ings) ingIds.emplace_back(d->id);
 const std::vector<std::string> syns=activeSynergies(ingIds);
 auto hasSyn=[&](const char* id) { for(const auto& s:syns) if(s==id) return true; return false; };
 // The Perfect Bowl: +2 to every attribute for this computation.
 std::array<int,kAttributeCount> attr=level.attributes;
 if(hasSyn("perfect_bowl")) for(auto& a:attr) a+=2;
 const auto at=[&](Attribute which) { return attr[static_cast<std::size_t>(which)]; };
 const bool equilibrium=hasTech("ajitama_equilibrium");
 // Scale only the ingredient/synergy part of a percent bonus by 1.25.
 auto scaled=[&](int ingredientPart) { return equilibrium?ingredientPart*125/100:ingredientPart; };
 // maxHealth: 100 + 4 per Vitality, bowl bonuses, synergy bonuses.
 int health=100+4*at(Attribute::Vitality);
 if(bowlId=="reinforced_street") health+=5;
 if(bowlId=="imperial" || bowlId=="legendary_worcester") health+=10;
 if(hasSyn("rich_foundation")) health+=10;
 if(hasSyn("iron_chef")) health+=15;
 m.maxHealth=health;
 // Egg damage: +2% per Strength; Shoyu Tare and Umami Concentration are
 // ingredient-derived (scaled by equilibrium); bowl bonuses are not.
 int ingEgg=0;
 if(hasIng("shoyu_tare")) ingEgg+=10;
 if(hasSyn("umami_concentration")) ingEgg+=15;
 int bowlEgg=0;
 if(bowlId=="artisan") bowlEgg+=5;
 if(bowlId=="imperial") bowlEgg+=5;
 m.eggDamagePercent=100+2*at(Attribute::Strength)+bowlEgg+scaled(ingEgg);
 // Walk speed: +2% per Agility; oils and Swift Garnish are ingredient-derived.
 int ingWalk=0;
 if(hasIng("scallion_oil")) ingWalk+=5;
 if(hasIng("wood_ear")) ingWalk+=5;
 if(hasSyn("swift_garnish")) ingWalk+=5;
 m.walkPercent=100+2*at(Attribute::Agility)+scaled(ingWalk);
 // Dodge cooldown: -2% per Agility; ingredient/synergy reductions scale,
 // the Noodle Hydration technique reduction does not. Floor 50.
 int ingDodge=0;
 if(hasIng("nori")) ingDodge+=10;
 if(hasIng("chicken_fat_oil")) ingDodge+=10;
 if(hasSyn("featherlight_bowl")) ingDodge+=15;
 if(hasSyn("swift_garnish")) ingDodge+=10;
 const int techDodge=hasTech("noodle_hydration")?15:0;
 m.dodgeCooldownPercent=std::max(50,100-2*at(Attribute::Agility)-scaled(ingDodge)-techDodge);
 // Charge speed: +2% per Technique. (Convection Shoyu is applied by the
 // arena separately; it is not part of this percent.)
 m.chargePercent=100+2*at(Attribute::Technique);
 // Stun duration: -2% per Endurance; ingredient/synergy reductions scale. Floor 50.
 int ingStun=0;
 if(hasIng("miso_tare")) ingStun+=10;
 if(hasIng("sesame_oil")) ingStun+=10;
 if(hasIng("menma")) ingStun+=10;
 if(hasSyn("braised_fortress")) ingStun+=10;
 m.stunPercent=std::max(50,100-2*at(Attribute::Endurance)-scaled(ingStun));
 // Boss damage taken: ingredient/synergy reductions scale; the Forged Iron
 // bowl and Chashu Braise technique do not. Floor 30 (~70% resistance ceiling).
 int ingBoss=0;
 if(hasIng("chashu")) ingBoss+=10;
 if(hasSyn("braised_fortress")) ingBoss+=10;
 if(hasSyn("iron_chef")) ingBoss+=10;
 const int bowlBoss=bowlId=="forged_iron"?10:0;
 const int techBoss=hasTech("chashu_braise")?15:0;
 m.bossDamagePercent=std::max(30,100-scaled(ingBoss)-bowlBoss-techBoss);
 // Egg speed: +2% per Precision; ingredient/synergy parts scale, the
 // Chintan Clarification technique does not.
 int ingSpeed=0;
 if(hasIng("shio_tare")) ingSpeed+=10;
 if(hasIng("narutomaki")) ingSpeed+=10;
 if(hasSyn("crystal_broth")) ingSpeed+=15;
 const int techSpeed=hasTech("chintan_clarification")?10:0;
 m.eggSpeedPercent=100+2*at(Attribute::Precision)+scaled(ingSpeed)+techSpeed;
 // Synergy effectiveness: +2% per Culinary Mastery; Kombu, Double Soup and
 // Layered Umami scale; bowl and Double Soup technique parts do not. Cap 200.
 int ingSyn=0;
 if(hasIng("kombu")) ingSyn+=25;
 if(hasIng("double_soup")) ingSyn+=25;
 if(hasSyn("layered_umami")) ingSyn+=25;
 int bowlSyn=0;
 if(bowlId=="master_chef") bowlSyn+=10;
 if(bowlId=="legendary_worcester") bowlSyn+=10;
 const int techSyn=hasTech("double_soup_tech")?25:0;
 m.synergyPercent=std::min(200,100+2*at(Attribute::CulinaryMastery)+scaled(ingSyn)+bowlSyn+techSyn);
 // Flat bonuses and flags.
 m.pickupBonus=hasTech("kaedama")?1:0;
 m.healOnPickup=hasIng("ajitama")?2:0;
 m.ricochet=hasTech("noodle_fold");
 m.pressureDouble=hasTech("pressure_extraction");
 m.garlicMark=hasIng("black_garlic_mayu");
 m.chiliBurn=hasIng("chili_oil");
 m.dodgeCuresPoison=hasTech("blanch_and_shock");
 m.tareReduction=hasTech("tare_reduction");
 m.miseEnPlace=hasTech("mise_en_place");
 m.equilibrium=equilibrium;
 // Charging shield: 25% from Broth Emulsification, 40% while Grand Emulsion
 // is active (the synergy grants the stronger shield even without the
 // technique), 0 otherwise.
 const bool grand=hasSyn("grand_emulsion");
 m.chargeShield=hasTech("broth_emulsification") || grand;
 m.chargeShieldPercent=grand?40:(m.chargeShield?25:0);
 return m;
}
inline bool validBuild(const BuildModifiers& m) {
 if(m.maxHealth<100 || m.maxHealth>400) return false;
 // The eight main percents only: chargeShieldPercent is 0/25/40 by design
 // and is not range-checked here.
 const int percents[]={m.eggDamagePercent,m.walkPercent,m.dodgeCooldownPercent,m.chargePercent,
  m.stunPercent,m.bossDamagePercent,m.eggSpeedPercent,m.synergyPercent};
 for(int p:percents) if(p<30 || p>300) return false;
 if(m.pickupBonus<0 || m.pickupBonus>2) return false;
 if(m.healOnPickup<0 || m.healOnPickup>5) return false;
 return true;
}
}
