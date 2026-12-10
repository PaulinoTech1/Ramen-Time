#pragma once
#include <algorithm>
#include <array>
#include <locale>
#include <sstream>
#include <string>
#include <vector>
#include "levels.h"
#include "bowls.h"
#include "ingredients.h"
#include "techniques.h"
#include "build.h"
namespace ramen {
// Per-player Bowl Builder loadout: the equipped bowl, slotted ingredients
// and techniques, plus the owned catalog bits. Indices are into the fixed
// append-only catalogs (kBowls, kIngredients, kTechniques); -1 is an empty
// slot. The Bowl Builder editor enforces slot, capacity and level gates;
// validLoadout enforces them again so a stored record is self-consistent.
// computeBuild is still the authority at combat time (it drops anything
// over the bowl's slots or capacity), so a permissive in-memory loadout
// can never break a fight.
struct PlayerLoadout {
 int bowl{0};
 std::array<int,8> ingredients{{-1,-1,-1,-1,-1,-1,-1,-1}};
 std::array<int,5> techniques{{-1,-1,-1,-1,-1}};
 unsigned ownedBowls{1u}; // bit 0: Ordinary Ceramic, owned by default
 unsigned ownedIngredients{0};
 unsigned ownedTechniques{0};
};
inline int bowlIndex(const char* id) { for(std::size_t i=0;i<kBowls.size();i++) if(std::string(kBowls[i].id)==id) return static_cast<int>(i); return -1; }
inline int ingredientIndex(const char* id) { for(std::size_t i=0;i<kIngredients.size();i++) if(std::string(kIngredients[i].id)==id) return static_cast<int>(i); return -1; }
inline int techniqueIndex(const char* id) { for(std::size_t i=0;i<kTechniques.size();i++) if(std::string(kTechniques[i].id)==id) return static_cast<int>(i); return -1; }
// The starting loadout: Ordinary Ceramic (2 slots, 3 capacity), Shoyu Tare
// + Nori (the two starting ingredients), Mise en Place (starting technique).
inline PlayerLoadout startingLoadout() {
 PlayerLoadout l;
 l.ingredients[0]=ingredientIndex("shoyu_tare");
 l.ingredients[1]=ingredientIndex("nori");
 l.techniques[0]=techniqueIndex("mise_en_place");
 l.ownedIngredients=(1u<<static_cast<unsigned>(ingredientIndex("shoyu_tare")))|(1u<<static_cast<unsigned>(ingredientIndex("nori")));
 l.ownedTechniques=1u<<static_cast<unsigned>(techniqueIndex("mise_en_place"));
 return l;
}
inline Loadout toLoadout(const PlayerLoadout& l) {
 Loadout out;
 out.bowlId=(l.bowl>=0 && l.bowl<static_cast<int>(kBowls.size()))?kBowls[static_cast<std::size_t>(l.bowl)].id:"ordinary_ceramic";
 for(int i:l.ingredients) if(i>=0 && i<static_cast<int>(kIngredients.size())) out.ingredientIds.emplace_back(kIngredients[static_cast<std::size_t>(i)].id);
 for(int t:l.techniques) if(t>=0 && t<static_cast<int>(kTechniques.size())) out.techniqueIds.emplace_back(kTechniques[static_cast<std::size_t>(t)].id);
 return out;
}
inline BuildModifiers computePlayerBuild(const CharacterLevel& level,const PlayerLoadout& loadout,const TechniqueMastery* mastery=nullptr) { return computeBuild(level,toLoadout(loadout),mastery); }
inline void grantBowl(PlayerLoadout& l,const char* id) { const int i=bowlIndex(id); if(i>=0) l.ownedBowls|=1u<<static_cast<unsigned>(i); }
inline void grantIngredient(PlayerLoadout& l,const char* id) { const int i=ingredientIndex(id); if(i>=0) l.ownedIngredients|=1u<<static_cast<unsigned>(i); }
inline void grantTechnique(PlayerLoadout& l,const char* id) { const int i=techniqueIndex(id); if(i>=0) l.ownedTechniques|=1u<<static_cast<unsigned>(i); }
// The Susano reward (the crownless bowl): carry every item in the game.
// Sets every owned bit for the current catalogs (7 bowls, 29 ingredients,
// 13 techniques), derived from the catalog sizes so a future append is
// covered the next time it is applied. Equipped slots do not change: the
// bowl's slots/capacity and the technique level slots still gate what is
// equipped at combat time (computeBuild is the authority there). Owning
// everything means the Bowl Builder lists the full catalog.
inline void grantAllItems(PlayerLoadout& l) {
 l.ownedBowls=(kBowls.size()>=32)?~0u:((1u<<kBowls.size())-1u);
 l.ownedIngredients=(kIngredients.size()>=32)?~0u:((1u<<kIngredients.size())-1u);
 l.ownedTechniques=(kTechniques.size()>=32)?~0u:((1u<<kTechniques.size())-1u);
}
inline bool ownsAllItems(const PlayerLoadout& l) {
 return l.ownedBowls==((1u<<kBowls.size())-1u) && l.ownedIngredients==((1u<<kIngredients.size())-1u) && l.ownedTechniques==((1u<<kTechniques.size())-1u);
}
inline bool equipBowl(PlayerLoadout& l,int bowl) {
 if(bowl<0 || bowl>=static_cast<int>(kBowls.size())) return false;
 if(!(l.ownedBowls&(1u<<static_cast<unsigned>(bowl)))) return false;
 l.bowl=bowl; return true;
}
inline bool equipIngredient(PlayerLoadout& l,int ingredient,int slot) {
 if(ingredient<0 || ingredient>=static_cast<int>(kIngredients.size()) || slot<0 || slot>=8) return false;
 if(!(l.ownedIngredients&(1u<<static_cast<unsigned>(ingredient)))) return false;
 // One slot per ingredient: a duplicate spends a slot on no effect
 // (computeBuild dedupes). Re-equipping into its own slot is allowed.
 for(int s=0;s<8;s++) if(s!=slot && l.ingredients[static_cast<std::size_t>(s)]==ingredient) return false;
 l.ingredients[static_cast<std::size_t>(slot)]=ingredient; return true;
}
inline bool equipTechnique(PlayerLoadout& l,int technique,int slot,const CharacterLevel& level) {
 if(technique<0 || technique>=static_cast<int>(kTechniques.size()) || slot<0 || slot>=5) return false;
 if(!(l.ownedTechniques&(1u<<static_cast<unsigned>(technique)))) return false;
 if(level.level<kTechniques[static_cast<std::size_t>(technique)].minLevel) return false;
 for(int s=0;s<5;s++) if(s!=slot && l.techniques[static_cast<std::size_t>(s)]==technique) return false;
 l.techniques[static_cast<std::size_t>(slot)]=technique; return true;
}
// Unequip ingredients that no longer fit the equipped bowl (slots or
// capacity), keeping the earliest slots first: the same keep-first
// order computeBuild's trim used, so builder state and combat state
// agree instead of the fight silently dropping combinations the
// builder still claimed. Returns how many were unequipped. Called by
// the Bowl Builder on a bowl change; without it a downgrade produced
// a loadout validLoadout rejects, so a save the game wrote would not
// load back.
inline int trimIngredientsToBowl(PlayerLoadout& l) {
 const auto& bowl=kBowls[static_cast<std::size_t>(l.bowl>=0 && l.bowl<static_cast<int>(kBowls.size())?l.bowl:0)];
 int dropped=0;
 auto count=[&] { int n=0; for(int i:l.ingredients) if(i>=0) ++n; return n; };
 auto cost=[&] { int c=0; for(int i:l.ingredients) if(i>=0) c+=kIngredients[static_cast<std::size_t>(i)].capacityCost; return c; };
 while(count()>bowl.slots || cost()>bowl.capacity) {
  for(int s=7;s>=0;s--) if(l.ingredients[static_cast<std::size_t>(s)]>=0) {
   l.ingredients[static_cast<std::size_t>(s)]=-1; ++dropped; break;
  }
 }
 return dropped;
}
// Self-consistency for a stored record: indices in range, equipped items
// owned, equipped ingredient count within the bowl's slots, total capacity
// within the bowl's capacity, equipped technique count within the level's
// slots, and every equipped technique's minLevel met.
inline bool validLoadout(const CharacterLevel& level,const PlayerLoadout& l) {
 if(l.bowl<0 || l.bowl>=static_cast<int>(kBowls.size())) return false;
 if(!(l.ownedBowls&(1u<<static_cast<unsigned>(l.bowl)))) return false;
 if(l.ownedBowls>=(1u<<kBowls.size()) || l.ownedIngredients>=(1u<<kIngredients.size()) || l.ownedTechniques>=(1u<<kTechniques.size())) return false;
 int ingCount=0,ingCost=0;
 for(int i:l.ingredients) {
  if(i==-1) continue;
  if(i<0 || i>=static_cast<int>(kIngredients.size())) return false;
  if(!(l.ownedIngredients&(1u<<static_cast<unsigned>(i)))) return false;
  ++ingCount; ingCost+=kIngredients[static_cast<std::size_t>(i)].capacityCost;
 }
 // Duplicates spend a slot on no effect (computeBuild dedupes); a
 // stored record carrying one was not written by the builder.
 for(int a=0;a<8;a++) for(int b=a+1;b<8;b++)
  if(l.ingredients[static_cast<std::size_t>(a)]>=0 &&
     l.ingredients[static_cast<std::size_t>(a)]==l.ingredients[static_cast<std::size_t>(b)]) return false;
 const auto& bowl=kBowls[static_cast<std::size_t>(l.bowl)];
 if(ingCount>bowl.slots || ingCost>bowl.capacity) return false;
 int techCount=0;
 for(int t:l.techniques) {
  if(t==-1) continue;
  if(t<0 || t>=static_cast<int>(kTechniques.size())) return false;
  if(!(l.ownedTechniques&(1u<<static_cast<unsigned>(t)))) return false;
  if(level.level<kTechniques[static_cast<std::size_t>(t)].minLevel) return false;
  ++techCount;
 }
 for(int a=0;a<5;a++) for(int b=a+1;b<5;b++)
  if(l.techniques[static_cast<std::size_t>(a)]>=0 &&
     l.techniques[static_cast<std::size_t>(a)]==l.techniques[static_cast<std::size_t>(b)]) return false;
 if(techCount>techniqueSlotsForLevel(level.level)) return false;
 return true;
}
// Save format RTLOADOUT 2: magic + version + mealHash(payload) header line,
// v2 writes 12 player records; v1 payloads (4 records) still load, with slots
// 4-11 taking the starting loadout.
// then one space-separated record per player (bowl, 8 ingredient indices,
// 5 technique indices, ownedBowls, ownedIngredients, ownedTechniques).
// Transactional load: a corrupt record is rejected without mutating the
// destination. Loadouts are validated against the party levels, so the
// caller passes the already-loaded levels.
inline std::string saveLoadouts(const std::array<PlayerLoadout,12>& loadouts) {
 std::ostringstream s; s.imbue(std::locale::classic());
 for(const auto& l:loadouts) {
  s<<l.bowl<<' ';
  for(int i:l.ingredients) s<<i<<' ';
  for(int t:l.techniques) s<<t<<' ';
  s<<l.ownedBowls<<' '<<l.ownedIngredients<<' '<<l.ownedTechniques<<' ';
 }
 const auto payload=s.str(); return "RTLOADOUT 2 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadLoadouts(const std::string& text,const std::array<CharacterLevel,12>& levels,std::array<PlayerLoadout,12>& destination) {
 if(text.size()>2048) return false;
 const auto nl=text.find('\n'); if(nl==std::string::npos) return false;
 std::istringstream h(text.substr(0,nl)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTLOADOUT" || (version!=1 && version!=2)) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(nl+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 std::array<PlayerLoadout,12> out{};
 for(std::size_t p=0;p<(version==2?12:4);p++) {
  auto& l=out[p];
  if(!(s>>l.bowl)) return false;
  for(auto& i:l.ingredients) if(!(s>>i)) return false;
  for(auto& t:l.techniques) if(!(s>>t)) return false;
  if(!(s>>l.ownedBowls>>l.ownedIngredients>>l.ownedTechniques)) return false;
 }
 s>>std::ws; if(!s.eof()) return false;
 if(version==1) for(std::size_t p=4;p<12;p++) out[p]=startingLoadout();
 for(std::size_t p=0;p<12;p++) if(!validLoadout(levels[p],out[p])) return false;
 destination=out; return true;
}
}
