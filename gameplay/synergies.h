#pragma once
#include <array>
#include <string>
#include <vector>
#include "ingredients.h"
namespace ramen {
// Ingredient synergy engine: data plus pure computation. A synergy activates
// when every required ingredient is equipped; duplicates in the equipped
// list count once and no synergy activates twice. Synergy ids are
// append-only. Some synergy effects live here only as data: the arena reads
// activeSynergies() itself for the impact-time ones (Dark Tare's charged-egg
// bonus, Smoked Inferno's burn ticks, Spicy Miso Burst's close-range bonus,
// Thundering Shoyu's electric hit, Midnight Tonkotsu's mark, Grand
// Emulsion's +25% next charged egg). The percent-based ones are folded into
// gameplay/build.h's computeBuild().
// Synergy corrections (MAKE WORCESTER PLAYABLE Phase 1; Refinement Phase 2
// spec): Crystal Broth is Shio Tare + Chintan Broth and Rich Foundation is
// Paitan Broth + Chashu, now that the broth foundations exist. Thundering
// Shoyu drops Double Soup: the spec's third leg was an electrical soy
// sauce, which this ingredient-only struct cannot express, so the synergy
// is the two-ingredient form and the electric hit stays arena-side.
// Double Soup remains a real ingredient and still anchors Layered Umami,
// Midnight Tonkotsu, Grand Emulsion, and The Perfect Bowl.
struct SynergyDef { const char* id; const char* name; std::array<const char*,4> required; int requiredCount; const char* effect; };
inline constexpr std::array<SynergyDef,19> kSynergies{{
 {"dark_tare","Dark Tare",{"shoyu_tare","black_garlic_mayu",nullptr,nullptr},2,"+15% charged egg damage"},
 {"smoked_inferno","Smoked Inferno",{"black_garlic_mayu","chili_oil",nullptr,nullptr},2,"Chili burn deals 1 extra damage every half second (2 at the synergy cap)"},
 {"braised_fortress","Braised Fortress",{"chashu","menma",nullptr,nullptr},2,"-10% boss damage and -10% stun duration"},
 {"swift_garnish","Swift Garnish",{"nori","scallion_oil",nullptr,nullptr},2,"-10% dodge cooldown and +5% walk speed"},
 {"umami_concentration","Umami Concentration",{"kombu","shoyu_tare",nullptr,nullptr},2,"+15% egg damage"},
 {"spicy_miso_burst","Spicy Miso Burst",{"miso_tare","chili_oil",nullptr,nullptr},2,"+5 damage on close-range egg impacts"},
 {"featherlight_bowl","Featherlight Bowl",{"chicken_fat_oil","nori",nullptr,nullptr},2,"-15% dodge cooldown"},
 {"crystal_broth","Crystal Broth",{"shio_tare","chintan_broth",nullptr,nullptr},2,"+15% egg speed"},
 {"rich_foundation","Rich Foundation",{"paitan_broth","chashu",nullptr,nullptr},2,"+10 max health"},
 {"layered_umami","Layered Umami",{"double_soup","kombu",nullptr,nullptr},2,"+25% synergy effectiveness"},
 {"midnight_tonkotsu","Midnight Tonkotsu",{"double_soup","black_garlic_mayu","chashu",nullptr},3,"The garlic mark also reduces boss damage by 10% while marked"},
 {"thundering_shoyu","Thundering Shoyu",{"shoyu_tare","scallion_oil",nullptr,nullptr},2,"A fully charged hit deals +5 electric damage"},
 {"iron_chef","Iron Chef",{"chashu","menma","miso_tare",nullptr},3,"+15 max health and -10% boss damage"},
 {"grand_emulsion","Grand Emulsion",{"double_soup","black_garlic_mayu","chicken_fat_oil","kombu"},4,"Take 40% less damage while charging, and every fully charged egg deals +25%"},
 {"perfect_bowl","The Perfect Bowl",{"double_soup","shoyu_tare","black_garlic_mayu","chashu"},4,"+2 to all attributes while this loadout is complete"},
 {"precision_broth","Precision Broth",{"thin_alkaline_noodles","shio_tare",nullptr,nullptr},2,"+10% egg speed"},
 {"heavy_miso","Heavy Miso",{"thick_wavy_noodles","miso_tare",nullptr,nullptr},2,"Fully charged eggs deal +15% more damage"},
 {"noodle_flow","Noodle Flow",{"high_hydration_noodles","scallion_oil",nullptr,nullptr},2,"+10% walk speed"},
 {"iron_texture","Iron Texture",{"firm_low_hydration_noodles","chashu",nullptr,nullptr},2,"-10% stun duration"},
}};
// Ids of every synergy whose required ingredients are all present, in
// kSynergies order. Exact id match; a synergy with 2 requirements needs
// both; duplicates in the equipped list count once.
inline const SynergyDef* synergyById(const std::string& id) {
 for(const auto& s:kSynergies) if(id==s.id) return &s;
 return nullptr;
}
inline std::vector<std::string> activeSynergies(const std::vector<std::string>& equippedIngredientIds) {
 std::vector<std::string> out;
 for(const auto& s:kSynergies) {
  bool all=true;
  for(int i=0;i<s.requiredCount;i++) {
   bool found=false;
   for(const auto& id:equippedIngredientIds) if(id==s.required[static_cast<std::size_t>(i)]) { found=true; break; }
   if(!found) { all=false; break; }
  }
  if(all) out.emplace_back(s.id);
 }
 return out;
}
inline bool validSynergies() {
 for(std::size_t i=0;i<kSynergies.size();i++) {
  const auto& s=kSynergies[i];
  if(!s.id || !*s.id || !s.name || !*s.name || !s.effect || !*s.effect) return false;
  if(s.requiredCount<2 || s.requiredCount>4) return false;
  for(int r=0;r<s.requiredCount;r++) {
   const char* req=s.required[static_cast<std::size_t>(r)];
   if(!req || !*req || !ingredientById(req)) return false;
  }
  for(std::size_t j=i+1;j<kSynergies.size();j++) if(std::string(s.id)==kSynergies[j].id) return false;
 }
 return true;
}
}
