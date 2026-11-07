#pragma once
#include <algorithm>
#include <array>
#include <string>
namespace ramen {
// Cooking techniques: 13 active abilities, data only. Techniques are
// learned (by level or by quest) and equipped into technique slots; their
// effects are applied by gameplay/build.h, never here. Technique ids are
// append-only. Mastery levels (Apprentice through Master) are a future
// progression layer; this file defines the base technique only.
struct TechniqueDef { const char* id; const char* name; const char* effect; const char* unlock; int minLevel; };
inline constexpr std::array<TechniqueDef,13> kTechniques{{
 {"mise_en_place","Mise en Place","Egg pickups are 25% faster","Starting technique",1},
 {"tare_reduction","Tare Reduction","A fully charged egg deals +25% damage","Learned from a chef",1},
 {"broth_emulsification","Broth Emulsification","While charging an egg, take 25% less damage","Learned from a chef",1},
 {"chintan_clarification","Chintan Clarification","+10% egg speed","Learned from a chef",5},
 {"pressure_extraction","Pressure Extraction","A fully charged egg deals double damage and consumes an extra egg","The Perfect Pressure quest",5},
 {"wok_hei","Wok Hei","Dodge covers 25% more ground","Learned from a chef",10},
 {"noodle_fold","Noodle Fold","A thrown egg ricochets once off a wall","Learned from a chef",10},
 {"chashu_braise","Chashu Braise","-15% boss damage","Learned from a chef",15},
 {"blanch_and_shock","Blanch and Shock","Dodging while poisoned removes one poison dose","Learned from a chef",15},
 {"double_soup_tech","Double Soup","Synergy effects are 25% stronger","Advanced culinary challenge",20},
 {"kaedama","Kaedama","+1 egg per pickup","Learned from a chef",20},
 {"noodle_hydration","Noodle Hydration Control","-15% dodge cooldown","Learned from a chef",25},
 {"ajitama_equilibrium","Ajitama Equilibrium","All equipped ingredient effects are 25% stronger","Level 50",50},
}};
// Technique indices (kTechniques order). Shared by the mastery system and
// the arena's mastery-XP events; the mastery XP array is indexed by these.
inline constexpr int kTechMiseEnPlace{0};
inline constexpr int kTechTareReduction{1};
inline constexpr int kTechBrothEmulsification{2};
inline constexpr int kTechChintanClarification{3};
inline constexpr int kTechPressureExtraction{4};
inline constexpr int kTechWokHei{5};
inline constexpr int kTechNoodleFold{6};
inline constexpr int kTechChashuBraise{7};
inline constexpr int kTechBlanchAndShock{8};
inline constexpr int kTechDoubleSoup{9};
inline constexpr int kTechKaedama{10};
inline constexpr int kTechNoodleHydration{11};
inline constexpr int kTechAjitamaEquilibrium{12};
inline const TechniqueDef* techniqueById(const std::string& id) {
 for(const auto& t:kTechniques) if(id==t.id) return &t;
 return nullptr;
}
// Equippable technique slots: 2 at level 1, growing to 5 at level 50
// (2 at 1-12, 3 at 13-24, 4 at 25-36, 5 at 37-50).
inline int techniqueSlotsForLevel(int level) {
 if(level<1) level=1;
 return std::min(5,2+(level-1)/12);
}
inline bool validTechniques() {
 for(std::size_t i=0;i<kTechniques.size();i++) {
  const auto& t=kTechniques[i];
  if(!t.id || !*t.id || !t.name || !*t.name || !t.effect || !*t.effect) return false;
  if(t.minLevel<1 || t.minLevel>50) return false;
  for(std::size_t j=i+1;j<kTechniques.size();j++) if(std::string(t.id)==kTechniques[j].id) return false;
 }
 return true;
}
}
