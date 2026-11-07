#pragma once
#include <array>
#include <string>
namespace ramen {
// Ingredient catalog: 16 ingredients, data only. Ingredients are slotted
// into a bowl (slots) and cost capacity (capacityCost); their effects are
// applied by gameplay/build.h, never here. Ingredient ids are append-only.
// The four-ajitama-per-single-bowl rule is untouched by this catalog: the
// Ajitama ingredient below is a topping choice, not a fourth egg.
enum class IngredientCategory { Tare, AromaOil, Topping, Broth, Noodle };
struct IngredientDef { const char* id; const char* name; IngredientCategory category; int capacityCost; const char* effect; const char* unlock; };
inline constexpr std::array<IngredientDef,16> kIngredients{{
 {"shoyu_tare","Shoyu Tare",IngredientCategory::Tare,1,"+10% egg damage","Starting ingredient"},
 {"shio_tare","Shio Tare",IngredientCategory::Tare,1,"+10% egg speed","Tasting"},
 {"miso_tare","Miso Tare",IngredientCategory::Tare,2,"-10% stun duration","Restaurant quest"},
 {"black_garlic_mayu","Black Garlic Mayu",IngredientCategory::AromaOil,2,"Charged eggs mark the boss; a second hit within 3s deals +3","Black garlic restaurant quest"},
 {"chili_oil","Chili Oil",IngredientCategory::AromaOil,2,"Egg impacts burn the boss for 1 damage per 30 ticks for 3s","Restaurant quest"},
 {"chicken_fat_oil","Chicken Fat Oil",IngredientCategory::AromaOil,1,"-10% dodge cooldown","Tasting"},
 {"scallion_oil","Scallion Oil",IngredientCategory::AromaOil,1,"+5% walk speed","Tasting"},
 {"sesame_oil","Sesame Oil",IngredientCategory::AromaOil,1,"-10% stun duration","Tasting"},
 {"chashu","Chashu",IngredientCategory::Topping,2,"-10% boss damage","Restaurant quest"},
 {"menma","Menma",IngredientCategory::Topping,1,"-10% stun duration","Tasting"},
 {"nori","Nori",IngredientCategory::Topping,1,"-10% dodge cooldown","Starting ingredient"},
 {"ajitama","Ajitama",IngredientCategory::Topping,2,"+2 HP on every egg pickup","Tasting"},
 {"narutomaki","Narutomaki",IngredientCategory::Topping,1,"+10% egg speed","Tasting"},
 {"wood_ear","Wood Ear Mushrooms",IngredientCategory::Topping,1,"+5% walk speed","Tasting"},
 {"kombu","Kombu",IngredientCategory::Topping,2,"+25% synergy effectiveness","Restaurant quest"},
 {"double_soup","Double Soup",IngredientCategory::Broth,3,"+25% synergy effectiveness","Advanced culinary challenge"},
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
