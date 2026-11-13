#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "save_migration.h"
namespace ramen {
// Credit log (expansion Phase H): persistence for the applyCredit
// idempotency set, plus the deterministic event-id derivations.
//
// STORAGE. The applied credit ids live in the "profiles"
// SharedPreferences file under the key "creditApplied", holding an
// RTAPPLIED 1 record (the saveAppliedLog/loadAppliedLog codec,
// reused verbatim). No new record type: the magic already exists
// for the migration applied log, and the two logs are separate keys
// with separate id domains (migration event ids and credit event
// ids never mix). The credit log commits WITH the roster in one
// Editor batch (same prefs file), so a roster commit and its
// applied-ids commit are atomic together. Java persists it in
// persistProfiles and restores it in the onCreate sequence; the
// Bundle path carries it for rotation.
//
// BOUND. At most kMaxCreditLogIds ids are retained; recording
// beyond the bound evicts the oldest id. Replay protection covers
// the recent window; older events cannot re-fire because their
// ordinals advance monotonically (victory ordinals advance with
// victoryCount, act ordinals advance with the durable counters),
// so an evicted id is never regenerated. The bound keeps the
// record far under the 65536 JNI guard. The bound is enforced on
// record, never by silent truncation at save: a hand-built
// oversize log loads only if it parses and fits the guard.
//
// EVENT IDS. Two domain-separated derivations, both FNV-1a-64 over
// a canonical encoding, forced odd (0 stays reserved). The
// recipient profile id is part of BOTH derivations: the applied-ids
// set is global, not per-profile, so two profiles granted for the
// same victory must carry distinct ids or the second grant drops
// as AlreadyApplied. The ordinal makes replays dedup: a victory
// replayed after a campaign rollback regenerates the same ordinal
// (victoryCount is durable campaign state), and an act replayed
// after a roster rollback regenerates the same ordinal (the
// durable counter). Producers are inert when the campaign id is 0
// (no campaign identity, no credit): without it, two campaigns
// would derive colliding ids.
inline constexpr std::size_t kMaxCreditLogIds{2048};
struct CreditLog {
 std::vector<std::uint64_t> ids;
};
inline bool creditLogContains(const CreditLog& log,std::uint64_t id) {
 for(auto seen:log.ids) if(seen==id) return true;
 return false;
}
// Record an id, evicting the oldest entries past the bound.
// Duplicate ids are never recorded twice (the caller checks
// AlreadyApplied first; this is defense in depth).
inline void creditLogRecord(CreditLog& log,std::uint64_t id) {
 if(id==0) return;
 if(creditLogContains(log,id)) return;
 log.ids.push_back(id);
 while(log.ids.size()>kMaxCreditLogIds) log.ids.erase(log.ids.begin());
}
// Enforce the bound on a vector the caller filled directly
// (applyCredit pushes into the raw vector; Session routes every
// grant through grantCredit, which enforces after applying).
inline void creditLogEnforceBound(std::vector<std::uint64_t>& ids) {
 while(ids.size()>kMaxCreditLogIds) ids.erase(ids.begin());
}
inline std::string saveCreditLog(const CreditLog& log) { return saveAppliedLog(log.ids); }
inline bool loadCreditLog(const std::string& text,CreditLog& out) {
 std::vector<std::uint64_t> ids;
 if(!loadAppliedLog(text,ids)) return false;
 out.ids=ids; return true;
}
// Canonical u64 encoding for the derivations: decimal digits, no
// separators needed because the domain tag + fixed field order +
// single-byte separators keep the encoding unambiguous.
inline std::uint64_t creditEventHash(const std::string& domain,std::uint64_t a,std::uint64_t b,std::uint64_t c,std::uint64_t d) {
 return fnv1a64(domain+'\x1f'+std::to_string(a)+'\x1f'+std::to_string(b)+'\x1f'+std::to_string(c)+'\x1f'+std::to_string(d))|1ull;
}
// Victory grant id: one per (campaign, boss, victory ordinal,
// recipient profile). victoryCount is the boss's count AFTER the
// increment (durable campaign state).
inline std::uint64_t victoryCreditEventId(std::uint64_t campaignId,int bossId,int victoryCount,ProfileId profileId) {
 return creditEventHash("victory",campaignId,static_cast<std::uint64_t>(bossId),static_cast<std::uint64_t>(victoryCount),static_cast<std::uint64_t>(profileId));
}
// Act grant id: one per (campaign, recipient profile, kind,
// counter ordinal). ordinal is the profile's durable counter for
// that kind + 1 at grant time.
inline std::uint64_t actCreditEventId(std::uint64_t campaignId,ProfileId profileId,CreditKind kind,int ordinal) {
 return creditEventHash("act",campaignId,static_cast<std::uint64_t>(profileId),static_cast<std::uint64_t>(static_cast<int>(kind)),static_cast<std::uint64_t>(ordinal));
}
// Fresh-campaign id: FNV-1a-64 over a domain-separated nonce,
// forced odd/nonzero. Java supplies System.nanoTime() as the nonce
// when no campaign record exists at load. Uniqueness rests on the
// nonce (nanosecond time is unique per call on a device); the
// derivation is tested for nonzero + distinctness, never secrecy.
// Migrated campaigns do NOT use this: their id is the migration
// event id (Phase C rule).
inline std::uint64_t deriveFreshCampaignId(std::uint64_t nonce) {
 return fnv1a64("campaign\x1f"+std::to_string(nonce))|1ull;
}
}
