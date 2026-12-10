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
#include "mastery.h"
#include "build_types.h"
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
// BuildModifiers lives in gameplay/build_types.h so the arena can hold it
// without an include cycle; computeBuild produces it, the arena reads it.
// Resistance ceiling: bossDamagePercent floors at 30 (about 70% resistance).
struct Loadout {
 const char* bowlId{"ordinary_ceramic"};
 std::vector<std::string> ingredientIds;
 std::vector<std::string> techniqueIds;
};
inline BuildModifiers computeBuild(const CharacterLevel& level,const Loadout& loadout,const TechniqueMastery* mastery=nullptr) {
 BuildModifiers m;
 // Mastery tier for an equipped technique (0 = Apprentice when no mastery
 // record is supplied or the technique is not mastered yet).
 auto masteryTierFor=[&](const char* techId) {
  if(!mastery) return 0;
  const int idx=masteryIndex(techId);
  if(idx<0) return 0;
  return masteryTier(mastery->xp[static_cast<std::size_t>(idx)]);
 };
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
 // Synergy effectiveness: +2% per Culinary Mastery; Kombu, Double Soup and
 // Layered Umami scale; bowl and Double Soup technique parts do not. Cap 200.
 // Ajitama Equilibrium mastery adds +5% per tier. Computed first because
 // every synergy-derived magnitude below scales by it (synScaled, the
 // identity at 100%); without this, Culinary Mastery and every synergy-
 // effectiveness source fed a number nothing consumed.
 int ingSyn=0;
 if(hasIng("kombu")) ingSyn+=25;
 if(hasIng("double_soup")) ingSyn+=25;
 if(hasSyn("layered_umami")) ingSyn+=25;
 int bowlSyn=0;
 if(bowlId=="master_chef") bowlSyn+=10;
 if(bowlId=="legendary_worcester") bowlSyn+=10;
 const int techSyn=hasTech("double_soup_tech")?25+masteryBonus("double_soup_tech",masteryTierFor("double_soup_tech")):0;
 const int eqMastery=equilibrium?masteryBonus("ajitama_equilibrium",masteryTierFor("ajitama_equilibrium")):0;
 m.synergyPercent=std::min(200,100+2*at(Attribute::CulinaryMastery)+scaled(ingSyn)+bowlSyn+techSyn+eqMastery);
 auto synScaled=[&](int synergyPart) { return synergyPart*m.synergyPercent/100; };
 // maxHealth: 100 + 4 per Vitality, bowl bonuses, synergy bonuses.
 // Paitan Broth adds +5 (its Rich Foundation synergy with Chashu adds +10 more).
 int health=100+4*at(Attribute::Vitality);
 if(hasIng("paitan_broth")) health+=5;
 if(bowlId=="reinforced_street") health+=5;
 if(bowlId=="imperial" || bowlId=="legendary_worcester") health+=10;
 if(hasSyn("rich_foundation")) health+=synScaled(10);
 if(hasSyn("iron_chef")) health+=synScaled(15);
 m.maxHealth=health;
 // Egg damage: +2% per Strength; Shoyu Tare and Umami Concentration are
 // ingredient-derived (scaled by equilibrium); bowl bonuses are not.
 int ingEgg=0;
 if(hasIng("shoyu_tare")) ingEgg+=10;
 if(hasSyn("umami_concentration")) ingEgg+=synScaled(15);
 int bowlEgg=0;
 if(bowlId=="artisan") bowlEgg+=5;
 if(bowlId=="imperial") bowlEgg+=5;
 m.eggDamagePercent=100+2*at(Attribute::Strength)+bowlEgg+scaled(ingEgg);
 // Walk speed: +2% per Agility; oils and Swift Garnish are ingredient-derived.
 // High-Hydration Noodles add +5%; the Noodle Flow synergy adds +10%.
 // Vegetable Broth adds +5%.
 int ingWalk=0;
 if(hasIng("scallion_oil")) ingWalk+=5;
 if(hasIng("wood_ear")) ingWalk+=5;
 if(hasIng("high_hydration_noodles")) ingWalk+=5;
 if(hasIng("vegetable_broth")) ingWalk+=5;
 if(hasSyn("swift_garnish")) ingWalk+=synScaled(5);
 if(hasSyn("noodle_flow")) ingWalk+=synScaled(10);
 m.walkPercent=100+2*at(Attribute::Agility)+scaled(ingWalk);
 // Dodge cooldown: -2% per Agility; ingredient/synergy reductions scale,
 // the Noodle Hydration technique reduction does not. Floor 50.
 int ingDodge=0;
 if(hasIng("nori")) ingDodge+=10;
 if(hasIng("chicken_fat_oil")) ingDodge+=10;
 if(hasSyn("featherlight_bowl")) ingDodge+=synScaled(15);
 if(hasSyn("swift_garnish")) ingDodge+=synScaled(10);
 const int techDodge=hasTech("noodle_hydration")?15+masteryBonus("noodle_hydration",masteryTierFor("noodle_hydration")):0;
 m.dodgeCooldownPercent=std::max(50,100-2*at(Attribute::Agility)-scaled(ingDodge)-techDodge);
 // Charge speed: +2% per Technique; Pressure Extraction mastery charges
 // faster (+5% per tier above Apprentice). The Precision Tare Blueprint
 // (Technocopia) adds +5%; Chicken Broth adds +5%.
 m.chargePercent=100+2*at(Attribute::Technique)+(hasTech("pressure_extraction")?masteryBonus("pressure_extraction",masteryTierFor("pressure_extraction")):0)+(hasIng("precision_tare_blueprint")?5:0)+(hasIng("chicken_broth")?5:0);
 // Stun duration: -2% per Endurance; ingredient/synergy reductions scale. Floor 50.
 // Firm Low-Hydration Noodles add -10%; the Iron Texture synergy adds -10%.
 int ingStun=0;
 if(hasIng("miso_tare")) ingStun+=10;
 if(hasIng("sesame_oil")) ingStun+=10;
 if(hasIng("menma")) ingStun+=10;
 if(hasIng("firm_low_hydration_noodles")) ingStun+=10;
 if(hasSyn("braised_fortress")) ingStun+=synScaled(10);
 if(hasSyn("iron_texture")) ingStun+=synScaled(10);
 m.stunPercent=std::max(50,100-2*at(Attribute::Endurance)-scaled(ingStun));
 // Boss damage taken: ingredient/synergy reductions scale; the Forged Iron
 // bowl and Chashu Braise technique do not. Floor 30 (~70% resistance ceiling).
 // Tonkotsu Broth adds -5%.
 int ingBoss=0;
 if(hasIng("chashu")) ingBoss+=10;
 if(hasIng("tonkotsu_broth")) ingBoss+=5;
 if(hasSyn("braised_fortress")) ingBoss+=synScaled(10);
 if(hasSyn("iron_chef")) ingBoss+=synScaled(10);
 const int bowlBoss=bowlId=="forged_iron"?10:0;
 const int techBoss=hasTech("chashu_braise")?15+masteryBonus("chashu_braise",masteryTierFor("chashu_braise")):0;
 m.bossDamagePercent=std::max(30,100-scaled(ingBoss)-bowlBoss-techBoss);
 // Egg speed: +2% per Precision; ingredient/synergy parts scale, the
 // Chintan Clarification technique does not (its mastery adds +2%/tier).
 // Thin Alkaline Noodles add +10%; the Precision Broth synergy adds +10%.
 // Chintan Broth adds +10% (the broth, not the technique of the same name).
 int ingSpeed=0;
 if(hasIng("shio_tare")) ingSpeed+=10;
 if(hasIng("narutomaki")) ingSpeed+=10;
 if(hasIng("thin_alkaline_noodles")) ingSpeed+=10;
 if(hasIng("calibrated_tare")) ingSpeed+=5;
 if(hasIng("chintan_broth")) ingSpeed+=10;
 if(hasSyn("crystal_broth")) ingSpeed+=synScaled(15);
 if(hasSyn("precision_broth")) ingSpeed+=synScaled(10);
 const int techSpeed=hasTech("chintan_clarification")?10+masteryBonus("chintan_clarification",masteryTierFor("chintan_clarification")):0;
 m.eggSpeedPercent=100+2*at(Attribute::Precision)+scaled(ingSpeed)+techSpeed;
 // Flat bonuses and flags.
 m.pickupBonus=hasTech("kaedama")?1+masteryBonus("kaedama",masteryTierFor("kaedama")):0;
 m.healOnPickup=hasIng("ajitama")?2:0;
 m.ricochet=hasTech("noodle_fold");
 m.wokHei=hasTech("wok_hei");
 m.pressureDouble=hasTech("pressure_extraction");
 m.garlicMark=hasIng("black_garlic_mayu");
 m.chiliBurn=hasIng("chili_oil");
 m.dodgeCuresPoison=hasTech("blanch_and_shock");
 m.tareReduction=hasTech("tare_reduction");
 m.miseEnPlace=hasTech("mise_en_place");
 m.equilibrium=equilibrium;
 // Equipped-technique bitmask (kTech* indices) for the arena's mastery-XP
 // events and for any consumer that needs the technique set without the
 // loadout. Bit i is set when kTechniques[i] is equipped.
 m.techMask=0;
 for(int i=0;i<13;i++) if(hasTech(kTechniques[static_cast<std::size_t>(i)].id)) m.techMask|=(1<<i);
 // Mastery bonuses that the arena reads directly (not folded into the
 // percents above): charged-egg damage, dodge speed, ricochet damage,
 // pickup cooldown, and post-cure poison immunity.
 m.masteryChargedDamage=hasTech("tare_reduction")?masteryBonus("tare_reduction",masteryTierFor("tare_reduction")):0;
 m.masteryDodgeSpeed=hasTech("wok_hei")?masteryBonus("wok_hei",masteryTierFor("wok_hei")):0;
 m.masteryRicochetDamage=hasTech("noodle_fold")?masteryBonus("noodle_fold",masteryTierFor("noodle_fold")):0;
 m.masteryPickupCooldown=hasTech("mise_en_place")?masteryBonus("mise_en_place",masteryTierFor("mise_en_place")):0;
 m.masteryPoisonImmunity=hasTech("blanch_and_shock")?masteryBonus("blanch_and_shock",masteryTierFor("blanch_and_shock")):0;
 // Impact-time synergy flags for the arena.
 m.darkTare=hasSyn("dark_tare");
 m.smokedInferno=hasSyn("smoked_inferno");
 m.spicyMiso=hasSyn("spicy_miso_burst");
 m.thunderingShoyu=hasSyn("thundering_shoyu");
 m.midnightTonkotsu=hasSyn("midnight_tonkotsu");
 m.grandEmulsion=hasSyn("grand_emulsion");
 // Noodle charged-damage flags: Thick Wavy Noodles (+15%) and the Heavy
 // Miso synergy (+15%) stack at the arena impact.
 m.heavyNoodle=hasIng("thick_wavy_noodles");
 m.heavyMiso=hasSyn("heavy_miso");
 // Charging shield: 25% from Broth Emulsification (+5% per mastery tier,
 // up to 45%), 40% while Grand Emulsion is active (the synergy grants the
 // stronger shield even without the technique), 0 otherwise.
 const bool grand=hasSyn("grand_emulsion");
 m.chargeShield=hasTech("broth_emulsification") || grand;
 const int brothShield=hasTech("broth_emulsification")?25+masteryBonus("broth_emulsification",masteryTierFor("broth_emulsification")):0;
 m.chargeShieldPercent=std::max(grand?40:0,brothShield);
 return m;
}
inline bool validBuild(const BuildModifiers& m) {
 if(m.maxHealth<100 || m.maxHealth>400) return false;
 // The eight main percents only: chargeShieldPercent is 0/25/40 by design
 // and is not range-checked here.
 const int percents[]={m.eggDamagePercent,m.walkPercent,m.dodgeCooldownPercent,m.chargePercent,
  m.stunPercent,m.bossDamagePercent,m.eggSpeedPercent,m.synergyPercent};
 for(int p:percents) if(p<30 || p>300) return false;
 if(m.pickupBonus<0 || m.pickupBonus>3) return false; // Kaedama Master adds +2
 if(m.healOnPickup<0 || m.healOnPickup>5) return false;
 if(m.masteryChargedDamage<0 || m.masteryChargedDamage>20) return false;
 if(m.masteryDodgeSpeed<0 || m.masteryDodgeSpeed>20) return false;
 if(m.masteryRicochetDamage<0 || m.masteryRicochetDamage>20) return false;
 if(m.masteryPickupCooldown<0 || m.masteryPickupCooldown>20) return false;
 if(m.masteryPoisonImmunity<0 || m.masteryPoisonImmunity>240) return false;
 return true;
}
}
