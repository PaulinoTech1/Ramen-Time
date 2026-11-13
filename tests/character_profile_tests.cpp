#include "gameplay/character_profiles.h"
#include <cstdlib>
#include <iostream>
namespace {
using namespace ramen;
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"character_profile assertion failed: "<<why<<'\n'; std::exit(1); } }
// Byte-exact string builder: avoids \x escapes (which swallow following
// hex digits) and keeps this file pure ASCII for the MSVC /W4 build.
std::string raw(std::initializer_list<unsigned int> bs) {
 std::string s;
 for(unsigned int b:bs) s+=static_cast<char>(static_cast<unsigned char>(b));
 return s;
}
bool sameLevel(const CharacterLevel& a,const CharacterLevel& b) {
 return a.level==b.level && a.xp==b.xp && a.attributes==b.attributes && a.bossWins==b.bossWins && a.repeatWins==b.repeatWins;
}
bool sameLoadout(const PlayerLoadout& a,const PlayerLoadout& b) {
 return a.bowl==b.bowl && a.ingredients==b.ingredients && a.techniques==b.techniques && a.ownedBowls==b.ownedBowls && a.ownedIngredients==b.ownedIngredients && a.ownedTechniques==b.ownedTechniques;
}
bool sameMastery(const TechniqueMastery& a,const TechniqueMastery& b) { return a.xp==b.xp; }
bool sameProfile(const CharacterProfile& a,const CharacterProfile& b) {
 return a.id==b.id && a.displayName==b.displayName && a.appearance.r==b.appearance.r && a.appearance.g==b.appearance.g && a.appearance.b==b.appearance.b && a.appearance.symbol==b.appearance.symbol && a.appearance.silhouette==b.appearance.silhouette && sameLevel(a.level,b.level) && sameLoadout(a.loadout,b.loadout) && sameMastery(a.mastery,b.mastery) && a.progress.achievements==b.progress.achievements && a.progress.campaignsCompleted==b.progress.campaignsCompleted && a.progress.bossCredits==b.progress.bossCredits && a.statistics.sessions==b.statistics.sessions && a.statistics.playTicks==b.statistics.playTicks && a.statistics.revives==b.statistics.revives && a.preferences.hapticsEnabled==b.preferences.hapticsEnabled && a.preferences.hapticIntensity==b.preferences.hapticIntensity && a.preferences.deadZone==b.preferences.deadZone;
}
bool sameBuild(const BuildModifiers& a,const BuildModifiers& b) {
 return a.maxHealth==b.maxHealth && a.eggDamagePercent==b.eggDamagePercent && a.walkPercent==b.walkPercent && a.dodgeCooldownPercent==b.dodgeCooldownPercent && a.chargePercent==b.chargePercent && a.stunPercent==b.stunPercent && a.bossDamagePercent==b.bossDamagePercent && a.eggSpeedPercent==b.eggSpeedPercent && a.synergyPercent==b.synergyPercent && a.pickupBonus==b.pickupBonus && a.healOnPickup==b.healOnPickup && a.ricochet==b.ricochet && a.pressureDouble==b.pressureDouble && a.garlicMark==b.garlicMark && a.chiliBurn==b.chiliBurn && a.dodgeCuresPoison==b.dodgeCuresPoison && a.chargeShield==b.chargeShield && a.chargeShieldPercent==b.chargeShieldPercent && a.tareReduction==b.tareReduction && a.miseEnPlace==b.miseEnPlace && a.equilibrium==b.equilibrium && a.wokHei==b.wokHei && a.masteryChargedDamage==b.masteryChargedDamage && a.masteryDodgeSpeed==b.masteryDodgeSpeed && a.masteryRicochetDamage==b.masteryRicochetDamage && a.masteryPickupCooldown==b.masteryPickupCooldown && a.masteryPoisonImmunity==b.masteryPoisonImmunity && a.techMask==b.techMask && a.darkTare==b.darkTare && a.smokedInferno==b.smokedInferno && a.spicyMiso==b.spicyMiso && a.thunderingShoyu==b.thunderingShoyu && a.midnightTonkotsu==b.midnightTonkotsu && a.grandEmulsion==b.grandEmulsion && a.heavyNoodle==b.heavyNoodle && a.heavyMiso==b.heavyMiso;
}
std::string payloadOf(const std::string& record) { return record.substr(record.find('\n')+1); }
std::string rehashed(const std::string& payload) { return "RTPROFILE 2 "+std::to_string(mealHash(payload))+"\n"+payload; }
// Replace one token on the first profile line (payload line index 1) and
// rebuild the record with a correct hash, so the rejection under test
// exercises field validation rather than the hash check. Token indices
// follow the RTPROFILE field order documented in character_profiles.h.
std::string withToken(const std::string& record,std::size_t tokenIndex,const std::string& value) {
 const std::string payload=payloadOf(record);
 const auto firstNl=payload.find('\n');
 const std::string head=payload.substr(0,firstNl+1);
 std::string rest=payload.substr(firstNl+1);
 const auto lineEnd=rest.find('\n');
 const std::string line=rest.substr(0,lineEnd);
 const std::string tail=rest.substr(lineEnd);
 std::istringstream in(line);
 std::vector<std::string> tokens;
 std::string tok;
 while(in>>tok) tokens.push_back(tok);
 tokens[tokenIndex]=value;
 std::string rebuilt;
 for(std::size_t i=0;i<tokens.size();i++) { if(i) rebuilt+=' '; rebuilt+=tokens[i]; }
 return rehashed(head+rebuilt+tail);
}
std::string withFirstLine(const std::string& record,const std::string& firstLine) {
 const std::string payload=payloadOf(record);
 const auto nl=payload.find('\n');
 return rehashed(firstLine+"\n"+payload.substr(nl+1));
}
// A rejected load must leave the destination untouched: the sentinel
// roster serializes identically before and after every rejection.
void expectReject(const std::string& text,const char* why) {
 CharacterRoster sentinel;
 ProfileId id{};
 require(createProfile(sentinel,0,"",id),"sentinel roster builds");
 const std::string before=saveRoster(sentinel);
 require(!loadRoster(text,sentinel),why);
 require(saveRoster(sentinel)==before,"rejected load leaves the destination untouched");
}
}
int main() {
 // The original four keep their exact identities and stats.
 require(validPlayerIdentities(),"original four identities still valid");
 require(std::string(playerName(0))=="June" && std::string(playerName(3))=="Sol","playerName unchanged");
 require(kCharacterTemplateCount==12,"twelve default templates");
 for(int i=0;i<4;i++) {
  const auto& t=kCharacterTemplates[static_cast<std::size_t>(i)];
  const auto& fixed=kPlayerIdentities[static_cast<std::size_t>(i)];
  require(std::string(t.name)==fixed.name && t.r==fixed.r && t.g==fixed.g && t.b==fixed.b && std::string(t.blurb)==fixed.blurb,"template matches the fixed identity exactly");
 }
 // PROVISIONAL NAME: template 4 is the spec's "Mara", renamed to "Noor"
 // because Mara collides with the NPC Mara the Kind Employee. This pin
 // exists so a rename is deliberate, not drift. Boss-renameable.
 require(std::string(kCharacterTemplates[4].name)=="Noor","template 5 carries the provisional name Noor");
 require(std::string(kCharacterTemplates[4].blurb)=="the late-night ramen courier, lantern lit","provisional template keeps the courier description");
 for(int i=0;i<12;i++) {
  const auto& t=kCharacterTemplates[static_cast<std::size_t>(i)];
  require(t.name && *t.name && t.blurb && *t.blurb,"every template has a name and a description");
  require(validDisplayName(t.name),"every template default name passes validation");
  require(t.symbol>=0 && t.symbol<static_cast<int>(kProfileSymbols.size()),"template symbol in range");
  require(t.silhouette>=0 && t.silhouette<kSilhouetteVariantCount,"template silhouette in range");
  require(std::string(t.name)!="Mara","no template is named Mara");
  for(int j=i+1;j<12;j++) {
   const auto& o=kCharacterTemplates[static_cast<std::size_t>(j)];
   require(std::string(t.name)!=o.name,"no two templates share a name");
   require(t.r!=o.r || t.g!=o.g || t.b!=o.b,"no two templates share a color");
   require(t.symbol!=o.symbol,"no two templates share a symbol");
  }
 }
 // No template name collides with an established NPC or chat name
 // (audit sources: worcester_npcs.h, conversations.h kChatNames,
 // area_dialogue_more.h). Hardcoded pins with cited sources; the audit
 // that produced this list is documented in docs/character-profiles.md.
 static constexpr const char* kNpcPins[]={"Mara","Mira","Eli","Tess","Bram","Mabel","Okafor","Silas","Geno","Dev","Vance","Priya","Ana","Ben","Della","Ilya","Anselm","Willa","Hana"};
 for(int i=0;i<12;i++) for(const char* npc:kNpcPins) require(std::string(kCharacterTemplates[static_cast<std::size_t>(i)].name)!=npc,"template name does not collide with an NPC name");
 // Template parity: identical baseline, no superiority either way.
 CharacterProfile baseline;
 require(makeTemplateProfile(0,1ull,"",baseline),"template 0 builds");
 const BuildModifiers baselineBuild=computePlayerBuild(baseline.level,baseline.loadout,&baseline.mastery);
 for(int i=0;i<12;i++) {
  CharacterProfile p;
  require(makeTemplateProfile(i,static_cast<ProfileId>(i+1),"",p),"every template builds");
  require(p.level.level==1 && p.level.xp==0 && p.level.bossWins==0 && p.level.repeatWins==0,"template starts at level 1 with no wins");
  require(sameLevel(p.level,baseline.level),"template level matches the baseline exactly");
  require(sameLoadout(p.loadout,startingLoadout()),"template loadout is the starting loadout");
  require(sameLoadout(p.loadout,baseline.loadout),"template loadout matches the baseline exactly");
  require(sameMastery(p.mastery,baseline.mastery),"template mastery matches the baseline exactly");
  require(validProfile(p),"fresh template profile is valid");
  require(sameBuild(computePlayerBuild(p.level,p.loadout,&p.mastery),baselineBuild),"template combat build matches the baseline exactly");
 }
 // makeTemplateProfile rejects bad input without producing a profile.
 {
  CharacterProfile p;
  require(!makeTemplateProfile(-1,1ull,"",p),"negative template index rejected");
  require(!makeTemplateProfile(12,1ull,"",p),"template index 12 rejected");
  require(!makeTemplateProfile(0,0ull,"",p),"invalid profile id rejected");
  require(!makeTemplateProfile(0,1ull,"Bad\nName",p),"invalid override name rejected");
  require(makeTemplateProfile(0,1ull,"Custom Name",p) && p.displayName=="Custom Name","valid override name is used");
  require(makeTemplateProfile(0,1ull,"",p) && p.displayName=="June","empty override falls back to the template name");
 }
 // Name validation: the documented policy, pinned case by case.
 require(validDisplayName("June"),"plain name valid");
 require(validDisplayName("A"),"single character valid");
 require(validDisplayName("Mary Jane"),"interior space valid");
 require(validDisplayName("O'Brien"),"apostrophe valid");
 require(validDisplayName("Mary-Jane"),"hyphen valid");
 require(validDisplayName(std::string(20,'x')),"20 ASCII code points valid");
 require(validDisplayName(raw({0xC3,0xA9})),"2-byte code point valid");
 require(validDisplayName(raw({0xE3,0x83,0xA9,0xE3,0x83,0xBC,0xE3,0x83,0xA1,0xE3,0x83,0xB3})),"4 katakana code points valid");
 require(validDisplayName(raw({0xF0,0x9F,0x8D,0x9C})+"Fan"),"4-byte emoji plus ASCII valid");
 {
  std::string twenty;
  for(int i=0;i<20;i++) twenty+=raw({0xE3,0x83,0xA9});
  require(validDisplayName(twenty),"20 multibyte code points valid");
  std::string twentyFour;
  for(int i=0;i<20;i++) twentyFour+=raw({0xF0,0x9F,0x8D,0x9C});
  require(twentyFour.size()==80u && validDisplayName(twentyFour),"20 four-byte code points valid at the 80-byte bound");
  std::string twentyOne=twenty+raw({0xE3,0x83,0xA9});
  require(!validDisplayName(twentyOne),"21 code points rejected");
 }
 require(!validDisplayName(""),"empty name rejected");
 require(!validDisplayName(std::string(21,'x')),"21 ASCII code points rejected");
 require(!validDisplayName(" June"),"leading space rejected");
 require(!validDisplayName("June "),"trailing space rejected");
 require(!validDisplayName("   "),"all-spaces name rejected");
 require(!validDisplayName(raw({0x61,0x0A,0x62})),"newline rejected");
 require(!validDisplayName(raw({0x61,0x09,0x62})),"tab rejected");
 require(!validDisplayName(raw({0x61,0x01,0x62})),"C0 control rejected");
 require(!validDisplayName(raw({0x7F})),"DEL rejected");
 require(!validDisplayName(raw({0xC2,0x80})),"C1 control rejected");
 require(!validDisplayName(raw({0xFF})),"invalid UTF-8 byte rejected");
 require(!validDisplayName(raw({0xC3})),"truncated sequence rejected");
 require(!validDisplayName(raw({0xC0,0x80})),"overlong encoding rejected");
 require(!validDisplayName(raw({0xED,0xA0,0x80})),"surrogate encoding rejected");
 require(!validDisplayName(raw({0xF4,0x90,0x80,0x80})),"code point above U+10FFFF rejected");
 require(!validDisplayName(raw({0xE2,0x80,0xA8})),"U+2028 line separator rejected");
 require(!validDisplayName(raw({0xE2,0x80,0xA9})),"U+2029 paragraph separator rejected");
 require(!validDisplayName(raw({0xEF,0xBB,0xBF})),"U+FEFF byte-order mark rejected");
 // Blank-rendering names (G-030 M-1): a name must contain at least one
 // visible code point, and blank/format classes never count as visible.
 require(!validDisplayName(raw({0xE2,0x80,0x8B})),"U+200B-only name rejected");
 require(!validDisplayName(raw({0xC2,0xA0})),"NBSP-only name rejected");
 require(!validDisplayName(raw({0xE3,0x80,0x80})),"U+3000-only name rejected");
 require(!validDisplayName(raw({0xE2,0x80,0x83,0xE2,0x80,0x83,0xE2,0x80,0x83})),"em-space-only name rejected");
 require(!validDisplayName(raw({0xC2,0xAD})),"U+00AD-only name rejected");
 require(!validDisplayName(raw({0xCC,0x81})),"lone combining mark rejected");
 require(!validDisplayName(raw({0xCC,0x81,0xCC,0x81})),"combining-marks-only name rejected");
 require(!validDisplayName(raw({0xCD,0xAF})),"lone U+036F combining mark rejected");
 require(!validDisplayName(raw({0xEF,0xB8,0x8F})),"variation-selector-only name rejected");
 require(!validDisplayName(raw({0xEF,0xBF,0xBE})),"U+FFFE noncharacter rejected");
 require(!validDisplayName(raw({0xEF,0xBF,0xBD})),"U+FFFD replacement character rejected");
 require(!validDisplayName(raw({0xEF,0xB7,0x90})),"U+FDD0 noncharacter rejected");
 require(!validDisplayName(raw({0xF4,0x8F,0xBF,0xBE})),"plane-16 noncharacter rejected");
 require(!validDisplayName(raw({0xF3,0xA0,0x81,0x81})),"tag character rejected");
 require(!validDisplayName(raw({0xEE,0x80,0x80})),"private-use U+E000 rejected");
 require(!validDisplayName(raw({0xF3,0xB0,0x80,0x80})),"private-use plane 15 rejected");
 require(!validDisplayName(raw({0x61,0xE2,0x80,0x8B,0x62})),"interior U+200B rejected");
 require(!validDisplayName(raw({0x61,0xC2,0xAD,0x62})),"interior soft hyphen rejected");
 require(!validDisplayName("June"+raw({0xC2,0xA0})),"trailing NBSP rejected");
 require(!validDisplayName(raw({0xC2,0xA0})+"June"),"leading NBSP rejected");
 require(!validDisplayName("June"+raw({0xE3,0x80,0x80})),"trailing ideographic space rejected");
 // Generated UCD table (G-035 M-H1): the curated combining-mark table
 // let render-blank code points through. The non-visible set is now
 // generated from UCD 15.0.0 (Default_Ignorable + Mn/Me/Cf/Zs +
 // fillers + U+2800); every point Grok demonstrated is pinned here.
 require(std::string(kNamePolicyUnicodeVersion)=="15.0.0","name policy table generated from UCD 15.0.0");
 require(isNonVisibleCodePoint(0x3164) && isNonVisibleCodePoint(0x115F) && isNonVisibleCodePoint(0x2800),"fillers and braille blank classify non-visible");
 require(isNonVisibleCodePoint(0x00AD) && isNonVisibleCodePoint(0x180F),"U+00AD and U+180F classify non-visible (L-G1: members of the Default_Ignorable literal)");
 require(isNonVisibleCodePoint(0x180E) && isNonVisibleCodePoint(0x200C) && isNonVisibleCodePoint(0x200D) && isNonVisibleCodePoint(0x034F),"joiners and vowel separator classify non-visible");
 require(!isNonVisibleCodePoint(0x093E) && !isNonVisibleCodePoint(0x1F3FB) && !isNonVisibleCodePoint(0xFFFC),"spacing marks and emoji modifiers classify visible");
 require(!isNonVisibleCodePoint(0x0378),"unassigned code point counts as visible (A-H6, tofu)");
 require(isTrailingMark(0x0301) && isTrailingMark(0x093E) && isTrailingMark(0xFE0F),"combining marks and variation selectors are trailing marks");
 require(!isTrailingMark(0x200D) && !isTrailingMark(0x3164),"joiners and fillers are not trailing marks");
 require(!validDisplayName(raw({0xE3,0x85,0xA4})),"U+3164 Hangul filler sole name rejected");
 require(!validDisplayName(raw({0xE1,0x85,0x9F})),"U+115F choseong filler sole name rejected");
 require(!validDisplayName(raw({0xE2,0xA0,0x80})),"U+2800 braille blank sole name rejected");
 require(!validDisplayName(raw({0xE1,0xA0,0x8F})),"U+180F variation selector sole name rejected");
 require(!validDisplayName(raw({0xEF,0xBF,0xB0})),"U+FFF0 sole name rejected");
 require(!validDisplayName(raw({0xEF,0xBF,0xB8})),"U+FFF8 sole name rejected");
 require(!validDisplayName(raw({0xF0,0x9D,0x85,0xB3})),"U+1D173 sole name rejected");
 require(!validDisplayName(raw({0xF0,0x9D,0x85,0xBA})),"U+1D17A sole name rejected");
 require(!validDisplayName(raw({0xF0,0x9B,0xB2,0xA0})),"U+1BCA0 sole name rejected");
 require(!validDisplayName(raw({0xF0,0x9B,0xB2,0xA3})),"U+1BCA3 sole name rejected");
 require(!validDisplayName(raw({0xF3,0xA0,0x82,0x80})),"U+E0080 sole name rejected");
 require(!validDisplayName(raw({0xF3,0xA0,0x83,0xBF})),"U+E00FF sole name rejected");
 require(!validDisplayName(raw({0xF3,0xA0,0x87,0xB0})),"U+E01F0 sole name rejected");
 require(!validDisplayName(raw({0xF3,0xA0,0xBF,0xBF})),"U+E0FFF sole name rejected");
 require(!validDisplayName(raw({0xD8,0x80})),"U+0600 sole name rejected");
 require(!validDisplayName(raw({0xD8,0x85})),"U+0605 sole name rejected");
 require(!validDisplayName(raw({0xDB,0x9D})),"U+06DD sole name rejected");
 require(!validDisplayName(raw({0xDC,0x8F})),"U+070F sole name rejected");
 require(!validDisplayName(raw({0xE0,0xA2,0x90})),"U+0890 sole name rejected");
 require(!validDisplayName(raw({0xE0,0xA2,0x91})),"U+0891 sole name rejected");
 require(!validDisplayName(raw({0xE0,0xA3,0xA2})),"U+08E2 sole name rejected");
 require(!validDisplayName(raw({0xF0,0x91,0x82,0xBD})),"U+110BD sole name rejected");
 require(!validDisplayName(raw({0xF0,0x91,0x83,0x8D})),"U+110CD sole name rejected");
 require(!validDisplayName(raw({0xF0,0x93,0x90,0xB0})),"U+13430 sole name rejected");
 require(!validDisplayName(raw({0xF0,0x93,0x90,0xBF})),"U+1343F sole name rejected");
 require(!validDisplayName(raw({0xE0,0xB0,0xBC})),"U+0C3C combining mark sole name rejected");
 require(!validDisplayName(raw({0xEA,0xA3,0xA0})),"U+A8E0 combining mark sole name rejected");
 require(!validDisplayName(raw({0xF0,0x9E,0xA3,0x90})),"U+1E8D0 combining mark sole name rejected");
 require(!validDisplayName(raw({0xF0,0x91,0x8C,0x80})),"U+11300 combining mark sole name rejected");
 require(!validDisplayName(raw({0xF0,0x91,0x8C,0x81})),"U+11301 combining mark sole name rejected");
 require(!validDisplayName(raw({0xF0,0x9D,0x85,0xA7})),"U+1D167 combining mark sole name rejected");
 require(!validDisplayName(raw({0xF0,0x9D,0x85,0xA9})),"U+1D169 combining mark sole name rejected");
 {
  std::string twentyFillers;
  for(int i=0;i<20;i++) twentyFillers+=raw({0xE3,0x85,0xA4});
  require(!validDisplayName(twentyFillers),"20 fillers rejected");
 }
 // Edge rule (G-035 L-H2): no leading non-visible code point, and no
 // trailing non-visible code point unless it is a trailing mark (Mn/Mc)
 // other than U+034F. A trailing VS16 is allowed: it legitimately
 // follows a visible base (heart + VS16), so "A" + VS16 stays valid
 // even though it renders as plain "A".
 require(!validDisplayName("A"+raw({0xE3,0x85,0xA4})),"trailing Hangul filler rejected");
 require(!validDisplayName(raw({0xE3,0x85,0xA4})+"A"),"leading Hangul filler rejected");
 require(!validDisplayName("A"+raw({0xE1,0x85,0xA0})),"trailing U+1160 rejected");
 require(!validDisplayName("A"+raw({0xEF,0xBE,0xA0})),"trailing U+FFA0 rejected");
 require(!validDisplayName("A"+raw({0xE2,0x80,0x8D})),"trailing ZWJ rejected");
 require(!validDisplayName(raw({0xE2,0x80,0x8D})+"A"),"leading ZWJ rejected");
 require(!validDisplayName("A"+raw({0xE2,0x80,0x8C})),"trailing ZWNJ rejected");
 require(!validDisplayName("A"+raw({0xE1,0xA0,0x8E})),"trailing U+180E rejected");
 require(!validDisplayName("A"+raw({0xCD,0x8F})),"trailing U+034F rejected");
 require(!validDisplayName("A"+raw({0xE2,0xA0,0x80})),"trailing braille blank rejected");
 require(!validDisplayName(raw({0xCC,0x81})+"A"),"leading combining mark rejected");
 require(validDisplayName("A"+raw({0xEF,0xB8,0x8F})),"trailing VS16 allowed");
 require(validDisplayName("A"+raw({0xCC,0x81})),"trailing combining mark allowed");
 require(validDisplayName("A"+raw({0xE0,0xA4,0xBE})),"trailing Mc vowel sign allowed");
 require(validDisplayName(raw({0xE0,0xA4,0xBE})+"A"),"leading Mc vowel sign allowed (Mc counts as visible)");
 require(validDisplayName(raw({0xCD,0xB8})),"unassigned U+0378 sole name accepted (A-H6, tofu)");
 // Bidi controls (G-030 M-2): rejected outright, so truncation can never
 // leave an override open.
 require(!validDisplayName(raw({0xE2,0x80,0xAE})+"June"),"U+202E override rejected");
 require(!validDisplayName(raw({0xE2,0x80,0xAA})+"June"),"U+202A embedding rejected");
 require(!validDisplayName(raw({0xE2,0x80,0xAC})+"June"),"U+202C pop formatting rejected");
 require(!validDisplayName(raw({0xE2,0x81,0xA6})+"x"),"U+2066 isolate rejected");
 require(!validDisplayName(raw({0xE2,0x81,0xA9})+"x"),"U+2069 pop isolate rejected");
 require(!validDisplayName(raw({0xE2,0x80,0x8E})+"June"),"U+200E mark rejected");
 require(!validDisplayName(raw({0xE2,0x80,0x8F})+"June"),"U+200F mark rejected");
 require(!validDisplayName(raw({0xD8,0x9C})+"June"),"U+061C mark rejected");
 require(!validDisplayName(raw({0xE2,0x81,0xA0})+"June"),"U+2060 word joiner rejected");
 // The policy must not over-reject legitimate Unicode names.
 require(validDisplayName(raw({0x65,0xCC,0x81})),"base letter plus combining mark valid");
 require(validDisplayName("Mary"+raw({0xC2,0xA0})+"Jane"),"interior NBSP valid");
 require(validDisplayName(raw({0xF0,0x9F,0x91,0xA8,0xE2,0x80,0x8D,0xF0,0x9F,0x91,0xA9})),"ZWJ emoji sequence valid");
 require(validDisplayName(raw({0xE2,0x9D,0xA4,0xEF,0xB8,0x8F})),"heart plus variation selector valid");
 {
  CharacterRoster roster;
  ProfileId blankId{};
  require(!createProfile(roster,0,raw({0xC2,0xA0}),blankId),"NBSP-only name create fails");
  require(roster.profiles.empty() && roster.nextId==1ull,"failed blank-name create leaves the roster untouched");
 }
 {
  CharacterRoster roster;
  ProfileId fillerId{};
  require(!createProfile(roster,0,raw({0xE3,0x85,0xA4}),fillerId),"Hangul-filler-only name create fails");
  require(roster.profiles.empty() && roster.nextId==1ull,"failed filler-name create leaves the roster untouched");
 }
 require(utf8CodePointCount("June")==4,"ASCII code point count");
 require(utf8CodePointCount(raw({0xE3,0x83,0xA9,0xE3,0x83,0xBC}))==2,"multibyte code point count");
 require(utf8CodePointCount(raw({0xFF}))==-1,"invalid UTF-8 count fails");
 require(truncateDisplayName("June",12)=="June","short name untruncated");
 require(truncateDisplayName("ABCDEFGHIJKLM",12)=="ABCDEFGHIJKL...","13 code points truncate to 12 plus ellipsis");
 require(truncateDisplayName(std::string(20,'x'),12)=="xxxxxxxxxxxx...","20 code points truncate to 12 plus ellipsis");
 {
  std::string fifteen;
  for(int i=0;i<15;i++) fifteen+=raw({0xE3,0x83,0xA9});
  const std::string cut=truncateDisplayName(fifteen,12);
  require(utf8CodePointCount(cut)==15 && validDisplayName(cut),"multibyte truncation never splits a sequence");
 }
 require(truncateDisplayName("Bad\nName",12).empty(),"truncation fails closed on an invalid name");
 require(truncateDisplayName("June",0).empty(),"truncation with no room returns empty");
 // Truncation of a valid name can never leave a bidi override open: valid
 // names contain no bidi controls, and truncation fails closed on the
 // invalid ones.
 require(truncateDisplayName("ABCDEFGHIJKLMNOPQ",12)=="ABCDEFGHIJKL...","17-letter name truncates to 12 plus ellipsis");
 require(truncateDisplayName(raw({0xE2,0x80,0xAE})+"ABCDEFGHIJKLMNOP",12).empty(),"truncation fails closed on a bidi name");
 {
  const std::string names[]={"June","Mary Jane",raw({0xE3,0x83,0xA9,0xE3,0x83,0xBC,0xE3,0x83,0xA1,0xE3,0x83,0xB3})+"Fan",raw({0xF0,0x9F,0x8D,0x9C})+"Fan"};
  for(const auto& n:names) require(validDisplayName(truncateDisplayName(n,12)),"truncation of a valid name stays valid");
 }
 // First-12 visible rule (G-035 L-H3): a visible code point must appear
 // within the first 12 code points, so truncation can never produce a
 // label with no visible glyph. The leading rule already forces the
 // first code point visible, so these cases are rejected twice over;
 // the check is defense-in-depth for the truncation invariant.
 {
  std::string zwjLead;
  for(int i=0;i<12;i++) zwjLead+=raw({0xE2,0x80,0x8D});
  require(!validDisplayName(zwjLead+"A"),"12 ZWJ plus A rejected");
  std::string markLead;
  for(int i=0;i<12;i++) markLead+=raw({0xCC,0x81});
  require(!validDisplayName(markLead+"A"),"12 combining marks plus A rejected");
 }
 // Property pin: truncating any valid name leaves a visible glyph
 // before the ellipsis.
 {
  const std::string longNames[]={
   "ABCDEFGHIJKLMNOPQRST",
   std::string("A")+raw({0xCC,0x81,0xCC,0x81,0xCC,0x81,0xCC,0x81,0xCC,0x81,0xCC,0x81,0xCC,0x81,0xCC,0x81,0xCC,0x81,0xCC,0x81,0xCC,0x81})+"BCDEFGH",
   raw({0xF0,0x9F,0x91,0xA8,0xE2,0x80,0x8D,0xF0,0x9F,0x91,0xA9,0xE2,0x80,0x8D,0xF0,0x9F,0x91,0xA7,0xE2,0x80,0x8D,0xF0,0x9F,0x91,0xA7})+"FamilyNames",
  };
  for(const auto& n:longNames) {
   require(validDisplayName(n),"long property-test name is valid");
   const std::string cut=truncateDisplayName(n,12);
   require(!cut.empty(),"long name truncates to a label");
   const std::string prefix=cut.substr(0,cut.size()-3);
   bool prefixVisible=false; std::size_t pos=0;
   while(pos<prefix.size()) { std::size_t len=0; const int cp=utf8DecodeAt(prefix,pos,len); if(cp>=0 && !isNonVisibleCodePoint(cp)) prefixVisible=true; pos+=len; }
   require(prefixVisible,"truncated label keeps a visible glyph");
  }
 }
 // Hex name encoding: strict, round-tripping, bounded.
 require(hexEncodeName("June")=="4a756e65","hex encoding is lowercase and exact");
 {
  std::string decoded;
  require(hexDecodeName("4a756e65",decoded) && decoded=="June","hex decoding round-trips");
  require(!hexDecodeName("4a756e6",decoded),"odd-length hex rejected");
  require(!hexDecodeName("zz",decoded),"non-hex rejected");
  require(!hexDecodeName("",decoded),"empty hex rejected");
  require(!hexDecodeName(std::string(162,'a'),decoded),"overlong hex rejected");
 }
 // Strict unsigned parse (G-035 A-H4): the overflow guard must not
 // underflow when maxValue is smaller than the digit.
 {
  unsigned long long out=999;
  require(!parseStrictU64("9",5,out),"digit above a small max rejected");
  require(!parseStrictU64("6",5,out),"digit above a small max rejected (6)");
  require(!parseStrictU64("19",10,out),"two digits above a small max rejected");
  require(parseStrictU64("5",5,out) && out==5ull,"digit equal to the max accepted");
  require(parseStrictU64("10",10,out) && out==10ull,"value equal to the max accepted");
  require(parseStrictU64("0",5,out) && out==0ull,"zero accepted");
  require(!parseStrictU64("",5,out),"empty token rejected");
  require(!parseStrictU64("12a",100,out),"trailing letter rejected");
  require(!parseStrictU64(" 12",100,out),"leading space rejected");
 }
 // Roster operations.
 {
  CharacterRoster roster;
  require(validRoster(roster) && roster.nextId==1ull && roster.profiles.empty(),"empty roster is valid");
  ProfileId id0{},id1{};
  require(createProfile(roster,0,"",id0) && id0==1ull,"first profile gets id 1");
  require(roster.nextId==2ull,"next id advances");
  require(createProfile(roster,5,"June",id1) && id1==2ull,"duplicate display name allowed");
  require(findProfile(roster,1ull)!=nullptr && findProfile(roster,1ull)->displayName=="June","find by id returns the first June");
  require(findProfile(roster,2ull)!=nullptr && findProfile(roster,2ull)->appearance.symbol==5,"find by id distinguishes the duplicate name");
  require(findProfile(roster,99ull)==nullptr,"missing id not found");
  require(!createProfile(roster,0,"Bad\nName",id1),"invalid name create fails");
  require(roster.nextId==3ull && roster.profiles.size()==2u,"failed create leaves roster and next id untouched");
  require(!createProfile(roster,12,"",id1),"bad template create fails");
  require(renameProfile(roster,1ull,"Renamed"),"rename succeeds");
  require(findProfile(roster,1ull)->displayName=="Renamed","rename takes effect");
  require(!renameProfile(roster,1ull,""),"empty rename rejected");
  require(!renameProfile(roster,1ull,"Bad\nName"),"invalid rename rejected");
  require(findProfile(roster,1ull)->displayName=="Renamed","failed rename leaves the name untouched");
  require(!renameProfile(roster,99ull,"Ghost"),"rename of a missing id fails");
  require(!removeProfile(roster,1ull,false),"unconfirmed delete is a no-op");
  require(findProfile(roster,1ull)!=nullptr,"unconfirmed delete leaves the profile in place");
  require(!removeProfile(roster,99ull,true),"delete of a missing id fails");
  require(removeProfile(roster,1ull,true),"confirmed delete succeeds");
  require(findProfile(roster,1ull)==nullptr,"deleted profile is gone");
  ProfileId id2{};
  require(createProfile(roster,3,"",id2) && id2==3ull,"deleted ids are never reused");
  CharacterAppearance bad{2.f,0.f,0.f,0,0};
  require(!setProfileAppearance(roster,2ull,bad),"out-of-range color rejected");
  bad={0.f,0.f,0.f,12,0};
  require(!setProfileAppearance(roster,2ull,bad),"out-of-range symbol rejected");
  bad={0.f,0.f,0.f,0,4};
  require(!setProfileAppearance(roster,2ull,bad),"out-of-range silhouette rejected");
  bad={std::numeric_limits<float>::quiet_NaN(),0.f,0.f,0,0};
  require(!setProfileAppearance(roster,2ull,bad),"NaN color rejected");
  require(!setProfileAppearance(roster,99ull,CharacterAppearance{}),"appearance change for a missing id fails");
  const CharacterAppearance good{.1f,.2f,.3f,6,2};
  require(setProfileAppearance(roster,2ull,good) && findProfile(roster,2ull)->appearance.symbol==6,"valid appearance change applies");
  require(validRoster(roster),"roster stays valid through operations");
 }
 // Rename never resets progression.
 {
  CharacterRoster roster;
  ProfileId id{};
  require(createProfile(roster,0,"",id),"rename test profile builds");
  CharacterProfile* p=findProfile(roster,id);
  p->level.level=14; p->level.xp=300; p->level.attributes={{2,1,0,0,0,0,0}}; p->level.bossWins=5; p->level.repeatWins=2;
  p->mastery.xp[0]=70;
  p->progress.achievements=5u; p->progress.campaignsCompleted=2; p->progress.bossCredits=3u;
  p->statistics.sessions=9; p->statistics.playTicks=12345; p->statistics.revives=4;
  p->preferences.hapticsEnabled=false; p->preferences.hapticIntensity=.5f; p->preferences.deadZone=.3f;
  require(validProfile(*p),"progressed profile is valid");
  const CharacterProfile before=*p;
  require(renameProfile(roster,id,"New Name"),"rename of a progressed profile succeeds");
  const CharacterProfile& after=*findProfile(roster,id);
  require(after.displayName=="New Name" && after.id==before.id,"rename changes only the name and keeps the id");
  require(sameLevel(after.level,before.level) && sameLoadout(after.loadout,before.loadout) && sameMastery(after.mastery,before.mastery),"rename preserves level, loadout, and mastery");
  require(after.progress.achievements==before.progress.achievements && after.progress.campaignsCompleted==before.progress.campaignsCompleted && after.progress.bossCredits==before.progress.bossCredits,"rename preserves personal progress");
  require(after.statistics.sessions==before.statistics.sessions && after.statistics.playTicks==before.statistics.playTicks && after.statistics.revives==before.statistics.revives,"rename preserves statistics");
  require(after.preferences.hapticsEnabled==before.preferences.hapticsEnabled && after.preferences.hapticIntensity==before.preferences.hapticIntensity && after.preferences.deadZone==before.preferences.deadZone,"rename preserves preferences");
 }
 // Roster capacity: 32 profiles, then the 33rd is refused.
 {
  CharacterRoster roster;
  ProfileId id{};
  for(int i=0;i<32;i++) require(createProfile(roster,i%12,"",id),"roster fills to 32");
  require(roster.nextId==33ull,"next id is 33 after 32 creates");
  require(!createProfile(roster,0,"",id),"33rd profile refused");
  require(roster.nextId==33ull && roster.profiles.size()==32u,"refused create leaves roster and next id untouched");
  require(validRoster(roster),"full roster is valid");
  require(removeProfile(roster,1ull,true) && createProfile(roster,0,"",id) && id==33ull,"room freed by a delete takes the next id, never a reused one");
 }
 // Serialization round-trips: canonical save equality plus field equality.
 {
  CharacterRoster empty;
  require(loadRoster(saveRoster(empty),empty) && empty.profiles.empty() && empty.nextId==1ull,"empty roster round-trips");
  CharacterRoster roster;
  ProfileId id{};
  for(int i=0;i<12;i++) require(createProfile(roster,i,"",id),"twelve-template roster builds");
  require(createProfile(roster,0,"June",id),"duplicate name joins the roster");
  require(createProfile(roster,6,raw({0xE3,0x83,0xA9,0xE3,0x83,0xBC,0xE3,0x83,0xA1,0xE3,0x83,0xB3}),id),"Unicode name joins the roster");
  CharacterProfile* p=findProfile(roster,1ull);
  p->level.level=14; p->level.xp=300; p->level.attributes={{2,1,0,0,0,0,0}}; p->level.bossWins=5;
  p->mastery.xp[0]=70; p->progress.achievements=5u; p->progress.bossCredits=3u;
  p->statistics.sessions=9; p->statistics.playTicks=12345; p->statistics.revives=4;
  p->preferences.hapticsEnabled=false; p->preferences.hapticIntensity=.5f; p->preferences.deadZone=.3f;
  require(validRoster(roster),"progressed roster is valid");
  const std::string saved=saveRoster(roster);
  require(saved.rfind("RTPROFILE 2 ",0)==0,"record carries the RTPROFILE 2 magic");
  CharacterRoster loaded;
  require(loadRoster(saved,loaded),"roster loads");
  require(saveRoster(loaded)==saved,"save, load, save is canonical");
  require(loaded.nextId==roster.nextId && loaded.profiles.size()==roster.profiles.size(),"loaded roster size and next id match");
  for(std::size_t i=0;i<roster.profiles.size();i++) require(sameProfile(loaded.profiles[i],roster.profiles[i]),"loaded profile matches field for field");
  require(renameProfile(loaded,1ull,"Renamed") && loadRoster(saveRoster(loaded),loaded) && findProfile(loaded,1ull)->displayName=="Renamed","rename survives a round-trip");
 }
 // Denormal preferences (G-035 A-H5): subnormal floats must save, load,
 // and resave canonically on this toolchain (g++/libstdc++), matching
 // the MSVC behavior Grok verified. No clamping: this pins the
 // round-trip rather than forbidding the values.
 {
  CharacterRoster roster;
  ProfileId id{};
  require(createProfile(roster,0,"",id),"denormal probe roster builds");
  CharacterProfile& p=roster.profiles[0];
  p.preferences.hapticIntensity=1e-40f;
  p.preferences.deadZone=1e-40f;
  require(!std::isnormal(p.preferences.hapticIntensity) && !std::isnormal(p.preferences.deadZone),"probe values are really subnormal");
  require(validProfile(p),"subnormal preferences are valid");
  const std::string saved=saveRoster(roster);
  CharacterRoster loaded;
  require(loadRoster(saved,loaded),"subnormal roster loads");
  require(loaded.profiles[0].preferences.hapticIntensity==1e-40f && loaded.profiles[0].preferences.deadZone==1e-40f,"subnormal preferences survive bit-exact");
  require(saveRoster(loaded)==saved,"subnormal roster resaves canonically");
  CharacterRoster tiny;
  require(createProfile(tiny,0,"",id),"denorm_min probe roster builds");
  tiny.profiles[0].preferences.hapticIntensity=std::numeric_limits<float>::denorm_min();
  tiny.profiles[0].preferences.deadZone=std::numeric_limits<float>::min();
  const std::string tinySaved=saveRoster(tiny);
  CharacterRoster tinyLoaded;
  require(loadRoster(tinySaved,tinyLoaded) && saveRoster(tinyLoaded)==tinySaved,"smallest subnormal and smallest normal round-trip");
 }
 // nextId boundary (G-030 M-3): INT64_MAX loads, and creation stops one
 // id short of the bound so the roster stays loadable; a roster at the
 // bound still renames, deletes, and round-trips.
 {
  CharacterRoster roster;
  ProfileId id{};
  require(createProfile(roster,0,"",id),"boundary base roster builds");
  const std::string good=saveRoster(roster);
  CharacterRoster atMax;
  require(loadRoster(withFirstLine(good,"9223372036854775807 1"),atMax),"next id INT64_MAX loads");
  require(atMax.nextId==9223372036854775807ull && atMax.profiles.size()==1u,"loaded roster keeps the boundary next id");
  require(validRoster(atMax),"roster at the next id bound is valid");
  require(!createProfile(atMax,0,"",id),"create at the next id bound is refused, not bricked");
  require(validRoster(atMax) && saveRoster(atMax)==withFirstLine(good,"9223372036854775807 1"),"refused boundary create leaves a loadable roster");
  require(renameProfile(atMax,1ull,"Renamed"),"rename at the next id bound works");
  CharacterRoster belowMax;
  require(loadRoster(withFirstLine(good,"9223372036854775806 1"),belowMax),"next id INT64_MAX minus 1 loads");
  require(createProfile(belowMax,0,"",id) && id==9223372036854775806ull,"one last create succeeds below the bound");
  require(belowMax.nextId==9223372036854775807ull && validRoster(belowMax),"roster stays valid after the last create");
  require(!createProfile(belowMax,0,"",id),"create past the bound is refused");
  CharacterRoster direct;
  direct.nextId=18446744073709551615ull;
  require(!validRoster(direct),"direct UINT64_MAX next id is invalid");
  direct.nextId=9223372036854775807ull;
  require(validRoster(direct),"direct INT64_MAX next id is valid");
 }
 // Rejections: corrupt records fail without touching the destination.
 {
  CharacterRoster roster;
  ProfileId id{};
  require(createProfile(roster,0,"",id),"rejection base roster builds");
  const std::string good=saveRoster(roster);
  expectReject("","empty record rejected");
  expectReject("RTPROFILE 1","record without a newline rejected");
  expectReject("RTPROFILX 1 "+std::to_string(mealHash(payloadOf(good)))+"\n"+payloadOf(good),"bad magic rejected");
  expectReject("RTPROFILE 3 "+std::to_string(mealHash(payloadOf(good)))+"\n"+payloadOf(good),"bad version rejected");
  expectReject("RTPROFILE 2 0\n"+payloadOf(good),"bad hash rejected");
  expectReject(rehashed(payloadOf(good).substr(0,payloadOf(good).size()/2)),"truncated payload rejected");
  expectReject(withFirstLine(good,"2 2"),"count larger than the lines present rejected");
  expectReject(withFirstLine(good,"2 0"),"count smaller than the lines present rejected");
  expectReject(withFirstLine(good,"0 1"),"next id zero rejected");
  expectReject(withFirstLine(good,"1 1"),"next id not above every profile id rejected");
  expectReject(withFirstLine(good,"18446744073709551615 1"),"next id UINT64_MAX rejected");
  expectReject(withFirstLine(good,"-1 1"),"next id -1 rejected, never wrapped");
  expectReject(withFirstLine(good,"9223372036854775808 1"),"next id above INT64_MAX rejected");
  expectReject(withFirstLine(good,"+2 1"),"next id with a leading plus rejected");
  expectReject(withFirstLine(good,"02 1"),"next id with a leading zero rejected as non-canonical");
  expectReject(withFirstLine(good,"2 +1"),"count with a leading plus rejected");
  expectReject(withFirstLine(good,"2  1"),"double space in the first line rejected as non-canonical");
  expectReject(withFirstLine(good,"2 1 "),"trailing space in the first line rejected as non-canonical");
  expectReject("RTPROFILE  2 "+std::to_string(mealHash(payloadOf(good)))+"\n"+payloadOf(good),"double space in the header rejected as non-canonical");
  expectReject(withToken(good,0,"-1"),"profile id -1 rejected, never wrapped");
  expectReject(withToken(good,1,"4A756E65"),"uppercase name hex rejected as non-canonical");
  expectReject(withToken(good,7,"01"),"level with a leading zero rejected as non-canonical");
  expectReject(withToken(good,2,"0x1p-1"),"hex-float color spelling rejected as non-canonical");
  {
   std::string crlf;
   for(char c:payloadOf(good)) { if(c=='\n') crlf+="\r\n"; else crlf+=c; }
   expectReject(rehashed(crlf),"CRLF line endings rejected as non-canonical");
  }
  {
   CharacterRoster empty;
   const std::string emptySaved=saveRoster(empty);
   expectReject(withFirstLine(emptySaved,"18446744073709551615 0"),"empty roster with next id UINT64_MAX rejected");
   expectReject(withFirstLine(emptySaved,"-1 0"),"empty roster with next id -1 rejected");
  }
  expectReject(withToken(good,0,"0"),"profile id zero rejected");
  expectReject(withToken(good,1,"abc"),"odd-length name hex rejected");
  expectReject(withToken(good,1,"zz"),"non-hex name rejected");
  expectReject(withToken(good,1,std::string(162,'a')),"overlong name hex rejected");
  expectReject(withToken(good,1,"610162"),"name hex decoding to a control character rejected");
  expectReject(withToken(good,2,"nan"),"NaN color rejected");
  expectReject(withToken(good,2,"1.5"),"color above 1 rejected");
  expectReject(withToken(good,3,"-0.1"),"negative color rejected");
  expectReject(withToken(good,5,"12"),"symbol out of range rejected");
  expectReject(withToken(good,5,"-1"),"negative symbol rejected");
  expectReject(withToken(good,6,"4"),"silhouette out of range rejected");
  expectReject(withToken(good,7,"0"),"level zero rejected");
  expectReject(withToken(good,7,"51"),"level 51 rejected");
  expectReject(withToken(good,8,"101"),"XP above the level cap rejected");
  expectReject(withToken(good,9,"1"),"overspent attribute rejected");
  expectReject(withToken(good,18,"99"),"bowl index out of range rejected");
  expectReject(withToken(good,35,"151"),"mastery XP above 150 rejected");
  expectReject(withToken(good,48,"512"),"achievements mask out of range rejected");
  expectReject(withToken(good,49,"-1"),"negative campaigns completed rejected");
  expectReject(withToken(good,50,"524288"),"boss credits mask out of range rejected");
  expectReject(withToken(good,54,"100001"),"supports above the cap rejected");
  expectReject(withToken(good,55,"-1"),"negative guards rejected");
  expectReject(withToken(good,56,"2"),"haptics flag other than 0 or 1 rejected");
  expectReject(withToken(good,57,"1.5"),"haptic intensity above 1 rejected");
  expectReject(withToken(good,58,"0.6"),"dead zone above 0.5 rejected");
  expectReject(rehashed(payloadOf(good)+"xyz"),"trailing garbage rejected");
  expectReject(std::string(65537,'x'),"oversized record rejected");
  // Duplicate ids across two profile lines.
  {
   CharacterRoster two;
   require(createProfile(two,0,"",id) && createProfile(two,1,"",id),"two-profile roster builds");
   const std::string twoSaved=saveRoster(two);
   const std::string payload=payloadOf(twoSaved);
   const auto firstNl=payload.find('\n');
   const std::string head=payload.substr(0,firstNl+1);
   std::string rest=payload.substr(firstNl+1);
   const auto lineEnd=rest.find('\n');
   const std::string line0=rest.substr(0,lineEnd);
   const std::string dup=head+line0+"\n"+line0+"\n";
   expectReject(rehashed(dup),"duplicate profile ids rejected");
  }
  // An equipped-but-unowned ingredient fails loadout validation.
  {
   CharacterRoster one;
   require(createProfile(one,0,"",id),"loadout rejection roster builds");
   const CharacterProfile& prof=one.profiles[0];
   int unowned=-1;
   for(int i=0;i<static_cast<int>(kIngredients.size());i++) if((prof.loadout.ownedIngredients&(1u<<static_cast<unsigned>(i)))==0u) { unowned=i; break; }
   require(unowned>=0,"an unowned ingredient exists for the test");
   expectReject(withToken(saveRoster(one),19,std::to_string(unowned)),"equipped but unowned ingredient rejected");
  }
 }
 // validSingleLevel agrees with validLevels on every battery case.
 {
  const auto agree=[](const CharacterLevel& c) {
   const std::array<CharacterLevel,12> party{{c,c,c,c}};
   return validSingleLevel(c)==validLevels(party);
  };
  CharacterLevel ok;
  require(agree(ok),"level 1 baseline agrees");
  CharacterLevel maxed;
  maxed.level=50; maxed.xp=4900; maxed.attributes={{20,20,9,0,0,0,0}}; maxed.bossWins=100000; maxed.repeatWins=100000;
  require(agree(maxed) && validSingleLevel(maxed),"level 50 cap case agrees and is valid");
  CharacterLevel bad;
  bad.level=0; require(agree(bad) && !validSingleLevel(bad),"level 0 agrees and is invalid");
  bad=CharacterLevel{}; bad.level=51; require(agree(bad) && !validSingleLevel(bad),"level 51 agrees and is invalid");
  bad=CharacterLevel{}; bad.xp=101; require(agree(bad) && !validSingleLevel(bad),"XP over cap agrees and is invalid");
  bad=maxed; bad.xp=4901; require(agree(bad) && !validSingleLevel(bad),"level 50 XP over cap agrees and is invalid");
  bad=CharacterLevel{}; bad.attributes[0]=21; require(agree(bad) && !validSingleLevel(bad),"attribute over cap agrees and is invalid");
  bad=CharacterLevel{}; bad.attributes[0]=-1; require(agree(bad) && !validSingleLevel(bad),"negative attribute agrees and is invalid");
  bad=CharacterLevel{}; bad.attributes[0]=1; require(agree(bad) && !validSingleLevel(bad),"overspent attribute agrees and is invalid");
  bad=CharacterLevel{}; bad.bossWins=-1; require(agree(bad) && !validSingleLevel(bad),"negative boss wins agrees and is invalid");
  bad=CharacterLevel{}; bad.bossWins=100001; require(agree(bad) && !validSingleLevel(bad),"boss wins over cap agrees and is invalid");
  bad=CharacterLevel{}; bad.repeatWins=-1; require(agree(bad) && !validSingleLevel(bad),"negative repeat wins agrees and is invalid");
 }
 // Existing saves are untouched by this phase: the party records
 // round-trip exactly as before (additive only, no behavior change).
 {
  std::array<CharacterLevel,12> levels{};
  levels[0].level=14; levels[0].xp=300; levels[0].attributes={{2,1,0,0,0,0,0}}; levels[0].bossWins=5;
  levels[1].level=50; levels[1].xp=4900; levels[1].attributes={{20,20,9,0,0,0,0}};
  std::array<CharacterLevel,12> levelsBack{};
  require(loadLevels(saveLevels(levels),levelsBack),"RTLEVEL round-trips");
  for(int i=0;i<4;i++) require(sameLevel(levels[static_cast<std::size_t>(i)],levelsBack[static_cast<std::size_t>(i)]),"RTLEVEL record unchanged");
  std::array<PlayerLoadout,12> loadouts{};
  for(auto& l:loadouts) l=startingLoadout();
  grantBowl(loadouts[0],"reinforced_street");
  std::array<PlayerLoadout,12> loadoutsBack{};
  require(loadLoadouts(saveLoadouts(loadouts),levels,loadoutsBack),"RTLOADOUT round-trips");
  for(int i=0;i<4;i++) require(sameLoadout(loadouts[static_cast<std::size_t>(i)],loadoutsBack[static_cast<std::size_t>(i)]),"RTLOADOUT record unchanged");
  std::array<TechniqueMastery,12> mastery{};
  mastery[0].xp[0]=70; mastery[2].xp[12]=150;
  std::array<TechniqueMastery,12> masteryBack{};
  require(loadMastery(saveMastery(mastery),masteryBack),"RTMASTERY round-trips");
  for(int i=0;i<4;i++) require(sameMastery(mastery[static_cast<std::size_t>(i)],masteryBack[static_cast<std::size_t>(i)]),"RTMASTERY record unchanged");
 }
 std::cout<<"character_profile checks="<<checks<<" PASS\n";
 return 0;
}
