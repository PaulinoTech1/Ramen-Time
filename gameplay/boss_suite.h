// Boss Suite (Batch S1): the start-menu boss-rush mode. A BossSuite
// struct is transient session state, never serialized, never hashed:
// it holds the select/results screens, the tier picker, the edge
// latches, and the session-only best times. The Session owns one
// (gameplay/session.h) and steps it from the top of Session::step,
// before the clock, weather, and Domain-day advances, so the suite
// costs zero world time. Fights reuse the campaign encounter
// constructors through the guard-free suite entry point in Session;
// this header owns only the suite-local data: the row table, the
// phase-count table (BossDef has no phase-count field), the tier
// presets, and the select/results text.
//
// Just-build-it defaults (plan Section C, D-S1..D-S14): all bosses
// unlocked with a spoiler notice; tier picker defaulting to Fresh;
// fixed presets, no Bowl Builder; timer counts fight ticks including
// beats and QTEs, entrance skipped; beats run, L2-skippable, videos
// never armed; single-press retry; Golden as two rows (the Opening
// row landed in S2, live from the start, never a placeholder);
// Susano included; suite pause menu per D-S11(a); lobby roster
// party size; Domain and hunger disabled. Every default is a flag or a table
// here or in Session, never a structural commitment. Fork defaults
// F1-F7 (S1 prep findings): pause on select/results shows the suite
// menu without Restart/Back-to-Select; the timer hides with the text
// panel; suite TTS is silent; tier cycling is stick-X-only; enter is
// idempotent; no dead Opening placeholder row; the tier applies at
// launch from the currently selected tier, and switching tiers on
// select re-installs presets.
//
// No save-format change: presets overwrite the in-memory slot arrays
// only (levels, loadouts, mastery, progress soy) plus progress kind
// (Rematch) and progress result (Active), deterministically, over
// whatever the restore derived. No canon text: suite text names
// bosses only from kBossDefs, plus times and action hints; no Geno
// or Kuru Kuru text anywhere. No color-only signaling: selection is
// the "> " row marker (rendered as a highlighted row by GameHudView),
// tiers and results are words and numbers.
#pragma once
#include <array>
#include <cstdint>
#include <string>
#include "arena.h"
#include "boss_registry.h"
#include "levels.h"
#include "loadouts.h"
#include "mastery.h"
#include "soy.h"
namespace ramen {
// Which fight a row launches. Encounter rows run through
// RegionalFight; the Opening row runs the main-arena fight
// (makeOpeningFight, 3 phases) through the suite opening handoff.
enum class SuiteFightKind { Encounter, Opening };
// The 20 rows, in registry order: the 14 seals, the Golden Chicken
// opening fight, the Golden Chicken rematch, the 3 pigs, the
// Susano Chicken. The two Golden rows share the Golden Chicken's
// registry position (index 14): the Opening row sits at that
// position and the rematch follows it, so rows after it shift by
// one from the BossId index. S1 listed the 19 encounter rows
// only, with no dead Opening placeholder; S2 added the Opening
// row live.
inline constexpr int kSuiteRowCount=20;
inline constexpr int kSuiteOpeningRow=static_cast<int>(BossId::GoldenChicken);
inline SuiteFightKind suiteRowKind(int index) {
 if(index==kSuiteOpeningRow) return SuiteFightKind::Opening;
 return SuiteFightKind::Encounter;
}
inline BossId suiteRowBoss(int index) {
 if(index<0 || index>=kSuiteRowCount) return BossId::KettleWarden;
 if(index>kSuiteOpeningRow) return static_cast<BossId>(index-1);
 return static_cast<BossId>(index);
}
// Suite-local phase/stage counts. Opening 3, Rematch 3, Susano 5,
// every other encounter 1 pool. BossDef carries no phase-count field.
inline int suitePhaseCount(SuiteFightKind kind,BossId id) {
 if(kind==SuiteFightKind::Opening) return 3;
 if(id==BossId::SusanoChicken) return 5;
 if(id==BossId::GoldenChicken) return 3;
 return 1;
}
// The row subtitle, derived from suitePhaseCount: Susano reads its
// count plus "stages", any other multi-phase encounter reads its
// count plus "phases", and a single-pool encounter reads "1 pool".
inline std::string suiteRowPhaseLabel(BossId id) {
 const int count=suitePhaseCount(SuiteFightKind::Encounter,id);
 if(id==BossId::SusanoChicken) return std::to_string(count)+" stages";
 if(count>1) return std::to_string(count)+" phases";
 return "1 pool";
}
// The row subtitle for a row of a known kind (S2): the two Golden
// rows must read differently, or the list shows two identical
// lines. The Opening row reads "Opening, 3 phases" and the
// rematch row "Rematch, 3 phases"; every other row reads as the
// BossId form above. The counts still come from the one
// suite-local table; there is no second table.
inline std::string suiteRowPhaseLabel(SuiteFightKind kind,BossId id) {
 if(kind==SuiteFightKind::Opening) return "Opening, "+std::to_string(suitePhaseCount(kind,id))+" phases";
 if(id==BossId::GoldenChicken) return "Rematch, "+std::to_string(suitePhaseCount(kind,id))+" phases";
 return suiteRowPhaseLabel(id);
}
// Party presets (D-S3 option b, D-S4 option a). Fixed definitions,
// not editors. Fresh is the session default, re-installed explicitly
// on switch-back so a return from Seasoned or Maxed is exact.
// Seasoned is level 25 with a 24-point spread and 4 technique slots
// (equilibrium excluded: minLevel 50). Maxed is level 50 with a
// 49-point spread and 5 technique slots. Every tier respects
// techniqueSlotsForLevel, technique minLevels, and owned bits:
// computeBuild applies ALL known techniques, so an over-slotted tier
// would fight stronger than its slots allow instead of degrading.
// Tests assert validLoadout and validLevels per tier.
enum class SuiteTier { Fresh=0, Seasoned=1, Maxed=2 };
inline const char* suiteTierName(SuiteTier tier) {
 switch(tier) {
  case SuiteTier::Fresh: return "Fresh";
  case SuiteTier::Seasoned: return "Seasoned";
  case SuiteTier::Maxed: return "Maxed";
  default: return "Fresh";
 }
}
inline SuiteTier suiteTierNext(SuiteTier tier) {
 switch(tier) {
  case SuiteTier::Fresh: return SuiteTier::Seasoned;
  case SuiteTier::Seasoned: return SuiteTier::Maxed;
  case SuiteTier::Maxed: return SuiteTier::Fresh;
  default: return SuiteTier::Fresh;
 }
}
inline SuiteTier suiteTierPrev(SuiteTier tier) {
 switch(tier) {
  case SuiteTier::Fresh: return SuiteTier::Maxed;
  case SuiteTier::Seasoned: return SuiteTier::Fresh;
  case SuiteTier::Maxed: return SuiteTier::Seasoned;
  default: return SuiteTier::Fresh;
 }
}
inline CharacterLevel suiteTierLevel(SuiteTier tier) {
 CharacterLevel c;
 if(tier==SuiteTier::Seasoned) {
  c.level=25;
  c.attributes={{5,5,4,4,3,2,1}}; // 24 points: Vitality, Strength, Agility, Technique, Endurance, Precision, Culinary Mastery
 } else if(tier==SuiteTier::Maxed) {
  c.level=50;
  c.attributes={{10,10,8,8,6,4,3}}; // 49 points, every attribute at or under the cap of 20
 }
 return c;
}
inline PlayerLoadout suiteTierLoadout(SuiteTier tier) {
 if(tier==SuiteTier::Fresh) return startingLoadout();
 PlayerLoadout l;
 if(tier==SuiteTier::Seasoned) {
  // Artisan Ramen Bowl (4 slots, 7 capacity): 4 ingredients costing
  // 5, 4 techniques, all minLevels met at 25, equilibrium excluded.
  l.bowl=bowlIndex("artisan");
  l.ingredients[0]=ingredientIndex("shoyu_tare");
  l.ingredients[1]=ingredientIndex("nori");
  l.ingredients[2]=ingredientIndex("chashu");
  l.ingredients[3]=ingredientIndex("thin_alkaline_noodles");
  l.techniques[0]=techniqueIndex("mise_en_place");
  l.techniques[1]=techniqueIndex("tare_reduction");
  l.techniques[2]=techniqueIndex("wok_hei");
  l.techniques[3]=techniqueIndex("chashu_braise");
 } else {
  // Legendary Worcester Bowl (8 slots, 17 capacity): 8 ingredients
  // costing 14, 5 techniques including equilibrium at level 50.
  l.bowl=bowlIndex("legendary_worcester");
  l.ingredients[0]=ingredientIndex("shoyu_tare");
  l.ingredients[1]=ingredientIndex("nori");
  l.ingredients[2]=ingredientIndex("chashu");
  l.ingredients[3]=ingredientIndex("kombu");
  l.ingredients[4]=ingredientIndex("double_soup");
  l.ingredients[5]=ingredientIndex("thin_alkaline_noodles");
  l.ingredients[6]=ingredientIndex("paitan_broth");
  l.ingredients[7]=ingredientIndex("ajitama");
  l.techniques[0]=techniqueIndex("mise_en_place");
  l.techniques[1]=techniqueIndex("tare_reduction");
  l.techniques[2]=techniqueIndex("pressure_extraction");
  l.techniques[3]=techniqueIndex("wok_hei");
  l.techniques[4]=techniqueIndex("ajitama_equilibrium");
 }
 l.ownedBowls=1u<<static_cast<unsigned>(l.bowl);
 for(int i:l.ingredients) if(i>=0) l.ownedIngredients|=1u<<static_cast<unsigned>(i);
 for(int t:l.techniques) if(t>=0) l.ownedTechniques|=1u<<static_cast<unsigned>(t);
 return l;
}
inline TechniqueMastery suiteTierMastery(SuiteTier tier) {
 TechniqueMastery m;
 const PlayerLoadout loadout=suiteTierLoadout(tier);
 if(tier==SuiteTier::Seasoned) {
  // Skilled (30 XP) on each equipped technique.
  for(int t:loadout.techniques) if(t>=0) m.xp[static_cast<std::size_t>(t)]=30;
 } else if(tier==SuiteTier::Maxed) {
  // Master (150 XP) on each equipped technique.
  for(int t:loadout.techniques) if(t>=0) m.xp[static_cast<std::size_t>(t)]=kMasteryMaxXp;
 }
 return m;
}
// The tier soy. Fresh fights sauceless; Seasoned takes Aged; Maxed
// takes Harmony. combatSoy returns None while progress.kind is
// Opening, so the preset install sets kind to Rematch (transient,
// safe) alongside the equipped soy and the owned bits.
inline Soy suiteTierSoy(SuiteTier tier) {
 switch(tier) {
  case SuiteTier::Seasoned: return Soy::Aged;
  case SuiteTier::Maxed: return Soy::Harmony;
  default: return Soy::None;
 }
}
inline unsigned suiteTierSoyOwned(SuiteTier tier) {
 const Soy soy=suiteTierSoy(tier);
 return 1u|(1u<<static_cast<unsigned>(soy)); // bit 0 (None) is always owned; validProgress requires it
}
// Ticks (60 Hz) to M:SS.cc, truncated, never rounded up. The same
// format as FightHudPolicy.suiteTime on the Java side (the live
// fight HUD); the two share a core pin set (0, 30, 59, 60, 90,
// 3599, 3600, 3661, 60000), with language-specific edges: Java
// alone pins 599999 and the negative clamp, native alone pins
// 1000000. The snapshot wraps slot 121 at 1,000,000 ticks
// (4.6 hours); the native latch keeps full ticks, so a result
// past the wrap still formats.
inline std::string formatSuiteTime(std::uint64_t ticks) {
 const std::uint64_t totalSeconds=ticks/60;
 const std::uint64_t minutes=totalSeconds/60;
 const std::uint64_t seconds=totalSeconds%60;
 const std::uint64_t centiseconds=(ticks%60)*100/60;
 std::string out=std::to_string(minutes);
 out+=':';
 if(seconds<10) out+='0';
 out+=std::to_string(seconds);
 out+='.';
 if(centiseconds<10) out+='0';
 out+=std::to_string(centiseconds);
 return out;
}
enum class SuiteScreen { Select=0, Fight=1, Results=2 };
// The suite state machine. Transient only: never serialized, never
// hashed, cleared by the session reset on suite exit and by the
// campaign-entry clear. Best times live for the session only (the
// S3 prefs file "boss-suite-times" is not S1 scope); -1 means no
// victory yet for that boss/tier/party-size key. Abandons record
// nothing: no defeat, no best time.
struct BossSuite {
 bool active{false};
 SuiteScreen screen{SuiteScreen::Select};
 int selection{0}; // 0..19, preserved across host changes
 SuiteTier tier{SuiteTier::Fresh};
 int lastHost{-1}; // lowest present AND connected slot, recomputed per tick; -1 when no host
 bool navHeld{false}; // vertical stick/D-pad excursion latch (host only)
 bool tierHeld{false}; // horizontal stick excursion latch (host only)
 bool confirmHeld{false}; // Confirm latch (host only)
 bool dodgeHeld{false}; // Dodge latch (host only)
 bool exitRequested{false}; // the select-screen Back edge; Java polls and finishes
 SuiteFightKind fightKind{SuiteFightKind::Encounter}; // the live fight's kind; Opening runs the main arena, Encounter runs RegionalFight
 BossId fightBoss{BossId::KettleWarden};
 SuiteTier fightTier{SuiteTier::Fresh};
 int fightPartySize{1}; // presence count latched at launch; the best-time key uses the start size (R5)
 SuiteFightKind resultKind{SuiteFightKind::Encounter}; // the latched result's kind; the Opening and rematch results are different fights
 BossId resultBoss{BossId::KettleWarden};
 bool resultVictory{false};
 std::uint64_t resultTicks{0}; // arena ticks latched BEFORE regional.reset(), else slot 121 falls back to the idle arena
 int resultPhase{0}; // Susano stage or Golden phase at resolution, 0 for single-pool bosses
 int resultPartySize{1};
 SuiteTier resultTier{SuiteTier::Fresh};
 std::array<int,kBossCount> attempts{}; // BossId-keyed; the Opening row counts in openingAttempts below, not here
 std::array<std::array<std::array<std::int64_t,13>,3>,kBossCount> bestTicks; // [boss][tier][party size 1..12], -1 when none
 // The Opening fight's own best times and attempt count (S2): the
 // Opening and the rematch share BossId::GoldenChicken but are
 // different fights with different timers, so they must not share
 // a best-time key. Encounter rows keep the BossId-keyed arrays
 // above; the Opening row uses these, keyed [tier][party size].
 std::array<std::array<std::int64_t,13>,3> openingBestTicks;
 int openingAttempts{0};
 BossSuite() {
  for(auto& byBoss:bestTicks) for(auto& byTier:byBoss) byTier.fill(-1);
  for(auto& byTier:openingBestTicks) byTier.fill(-1);
 }
 // The latched result's best time, from the key its kind owns.
 std::int64_t bestTimeForResult() const {
  const std::size_t tier=static_cast<std::size_t>(resultTier);
  const std::size_t party=static_cast<std::size_t>(std::clamp(resultPartySize,1,12));
  if(resultKind==SuiteFightKind::Opening) return openingBestTicks[tier][party];
  return bestTicks[static_cast<std::size_t>(resultBoss)][tier][party];
 }
 // The latched result's attempt count, from the counter its kind owns.
 int attemptsForResult() const {
  if(resultKind==SuiteFightKind::Opening) return openingAttempts;
  return attempts[static_cast<std::size_t>(resultBoss)];
 }
 // Record a victory's best time under the latched result's key.
 // The one home for the best-time update: both latch paths call
 // it, so the Opening and encounter keys can never drift apart.
 void recordResultVictory() {
  if(!resultVictory) return;
  const std::size_t tier=static_cast<std::size_t>(resultTier);
  const std::size_t party=static_cast<std::size_t>(std::clamp(resultPartySize,1,12));
  std::int64_t& best=resultKind==SuiteFightKind::Opening
   ? openingBestTicks[tier][party]
   : bestTicks[static_cast<std::size_t>(resultBoss)][tier][party];
  if(best<0 || resultTicks<static_cast<std::uint64_t>(best)) best=static_cast<std::int64_t>(resultTicks);
 }
 std::string selectText() const {
  std::string out="BOSS SUITE\n";
  out+="Tier: ";
  out+=suiteTierName(tier);
  out+=" | ";
  if(lastHost>=0) { out+='P'; out+=std::to_string(lastHost+1); out+=" chooses\n"; }
  else out+="No controller connected\n";
  for(int i=0;i<kSuiteRowCount;i++) {
   const BossId id=suiteRowBoss(i);
   const auto* def=bossDef(id);
   out+=i==selection?"> ":"  ";
   out+=def&&def->displayName?def->displayName:"";
   out+=" - ";
   out+=def&&def->district?def->district:"";
   out+=" - ";
   out+=suiteRowPhaseLabel(suiteRowKind(i),id);
   out+='\n';
  }
  out+="Press {Confirm}: fight | {Dodge}: leave | Stick left/right: tier";
  return out;
 }
 std::string resultsText() const {
  const auto* def=bossDef(resultBoss);
  std::string out="BOSS SUITE RESULTS\n";
  out+=def&&def->displayName?def->displayName:"";
  if(resultVictory) out+=" - Victory in "+formatSuiteTime(resultTicks)+"\n";
  else out+=" - The party fell at "+formatSuiteTime(resultTicks)+"\n";
  if(resultBoss==BossId::GoldenChicken) out+=resultKind==SuiteFightKind::Opening?"Fight: Opening\n":"Fight: Rematch\n";
  if(resultPhase>=1) {
   out+=resultBoss==BossId::SusanoChicken?"Reached Stage ":"Reached Phase ";
   out+=std::to_string(resultPhase);
   out+=" of ";
   out+=std::to_string(suitePhaseCount(resultKind,resultBoss));
   out+='\n';
  }
  out+="Tier: ";
  out+=suiteTierName(resultTier);
  out+=" | Party: ";
  out+=std::to_string(resultPartySize);
  out+=" at start\n";
  // S1 shows the best time only; a best-time delta line is S3 scope.
  const std::int64_t best=bestTimeForResult();
  if(best>=0) out+="Best this session: "+formatSuiteTime(static_cast<std::uint64_t>(best))+"\n";
  else out+="No victory yet this session\n";
  out+="Attempts: ";
  out+=std::to_string(attemptsForResult());
  out+="\nPress {Confirm}: retry | {Dodge}: boss select";
  return out;
 }
};
} // namespace ramen
