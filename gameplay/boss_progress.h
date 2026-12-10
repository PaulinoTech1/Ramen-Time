// Boss progression state: persistent per-boss records (RTBOSS 1) and the
// Domain charge state (RTDOMAIN 1). The Fifteen Chickens / Susano
// Challenge expansion. Both records are versioned, hashed (mealHash),
// and transactional: load validates everything before touching the
// destination, so a malformed record is rejected without partially
// modifying valid in-memory state.
// DOMAIN EXPANSION: Limitless Ajitama. The lock was LIFTED by Boss on
// 2026-11-07 ("Lift the lock so you can continue to build"), so
// `unlockDomain` now succeeds (see domainUnlockOverride). The unlock
// itself is still gated to the Ramen Convergence (Susano M10): no story,
// quest, or seal step unlocks it. The 402-check narrative validation
// suite still asserts no Domain unlock from ordinary quests.
#pragma once
#include <array>
#include <cstdint>
#include <sstream>
#include <string>
#include "boss_registry.h"
#include "restaurant.h" // mealHash
namespace ramen {
// One boss's persistent record. bestPhase is the highest phase/stage
// reached (1-3 for the Golden Chicken, 1-5 for Susano, 1 otherwise).
// defeatCount/victoryCount are bounded counters (saturate at 100000).
struct BossRecord {
 bool discovered{}, encountered{}, defeated{}, restaurantLiberated{}, rewardClaimed{};
 int bestPhase{}, defeatCount{}, victoryCount{};
};
inline bool validBossRecord(const BossRecord& r) {
 if(r.bestPhase<0 || r.bestPhase>5) return false;
 if(r.defeatCount<0 || r.defeatCount>100000 || r.victoryCount<0 || r.victoryCount>100000) return false;
 // A defeated boss must have been encountered and reached at least phase 1.
 if(r.defeated && (!r.encountered || r.bestPhase<1)) return false;
 // A claimed reward requires a defeat.
 if(r.rewardClaimed && !r.defeated) return false;
 return true;
}
struct BossProgress {
 std::array<BossRecord,kBossCount> bosses{};
 // Susano-specific discovery/progression (the boss record above also holds
 // the Susano per-boss fields; these are the secret-gate fields).
 bool susanoDiscovered{}, susanoChallengeUnlocked{}, susanoDefeated{}, susanoRewardClaimed{};
 int susanoBestStage{}, susanoAttemptCount{};
 bool susanoDomainUsedThisAttempt{};
};
inline bool validBossProgress(const BossProgress& p) {
 for(const auto& r:p.bosses) if(!validBossRecord(r)) return false;
 if(p.susanoBestStage<0 || p.susanoBestStage>5) return false;
 if(p.susanoAttemptCount<0 || p.susanoAttemptCount>100000) return false;
 if(p.susanoDefeated && (!p.susanoDiscovered || !p.susanoChallengeUnlocked || p.susanoBestStage<5)) return false;
 if(p.susanoRewardClaimed && !p.susanoDefeated) return false;
 if(p.susanoDomainUsedThisAttempt && p.susanoAttemptCount<1) return false;
 return true;
}
// RTBOSS 1: one line per boss (19 lines), then one Susano line.
// Each boss line: discovered encountered defeated liberated claimed bestPhase defeatCount victoryCount (0/1 flags, then ints).
// Susano line: discovered unlocked defeated claimed bestStage attemptCount domainUsedThisAttempt.
inline std::string saveBossProgress(const BossProgress& p) {
 std::ostringstream s; s.imbue(std::locale::classic());
 for(const auto& r:p.bosses) s<<static_cast<int>(r.discovered)<<' '<<static_cast<int>(r.encountered)<<' '<<static_cast<int>(r.defeated)<<' '<<static_cast<int>(r.restaurantLiberated)<<' '<<static_cast<int>(r.rewardClaimed)<<' '<<r.bestPhase<<' '<<r.defeatCount<<' '<<r.victoryCount<<'\n';
 s<<static_cast<int>(p.susanoDiscovered)<<' '<<static_cast<int>(p.susanoChallengeUnlocked)<<' '<<static_cast<int>(p.susanoDefeated)<<' '<<static_cast<int>(p.susanoRewardClaimed)<<' '<<p.susanoBestStage<<' '<<p.susanoAttemptCount<<' '<<static_cast<int>(p.susanoDomainUsedThisAttempt);
 const auto payload=s.str(); return "RTBOSS 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadBossProgress(const std::string& text,BossProgress& destination) {
 if(text.size()>4096) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTBOSS" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 BossProgress p;
 for(auto& r:p.bosses) {
  int d{},e{},f{},l{},c{};
  if(!(s>>d>>e>>f>>l>>c>>r.bestPhase>>r.defeatCount>>r.victoryCount)) return false;
  if(d<0 || d>1 || e<0 || e>1 || f<0 || f>1 || l<0 || l>1 || c<0 || c>1) return false;
  r.discovered=d==1; r.encountered=e==1; r.defeated=f==1; r.restaurantLiberated=l==1; r.rewardClaimed=c==1;
 }
 int d{},u{},f{},c{},du{};
 if(!(s>>d>>u>>f>>c>>p.susanoBestStage>>p.susanoAttemptCount>>du)) return false;
 if(d<0 || d>1 || u<0 || u>1 || f<0 || f>1 || c<0 || c>1 || du<0 || du>1) return false;
 p.susanoDiscovered=d==1; p.susanoChallengeUnlocked=u==1; p.susanoDefeated=f==1; p.susanoRewardClaimed=c==1; p.susanoDomainUsedThisAttempt=du==1;
 s>>std::ws; if(!s.eof() || !validBossProgress(p)) return false;
 if(saveBossProgress(p)!=text) return false; // canonicality, like RTCLOCK
 destination=p; return true;
}
// How many of the fourteen regional seals are collected (defeated regional chickens).
inline int sealCount(const BossProgress& p) {
 int n=0;
 for(const auto& def:kBossDefs) if(std::string(def.tier)=="regional" && p.bosses[static_cast<std::size_t>(def.id)].defeated) ++n;
 return n;
}
inline bool allSealsCollected(const BossProgress& p) { return sealCount(p)==kSealCount; }
// ---- Domain charge state (RTDOMAIN 1) ----
// The world day is a durable in-game counter, NOT the device wall clock.
// It starts at 1 and advances only when the player rests at the counter
// (see restForNewDay). A charge cannot be duplicated, stacked, or restored
// by save/load, and it never recharges during an active boss encounter.
struct DomainState {
 bool domainUnlocked{}; // false until the domain show (first opening victory) or the Ramen Convergence unlocks it (M10); the lock itself was lifted 2026-11-07
 int worldDay{1};
 bool domainChargeAvailable{}; // true only when unlocked and unspent today
 int domainLastSpentDay{}; // 0 when no charge has ever been spent
 bool domainActivatedOnFinalGolden{}; // the secret-gate condition
};
inline bool validDomainState(const DomainState& d) {
 if(d.worldDay<1 || d.worldDay>100000) return false;
 if(d.domainLastSpentDay<0 || d.domainLastSpentDay>100000) return false;
 if(d.domainLastSpentDay>d.worldDay) return false;
 // A charge can only be available when unlocked, and only when today is
 // not the day it was spent (a spent charge stays spent until a new day).
 if(d.domainChargeAvailable && !d.domainUnlocked) return false;
 if(d.domainChargeAvailable && d.domainLastSpentDay==d.worldDay && d.domainLastSpentDay>0) return false;
 if(d.domainActivatedOnFinalGolden && !d.domainUnlocked) return false;
 return true;
}
// RTDOMAIN 1: unlocked worldDay chargeAvailable lastSpentDay activatedOnFinalGolden.
inline std::string saveDomainState(const DomainState& d) {
 std::ostringstream s; s.imbue(std::locale::classic());
 s<<static_cast<int>(d.domainUnlocked)<<' '<<d.worldDay<<' '<<static_cast<int>(d.domainChargeAvailable)<<' '<<d.domainLastSpentDay<<' '<<static_cast<int>(d.domainActivatedOnFinalGolden);
 const auto payload=s.str(); return "RTDOMAIN 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadDomainState(const std::string& text,DomainState& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTDOMAIN" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 DomainState d; int u{},a{},g{};
 if(!(s>>u>>d.worldDay>>a>>d.domainLastSpentDay>>g)) return false;
 if(u<0 || u>1 || a<0 || a>1 || g<0 || g>1) return false;
 d.domainUnlocked=u==1; d.domainChargeAvailable=a==1; d.domainActivatedOnFinalGolden=g==1;
 s>>std::ws; if(!s.eof() || !validDomainState(d)) return false;
 if(saveDomainState(d)!=text) return false; // canonicality, like RTCLOCK
 destination=d; return true;
}
// The Domain unlock gate. This is the ONLY place the lock is enforced.
// Boss lifted the lock on 2026-11-07 ("Lift the lock so you can
// continue to build"), so the override is true. Two call sites may
// grant the unlock: the domain show (first opening victory) and the
// Ramen Convergence (Susano M10); unlockDomain refuses duplicates, so
// whichever grants first wins and the other grants nothing. No other
// code path may set domainUnlocked, and neither an ordinary quest nor
// a seal step unlocks it.
inline bool domainUnlockOverride{true};
inline bool unlockDomain(DomainState& d) {
 if(!domainUnlockOverride) return false; // locked only if the override is ever revoked
 if(d.domainUnlocked) return false; // already unlocked; no duplicate grant
 // Boss depth 5: a corrupt spent-today record must not mint a
 // second charge for the same day, and an invalid world day
 // grants nothing. Refusal mutates nothing.
 if(d.worldDay<1 || d.worldDay>100000 || d.domainLastSpentDay<0 || d.domainLastSpentDay>d.worldDay) return false;
 if(d.domainLastSpentDay==d.worldDay && d.domainLastSpentDay>0) return false;
 d.domainUnlocked=true; d.domainChargeAvailable=true; // the first charge arrives with the unlock
 return true;
}
// Can the party use Limitless Ajitama right now? Requires the unlock and
// an unspent charge for today. The charge is party-wide (shared by all
// four players), so one use consumes it for everyone.
inline bool canUseDomain(const DomainState& d) { return validDomainState(d) && d.domainUnlocked && d.domainChargeAvailable; }
// Spend the party's daily Domain charge. Returns false when no charge is
// available (locked, already spent, or not unlocked). Spending is
// persistent: it is saved in RTDOMAIN, so save/load cannot restore it.
inline bool spendDomainCharge(DomainState& d) {
 if(!canUseDomain(d)) return false;
 d.domainChargeAvailable=false; d.domainLastSpentDay=d.worldDay;
 return true;
}
// Advance to the next world day (resting at the counter). Returns false
// when resting is not allowed: never during an active boss encounter, and
// never while a modal (shop, Bowl Builder, challenge, story) is open.
// A new day restores the Domain charge (one per day, never stacked: the
// flag is a bool, so at most one charge exists at any time).
inline bool restForNewDay(DomainState& d,bool atCounter,bool inBossEncounter,bool modalOpen) {
 if(!atCounter || inBossEncounter || modalOpen) return false;
 if(!validDomainState(d)) return false; // corrupt day grants no charge
 if(d.worldDay>=100000) return false;
 ++d.worldDay;
 if(d.domainUnlocked) d.domainChargeAvailable=true;
 return true;
}
// The secret-gate condition: the Domain was activated against the Golden
// Chicken in the final encounter (which consumed the charge). Call this
// only when the final Golden Chicken was defeated BY the Domain.
inline void recordDomainOnFinalGolden(DomainState& d) {
 // Boss depth 5: the secret-gate flag requires the unlock that
 // spent the charge; recording it locked produced an invalid state.
 if(d.domainUnlocked) d.domainActivatedOnFinalGolden=true;
}
} // namespace ramen
