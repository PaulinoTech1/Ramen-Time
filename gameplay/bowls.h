#pragma once
#include <array>
#include <string>
namespace ramen {
// Bowl equipment: 7 tiers, data only. Both slots AND capacity matter: slots
// cap how many ingredients a loadout holds, capacity caps their total
// capacityCost (see gameplay/build.h). Bowls are earned through quests and
// progression, never bought with tickets; the starting bowl is Ordinary
// Ceramic. Bowl ids are append-only.
struct BowlDef { const char* id; const char* name; int slots; int capacity; const char* specialization; const char* acquisition; };
inline constexpr std::array<BowlDef,7> kBowls{{
 {"ordinary_ceramic","Ordinary Ceramic Bowl",2,3,"Balanced. No special advantages.","Starting equipment"},
 {"reinforced_street","Reinforced Street Bowl",3,5,"Sturdy. +5 max health.","Early progression"},
 {"artisan","Artisan Ramen Bowl",4,7,"Balanced. +5% egg damage.","The bowl both kitchens were already serving"},
 {"forged_iron","Forged Iron Bowl",5,9,"Iron. 10% less boss damage.","An iron bowl from the Canal pressure house"},
 {"master_chef","Master Chef Bowl",6,12,"Masterwork. +10% synergy effectiveness.","Advanced culinary challenge"},
 {"imperial","Imperial Ramen Bowl",7,14,"The old chef's service bowl. +10 max health, +5% egg damage.","The bottle and bowl already on her station"},
 {"legendary_worcester","Legendary Worcester Bowl",8,17,"Kuru Kuru's best ceramic. +10 max health, +10% synergy effectiveness.","The Market's holiday bowl"},
}};
inline const BowlDef* bowlById(const std::string& id) {
 for(const auto& b:kBowls) if(id==b.id) return &b;
 return nullptr;
}
inline bool validBowls() {
 for(std::size_t i=0;i<kBowls.size();i++) {
  const auto& b=kBowls[i];
  if(!b.id || !*b.id || !b.name || !*b.name) return false;
  if(b.slots<2 || b.slots>8 || b.capacity<3 || b.capacity>17) return false;
  if(b.capacity<b.slots) return false;
  for(std::size_t j=i+1;j<kBowls.size();j++) if(std::string(b.id)==kBowls[j].id) return false;
 }
 return true;
}
}
