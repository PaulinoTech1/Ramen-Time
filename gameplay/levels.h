#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <locale>
#include <sstream>
#include <string>
#include "restaurant.h" // mealHash
namespace ramen {
// Culinary Power Progression: character leveling. One CharacterLevel per
// player; the party holds std::array<CharacterLevel,12>. Levels are earned by
// play (boss wins grant XP); a level grants exactly one discretionary
// attribute point. The opening Golden Chicken stays beatable at level 1 with
// no upgrades: progression makes later fights easier, never gates the first.
inline constexpr int kMaxLevel=50;
// Attribute ordinals are append-only: CharacterLevel records store them by
// position, so never reorder or remove one.
enum class Attribute { Vitality, Strength, Agility, Technique, Endurance, Precision, CulinaryMastery };
inline constexpr int kAttributeCount=7;
inline constexpr int kMaxAttribute=20;
struct CharacterLevel {
 int level{1};
 int xp{0};
 std::array<int,kAttributeCount> attributes{};
 int bossWins{};
 int repeatWins{};
};
// XP to go from `level` to `level`+1. Level 1->2 costs 100, 49->50 costs
// 4900; the total from level 1 to level 50 is 122500.
inline int xpForLevel(int level) {
 if(level<1) return 100;
 if(level>kMaxLevel) return 100*kMaxLevel;
 return 100*level;
}
// Adds XP and levels up while xp reaches the threshold. A repeat boss win
// (the same boss defeated again) grants half XP, integer-halved, minimum 1.
// Leftover XP carries across level-ups and is capped at 4900 once level 50
// is reached (the cost of the last level-up). Returns true only when the
// level increased. Never exceeds level 50. This does NOT touch bossWins /
// repeatWins: the caller records wins; this function only banks XP.
inline bool addXp(CharacterLevel& c,int amount,bool isRepeatBossWin) {
 if(amount<=0) return false;
 if(c.level<1) c.level=1;
 if(c.level>kMaxLevel) c.level=kMaxLevel;
 const int gained=isRepeatBossWin?std::max(1,amount/2):amount;
 c.xp+=gained;
 bool leveled=false;
 while(c.level<kMaxLevel && c.xp>=xpForLevel(c.level)) {
  c.xp-=xpForLevel(c.level);
  ++c.level;
  leveled=true;
 }
 if(c.level>=kMaxLevel && c.xp>xpForLevel(kMaxLevel-1)) c.xp=xpForLevel(kMaxLevel-1);
 return leveled;
}
// Discretionary points: 1 per level gained (level-1 total) minus points
// already allocated. Clamped at 0 for an out-of-range record.
inline int attributePoints(const CharacterLevel& c) {
 // Corrupt records clamp instead of overflowing: level into
 // 1..kMaxLevel, each attribute into 0..kMaxAttribute, so the
 // stated points never exceed what a valid record can hold.
 long long spent=0;
 for(int a:c.attributes) spent+=std::clamp(a,0,kMaxAttribute);
 const long long earned=std::clamp(c.level,1,kMaxLevel)-1;
 return static_cast<int>(std::max<long long>(0,earned-spent));
}
// True when a point is available and the attribute is below the cap of 20.
inline bool allocate(CharacterLevel& c,Attribute attribute) {
 const auto i=static_cast<std::size_t>(attribute);
 if(i>=static_cast<std::size_t>(kAttributeCount)) return false;
 // Never spend into a corrupt record: out-of-range level or any
 // attribute outside 0..kMaxAttribute refuses, mutating nothing.
 if(c.level<1 || c.level>kMaxLevel) return false;
 for(int a:c.attributes) if(a<0 || a>kMaxAttribute) return false;
 if(attributePoints(c)<=0 || c.attributes[i]>=kMaxAttribute) return false;
 ++c.attributes[i];
 return true;
}
// The highest threshold at or below the level. Level 1 is the floor.
inline const char* levelTitle(int level) {
 static constexpr std::array<std::pair<int,const char*>,8> kTitles{{
  {1,"Inexperienced ramen adventurer"},
  {5,"Beginning cook"},
  {10,"Competent ramen fighter"},
  {15,"Skilled culinary combatant"},
  {20,"Advanced chef"},
  {30,"Master of several techniques"},
  {40,"Exceptionally powerful ramen specialist"},
  {50,"Legendary ramen master"},
 }};
 const char* title=kTitles[0].second;
 for(const auto& t:kTitles) if(level>=t.first) title=t.second;
 return title;
}
inline bool validLevels(const std::array<CharacterLevel,12>& party) {
 for(const auto& c:party) {
  if(c.level<1 || c.level>kMaxLevel) return false;
  // At level 50 XP is capped at 4900 (the 49->50 threshold); below 50 XP
  // may reach the level-up threshold but never exceed it.
  const int xpCap=c.level>=kMaxLevel?xpForLevel(kMaxLevel-1):xpForLevel(c.level);
  if(c.xp<0 || c.xp>xpCap) return false;
  int spent=0;
  for(int a:c.attributes) { if(a<0 || a>kMaxAttribute) return false; spent+=a; }
  if(spent>c.level-1) return false;
  if(c.bossWins<0 || c.bossWins>100000 || c.repeatWins<0 || c.repeatWins>100000) return false;
 }
 return true;
}
// Save format RTLEVEL 2: magic + version + mealHash(payload) header line,
// v2 writes 12 player records; v1 payloads (4 records) still load, with slots
// 4-11 taking fresh defaults (level 1, zero XP).
// then one space-separated record per player (level xp attributes[7]
// bossWins repeatWins). Transactional load: a corrupt record is rejected
// without mutating the destination.
inline std::string saveLevels(const std::array<CharacterLevel,12>& party) {
 std::ostringstream s; s.imbue(std::locale::classic());
 for(const auto& c:party) {
  s<<c.level<<' '<<c.xp<<' ';
  for(int a:c.attributes) s<<a<<' ';
  s<<c.bossWins<<' '<<c.repeatWins<<' ';
 }
 const auto payload=s.str(); return "RTLEVEL 2 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadLevels(const std::string& text,std::array<CharacterLevel,12>& destination) {
 if(text.size()>2048) return false;
 const auto nl=text.find('\n'); if(nl==std::string::npos) return false;
 std::istringstream h(text.substr(0,nl)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTLEVEL" || (version!=1 && version!=2)) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(nl+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 std::array<CharacterLevel,12> party{};
 for(int i=0;i<(version==2?12:4);i++) { auto& c=party[static_cast<std::size_t>(i)];
  if(!(s>>c.level>>c.xp)) return false;
  for(auto& a:c.attributes) if(!(s>>a)) return false;
  if(!(s>>c.bossWins>>c.repeatWins)) return false;
 }
 s>>std::ws; if(!s.eof() || !validLevels(party)) return false;
 destination=party; return true;
}
}
