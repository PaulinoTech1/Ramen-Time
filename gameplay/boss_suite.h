// Boss Suite (Batch S1, extended in S3): the start-menu boss-rush
// mode. A BossSuite struct is transient session state, never
// serialized, never hashed: it holds the select/results screens,
// the tier picker, the edge latches, and the session-only best
// times. S3 adds the 20-row persisted-times schema mapping, the
// preset detail line, the session best-time delta line, and the
// machine-readable results trailer that feeds the Java-side
// "boss-suite-times" prefs file (no new JNI; the trailer rides the
// existing bossSuiteText flow and Java strips it before display).
// The Session owns one (gameplay/session.h) and steps it from the
// top of Session::step, before the clock, weather, and Domain-day
// advances, so the suite costs zero world time. Fights reuse the campaign encounter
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
#include "boss_signatures.h"
#include "levels.h"
#include "loadouts.h"
#include "mastery.h"
#include "soy.h"
#include <algorithm>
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
// The persisted-times row schema (Batch S3): best times key on
// (row, tier) over TWENTY rows. The layout is the S2 select/launch
// row table above: rows 0..13 are the registry encounters in order
// (the 14 seals), row 14 is the Opening fight, row 15 is the Golden
// Chicken rematch, and rows 16..19 are the remaining encounters
// shifted by one from registry order (the 3 pigs, then the Susano
// Chicken last). The Opening fight shares BossId::GoldenChicken
// with the rematch row but is a different fight with a different
// timer, so it needs its own slot. The Java prefs keys derive from
// these row numbers (see the results trailer in
// BossSuite::resultsText); the mapping is the single home for row
// identity on both sides. suiteTimeRowKind/suiteTimeRowBoss read
// the S2 kind-aware row table; suiteTimeRowFor is the inverse the
// S2 table lacks (no (kind, boss) to row helper exists there).
inline constexpr int kSuiteTimeRowCount=20;
inline SuiteFightKind suiteTimeRowKind(int row) {
 return suiteRowKind(row);
}
inline BossId suiteTimeRowBoss(int row) {
 return suiteRowBoss(row);
}
inline int suiteTimeRowFor(SuiteFightKind kind,BossId id) {
 if(kind==SuiteFightKind::Opening && id==BossId::GoldenChicken) return kSuiteOpeningRow;
 const int i=static_cast<int>(id);
 if(i<0) return 0;
 if(i>=static_cast<int>(BossId::Count)) return kSuiteTimeRowCount-1;
 return i<kSuiteOpeningRow?i:i+1;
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
// The preset detail line for the select screen (Batch S3): the
// selected tier's defining facts, derived from the SAME tier tables
// installSuitePreset installs (single home; no duplicated preset
// data in display strings). Level from suiteTierLevel, bowl name
// from kBowls via the tier loadout, technique count from the
// loadout's slotted techniques, mastery tier from the equipped
// techniques' XP via masteryTier/masteryName, soy name from kSoy
// via suiteTierSoy. The line follows the tier picker as it cycles.
// RT-10 (Grok Bot): a boss's signature attacks for the Boss Suite, from
// boss_signatures.h. Words only (no colour cue); the select screen shows the
// summary line for the highlighted boss, the loadout card the full lines.
inline std::string suiteAttackSummaryLine(BossId id) {
 const auto& s=bossSignature(id);
 std::string out="Attacks: ";
 for(int i=0;i<3;i++) { if(i) out+=" | "; out+=s.attacks[static_cast<std::size_t>(i)]; }
 out+=" | Arena: ";
 out+=s.hazard;
 return out;
}
inline std::string suiteAttackDetailText(BossId id) {
 const auto& s=bossSignature(id);
 std::string out="Watch for:\n";
 for(int i=0;i<3;i++) { out+="- "; out+=s.attacks[static_cast<std::size_t>(i)]; out+=": "; out+=s.lines[static_cast<std::size_t>(i)]; out+='\n'; }
 out+="- Arena, "; out+=s.hazard; out+=": "; out+=s.hazardLine; out+='\n';
 return out;
}
inline std::string suiteTierDetailLine(SuiteTier tier) {
 const CharacterLevel level=suiteTierLevel(tier);
 const PlayerLoadout loadout=suiteTierLoadout(tier);
 const TechniqueMastery mst=suiteTierMastery(tier);
 int techniques=0;
 int bestXp=0;
 for(int t:loadout.techniques) if(t>=0 && t<static_cast<int>(mst.xp.size())) { techniques++; bestXp=std::max(bestXp,mst.xp[static_cast<std::size_t>(t)]); }
 const int bowl=loadout.bowl>=0 && loadout.bowl<static_cast<int>(kBowls.size())?loadout.bowl:0;
 const Soy soy=suiteTierSoy(tier);
 const char* soyName=validSoy(soy)?kSoy[static_cast<std::size_t>(soy)].name:"No sauce";
 std::string out="Level ";
 out+=std::to_string(level.level);
 out+=" | ";
 out+=kBowls[static_cast<std::size_t>(bowl)].name;
 out+=" | ";
 out+=std::to_string(techniques);
 out+=techniques==1?" technique | ":" techniques | ";
 out+=masteryName(masteryTier(bestXp));
 out+=" | ";
 out+=soyName;
 return out;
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
// Boss Suite item loadout (RT-8, Grok Bot, 2026-12-13). After a boss
// is chosen, every player picks what to carry into the fight from the
// game's own fight items: the bowl (its slots and capacity are the slot
// limit), the ingredients slotted into it, one soy sauce, and antidotes
// (the restaurant tray cap of 6). No new item types. The suite already
// unlocks every boss, so every catalog item is available here; the tier
// still sets level, techniques and mastery. Transient like the rest of
// the suite: kits live in memory for the session only, never serialized,
// never hashed. The kit starts as the tier preset ("Quick start"), so a
// player who never touches it fights exactly the preset bowl and sauce.
// Selection and state are words and markers ("> " focus, [IN BOWL],
// [NO ROOM], [READY], [AWAY]), never colour alone.
enum class SuiteKitRow { Bowl=0, Sauce=1, Antidotes=2, Ingredient=3, QuickStart=4, Ready=5 };
inline constexpr int kSuiteKitRowCount=6;
inline constexpr int kSuiteKitMaxAntidotes=6; // the restaurant tray cap (restaurant.h)
struct SuiteKit {
 PlayerLoadout items{}; // bowl + slotted ingredients; owned bits cover the full catalog in the suite
 Soy soy{Soy::None};
 int antidotes{0};
 int row{static_cast<int>(SuiteKitRow::Ready)}; // focus starts on Ready/Start: Confirm, Confirm is a quick start
 int browse{0}; // the ingredient catalog index under the cursor
 bool ready{false};
 bool seen{false}; // latches seeded for this slot (late joiners seed on first sight)
 bool navHeld{true},sideHeld{true},confirmHeld{true},dodgeHeld{true};
};
inline SuiteKit suiteDefaultKit(SuiteTier tier) {
 SuiteKit k;
 k.items=suiteTierLoadout(tier);
 grantAllItems(k.items);
 k.soy=suiteTierSoy(tier);
 k.antidotes=0;
 return k;
}
inline int suiteKitIngredientCount(const SuiteKit& k) { int n=0; for(int i:k.items.ingredients) if(i>=0) ++n; return n; }
inline int suiteKitIngredientCost(const SuiteKit& k) { int c=0; for(int i:k.items.ingredients) if(i>=0 && i<static_cast<int>(kIngredients.size())) c+=kIngredients[static_cast<std::size_t>(i)].capacityCost; return c; }
inline const BowlDef& suiteKitBowl(const SuiteKit& k) { return kBowls[static_cast<std::size_t>(k.items.bowl>=0 && k.items.bowl<static_cast<int>(kBowls.size())?k.items.bowl:0)]; }
inline bool suiteKitHas(const SuiteKit& k,int ingredient) { for(int i:k.items.ingredients) if(i==ingredient) return true; return false; }
// True when the ingredient could be added now (bowl slots and capacity).
inline bool suiteKitFits(const SuiteKit& k,int ingredient) {
 if(ingredient<0 || ingredient>=static_cast<int>(kIngredients.size()) || suiteKitHas(k,ingredient)) return false;
 const auto& b=suiteKitBowl(k);
 return suiteKitIngredientCount(k)+1<=b.slots && suiteKitIngredientCost(k)+kIngredients[static_cast<std::size_t>(ingredient)].capacityCost<=b.capacity;
}
// Add or remove one ingredient. Returns false (and changes nothing) when
// adding would pass the bowl's slots or capacity.
inline bool suiteKitToggleIngredient(SuiteKit& k,int ingredient) {
 if(ingredient<0 || ingredient>=static_cast<int>(kIngredients.size())) return false;
 for(auto& slot:k.items.ingredients) if(slot==ingredient) { slot=-1; return true; }
 if(!suiteKitFits(k,ingredient)) return false;
 for(int s=0;s<8;s++) if(k.items.ingredients[static_cast<std::size_t>(s)]<0) return equipIngredient(k.items,ingredient,s);
 return false;
}
inline void suiteKitCycleBowl(SuiteKit& k,int dir) {
 const int n=static_cast<int>(kBowls.size());
 k.items.bowl=((k.items.bowl+dir)%n+n)%n;
 trimIngredientsToBowl(k.items); // a smaller bowl drops the last ingredients first, never an invalid kit
}
inline void suiteKitCycleSoy(SuiteKit& k,int dir) {
 const int n=static_cast<int>(kSoy.size());
 k.soy=static_cast<Soy>(((static_cast<int>(k.soy)+dir)%n+n)%n);
}
inline void suiteKitStepAntidotes(SuiteKit& k,int dir) { k.antidotes=std::clamp(k.antidotes+dir,0,kSuiteKitMaxAntidotes); }
inline std::string suiteKitRowText(const SuiteKit& k,int row,bool host) {
 switch(static_cast<SuiteKitRow>(row)) {
  case SuiteKitRow::Bowl: { const auto& b=suiteKitBowl(k); return std::string("Bowl: < ")+b.name+" > "+std::to_string(b.slots)+" slots, "+std::to_string(b.capacity)+" capacity"; }
  case SuiteKitRow::Sauce: { const auto& s=kSoy[static_cast<std::size_t>(validSoy(k.soy)?static_cast<int>(k.soy):0)]; return std::string("Sauce: < ")+s.name+" > "+s.effect; }
  case SuiteKitRow::Antidotes: return "Antidotes: < "+std::to_string(k.antidotes)+" > of "+std::to_string(kSuiteKitMaxAntidotes)+" (Guard + Confirm cures poison)";
  case SuiteKitRow::Ingredient: {
   const int i=std::clamp(k.browse,0,static_cast<int>(kIngredients.size())-1);
   const auto& d=kIngredients[static_cast<std::size_t>(i)];
   const auto& b=suiteKitBowl(k);
   std::string out=std::string("Ingredient: < ")+d.name+" > cost "+std::to_string(d.capacityCost);
   out+=suiteKitHas(k,i)?" [IN BOWL] {Confirm}: remove":suiteKitFits(k,i)?" {Confirm}: add":" [NO ROOM]";
   out+=" | Bowl "+std::to_string(suiteKitIngredientCount(k))+" of "+std::to_string(b.slots)+" slots, "+std::to_string(suiteKitIngredientCost(k))+" of "+std::to_string(b.capacity)+" capacity";
   return out;
  }
  case SuiteKitRow::QuickStart: return "Quick start: use the tier's default items";
  case SuiteKitRow::Ready: return host?"Start fight (everyone goes with their current items)":(k.ready?"Ready [READY] {Confirm}: change items":"Ready {Confirm}: mark ready");
  default: return "";
 }
}
inline std::string suiteKitSummary(const SuiteKit& k) {
 const auto& s=kSoy[static_cast<std::size_t>(validSoy(k.soy)?static_cast<int>(k.soy):0)];
 const int n=suiteKitIngredientCount(k);
 return std::string(suiteKitBowl(k).name)+" | "+std::to_string(n)+(n==1?" ingredient | ":" ingredients | ")+s.name+" | "+std::to_string(k.antidotes)+(k.antidotes==1?" antidote":" antidotes");
}
enum class SuiteScreen { Select=0, Fight=1, Results=2, Loadout=3 };
// The suite state machine. Transient only: never serialized, never
// hashed, cleared by the session reset on suite exit and by the
// campaign-entry clear. Best times live for the session only in
// bestTicks (encounters) and openingBestTicks (the Opening fight);
// the persisted best lives in the Java-side prefs file
// "boss-suite-times", fed by the results trailer; see resultsText).
// -1 means no victory yet for that boss/tier/party-size key.
// Abandons record nothing: no defeat, no best time.
struct BossSuite {
 bool active{false};
 SuiteScreen screen{SuiteScreen::Select};
 int selection{0}; // 0..19, preserved across host changes
 SuiteTier tier{SuiteTier::Fresh};
 int lastHost{-1}; // lowest present AND connected slot, recomputed per tick; -1 when no host
 bool navHeld{false}; // vertical stick/D-pad excursion latch (host only)
 bool tierHeld{false}; // horizontal stick excursion latch (host only)
 bool confirmHeld{false}; // Confirm latch (host only)
 bool pendingRetry{false}; // transient: a fresh Confirm edge on the Fight->Results transition tick, honored after a short Results dwell (Session A O3)
 int resultsTicks{0}; // ticks since the Results latch, for the pending-retry dwell
 bool dodgeHeld{false}; // Dodge latch (host only)
 bool exitRequested{false}; // the select-screen Back edge; Java polls and finishes
 SuiteFightKind fightKind{SuiteFightKind::Encounter}; // the live fight's kind; Opening runs the main arena, Encounter runs RegionalFight
 BossId fightBoss{BossId::KettleWarden};
 SuiteTier fightTier{SuiteTier::Fresh};
 int fightPartySize{1}; // presence count latched at launch; the best-time key uses the start size (R5)
 int fightRow{0}; // S3: the persisted-times row for the live fight (0..19, via suiteTimeRowFor); 14 is the Opening row
 SuiteFightKind resultKind{SuiteFightKind::Encounter}; // the latched result's kind; the Opening and rematch results are different fights
 BossId resultBoss{BossId::KettleWarden};
 bool resultVictory{false};
 std::uint64_t resultTicks{0}; // arena ticks latched BEFORE regional.reset(), else slot 121 falls back to the idle arena
 int resultPhase{0}; // Susano stage or Golden phase at resolution, 0 for single-pool bosses
 int resultPartySize{1};
 SuiteTier resultTier{SuiteTier::Fresh};
 int resultRow{0}; // S3: fightRow copied at latch time; the trailer and the persisted-times key read this, never the boss id
 std::int64_t resultPriorBest{-1}; // S3: the session best BEFORE this result updated it (-1 when none); the session delta line reads this; -1 on defeat (no delta)
 std::array<int,kBossCount> attempts{}; // BossId-keyed; the Opening row counts in openingAttempts below, not here
 std::array<std::array<std::array<std::int64_t,13>,3>,kBossCount> bestTicks; // [boss][tier][party size 1..12], -1 when none
 // The Opening fight's own best times and attempt count (S2): the
 // Opening and the rematch share BossId::GoldenChicken but are
 // different fights with different timers, so they must not share
 // a best-time key. Encounter rows keep the BossId-keyed arrays
 // above; the Opening row uses these, keyed [tier][party size].
 std::array<std::array<std::int64_t,13>,3> openingBestTicks;
 int openingAttempts{0};
 // RT-8 item loadout: per-slot kits, the tier they were built for, and
 // the fight waiting on the loadout screen. kitsApplied makes every
 // preset install (launch, retry, restart, surface re-entry) lay the
 // kits over the tier preset; a tier change on select clears it.
 std::array<SuiteKit,12> kits{};
 SuiteTier kitsTier{SuiteTier::Fresh};
 bool kitsBuilt{false};
 bool kitsApplied{false};
 SuiteFightKind pendingKind{SuiteFightKind::Encounter};
 BossId pendingBoss{BossId::KettleWarden};
 unsigned kitPresent{0}; // presence at the last loadout tick, for the text
 unsigned kitConnected{0};
 std::string loadoutText() const {
  const auto* def=bossDef(pendingBoss);
  std::string out="BOSS SUITE - CHOOSE ITEMS\n";
  out+="Fight: ";
  out+=def&&def->displayName?def->displayName:"";
  out+=" - ";
  out+=suiteRowPhaseLabel(pendingKind,pendingBoss);
  out+=" | Tier: ";
  out+=suiteTierName(tier);
  out+='\n';
  int party=0;
  for(int i=0;i<12;i++) if((kitPresent&(1u<<static_cast<unsigned>(i)))!=0) ++party;
  // RT-10: what this boss does, in words. One line each in a small party;
  // a crowded lobby (3+) gets the one-line summary so the card still fits Large UI.
  if(party<=2) out+=suiteAttackDetailText(pendingBoss); else { out+=suiteAttackSummaryLine(pendingBoss); out+='\n'; }
  if(lastHost>=0) { out+='P'; out+=std::to_string(lastHost+1); out+=" starts the fight. Everyone else: pick items, then Ready.\n"; }
  else out+="No controller connected\n";
  const bool full=party<=2;
  for(int i=0;i<12;i++) {
   if((kitPresent&(1u<<static_cast<unsigned>(i)))==0) continue;
   const auto& k=kits[static_cast<std::size_t>(i)];
   const bool host=i==lastHost;
   const bool away=(kitConnected&(1u<<static_cast<unsigned>(i)))==0;
   std::string tag=away?"[AWAY - keeps these items]":host?"[STARTS FIGHT]":k.ready?"[READY]":"[CHOOSING]";
   if(full) {
    out+="P"+std::to_string(i+1)+" "+tag+" "+suiteKitSummary(k)+"\n";
    for(int r=0;r<kSuiteKitRowCount;r++) { out+=(!away && r==k.row)?"> ":"  "; out+=suiteKitRowText(k,r,host); out+='\n'; }
   } else {
    out+="P"+std::to_string(i+1)+" "+tag+" "+suiteKitSummary(k)+"\n";
    if(!away) { out+="> "; out+=suiteKitRowText(k,k.row,host); out+='\n'; }
   }
  }
  out+="Up/down: row | Left/right: change | {Confirm}: add/remove, Quick start, Ready | {Dodge}: back";
  return out;
 }
 BossSuite() {
  for(auto& byBoss:bestTicks) for(auto& byTier:byBoss) byTier.fill(-1);
  for(auto& byTier:openingBestTicks) byTier.fill(-1);
 }
 // The latched result's best time, from the key its kind owns.
 std::int64_t bestTimeForResult() const {
  const std::size_t tierIndex=static_cast<std::size_t>(resultTier);
  const std::size_t party=static_cast<std::size_t>(std::clamp(resultPartySize,1,12));
  if(resultKind==SuiteFightKind::Opening) return openingBestTicks[tierIndex][party];
  return bestTicks[static_cast<std::size_t>(resultBoss)][tierIndex][party];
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
  const std::size_t tierIndex=static_cast<std::size_t>(resultTier);
  const std::size_t party=static_cast<std::size_t>(std::clamp(resultPartySize,1,12));
  std::int64_t& best=resultKind==SuiteFightKind::Opening
   ? openingBestTicks[tierIndex][party]
   : bestTicks[static_cast<std::size_t>(resultBoss)][tierIndex][party];
  if(best<0 || resultTicks<static_cast<std::uint64_t>(best)) best=static_cast<std::int64_t>(resultTicks);
 }
 std::string selectText() const {
  std::string out="BOSS SUITE\n";
  out+="Tier: ";
  out+=suiteTierName(tier);
  out+=" | ";
  if(lastHost>=0) { out+='P'; out+=std::to_string(lastHost+1); out+=" chooses\n"; }
  else out+="No controller connected\n";
  out+=suiteTierDetailLine(tier);
  out+='\n';
  out+=suiteAttackSummaryLine(suiteRowBoss(selection));
  out+='\n';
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
  out+="Press {Confirm}: fight (choose items first) | {Dodge}: leave | Up/down: choose | Stick left/right: tier";
  return out;
 }
 std::string resultsText() const {
  const auto* def=bossDef(resultBoss);
  std::string out="BOSS SUITE RESULTS\n";
  out+=def&&def->displayName?def->displayName:"";
  if(resultVictory) out+=" - Victory in "+formatSuiteTime(resultTicks)+"\n";
  else out+=(resultPartySize<=1?" - You fell at ":" - The party fell at ")+formatSuiteTime(resultTicks)+"\n";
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
  // The session best line (S1 shape, kept verbatim): Java replaces
  // this line plus the session delta line below with the persisted
  // best and the persisted delta (see the trailer contract below).
  // The session-scoped lines stay as the fail-closed fallback when
  // the Java augmentation is bypassed, so their wording never
  // claims a persisted best.
  const std::int64_t best=bestTimeForResult();
  if(best>=0) out+="Best this session: "+formatSuiteTime(static_cast<std::uint64_t>(best))+"\n";
  else out+="No victory yet this session\n";
  // The session delta line (Batch S3): final vs the session best
  // BEFORE this attempt, latched by latchSuiteResult (encounter path) or
  // latchSuiteOpeningResult (Opening path); the mechanism is identical.
  // Victory only:
  // a defeat's survival time is not comparable to a victory time,
  // so no delta is ever computed against it. The four wordings are
  // part of the Java contract: BossSuiteTimes strips the delta line
  // (by these exact prefixes) when it substitutes the persisted
  // lines, so the displayed card never mixes session and persisted
  // numbers. Keep the prefixes in sync with BossSuiteTimes.java.
  if(resultVictory) {
   if(resultPriorBest<0) out+="First victory this session\n";
   else if(resultTicks<static_cast<std::uint64_t>(resultPriorBest)) out+="New best this session, ahead by "+formatSuiteTime(static_cast<std::uint64_t>(resultPriorBest)-resultTicks)+"\n";
   else if(resultTicks==static_cast<std::uint64_t>(resultPriorBest)) out+="Tied with the session best\n";
   else out+="Behind the session best by "+formatSuiteTime(resultTicks-static_cast<std::uint64_t>(resultPriorBest))+"\n";
  }
  out+="Attempts: ";
  out+=std::to_string(attemptsForResult());
  out+="\nPress {Confirm}: retry | {Dodge}: boss select";
  // The results trailer (Batch S3): a machine-readable last line
  // carrying the exact result the Java side persists. No new JNI:
  // the existing bossSuiteText flow delivers it, and Java strips
  // it before display, so it never renders. Format (fixed field
  // order, integer values, no spaces inside values):
  //   suite-result row=<0..19> tier=<0..2> party=<1..12>
  //     ticks=<arena ticks> victory=<0|1> attempts=<count>
  // Row is the persisted-times row (suiteTimeRowFor), NOT the boss
  // id: the Opening row 14 shares GoldenChicken with the rematch row 15.
  // Attempts come from the kind-aware accessor, so an Opening
  // result carries openingAttempts, never the rematch count.
  // Java validates every field and persists nothing on any
  // malformed value. Keep the format in sync with
  // BossSuiteTimes.java and its checks.
  out+="\nsuite-result row=";
  out+=std::to_string(resultRow);
  out+=" tier=";
  out+=std::to_string(static_cast<int>(resultTier));
  out+=" party=";
  out+=std::to_string(resultPartySize);
  out+=" ticks=";
  out+=std::to_string(resultTicks);
  out+=" victory=";
  out+=resultVictory?"1":"0";
  out+=" attempts=";
  out+=std::to_string(attemptsForResult());
  return out;
 }
};
} // namespace ramen
