#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <string>
#include <vector>
#include "levels.h"
#include "loadouts.h"
#include "mastery.h"
#include "players.h"
namespace ramen {
// Character profiles (expansion Phase B): persistent player identity,
// separate from controller slot, from session presence, and from the
// fixed four-player gameplay arrays. A profile is one human's character:
// a stable id, a customizable display name, an appearance, and personal
// progression (level, loadout, mastery, personal progress, statistics,
// preferences). Profiles are NEVER keyed by display name: two profiles
// may share a name, and a rename never resets progression. Names are
// never used as filenames or storage keys.
//
// Scope of this phase: the profile data model, the twelve default
// templates, name validation, the roster store, and the versioned
// RTPROFILE serialization. Deliberately NOT in this phase: character
// select UI (Phase F), migration of existing saves (Phase C),
// campaign/host ownership (Phase C/H), gameplay wiring of profiles to
// slots (Phase E), and any change to the 4-player simulation, the JNI
// packet, or any existing save record. This header is additive: no
// existing header is modified to support it, and the original four
// identities in players.h are untouched.
//
// Storage design (wired in Phase C with the save separation work): one
// SharedPreferences file named "profiles", one key named "roster",
// holding the Base64 of the RTPROFILE record, committed with the same
// commit() pattern GameActivity uses for the checkpoint records. A JNI
// saveProfiles/restoreProfiles pair, following the saveLevels/
// restoreQuests pattern, will move the record across the boundary. No
// cloud, no external database, no new permissions. Until Phase C wires
// it, the roster lives only in memory and in this serialization format,
// which is fully host-tested here.
using ProfileId = std::uint64_t;
inline constexpr ProfileId kInvalidProfileId{0};
inline constexpr int kMaxProfiles{32};
inline constexpr int kMaxDisplayNameCodePoints{20};
inline constexpr int kHudDisplayNameCodePoints{12};

// Display-name policy (enforced by validDisplayName, pinned by tests):
//  - Valid UTF-8, strictly decoded: no overlong encodings, no UTF-16
//    surrogates, no code points above U+10FFFF, no truncated sequences.
//  - 1 to 20 Unicode code points (counted as code points, not bytes).
//  - No C0/C1 control characters (below U+0020, U+007F to U+009F), no
//    U+2028/U+2029 line and paragraph separators (they would break the
//    line-based record and log formats), no U+FEFF byte-order mark.
//  - No leading or trailing ASCII space. Interior spaces and punctuation
//    are allowed; any other non-control code point is allowed, so
//    reasonable Unicode names work.
//  - Duplicate names are allowed: identity is the ProfileId, never the
//    name. Truncation for HUD display keeps the first 12 code points
//    and appends "..." (truncateDisplayName); it never splits a UTF-8
//    sequence and returns "" for an invalid name (fail closed).
inline int utf8DecodeAt(const std::string& text,std::size_t pos,std::size_t& length) {
 const auto first=static_cast<unsigned char>(text[pos]);
 if(first<0x80) { length=1; return static_cast<int>(first); }
 int code=0; std::size_t len=0;
 if(first>=0xC2 && first<=0xDF) { len=2; code=first&0x1F; }
 else if(first>=0xE0 && first<=0xEF) { len=3; code=first&0x0F; }
 else if(first>=0xF0 && first<=0xF4) { len=4; code=first&0x07; }
 else return -1;
 if(pos+len>text.size()) return -1;
 for(std::size_t k=1;k<len;k++) {
  const auto c=static_cast<unsigned char>(text[pos+k]);
  if(c<0x80 || c>0xBF) return -1;
  code=(code<<6)|(c&0x3F);
 }
 if(len==2 && code<0x80) return -1;
 if(len==3 && code<0x800) return -1;
 if(len==4 && code<0x10000) return -1;
 if(code>=0xD800 && code<=0xDFFF) return -1;
 if(code>0x10FFFF) return -1;
 length=len; return code;
}
inline int utf8CodePointCount(const std::string& text) {
 int count=0; std::size_t pos=0;
 while(pos<text.size()) { std::size_t len=0; if(utf8DecodeAt(text,pos,len)<0) return -1; pos+=len; ++count; }
 return count;
}
inline bool validDisplayName(const std::string& name) {
 if(name.empty() || name.size()>80u) return false;
 if(name.front()==' ' || name.back()==' ') return false;
 std::size_t pos=0; int count=0;
 while(pos<name.size()) {
  std::size_t len=0; const int cp=utf8DecodeAt(name,pos,len);
  if(cp<0) return false;
  if(cp<0x20 || (cp>=0x7F && cp<=0x9F) || cp==0x2028 || cp==0x2029 || cp==0xFEFF) return false;
  pos+=len; ++count;
 }
 return count>=1 && count<=kMaxDisplayNameCodePoints;
}
inline std::string truncateDisplayName(const std::string& name,int maxCodePoints) {
 if(!validDisplayName(name) || maxCodePoints<1) return "";
 std::size_t pos=0; int count=0;
 while(pos<name.size() && count<maxCodePoints) { std::size_t len=0; utf8DecodeAt(name,pos,len); pos+=len; ++count; }
 if(pos>=name.size()) return name;
 return name.substr(0,pos)+"...";
}
// Names travel through the record hex-encoded: display names may contain
// spaces and arbitrary Unicode, and the record format is space-separated
// tokens. Hex keeps parsing strict with no escaping rules. At most 20
// code points, at most 4 bytes each, so at most 160 hex characters.
inline std::string hexEncodeName(const std::string& bytes) {
 static constexpr char kHex[]="0123456789abcdef";
 std::string out; out.reserve(bytes.size()*2);
 for(unsigned char c:bytes) { out+=kHex[c>>4]; out+=kHex[c&0x0F]; }
 return out;
}
inline bool hexDecodeName(const std::string& hex,std::string& out) {
 if(hex.empty() || hex.size()%2u!=0u || hex.size()>160u) return false;
 auto nibble=[](char c)->int {
  if(c>='0' && c<='9') return c-'0';
  if(c>='a' && c<='f') return c-'a'+10;
  if(c>='A' && c<='F') return c-'A'+10;
  return -1;
 };
 std::string decoded; decoded.reserve(hex.size()/2);
 for(std::size_t i=0;i<hex.size();i+=2) {
  const int hi=nibble(hex[i]),lo=nibble(hex[i+1]);
  if(hi<0 || lo<0) return false;
  decoded+=static_cast<char>((hi<<4)|lo);
 }
 out=decoded; return true;
}
// Appearance: the renderer color (same convention as kPlayerIdentities),
// a symbol id into kProfileSymbols (never color alone: every template
// has a distinct symbol), and a silhouette variant (0 standard, 1 tall,
// 2 broad, 3 compact). Renderer consumption of symbol/silhouette lands
// in Phases F/I; this phase stores and validates them.
inline constexpr std::array<const char*,12> kProfileSymbols{{
 "bowl","moon","feather","star","lantern","wave","flame","leaf","sun","spoon","egg","chopsticks"
}};
inline constexpr int kSilhouetteVariantCount{4};
struct CharacterAppearance {
 float r{1.f},g{1.f},b{1.f};
 int symbol{0};
 int silhouette{0};
};
inline bool validAppearance(const CharacterAppearance& a) {
 if(!std::isfinite(a.r) || !std::isfinite(a.g) || !std::isfinite(a.b)) return false;
 if(a.r<0 || a.r>1 || a.g<0 || a.g>1 || a.b<0 || a.b>1) return false;
 if(a.symbol<0 || a.symbol>=static_cast<int>(kProfileSymbols.size())) return false;
 if(a.silhouette<0 || a.silhouette>=kSilhouetteVariantCount) return false;
 return true;
}
// Personal progress: what THIS character earned, regardless of which
// campaign they earned it in. achievements reuses the 9-bit space from
// quests.h (bits 0..8). bossCredits is a bit per BossId (19 bosses):
// personal credit for defeating a boss while participating, distinct
// from the campaign-owned RTBOSS world state. campaignsCompleted counts
// campaigns this profile finished (host or guest, per the Phase H
// credit policy; counting only, no policy is enforced here).
struct PersonalProgress {
 unsigned achievements{};
 int campaignsCompleted{};
 unsigned bossCredits{};
};
struct CharacterStatistics {
 int sessions{};
 int playTicks{};
 int revives{};
};
struct CharacterPreferences {
 bool hapticsEnabled{true};
 float hapticIntensity{1.f};
 float deadZone{.2f};
};
struct CharacterProfile {
 ProfileId id{kInvalidProfileId};
 std::string displayName;
 CharacterAppearance appearance;
 CharacterLevel level;
 PlayerLoadout loadout;
 TechniqueMastery mastery;
 PersonalProgress progress;
 CharacterStatistics statistics;
 CharacterPreferences preferences;
};
// Single-level validation mirroring the per-element rules of validLevels
// in levels.h (which validates a 4-party array). A test pins agreement
// between the two so they cannot drift silently.
inline bool validSingleLevel(const CharacterLevel& c) {
 if(c.level<1 || c.level>kMaxLevel) return false;
 const int xpCap=c.level>=kMaxLevel?xpForLevel(kMaxLevel-1):xpForLevel(c.level);
 if(c.xp<0 || c.xp>xpCap) return false;
 int spent=0;
 for(int a:c.attributes) { if(a<0 || a>kMaxAttribute) return false; spent+=a; }
 if(spent>c.level-1) return false;
 if(c.bossWins<0 || c.bossWins>100000 || c.repeatWins<0 || c.repeatWins>100000) return false;
 return true;
}
inline bool validProfile(const CharacterProfile& p) {
 if(p.id==kInvalidProfileId) return false;
 if(!validDisplayName(p.displayName)) return false;
 if(!validAppearance(p.appearance)) return false;
 if(!validSingleLevel(p.level)) return false;
 if(!validLoadout(p.level,p.loadout)) return false;
 if(!validMastery(p.mastery)) return false;
 if(p.progress.achievements>=512u || p.progress.campaignsCompleted<0 || p.progress.campaignsCompleted>100000 || p.progress.bossCredits>=(1u<<19)) return false;
 if(p.statistics.sessions<0 || p.statistics.sessions>100000 || p.statistics.playTicks<0 || p.statistics.playTicks>100000000 || p.statistics.revives<0 || p.statistics.revives>100000) return false;
 if(!std::isfinite(p.preferences.hapticIntensity) || p.preferences.hapticIntensity<0 || p.preferences.hapticIntensity>1) return false;
 if(!std::isfinite(p.preferences.deadZone) || p.preferences.deadZone<0 || p.preferences.deadZone>0.5f) return false;
 return true;
}
// Default templates. The first four MUST match kPlayerIdentities exactly
// (name, color, blurb): the original four keep their exact identities and
// stats. The eight new templates start from the same baseline as a fresh
// original: level 1, zero XP, starting loadout, zero mastery. No template
// is mechanically superior in either direction (pinned by parity tests).
// PROVISIONAL NAME: template 4 is the spec's "Mara, the late-night ramen
// courier", but "Mara" collides with the existing NPC Mara the Kind
// Employee (worcester_npcs.h) and MemorySubject::Mara, so the working
// name is "Noor" until Boss renames it. The test pins "Noor" so a rename
// is a deliberate change, not drift.
struct CharacterTemplate {
 const char* name;
 float r,g,b;
 const char* blurb;
 int symbol;
 int silhouette;
};
inline constexpr int kCharacterTemplateCount{12};
inline constexpr std::array<CharacterTemplate,kCharacterTemplateCount> kCharacterTemplates{{
 {"June",.2f,.68f,.95f,"the regular, first in every morning",0,0},
 {"Theo",1.f,.52f,.18f,"the night-shift cook's kid, here after close",1,1},
 {"Wren",.7f,.4f,.9f,"the student, debating ramen between classes",2,3},
 {"Sol",.3f,.82f,.5f,"the night owl, last bowl before 2:13 AM",3,0},
 {"Noor",.92f,.92f,.88f,"the late-night ramen courier, lantern lit",4,1},
 {"Pax",.05f,.55f,.55f,"the amateur broth engineer, always measuring",5,2},
 {"Ember",.9f,.15f,.2f,"the Worcester art-scene regular, first to the pop-up",6,3},
 {"Nori",.12f,.42f,.28f,"the skeptical culinary student, grading every bowl",7,0},
 {"Ciel",.62f,.86f,1.f,"the observant market wanderer, notebook in hand",8,1},
 {"Lou",.9f,.3f,.6f,"the enthusiastic ramen reviewer, five stars pending",9,2},
 {"Inez",.55f,.38f,.2f,"the quiet neighborhood regular, same stool daily",10,3},
 {"Reed",.6f,.9f,.25f,"the experimental home chef, broth as hypothesis",11,0},
}};
inline bool makeTemplateProfile(int templateIndex,ProfileId id,const std::string& displayName,CharacterProfile& out) {
 if(templateIndex<0 || templateIndex>=kCharacterTemplateCount || id==kInvalidProfileId) return false;
 const auto& t=kCharacterTemplates[static_cast<std::size_t>(templateIndex)];
 CharacterProfile p;
 p.id=id;
 p.displayName=displayName.empty()?std::string(t.name):displayName;
 if(!validDisplayName(p.displayName)) return false;
 p.appearance.r=t.r; p.appearance.g=t.g; p.appearance.b=t.b;
 p.appearance.symbol=t.symbol; p.appearance.silhouette=t.silhouette;
 p.level=CharacterLevel{};
 p.loadout=startingLoadout();
 p.mastery=TechniqueMastery{};
 p.progress=PersonalProgress{};
 p.statistics=CharacterStatistics{};
 p.preferences=CharacterPreferences{};
 out=p; return true;
}
// The roster: every stored profile plus the next id to assign. Ids are
// never reused: removeProfile does not rewind nextId, so a deleted id
// can never be mistaken for a new character.
struct CharacterRoster {
 std::vector<CharacterProfile> profiles;
 ProfileId nextId{1};
};
inline const CharacterProfile* findProfile(const CharacterRoster& roster,ProfileId id) {
 for(const auto& p:roster.profiles) if(p.id==id) return &p;
 return nullptr;
}
inline CharacterProfile* findProfile(CharacterRoster& roster,ProfileId id) {
 for(auto& p:roster.profiles) if(p.id==id) return &p;
 return nullptr;
}
inline bool validRoster(const CharacterRoster& roster) {
 if(roster.nextId==kInvalidProfileId) return false;
 if(roster.profiles.size()>static_cast<std::size_t>(kMaxProfiles)) return false;
 for(std::size_t i=0;i<roster.profiles.size();i++) {
  const auto& p=roster.profiles[i];
  if(p.id==kInvalidProfileId || p.id>=roster.nextId) return false;
  if(!validProfile(p)) return false;
  for(std::size_t j=i+1;j<roster.profiles.size();j++) if(roster.profiles[j].id==p.id) return false;
 }
 return true;
}
inline bool createProfile(CharacterRoster& roster,int templateIndex,const std::string& displayName,ProfileId& assignedId) {
 if(roster.profiles.size()>=static_cast<std::size_t>(kMaxProfiles)) return false;
 if(roster.nextId>=std::numeric_limits<ProfileId>::max()) return false;
 CharacterProfile p;
 if(!makeTemplateProfile(templateIndex,roster.nextId,displayName,p)) return false;
 assignedId=roster.nextId;
 ++roster.nextId;
 roster.profiles.push_back(p);
 return true;
}
inline bool renameProfile(CharacterRoster& roster,ProfileId id,const std::string& newName) {
 if(!validDisplayName(newName)) return false;
 for(auto& p:roster.profiles) if(p.id==id) { p.displayName=newName; return true; }
 return false;
}
// Deletion requires explicit confirmation: confirmed==false is a no-op
// that leaves the roster untouched. The confirmation UI lands in Phase F;
// this API enforces the rule so no caller can delete by accident.
inline bool removeProfile(CharacterRoster& roster,ProfileId id,bool confirmed) {
 if(!confirmed) return false;
 const auto it=std::find_if(roster.profiles.begin(),roster.profiles.end(),[id](const CharacterProfile& p){ return p.id==id; });
 if(it==roster.profiles.end()) return false;
 roster.profiles.erase(it);
 return true;
}
inline bool setProfileAppearance(CharacterRoster& roster,ProfileId id,const CharacterAppearance& appearance) {
 if(!validAppearance(appearance)) return false;
 for(auto& p:roster.profiles) if(p.id==id) { p.appearance=appearance; return true; }
 return false;
}
// Save format RTPROFILE 1: magic + version + mealHash(payload) header
// line, then one payload line per profile (space-separated tokens; the
// display name is hex-encoded, see hexEncodeName). Field order per
// profile: id, name hex, appearance (r g b symbol silhouette), level
// (level xp attributes[7] bossWins repeatWins), loadout (bowl,
// ingredients[8], techniques[5], ownedBowls, ownedIngredients,
// ownedTechniques), mastery xp[13], progress (achievements,
// campaignsCompleted, bossCredits), statistics (sessions, playTicks,
// revives), preferences (hapticsEnabled, hapticIntensity, deadZone).
// The first payload line is "<nextId> <profileCount>". Transactional
// load: a corrupt record is rejected without mutating the destination.
inline std::string saveRoster(const CharacterRoster& roster) {
 std::ostringstream s; s.imbue(std::locale::classic());
 s<<std::setprecision(std::numeric_limits<float>::max_digits10);
 s<<roster.nextId<<' '<<roster.profiles.size()<<'\n';
 for(const auto& p:roster.profiles) {
  s<<p.id<<' '<<hexEncodeName(p.displayName)<<' ';
  s<<p.appearance.r<<' '<<p.appearance.g<<' '<<p.appearance.b<<' '<<p.appearance.symbol<<' '<<p.appearance.silhouette<<' ';
  s<<p.level.level<<' '<<p.level.xp<<' ';
  for(int a:p.level.attributes) s<<a<<' ';
  s<<p.level.bossWins<<' '<<p.level.repeatWins<<' ';
  s<<p.loadout.bowl<<' ';
  for(int i:p.loadout.ingredients) s<<i<<' ';
  for(int t:p.loadout.techniques) s<<t<<' ';
  s<<p.loadout.ownedBowls<<' '<<p.loadout.ownedIngredients<<' '<<p.loadout.ownedTechniques<<' ';
  for(int x:p.mastery.xp) s<<x<<' ';
  s<<p.progress.achievements<<' '<<p.progress.campaignsCompleted<<' '<<p.progress.bossCredits<<' ';
  s<<p.statistics.sessions<<' '<<p.statistics.playTicks<<' '<<p.statistics.revives<<' ';
  s<<(p.preferences.hapticsEnabled?1:0)<<' '<<p.preferences.hapticIntensity<<' '<<p.preferences.deadZone<<'\n';
 }
 const auto payload=s.str(); return "RTPROFILE 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadRoster(const std::string& text,CharacterRoster& destination) {
 if(text.size()>65536u) return false;
 const auto nl=text.find('\n'); if(nl==std::string::npos) return false;
 std::istringstream h(text.substr(0,nl)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTPROFILE" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(nl+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 unsigned long long nextId{};
 unsigned count{};
 if(!(s>>nextId>>count)) return false;
 if(nextId==0ull || count>static_cast<unsigned>(kMaxProfiles)) return false;
 CharacterRoster candidate; candidate.nextId=static_cast<ProfileId>(nextId);
 for(unsigned n=0;n<count;n++) {
  CharacterProfile p; unsigned long long rawId{}; std::string nameHex;
  if(!(s>>rawId>>nameHex)) return false;
  p.id=static_cast<ProfileId>(rawId);
  if(!hexDecodeName(nameHex,p.displayName)) return false;
  if(!(s>>p.appearance.r>>p.appearance.g>>p.appearance.b>>p.appearance.symbol>>p.appearance.silhouette)) return false;
  if(!(s>>p.level.level>>p.level.xp)) return false;
  for(auto& a:p.level.attributes) if(!(s>>a)) return false;
  if(!(s>>p.level.bossWins>>p.level.repeatWins)) return false;
  if(!(s>>p.loadout.bowl)) return false;
  for(auto& i:p.loadout.ingredients) if(!(s>>i)) return false;
  for(auto& t:p.loadout.techniques) if(!(s>>t)) return false;
  if(!(s>>p.loadout.ownedBowls>>p.loadout.ownedIngredients>>p.loadout.ownedTechniques)) return false;
  for(auto& x:p.mastery.xp) if(!(s>>x)) return false;
  if(!(s>>p.progress.achievements>>p.progress.campaignsCompleted>>p.progress.bossCredits)) return false;
  if(!(s>>p.statistics.sessions>>p.statistics.playTicks>>p.statistics.revives)) return false;
  int haptics{};
  if(!(s>>haptics>>p.preferences.hapticIntensity>>p.preferences.deadZone)) return false;
  if(haptics!=0 && haptics!=1) return false;
  p.preferences.hapticsEnabled=haptics!=0;
  candidate.profiles.push_back(p);
 }
 s>>std::ws; if(!s.eof() || !validRoster(candidate)) return false;
 destination=candidate; return true;
}
}
