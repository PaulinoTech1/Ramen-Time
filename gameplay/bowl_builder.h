#pragma once
#include "city_pantry.h"
#include "gear_effect.h"
#include "loadouts.h"
#include "quest_records.h"
#include "players.h"
#include "synergies.h"
#include <string>
#include <vector>
namespace ramen {
// Bowl leads (2026-12-18): a bigger bowl is the largest single step in a
// build (2 ingredient slots grow to 8), but the Bowl section listed
// only owned bowls, so nothing said that seven exist or where the next
// one comes from. The section now counts them and names the next bowl
// with its slots and capacity, and where it comes from. A quest-granted
// bowl names its quest only once the journal has it (a discovered quest
// wins over an undiscovered one); an undiscovered quest reads as "a
// story quest you have not found yet". The Master Chef Bowl is a level
// grant and never a lead (exploring, not grinding, is the point). The
// quest that grants a bowl is read from its record, the same reward the
// journal shows.
inline int ownedBowlCount(const PlayerLoadout& l) {
 int n=0;
 for(std::size_t b=0;b<kBowls.size();b++) if((l.ownedBowls&(1u<<b))!=0) ++n;
 return n;
}
inline int questGrantingBowl(int bowl) {
 for(int q=0;q<kQuestCount;q++) { const auto* r=questRecord(q); if(r!=nullptr && r->reward.bowl==bowl) return q; }
 return -1;
}
inline std::string bowlLead(const PlayerLoadout& l,const QuestLog* quests) {
 const auto owns=[&l](std::size_t b){ return (l.ownedBowls&(1u<<b))!=0; };
 const auto head=[](std::size_t b){ const auto& d=kBowls[b]; return std::string(d.name)+" ("+std::to_string(d.slots)+" slots, capacity "+std::to_string(d.capacity)+")"; };
 // First pass: a bowl whose quest is already in the journal.
 if(quests!=nullptr) for(std::size_t b=0;b<kBowls.size();b++) {
  if(owns(b)) continue;
  const int q=questGrantingBowl(static_cast<int>(b));
  if(q<0 || quests->stages[static_cast<std::size_t>(q)]==0) continue;
  return head(b)+": reward of "+questRecord(q)->title+", in the quest journal";
 }
 // Second pass: the next bowl by size, however it comes.
 for(std::size_t b=0;b<kBowls.size();b++) {
  if(owns(b)) continue;
  const std::string id=kBowls[b].id;
  if(id=="master_chef") continue; // a level grant, never a lead
  if(id=="reinforced_street") return head(b)+": win a boss fight";
  if(id=="legendary_worcester") return head(b)+": finish every story quest";
  if(questGrantingBowl(static_cast<int>(b))>=0) return head(b)+": reward of a story quest you have not found yet";
 }
 return "";
}
// The Bowl Builder is a per-player modal opened from the ramen counter
// (like the soy shop). It edits a player's loadout: the bowl, the slotted
// ingredients, and the slotted techniques, plus unspent level attributes. Only owned items can be equipped,
// and the bowl's slots/capacity and the level's technique slots are enforced
// here, so the builder never produces a loadout computeBuild would trim.
// The modal consumes the frame while open; dodge/cancel closes it.
// Interaction, per player: left/right switches the section (Bowl,
// Ingredients, Techniques, Attributes); up/down moves the cursor; confirm
// equips, unequips, or spends one attribute point; dodge closes. The starting loadout is Ordinary Ceramic, Shoyu Tare +
// Nori, Mise en Place; everything else is earned (see Session's quest,
// level, and counter-visit rewards).
inline std::vector<int> ownedBowlList(const PlayerLoadout& l) {
 std::vector<int> out;
 for(int i=0;i<static_cast<int>(kBowls.size());i++) if(l.ownedBowls&(1u<<static_cast<unsigned>(i))) out.push_back(i);
 return out;
}
inline std::vector<int> ownedIngredientList(const PlayerLoadout& l) {
 std::vector<int> out;
 for(int i=0;i<static_cast<int>(kIngredients.size());i++) if(l.ownedIngredients&(1u<<static_cast<unsigned>(i))) out.push_back(i);
 return out;
}
inline std::vector<int> ownedTechniqueList(const PlayerLoadout& l) {
 std::vector<int> out;
 for(int i=0;i<static_cast<int>(kTechniques.size());i++) if(l.ownedTechniques&(1u<<static_cast<unsigned>(i))) out.push_back(i);
 return out;
}
inline constexpr std::array<const char*,kAttributeCount> kBuilderAttributeNames{{
 "Vitality", "Strength", "Agility", "Technique", "Endurance", "Precision", "Culinary Mastery"
}};
inline constexpr std::array<const char*,kAttributeCount> kBuilderAttributeEffects{{
 "+4 HP per point", "+2% egg damage per point", "+2% walk and -2% dodge cooldown per point",
 "+2% charge speed per point", "-2% stun duration per point", "+2% egg speed per point",
 "+2% synergy effectiveness per point"
}};
// Notice codes: 0 none, 1 equipped, 2 cannot equip, 3 unequipped,
// 4 no free slot, 5 capacity exceeded, 6 attribute allocated,
// 7 no attribute points, 8 attribute at maximum,
// 9 bowl equipped and ingredients that no longer fit were unequipped.
// A corrupt section wraps into 0..3 so text, list, and select all
// read the same section (99 rendered Attributes but selected
// Techniques before this).
inline int builderSection(int section) { return ((section%4)+4)%4; }
struct BowlBuilder {
 bool open{};
 // Per-player: section (0 bowl, 1 ingredients, 2 techniques, 3 attributes),
 // cursor within the section's available list, and a one-frame notice code.
 std::array<int,12> section{}, cursor{}, notice{};
 // The item the last Confirm acted on, so a refusal can name why for
 // that item even after the cursor moves (technique level notice).
 std::array<int,12> noticeItem{};
 std::array<bool,12> confirmHeld{}, navHeld{}, xHeld{}, dodgeHeld{}, wasActive{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); xHeld.fill(true); dodgeHeld.fill(true); }
 void openBuilder() { open=true; requireRelease(); notice.fill(0); section.fill(0); cursor.fill(0); wasActive.fill(true); }
 void close() { open=false; requireRelease(); }
 std::vector<int> currentList(const PlayerLoadout& l,int sectionIndex) const {
  sectionIndex=builderSection(sectionIndex);
  if(sectionIndex==0) return ownedBowlList(l);
  if(sectionIndex==1) return ownedIngredientList(l);
  if(sectionIndex==2) return ownedTechniqueList(l);
  std::vector<int> attributes; attributes.reserve(kAttributeCount);
  for(int i=0;i<kAttributeCount;i++) attributes.push_back(i);
  return attributes;
 }
 void select(unsigned player,int item,CharacterLevel& level,PlayerLoadout& l) {
  if(player>=12) return;
  notice[player]=0; noticeItem[player]=item;
  const int sec=builderSection(section[player]);
  if(sec==3) { // Allocate exactly one earned attribute point.
   if(item<0 || item>=kAttributeCount) { notice[player]=2; return; }
   // A corrupt level record (out-of-range level or attribute) is
   // not spent into: the point would land in a record the save
   // rejects. Refusal mutates nothing.
   bool corrupt=level.level<1 || level.level>kMaxLevel;
   for(int a:level.attributes) corrupt=corrupt || a<0 || a>kMaxAttribute;
   if(corrupt) { notice[player]=2; return; }
   if(level.attributes[static_cast<std::size_t>(item)]>=kMaxAttribute) { notice[player]=8; return; }
   if(attributePoints(level)<=0) { notice[player]=7; return; }
   notice[player]=allocate(level,static_cast<Attribute>(item))?6:7;
   return;
  }
  const int bowl=l.bowl>=0 && l.bowl<static_cast<int>(kBowls.size())?l.bowl:0;
  if(sec==0) { // Bowl: equip the owned bowl. A smaller bowl
   // unequips what no longer fits (notice 9) instead of leaving a
   // loadout the fight trims and the save rejects.
   if(equipBowl(l,item)) notice[player]=trimIngredientsToBowl(l)>0?9:1; else notice[player]=2;
   return;
  }
  if(sec==1) { // Ingredient: confirm toggles equip/unequip.
   if(item<0 || item>=static_cast<int>(kIngredients.size())) { notice[player]=2; return; }
   bool had=false; for(int s=0;s<8;s++) if(l.ingredients[static_cast<std::size_t>(s)]==item) { l.ingredients[static_cast<std::size_t>(s)]=-1; had=true; } if(had) { notice[player]=3; return; }
   const int slots=kBowls[static_cast<std::size_t>(bowl)].slots;
   // The equipped count binds, not just a free low slot: ingredients
   // sitting past the bowl's slot count (a record the builder did not
   // write) already fill the bowl, and equipping into the free low
   // slot produced a loadout validLoadout rejects.
   int equipped=0; for(int s=0;s<8;s++) if(l.ingredients[static_cast<std::size_t>(s)]>=0) ++equipped;
   if(equipped>=slots) { notice[player]=4; return; }
   int slot=-1; for(int s=0;s<slots;s++) if(l.ingredients[static_cast<std::size_t>(s)]<0) { slot=s; break; }
   if(slot<0) { notice[player]=4; return; }
   int capacity=0; for(int s=0;s<8;s++) { const int i=l.ingredients[static_cast<std::size_t>(s)]; if(i>=0 && i<static_cast<int>(kIngredients.size())) capacity+=kIngredients[static_cast<std::size_t>(i)].capacityCost; }
   if(capacity+kIngredients[static_cast<std::size_t>(item)].capacityCost>kBowls[static_cast<std::size_t>(bowl)].capacity) { notice[player]=5; return; }
   if(equipIngredient(l,item,slot)) notice[player]=1; else notice[player]=2;
   return;
  }
  // Technique: confirm toggles equip/unequip.
  if(item<0 || item>=static_cast<int>(kTechniques.size())) { notice[player]=2; return; }
  bool had=false; for(int s=0;s<5;s++) if(l.techniques[static_cast<std::size_t>(s)]==item) { l.techniques[static_cast<std::size_t>(s)]=-1; had=true; } if(had) { notice[player]=3; return; }
  // Below the technique's level, refuse before the slot check: freeing
  // a slot would not help, so "No free slot" would send the player the
  // wrong way (technique level notice, 2026-12-18).
  if(level.level<kTechniques[static_cast<std::size_t>(item)].minLevel) { notice[player]=2; return; }
  const int slots=techniqueSlotsForLevel(level.level);
  int equipped=0; for(int s=0;s<5;s++) if(l.techniques[static_cast<std::size_t>(s)]>=0) ++equipped;
  if(equipped>=slots) { notice[player]=4; return; }
  int slot=-1; for(int s=0;s<slots;s++) if(l.techniques[static_cast<std::size_t>(s)]<0) { slot=s; break; }
  if(slot<0) { notice[player]=4; return; }
  if(equipTechnique(l,item,slot,level)) notice[player]=1; else notice[player]=2;
 }
 // Report accepted edits to the Session's existing autosave revision.
 bool step(const std::array<Input,12>& in,unsigned presence,std::array<CharacterLevel,12>& levels,std::array<PlayerLoadout,12>& loadouts) {
  bool changed=false;
  for(unsigned i=0;i<12;i++) {
   bool active=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
   if(!active) { wasActive[i]=false; confirmHeld[i]=navHeld[i]=xHeld[i]=dodgeHeld[i]=true; continue; }
   if(!wasActive[i]) {
    // Joiner/reconnect tick: latch whatever is held, act on
    // nothing. Holding Confirm equipped, holding Dodge closed
    // the builder for everyone, holding a direction moved.
    // Held mirrors the actual inputs so an idle joiner's next
    // press is not eaten.
    wasActive[i]=true;
    confirmHeld[i]=in[i].interact || in[i].fire;
    navHeld[i]=std::abs(Arena::safe(in[i].z))>.3f;
    xHeld[i]=std::abs(Arena::safe(in[i].x))>.3f;
    dodgeHeld[i]=in[i].dodge;
    continue;
   }
   const bool dodgeEdge=in[i].dodge && !dodgeHeld[i]; dodgeHeld[i]=in[i].dodge;
   if(dodgeEdge) { close(); return changed; }
   bool down=active && (in[i].interact || in[i].fire), edge=down && !confirmHeld[i]; confirmHeld[i]=down;
   const float x=active?Arena::safe(in[i].x):0.f;
   const int xDirection=x<-.5f?-1:x>.5f?1:0;
   if(xDirection!=0 && !xHeld[i]) { section[i]=(builderSection(section[i])+xDirection+4)%4; cursor[i]=0; notice[i]=0; }
   xHeld[i]=std::abs(x)>.3f;
   const auto list=currentList(loadouts[i],section[i]);
   // A stale cursor (owned list shrank under the open builder) wraps
   // into the list; the text already modulo-guarded, select did not.
   if(!list.empty()) cursor[i]=((cursor[i]%static_cast<int>(list.size()))+static_cast<int>(list.size()))%static_cast<int>(list.size());
   const float z=active?Arena::safe(in[i].z):0.f;
   const int zDirection=z<-.5f?-1:z>.5f?1:0;
   if(zDirection!=0 && !navHeld[i] && !list.empty()) cursor[i]=(cursor[i]+zDirection+static_cast<int>(list.size()))%static_cast<int>(list.size());
   navHeld[i]=std::abs(z)>.3f;
   if(edge && !list.empty()) {
    select(i,list[static_cast<std::size_t>(cursor[i])],levels[i],loadouts[i]);
    changed=changed || notice[i]==1 || notice[i]==3 || notice[i]==6 || notice[i]==9;
   }
  }
  return changed;
 }
};
// Ingredient pairings (2026-12-18): synergies are the biggest way an
// ingredient builds the player up, but no screen said which
// ingredients combine. The Synergies line lists only live ones, so a
// player owning Nori and Chicken Fat Oil never learned that equipping
// both is Featherlight Bowl. The Ingredients row now names, for the
// selected ingredient, one synergy it belongs to that is not already
// live, with its effect and partners. One whose partners the player
// already owns wins (equip and go); otherwise the one with the fewest
// partners still to find (a reason to go looking). Ingredients are not
// spoilers (their unlock text already says where each comes from);
// bosses are never named here.
inline std::string ingredientPairingText(int item,const PlayerLoadout& l) {
 if(item<0 || item>=static_cast<int>(kIngredients.size())) return "";
 const std::string_view self(kIngredients[static_cast<std::size_t>(item)].id);
 const auto live=activeSynergies(effectiveIngredientIds(l));
 const auto owns=[&l](int idx){ return idx>=0 && idx<static_cast<int>(kIngredients.size()) && (l.ownedIngredients&(1u<<static_cast<unsigned>(idx)))!=0; };
 const SynergyDef* best=nullptr; int bestMissing=0;
 for(const auto& s:kSynergies) {
  bool member=false;
  for(int r=0;r<s.requiredCount;r++) if(self==s.required[static_cast<std::size_t>(r)]) member=true;
  if(!member) continue;
  bool isLive=false;
  for(const auto& id:live) if(id==s.id) isLive=true;
  if(isLive) continue;
  int missing=0;
  for(int r=0;r<s.requiredCount;r++) { const char* id=s.required[static_cast<std::size_t>(r)]; if(self!=id && !owns(ingredientIndex(id))) ++missing; }
  if(best==nullptr || missing<bestMissing) { best=&s; bestMissing=missing; } // catalog order breaks ties
 }
 if(best==nullptr) return "";
 const auto& syn=*best;
 std::string out="Pairs with ";
 int listed=0, partnerCount=0;
 for(int r=0;r<syn.requiredCount;r++) if(self!=syn.required[static_cast<std::size_t>(r)] && ingredientIndex(syn.required[static_cast<std::size_t>(r)])>=0) ++partnerCount;
 for(int r=0;r<syn.requiredCount;r++) {
  const char* id=syn.required[static_cast<std::size_t>(r)];
  const int idx=ingredientIndex(id);
  if(self==id || idx<0) continue;
  if(listed>0) out+=listed+1==partnerCount?" and ":", ";
  out+=kIngredients[static_cast<std::size_t>(idx)].name;
  if(!owns(idx)) out+=" (not found yet)";
  ++listed;
 }
 out+=std::string(" for ")+syn.name+": "+syn.effect;
 return out;
}
// Ingredient leads (2026-12-18): the Ingredients section lists only
// what a player owns, so nothing said that 29 exist or where the rest
// come from. The section now counts them and names one lead to a
// place: first an open-air City Pantry stall in a district the party
// has visited (the map keeps unvisited districts unnamed), else an
// authored place hint. Level grants are never a lead (exploring, not
// grinding, is the point), and a boss is never named (C2).
inline constexpr std::array<const char*,7> kIngredientPlaceLeads{{
 "miso_tare","black_garlic_mayu","chili_oil","chashu","kombu","calibrated_tare","pressure_broth"}};
inline int ownedIngredientCount(const PlayerLoadout& l) {
 int n=0;
 for(std::size_t g=0;g<kIngredients.size();g++) if((l.ownedIngredients&(1u<<g))!=0) ++n;
 return n;
}
inline std::string ingredientLead(const PlayerLoadout& l,unsigned visitedAreas) {
 const auto owns=[&l](int idx){ return idx>=0 && (l.ownedIngredients&(1u<<static_cast<unsigned>(idx)))!=0; };
 for(int v=0;v<kPantryVendorCount;v++) {
  const auto& d=kPantryVendors[static_cast<std::size_t>(v)];
  const int idx=pantryIngredientIndex(v);
  if(idx<0 || owns(idx) || (visitedAreas&(1u<<static_cast<unsigned>(d.area)))==0) continue;
  std::string area=kAreas[static_cast<std::size_t>(d.area)].name;
  if(const auto dash=area.find(" - "); dash!=std::string::npos) area.resize(dash);
  return std::string(kIngredients[static_cast<std::size_t>(idx)].name)+": "+d.trade+", "+area+", "+pantryHoursPhrase(d);
 }
 for(const char* id:kIngredientPlaceLeads) {
  const int idx=ingredientIndex(id);
  if(idx<0 || owns(idx)) continue;
  return kIngredients[static_cast<std::size_t>(idx)].unlock;
 }
 return "";
}
// The Cannot-equip notice, naming the missing level when the refused
// item was an owned technique the player is still below.
inline std::string builderRefusalText(const BowlBuilder& b,unsigned i,const CharacterLevel& level,const PlayerLoadout& l) {
 if(i<12 && builderSection(b.section[i])==2) {
  const int t=b.noticeItem[i];
  if(t>=0 && t<static_cast<int>(kTechniques.size()) && (l.ownedTechniques&(1u<<static_cast<unsigned>(t)))!=0 && level.level<kTechniques[static_cast<std::size_t>(t)].minLevel)
   return " | Cannot equip yet: "+std::string(kTechniques[static_cast<std::size_t>(t)].name)+" needs level "+std::to_string(kTechniques[static_cast<std::size_t>(t)].minLevel)+" (you are level "+std::to_string(level.level)+")";
 }
 return " | Cannot equip (not owned or below the level)";
}
inline std::string bowlBuilderText(const BowlBuilder& b,const std::array<CharacterLevel,12>& levels,const std::array<PlayerLoadout,12>& loadouts,unsigned presence,const std::array<TechniqueMastery,12>* mastery=nullptr,unsigned gearWornMask=0,unsigned gearOwnedMask=0,unsigned visitedAreas=1u,const QuestLog* quests=nullptr) {
 std::string text=b.open?"BOWL BUILDER | Left/Right: section | Up/Down: choose | Confirm: equip/spend point | Circle: close\n":"";
 if(!b.open) return text;
 for(unsigned i=0;i<12;i++) if(presence&(1u<<i)) {
  const auto& l=loadouts[i]; const auto& level=levels[i];
  auto build=computePlayerBuild(level,l,mastery?&(*mastery)[i]:nullptr);
  applyGearToBuild(build,(gearWornMask&(1u<<i))!=0); // the gear slot (pressure_suit.h), as the arena gets it
  const int sec=builderSection(b.section[i]);
  const char* sectionName=sec==0?"Bowl":sec==1?"Ingredients":sec==2?"Techniques":"Attributes";
  text+=playerLabel(i)+" | "+sectionName+": ";
  const auto list=b.currentList(l,b.section[i]);
  if(list.empty()) text+="nothing owned yet";
  else { text+="> "; // cursor marker on the selected item (F3: the HUD reveal scrolls this segment into view)
   const int listSize=static_cast<int>(list.size());
   const int item=list[static_cast<std::size_t>(((b.cursor[i]%listSize)+listSize)%listSize)];
   if(sec==0) { const auto& d=kBowls[static_cast<std::size_t>(item)]; text+=std::string(d.name)+" | "+d.specialization+" | Slots "+std::to_string(d.slots)+" | Capacity "+std::to_string(d.capacity); }
   else if(sec==1) { const auto& d=kIngredients[static_cast<std::size_t>(item)]; text+=std::string(d.name)+" | "+d.effect+" | Cost "+std::to_string(d.capacityCost); }
   else if(sec==2) { const auto& d=kTechniques[static_cast<std::size_t>(item)]; text+=std::string(d.name)+" | "+d.effect+" | Min level "+std::to_string(d.minLevel); if(mastery) { const int xp=(*mastery)[i].xp[static_cast<std::size_t>(item)]; const int tier=masteryTier(xp); text+=" | Mastery "+std::string(masteryName(tier))+" "+std::to_string(xp)+"/"+std::to_string(tier+1<kMasteryTierCount?kMasteryXpThresholds[static_cast<std::size_t>(tier+1)]:kMasteryMaxXp)+" | "+masteryBonusText(d.id,tier); } }
   else { text+=std::string(kBuilderAttributeNames[static_cast<std::size_t>(item)])+" | "+kBuilderAttributeEffects[static_cast<std::size_t>(item)]+" | "+std::to_string(level.attributes[static_cast<std::size_t>(item)])+"/"+std::to_string(kMaxAttribute)+" | Unspent "+std::to_string(attributePoints(level));
    // Floor honesty (build depth 2): stun and dodge cooldown floor at
    // 50%, so a point can be silently dead once ingredients load the
    // floor. Say so where the point would be spent.
    if(item==static_cast<int>(Attribute::Endurance) && build.stunPercent<=50) text+=" | Stun already at its floor; more Endurance changes nothing";
    if(item==static_cast<int>(Attribute::Endurance) && build.stunPercent>50 && build.stunPercent<52) text+=" | Next Endurance point only reaches the stun floor (half its usual effect)";
    if(item==static_cast<int>(Attribute::Agility) && build.dodgeCooldownPercent<=50) text+=" | Dodge cooldown at its floor; walk speed still gains";
    if(item==static_cast<int>(Attribute::Agility) && build.dodgeCooldownPercent>50 && build.dodgeCooldownPercent<52) text+=" | Next Agility point only reaches the dodge floor (walk speed still gains in full)";
    if(item==static_cast<int>(Attribute::CulinaryMastery) && build.synergyPercent>=200) text+=" | Synergy effectiveness at its cap; more Culinary Mastery changes nothing";
    if(item==static_cast<int>(Attribute::CulinaryMastery) && build.synergyPercent==199) text+=" | Next Culinary Mastery point only reaches the synergy cap (half its usual effect)";
   }
   bool equipped=false;
   if(sec==0) equipped=l.bowl==item;
   else if(sec==1) for(int s=0;s<8;s++) equipped=equipped||l.ingredients[static_cast<std::size_t>(s)]==item;
   else if(sec==2) for(int s=0;s<5;s++) equipped=equipped||l.techniques[static_cast<std::size_t>(s)]==item;
   if(equipped) text+=" | Equipped";
  }
  if(sec==1) {
   if(!list.empty()) {
    const int listSize=static_cast<int>(list.size());
    const int item=list[static_cast<std::size_t>(((b.cursor[i]%listSize)+listSize)%listSize)];
    const auto pairs=ingredientPairingText(item,l);
    if(!pairs.empty()) text+=" | "+pairs;
   }
   const int found=ownedIngredientCount(l);
   text+=" | "+std::to_string(found)+"/"+std::to_string(kIngredients.size())+" found";
   if(found<static_cast<int>(kIngredients.size())) { const auto lead=ingredientLead(l,visitedAreas); if(!lead.empty()) text+=" | Lead: "+lead; }
  }
  if(sec==0) {
   const int owned=ownedBowlCount(l);
   text+=" | "+std::to_string(owned)+"/"+std::to_string(kBowls.size())+" bowls";
   if(owned<static_cast<int>(kBowls.size())) { const auto lead=bowlLead(l,quests); if(!lead.empty()) text+=" | Next bowl: "+lead; }
  }
  text+='\n';
  const int bowl=l.bowl>=0 && l.bowl<static_cast<int>(kBowls.size())?l.bowl:0;
  const auto& bowlDef=kBowls[static_cast<std::size_t>(bowl)];
  // Ingredient slots and capacity used, so the player can see why an item
  // cannot be equipped (no free slot vs over capacity) before trying.
  int usedSlots=0,usedCapacity=0;
  for(int s=0;s<8;s++) { const int idx=l.ingredients[static_cast<std::size_t>(s)]; if(idx>=0 && idx<static_cast<int>(kIngredients.size())) { ++usedSlots; usedCapacity+=kIngredients[static_cast<std::size_t>(idx)].capacityCost; } }
  text+=playerLabel(i)+" | Loadout: "+bowlDef.name+" | Slots "+std::to_string(usedSlots)+"/"+std::to_string(bowlDef.slots)+" | Capacity "+std::to_string(usedCapacity)+"/"+std::to_string(bowlDef.capacity)+" | ";
  bool first=true;
  for(int s=0;s<8;s++) { const int idx=l.ingredients[static_cast<std::size_t>(s)]; if(idx>=0 && idx<static_cast<int>(kIngredients.size())) { if(!first) text+=", "; first=false; text+=kIngredients[static_cast<std::size_t>(idx)].name; } }
  if(first) text+="no ingredients";
  text+=" | ";
  first=true;
  for(int s=0;s<5;s++) { const int idx=l.techniques[static_cast<std::size_t>(s)]; if(idx>=0 && idx<static_cast<int>(kTechniques.size())) {
   if(!first) text+=", "; first=false;
   text+=kTechniques[static_cast<std::size_t>(idx)].name;
   if(mastery) text+=" ("+std::string(masteryName(masteryTier((*mastery)[i].xp[static_cast<std::size_t>(idx)])))+")";
  } }
  if(first) text+="no techniques";
  // Active synergies, so the player can see which combinations are
  // live: derived from the ingredients computeBuild will see, so an
  // over-slot or over-capacity loadout never claims a trimmed combo.
  const auto syns=activeSynergies(effectiveIngredientIds(l));
  text+="\n"+playerLabel(i)+" | Synergies: ";
  if(syns.empty()) text+="none";
  else { first=true; for(const auto& s:syns) { const auto* d=synergyById(s); if(!first) text+=", "; first=false; text+=d?d->name:s; } }
  // Derived combat stats plus the attribute values, so the player can see
  // how much stronger the character becomes and what is left to spend.
  text+="\n"+playerLabel(i)+" | Level "+std::to_string(level.level)+" | Unspent "+std::to_string(attributePoints(level))+" | HP "+std::to_string(build.maxHealth)+" | Egg +"+std::to_string(build.eggDamagePercent-100)+"% | Egg speed +"+std::to_string(build.eggSpeedPercent-100)+"% | Walk +"+std::to_string(build.walkPercent-100)+"% | Dodge cd "+std::to_string(build.dodgeCooldownPercent-100)+"% | Boss dmg "+std::to_string(build.bossDamagePercent-100)+"% | Charge +"+std::to_string(build.chargePercent-100)+"% | Stun "+std::to_string(build.stunPercent-100)+"% | Synergy +"+std::to_string(build.synergyPercent-100)+"%";
  // The gear slot (pressure_suit.h): shown on the stats line once a
  // suit is owned, so the numbers above read with their cause.
  if((gearOwnedMask&(1u<<i))!=0) text+=(gearWornMask&(1u<<i))!=0?" | Gear: pressure suit":" | Gear: suit hung up";
  text+="\n"+playerLabel(i)+" | Attributes: ";
  for(int a=0;a<kAttributeCount;a++) { if(a) text+=", "; text+=std::string(kBuilderAttributeNames[static_cast<std::size_t>(a)])+" "+std::to_string(level.attributes[static_cast<std::size_t>(a)]); }
  if(b.notice[i]==1) text+=" | Equipped";
  // Technique level notice (2026-12-18): Pressure Extraction (The
  // Perfect Pressure, min level 5) and Double Soup (all 18 shops, min
  // level 20) can be owned before their level, and Confirm on one said
  // only "not owned or below the level". The refusal now names the
  // level the technique needs and the player's level.
  if(b.notice[i]==2) text+=builderRefusalText(b,i,level,l);
  if(b.notice[i]==3) text+=" | Unequipped";
  // Notice depth (2026-12-18): a refused equip said only what was
  // wrong. A fresh bowl's two slots are both full, so the first new
  // ingredient always hit "No free slot" with no word that Confirm on
  // an equipped item takes it off. The refusal now names the way out.
  // The bigger-bowl clause reads only when the player owns one.
  bool roomierSlots=false, roomierCapacity=false;
  for(std::size_t k=0;k<kBowls.size();k++) if((l.ownedBowls&(1u<<k))!=0) { roomierSlots=roomierSlots||kBowls[k].slots>bowlDef.slots; roomierCapacity=roomierCapacity||kBowls[k].capacity>bowlDef.capacity; }
  if(b.notice[i]==4) text+=sec==2?std::string(" | No free slot: Confirm an equipped technique to take it off"):std::string(" | No free slot: Confirm an equipped ingredient to take it off")+(roomierSlots?", or equip a bigger bowl":"");
  if(b.notice[i]==5) text+=std::string(" | Would exceed the bowl's capacity: take an ingredient off")+(roomierCapacity?" or equip a bigger bowl":"");
  if(b.notice[i]==6) text+=" | Attribute improved";
  if(b.notice[i]==7) text+=" | No attribute points available";
  if(b.notice[i]==8) text+=" | Attribute at maximum";
  if(b.notice[i]==9) text+=" | Equipped; ingredients that no longer fit were unequipped";
  text+='\n';
 }
 return text;
}
}
