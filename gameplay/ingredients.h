#pragma once
#include <array>
#include <string>
namespace ramen {
// Ingredient catalog: 29 ingredients, data only. Ingredients are slotted
// into a bowl (slots) and cost capacity (capacityCost); their effects are
// applied by gameplay/build.h, never here. Ingredient ids are append-only.
// The four-ajitama-per-single-bowl rule is untouched by this catalog: the
// Ajitama ingredient below is a topping choice, not a fourth egg.
// Noodle category (indices 16-19): real noodle types with distinct
// gameplay roles. Thin Alkaline is speed/precision, Thick Wavy is heavy
// charged attacks, High-Hydration is mobility, Firm Low-Hydration is
// stability. These are fictional gameplay interpretations of real noodle
// characteristics, not literal powers of eating noodles.
enum class IngredientCategory { Tare, AromaOil, Topping, Broth, Noodle };
struct IngredientDef { const char* id; const char* name; IngredientCategory category; int capacityCost; const char* effect; const char* unlock; };
inline constexpr std::array<IngredientDef,29> kIngredients{{
 {"shoyu_tare","Shoyu Tare",IngredientCategory::Tare,1,"+10% egg damage","Starting ingredient"},
 {"shio_tare","Shio Tare",IngredientCategory::Tare,1,"+10% egg speed","Tasting"},
 {"miso_tare","Miso Tare",IngredientCategory::Tare,2,"-10% stun duration","Miso from a Canal counter"},
 {"black_garlic_mayu","Black Garlic Mayu",IngredientCategory::AromaOil,2,"Fully charged eggs mark the boss for 3s; another fully charged hit while marked deals +3","Mayu from the kitchen that fries black garlic"},
 {"chili_oil","Chili Oil",IngredientCategory::AromaOil,2,"Egg hits burn the boss: 1 damage every half second for 3s","Chili oil from a Shrewsbury burner"},
 {"chicken_fat_oil","Chicken Fat Oil",IngredientCategory::AromaOil,1,"-10% dodge cooldown","Tasting"},
 {"scallion_oil","Scallion Oil",IngredientCategory::AromaOil,1,"+5% walk speed","Tasting"},
 {"sesame_oil","Sesame Oil",IngredientCategory::AromaOil,1,"-10% stun duration","Tasting"},
 {"chashu","Chashu",IngredientCategory::Topping,2,"-10% boss damage","Pork from the chashu house"},
 {"menma","Menma",IngredientCategory::Topping,1,"-10% stun duration","Tasting"},
 {"nori","Nori",IngredientCategory::Topping,1,"-10% dodge cooldown","Starting ingredient"},
 {"ajitama","Ajitama",IngredientCategory::Topping,2,"+2 HP on every egg pickup","Tasting"},
 {"narutomaki","Narutomaki",IngredientCategory::Topping,1,"+10% egg speed","Tasting"},
 {"wood_ear","Wood Ear Mushrooms",IngredientCategory::Topping,1,"+5% walk speed","Tasting"},
 {"kombu","Kombu",IngredientCategory::Topping,2,"+25% synergy effectiveness","Kombu from the lake kitchen"},
 {"double_soup","Double Soup",IngredientCategory::Broth,3,"+25% synergy effectiveness","A second broth, the way the Market already does kaedama"},
 {"thin_alkaline_noodles","Thin Alkaline Noodles",IngredientCategory::Noodle,1,"+10% egg speed","Level 10"},
 {"thick_wavy_noodles","Thick Wavy Noodles",IngredientCategory::Noodle,2,"Fully charged eggs deal +15% damage","Level 15"},
 {"high_hydration_noodles","High-Hydration Noodles",IngredientCategory::Noodle,1,"+5% walk speed","Level 20"},
 {"firm_low_hydration_noodles","Firm Low-Hydration Noodles",IngredientCategory::Noodle,2,"-10% stun duration","Level 25"},
 // Technocopia research rewards (earned by completing research quests, not
 // by leveling; the quest is the gate). Indices 20-21; existing indices
 // are unchanged so save bitmasks stay valid.
 {"calibrated_tare","Calibrated Tare",IngredientCategory::Tare,1,"+5% egg speed","Technocopia pH analysis"},
 {"precision_tare_blueprint","Precision Tare Blueprint",IngredientCategory::Tare,1,"+5% charge speed","Technocopia pH of Happiness"},
 // Broth foundations (MAKE WORCESTER PLAYABLE Phase 1; Refinement Phase 2
 // spec). Indices 22-26, append-only. Chintan is the cook's lesson at the
 // Kuru Kuru counter (the first bowl grants it); the other four are
 // level grants (Paitan 10, Tonkotsu 15, Chicken 20, Vegetable 25), so
 // every foundation has a reachable acquisition method and no broth is
 // locked behind a quest that does not exist yet.
 {"chintan_broth","Chintan Broth",IngredientCategory::Broth,2,"+10% egg speed","First bowl at the Kuru Kuru counter"},
 {"paitan_broth","Paitan Broth",IngredientCategory::Broth,2,"+5 max health","Level 10"},
 {"tonkotsu_broth","Tonkotsu Broth",IngredientCategory::Broth,2,"-5% boss damage","Level 15"},
 {"chicken_broth","Chicken Broth",IngredientCategory::Broth,2,"+5% charge speed","Level 20"},
 {"vegetable_broth","Vegetable Broth",IngredientCategory::Broth,2,"+5% walk speed","Level 25"},
 // Phase 4 (MAKE WORCESTER PLAYABLE): the Perfect Pressure challenge's
 // result, made edible. The engineers' model optimized energy, time, and
 // cost and never asked whether anyone wanted to eat the result; the
 // player cooks with it and the evaluation judges the taste. It is a
 // consistent broth, so the heat band is wider when cooking with it
 // (75-97 instead of 80-95). It has no combat build effect: it is a
 // culinary ingredient, not a stat. Granted on challenge success.
 {"pressure_broth","Pressure Broth",IngredientCategory::Broth,2,"Wider heat band when cooking (75-97)","Perfect Pressure challenge"},
 // Phase 9 (Part XXII, cross-system rewards): combat provides a culinary
 // opportunity. Defeating the Chashu Emperor unlocks a specialized chashu
 // preparation, the emperor's own cut, braised slow. It is a culinary
 // trophy, not a stat: it has no combat build effect. Granted on victory.
 {"emperor_chashu","Emperor Chashu",IngredientCategory::Topping,2,"The emperor's own cut, braised slow. A culinary trophy: no combat effect","Defeat the Chashu Emperor"},
}};
inline const IngredientDef* ingredientById(const std::string& id) {
 for(const auto& d:kIngredients) if(id==d.id) return &d;
 return nullptr;
}
inline bool validIngredients() {
 for(std::size_t i=0;i<kIngredients.size();i++) {
  const auto& d=kIngredients[i];
  if(!d.id || !*d.id || !d.name || !*d.name || !d.effect || !*d.effect) return false;
  if(d.capacityCost<1 || d.capacityCost>3) return false;
  for(std::size_t j=i+1;j<kIngredients.size();j++) if(std::string(d.id)==kIngredients[j].id) return false;
 }
 return true;
}
}
