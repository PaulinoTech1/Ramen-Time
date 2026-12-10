#pragma once
#include <algorithm>
#include <array>
#include <string>
#include "techniques.h"
namespace ramen {
// Cooking technique mastery: five tiers earned by USING a technique, not by
// leveling. Learning a technique and mastering it are different progression
// events: a player may unlock Pressure Extraction at level 5 and remain an
// Apprentice until they land charged hits with it. Mastery XP comes only
// from meaningful gameplay actions (the arena grants it on validated
// events), never from level-ups, and never from pressing a button in empty
// space. All progression is deterministic and frame-rate independent.
// Tiers (0-4): Apprentice, Competent, Skilled, Expert, Master.
// XP thresholds: 0, 10, 30, 70, 150. Max XP 150 (Master).
inline constexpr int kMasteryTierCount{5};
inline constexpr int kMasteryMaxXp{150};
inline constexpr std::array<int,kMasteryTierCount> kMasteryXpThresholds{{0,10,30,70,150}};
inline constexpr std::array<const char*,kMasteryTierCount> kMasteryTierNames{{
 "Apprentice","Competent","Skilled","Expert","Master"
}};
inline int masteryTier(int xp) {
 if(xp<0) xp=0;
 if(xp>=kMasteryMaxXp) return 4;
 int tier=0;
 for(int i=0;i<kMasteryTierCount;i++) if(xp>=kMasteryXpThresholds[static_cast<std::size_t>(i)]) tier=i;
 return tier;
}
inline const char* masteryName(int tier) {
 if(tier<0) tier=0;
 if(tier>=kMasteryTierCount) tier=kMasteryTierCount-1;
 return kMasteryTierNames[static_cast<std::size_t>(tier)];
}
// Per-player mastery: XP per technique index (0-12), in kTechniques order.
// Bounded to [0,150]; the arena grants at most 1 XP per event, and a
// per-technique cooldown (kMasteryXpCooldownTicks) prevents farming.
inline constexpr int kMasteryXpCooldownTicks{300}; // 5 seconds at 60 ticks/s
struct TechniqueMastery {
 std::array<int,13> xp{};
};
// Grant XP to one technique. Returns true if the tier increased.
// Clamps to [0,150]; negative amounts and out-of-range indices are ignored.
inline bool grantMasteryXp(TechniqueMastery& m,int techIndex,int amount) {
 if(techIndex<0 || techIndex>=13 || amount<=0) return false;
 const int before=masteryTier(m.xp[static_cast<std::size_t>(techIndex)]);
 // A corrupt negative XP normalizes to zero before the grant lands,
 // instead of the grant being spent climbing back to zero.
 m.xp[static_cast<std::size_t>(techIndex)]=static_cast<int>(std::min<long long>(kMasteryMaxXp,static_cast<long long>(std::max(0,m.xp[static_cast<std::size_t>(techIndex)]))+amount));
 return masteryTier(m.xp[static_cast<std::size_t>(techIndex)])>before;
}
// Mastery bonus per technique per tier (tier 0 = Apprentice = 0 bonus).
// Each technique's mastery improves its own effect; no mastery removes a
// cooldown entirely, creates an infinite loop, grants invulnerability,
// generates unlimited projectiles, or makes Domain Expansion redundant.
// The bonus is a function of tier only (not of XP within a tier).
//   mise_en_place:       pickup cooldown -5% per tier
//   tare_reduction:      fully charged egg damage +5% per tier
//   broth_emulsification: charge shield +5% per tier (25% base -> 45% max)
//   chintan_clarification: egg speed +2% per tier
//   pressure_extraction: charge speed +5% per tier
//   wok_hei:             dodge speed +5% per tier
//   noodle_fold:         ricochet (bounced) egg damage +5% per tier
//   chashu_braise:       boss damage -3% per tier
//   blanch_and_shock:    poison immunity after a dodge-cure, +60 ticks/tier
//   double_soup_tech:    synergy effectiveness +5% per tier
//   kaedama:             +1 egg per pickup at Skilled, +1 more at Master
//   noodle_hydration:    dodge cooldown -3% per tier
//   ajitama_equilibrium: synergy effectiveness +5% per tier
inline int masteryBonus(const char* techId,int tier) {
 if(tier<=0) return 0;
 if(tier>=kMasteryTierCount) tier=kMasteryTierCount-1; // clamp like masteryName
 const std::string id=techId?techId:"";
 if(id=="mise_en_place") return 5*tier;
 if(id=="tare_reduction") return 5*tier;
 if(id=="broth_emulsification") return 5*tier;
 if(id=="chintan_clarification") return 2*tier;
 if(id=="pressure_extraction") return 5*tier;
 if(id=="wok_hei") return 5*tier;
 if(id=="noodle_fold") return 5*tier;
 if(id=="chashu_braise") return 3*tier;
 if(id=="blanch_and_shock") return 60*tier;
 if(id=="double_soup_tech") return 5*tier;
 if(id=="kaedama") return tier>=4?2:(tier>=2?1:0);
 if(id=="noodle_hydration") return 3*tier;
 if(id=="ajitama_equilibrium") return 5*tier;
 return 0;
}
// Player-facing mastery bonus, derived from masteryBonus so the words
// cannot drift from the numbers. Tier 0 (and Kaedama below Skilled)
// states plainly that no bonus has landed yet, and when the first does.
inline std::string masteryBonusText(const char* techId,int tier) {
 const std::string id=techId?techId:"";
 const int bonus=masteryBonus(techId,tier);
 if(bonus==0) {
  if(id=="kaedama" && tier>0 && tier<2) return "no mastery bonus yet (first at Skilled)";
  return "no mastery bonus yet";
 }
 const std::string n=std::to_string(bonus);
 if(id=="mise_en_place") return "-"+n+"% egg pickup cooldown (mastery)";
 if(id=="tare_reduction") return "+"+n+"% fully charged egg damage (mastery)";
 if(id=="broth_emulsification") return "+"+n+"% charge shield (mastery)";
 if(id=="chintan_clarification") return "+"+n+"% egg speed (mastery)";
 if(id=="pressure_extraction") return "+"+n+"% charge speed (mastery)";
 if(id=="wok_hei") return "+"+n+"% dodge speed (mastery)";
 if(id=="noodle_fold") return "+"+n+"% ricochet egg damage (mastery)";
 if(id=="chashu_braise") return "-"+n+"% boss damage (mastery)";
 if(id=="blanch_and_shock") return "+"+std::to_string(bonus/60)+"s poison immunity after a dodge-cure (mastery)";
 if(id=="double_soup_tech") return "+"+n+"% synergy effectiveness (mastery)";
 if(id=="kaedama") return "+"+n+" egg"+(bonus==1?"":"s")+" per pickup (mastery)";
 if(id=="noodle_hydration") return "-"+n+"% dodge cooldown (mastery)";
 if(id=="ajitama_equilibrium") return "+"+n+"% synergy effectiveness (mastery)";
 return "no mastery bonus yet";
}
inline int masteryIndex(const char* id) {
 for(int i=0;i<13;i++) if(std::string(kTechniques[static_cast<std::size_t>(i)].id)==(id?id:"")) return i;
 return -1;
}
// RTMASTERY 1 save/load. Transactional: load validates before touching the
// output (same pattern as RTLEVEL/RTLOADOUT). Format:
//   "RTMASTERY 2\n<xp0> <xp1> ... <xp12>\n<xp0> ...\n..." (12 player lines;
//   v1 payloads with 4 lines still load, slots 4-11 zero)
// Each player line has exactly 13 bounded integers (0-150). Older saves
// without mastery initialize all-zero (Apprentice everywhere); a missing
// record is not an error, it is a fresh start.
// Canonicality (2026-12-09 save/load soak): this is the only record with
// no payload hash, so load additionally requires the text to be exactly
// what the writer produces for the parsed value. Appended garbage,
// leading zeros, plus signs, and separator abuse are rejected. A
// digit-to-digit payload flip remains indistinguishable from a different
// legitimate state; closing that needs a hashed v3 (save-format change,
// Boss decision), pinned in tests/save_load_soak_tests.cpp.
inline std::string saveMastery(const std::array<TechniqueMastery,12>& party) {
 std::string out="RTMASTERY 2\n";
 for(const auto& m:party) {
  for(int i=0;i<13;i++) { if(i) out+=' '; out+=std::to_string(std::clamp(m.xp[static_cast<std::size_t>(i)],0,kMasteryMaxXp)); }
  out+='\n';
 }
 return out;
}
inline bool loadMastery(const std::string& text,std::array<TechniqueMastery,12>& out) {
 if(text.rfind("RTMASTERY 1\n",0)!=0 && text.rfind("RTMASTERY 2\n",0)!=0) return false;
 const int lineCount=text.rfind("RTMASTERY 2\n",0)==0?12:4;
 std::array<TechniqueMastery,12> parsed{};
 std::size_t pos=std::string("RTMASTERY 2\n").size(); // both headers are 12 bytes
 for(int p=0;p<lineCount;p++) {
  for(int i=0;i<13;i++) {
   if(pos>=text.size()) return false;
   std::size_t end=text.find_first_of(" \n",pos);
   if(end==std::string::npos) return false;
   const std::string tok=text.substr(pos,end-pos);
   if(tok.empty()) return false;
   int v=0;
   try { std::size_t used=0; v=std::stoi(tok,&used); if(used!=tok.size()) return false; }
   catch(...) { return false; }
   if(v<0 || v>kMasteryMaxXp) return false;
   parsed[static_cast<std::size_t>(p)].xp[static_cast<std::size_t>(i)]=v;
   pos=end+1;
  }
 }
 // Canonicality: the whole text must be exactly the writer's output for
 // the parsed value (v2), or the exact legacy v1 rendering of its first
 // four lines. Anything else was not written by saveMastery.
 if(lineCount==12) {
  if(saveMastery(parsed)!=text) return false;
 } else {
  std::string canonical="RTMASTERY 1\n";
  for(int p=0;p<4;p++) {
   for(int i=0;i<13;i++) { if(i) canonical+=' '; canonical+=std::to_string(parsed[static_cast<std::size_t>(p)].xp[static_cast<std::size_t>(i)]); }
   canonical+='\n';
  }
  if(canonical!=text) return false;
 }
 out=parsed;
 return true;
}
inline bool validMastery(const TechniqueMastery& m) {
 for(int v:m.xp) if(v<0 || v>kMasteryMaxXp) return false;
 return true;
}
}
