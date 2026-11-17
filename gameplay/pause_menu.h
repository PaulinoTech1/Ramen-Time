// Pause menu (Cinematic Combat and Visual Overhaul, M11, Section 29).
// Functional entries only: every entry works, or it is omitted. The
// World Map entry is OMITTED here (the map is M12-M14, not built yet;
// M12 adds it). Return to Main Menu finishes the activity (back to the
// app's main menu / launcher). The menu itself is a Java HUD overlay
// (the simulation is frozen while paused); this header carries the entry
// list and the two text panels (Character, Quest Journal) that read the
// Session's data.
#pragma once
#include <array>
#include <string>
#include "bowls.h"
#include "levels.h"
#include "loadouts.h"
#include "mastery.h"
#include "quests.h"
#include "techniques.h"
namespace ramen {
inline constexpr std::array<const char*,8> kPauseMenuEntries{{
 "Resume","Character","Bowl Builder","Quest Journal","World Map","Settings","Controller Options","Return to Main Menu"}};
inline constexpr int kPauseMenuEntryCount=8;
// A read-only character sheet for all twelve players: level, XP, unspent
// points, the seven attributes, the equipped bowl, the equipped
// techniques with their mastery tiers. The soy is a per-run choice (set
// at the counter), not a loadout, so it is not shown here.
inline std::string characterText(const std::array<CharacterLevel,12>& levels,const std::array<PlayerLoadout,12>& loadouts,const std::array<TechniqueMastery,12>& mastery,bool buildsKnown=true) {
 static constexpr const char* names[12]={"June","Theo","Wren","Sol","Noor","Pax","Ember","Nori","Ciel","Lou","Inez","Reed"};
 static constexpr const char* attrs[7]={"Vitality","Strength","Agility","Technique","Endurance","Precision","Culinary"};
 std::string out="CHARACTER\n";
 for(int p=0;p<12;p++) {
  const auto& lv=levels[static_cast<std::size_t>(p)];
  const auto& lo=loadouts[static_cast<std::size_t>(p)];
  out+=std::string("P") + std::to_string(p+1) + " " + names[p] + " | Lv " + std::to_string(lv.level) + " | XP " + std::to_string(lv.xp);
  if(!buildsKnown) { out+="\n"; continue; }
  out+=" | Points " + std::to_string(attributePoints(lv)) + "\n";
  out+="  Attributes:";
  for(int a=0;a<kAttributeCount;a++) out+=std::string(" ") + attrs[a] + " " + std::to_string(lv.attributes[static_cast<std::size_t>(a)]);
  out+="\n";
  const auto* bowl=lo.bowl>=0 && lo.bowl<static_cast<int>(kBowls.size())?&kBowls[static_cast<std::size_t>(lo.bowl)]:nullptr;
  int ownedIng=0; for(int bit=0;bit<32;bit++) if((lo.ownedIngredients&(1u<<bit))!=0) ownedIng++;
  out+=std::string("  Bowl: ") + (bowl?bowl->name:"(none)") + " | Ingredients: " + std::to_string(ownedIng) + " owned\n";
  out+="  Techniques:";
  bool any=false;
  for(int t=0;t<5;t++) {
   const int tech=lo.techniques[static_cast<std::size_t>(t)];
   if(tech<0 || tech>=static_cast<int>(kTechniques.size())) continue;
   any=true;
   out+=std::string(" ") + kTechniques[static_cast<std::size_t>(tech)].name + " (" + masteryName(masteryTier(mastery[static_cast<std::size_t>(p)].xp[static_cast<std::size_t>(tech)])) + ")";
  }
  if(!any) out+=" (none equipped)";
  out+="\n";
 }
 return out;
}
// The quest journal: all 24 quests with their status (Undiscovered /
// Discovered / Active / Complete + ending). The four hand-built quests
// (0-3) and the twenty story quests (4-23) share one registry.
inline std::string questJournalText(const QuestLog& log) {
 std::string out="QUEST JOURNAL\n";
 int done=0,known=0;
 for(int q=0;q<kQuestCount;q++) {
  const auto& def=kQuestRegistry[static_cast<std::size_t>(q)];
  const int stage=log.stages[static_cast<std::size_t>(q)];
  if(stage==0) continue;
  ++known;
  if(stage==3) done++;
  out+=std::string(" [") + (stage==3?"X":stage==2?"*":stage==1?"?":" ") + "] " + def.title;
  if(stage==3) out+=" (complete)";
  else if(stage==2) out+=" (active)";
  else if(stage==1) out+=" (discovered)";
  // Day 3 G3: the hint names where to go next. Display-only: it comes
  // from the static registry, never from saved state, so a quest's
  // direction survives any save/reload exactly. Shown for every known
  // quest (discovered, active, or complete); undiscovered quests stay
  // hidden entirely, hint included.
  if(def.hint && *def.hint) out+=std::string("\n    -> ") + def.hint;
  out+="\n";
 }
 if(known==0) out+="No quests discovered yet.\n";
 else out+=std::string("Complete: ") + std::to_string(done) + "/" + std::to_string(known) + " known, of " + std::to_string(kQuestCount) + " quests.\n";
 return out;
}
} // namespace ramen
