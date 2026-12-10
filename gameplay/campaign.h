// Seals campaign structure (Susano M7): the campaign layer over the boss
// registry (gameplay/boss_registry.h) and the progression records
// (gameplay/boss_progress.h). The fourteen regional seals are the
// campaign's spine: each defeated regional chicken grants one seal, and
// the seals gate the endgame in order -- the final Golden Chicken
// rematch, then the Ramen Convergence (M10, the only Domain unlock call
// site), then the Susano secret gate. Nothing here runs a fight or
// unlocks the Domain: these are pure predicates over BossProgress and
// DomainState, plus the world-day sync that keeps RTDOMAIN's worldDay
// following the WorldClock (the clock is the durable in-game day, never
// the device wall clock).
// The secret gate is a historical achievement, not a transient charge
// state: it opens once the party has spent their Domain charge defeating
// the final Golden Chicken (domainActivatedOnFinalGolden, which also
// records that a charge was spent), and resting to a new day does not
// close it.
#pragma once
#include "boss_progress.h"
#include "boss_registry.h"
#include "world_clock.h"
namespace ramen {
// --- Campaign milestones, derived from BossProgress + DomainState ---
struct CampaignMilestones {
 bool firstSeal{}; // at least 1 of the 14 seals
 bool halfSeals{}; // at least 7 of the 14 seals
 bool allSeals{}; // all 14 seals
 bool goldenRematchAvailable{}; // all seals: the final Golden Chicken rematch opens
 bool convergenceAvailable{}; // all seals + Golden defeated + Domain not yet unlocked
 bool susanoGateOpen{}; // 14 seals + Convergence + Domain used on the final Golden + charge spent
};
// The next regional chicken to challenge: the first undefeated regional
// in registry order (Kettle Warden first, Lantern Fowl last), or
// BossId::Count when all fourteen seals are collected.
inline BossId nextSealBoss(const BossProgress& p) {
 for(const auto& def:kBossDefs) {
  if(std::string(def.tier)!="regional") continue;
  if(!p.bosses[static_cast<std::size_t>(def.id)].defeated) return def.id;
 }
 return BossId::Count;
}
// The final Golden Chicken rematch opens once all fourteen seals are
// collected. The Golden Chicken's own record is not consulted here:
// the rematch is the fight that earns its defeat.
inline bool goldenRematchAvailable(const BossProgress& p) { return allSealsCollected(p); }
// The campaign milestone that opens the Ramen Convergence ritual (M10):
// all fourteen seals collected and the final Golden Chicken beaten.
// This predicate gates the ritual itself: since the R2 decision (Boss
// 2026-11-16) the Domain can also unlock at the first opening victory,
// the ritual stays runnable after an early unlock (its seventh bowl
// then completes without granting). It deliberately ignores the unlock
// state; convergenceAvailable below keeps the stricter meaning.
inline bool convergenceEarned(const BossProgress& p) {
 return allSealsCollected(p) && p.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].defeated;
}
// The Ramen Convergence (M10) is the path to the unlock while the
// Domain is still locked: the campaign is complete through the final
// Golden Chicken and the Domain is not yet unlocked. The objective
// derivation uses this predicate, so a player who unlocked early (the
// domain show) skips the Convergence phase and proceeds to spend the
// charge. The Convergence itself (M10) performs the unlock via
// unlockDomain when the Domain is still locked; this predicate only
// says the party has earned the right to attempt it for the unlock.
inline bool convergenceAvailable(const BossProgress& p,const DomainState& d) {
 return convergenceEarned(p) && !d.domainUnlocked;
}
// The Susano secret gate: fourteen seals, the Convergence done (the
// Domain unlocked), the Domain used on the final Golden Chicken, and the
// charge spent on that defeat. domainLastSpentDay>0 is the durable
// record that a charge was spent; the gate stays open after resting
// because the flag records the historical defeat, not today's charge.
inline bool susanoGateOpen(const BossProgress& p,const DomainState& d) {
 return allSealsCollected(p) && d.domainUnlocked && d.domainActivatedOnFinalGolden && d.domainLastSpentDay>0;
}
inline CampaignMilestones campaignMilestones(const BossProgress& p,const DomainState& d) {
 const int seals=sealCount(p);
 CampaignMilestones m;
 m.firstSeal=seals>=1;
 m.halfSeals=seals>=7;
 m.allSeals=seals>=kSealCount;
 m.goldenRematchAvailable=goldenRematchAvailable(p);
 m.convergenceAvailable=convergenceAvailable(p,d);
 m.susanoGateOpen=susanoGateOpen(p,d);
 return m;
}
// One-line campaign summary for the HUD / world map: how many seals,
// which boss holds the next one, and which endgame gates are open.
struct CampaignStatus {
 int seals{};
 int sealsTotal{kSealCount};
 BossId nextSeal{BossId::Count};
 CampaignMilestones milestones{};
};
inline CampaignStatus campaignStatus(const BossProgress& p,const DomainState& d) {
 CampaignStatus s;
 s.seals=sealCount(p);
 s.sealsTotal=kSealCount;
 s.nextSeal=nextSealBoss(p);
 s.milestones=campaignMilestones(p,d);
 return s;
}
// --- World-day sync: RTDOMAIN worldDay follows the WorldClock ---
// Advance the Domain day to the clock's day when the clock is ahead
// (a new world day has begun). A new day restores the Domain charge
// when unlocked (one per day, never stacked: the flag is a bool).
// Never rewinds: when the clock is behind the Domain day, the Domain
// day stands (the clock should not run backwards; the Domain keeps the
// highest day seen). Returns true only when the Domain day moved.
// Rejects invalid states without touching either record.
inline bool syncDomainDay(DomainState& d,const WorldClock& clock) {
 if(!validDomainState(d) || !validWorldClock(clock)) return false;
 if(clock.day<=d.worldDay) return false;
 d.worldDay=clock.day;
 if(d.domainUnlocked) d.domainChargeAvailable=true;
 return true;
}
// Rest at the counter until the next morning. The Domain day and the
// WorldClock advance together by exactly one day, so they stay in
// lockstep (sync first, so a clock that already ran past midnight is
// caught up before the rest). The guards are restForNewDay's: the
// player must be at the counter, not in a boss encounter, and no modal
// may be open. On any guard failure nothing moves: the clock and the
// Domain stay exactly as they were, so a failed rest can never split
// them apart.
inline bool restAtCounter(DomainState& d,WorldClock& clock,bool atCounter,bool inBossEncounter,bool modalOpen) {
 if(!validDomainState(d) || !validWorldClock(clock)) return false;
 // Guards and the day cap are checked before the sync, so a failed
 // rest moves neither record (the sync used to advance the Domain
 // day and restore its charge on a refused rest).
 if(!atCounter || inBossEncounter || modalOpen) return false;
 if(std::max(d.worldDay,clock.day)>=100000) return false;
 syncDomainDay(d,clock);
 if(!restForNewDay(d,atCounter,inBossEncounter,modalOpen)) return false;
 clock.day=std::min(100000,clock.day+1);
 clock.minuteOfDay=480; // 08:00 the next morning
 clock.tickInMinute=0;
 return true;
}
} // namespace ramen
