#include "geno_scene.h"
#include "telegraph_callout.h"
#pragma once
#include "transition_cutscene.h"
#include "moves_tutorial.h"
#include "opening.h"
#include "market_front.h"
#include "restaurant.h"
#include "narrative.h"
#include "cats.h"
#include "weather.h"
#include "world.h"
#include "winter_romance.h"
#include "fortune.h"
#include "conversations.h"
#include "progression.h"
#include "quests.h"
#include "hospital.h"
#include "story_quests.h"
#include "errand_notes.h"
#include "quest_views.h"
#include "quest_targets.h"
#include "quest_markers.h"
#include "quest_active.h"
#include "loadouts.h"
#include "mastery.h"
#include "save_separation.h"
#include "save_slots.h"
#include "profile_routing.h"
#include "credit_log.h"
#include "pressure_challenge.h"
#include "cooking.h"
#include "customer.h"
#include "festival.h"
#include "bowl_builder.h"
#include "world_clock.h"
#include "stuggle_brother.h"
#include "text_presentation.h"
#include "guidance_policy.h"
#include "xp_popup.h"
#include "turtle_boy.h"
#include "miss_ramen_exterior.h"
#include "miss_ramen_interior.h"
#include "hurricane_bettys_exterior.h"
#include "hurricane_bettys_interior.h"
#include "totality_wall.h"
#include "worcester_common.h"
#include "union_station.h"
#include "mechanics_hall.h"
#include "blackstone_canal.h"
#include "bancroft_tower.h"
#include "green_hill_park.h"
#include "antiquarian_society.h"
#include "historical_easter_eggs.h"
#include "historical_map.h"
#include "southbridge_npcs.h"
#include "historical_npcs.h"
#include "broth_walkers.h"
#include "worcester_npcs.h"
#include "pedestrians.h"
#include "npc_scheduler.h"
#include "walkup_speakers.h"
#include "npc_conditions.h"
#include "ajitama_lore.h"
#include "crazy_npc_monologue.h"
#include "egg_preacher_monologue.h"
#include "false_flag_monologue.h"
#include "visionary_monologue.h"
#include "four_chickens_monologue.h"
#include "eight_chickens_monologue.h"
#include "four_lives_monologue.h"
#include "ajitama_or_death_monologue.h"
#include "story_npc_bodies.h"
#include "npc_separation.h"
#include "npc_selection.h"
#include "voice_queue.h"
#include "npc_memory.h"
#include "npc_tpu_brain_runtime.h"
#include "technocopia.h"
#include "boss_progress.h"
#include "boss_encounter.h"
#include "boss_counterplay.h"
#include "boss_xp.h"
#include "kaedama_cycle.h"
#include "counter_regulars.h"
#include "daily_special.h"
#include "boss_dialogue.h"
#include "ramen_shops.h"
#include "ramen_passport_save.h"
#include "street_pets.h"
#include "wave2_residents.h"
#include "city_pantry.h"
#include "sunday_hall.h"
#include "living_chatter.h"
#include "worcester_remarks.h"
#include "worcester_wave3_lore.h"
#include "worcester_markers.h"
#include "wooboxes.h"
#include "pickup_court.h"
#include "pressure_suit.h"
#include "egg_scatter_policy.h"
#include "boss_arenas.h"
#include "boss_shops.h"
#include "shop_interior_visit.h"
#include "arena_mechanics.h"
#include "living_events.h"
#include "target_challenge.h"
#include "coop_emotes.h"
#include "boss_modifiers.h"
#include "complete_game_cohesion.h"
#include "tutorial_boss.h"
#include "coop_actions.h"
#include "campaign.h"
#include "completion_ledger.h"
#include "fifth_bowl_epilogue.h"
#include "convergence.h"
#include "domain_show.h"
#include "susano_choice.h"
#include "camera.h"
#include "market_space.h"
#include "world_map.h"
#include "midgame_pacing.h"
#include "cinematic.h"
#include "boss_suite.h"
#include "companions.h"
#include "crew_voice.h"
#include "ending_summary.h"
#include <optional>
#include <variant>
namespace ramen {
// A fight is over when the final phase is beaten or the party wipes.
// F4 (G-070): a present-but-disconnected slot is not living on its own.
// Its pad is gone, so it takes no damage (every damage path requires
// connected) and its health stays above 0 forever; counting it kept the
// fight alive with no one able to act, and no one able to revive (revive
// needs a connected living helper). But a wipe also needs an actual loss:
// a party with nobody down is PAUSED, not wiped (D1: a lone disconnected
// player is not a defeat — a dropped controller can never record an unfair
// defeat — so the fight waits for the reclaim). Wiped, then, is: at least
// one present player down, and no present player alive-and-connected.
// Before the Arena's first step the per-player connected flag is still its
// default (false), so a never-stepped arena (ticks==0) keeps the old
// health-only reading; after the first step connected is authoritative.
inline bool fightOver(const Arena& a) {
 if(!a.combat) return false;
 if(a.targetHealth==0) return true;
 const bool unstepped=a.ticks==0;
 bool any=false,down=false,connectedAlive=false;
 for(const auto& p:a.players) if(p.present) { any=true; down=down||p.health<=0; connectedAlive=connectedAlive||(p.health>0 && (unstepped || p.connected)); }
 return any && down && !connectedAlive;
}
// Game flow: guided Market opening (arrival can be skipped) -> fight -> after the fight, the ramen counter loop.
// Susano M5/M6/M9, Fourteen Seals M1/M2: one active regional fight, whichever regional boss it
// is. The encounter type varies (Kettle Warden, Census Hen, Glassbeak, Rail Conductor, Brine Matriarch,
// the three pigs, and the final Golden Chicken rematch), so the holder is a
// variant over the ten encounter instantiations; the accessors below are
// what Session and the tests use, so no caller switches on the boss type.
// The boss id is the encounter's own id.
struct RegionalFight {
 std::variant<KettleWardenEncounter,CensusHenEncounter,GlassbeakEncounter,RailConductorEncounter,BrineMatriarchEncounter,ChalkCombEncounter,LatticeBantamEncounter,BlizzardBroodyEncounter,OrchardHenEncounter,ChimneyRoosterEncounter,BellringerEncounter,ArchivistChickEncounter,BrothBrokerEncounter,LanternFowlEncounter,ChashuEmperorEncounter,TonkotsuTitanEncounter,TruffleTyrantEncounter,GoldenChickenEncounter,SusanoChickenEncounter> enc;
 RegionalFight(KettleWardenEncounter e) : enc(std::move(e)) {}
 RegionalFight(CensusHenEncounter e) : enc(std::move(e)) {}
 RegionalFight(GlassbeakEncounter e) : enc(std::move(e)) {}
 RegionalFight(RailConductorEncounter e) : enc(std::move(e)) {}
 RegionalFight(BrineMatriarchEncounter e) : enc(std::move(e)) {}
 RegionalFight(ChalkCombEncounter e) : enc(std::move(e)) {}
 RegionalFight(LatticeBantamEncounter e) : enc(std::move(e)) {}
 RegionalFight(BlizzardBroodyEncounter e) : enc(std::move(e)) {}
 RegionalFight(OrchardHenEncounter e) : enc(std::move(e)) {}
 RegionalFight(ChimneyRoosterEncounter e) : enc(std::move(e)) {}
 RegionalFight(BellringerEncounter e) : enc(std::move(e)) {}
 RegionalFight(ArchivistChickEncounter e) : enc(std::move(e)) {}
 RegionalFight(BrothBrokerEncounter e) : enc(std::move(e)) {}
 RegionalFight(LanternFowlEncounter e) : enc(std::move(e)) {}
 RegionalFight(ChashuEmperorEncounter e) : enc(std::move(e)) {}
 RegionalFight(TonkotsuTitanEncounter e) : enc(std::move(e)) {}
 RegionalFight(TruffleTyrantEncounter e) : enc(std::move(e)) {}
 RegionalFight(GoldenChickenEncounter e) : enc(std::move(e)) {}
 RegionalFight(SusanoChickenEncounter e) : enc(std::move(e)) {}
 // The Susano stage reached in this fight (0 for any other boss).
 int susanoStage() const { if(std::holds_alternative<SusanoChickenEncounter>(enc)) return std::get<SusanoChickenEncounter>(enc).boss.stage; return 0; }
 BossId id() const { return std::visit([](const auto& e){ return e.id; },enc); }
 bool defeated() const { return std::visit([](const auto& e){ return e.defeated; },enc); }
 int bossHealth() const { return std::visit([](const auto& e){ return e.bossHealth; },enc); }
 void setBossHealth(int hp) { std::visit([hp](auto& e){ e.bossHealth=hp; },enc); }
 int bossMaxHealth() const { return std::visit([](const auto& e){ return e.bossMaxHealth; },enc); }
 void applyKaedamaHeat(int tier) { std::visit([tier](auto& e){ e.applyKaedamaHeat(tier); },enc); }
 Arena& arena() { return std::visit([](auto& e) -> Arena& { return e.arena; },enc); }
 const Arena& arena() const { return std::visit([](const auto& e) -> const Arena& { return e.arena; },enc); }
 float bossX() const { return std::visit([](const auto& e){ return e.boss.x; },enc); }
 float bossZ() const { return std::visit([](const auto& e){ return e.boss.z; },enc); }
 // Regional presentation (Operation Big Screen D3): what the Pixel
 // needs to draw the fight and name the boss. bossState is the shared
 // BossState enum (Approach/Telegraph/Execute/Recovery/Defeated/Flight/
 // Transition) every boss carries; bossHeight is the boss's draw height;
 // bossPhase is the Golden Chicken's phase (1-3) and 0 for single-phase
 // bosses (the Susano stage comes from susanoStage(), not a phase field).
 int bossState() const { return std::visit([](const auto& e){ return static_cast<int>(e.boss.state); },enc); }
 // Fight-feel telegraph callout: the current attack's enum ordinal
 // (registry order for regionals/pigs; Golden/Susano ordinals are
 // never looked up, telegraphCallout returns "" for them).
 int attackOrdinal() const { return std::visit([](const auto& e){ if constexpr (requires { static_cast<int>(e.boss.attack); }) return static_cast<int>(e.boss.attack); else return -1; },enc); }
 float bossHeight() const { return std::visit([](const auto& e){ return e.boss.height; },enc); }
 int bossPhase() const { return std::visit([](const auto& e){ if constexpr (requires { e.boss.phase; }) return e.boss.phase; else return 0; },enc); }
 // The telegraph shapes a player sees this tick (Phase 2b: the renderer
 // draws exactly these, so the picture is the damage). Exposed here so
 // presentation and the archetype balance instrument read the same
 // visible state a human reads. Bellringer and Truffle Tyrant expose
 // no zones yet; they report none.
 VisibleZones visibleZones() const { return std::visit([](const auto& e){ if constexpr (requires { e.boss.visibleZones(); }) return e.boss.visibleZones(); else return VisibleZones{}; },enc); }
 bool bossEnraged() const { return std::visit([](const auto& e){ if constexpr (requires { e.boss.enraged; }) return e.boss.enraged; else return false; },enc); }
 // PIG-03 presentation: the Truffle Tyrant's trial (0 Idle / 1
 // Presented / 2 Judged), critics judgment (0 Rejection / 1 Revision /
 // 2 Approval), and aroma state (0 Fresh / 1 Concentrated /
 // 2 Dissipating). Other bosses carry none of these and report 0.
 int bossTrial() const { return std::visit([](const auto& e){ if constexpr (requires { e.boss.trialState(); }) return static_cast<int>(e.boss.trialState()); else return 0; },enc); }
 int bossJudgment() const { return std::visit([](const auto& e){ if constexpr (requires { e.boss.judgmentState(); }) return static_cast<int>(e.boss.judgmentState()); else return 0; },enc); }
 int bossAroma() const { return std::visit([](const auto& e){ if constexpr (requires { e.boss.aromaState(); }) return static_cast<int>(e.boss.aromaState()); else return 0; },enc); }
 // Whether the judged trial was correct (1) or wrong (0). Only the
 // Tyrant judges trials; other bosses report 0.
 int bossTrialCorrect() const { return std::visit([](const auto& e){ if constexpr (requires { e.boss.trialCorrect; }) return e.boss.trialCorrect?1:0; else return 0; },enc); }
 void setBossPos(float x,float z) { std::visit([x,z](auto& e){ e.boss.x=x; e.boss.z=z; },enc); }
 void step(const std::array<Input,12>& in) { std::visit([&](auto& e){ e.step(in); },enc); }
 void applyBuilds(const std::array<BuildModifiers,12>& builds) { std::visit([&](auto& e){ e.applyBuilds(builds); },enc); }
 void startAtBuildHealth() { std::visit([&](auto& e){ e.startAtBuildHealth(); },enc); }
 void applySoy(const std::array<Soy,12>& soy) { std::visit([&](auto& e){ e.applySoy(soy); },enc); }
 // Domain/revive input priority (Fourteen Seals M1): Square (interact)
 // spends the daily Domain charge in a regional fight, and the same press
 // starts a teammate revive or poison cure when a downed or poisoned
 // teammate is within revive range (1.75 units) of the interacting
 // player. One press must never do both, so a revive in progress (or a
 // fresh in-range revive/cure target for a held interact) suppresses the
 // Domain edge for that tick. The Domain edge is party-wide and
 // edge-triggered, so while any revive is being attempted no Domain edge
 // fires; release Square and press it again to spend the charge. The
 // Arena applies its own stricter guards when it steps (no damage or
 // throw event this tick), so this check is a deliberate superset: in the
 // worst case a rejected revive costs one Domain edge, never a charge.
 bool reviveTargetInRange(const std::array<Input,12>& in,unsigned presence) const {
  return std::visit([&](const auto& e) {
   const auto& a=e.arena;
   for(unsigned i=0;i<12;i++) {
    if((presence&(1u<<i))==0) continue;
    const auto& helper=a.players[i];
    if(!helper.connected || helper.health<=0 || helper.stunTicks!=0) continue;
    if(helper.reviveTarget>=0) return true;
    const auto& input=in[i];
    if(!input.interact || input.fire || input.charge || input.dodge || input.cancel || helper.evading) continue;
    if(std::abs(input.x)>=.1f || std::abs(input.z)>=.1f) continue;
    for(unsigned j=0;j<12;j++) if(j!=i) {
     const auto& mate=a.players[j];
     if(!mate.present) continue;
     if(mate.health==0 || mate.poisonDoses>0) {
      float dx=helper.x-mate.x,dz=helper.z-mate.z;
      if(dx*dx+dz*dz<3.0625f) return true;
     }
    }
   }
   return false;
  },enc);
 }
};
struct Session {
 MarketOpening opening; Arena arena{makeOpeningFight()}; Restaurant meal; Narrative story; MarketCat cat; Weather weather; DistrictWorld world; WinterRomance winter; FortuneEncounter fortune; NpcChats chats; CampaignProgress progress; QuestLog quests; HospitalVisitor hospital; StoryQuestRuntime storyQuests; StormRun stormRun; /* quest 17 ride: transient, never saved (storm_delivery.h) */ EggMarch eggMarch; /* quest 11 march: transient, never saved (fourth_egg_march.h) */ FestivalModal festival; MovesTutorial tutorial; // Feel Alive Batch E: transient, never saved
 VoiceQueue voice; // Voice milestone (C4): the current utterance queue, transient, never saved; refreshed once per rendered frame from speakableText()
 // Culinary Power Progression: per-player levels and Bowl Builder loadouts.
 // The opening fight is level 1 with the starting loadout, so the baseline
 // build (all 100s) is what a fresh Session fights with.
 std::array<CharacterLevel,12> levels{};
 std::array<PlayerLoadout,12> loadouts{startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout()};
 // Technique mastery: per-player XP per technique, earned by using the
 // technique in combat (the arena accumulates grants; drainMasteryXp moves
 // them here after each arena step). Mastery feeds computeBuild via
 // applyBuilds, so the arena always fights with the current mastery.
 std::array<TechniqueMastery,12> mastery{};
 // Character profiles (expansion Phase C): the roster plus its M-4
 // commit watermark. The roster is the authority for profile identity
 // and personal progression going forward; the slot arrays above stay
 // the live 4-player combat authority until Phase E wires profiles to
 // slots (see the duplication window in save_separation.h). The store
 // is restored from the "profiles" prefs file, never from the campaign
 // checkpoint, and ids below the watermark are the only ones usable
 // outside the roster.
 ProfileStore profileStore{};
 // Slot bindings (expansion Phase E): which profile each slot plays
 // with. When any binding exists the session is profile-governed: slots
 // derive from profiles and the legacy restore sequence is inert (see
 // profile_routing.h). Bindings are set by the lobby (Phase F) after
 // restores complete; a profile restore clears them.
 SlotBindings slotBindings{};
 // Profile depth 2: per-slot session-counted latch. A profile's
 // sessions statistic counts the first played tick after a bind,
 // not the bind itself, so lobby binding and snapshot-restore
 // rebinding preserve roster bytes until play actually starts.
 std::array<bool,12> profileSessionCounted{};
 // Legacy-write suppression (expansion Phase H): once latched, the
 // legacy RTLEVEL/RTLOADOUT/RTMASTERY writers return "" and Java
 // skips those keys, so a governed session never writes legacy
 // records (the write side of the duplication window, closed; the
 // load side closed in Phase E via total governance). The latch is
 // set by the first profile bind and by a version-mismatched legacy
 // restore, and is reset ONLY by beginLevelRestore (the sequence
 // opener, ungoverned path): never by unbinding (a governed-then-
 // unbound session must not clobber the fossil with derived/default
 // arrays) and never by beginProfileRestore (a mismatch latch must
 // survive a profile restore). Stored legacy records are never
 // deleted: suppression freezes the fossil at its last ungoverned
 // write. The Phase E A-E1 merge snapshots are REMOVED (superseded):
 // with removal enforced the merge is dead code that could mask a
 // write-path regression; ungoverned saves stay byte-identical.
 bool legacyWritesSuppressed{false};
 // Legacy restore version tracking (expansion Phase H, D13): the
 // version of the first legacy record restored this epoch (0 = none
 // seen). A later record with a different version is rejected and
 // latches suppression: v1 levels + v2 loadouts would fail
 // validLoadout, fall back to defaults, and overwrite valid v2
 // loadouts. Reset only by beginLevelRestore, with the latch.
 int legacyRestoreVersion{0};
 // Host campaign + credit log (expansion Phase H): the campaign this
 // session plays (id 0 = no campaign identity, credit producers
 // inert) and the durable applied-ids set for participation credit.
 // The campaign record (RTCAMPAIGN 1) and the credit log (RTAPPLIED
 // 1 under the "creditApplied" key) persist through the Java layer;
 // the campaign id is the migration event id for migrated campaigns
 // and a fresh derived id otherwise. campaign.hostId mirrors
 // hostProfileId (setHostProfile/revalidateHost); designateHost
 // remains the explicit data-level API.
 CampaignSave campaign{};
 CreditLog creditLog{};
 // Participation-credit last-seen counters (expansion Phase H): the
 // Arena observation counters as of the last observation, per arena
 // (opening + regional) and per slot. Deltas grant act credit; a
 // current value BELOW last-seen means the arena reset (encounter
 // creation, checkpoint restore) and re-syncs without granting.
 // The regional arrays reset at every encounter creation; the
 // opening arrays persist for the Session's lifetime (the opening
 // arena is never recreated, only restored, and the regression
 // guard covers restores).
 std::array<int,12> lastOpeningRevives{},lastOpeningCures{},lastOpeningGuards{};
 std::array<int,12> lastRegionalRevives{},lastRegionalCures{},lastRegionalGuards{};
 // Host authority (expansion Phase F): the slot whose confirm resolves
 // irreversible story decisions (story choices, the Susano accept, the
 // Convergence seventh bowl) when the session is profile-governed.
 // hostSlot defaults to slot 0; the first binding becomes host unless
 // the lobby names another via setHostProfile. Ungoverned sessions
 // ignore the host (legacy any-player rule). A restore or a binding
 // drop revalidates the host through revalidateHost; the host is
 // always a bound slot, or slot 0 with no profile when ungoverned.
 int hostSlot{0};
 ProfileId hostProfileId{kInvalidProfileId};
 // Live view aspect from the renderer (0 = unknown). Party camera
 // accommodation runs only when the aspect is known, so every existing
 // test and the bench (which never set it) see the exact gameplay
 // frame. The renderer sets it from resize(); tests set it explicitly.
 float viewAspect{0.f};
 // Interactive boss cinematics (Cinematic Combat and Visual Overhaul):
 // the active QTE sequence and its definition. QTE state is TRANSIENT
 // and is never persisted: on a restore from disk the cinematic is gone
 // and its trigger re-arms (the entrance re-triggers at the trigger tick,
 // a phase transition re-arms). That is the save/resume boundary.
 QteSequence cinematic{};
 const CinematicDef* cinematicDef{};
 TransitionCutscene transitionCutscene{}; // transient: the phase-transition beat runner (never persisted; see transition_cutscene.h)
 // Pre-rendered video cutscenes (opening fight only): when armed, the
 // phase-transition beats are replaced VISUALLY by a wall-clock video
 // played by Java; the runner stays frozen at Fall until the video
 // ends, errors, or is skipped. Both fields are transient: never
 // serialized, never hashed. videoArmed is set ONLY by the
 // setVideoArmed JNI (default false: host tests, replay, and QA
 // scratch Sessions never arm, so unarmed behavior is bit-identical
 // to the beats). videoPending is 0 (none), 1 (Depths of Darkness,
 // P1 to P2), or 2 (Void, P2 to P3), set ONLY in
 // startPhaseCinematic. Host tests arm by setting videoArmed
 // directly (the test equivalent of the JNI); there is no JNI on
 // the host path.
 bool videoArmed{false};
 int videoPending{0};
 bool cinematicDoneThisEntrance{}; // the Fourth Egg ran once for this entrance
 bool regionalCinematicDoneThisFight{}; // the regional intro ran once for this regional fight
 // Regional wipe retry (Batch P2, A8): transient only, never
 // serialized, never hashed, never part of the replay digest (the
 // digest covers save writers only). Set by the regional wipe tail
 // in stepRegionalFight; the same two-press confirm the opening
 // fight offers after a defeat (A28), on the wipe return instead
 // of the post-fight screen. The first Confirm edge at the wiped
 // boss's trigger arms the offer, the second rebuilds the same
 // encounter through retryRegionalWipeFight. Leaving the return
 // disarms (walking away from the trigger) or clears the offer
 // (travel, the counter, exploration restart, any fight start).
 // Pause costs no ticks, so the offer survives a pause unchanged;
 // a modal open/close does not clear it either (bounded by the
 // zone and area checks at the top of the exploring branch).
 int bossAnnouncedPhase{}; bool bossAnnouncedEnraged{}; // boss roster depth 2: last announced phase/stage and enrage state, transient, reset per encounter
 std::optional<BossId> regionalWipeRetry{};
 bool regionalWipeRetryArmed{false};
 // Deliberate boss challenge (Boss playtest 2026-12-08: petting a cat
 // started the Rail Conductor; the Chalk Comb was "too easy to
 // start"). The first Confirm at a boss trigger arms the challenge
 // and explains itself; a second Confirm within the window starts
 // the fight. The same arm gates guarded-gate and gate-ambush
 // starts (Boss playtest 2026-12-08 18:32: a fight started with no
 // transition; the gate paths bypassed the arm entirely, and Fire
 // could start them). Companions never arm or start a challenge:
 // every challenge route skips companion slots outright, whatever
 // presence or input plumbing says. An arm is "fresh" for the rest
 // of its tick, so a second slot pressing on the same tick can
 // never complete the challenge before the prompt renders.
 // Transient, never saved.
 std::optional<BossId> pendingBossChallenge{};
 int pendingBossChallengeTicks{};
 bool pendingBossChallengeFresh{false};
 int pendingBossChallengeBy{-1}; // co-op: only the player who armed an order can confirm it
 // Shop interior visit (playtest fix 2026-12-12): the walkable inside
 // of a ramen shop. Transient, never saved; street walkers stay put
 // while inside, so a save mid-visit loads on the street.
 ShopInteriorVisit shopVisit{};
 std::string shopVisitBannerPrefix; // gate/ambush line kept through ordering
 AreaId regionalWipeRetryArea{AreaId::Market}; // latched at the wipe; travel clears the offer
 // Gate boss encounters (transient, never saved): tracks open-gate crossings so
 // interacting with a gate sometimes triggers a surprise regional boss ambush,
 // spaced out so it never happens on the first crossing or back-to-back.
 unsigned gateInteractions{};
 unsigned lastGateAmbushAt{};
 // D-4 (PLAY-SOLO-1): transient open-gate ambush offer so players can always
 // Confirm to fight or Dodge (Circle) to decline and cross safely.
 std::optional<BossId> pendingGateAmbush{};
 int pendingGateAmbushSide{};
 AreaId pendingGateAmbushArea{AreaId::Market};
 std::array<bool,12> ambushDeclineDodgeHeld{};
 // Street pets (neighborhood Worcester cats & dogs) and district ramen shop
 // cooldowns — purely transient, zero save-format changes.
 StreetPets streetPets{};
 Wave2ResidentsState wave2Residents{};
 CityPantryState cityPantry{}; // City Pantry: transient line rotation only; gifts land in the saved owned-ingredient bits
 SundayHallState sundayHall{}; // The Sunday Hall: transient hunt; the pay lands in the saved owned-ingredient bits
 Wave3LoreState wave3Lore{};
 WooBoxState wooBoxes{};
 PickupDrill pickup{}; // Teddy's Pickup: transient drill; the first win's pay lands in the saved owned-ingredient bits
 int pickupTeddyLine{0};
 GearState gear{}; // the gear slot (pressure_suit.h): scraps, Marguerite, owned and worn suits (RTGEAR 1)
 GearTest gearTest{}; // the pressure test at Marguerite's bench: transient, never saved
 int gearLine{0};
 SitIn sitIn{}; // The Great Chicken Sit-In: the eggs rolling in the Market (transient; the result lands in quest 21's marks)
 RainSurveyRun rainSurvey{}; // The Topology of Rain: the gutter survey in the Market rain (transient; the log lands in quest 4's marks)
 DebateFloorRun debateFloor{}; // The Great Ramen Debate: holding the floor in the courtyard (transient; the win records quest 6's choice)
 int debateFloorAttempts{}; int debateFloorDwell{}; bool debateFloorNeedsStepOff{};
 MedicinalTrialRun medicinalTrial{}; // The Medicinal Bowl: the blind trial at the Market's trestle table (transient; the log lands in quest 9's marks)
 int medicinalTrialDwell{}; bool medicinalTrialNeedsStepOff{};
 ListeningRun listening{}; // The Listening Bowl: holding the room while the regular tells his week (transient; the log lands in quest 10's marks)
 int listeningDwell{}; bool listeningNeedsStepOff{};
 TableRun unfinishedTable{}; // The Unfinished Table: setting her place at the small table by the front door (transient; the log lands in quest 14's marks)
 int unfinishedTableDwell{}; bool unfinishedTableNeedsStepOff{};
 OrderRun tastingRun{}; // The Impossible Order: carrying his bowl between the heat lamp and the ice chest (transient; the log lands in quest 16's marks)
 int tastingRunDwell{}; bool tastingRunNeedsStepOff{};
 ChairRun fourthChair{}; // The Fourth Chair: keeping the friends' tea going and bringing June over (transient; the log lands in quest 19's marks)
 int fourthChairDwell{}; bool fourthChairNeedsStepOff{};
 PanelRun pressurePanel{}; // The Perfect Pressure: the engineers' batch, its valve and its tasting panel (transient; the log lands in quest 7's marks)
 int pressurePanelDwell{}; bool pressurePanelNeedsStepOff{};
 ChairmanRun chairman{}; // The Alleyway Chairman: the approach with the saucer (transient; the result lands in quest 12's marks)
 std::array<bool,12> chairmanConfirmHeld{};
 std::array<int,kDistrictShopCount> shopCooldownTicks{};
 // Transient presence mirror for display-only text renderers (never saved).
 unsigned lastPresenceMask{1u};
 // Co-op depth 2: human slots that have taken part in the live regional
 // fight (present at construction or joined since). Victory XP/tickets
 // bank to participants, so leaving before the killing blow is not a
 // silent reward loss. Transient, never saved.
 unsigned regionalParticipantMask{};
 // Hunger (2026-12-12): diners whose tier dropped at the last encounter end,
 // for the post-fight growl. Transient, never saved.
 unsigned hungerGrowlAfterFight{};
 // The H mark for a Starving diner: exploring only, never in a regional fight or cinematic.
 bool hungerMarkVisible(unsigned i) const {
  return i<12 && world.exploring && !regional.has_value() && cinematicDef==nullptr && !cinematicActive() && videoPending==0 && !genoScene.active && !domainShowScene.active && tierOf(meal.diners[i].fullness)==HungerTier::Starving;
 }
 void endEncounterHunger(unsigned mask) {
  hungerGrowlAfterFight|=meal.encounterEnded(mask&4095u);
  // The fight may end beside a guarded gate: latch the reminder so it re-arms only after the player leaves.
  for(unsigned i=0;i<12;i++) if(mask&(1u<<i)) hungerReminderLatched[i]=true;
 }
 // Hunger reminder (2026-12-12): a Starving player gets one growl on arriving
 // at a boss gate (or on "Challenge again" at the counter). The latch re-arms
 // when the cue ends; hungerGrowlNow is read and cleared by the host.
 // Transient, never saved.
 std::array<bool,12> hungerReminderLatched{};
 unsigned hungerGrowlNow{};
 void stepHungerReminders(unsigned presence) {
  for(unsigned i=0;i<12;i++) {
   const bool here=(presence&(1u<<i))!=0;
   const bool cue=here && tierOf(meal.diners[i].fullness)==HungerTier::Starving
    && ((world.exploring && !regional.has_value() && nearBossGate(i)) || (meal.counterOpen && meal.diners[i].cursor==kActionFightAgain));
   if(cue && !hungerReminderLatched[i]) hungerGrowlNow|=1u<<i;
   hungerReminderLatched[i]=cue;
  }
 }
 // Co-op party flow (2026-12-09): previous tick's human presence, for
 // join/leave detection. Seeded on the first step so the starting party
 // is never announced as joining. Transient, never saved.
 unsigned prevStepPresence{0u};
 bool presenceSeeded{false};
 // Co-op depth 5: previous tick's connected mask, plus per-slot
 // join/reconnect held latches for the level-triggered exploration
 // actions (Collect, guard+dodge regroup). A slot joining or
 // reconnecting already holding a button must release it first,
 // like every modal joiner edge; the edge-triggered latches
 // (world.confirmHeld, rematchModHeld, npcCycleLatch) are seeded
 // directly on the join tick. Transient, never saved.
 unsigned prevStepConnected{0u};
 std::array<bool,12> collectJoinHeld{};
 std::array<bool,12> regroupJoinHeld{};
 // PLAY-SOLO-1 (Phase 3): transient NPC companions ("the crew") and optional solo Second Wind (never saved).
 CompanionState companions{};
 PartyView partyView(unsigned presence) const { return makePartyView(presence,companions.mask); }
 std::string campaignCompleteSummary(unsigned presence) const {
  if(!bossProgress.susanoDefeated) return "";
  const auto st=computeCampaignRunStats(bossProgress,world,clock,levels,quests,presence);
  return formatCampaignCompleteSummary(st,partyView(presence))+"\n"+worcesterLedgerText();
 }
 WorcesterLedger worcesterLedger() const {
  return computeWorcesterLedger(bossProgress,world,quests,progress,static_cast<unsigned>(cooking.firstCookedMask),districtShopsTastedMask,easterEggs,wave3Lore,wooBoxes);
 }
 std::string worcesterLedgerText() const {
  std::string out=formatWorcesterLedger(worcesterLedger(),kaedama);
  out+="\n";
  out+=formatRamenPassport(districtShopsTastedMask);
  if(activeShopBuff!=ShopBuffKind::None && activeShopBuffTicks>0) { out+=" | Active Buff: "; out+=shopBuffLabel(activeShopBuff); out+=" ("; out+=shopBuffRemainingText(activeShopBuffTicks); out+=")"; }
  return out;
 }
 // The pause Character sheet's header. The Worcester Field Ledger (plaques,
 // WooBoxes, district shops, soy sauces, broths) only showed inside the
 // Campaign Complete summary, so during the run a player had no screen that
 // said what was still out there to find. Past the opening the sheet now
 // leads with the ledger; after Susano it is the full summary, as before.
 std::string characterSheetHeader(unsigned presence) const {
  auto summary=campaignCompleteSummary(presence);
  if(!summary.empty()) return summary;
  if(!progress.openingVictory && progress.defeats<=0) return "";
  return worcesterLedgerText();
 }
 // A newly found plaque says where the field guide stands. Both plaque
 // sets (the 8 field-guide eggs and the 8 wave-3 plaques) count as one
 // ledger line, as the Worcester Field Ledger does; WooBoxes already
 // print their own count. Never names where the rest are.
 std::string plaqueFieldGuideCountLine() const {
  const auto ledger=worcesterLedger();
  const int left=std::max(0,ledger.plaquesTotal-ledger.plaquesFound);
  std::string out="Field guide: "+std::to_string(ledger.plaquesFound)+"/"+std::to_string(ledger.plaquesTotal)+" plaques found.";
  if(left==0) out+=" Every plaque in Worcester is in the guide.";
  else out+=" "+std::to_string(left)+(left==1?" plaque is":" plaques are")+" still out there.";
  return out;
 }
 FifthBowlEpilogue epilogue{};
 std::string epilogueText(unsigned presence) const {
  return epilogue.currentText(partyView(presence),worcesterLedger(),kaedama,customer.regularsServed);
 }
 // What the world HUD shows while the Fifth Bowl epilogue owns input.
 // The epilogue modal swallowed every press after the Susano victory
 // but nothing displayed its cards, so the ending read as a frozen
 // screen once the victory banner faded. The live banner stays on top
 // while it lasts; the card, with its own controls line, comes last.
 std::string epilogueHudText(unsigned presence) const {
  if(!epilogue.active) return "";
  const std::string card=epilogueText(presence);
  if(ambientText.empty() || ambientTextTicks<=0) return card;
  return ambientText+"\n\n"+card;
 }
 void setSoloOptions(bool crew,bool secondWind) {
  companions.crewEnabled=crew;
  companions.secondWindEnabled=secondWind;
  const bool inLiveFight=regional.has_value() || bossFightActive();
  companions.syncSlots(lastPresenceMask,inLiveFight);
 }
 // Overhaul Phase 1-3 + LIVING-WORCESTER-2 Phase 1-2: Practice Rooster, live co-op, Progression V2, and open-world rematches
 PracticeRoosterTutorial tutorialBoss{};
 CoopActionState coop{};
 // Flagged OFF by default in benchmark/legacy harnesses so HOST_BENCH_CHECKSUM=3329 stays bit-identical;
 // enabled in live play (GameActivity / campaign sessions) to activate Help Up & Cover, Share Egg, and Setup Opening.
 bool enableLiveCoopActions{false};
 void setLiveCoopActions(bool enabled) { enableLiveCoopActions=enabled; }
 bool progressionV2Enabled{false};
 void setProgressionV2(bool enabled) { progressionV2Enabled=enabled; }
 KaedamaState kaedama{};
 unsigned districtShopsTastedMask{0u};
 // AAA Wave 2 Slice 6 + D4 fix: moving-target / Practice Rooster hit banner & persistent scoreboard
 std::string tutorialTargetHitBanner() const {
  if(tutorial.active) {
   std::string out;
   if(arena.lastTargetHitTicks>0 && arena.lastTargetHitPlayer>=0 && arena.lastTargetHitPlayer<12) {
    const unsigned slot=static_cast<unsigned>(arena.lastTargetHitPlayer);
    out="P"+std::to_string(slot+1)+" ("+playerName(slot)+") HIT THE TARGET!";
    if(arena.lastTargetHitCharged) out+=" (CHARGED!)";
   }
   int totalHits=0;
   for(int c:arena.targetHitCounts) totalHits+=c;
   if(totalHits>0) {
    if(!out.empty()) out+="\n";
    out+="Target Scoreboard:";
    for(unsigned i=0;i<12;++i) {
     if(arena.targetHitCounts[i]>0) {
      out+=" "+playerLabel(i)+"="+std::to_string(arena.targetHitCounts[i]);
     }
    }
   }
   return out;
  }
  if(tutorialBoss.active && tutorialBoss.lastHitTicks>0 && tutorialBoss.lastHitPlayer>=0 && tutorialBoss.lastHitPlayer<12) {
   const unsigned slot=static_cast<unsigned>(tutorialBoss.lastHitPlayer);
   return "P"+std::to_string(slot+1)+" ("+playerName(slot)+") HIT THE PRACTICE ROOSTER!";
  }
  return "";
 }
 std::string fieldManualHudText(unsigned presence) const {
  const unsigned humanMask=((presence&~companions.mask)&4095u)!=0u?((presence&~companions.mask)&4095u):(presence&4095u);
  std::string out=tutorialText(tutorial,humanMask,companions.crewEnabled);
  const std::string banner=tutorialTargetHitBanner();
  if(!banner.empty()) out+="\n"+banner;
  return out;
 }
 ShopBuffKind activeShopBuff{ShopBuffKind::None};
 int activeShopBuffTicks{0};
 // AAA Wave 2 Slice 9: Ajitama Accuracy Challenge, floating co-op emotes & Chef's Special modifiers
 TargetChallenge targetChallenge{};
 CoopEmotes coopEmotes{};
 BossModifier bossModifier{BossModifier::Standard};
 // Endgame doors audit: the Chef's Special latched for the live sparring
 // rematch only. bossModifier is the player's standing selection (R3 at a
 // sparring venue); it applies and pays only in the rematch it was armed
 // for, never leaking into a first-defeat or Golden order fight.
 BossModifier activeSparringModifier{BossModifier::Standard};
 // Complete-Game Cohesion (Phases 1.2 - 5): default false in bare host Session{}
 // so legacy unit tests & HOST_BENCH_CHECKSUM=3329 stay bit-identical; enabled in Android initialize().
 bool completeGameMode{false};
 ContextualTipsState contextualTips{};
 int targetChallengeCrownPlayer{-1};
 std::array<bool,12> rematchModHeld{};
 void setCompleteGameMode(bool enabled) {
  completeGameMode=enabled;
  meal.tabNavEnabled=enabled;
 }
 void startFieldManual(unsigned presence) {
  tutorialBoss.active=false;
  const unsigned humanMask=((presence&~companions.mask)&4095u)!=0u?((presence&~companions.mask)&4095u):(presence&4095u);
  tutorial.begin(humanMask,arena,completeGameMode);
 }
 // Gate-less Tier A (Boss decision 2026-12-15): open streets are
 // walk-through by default everywhere, host and Android alike. The
 // field is kept for the accessibility JNI surface (signature
 // unchanged) but no longer gates crossing: pushing through an open
 // arch mouth to the seam crosses, no Confirm press required.
 // Hold-to-Mash stays an accessibility option, default false.
 bool autoCrossOpenStreets{true};
 bool holdToMash{false};
 std::array<std::uint64_t,kBossCount> openWorldBestTicks{};
 std::string dailyChalkboardText() const {
  // Cookable means the cooking modal would offer today's broth: owned
  // by some loadout, or the house Chintan lesson (cooking.h).
  const auto spec=computeDailySpecial(clock.day,bossProgress);
  const int idx=ingredientIndex(spec.brothId);
  bool cookable=std::string_view(spec.brothId)=="chintan_broth";
  if(!cookable && idx>=0) for(const auto& l:loadouts)
   if((l.ownedIngredients&(1u<<static_cast<unsigned>(idx)))!=0) { cookable=true; break; }
  const int bountyXp=spec.bountyBoss==BossId::Count?-1:effectiveXpGrant(bossVictoryXp(spec.bountyBoss,kaedama.tier,false),false);
  std::string board=formatDailyChalkboard(clock.day,bossProgress,kaedama,cookable,effectiveXpGrant(kDailyBrothBonusXp,false),bountyXp);
  // The day's counter regular is only named on Talk otherwise, so a
  // player who never talks again never learns one is waiting. The
  // chalkboard at the counter lists them while they wait.
  if(dailyRegularWaiting()) { board+="\n"; board+=dailyRegularWaitingLine(); }
  return board;
 }
 // The counter offer derives from campaign state each time it is read:
 // Kaedama appears only once Susano has fallen, so the secret cycle is
 // never named at the counter before the epilogue reveals it.
 // The counter's Talk row follows Mabel's order: before her bowl it is
 // her own ask (restaurant.h actionLabel); after it, the row names
 // today's counter regular and their order, or says they have eaten.
 void syncCounterTalkLabel() {
  if(customer.orderState!=3) { meal.talkLabel.clear(); return; }
  if(dailyRegularWaiting()) meal.talkLabel="Talk to Mabel; today's regular waits: "+counterRegularOrderHint(clock.day)+" (cook it, then serve it from the Done screen)";
  else meal.talkLabel=std::string("Talk to Mabel (today's regular, ")+dailyCounterRegular(clock.day).name+", has eaten; the next one comes tomorrow)";
 }
 // Once all fourteen seals are in and the final is not yet won, the
 // Fight Again row says it is the opening-strength practice, so a party
 // at the climax does not take it for the final Golden Chicken rematch.
 bool counterFightIsPractice() const { return goldenRematchAvailable(bossProgress) && !bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].defeated; }
 void syncCounterFightLabel() {
  if(counterFightIsPractice()) meal.fightAgainLabel="Practice against the opening Golden Chicken (hunger sets your start; for the final rematch, leave and order The Four-Ajitama Bowl again through the Kuru Kuru Ramen Counter's door)";
  else meal.fightAgainLabel.clear();
 }
 void syncKaedamaOffer() {
  syncCounterTalkLabel();
  syncCounterFightLabel();
  meal.kaedamaOffered=canStartKaedamaCycle(bossProgress);
  const int next=std::min(kMaxKaedamaTier,kaedama.tier+1);
  meal.kaedamaNextTier=next;
  meal.kaedamaNextTitle=kaedamaHeatTitle(next);
  meal.kaedamaNextHpPercent=kaedamaHpScalePercent(next);
  meal.kaedamaNextDamagePercent=kaedamaDamageScalePercent(next);
  if(!meal.kaedamaOffered) meal.disarmKaedama();
 }
 bool startKaedamaCycle(unsigned presence) {
  if(!beginKaedamaCycle(kaedama,bossProgress,quests,domain)) return false;
  story={};
  fortune={};
  winter={};
  hospital={};
  storyQuests.lastMarketVisit=0;
  syncKaedamaOffer();
  progress.changed();
  ambientText="KAEDAMA CYCLE: "+std::string(kaedamaHeatTitle(kaedama.tier))+"! Your levels, mastery, bowls, soy sauces, and Field Guide carry over. Fourteen fresh seals await across Woostah!";
  ambientTextTicks=bannerDwellTicks(ambientText,300,longerPrompts);
  (void)presence;
  return true;
 }
 // Today's counter regular waits once Mabel's own order is satisfied,
 // until someone serves them a bowl that satisfies them today.
 bool dailyRegularWaiting() const { return customer.orderState==3 && customer.lastRegularDay!=clock.day; }
 std::string dailyRegularWaitingLine() const {
  if(!dailyRegularWaiting()) return "";
  const auto& reg=dailyCounterRegular(clock.day);
  return std::string("Today's counter regular: ")+reg.name+", "+reg.role+". "+counterRegularOrderHint(clock.day)+". Cook it and serve it from the Done screen.";
 }
 void serveRegularBowl(unsigned presence) {
  const auto& reg=dailyCounterRegular(clock.day);
  const auto res=serveDailyCounterRegular(presence,lastCookedBroth,lastCookedTare,cooking.evaluation.overall);
  std::string title=std::string(reg.name)+", "+reg.role;
  for(auto& ch:title) ch=static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
  customer.verdict=res.line; customer.verdictTitle=title;
  customer.showVerdict=true; customer.openTalk();
 }
 RegularServeResult serveDailyCounterRegular(unsigned presence,int brothIdx,int tareIdx,int overall) {
  auto res=evaluateDailyRegularServe(clock.day,brothIdx,tareIdx,overall);
  if((presence&4095u)==0u) { res.xpAwarded=0; res.ticketsAwarded=0; return res; }
  if(res.satisfied && customer.lastRegularDay==clock.day) {
   // Paid once per day: a second satisfying bowl claims no reward and
   // says so, instead of reporting awards that were never granted.
   res.xpAwarded=0; res.ticketsAwarded=0;
   res.line=std::string(dailyCounterRegular(clock.day).name)+" already had today's bowl. Come back tomorrow for the next regular.";
   return res;
  }
  if(res.satisfied) {
   customer.lastRegularDay=clock.day;
   customer.regularsServed=std::min(100000,customer.regularsServed+1);
   // Result states the actual grant: effective XP under the Bonus XP
   // buff (awardXp banks it from the nominal amount), tickets the cap
   // actually let through.
   const int nominalXp=res.xpAwarded;
   res.xpAwarded=effectiveXpGrant(nominalXp,false);
   awardXp(presence,nominalXp,false,"Counter regular served");
   res.ticketsAwarded=awardPartyTickets(meal,presence,res.ticketsAwarded);
   res.line+=" (+"+std::to_string(res.xpAwarded)+" XP each, "+ticketGrantPhrase(res.ticketsAwarded)+")";
   progress.changed();
  }
  return res;
 }
 // What claimDaily508BountyIfMatched would pay for beating id today,
 // stated at the rematch spot. "" when id is not today's bounty boss or
 // the bounty is already claimed today.
 std::string rematchBountyLine(BossId id) const {
  const auto spec=computeDailySpecial(clock.day,bossProgress);
  if(id==BossId::Count || spec.bountyBoss!=id || kaedama.lastBountyClaimedDay==clock.day) return "";
  const int xp=effectiveXpGrant(bossVictoryXp(id,kaedama.tier,false),false);
  return "Today's 508 Sparring Bounty: this win also pays +"+std::to_string(xp)+" XP and up to +3 Noodle Tickets each.";
 }
 bool claimDaily508BountyIfMatched(BossId wonId,unsigned presence) {
  if((presence&4095u)==0u) return false;
  const auto spec=computeDailySpecial(clock.day,bossProgress);
  if(spec.bountyBoss==BossId::Count || spec.bountyBoss!=wonId || kaedama.lastBountyClaimedDay==clock.day) return false;
  kaedama.lastBountyClaimedDay=clock.day;
  const int bountyXp=bossVictoryXp(wonId,kaedama.tier,false);
  awardXp(presence,bountyXp,false,"Daily bounty");
  const int bountyGranted=awardPartyTickets(meal,presence,3);
  const auto* def=bossDef(wonId);
  pendingBountyNote="508 Sparring Bounty cleared: "+std::string(def?def->displayName:"Boss")+
   " paid +"+std::to_string(effectiveXpGrant(bountyXp,false))+" XP each and "+ticketGrantPhrase(bountyGranted)+".";
  progress.changed();
  return true;
 }
 BossId rematchableBossAt(unsigned i) const {
  if(i>=12 || world.nearGate(i)) return BossId::Count;
  if(world.area==AreaId::WorcesterCommon && world.nearConvergenceCircle(i) && susanoGateOpen(bossProgress,domain) && bossProgress.susanoDefeated) return BossId::SusanoChicken;
  const BossId spot=bossSpotAt(i);
  if(spot==BossId::Count || spot==BossId::GoldenChicken) return BossId::Count;
  return bossProgress.bosses[static_cast<std::size_t>(spot)].defeated?spot:BossId::Count;
 }
 bool startOpenWorldRematch(BossId id,unsigned presence) {
  // Boss depth 5: sparring is a rematch, so entry carries its own
  // guards instead of trusting the caller. An undefeated boss has
  // no sparring door (the Golden Chicken still needs all fourteen
  // seals, Susano a recorded defeat), a corrupt id starts nothing,
  // and a live fight is never replaced mid-resolution. Refusal
  // mutates nothing.
  if(bossDef(id)==nullptr || (presence&4095u)==0u || regional.has_value()) return false;
  if(!bossProgress.bosses[static_cast<std::size_t>(id)].defeated) return false;
  if(id==BossId::GoldenChicken && !goldenRematchAvailable(bossProgress)) return false;
  if(id==BossId::SusanoChicken && !bossProgress.susanoDefeated) return false;
  const bool allowSpecial=(id==BossId::GoldenChicken || id==BossId::SusanoChicken);
  if(!constructEncounter(id,presence,allowSpecial,true)) return false;
  activeSparringModifier=(completeGameMode && validBossModifier(bossModifier))?bossModifier:BossModifier::Standard;
  if(activeSparringModifier==BossModifier::ExtraSpicy) {
   regional->arena().modifierDealtPercent=125;
   regional->arena().modifierTakenPercent=125;
  }
  auto& r=bossProgress.bosses[static_cast<std::size_t>(id)];
  r.discovered=true; r.encountered=true;
  if(id==BossId::SusanoChicken) {
   bossProgress.susanoAttemptCount=std::min(100000,std::clamp(bossProgress.susanoAttemptCount,0,100000)+1);
   bossProgress.susanoDomainUsedThisAttempt=false;
  }
  // Sparring opens with the boss's rematch line, not the
  // first-fight intro: the boss remembers the party (boss roster
  // depth, 2026-12-09).
  ambientText=std::string("House Sparring Rematch! ")+bossRematchFor(id,partyView(presence));
  ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
  return true;
 }
 bool startPracticeRooster(unsigned presence) {
  if(regional.has_value() || tutorialBoss.active) return false;
  tutorialBoss.start();
  ambientText=PracticeRoosterTutorial::introLine();
  ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
  (void)presence;
  return true;
 }
 std::string practiceRoosterText(unsigned presence) const {
  if(!tutorialBoss.active) return "";
  const auto pv=partyView(presence);
  return tutorialBoss.promptText(pv.total());
 }
 void stepLiveCoopActions(Arena& targetArena,const std::array<Input,12>& in,unsigned effectivePresence) {
  if(!enableLiveCoopActions) return;
  targetArena.combatJuiceEnabled=true;
  if(targetArena.bossHitFlashTicks>0) --targetArena.bossHitFlashTicks;
  for(unsigned i=0;i<12;i++) {
   if(targetArena.grabArcTicks[i]>0) {
    --targetArena.grabArcTicks[i];
    targetArena.players[i].x=std::clamp(targetArena.players[i].x+targetArena.grabArcVx[i],-targetArena.playerHalfWidth(),targetArena.playerHalfWidth());
    targetArena.players[i].z=std::clamp(targetArena.players[i].z+targetArena.grabArcVz[i],-4.5f,5.f);
   }
  }
  coopEmotes.tick();
  // Text depth 4: co-op beat banners overwrote a live intro/callout
  // banner whole at a fixed 90/150 ticks. They ride a live banner
  // (deduped) and dwell on the reading budget like every merge.
  auto announceCoop=[&](const std::string& line,int floorTicks) {
   if(!ambientText.empty() && ambientTextTicks>90) {
    if(ambientText.find(line)==std::string::npos) ambientText+="\n"+line;
    ambientTextTicks=std::max(ambientTextTicks,bannerDwellTicks(ambientText,floorTicks,longerPrompts));
   } else { ambientText=line; ambientTextTicks=bannerDwellTicks(line,floorTicks,longerPrompts); }
  };
  const bool wasFlow=coop.brothFlowActive();
  coop.tickTimers();
  for(unsigned i=0;i<12;i++) {
   targetArena.reviveCoverActive[i]=coop.hasReviveCover(static_cast<int>(i));
   if((effectivePresence&(1u<<i))==0 || !in[i].connected || in[i].cancel) continue;
   auto& p=targetArena.players[i];
   if(p.health<=0) continue;
   if(coop.brothFlowActive()) p.throwCooldown=std::min(p.throwCooldown,0.12f);
   const int sharedTo=coop.tryShareEgg(targetArena,effectivePresence,static_cast<int>(i),in[i].guard,in[i].interact);
   if(sharedTo>=0) {
    announceCoop(playerLabel(i)+" shared an egg with "+playerLabel(static_cast<unsigned>(sharedTo))+"!",90);
   }
   if(in[i].interact && coop.nearestDownedTeammate(targetArena,effectivePresence,static_cast<int>(i))>=0) {
    coop.applyReviveCover(targetArena,effectivePresence,static_cast<int>(i));
    targetArena.reviveCoverActive[i]=true;
   }
   if((p.events&8u)!=0 && targetArena.boss.state==BossState::Telegraph) {
    coop.triggerSetupOpening(static_cast<int>(i));
    coopEmotes.trigger(static_cast<int>(i),CoopEmoteKind::NiceDodge);
    const int bonusPct=(activeSparringModifier==BossModifier::DoubleSetup)?50:kCoopSetupBonusPercent;
    targetArena.teamSetupBonusPercent=bonusPct;
    targetArena.teamSetupCreator=static_cast<int>(i);
    announceCoop("TEAM OPENING +"+std::to_string(bonusPct)+"%!",90);
   }
  }
  if(!wasFlow && coop.brothFlowActive()) {
   announceCoop("BROTH FLOW ACTIVE! Party throws & stagger surging!",150);
  }
  if(activeSparringModifier==BossModifier::SpeedBroth && targetArena.bossStaggerTicks==0 && (targetArena.ticks%20u)==0u) {
   targetArena.bossStaggerMeter=std::min(99,targetArena.bossStaggerMeter+2);
  }
  // Endgame doors audit: a second copy of this block used to overwrite
  // the Double Setup 50% window with the base percent every tick, so
  // Double Setup never actually doubled anything.
  if(coop.setupWindowTicks>0 && coop.setupCreator>=0) {
   targetArena.teamSetupBonusPercent=(activeSparringModifier==BossModifier::DoubleSetup)?50:kCoopSetupBonusPercent;
   targetArena.teamSetupCreator=coop.setupCreator;
  } else {
   targetArena.teamSetupBonusPercent=0;
   targetArena.teamSetupCreator=-1;
  }
 }
 // Picks an undefeated regional boss for an occasional open-gate ambush, or
 // BossId::Count when this gate crossing should be peaceful travel.
 // D-4 (PLAY-SOLO-1): solo players get no open-gate ambushes during Recovery
 // or on the early critical path before Seal 3 (3 seals earned).
 BossId gateAmbushBoss(AreaId from,int side,AreaId dest,unsigned presence=15u) const {
  if(dest==AreaId::Count || dest==AreaId::Market) return BossId::Count; // heading home to the Market is always safe
  if(partyView(presence).humans<=1 && (!progress.openingVictory || sealCount(bossProgress)<3)) return BossId::Count;
  if(gateInteractions<2) return BossId::Count; // first gate crossing stays peaceful
  if(lastGateAmbushAt>0 && (gateInteractions-lastGateAmbushAt)<3) return BossId::Count; // never back-to-back
  const unsigned h=(gateInteractions*2654435761u)^(static_cast<unsigned>(from)*31u)^(static_cast<unsigned>(dest)*17u)^static_cast<unsigned>(side+4);
  const bool roll=((h%4u)==0u) || ((gateInteractions-lastGateAmbushAt)>=4);
  if(!roll) return BossId::Count;
  // Prefer an undefeated regional boss in the destination area, else the current area.
  for(int pass=0;pass<2;pass++) {
   const AreaId targetArea=(pass==0)?dest:from;
   for(int b=0;b<kBossCount;b++) {
    const auto id=static_cast<BossId>(b);
    if(id==BossId::GoldenChicken || id==BossId::SusanoChicken) continue;
    if(bossProgress.bosses[static_cast<std::size_t>(b)].defeated) continue;
    if(bossMapArea(id)==targetArea) return id;
   }
  }
  return BossId::Count;
 }
 // Boss Suite (Batch S1): the real state machine lives in
 // BossSuite (gameplay/boss_suite.h), stepped from the top of
 // step() before the clock, weather, and Domain-day advances, so
 // the suite costs zero world time. exitBossSuite (the JNI) resets
 // the whole Session to defaults, which clears the struct. The
 // three bossSuiteStub fields below are S0-compatibility mirrors
 // of suite.active, the select-screen Dodge latch, and
 // suite.exitRequested: the S0 suite reads them directly, and the
 // bossSuiteExitRequested JNI reads the exit mirror for the Java
 // per-frame exit poll, which is why the sync runs at every suite
 // transition. S1 production code writes the struct and syncs
 // rather than reading the mirrors. The campaign-entry clear
 // resets only the struct and the mirrors, never the session.
 BossSuite suite{};
 bool bossSuiteStub{false};
 bool bossSuiteStubDodgeHeld{false}; // the Back edge latch (host slot only)
 bool bossSuiteStubExitRequested{false}; // Java polls this and finishes after exitBossSuite
 bool phoenixCinematicDone{}; // the Phoenix awakening ran once for the phase 1 to 2 transition
 bool poltriumphCinematicDone{}; // the Poltriumph rebound ran once for the phase 2 to 3 transition
 int phaseCinematicTarget{-1}; // the runtime-targeted player of the active phase cinematic (-1 for group prompts)
 int closeQteCooldown{300}; // Transient; Continue gives five seconds before another proximity event.
 static const CinematicDef& closeQteDef() {
  static const CinematicDef def{"phoenix_close","golden_chicken","proximity","",
   {{QteAction::Dodge,-1,57,0,true}},1,"escape","throw","resume",true};
  return def;
 }
 bool startCloseQte(const std::array<Input,12>& in,unsigned presence) {
  if(closeQteCooldown>0) {--closeQteCooldown;return false;}
  if(cinematicDef || arena.boss.phase!=2 || arena.targetHealth<=0 ||
     (arena.boss.state!=BossState::Approach && arena.boss.state!=BossState::Execute) || arena.ticks%30!=0)return false;
  int target=-1;float nearest=3.24f;
  for(int i=0;i<12;i++)if((presence&(1u<<i)) && in[i].connected && !in[i].cancel && arena.players[i].present && arena.players[i].health>0) {
   const float d=GoldenChicken::distance2(arena.players[i].x,arena.players[i].z,arena.boss.x,arena.boss.z);
   if(d<nearest){nearest=d;target=i;}
  }
  if(target<0 || (arena.boss.random()>>16)%4!=0)return false;
  QtePrompt prompt=closeQteDef().prompts[0];prompt.targetPlayer=target;
  prompt.action=static_cast<QteAction>((arena.boss.random()>>16)%4);
  if(!cinematic.begin(&prompt,1,true))return false;
  cinematic.stopOnMiss=true;cinematicDef=&closeQteDef();phaseCinematicTarget=target;closeQteCooldown=300;return true;
 }
 void applyCloseQteOutcome(const std::array<Input,12>& in,unsigned presence) {
  const int i=phaseCinematicTarget;
  // D2: everDisconnected is sticky across the prompt (H-2), so a player
  // who dropped mid-prompt and reconnected before the window expired is
  // not punished for a failure the disconnect caused. The black-hole
  // caller (applyBlackHoleQteOutcome) already judges the same flag.
  if(cinematic.failed() && !cinematic.disconnectTimeout && i>=0 && i<12 && (presence&(1u<<i)) && in[i].connected && !cinematic.everDisconnected[i] && arena.players[i].health>0) {
   auto& p=arena.players[i];
   int damage=resistantDamage(arena.soy[i],35,true,false,false);
   damage=damage*damageScalePercent(arena.encounterPartySize)/100;
   damage=damage*arena.build[i].bossDamagePercent/100;
   if(arena.garlicMarkTicks>0 && arena.garlicMarkCutsDamage)damage=damage*90/100;
   if(p.charging && arena.build[i].chargeShield)damage=damage*(100-arena.build[i].chargeShieldPercent)/100;
   if(p.guarding){damage/=2;p.events|=kEventGuardBlock;}
   p.health=std::max(0,p.health-damage);p.events|=32|8192;arena.cancelActions(i);
   float dx=p.x-arena.boss.x,dz=p.z-arena.boss.z,d=std::sqrt(dx*dx+dz*dz);
   if(d<.001f){dx=0;dz=1;d=1;}
   p.x=std::clamp(p.x+dx/d*4.f,-arena.playerHalfWidth(),arena.playerHalfWidth());
   p.z=std::clamp(p.z+dz/d*4.f,-4.5f,5.f);
   p.reviveProtectionTicks=30; // One consequence; no flame hit on the return tick.
  }
  if(cinematic.succeeded() && i>=0 && i<12 && (presence&(1u<<i)) && in[i].connected && arena.players[i].health>0) {
   arena.players[i].reviveProtectionTicks=std::max(30,arena.players[i].reviveProtectionTicks);arena.players[i].events|=8;
  }
  cinematicDef=nullptr;cinematic.reset();phaseCinematicTarget=-1;
 }
 // Black hole mash QTE (Boss 2026-11-12): when the phase 2 BlackHole
 // executes, every present player mashes Dodge (Circle by default) to
 // avoid being sucked into the void. Static-local def on the close-QTE
 // pattern (no registry entry: the trigger is a mid-fight attack, not a
 // registry trigger string). Group prompt, judged per player: 12 fresh
 // presses in 150 ticks (2.5 s, Boss device verdict 2026-11-15; the
 // 90-tick first tuning pass did not give enough time to mash). Wrong presses are ignored
 // (the mash rule in qte.h). The arena freezes while the QTE runs, like
 // every other QTE: the pull pauses and resumes when the QTE resolves.
 // Failure downs that player (0 HP) through the existing defeat path;
 // if every player goes down, the existing DEFEAT handoff runs. QTE
 // state is transient; a restore drops the QTE and re-arms the trigger.
 static const CinematicDef& blackHoleQteDef() {
  static const CinematicDef def{"black_hole_mash","golden_chicken","black_hole","",
   {{QteAction::Mash,-1,150,0,false,false,12}},1,"escape","void","resume",true};
  return def;
 }
 bool blackHoleQteFired{}; // transient: the mash QTE already ran for the current well; re-arms when the well clears and on restore
 bool startBlackHoleQte(unsigned presence) {
  if(!arena.boss.blackHoleActive) { blackHoleQteFired=false; return false; }
  if(blackHoleQteFired || cinematicDef!=nullptr) return false;
  if(arena.boss.phase!=2 || arena.boss.state!=BossState::Execute || arena.boss.attack!=BossAttack::BlackHole || arena.targetHealth<=0) return false;
  bool anyone=false;
  for(int i=0;i<12;i++) if((presence&(1u<<i)) && arena.players[i].present && arena.players[i].health>0) anyone=true;
  if(!anyone) return false; // no living player to prompt: the well runs without a QTE and the defeat handoff follows
  QtePrompt prompt=blackHoleQteDef().prompts[0];
  if(!cinematic.begin(&prompt,1,true)) return false; // skipPrelude: the fight IS the prelude (close-QTE pattern)
  cinematicDef=&blackHoleQteDef(); blackHoleQteFired=true; return true;
 }
 void applyBlackHoleQteOutcome(unsigned presence) {
  if(cinematicDef!=&blackHoleQteDef()) return;
  // Per-player judging: a player who failed the mash is sucked into the
  // void (downed, 0 HP). A disconnect-timeout failure is non-lethal for
  // everyone, and a disconnected player is never punished (the QTE
  // contract). H-2 (Grok G-026): a player who disconnected at any point
  // during the prompt is never downed either, even if they reconnected
  // before the deadline: everDisconnected is sticky for the prompt,
  // while the current disconnected flag forgets the suspension on
  // reconnect and would leave only the unfair leftover window.
  // Successful players take nothing; the well keeps pulling for its
  // remaining duration once the freeze lifts.
  if(!cinematic.disconnectTimeout) {
   for(unsigned i=0;i<12;i++) {
    if((presence&(1u<<i))==0 || cinematic.results[i].disconnected || cinematic.everDisconnected[i]) continue;
    if(cinematic.everFailed[i] && arena.players[i].health>0) {
     auto& p=arena.players[i];
     p.health=0; p.events|=32; arena.cancelActions(static_cast<int>(i));
    }
   }
  }
  // M-3 (Grok G-026): set the close-QTE cooldown at resolution, so
  // survivors are not dragged into a back-to-back proximity QTE the
  // moment the freeze lifts. Neither the trigger nor the outcome wrote
  // it before; the restore path already sets 300 the same way.
  closeQteCooldown=300;
  cinematicDef=nullptr; cinematic.reset();
 }
 // Menacing boss cluck (Boss 2026-11-12): a procedural cluck cue on idle
 // windows only (Flight/Approach/Recovery), never during telegraphs, so
 // the sound never competes with telegraph readability. Transient
 // countdown on the closeQteCooldown pattern: it ticks down only in idle
 // states, fires the 65536 events bit (sound only; Java masks it out of
 // haptics), and resets to the 720-tick interval. The first cluck comes
 // after 360 idle ticks so the fight is not silent for minutes.
 int bossCluckCountdown{360};
 // Hardened opening fight (Boss 2026-12-08: "The first boss fight is too
 // easy ... the companions help out too much"). Wing Sweep (Phase 1),
 // the hard Black Hole pull (Phase 2) and the Arena Cluck (Phase 3) run
 // only in the main arena (the opening Golden Chicken fight and the
 // Boss Suite copy of it) and only while this is on. The game turns it
 // on at startup (native.cpp initialize, next to setLiveCoopActions);
 // host fixtures leave it off, so every existing Session test and the
 // bench see the fight exactly as before. The regional rematch is not
 // touched: it runs its own GoldenChicken inside RegionalBossEncounter.
 bool chickenPressure{};
 void setChickenPressure(bool on) { chickenPressure=on; }
 // Callouts are text and shape, never hue (Boss has red-green color
 // vision limits): each names the attack and the counter in words.
 static const char* chickenPressureCallout(BossAttack a) {
  switch(a) {
   case BossAttack::WingSweep: return "WING SWEEP! The wing knocks you flying, then a shock ring spreads.\nHit by the wing? DODGE to break the suck-back.";
   case BossAttack::BlackHole: return "BLACK HOLE! It pulls everyone in.\nWalk out from the rim; DODGE out near the core.";
   case BossAttack::ArenaCluck: return "LOUD CLUCK! The boom shakes the whole arena.\nDODGE as it lands.";
   default: return "";
  }
 }
 void afterChickenPressureStep() {
  if(arena.cluckShakeRequest>0) { camera.shake(arena.cluckShakeRequest,GoldenChicken::kArenaCluckShake); arena.cluckShakeRequest=0; } // reduced motion: shake() is a no-op there
  if(arena.boss.pressureCallout) {
   arena.boss.pressureCallout=false;
   const char* line=chickenPressureCallout(arena.boss.attack);
   if(*line) { const auto merged=mergePressureCallout(ambientText,ambientTextTicks,line,longerPrompts); ambientText=merged.first; ambientTextTicks=merged.second; } // depth 3: never cut a longer banner short
  }
 }
 // Day 3 G3: the objective state machine. Before the opening victory
 // there was one objective (the defeat-path recovery line) and after it
 // there was none at all: explorationGoal() returned "" for the entire
 // rest of the game and the fourteen-seal campaign was never stated
 // anywhere displayed. This is now THE single derivation of "what is
 // next": the guide's first line, the pause menu (placeText), and the
 // map's default destination all read it, so the three surfaces cannot
 // disagree. It is pure over durable saved state (opening, progress,
 // bossProgress, domain, world), so a save/reload reproduces the
 // identical objective.
 // Invariants: the line always names a real, reachable next step; it
 // never names a defeated boss or a locked area; the area always matches
 // the line (the map plots exactly where the line points).
 // Batch E (R3): the None phase is no longer empty. Before the first
 // fight outcome the line names the current opening step, derived from
 // the opening stage alone (openingGuidanceLine), and the area is the
 // Market, where every opening step happens. The phase stays None: no
 // campaign objective exists yet, and the A7 default still reads the
 // phase, not the line.
 enum class ObjectivePhase { None, Recovery, NextSeal, GoldenRematch, DomainCharge, Convergence, SusanoGate, Complete };
 struct ObjectiveState { ObjectivePhase phase{ObjectivePhase::None}; BossId seal{BossId::Count}; AreaId area{AreaId::Count}; };
 ObjectiveState objectiveState() const {
  ObjectiveState o;
  if(!progress.openingVictory) {
   if(progress.defeats<=0) { o.area=AreaId::Market; return o; } // None: the opening step names the next move (openingGuidanceLine); the Market is where every opening step happens. Midgame depth 5: a corrupt negative count never fabricates the Recovery errand
   o.phase=ObjectivePhase::Recovery;
   // Boss 2026-11-15: after losing the first boss, the next step is
   // world building, not another boss fight. Geno's errand sends the
   // party to Miss Ramen on Southbridge Street to finish the tour, by the
   // unguarded west route (Market -> Portland Street -> Southbridge
   // Street). The errand is done when the Miss Ramen interior sequence
   // is complete (RTMISSIN, monotonic, already persisted); the
   // destination then returns to the Market for the rematch. No new
   // state: the derivation reads only durable records, so a
   // save/reload reproduces the identical objective.
   o.area=missInterior.sequenceComplete?AreaId::Market:AreaId::SouthbridgeStreet;
   return o;
  }
  // The campaign order is fixed: seals in registry order, then the final
  // Golden rematch, then the Convergence, then the Domain charge spent
  // on the final Golden, then the secret gate, then Susano. Each phase
  // keys on the durable record that proves the previous one is done:
  // GoldenChicken.defeated is set only by the rematch victory (the
  // opening victory records victoryCount, never defeated), and the gate
  // keys on susanoGateOpen, not merely on the Domain being unlocked.
  const auto next=nextSealBoss(bossProgress);
  if(next!=BossId::Count) { o.phase=ObjectivePhase::NextSeal; o.seal=next; o.area=bossMapArea(next); return o; }
  if(!bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].defeated) { o.phase=ObjectivePhase::GoldenRematch; o.area=AreaId::Market; return o; }
  if(!domain.domainUnlocked) { o.phase=ObjectivePhase::Convergence; o.area=AreaId::WorcesterCommon; return o; }
  if(!susanoGateOpen(bossProgress,domain)) { o.phase=ObjectivePhase::DomainCharge; o.area=AreaId::Market; return o; }
  if(!bossProgress.susanoDefeated) { o.phase=ObjectivePhase::SusanoGate; o.area=AreaId::WorcesterCommon; return o; }
  o.phase=ObjectivePhase::Complete; o.area=AreaId::Count; return o;
 }
 // First-hop gate direction from the current area toward the target, or
 // "" when already there or unreachable. The route runs over the full
 // map graph, not just visited areas: the objective may point at an area
 // the player has not visited yet, and the first gate is still the way.
 // D1 (area-access audit): the direction is guard-aware. When a living
 // guard holds the first-hop gate, the line names the requirement
 // instead of directing the player into a shut gate: the route is NOT
 // rerouted around the guard (the guard is the content on the way, and
 // some destinations have no other route), the requirement is stated.
 // C2 spoiler gating, mirroring refreshGateGuards/gatePrompt: a
 // discovered guard is named, an undiscovered one stays generic, and
 // the first living guard is the only one ever named (D2 stays held).
 // B10 (Boss ruling 2026-11-21, option (c)): when the first hop is
 // guarded, the line also names the second route when one exists
 // (alternativeRouteClause below), or says the guard is the only way
 // in when no route avoids the hop at all (the Truffle Tyrant for
 // Norwich, Boss decision 2026-11-11). A guard with a second route is
 // avoidable without fighting it; a guard with none is required.
 // Callers append "."; both guarded forms are complete sentences that
 // take the trailing period exactly like the plain direction.
 // The second-route clause for a guarded first hop (B10, option (c)).
 // `route` is the chosen route into `target`; its first hop is held
 // by a living guard. Returns "" when there is nothing honest to add.
 // A second route is named only over ground the player knows: visited
 // areas plus the objective's own destination (the objective already
 // names it), so the clause never leaks an unvisited area name (B11).
 // The named route is the full hop list in map short names, plus the
 // sentence for the first guard on it, C2-gated exactly like the main
 // guard (discovered named, undiscovered generic, first living guard
 // only). When no second route runs over known ground, the clause
 // stays silent unless NO route avoids the hop at all, even through
 // unvisited ground: then the guard is the only way in and the line
 // says so. A route that exists only through unvisited ground is
 // neither named nor denied. The clause opens its own sentence (". Or
 // take...", 2026-12-09: the old bare " Or" ran into the guarded line
 // as "take the east gate Or take the long way"). Like the guarded
 // forms, it carries no trailing period: the caller appends ".".
 std::string alternativeRouteClause(AreaId target,const ObjectiveRoute& route) const {
  if(route.path.size()<2) return "";
  const unsigned known=world.visited|(1u<<static_cast<unsigned>(target));
  const auto alt=districtObjectiveRoute(target,known,route.path[1]);
  if(alt.path.size()>=2) {
   BossId altGuard=BossId::Count; std::size_t hop=0;
   for(std::size_t i=0;i+1<alt.path.size();i++) {
    altGuard=hopOriginGuard(alt.path[i],alt.path[i+1],bossProgress,openRecoveryMarketReturn());
    if(altGuard!=BossId::Count) { hop=i; break; }
   }
   if(altGuard==BossId::Count) return ""; // unreachable: while the chosen route is guarded, no unguarded route exists, so any second route is guarded too
   std::string via;
   for(std::size_t i=0;i<alt.path.size();i++) { if(i>0) via+=" -> "; via+=areaShortNameView(alt.path[i]); }
   const int side2=mapHopSide(alt.path[hop],alt.path[hop+1]);
   std::string out=". Or take the long way: "; out+=via; out+=". ";
   if(bossProgress.bosses[static_cast<std::size_t>(altGuard)].discovered) {
    out+="The "; out+=bossShortNameView(altGuard); out+=" guards the ";
   } else out+="A boss guards the ";
   out+=gateSideWord(side2); out+=" gate in "; out+=areaShortNameView(alt.path[hop]);
   // Pigs depth 2: an optional pig guarding the long way reads
   // optional there too (no trailing period; the caller appends it).
   if(bossIsOptionalPig(altGuard)) out+="; the house challenge is optional, no seal hangs on it";
   return out;
  }
  const auto anyAlt=districtObjectiveRoute(target,(1u<<static_cast<unsigned>(AreaId::Count))-1u,route.path[1]);
  if(anyAlt.path.size()<2) return ". There is no other way in";
  return "";
 }
 // withArrivalWarning=false gives the bare direction for a caller that
 // continues the sentence itself (Geno's quoted errand line).
 std::string firstGateDirection(AreaId target,bool withArrivalWarning=true) const {
  if(target==AreaId::Count || target==world.area) return "";
  const auto route=districtObjectiveRoute(target);
  if(route.path.size()<2) return "";
  const auto next=route.path[1];
  const auto& def=kAreas[static_cast<std::size_t>(world.area)];
  int side=0; const char* via="";
  if(next==def.east) side=1;
  else if(next==def.west) side=-1;
  else if(next==def.south) { side=-2; via=def.southStreet?def.southStreet:""; }
  else if(next==def.north) { side=2; via=def.northStreet?def.northStreet:""; }
  else return "";
  const char* sideWord=gateSideWord(side);
  std::string take="take the "; take+=sideWord; take+=" gate"; take+=gateStreetClause(via,next);
  // Arrival warning (finishability batch, Boss 2026-12-09): the old
  // pocket warning keyed on an area whose every exit was guarded,
  // which never occurs on the twelve-area map, so it never fired.
  // It now keys on the arrival guard: a living boss holding the far
  // side of this gate (Market east into the Titan's Canal, Kelley
  // north into the Chalk Comb's Common), waiting just inside. The
  // warning rides every form when the guarded district is the
  // destination itself (a through-route hop does not warn); callers
  // append "." exactly as before. The warning is its own sentence
  // (2026-12-09: the bare join read "Take the east gate A boss waits
  // just inside" on the first seal's objective line) and follows the
  // direct-route instruction it is about, before any long-way clause.
  // Pigs depth 2: a pig waiting inside is an optional house
  // challenge, not a mandatory fight on arrival. Semicolon join
  // keeps the goal sentence-per-line count unchanged.
  const std::string arrivalWarn=(withArrivalWarning && route.path.size()==2 && route.firstArrivalGuard!=BossId::Count)?std::string(". A boss waits just inside")+(bossIsOptionalPig(route.firstArrivalGuard)?"; the house challenge is optional, no seal hangs on it":"")+". Press Square to return to the Market if you need to leave":"";
  const auto guard=streetGateGuard(world.area,side);
  if(guard==BossId::Count) { std::string out="Take the "; out+=sideWord; out+=" gate"; out+=gateStreetClause(via,next); out+=arrivalWarn; return out; }
  std::string line;
  if(bossProgress.bosses[static_cast<std::size_t>(guard)].discovered) {
   line="Defeat the "; line+=bossShortNameView(guard); line+=", guarding the ";
  } else line="A boss guards the ";
  line+=sideWord; line+=" gate here "; line+=areaShortPhrase(world.area);
  line+=bossProgress.bosses[static_cast<std::size_t>(guard)].discovered?", then ":". Defeat it first, then ";
  line+=take;
  // Pigs depth 2: the pigs guard gates but no seal hangs on them;
  // the direction must not read as a required campaign step. No
  // trailing period: arrivalWarn/alternative/caller supplies it.
  if(bossIsOptionalPig(guard)) line+="; the house challenge is optional, no seal hangs on it";
  line+=arrivalWarn; line+=alternativeRouteClause(target,route);
  return line;
 }
 // Scooter objective pointer (Boss 2026-12-08): while any present
 // player rides, the guide names the cardinal direction of the first
 // gate toward the current objective, derived from the same
 // objectiveState + objectiveRoute the objective line and the map
 // read, so the scooter can never point somewhere the objective does
 // not. Side codes match gateSideWord: -1 west, +1 east, -2 south,
 // +2 north, 0 when the objective is here or there is none. The
 // direction is carried by word, arrow shape, and the gate sentence,
 // never by color alone.
 // Guidance depth 2: the area guidance actually sends the player
 // to. A picked active quest drives the guide head and the map
 // default, so the scooter pointer and the wayfinding arrow read
 // this, not the pure campaign area; otherwise the pointer aimed
 // at the campaign gate while the objective line named the quest.
 // Recovery keeps the campaign area (the pick is dormant there),
 // and a pick without an area falls back to the campaign area.
 AreaId effectiveObjectiveArea() const {
  const auto o=objectiveState();
  if(o.phase==ObjectivePhase::Recovery) return o.area;
  const int pick=validatedActiveQuest();
  if(pick<0) return o.area;
  const auto resolution=resolveActiveQuest(pick,derivationInputs(),&bossProgress,true);
  return resolution.resolved.area==AreaId::Count?o.area:resolution.resolved.area;
 }
 int objectiveGateSide() const {
  if(!world.areaValid()) return 0; // guidance depth 5: corrupt area, no fabricated gate
  const AreaId target=effectiveObjectiveArea();
  if(target==AreaId::Count || target==world.area) return 0;
  const auto route=districtObjectiveRoute(target);
  if(route.path.size()<2) return 0;
  const auto next=route.path[1];
  const auto& def=kAreas[static_cast<std::size_t>(world.area)];
  if(next==def.east) return 1;
  if(next==def.west) return -1;
  if(next==def.south) return -2;
  if(next==def.north) return 2;
  return 0;
 }
 std::string scooterObjectiveLine(unsigned presence) const {
  // Guidance depth 4: suite mode names its own next step in the
  // guide goal; a campaign scooter pointer under it contradicts it.
  if(suite.active) return "";
  if(!world.exploring) return ""; // depth 6: no pointer at the counter or in a fight, whatever a corrupt riding flag says
  if(!world.areaValid()) return ""; // guidance depth 5: corrupt area, no pointer
  if(world.inTechnocopia()) return ""; // scooters stay outside; a corrupt indoor riding state gets no pointer (depth 5)
  int rider=-1;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && world.scooters[i].owned && world.scooters[i].riding) { rider=static_cast<int>(i); break; } // depth 6: an unowned "ride" is corrupt and gets no pointer
  if(rider<0) return "";
  const auto o=objectiveState();
  const AreaId target=effectiveObjectiveArea();
  if(target==AreaId::Count) return "";
  if(target==world.area) {
   // Same district (traversal refinement 2026-12-09): "objective is
   // here" gave no direction across a whole district. Point at the
   // same wayfinding waypoint the native arrow reads, eight-way by
   // word and arrow shape, so text and arrow cannot disagree.
   float wx=0.f,wz=0.f;
   if(wayfindingWaypoint(wx,wz)) {
    const float dx=wx-world.walkers[static_cast<std::size_t>(rider)].x;
    const float dz=wz-world.walkers[static_cast<std::size_t>(rider)].z;
    if(!std::isfinite(dx) || !std::isfinite(dz)) return ""; // no direction or "here" claim from a corrupt position (depth 5)
    if(std::hypot(dx,dz)>2.f) {
     static constexpr const char* kWords[8]={"EAST","NORTH-EAST","NORTH","NORTH-WEST","WEST","SOUTH-WEST","SOUTH","SOUTH-EAST"};
     static constexpr const char* kArrows[8]={">","^>","^","<^","<","<v","v","v>"};
     const double ang=std::atan2(-static_cast<double>(dz),static_cast<double>(dx));
     int sector=static_cast<int>(std::floor((ang+3.141592653589793/8.0)/(3.141592653589793/4.0)));
     sector=((sector%8)+8)%8;
     return "Scooter -> objective: "+std::string(kWords[sector])+" "+kArrows[sector]+" "+std::string(areaShortPhrase(world.area))+".";
    }
   }
   return "Scooter -> objective is here "+std::string(areaShortPhrase(world.area))+".";
  }
  // Guidance depth 3: when the guide routes the party home by
  // Collect retreat (Recovery post-tour anywhere outside the
  // Market, or pre-tour where the first hop is guarded), the
  // scooter pointer names that same return instead of directing
  // the rider at a gate the guide told them not to walk to. The
  // arrow already suppresses itself in these states; the scooter
  // line now agrees with both.
  if(o.phase==ObjectivePhase::Recovery && !world.inTechnocopia()) {
   bool collect=false;
   if(missInterior.sequenceComplete) collect=true;
   else if(world.area!=AreaId::SouthbridgeStreet && world.area!=AreaId::Market &&
           world.area!=AreaId::PortlandStreet && world.area!=AreaId::QuinsigamondLake) {
    const auto route=districtObjectiveRoute(o.area);
    collect=route.path.size()<2 || route.firstOriginGuard!=BossId::Count;
   }
   if(collect) return "Scooter -> objective: Press Square (Collect) to return to the Market.";
  }
  const int side=objectiveGateSide();
  if(side==0) return "";
  const char* word=side==1?"EAST":side==-1?"WEST":side==-2?"SOUTH":"NORTH";
  const char* arrow=side==1?">":side==-1?"<":side==-2?"v":"^";
  return "Scooter -> objective: "+std::string(word)+" "+arrow+". "+firstGateDirection(target)+".";
 }
 // Intuitiveness (F7): the whole route gate by gate, composed from
 // objectiveRoute's path and each hop's gate side, for lines that
 // name the full route (the Geno lesson). Derived, never restated:
 // "Take the west gate to Portland Street, then the south gate to
 // Southbridge Street". "" when no route or already there.
 std::string routeGateText(AreaId target) const {
  if(target==AreaId::Count || target==world.area) return "";
  const auto route=districtObjectiveRoute(target);
  if(route.path.size()<2) return "";
  std::string out;
  for(std::size_t hop=0;hop+1<route.path.size();hop++) {
   const auto& def=kAreas[static_cast<std::size_t>(route.path[hop])];
   const auto next=route.path[hop+1];
   int side=0;
   if(next==def.east) side=1;
   else if(next==def.west) side=-1;
   else if(next==def.south) side=-2;
   else if(next==def.north) side=2;
   else return "";
   if(hop==0) out+="Take the "+std::string(gateSideWord(side))+" gate to "+areaShortName(next);
   else out+=", then the "+std::string(gateSideWord(side))+" gate to "+areaShortName(next);
  }
  return out;
 }
 // F11 direction clause for the endgame objective lines: from the
 // Technocopia interiors the hop is the exit plus the first gate from
 // Portland Street (the interior has no street gate, so a direction
 // computed from here would be empty and the line would end ". .");
 // elsewhere it is the first gate from here. "" when already in the
 // target area. Includes its trailing period when non-empty.
 std::string directionClause(AreaId target) const {
  if(target==world.area) return "";
  if(world.inTechnocopia()) {
   // RT-12 travel consistency (Grok Bot, 2026-12-14): the Portland
   // hop used the guard-blind mapRoute (firstHopGateText), so while
   // the Rail Conductor, Census Hen or Lantern Fowl still lived the
   // line sent the player out to a guarded east or west gate, while
   // the route planner went round by the south gate. Use the same
   // guard-aware direction the outdoor guide uses, computed as if
   // standing on Portland Street.
   // Computed as if standing on Portland Street, without touching
   // world.area (this method is const): the guard-aware route from
   // Portland, and its first gate named the way firstGateDirection
   // names it.
   std::string dir;
   {
    const auto route=objectiveRoute(AreaId::PortlandStreet,target,bossProgress);
    if(target!=AreaId::PortlandStreet && route.path.size()>=2) {
     const auto next=route.path[1];
     const auto& def=kAreas[static_cast<std::size_t>(AreaId::PortlandStreet)];
     int side=0; const char* via="";
     if(next==def.east) side=1;
     else if(next==def.west) side=-1;
     else if(next==def.south) { side=-2; via=def.southStreet?def.southStreet:""; }
     else if(next==def.north) { side=2; via=def.northStreet?def.northStreet:""; }
     if(side!=0) {
      const char* sideWord=gateSideWord(side);
      std::string take="take the "; take+=sideWord; take+=" gate"; take+=gateStreetClause(via,next);
      const std::string arrivalWarn=(route.path.size()==2 && route.firstArrivalGuard!=BossId::Count)?std::string(". A boss waits just inside")+(bossIsOptionalPig(route.firstArrivalGuard)?"; the house challenge is optional, no seal hangs on it":""):std::string();
      const auto guard=livingGateGuard(AreaId::PortlandStreet,side,bossProgress);
      if(guard==BossId::Count) { dir="Take the "; dir+=sideWord; dir+=" gate"; dir+=gateStreetClause(via,next); dir+=arrivalWarn; }
      else {
       if(bossProgress.bosses[static_cast<std::size_t>(guard)].discovered) { dir="Defeat the "; dir+=bossShortNameView(guard); dir+=", guarding the "; }
       else dir="A boss guards the ";
       dir+=sideWord; dir+=" gate here "; dir+=areaShortPhrase(AreaId::PortlandStreet);
       dir+=bossProgress.bosses[static_cast<std::size_t>(guard)].discovered?", then ":". Defeat it first, then ";
       dir+=take;
       if(bossIsOptionalPig(guard)) dir+="; the house challenge is optional, no seal hangs on it";
       dir+=arrivalWarn;
      }
     }
    }
   }
   if(dir.empty() && world.area==AreaId::TechnocopiaResearch && target==AreaId::TechnocopiaLobby) return "Take the elevator down to the lobby.";
   if(dir.empty()) return world.area==AreaId::TechnocopiaResearch?"Take the elevator down to the lobby. Exit to Portland Street.":"Exit to Portland Street.";
   if(dir[0]>='A' && dir[0]<='Z') dir[0]=static_cast<char>(dir[0]-'A'+'a');
   if(world.area==AreaId::TechnocopiaResearch) return "Take the elevator down to the lobby. Exit to Portland Street, then "+dir+".";
   return "Exit to Portland Street, then "+dir+".";
  }
  auto dir=firstGateDirection(target);
  if(!dir.empty()) dir+="."; // perf depth 3: append in place, no second string
  return dir;
 }
 // Batch C (R2): the single active objective. The pick is a layer on
 // top of the pure campaign derivation (D3 option b): with no pick,
 // explorationGoal and mapDestinationEffective return the campaign
 // derivation byte-identically. The pick fields are transient, never
 // saved, and live next to MapState below.
 QuestDerivationInputs derivationInputs() const { return QuestDerivationInputs{quests,story,hospital,fortune,winter,world}; }
 // The validated pick (quest_active.h rules 1-3), or -1. No phase
 // check: a pick set during Recovery stays valid but dormant.
 int validatedActiveQuest() const { return validateActivePick(ActiveQuestPick{activeQuestPick,activeQuestDefeatsSeen},progress.defeats,derivationInputs()); }
 // Whether the pick drives guidance right now: validated, and the
 // phase is not Recovery (Recovery overrides the pick; the pick goes
 // dormant and reactivates when the phase leaves Recovery).
 bool activeQuestGuidanceActive() const { return objectiveState().phase!=ObjectivePhase::Recovery && validatedActiveQuest()>=0; }
 // Set the pick from the journal cursor (any present player, last
 // pick wins, party-wide: no player argument, no chooser stored, so
 // disconnect can never clear it). Rejects out-of-range quests and
 // quests that are undiscovered or completed; accepts during
 // Recovery (dormant). The defeats count at set time is the defeat
 // generation: any later defeat invalidates the pick on read.
 bool setActiveQuest(int quest) {
  if(quest<0 || quest>=kQuestCount) return false;
  const QuestStageView view=questStageView(quest,derivationInputs());
  if(view.lifecycle!=1 && view.lifecycle!=2) return false;
  activeQuestPick=quest; activeQuestDefeatsSeen=progress.defeats; return true;
 }
 // Clear the pick (Continue/restore path, via the clearActiveQuest
 // JNI). The defeats count is left stale: validation requires a
 // valid pick first, so staleness is harmless.
 void clearActiveQuest() { activeQuestPick=-1; }
 // G-1 Ruling 1 (Boss, 2026-11-18): the Confirm-toggle clear
 // affordance. Confirm on the already-picked journal entry clears
 // the pick. The toggle lives HERE, in its own method, never inside
 // setActiveQuest: the Map bridge calls setActiveQuest and must never
 // clear the pick it just set. The toggle compares against the
 // VALIDATED pick, so it agrees with the journal [ACTIVE] marker: a
 // dormant Recovery pick still toggles (it validates), while a
 // defeat-stale pick does not (it shows no marker, so Confirm
 // re-picks it fresh). Returns true when the pick changed (cleared
 // or newly set), false when the quest was rejected (the same
 // rejections as setActiveQuest).
 bool toggleActiveQuest(int quest) {
  if(quest>=0 && validatedActiveQuest()==quest) { clearActiveQuest(); return true; }
  return setActiveQuest(quest);
 }
 // Batch E (R3): the pre-victory guidance line. The None phase yields
 // one short line naming the current opening step, derived from the
 // opening stage in the durable RTOPEN record alone, so the guide
 // head, the pause place line, and the map default destination agree
 // from the first minute. It never names the tutorial offer: the
 // offer is transient (tutorialOfferDue reads the undecided flag,
 // which a Continue resets), so a durable line naming it would lie
 // after the offer was answered. The offer line itself rides the
 // arrival text, where the transient predicate already gates it.
 // No boss name appears: the fight lines say only "fight".
 std::string openingGuidanceLine() const {
  if(opening.arrivalActive()) return "Next: Press Confirm (X) to finish the arrival story, then go inside and find the counter.";
  switch(opening.stage) {
   case OpeningStage::OutsideMarket: return "Next: Walk through the lit center doorway into the Market.";
   case OpeningStage::InsideMarket: return "Next: Walk to the ramen counter at the far end and press Confirm (X) to order.";
   case OpeningStage::Dialogue: return opening.line>=0 && opening.line<kOpeningLineCount && kOpeningScript[static_cast<std::size_t>(opening.line)].choices>0?"Next: Order at the counter. Left stick up/down to choose, press Confirm (X) to answer.":"Next: Order at the counter. Press Confirm (X) to continue.";
   case OpeningStage::Entrance: return "Next: Square picks up eggs, R1 throws, Circle dodges, hold R2 to charge, L1 guards. Then fight.";
   case OpeningStage::Fight: return "Next: Fight.";
  }
  return "Next: Fight.";
 }
 // Intuitiveness (F1): the Recovery campaign objective as journal and
 // map surfaces read it. One derivation (objectiveState), no record,
 // no persisted state: the journal entry and map marker synthesize
 // from this while the phase is Recovery, so they cannot drift from
 // the guide head.
 bool recoveryObjectiveActive() const { return objectiveState().phase==ObjectivePhase::Recovery; }
 // Midgame depth 4: the journal's synthesized campaign entry covers
 // the seal campaign too, not only Recovery. Through seals 4-10 the
 // journal showed counts alone (and "No quests discovered yet" with
 // no quest found) while the guide named the next seal, and the
 // journal cursor had no campaign line. The entry body is
 // explorationGoal, so it stands down while a picked quest drives
 // that line (the pick has its own journal entry) and in suite mode
 // (the suite names its own step). Recovery keeps its entry exactly
 // as before: the pick is dormant there.
 bool campaignJournalActive() const {
  if(suite.active) return false;
  const auto phase=objectiveState().phase;
  if(phase==ObjectivePhase::Recovery) return true;
  // Midgame depth 5: every campaign phase past the opening keeps
  // the entry, not only NextSeal. Past the last seal the journal
  // fell back to counts and "No quests discovered yet" while the
  // guide named the rematch, the ritual, the charge, and the gate.
  return phase!=ObjectivePhase::None && validatedActiveQuest()<0;
 }
 std::string recoveryObjectiveShort() const {
  if(!recoveryObjectiveActive()) return "";
  return missInterior.sequenceComplete?"Prepare at the Market counter for the rematch":"Cook the #812 at Miss Ramen";
 }
 // The storm ride's guide line: bowls left, the clock, the next doorway
 // (the rally first when chosen), and the gate toward it.
 std::string stormRunGoal() const {
  const int left=kStormBowls-stormRun.deliveredCount();
  std::string line="Noodles in the Storm: "+std::to_string(left)+(left==1?" bowl":" bowls")+" left, hot for "+stormClock(stormRun.secondsLeft())+".";
  const StormSpot* next=stormRun.nextStop();
  if(next==nullptr) return line;
  if(stormRun.rallyPending()) {
   line+=" Rally the neighbors: stand at "+std::string(next->who)+" while they gather";
   if(stormRun.rallyTicks>0) line+=" ("+std::to_string((kStormRallyHoldTicks-stormRun.rallyTicks+59)/60)+" s more)";
   line+=".";
  } else line+=" Next: "+std::string(next->who)+", "+areaShortName(next->area)+".";
  const std::string clause=directionClause(next->area);
  if(!clause.empty()) line+=" "+clause;
  return line;
 }
 // The march's guide line: where it is going, whether it is keeping up,
 // its spirit, and the gate toward the next stop.
 std::string eggVenueLine(const EggVenue& v) const {
  if(v.area==AreaId::Count) return "a chicken's restaurant";
  const auto* def=v.chicken!=BossId::Count?bossDef(v.chicken):nullptr;
  if(def!=nullptr) return std::string(def->displayName)+"'s restaurant "+areaShortPhrase(v.area);
  return std::string("the ramen shop ")+areaShortPhrase(v.area);
 }
 std::string eggMarchGoal() const {
  std::string line="Fourth Egg Syndrome: lead the march to "+eggVenueLine(eggMarch.venue)+". Spirit "+std::to_string(eggMarch.spiritPercent())+"%.";
  if(!eggMarch.following) {
   line+=eggMarch.area==world.area?" The march stopped: go back to them.":" The march is still in "+std::string(areaShortName(eggMarch.area))+": go back for them.";
   return line;
  }
  if(eggMarch.atVenue) {
   line+=eggMarch.venue.chicken!=BossId::Count?" Press Confirm to face the chicken, or hold here for the speech":" Hold here for the speech";
   line+=" ("+std::to_string((kSpeechTicks-eggMarch.speechTicks+59)/60)+" s).";
   return line;
  }
  const std::string clause=directionClause(eggMarch.venue.area);
  if(!clause.empty() && eggMarch.venue.area!=world.area) line+=" "+clause;
  return line;
 }
 std::string explorationGoal() const {
  // Session A O2 (2026-11-26): the suite pause panel showed campaign
  // copy ("Next: The errand...") because this line read campaign
  // objectives in suite mode. The suite names its own next step.
  if(suite.active) {
   if(suite.screen==SuiteScreen::Results) return "Next: Retry the fight, or return to boss select.";
   if(suite.screen==SuiteScreen::Fight) return "Next: Win the fight.";
   return "Next: Pick a boss to fight.";
  }
  // Noodles in the Storm: the ride owns the guide while the bowls are
  // out, so the next doorway and the clock read first.
  if(stormRun.active) return stormRunGoal();
  // Fourth Egg Syndrome: the march owns the guide while it is out.
  if(eggMarch.active) return eggMarchGoal();
  // Teddy's Pickup: the drill owns the guide while Teddy is calling.
  if(pickup.active) return pickupGoalText(pickup);
  // The pressure test owns the guide while the needle sweeps.
  if(gearTest.active) return gearTestGoalText(gearTest);
  // The Great Chicken Sit-In: the eggs own the guide while they roll.
  if(sitIn.active) return sitInGoalText(sitIn);
  // The Alleyway Chairman: the cat owns the guide while you approach.
  if(chairman.active) return chairmanGoalText(chairman);
  // The Topology of Rain: the drops own the guide while he calls.
  if(rainSurvey.active) return rainSurveyGoalText(rainSurvey);
  if(debateFloor.active) return debateFloorGoalText(debateFloor);
  // The Medicinal Bowl: the bowls own the guide while the trial runs.
  if(medicinalTrial.active) return trialGoalText(medicinalTrial);
  // The Listening Bowl: his week owns the guide while he tells it.
  if(listening.active) return listenGoalText(listening);
  // The Unfinished Table: his memories own the guide while he sits.
  if(unfinishedTable.active) return tableGoalText(unfinishedTable);
  // The Impossible Order: his list owns the guide while he reads it.
  if(tastingRun.active) return orderGoalText(tastingRun);
  // The Fourth Chair: the meal owns the guide while it lasts.
  if(fourthChair.active) return chairGoalText(fourthChair);
  // The Perfect Pressure: the batch owns the guide while it runs.
  if(pressurePanel.active) return panelGoalText(pressurePanel);
  const auto o=objectiveState();
  // Batch C (R2): the picked quest replaces the campaign line until
  // cleared, except in Recovery, where the errand line wins and the
  // pick is dormant. The campaign body below is otherwise untouched,
  // and objectiveState/objectiveArea stay pure campaign.
  if(o.phase!=ObjectivePhase::Recovery) {
   const int pick=validatedActiveQuest();
   if(pick>=0) {
    const auto resolution=resolveActiveQuest(pick,derivationInputs(),&bossProgress,true);
    if(resolution.view.record!=nullptr) {
     // No direction clause without an area: directionClause with a
     // Count area would emit an exit clause from the Technocopia
     // interiors for no destination.
     const std::string clause=resolution.resolved.area==AreaId::Count?"":directionClause(resolution.resolved.area);
     return activeQuestLine(*resolution.view.record,resolution.view,resolution.resolved,clause);
    }
   }
  }
  if(o.phase==ObjectivePhase::None) return openingGuidanceLine();
  if(o.phase==ObjectivePhase::Recovery) {
   // Geno's errand (Boss 2026-11-15): finish the Miss Ramen tour, the
   // other ramen shop with a door the party can walk through. The
   // interior sequence completing is the errand completing; ordering
   // bowls is a separate post-tour menu and is never required. The west route is unguarded at every hop, so the
   // errand never funnels the party into a boss fight; from the
   // guarded east pockets the Collect retreat is the way back, and
   // the Technocopia exit leads to Portland Street. F12: the display
   // lines say "The errand", never the bare name (the Geno lesson
   // itself already carries the full title).
   // M4: the errand place name composes through the target resolver
   // (a directed Circle target: the Miss Ramen door), never from a
   // second copy of the place prose. Directed resolution names the
   // destination even before the area is visited, as the errand
   // lines always have. The route and tour prose below is unchanged,
   // and the errand keeps its existing explorationGoal handling: no
   // campaign record exists until M7.
   const QuestTargetContext errandCtx{&world,&bossProgress,AreaId::Count,true};
   const ResolvedTarget errand=resolveQuestTarget(QuestTarget{TargetKind::Circle,0,1,0,nullptr},errandCtx);
   const std::string errandName=errand.name;
   const std::string errandPlace=errand.name+" "+errand.areaPhrase;
   std::string line;
   if(missInterior.sequenceComplete) {
    // One scene, from the counter you are actually standing in.
    // The old six-step list named every remaining chore at once.
    std::string scene;
    const bool servedMabel=customer.orderState>=3;
    bool hungry=false; bool anyPresent=false;
    for(unsigned i=0;i<12;i++) if((lastPresenceMask&(1u<<i))!=0) { anyPresent=true; if(meal.diners[i].fullness<60) hungry=true; }
    if(!anyPresent) hungry=meal.diners[0].fullness<60;
    if(!servedMabel) {
     if(customer.orderState<=0) scene="Mabel is at the counter. Ask what she wants.";
     else if(customer.orderState==1) scene="Ask Mabel to say the bowl plainly.";
     else scene="Cook Mabel a clear broth with salt tare and serve it.";
     bool midPath=false; for(const auto& c:levels) if(c.level<2 && c.xp>0) midPath=true;
     if(midPath) scene+=cooking.firstBowlDone?" Serving her pays the rest of Level 2.":" Cooking her bowl pays toward Level 2.";
    } else if(hungry) scene="Eat at the counter until you are Satisfied.";
    else scene="The Golden Chicken is in the Market. Challenge it when you want another try.";
    line="Next: The errand is done. ";
    // The phone layout shows no Market legend ("press Collect to open the
    // counter"), so when the scene is at the counter it names the control.
    if(world.area==AreaId::Market && completeGameMode && (!servedMabel || hungry)) line+="Press Square (Collect) to open the ramen counter. ";
    if(world.area!=AreaId::Market) {
     if(shopVisit.active) line+="Step outside. Square returns you to the Market. ";
     else line+="Square returns you to the Market. ";
    }
    line+=scene;
   }
   else if(world.area==AreaId::SouthbridgeStreet) {
    // Wayfinding (re-base): the patch's shorter diner sentence plus
    // the remaining-press counter (audit M2), composed with the live
    // resolver name. The gates still stay shut until the #812 is
    // cooked; the sentence invites June instead of forbidding the
    // street. The "five times outside / five more times inside"
    // prose is subsumed by the counter ("Looks left outside: 5 of 5."
    // fresh).
    // Living Worcester PR4: no click-through examine gate. The
    // diner door admits the party directly; the tour content is
    // optional inspection inside ("Look around the diner").
    // The stay lock still holds the gates. The sentence invites
    // June's cook instead of forbidding the street.
    line="Next: "+errandName+" is the lunch car diner on the west side. Press Confirm (X) to step inside and cook the #812 with June.";
    line+=" June will cook it with you when you step inside.";
   }
   else if(world.area==AreaId::Market || world.area==AreaId::PortlandStreet || world.area==AreaId::QuinsigamondLake) {
    const auto dir=firstGateDirection(AreaId::SouthbridgeStreet);
    line="Next: The errand: cook the #812 at "+errandPlace+". "+dir+".";
   }
   else if(world.inTechnocopia()) line="Next: The errand: cook the #812 at "+errandPlace+". Exit to Portland Street, then take the south gate.";
   else {
    // Recovery detour: when the FIRST hop toward Southbridge is
    // unguarded (Kelley east, Norwich east), point at that gate
    // instead of sending the party back through the Market. Canal and
    // Common still use Collect because the first hop is guarded.
    // First-hop, not whole-route: the patch's literal
    // !route.usesGuardedHop would refuse Norwich, whose LATER hop
    // (Common south, Chalk Comb) is guarded, contradicting the patch's
    // own commit message and Norwich test, which name Norwich east as
    // a detour. The first hop is what the direction names; later hops
    // are re-derived fresh on arrival, so a guarded later hop is
    // named when the party reaches it, never walked into blind.
    const auto route=districtObjectiveRoute(AreaId::SouthbridgeStreet);
    const auto dir=firstGateDirection(AreaId::SouthbridgeStreet);
    if(!dir.empty() && !route.path.empty() && route.firstOriginGuard==BossId::Count)
     line="Next: The errand: cook the #812 at "+errandPlace+". "+dir+".";
    else
     line="Next: The errand: cook the #812 at "+errandPlace+". Press Square (Collect) to return to the Market, then take the west gate to Portland Street and the south gate.";
   }
   // F14 (append only): seals earned before the opening victory stay
   // visible on the Recovery line. Recovery implies !openingVictory,
   // so the seal count is the whole condition here. The phase reorder
   // (NextSeal once seals exist) needs Boss's word and is NOT assumed.
   const int seals=sealCount(bossProgress);
   if(seals>0) line+=" Seals: "+std::to_string(seals)+"/"+std::to_string(kSealCount)+".";
   return line;
  }
  if(o.phase==ObjectivePhase::NextSeal) {
   // M4: the seal target, venue, district, and area phrase all come
   // from the target resolver (a directed BossGate target), never
   // from the registry or the naming tables directly. C2 gating
   // lives in the resolver: an undiscovered seal holder resolves to
   // the generic name, while the district and venue (place prose)
   // still show. Directed resolution names the destination area
   // even before it is visited, as the seal lines always have. The
   // sentence shapes below (F2 remote, F15 in-area) are unchanged.
   const QuestTargetContext sealCtx{&world,&bossProgress,AreaId::Count,true};
   const ResolvedTarget seal=resolveQuestTarget(QuestTarget{TargetKind::BossGate,0,static_cast<int>(o.seal),0,nullptr},sealCtx);
   const bool sealKnown=targetBossDiscovered(sealCtx,o.seal);
   // Perf depth 3: read the resolver fields in place; copying them
   // allocated three strings per guide derivation.
   const std::string& name=seal.name;
   const std::string& district=seal.district;
   const std::string& areaPhrase=seal.areaPhrase;
   // Built in place: the halfway clause pushes the text past the small
   // string buffer, so chained + would allocate once per piece
   // (perf_depth2 guide allocation ceiling).
   std::string sealsText;
   if(sealCount(bossProgress)==kSealCount/2) sealsText.reserve(48);
   sealsText+="Seals "; sealsText+=std::to_string(sealCount(bossProgress)); sealsText+='/'; sealsText+=std::to_string(kSealCount); sealsText+='.';
   appendSealMilestoneClause(sealsText,sealCount(bossProgress));
   sealsText+=' ';
   // Defensive fallback (unreachable for regionals: every seal holder
   // has a venue): the old district-only in-area form.
   if(o.area==world.area && !seal.hasVenue) return std::string("Next: ")+name+(sealKnown?" holds a seal in ":" waits in ")+district+". "+sealsText+"It is here in "+district+". Press Confirm (X) at its ramen shop door to step inside, then walk to the counter and order.";
   if(o.area==world.area) {
    // F15: the venue locates the trigger in-area. The venue names a
    // place, never a boss, so the undiscovered form stays C2-safe.
    // Finishability batch: the action is the PR #29 order flow, and
    // a discovered holder's shop and bowl are named so the player
    // knows exactly where to step in and what to order. An
    // undiscovered holder keeps the generic shop form (C2: PR #29
    // hides shop and bowl until discovery).
    if(sealKnown) {
     const auto& shop=bossShopSpec(o.seal);
     return std::string("Next: ")+name+" holds a seal at the "+seal.venue+", here "+areaPhrase+". "+sealsText+"Walk to the "+seal.venue+" and press Confirm (X) at the door of "+shop.shopName+" to step inside, then walk to the counter and order the "+shop.signatureBowl+".";
    }
    return std::string("Next: ")+name+" waits at the "+seal.venue+", here "+areaPhrase+". "+sealsText+"Walk to the "+seal.venue+" and press Confirm (X) at its ramen shop door to step inside, then walk to the counter and order.";
   }
   // F2: the district plus the navigable area name, so the player
   // need not translate vocabularies against the map. When the
   // district IS the area name (Canal District, Worcester Common,
   // Quinsigamond Lake) the area phrase would repeat it, so the
   // district-only form stands; the dedup verdict comes from the
   // resolver.
   std::string line;
   line.reserve(320); // one allocation for the whole remote line (perf_depth2 guide ceiling)
   line="Next: "; line+=name;
   // When the district is the area name, the tabled area phrase carries
   // the right preposition ("on Portland Street", "in the Canal
   // District", "at Quinsigamond Lake"); a bare "in" read "waits in
   // Portland Street".
   if(seal.districtIsAreaName) { line+=sealKnown?" holds a seal ":" waits "; line+=areaPhrase; }
   else { line+=sealKnown?" holds a seal at ":" waits at "; line+=district; line+=", "; line+=areaPhrase; }
   line+=". "; line+=sealsText;
   // Guidance hardening (2026-12-09): directionClause, not the bare
   // first gate, so from the Technocopia interiors the line names the
   // exit step ("Exit to Portland Street, then take the ... gate.")
   // instead of a bare "Travel to ..." with no way out named. The
   // Travel fallback stays for a genuinely routeless state.
   const auto dir=directionClause(o.area);
   if(dir.empty()) { line+="Travel to "; if(seal.districtIsAreaName) line+=areaPhraseObject(areaPhrase); else { line+=district; line+=", "; line+=areaPhrase; } line+="."; }
   else line+=dir;
   // Midgame pacing: a leg of three or more districts names its
   // length, the visited districts on the way, and an eat/rest stop
   // when one exists, so the longest legs read as journeys with
   // stops instead of one gate at a time.
   line+=longRouteClause(districtObjectiveRoute(o.area).path,world.visited);
   return line;
  }
  if(o.phase==ObjectivePhase::GoldenRematch) {
   if(o.area==world.area) return "Next: All fourteen seals are collected. The final Golden Chicken rematch waits here in the Market. Press Confirm (X) at the door of the Kuru Kuru Ramen Counter to step inside, then walk to the counter and order The Four-Ajitama Bowl again.";
   std::string line="Next: All fourteen seals are collected. Return to the Worcester Public Market, step inside the Kuru Kuru Ramen Counter, and order The Four-Ajitama Bowl again for the final Golden Chicken rematch.";
   const auto clause=directionClause(o.area);
   if(!clause.empty()) line+=" "+clause;
   return line;
  }
  if(o.phase==ObjectivePhase::Convergence) {
   // F7: the purpose (wake the Domain), the seven-bowl structure, and
   // the circle location, so the ritual is playable from guidance
   // alone. F11: the remote direction rides directionClause.
   if(o.area==world.area) return "Next: Begin the Ramen Convergence here at Worcester Common to wake the Domain. Seven bowls at the seven seats of the convergence disc on the east side: walk to each seat and press Confirm to offer its bowl.";
   std::string line="Next: Begin the Ramen Convergence at Worcester Common to wake the Domain. Seven bowls at the seven seats of the convergence disc on the east side.";
   const auto clause=directionClause(o.area);
   if(!clause.empty()) line+=" "+clause;
   return line;
  }
  if(o.phase==ObjectivePhase::DomainCharge) {
   // F1: the charge step names the rematch-again, the spend input, the
   // gate condition, and the spent-charge rest path. The spent variant
   // branches on canUseDomain (unlock + unspent charge): in this phase
   // the Domain is always unlocked, so a false read means spent today.
   // F7: the early-unlock note appends whenever the Domain woke without
   // the ritual (the domain show), so the player is told the ritual is
   // not needed to open the gate. Composed with F1 in this branch.
   std::string line;
   if(!canUseDomain(domain)) {
    // In the Market the line names the Square press that opens the
    // counter (human_path_audit: a counter objective must name its
    // control; inside a shop Square is a no-op, so step out first,
    // as the Recovery line does). Remote parties keep the rest
    // sentence plus the route home; on arrival the Square form shows.
    if(world.area==AreaId::Market) line=std::string("Next: The Domain charge is spent for today. ")+(shopVisit.active?"Step outside first (walk out the south door), then press":"Press")+" Square (Collect) to open the ramen counter and rest until morning to restore it, then order The Four-Ajitama Bowl again at the Kuru Kuru Ramen Counter and press Confirm during the fight to spend it.";
    else {
     line="Next: The Domain charge is spent for today. Rest until morning at the ramen counter to restore it, then order The Four-Ajitama Bowl again at the Kuru Kuru Ramen Counter and press Confirm during the fight to spend it.";
     // Guidance hardening (2026-12-09): the spent-charge line named
     // the counter but never routed a remote party back to it.
     const auto clause=directionClause(AreaId::Market);
     if(!clause.empty()) line+=" "+clause;
    }
   }
   else if(o.area==world.area) line="Next: The Domain is awake. Order The Four-Ajitama Bowl again at the Kuru Kuru Ramen Counter here in the Market, and press Confirm during the fight to spend the Domain charge. Winning with the charge spent opens the secret gate.";
   else {
    line="Next: The Domain is awake. Return to the Worcester Public Market, order The Four-Ajitama Bowl again at the Kuru Kuru Ramen Counter, and press Confirm during the fight to spend the Domain charge. Winning with the charge spent opens the secret gate.";
    const auto clause=directionClause(o.area);
    if(!clause.empty()) line+=" "+clause;
   }
   if(domain.domainUnlocked && !convergence.complete) line+=" The Domain already woke at your first victory, so the Convergence ritual is not needed to open the gate.";
   return line;
  }
  if(o.phase==ObjectivePhase::SusanoGate) {
   // C2: the Susano name shows only once the offer was shown.
   // Guidance depth 2: name the circle and the press, as the
   // Convergence objective does; "face what waits" alone left the
   // player standing in the Common with no action named.
   if(!bossProgress.susanoDiscovered) {
    if(o.area==world.area) return "Next: The secret gate stands open here at Worcester Common. Press Confirm at the convergence circle on the east side to face what waits beyond it.";
    std::string line="Next: The secret gate stands open at Worcester Common. Press Confirm at the convergence circle on the east side to face what waits beyond it.";
    const auto clause=directionClause(o.area);
    if(!clause.empty()) line+=" "+clause;
    return line;
   }
   if(o.area==world.area) return "Next: The secret gate stands open here at Worcester Common. Press Confirm at the convergence circle on the east side to face the Susano Chicken.";
   std::string line="Next: The secret gate stands open at Worcester Common. Press Confirm at the convergence circle on the east side to face the Susano Chicken.";
   const auto clause=directionClause(o.area);
   if(!clause.empty()) line+=" "+clause;
   return line;
  }
  // Endgame polish: completion is a beginning, not a dead end. Name
  // the post-game doors that actually exist: sparring rematches at
  // liberated venues, any optional pigs still standing, and the
  // Kaedama second helping at the Kuru Kuru counter.
  return campaignCompleteLine();
 }
 std::string campaignCompleteLine() const {
  int pigs=0;
  for(const auto id:{BossId::ChashuEmperor,BossId::TonkotsuTitan,BossId::TruffleTyrant})
   if(bossProgress.bosses[static_cast<std::size_t>(id)].defeated) ++pigs;
  std::string line="The crownless bowl is claimed. Fourteen seals, every gate open. Worcester is yours. Post-game: hold Guard + Confirm at any liberated venue for a sparring rematch (R3 arms a Chef's Special), rematch the Golden Chicken at the Market counter";
  if(pigs<3) line+=", challenge the optional pigs";
  line+=", or order Kaedama at the Kuru Kuru counter for a second helping.";
  return line;
 }
 // The completion line runs past compactQuestStep's 170-character cut, so
 // after Susano the HUD Quest line read only "The crownless bowl is claimed.
 // Fourteen seals, every gate open." and never named a thing to do. The HUD
 // step now names one post-game door, picked from what is still open: a
 // waiting counter regular first (a daily event), then the optional pigs,
 // then the untasted district shops, unfound plaques and WooBoxes (reasons
 // to walk the city), and Kaedama last. The journal keeps the full line.
 std::string postGameStepText() const {
  std::string door;
  if(dailyRegularWaiting()) door=std::string("Today's counter regular, ")+dailyCounterRegular(clock.day).name+", waits at the Market ramen counter.";
  else {
   const auto l=worcesterLedger();
   const auto left=[](int have,int total) { return std::max(0,total-std::clamp(have,0,std::max(0,total))); };
   const auto count=[](int n,const char* one,const char* many) { return std::to_string(n)+" "+(n==1?one:many); };
   struct PigDoor { BossId id; const char* venue; const char* district; };
   static constexpr PigDoor kPigDoors[3]={{BossId::ChashuEmperor,"pork house","Kelley Square"},{BossId::TonkotsuTitan,"broth lab","the Canal District"},{BossId::TruffleTyrant,"truffle house","Worcester Common"}};
   const PigDoor* pig=nullptr;
   for(const auto& d:kPigDoors) if(!bossProgress.bosses[static_cast<std::size_t>(d.id)].defeated) { pig=&d; break; }
   if(pig) {
    // C2: an undiscovered pig stays generic.
    const bool known=bossProgress.bosses[static_cast<std::size_t>(pig->id)].discovered;
    door=(known?std::string("The ")+bossShortName(pig->id):std::string("An optional pig"))+" still holds the "+pig->venue+" in "+pig->district+".";
   }
   else if(const int shops=left(l.shopsTasted,l.shopsTotal); shops>0) door=count(shops,"district ramen shop is","district ramen shops are")+" still untasted. Your Ramen Passport tracks them.";
   else if(const int plaques=left(l.plaquesFound,l.plaquesTotal); plaques>0) door=count(plaques,"Worcester plaque is","Worcester plaques are")+" still unfound around the city.";
   else if(const int boxes=left(l.wooBoxesFound,l.wooBoxesTotal); boxes>0) door=count(boxes,"WooBox is","WooBoxes are")+" still hidden around the city.";
   else door="Order Kaedama at the Kuru Kuru counter for a second helping.";
  }
  return "Worcester is yours. "+door+" More: Pause > Quest Journal.";
 }
 bool showsPostGameStep(const std::string& goal) const {
  return objectiveState().phase==ObjectivePhase::Complete && goal==campaignCompleteLine();
 }
 // Batch E (R3): the victory handoff, the symmetric counterpart of
 // the defeat lesson. The defeat path ends by naming Miss Ramen and
 // the route; the victory path ends here, naming the counter first
 // and then the first seal venue. It shows only while the campaign
 // is in the NextSeal phase and the counter has never been visited
 // (Narrative.visits is the durable counter-visit count): a player
 // who already knows the counter needs no ordering, and a player
 // who won first try reads the counter step before the seal step.
 // The seal place terms come from the SAME resolver call the
 // NextSeal branch above makes (a directed BossGate target), so the
 // venue, district, and area phrase are the NextSeal terms by
 // construction, including for an undiscovered holder, whose place
 // prose the objective already shows post-victory. The handoff
 // never names the holder: the objective line carries the holder
 // (generic while undiscovered), and this line carries the order.
 // One derivation, three views: the guide head (below), the
 // results screen (the progressText JNI appends it), and the fight
 // speakable (voiceFightText). Pure over durable state.
 std::string victoryHandoffText() const {
  const auto o=objectiveState();
  if(o.phase!=ObjectivePhase::NextSeal || story.visits>0) return "";
  const QuestTargetContext sealCtx{&world,&bossProgress,AreaId::Count,true};
  const ResolvedTarget seal=resolveQuestTarget(QuestTarget{TargetKind::BossGate,0,static_cast<int>(o.seal),0,nullptr},sealCtx);
  if(!seal.resolved || seal.district.empty()) return "First, visit the ramen counter.";
  const bool here=o.area==world.area;
  if(world.area==AreaId::Market) {
   if(o.area==AreaId::Market && seal.hasVenue) return "First, visit the ramen counter. Then walk to the "+seal.venue+" and press Confirm (X) at its ramen shop door to step inside, then walk to the counter and order.";
   // A district that is the area name goes by the area phrase without
   // its preposition, so the Canal keeps its article ("go to the Canal
   // District").
   std::string place=seal.districtIsAreaName?areaPhraseObject(seal.areaPhrase):seal.district+", "+seal.areaPhrase;
   std::string line="First, visit the ramen counter. Then go to "+place+".";
   const auto dir=firstGateDirection(o.area);
   if(!dir.empty()) line+=" "+dir+".";
   // Opening depth 2: the remote form teaches the same order flow
   // as the in-area line, so the first seal never assumes a shop
   // entry the player has not been told about. Venue is place
   // prose; the undiscovered holder and bowl stay hidden.
   if(seal.hasVenue) { line+="\nWalk to the "; line+=seal.venue; line+=" and press Confirm (X) at its ramen shop door to step inside, then walk to the counter and order."; }
   return line;
  }
  if(here && seal.hasVenue) return "First, return to the Market and visit the ramen counter. Then walk to the "+seal.venue+" and press Confirm (X) at its ramen shop door to step inside, then walk to the counter and order.";
  std::string line;
  line.reserve(80+seal.district.size()+seal.areaPhrase.size());
  line="First, return to the Market and visit the ramen counter. Then go to ";
  if(seal.districtIsAreaName) line+=areaPhraseObject(seal.areaPhrase);
  else { line+=seal.district; line+=", "; line+=seal.areaPhrase; }
  line+='.';
  if(seal.hasVenue) { line+="\nWalk to the "; line+=seal.venue; line+=" and press Confirm (X) at its ramen shop door to step inside, then walk to the counter and order."; }
  return line;
 }
 // Batch E (R3), generalized by the teach batch (H-FH-2, M7(c)): the
 // counter-visit next-step lines for the arc quests 0-3, one line per
 // quest while it is Active, naming what to do next and where. The
 // lines come from the shared questNextStepLine helper
 // (quest_markers.h), so the counter view and the journal render the
 // same "<title>: <objective>" lines byte-identically: the title and
 // the current stage objective come from questObjectiveText (the stage
 // objective wins, else the record template), and the place rides the
 // resolved target name inside that objective, through the same
 // resolver the journal and markers use. A quest whose target does not
 // resolve or is gated renders the fallback (stage objective text with
 // no place, never an invented name). A quest whose driver is terminal
 // shows no line: "keep coming back" would lie once no scene remains
 // (D9-5 completes quests 1-3 in the log, so the terminal guards are
 // the Narrative/Fortune/Winter completion predicates; quest 0
 // completes at the change visit, and the Epilogue guard covers torn
 // logs). Undiscovered, discovered-only, and completed quests show no
 // line. Pure over durable state. Views: the restaurantText JNI
 // default view and the counter speakable (voiceCounterText).
 std::string counterQuestCompletionText() const {
  if(ambientTextTicks>0 && ambientText.starts_with("Quest complete: ")) return ambientText;
  return {};
 }
 std::string counterQuestHandoffText() const {
  const QuestDerivationInputs in{quests,story,hospital,fortune,winter,world};
  std::string out;
  for(int q=0;q<=3;q++) {
   const std::string line=questNextStepLine(q,in,&bossProgress);
   if(line.empty()) continue;
   if(!out.empty()) out+="\n";
   out+=line;
  }
  return out;
 }
 // The map's default destination: the objective's area. A manually picked
 // destination always wins; when none is picked the map plots the next
 // step instead of nothing. See mapDestinationEffective below.
 AreaId objectiveArea() const { return objectiveState().area; }
 // The map's effective destination: manual first, objective default
 // second. Transient, never saved: MapState.destination is the only
 // stored destination and Java clears it on map close, so the default
 // recomputes from live campaign state every time the map opens.
 // Batch C (R2): a validated pick supplies the default instead of
 // the campaign area (except in Recovery, where the campaign area
 // wins and the pick is dormant); an unvisited target area lands the
 // map on the current area, and a target without an area falls back
 // to the campaign area. Manual precedence is unchanged: a manual
 // destination never affects the guidance line.
 AreaId mapDestinationEffective() const {
  // Guidance depth 5: a corrupt manual destination falls back to
  // the objective default instead of indexing the area table in
  // the map text and spoken map.
  if(static_cast<int>(map.destination)>=0 && static_cast<int>(map.destination)<kWorldAreas) return map.destination;
  // Guidance depth 4: no campaign default destination in suite mode;
  // the suite step is the objective there. Manual pick above wins.
  if(suite.active) return AreaId::Count;
  const auto o=objectiveState();
  if(o.phase==ObjectivePhase::Recovery) return o.area;
  const int pick=validatedActiveQuest();
  if(pick<0) return o.area;
  const auto resolution=resolveActiveQuest(pick,derivationInputs(),&bossProgress,false);
  return activeEffectiveMapDestination(map.destination,true,resolution.resolved.area,resolution.areaVisited,world.area,o.area);
 }
 // Early-game ground arrow. One derivation for visibility and the
 // waypoint: host tests and the renderer share this. No save record.
 bool wayfindingArrowVisible() const {
  if(suite.active) return false; // guidance depth 4: no campaign arrow under the suite step
  if(!world.exploring) return false;
  if(map.open) return false;
  if(regional.has_value()) return false;
  if(chats.active() || winter.modalActive() || fortuneBlocking() || story.active) return false;
  if(missInterior.ordering) return false;
  if(sealCount(bossProgress)>=kWayfindingArrowSealLimit && !stormRun.active && !eggMarch.active) return false; // the storm ride and the march always get their arrow
  // Phase E1: after the teaching phase (seal 1) the arrow fades with
  // the Quest line and returns on recall, area entry, or objective
  // change. The storm ride and egg march keep their arrow always.
  if(!stormRun.active && !eggMarch.active
     && !guidanceVisible(sealCount(bossProgress),guidanceShowTicksLeft,guidanceIgnoredTicks)) return false;
  return true;
 }
 // The next hop or in-area objective spot, in the current area
 // coordinates. False when there is no walkable hop (Collect retreat)
 // or no objective spot.
 enum class WaypointIntent : std::uint8_t { MainObjective=0, SideQuest=1, NearestShop=2 };
 // Midgame depth 3: the open heal shop one visited, unguarded gate
 // away, or nullptr. Destination districts whose shop is shut until
 // their boss falls (seals 5, 7, 10) still have a heal stop next
 // door; the heal line and the arrow share this derivation so they
 // never disagree about where recovery is. Unvisited districts are
 // never named or steered to (C2/B11).
 const DistrictRamenShop* adjacentHealShop(int& sideOut) const {
  if(!world.areaValid()) return nullptr; // guidance depth 5
  const auto& def=kAreas[static_cast<std::size_t>(world.area)];
  const AreaId dests[4]={def.west,def.east,def.south,def.north};
  const int sides[4]={-1,1,-2,2};
  for(int k=0;k<4;k++) {
   const AreaId dest=dests[k];
   if(dest==AreaId::Count) continue;
   if((world.visited&(1u<<static_cast<unsigned>(dest)))==0) continue;
   if(streetGateGuard(world.area,sides[k])!=BossId::Count) continue;
   for(const auto& shop:kDistrictRamenShops) {
    if(shop.area!=dest) continue;
    if(shop.requiredBoss!=BossId::Count && !bossProgress.bosses[static_cast<std::size_t>(shop.requiredBoss)].defeated) continue;
    sideOut=sides[k];
    return &shop;
   }
  }
  return nullptr;
 }
 // AAA Slice 4.2: intent-aware wayfinding target. When any present player is
 // below 50% HP and the current district has an open ramen shop, gently steer
 // toward that shop (Warm Coral); otherwise route main objectives (Gold) or
 // secondary/free-roam spots (Cyan).
 bool wayfindingIntentWaypoint(unsigned presence,float& x,float& z,WaypointIntent& intent) const {
  if(!world.inTechnocopia()) {
   // Below half of the player's own build max health, not a flat
   // 50: a high-Vitality build at 60/140 is below half.
   bool lowHp=false;
   for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && arena.players[i].health>0 && arena.players[i].health*2<arena.build[i].maxHealth) { lowHp=true; break; }
   if(lowHp) {
    // The Market counter is the heal here; it is not a district
    // shop, so the shop scan below never finds it.
    if(world.area==AreaId::Market) { x=0.f; z=-3.5f; intent=WaypointIntent::NearestShop; return true; }
    for(int s=0;s<kDistrictShopCount;s++) {
     const auto& sh=kDistrictRamenShops[static_cast<std::size_t>(s)];
     const bool open=(sh.requiredBoss==BossId::Count) || bossProgress.bosses[static_cast<std::size_t>(sh.requiredBoss)].defeated;
     if(sh.area==world.area && open) {
      x=sh.x; z=sh.z; intent=WaypointIntent::NearestShop; return true;
     }
    }
    // No open shop here: steer to the gate toward the adjacent
    // heal shop the guide names, not onward to the boss.
    int healSide=0;
    if(adjacentHealShop(healSide)!=nullptr) {
     const auto& def=kAreas[static_cast<std::size_t>(world.area)];
     if(healSide==-1) { x=def.westGateX; z=0.f; }
     else if(healSide==1) { x=def.eastGateX; z=0.f; }
     else if(healSide==-2) { x=0.f; z=def.southGateZ; }
     else { x=0.f; z=def.northGateZ; }
     intent=WaypointIntent::NearestShop; return true;
    }
   }
  }
  if(!wayfindingWaypoint(x,z)) return false;
  const auto o=objectiveState();
  intent=(o.phase==ObjectivePhase::None || o.phase==ObjectivePhase::Complete)?WaypointIntent::SideQuest:WaypointIntent::MainObjective;
  return true;
 }
 bool wayfindingWaypoint(float& x,float& z) const {
  if(!world.areaValid()) return false; // guidance depth 5: corrupt area, no waypoint
  // Noodles in the Storm: the arrow steers to the next doorway (the
  // rally first when chosen) while the bowls are out.
  if(stormRun.active) {
   const StormSpot* next=stormRun.nextStop();
   if(next!=nullptr) {
    if(next->area==world.area) { x=next->x; z=next->z; return true; }
    if(world.inTechnocopia()) return false;
    const auto stormRoute=districtObjectiveRoute(next->area);
    if(stormRoute.path.size()<2) return false;
    const int stormSide=mapHopSide(world.area,stormRoute.path[1]);
    const auto& stormDef=kAreas[static_cast<std::size_t>(world.area)];
    if(stormSide==-1) { x=stormDef.westGateX; z=0.f; return true; }
    if(stormSide==1) { x=stormDef.eastGateX; z=0.f; return true; }
    if(stormSide==-2) { x=0.f; z=stormDef.southGateZ; return true; }
    if(stormSide==2) { x=0.f; z=stormDef.northGateZ; return true; }
    return false;
   }
  }
  // Fourth Egg Syndrome: the arrow points back to a march left behind,
  // and otherwise to the venue.
  if(eggMarch.active) {
   AreaId target=eggMarch.venue.area; float tx=eggMarch.venue.x,tz=eggMarch.venue.z;
   if(!eggMarch.following) { target=eggMarch.area; tx=eggMarch.x; tz=eggMarch.z; }
   if(target==world.area) { x=tx; z=tz; return true; }
   if(world.inTechnocopia() || !mapAreaValid(target)) return false;
   const auto marchRoute=districtObjectiveRoute(target);
   if(marchRoute.path.size()<2) return false;
   const int marchSide=mapHopSide(world.area,marchRoute.path[1]);
   const auto& marchDef=kAreas[static_cast<std::size_t>(world.area)];
   if(marchSide==-1) { x=marchDef.westGateX; z=0.f; return true; }
   if(marchSide==1) { x=marchDef.eastGateX; z=0.f; return true; }
   if(marchSide==-2) { x=0.f; z=marchDef.southGateZ; return true; }
   if(marchSide==2) { x=0.f; z=marchDef.northGateZ; return true; }
   return false;
  }
  // Guidance depth 2: with a picked quest driving guidance, the
  // arrow routes to the pick's area, and in that area it stands
  // down rather than pointing at the campaign spot.
  if(activeQuestGuidanceActive()) {
   const AreaId target=effectiveObjectiveArea();
   if(target!=AreaId::Count && target!=objectiveState().area) {
    if(world.inTechnocopia() || target==world.area) return false;
    const auto pickRoute=districtObjectiveRoute(target);
    if(pickRoute.path.size()<2 || pickRoute.firstOriginGuard!=BossId::Count) return false;
    const int pickSide=mapHopSide(world.area,pickRoute.path[1]);
    const auto& pickDef=kAreas[static_cast<std::size_t>(world.area)];
    if(pickSide==-1) { x=pickDef.westGateX; z=0.f; return true; }
    if(pickSide==1) { x=pickDef.eastGateX; z=0.f; return true; }
    if(pickSide==-2) { x=0.f; z=pickDef.southGateZ; return true; }
    if(pickSide==2) { x=0.f; z=pickDef.northGateZ; return true; }
    return false;
   }
  }
  const auto o=objectiveState();
  if(o.phase==ObjectivePhase::None || o.phase==ObjectivePhase::Complete) {
   if(world.area==AreaId::Market) { x=0.f; z=-3.5f; return true; }
   return false;
  }
  if(world.inTechnocopia()) return false;
  if(o.area==world.area) {
   if(o.phase==ObjectivePhase::Recovery && !missInterior.sequenceComplete) { x=kMissRamenX; z=kMissRamenZ; return true; }
   if(o.phase==ObjectivePhase::Recovery) { x=0.f; z=-3.5f; return true; }
   if(o.phase==ObjectivePhase::NextSeal) return bossSpotPosition(o.seal,x,z);
   if(o.phase==ObjectivePhase::GoldenRematch) return bossSpotPosition(BossId::GoldenChicken,x,z);
   if(o.phase==ObjectivePhase::Convergence || o.phase==ObjectivePhase::SusanoGate) { x=kConvergenceX; z=kConvergenceZ; return true; }
   if(o.phase==ObjectivePhase::DomainCharge) { x=0.f; z=-3.5f; return true; }
   return false;
  }
  const auto route=districtObjectiveRoute(o.area);
  if(route.path.size()<2) return false;
  // Post-tour Recovery: the guidance names Collect outside the Market
  // (the walking return runs into the Rail-guarded Portland east
  // gate), so the arrow must not point at the first walking hop from
  // Southbridge or any other non-Market area. The Market same-area
  // branch above still points at the counter.
  if(o.phase==ObjectivePhase::Recovery && missInterior.sequenceComplete) return false;
  // First hops held by a living guard: the guidance derivation never
  // directs the player at a guarded first-hop gate (the Recovery
  // detour names Collect to the Market instead), so the arrow must
  // not route the player into that gate for any objective
  // (challenger F3, 2026-12-05; Dots P1-2, 2026-12-05).
  if(route.firstOriginGuard!=BossId::Count) return false;
  const int side=mapHopSide(world.area,route.path[1]);
  const auto& def=kAreas[static_cast<std::size_t>(world.area)];
  if(side==-1) { x=def.westGateX; z=0.f; return true; }
  if(side==1) { x=def.eastGateX; z=0.f; return true; }
  if(side==-2) { x=0.f; z=def.southGateZ; return true; }
  if(side==2) { x=0.f; z=def.northGateZ; return true; }
  return false;
 }
 // Day 3 G1: the exploration guide. ramen::worldText() had no production
 // caller: the worldText JNI returned only transient text, so during normal
 // exploration the player saw no guidance at all. This is the SINGLE
 // derivation of its parameters from live session state, so the JNI and the
 // host tests exercise the same code path and the guide cannot drift from
 // the state it describes. Display-only: no gameplay state changes here.
 // The JNI calls this as its fallback; transient text (Geno lesson, NPC
 // chat, winter modal, ambientText) still takes precedence there.
 // Day 3 G6: one prompt line per present player standing at a gate, for
 // the top of the guide. Same derivation as the guide's per-player status
 // lines (DistrictWorld::gateLine), so the prompt and the status cannot
 // disagree.
 // When the current objective says to stay in this area (the Miss Ramen
 // tour on Southbridge), street gates refuse a crossing and the prompt
 // says so. Collect retreat remains the way out. Transient: no save record.
 std::string stayInAreaReason() const {
  const auto o=objectiveState();
  if(o.phase==ObjectivePhase::Recovery && !missInterior.sequenceComplete && world.area==AreaId::SouthbridgeStreet)
   return "The #812 is waiting with June inside.";
  return "";
 }
 // Guidance depth 2: low HP routed to healing only through the
 // arrow intent; the guide text never said to heal or where. Below
 // the 35 HP diamond threshold, name the lowest present player and
 // the nearest honest heal: an open district shop in this area, or
 // the Market counter. A shut shop is never named.
 std::string healGuidanceLine(unsigned presence) const {
  // Below half of the player's own build maxHealth, the same
  // threshold the wayfinding arrow steers by (midgame depth 3:
  // the old absolute 35 HP left the arrow pointing at a shop the
  // guide never mentioned at 45/100 or 60/140). The named player
  // is the lowest fraction, not the lowest absolute HP.
  int lowest=-1;
  for(unsigned i=0;i<12;i++) {
   if((presence&(1u<<i))==0) continue;
   const int hp=arena.players[i].health;
   if(hp<=0 || hp*2>=arena.build[i].maxHealth) continue;
   if(lowest<0 || hp*arena.build[static_cast<unsigned>(lowest)].maxHealth
        <arena.players[static_cast<unsigned>(lowest)].health*arena.build[i].maxHealth)
    lowest=static_cast<int>(i);
  }
  if(lowest<0) return "";
  std::string line=playerLabel(static_cast<unsigned>(lowest))+" is low on health ("+std::to_string(arena.players[static_cast<unsigned>(lowest)].health)+"). ";
  for(const auto& shop:kDistrictRamenShops) {
   if(shop.area!=world.area) continue;
   if(shop.requiredBoss!=BossId::Count && !bossProgress.bosses[static_cast<std::size_t>(shop.requiredBoss)].defeated) continue;
   return line+"Eat at "+shop.shopName+" here "+std::string(areaShortPhrase(world.area))+" to recover "+std::to_string(shop.healAmount)+" HP.";
  }
  if(world.area==AreaId::Market) return line+"Eat at the ramen counter here in the Market to recover.";
  if(world.inTechnocopia()) return line+"Exit to Portland Street and return to the Market counter to eat and recover.";
  // The local shop is shut until its boss falls; an open heal shop
  // one visited gate away keeps the journey, where Collect would
  // abandon the leg. The arrow steers to the same gate.
  int healSide=0;
  if(const auto* shop=adjacentHealShop(healSide))
   return line+"Eat at "+shop->shopName+" "+std::string(areaShortPhrase(shop->area))+", one gate "+gateSideWord(healSide)+", to recover "+std::to_string(shop->healAmount)+" HP.";
  return line+"Press Square (Collect) to return to the Market counter and eat to recover.";
 }
 // Hardware test 2026-12-11 (also seen): an arrival banner (with its
 // crew line) replaces the whole guide for 4 to 7 s, so a player who
 // walked straight to a locked gate saw no [LOCKED GATE] line and no
 // way home. The banner keeps the locked-gate lines under it; open-gate
 // and other prompts still wait for the guide. Display-only.
 // Phase E2: post a banner through the priority rule. Equal-or-
 // higher priority replaces the live banner; lower priority waits
 // in the single pending slot (newest pending wins) and shows when
 // the live banner expires. Returns true when shown immediately.
 bool postBanner(const std::string& text,int ticks,BannerPriority priority) {
  if(text.empty()) return false;
  const BannerPriority live=bannerPriorityOf(ambientText);
  if(ambientText.empty() || bannerShouldReplace(live,ambientTextTicks,priority)) {
   ambientText=text; ambientTextTicks=ticks; ambientPage=0; ambientPageSource=text;
   return true;
  }
  pendingBannerText=text; pendingBannerTicks=ticks; pendingBannerPriority=priority;
  return false;
 }
 int ambientPageCount() const { return bannerPageCount(ambientText); }
 bool ambientPaging() const {
  // A banner posted this tick shows its first page (ambientBannerText
  // reads the page the same way); the page index resets next tick.
  const int page=(ambientPageSource==ambientText)?ambientPage:0;
  return ambientTextTicks>0 && ambientPageCount()>1 && page<ambientPageCount()-1;
 }
 std::string ambientBannerText(unsigned presence) const {
  // Phase E2: display one page (<=170 chars); ambientText stays the
  // whole banner so TTS and priority classification read it whole.
  const int page=(ambientPageSource==ambientText)?ambientPage:0;
  std::string text="WORCESTER\n"+bannerPage(ambientText,page);
  if(!world.exploring) return text;
  const std::string gates=gatePromptLines(presence);
  std::size_t at=0;
  while(at<gates.size()) {
   const auto nl=gates.find('\n',at);
   const std::string line=gates.substr(at,nl==std::string::npos?std::string::npos:nl-at);
   if(line.find("[LOCKED GATE]")!=std::string::npos && text.find(line)==std::string::npos) text+="\n"+line;
   if(nl==std::string::npos) break;
   at=nl+1;
  }
  return text;
 }
 bool openRecoveryMarketReturn() const { return marketFrontOnDefeat && recoveryObjectiveActive(); }
 BossId streetGateGuard(AreaId from,int side) const {
  return livingGateGuard(from,side,bossProgress,openRecoveryMarketReturn());
 }
 ObjectiveRoute districtObjectiveRoute(AreaId target,unsigned knownAreas=(1u<<kWorldAreas)-1u,AreaId avoidHop=AreaId::Count) const {
  return objectiveRoute(world.area,target,bossProgress,knownAreas,avoidHop,openRecoveryMarketReturn());
 }
 // Nearest gate within 3.2 units of the player, 0 when none (approach legibility).
 int gateApproachSide(unsigned i) const {
  const auto& def=kAreas[static_cast<std::size_t>(world.area)];
  const auto& p=world.walkers[i];
  int best=0; float bestD2=3.2f*3.2f;
  const auto consider=[&](int side,AreaId dest,float gx,float gz) {
   if(dest==AreaId::Count) return;
   const float dx=p.x-gx,dz=p.z-gz,d2=dx*dx+dz*dz;
   if(d2<bestD2) { bestD2=d2; best=side; }
  };
  consider(-1,def.west,def.westGateX,0.f);
  consider(1,def.east,def.eastGateX,0.f);
  consider(-2,def.south,0.f,def.southGateZ);
  consider(2,def.north,0.f,def.northGateZ);
  return best;
 }

 // True when player i stands at (or approaches) a gate whose guard is alive
 // on either side: the same cases that print "[LOCKED GATE] Defeat the" and
 // "A boss waits just inside".
 bool nearBossGate(unsigned i) const {
  if(!world.areaValid()) return false;
  const int nearSide=world.gateSide(i);
  const int side=nearSide!=0?nearSide:gateApproachSide(i);
  if(side==0) return false;
  const auto& def=kAreas[static_cast<std::size_t>(world.area)];
  const auto dest=side==-1?def.west:side==1?def.east:side==-2?def.south:def.north;
  if(dest==AreaId::Count) return false;
  return streetGateGuard(world.area,side)!=BossId::Count || streetGateGuard(dest,-side)!=BossId::Count;
 }
 std::string gatePromptLines(unsigned presence) const {
  if(!world.areaValid()) return ""; // guidance depth 5: corrupt area, no gate prompt
  if(shopVisit.active) return ""; // D16 (HW-0 2026-12-17): inside a shop the street gate is out of view; the walkers wait by it, so no [LOCKED GATE] banner over the shop text
  std::string out;
  const auto stay=stayInAreaReason();
  // Approach legibility (Boss playtest 2026-12-08: "I can't get
  // through this gate"): the lock reason used to appear only inside
  // the trigger disc, so a player standing at the gate structure saw
  // a shut gate with no explanation. A locked gate (tour stay or
  // living guard) now explains itself on approach, within 3.2 units
  // of the gate centre. Open gates keep the in-disc prompt only.
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) {
   const int nearSide=world.gateSide(i);
   const int side=nearSide!=0?nearSide:gateApproachSide(i);
   if(side==0) continue;
   const auto& def=kAreas[static_cast<std::size_t>(world.area)];
   const auto dest=side==-1?def.west:side==1?def.east:side==-2?def.south:def.north;
   if(dest==AreaId::Count) continue;
   const auto guard0=streetGateGuard(world.area,side);
   if(!out.empty()) out+="\n";
   const auto guard=guard0;
   std::string line;
   if(!stay.empty()) {
    line=playerLabel(i)+" [LOCKED GATE] "+stay+" Cook the #812 to open the gates. Press Square (Collect) to return to the Market if you need to leave.";
   } else if(dest==AreaId::Market && guard!=BossId::Count) {
    // The walk back is shut, but Collect is the intended way home.
    // Do not tell the player they must defeat the boss to reach the Market.
    line=playerLabel(i)+" [LOCKED GATE] A boss guards the "+std::string(gateSideWord(side))+" gate."+(bossIsOptionalPig(guard)?kOptionalPigClause:"")+" Press Square (Collect) to return to the Market.";
   } else if(guard!=BossId::Count && nearSide==0) {
    const bool known=bossProgress.bosses[static_cast<std::size_t>(guard)].discovered;
    line=playerLabel(i)+" [LOCKED GATE] Defeat the "+(known?bossShortName(guard):std::string("boss guarding this gate"))+" to open the "+gateSideWord(side)+" gate."+(bossIsOptionalPig(guard)?kOptionalPigClause:"");
   } else if(nearSide==0) {
    // Gate audit 2026-12-08: an open gate names its destination on
    // approach too, not only inside the trigger disc, so the passage
    // is legible before the player commits to it. The prompt text
    // comes from the same gatePrompt derivation (unvisited stays
    // "???"); only the press instruction waits for the disc.
    const std::string prompt=world.gatePromptForSide(side);
    line=playerLabel(i)+" NEAR STREET - "+(prompt.empty()?std::string("street ahead."):prompt.substr(0,prompt.find(". Walk "))+" ahead.");
    if(dest!=AreaId::Count && streetGateGuard(dest,-side)!=BossId::Count)
     line+=" A boss waits just inside."+std::string(bossIsOptionalPig(streetGateGuard(dest,-side))?kOptionalPigClause:"")+" Press Square to return to the Market if you need to leave.";
   } else {
    line=world.gateLine(i);
    if(dest!=AreaId::Count && streetGateGuard(dest,-side)!=BossId::Count)
     line+=" A boss waits just inside."+std::string(bossIsOptionalPig(streetGateGuard(dest,-side))?kOptionalPigClause:"")+" Press Square to return to the Market if you need to leave.";
   }
   out+=line;
  }
  return out;
 }
 // Gate guards (Boss directive 2026-11-11): refresh the world's
 // transient guard state from kGateGuards + boss progress. Runs at the
 // top of every step() (before any early return, like the G9/G10 hint
 // observations) and after every restore, so travel() and the gate
 // prompt always read fresh state: defeat is recorded only inside step()
 // or by a restore, and both paths refresh before any travel can occur.
 // One derivation feeds both the travel block (the mask) and the prompt
 // (the names), so the two can never disagree. C2 spoiler gating: an
 // undiscovered guard shows the generic literal, never its name. The
 // JNI reads the guide
 // after the frame's step, so the prompt is at most one tick stale after
 // a victory, and the victory screen intervenes first.
 void refreshGateGuards() {
  world.gateBlockMask=0;
  world.gateGuardName.fill(nullptr);
  world.gateGuardOptional.fill(false);
  static constexpr int sides[4]={-1,1,-2,2};
  for(int s=0;s<4;s++) {
   const auto guard=streetGateGuard(world.area,sides[static_cast<std::size_t>(s)]);
   if(guard==BossId::Count) continue;
   world.gateBlockMask|=1u<<static_cast<unsigned>(s);
   world.gateGuardName[static_cast<std::size_t>(s)]=bossProgress.bosses[static_cast<std::size_t>(guard)].discovered?bossShortNameCStr(guard):"boss guarding this gate";
   world.gateGuardOptional[static_cast<std::size_t>(s)]=bossIsOptionalPig(guard);
  }
 }
 // NPC soft position awareness (NPC milestone Batch 1): the drawn
 // figures for the current area. Roster NPCs, Southbridge locals,
 // walk-up speakers, and the Market figures are fixed anchors at their
 // authored positions; pedestrians are movable and yield. The
 // Established Couple contributes one figure: its partner draws
 // relative to the couple slot. Chat speakers, the Stuggle Brother,
 // and the Broth Walker are not drawn and contribute nothing.
 // Transient: rebuilt every exploring tick, never saved.
 // Stack form for the per-tick path: fills `figures`, returns the
 // count. At most kSeparationSlots figures exist by construction
 // (9 roster + 4 Southbridge + 38 walk-up + 2 Market + 4 pedestrians
 // = 57 slots), so the fixed array can never overflow; the bound
 // check is belt-and-braces, dropping extras the solver would skip
 // as duplicate/out-of-range slots anyway.
 int separationFiguresInto(std::array<SeparationFigure,kSeparationSlots>& figures) const {
  int count=0;
  auto push=[&](SeparationFigure f) { if(count<kSeparationSlots) figures[static_cast<std::size_t>(count++)]=f; };
  for(int i=0;i<kNpcCount;i++) {
   const auto id=static_cast<NpcId>(i);
   if(!npcs.present(id)) continue;
   const auto& def=npcDef(id);
   push(SeparationFigure{kSeparationRosterBase+i,def.x,def.z,true});
  }
  for(int i=0;i<kSouthbridgeNpcCount;i++) {
   const auto id=static_cast<SouthbridgeNpcId>(i);
   if(!southbridgeNpcs.present(id)) continue;
   const auto& def=southbridgeNpcDef(id);
   push(SeparationFigure{kSeparationSouthbridgeBase+i,def.x,def.z,true});
  }
  for(int s=0;s<kWalkupSpeakerCount;s++) {
   const auto& spot=kWalkupSpots[static_cast<std::size_t>(s)];
   if(spot.area!=world.area) continue;
   push(SeparationFigure{kSeparationWalkupBase+s,spot.x,spot.z,true});
  }
  if(world.area==AreaId::Market) {
   push(SeparationFigure{kSeparationMarketRegular,kMarketRegularX,kMarketRegularZ,true});
   push(SeparationFigure{kSeparationMarketCook,kMarketCookX,kMarketCookZ,true});
  }
  for(int i=0;i<pedestrians.count;i++) {
   const auto& p=pedestrians.pedestrians[static_cast<std::size_t>(i)];
   push(SeparationFigure{kSeparationPedestrianBase+i,p.x,p.z,false});
  }
  return count;
 }
 // Vector form kept for tests; the per-tick refresh uses the stack
 // form above so exploration ticks allocate nothing.
 std::vector<SeparationFigure> separationFigures() const {
  std::array<SeparationFigure,kSeparationSlots> stack{};
  const int count=separationFiguresInto(stack);
  return std::vector<SeparationFigure>(stack.begin(),stack.begin()+count);
 }
 // Whether a figure may DRAW at (x, z): outside every trigger ring,
 // gate plate, and the Market counter zone, and inside the district
 // bounds. Every positional check reuses the LIVE predicates (a
 // scratch DistrictWorld plus the live landmark helpers plus the live
 // egg table), so the clamp can never disagree with the game about
 // what counts as a trigger. The bounds and the counter zone are the
 // only literals, from the pedestrian keep-out rules (pedestrianClear).
 bool separationClear(float x,float z) const {
  if(!std::isfinite(x) || !std::isfinite(z)) return false;
  if(std::abs(x)>7.f || std::abs(z)>9.28f) return false;
  if(world.area==AreaId::Market && std::abs(x)<2.95f && z<-8.38f) return false;
  DistrictWorld scratch;
  scratch.area=world.area;
  scratch.walkers[0].x=x;
  scratch.walkers[0].z=z;
  if(scratch.nearGate(0)) return false;
  if(scratch.nearPressureHouse(0) || scratch.nearLedgerOffice(0) || scratch.nearGlassGarden(0) || scratch.nearPorkHouse(0) || scratch.nearBrothLab(0) || scratch.nearTruffleHouse(0) || scratch.nearGoldenRematch(0) || scratch.nearMissRamen(0) || scratch.nearHurricaneBettys(0) || scratch.nearTotalityWall(0) || scratch.nearConvergenceCircle(0) || scratch.nearWorcesterCommon(0) || scratch.nearUnionStation(0) || scratch.nearRailPlatform(0) || scratch.nearMechanicsHall(0) || scratch.nearBlackstoneCanal(0) || scratch.nearBancroftTower(0) || scratch.nearGreenHillPark(0) || scratch.nearMarketFrontDoor(0) || scratch.nearGeometryHall(0) || scratch.nearMachineShop(0) || scratch.nearElmPark(0) || scratch.nearOrchard(0) || scratch.nearChimneyworks(0) || scratch.nearBellTower(0) || scratch.nearLanternHouse(0) || scratch.nearTechnocopiaEntrance(0) || scratch.nearTechnocopiaExit(0) || scratch.nearTechnocopiaElevator(0) || scratch.nearTradingFloor(0) || scratch.nearLibraryStacks(0) || scratch.nearLakeShallows(0) || scratch.nearAntiquarianSociety(0)) return false;
  if(world.area==AreaId::WorcesterCommon && (turtle.nearStatue(scratch.walkers,0) || worcesterCommon.nearCommon(scratch.walkers,0))) return false;
  if(world.area==AreaId::SouthbridgeStreet && (missRamen.nearDiner(scratch.walkers,0) || totalityWall.nearWall(scratch.walkers,0) || bettysExterior.nearBettys(scratch.walkers,0))) return false;
  if(easterEggs.nearestEgg(x,z,world.area)>=0) return false;
  return true;
 }
 void refreshNpcSeparation() {
  std::array<SeparationFigure,kSeparationSlots> figures{};
  const int count=separationFiguresInto(figures);
  npcSeparation=solveNpcSeparation(figures.data(),static_cast<std::size_t>(count),[this](float x,float z) { return separationClear(x,z); });
 }
 SeparationOffset npcSeparationOffset(int slot) const {
  if(slot<0 || slot>=kSeparationSlots) return SeparationOffset{};
  return npcSeparation[static_cast<std::size_t>(slot)];
 }
 // Day 3 G11: the boss a player stands at, if any. Pure function of
 // area + walker position, in exactly the interact routing loop's order
 // (Kettle Warden first ... Truffle Tyrant last, Golden rematch after
 // the Susano choice), so the prompt names the boss a press would
 // actually challenge. The Rail Conductor guards Portland Street's
 // east gate (see kGateGuards), so a
 // press at the platform edge inside the gate trigger challenges the
 // Conductor, and travel through the gate stays blocked until the
 // Conductor is beaten. Returns Count when no boss trigger is under the
 // player. Availability (undefeated, rematch open) is NOT checked here:
 // the prompt applies those guards, the same way the routing pairs a
 // near* check with a !defeated check.
 BossId bossSpotAt(unsigned player) const {
  if(player>=12) return BossId::Count;
  if(world.area==AreaId::Canal && world.nearPressureHouse(player)) return BossId::KettleWarden;
  if(world.area==AreaId::PortlandStreet && world.nearLedgerOffice(player)) return BossId::CensusHen;
  if(world.area==AreaId::PortlandStreet && world.nearRailPlatform(player)) return BossId::RailConductor;
  if(world.area==AreaId::QuinsigamondLake && world.nearLakeShallows(player)) return BossId::BrineMatriarch;
  if(world.area==AreaId::WorcesterCommon && world.nearGeometryHall(player)) return BossId::ChalkComb;
  if(world.area==AreaId::NorwichStreet && world.nearMachineShop(player)) return BossId::LatticeBantam;
  if(world.area==AreaId::ElmPark && world.nearElmPark(player)) return BossId::BlizzardBroody;
  if(world.area==AreaId::QuinsigamondLake && world.nearOrchard(player)) return BossId::OrchardHen;
  if(world.area==AreaId::SouthbridgeStreet && world.nearChimneyworks(player)) return BossId::ChimneyRooster;
  if(world.area==AreaId::WorcesterCommon && world.nearBellTower(player)) return BossId::Bellringer;
  if(world.area==AreaId::KelleySquare && world.nearLibraryStacks(player)) return BossId::ArchivistChick;
  if(world.area==AreaId::ShrewsburyStreet && world.nearTradingFloor(player)) return BossId::BrothBroker;
  if(world.area==AreaId::PortlandStreet && world.nearLanternHouse(player)) return BossId::LanternFowl;
  if(world.area==AreaId::WorcesterCommon && world.nearGlassGarden(player)) return BossId::Glassbeak;
  if(world.area==AreaId::KelleySquare && world.nearPorkHouse(player)) return BossId::ChashuEmperor;
  if(world.area==AreaId::Canal && world.nearBrothLab(player)) return BossId::TonkotsuTitan;
  if(world.area==AreaId::WorcesterCommon && world.nearTruffleHouse(player)) return BossId::TruffleTyrant;
  if(world.area==AreaId::Market && world.nearGoldenRematch(player) && !world.nearGate(player)) return BossId::GoldenChicken;
  return BossId::Count;
 }
 // Day 3 G11: one prompt line per present player standing at a
 // challengeable boss trigger, for the top of the guide. "Press Confirm"
 // (not "Cross") so GameActivity's replace() renders the player's actual
 // Confirm binding, per the G7 fix. A defeated regional gets NO prompt:
 // there is no rematch path for regionals (every regional branch is
 // !defeated-guarded), so prompting "challenge it again" would lie; the
 // guide's "quiet now" line and the green floor disc carry the beaten
 // state instead. The Golden rematch DOES stay open after defeat (its
 // routing branch has no defeated check), so it prompts "again" whenever
 // it is available. Same per-player prefix style as gatePromptLines.
 std::string bossPromptLines(unsigned presence) const {
  if(shopVisit.active) return ""; // inside a shop, the counter prompt owns the press
  std::string out;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) {
   const auto spot=bossSpotAt(i);
   if(spot==BossId::Count) continue;
   // A8: the wiped boss's single-press prompt is suppressed while
   // the retry offer is live; the retry line at the head of the
   // guide carries the two-press instruction instead, so at the
   // wiped boss's trigger, outside an overlapping earlier trigger,
   // the standing offer is never contradicted by a single-press
   // line below it.
   if(regionalWipeRetry.has_value() && spot==*regionalWipeRetry) continue;
   std::string line;
   // Interiors depth 4: an armed order reads as armed for the player
   // who armed it. The plain prompt repeated "press twice" after the
   // first press, hiding that the next press starts the fight.
   if(spot==BossId::GoldenChicken) {
    if(!goldenRematchAvailable(bossProgress)) continue;
    line=bossShopPromptLine(BossId::GoldenChicken,true);
    // F1: in the DomainCharge phase with a live charge, the rematch
    // prompt names the spend input too. When the charge is spent the
    // second sentence would lie (a press spends nothing), so the
    // plain line stands and the objective carries the rest path.
    if(objectiveState().phase==ObjectivePhase::DomainCharge && canUseDomain(domain)) line+=" Press Confirm during the fight to spend the Domain charge.";
   } else {
    if(bossProgress.bosses[static_cast<std::size_t>(spot)].defeated) continue;
    // C2: an undiscovered boss shows no name; the prompt stays generic
    // so the interaction is discoverable without the spoiler.
    line=bossShopPromptLine(spot,bossProgress.bosses[static_cast<std::size_t>(spot)].discovered);
   }
   if(out.empty()) out.reserve(80*std::popcount(presence&4095u)); else out+='\n'; // perf depth 4: lazy reserve, empty stays allocation-free
   appendPlayerLabel(out,i); out+=": "; out+=line;
  }
  return out;
 }
 // Teach batch (H-FH-2, M5(b)): the named Kettle Warden counterplay
 // card. It cannot live in the pre-fight tutorial (the Kettle Warden
 // is undiscovered when the tutorial fires, so naming it there would
 // violate C2); Lesson 14 teaches the three patterns generically, and
 // the specific counters, with numbers, ride the guide head here,
 // once per guide, only when some present player stands at the Kettle
 // trigger AND the Kettle Warden is discovered AND undefeated.
 // bossChallengeAt already requires the boss alive; the discovered
 // flag is the C2 gate. Kettle-only: no other boss gets a card.
 // LIVING-WORCESTER-2 Phase 1: Mechanical counterplay cards for all 19 bosses.
 // C2-safe: shows only once the boss is discovered (or wiped on) and still
 // challengeable. Kettle Warden keeps its exact H-FH-2 text verbatim.
 std::string bossCounterplayCard(unsigned presence) const {
  BossId found=BossId::Count;
  for(unsigned i=0;i<12;i++) {
   if((presence&(1u<<i))==0) continue;
   const BossId id=bossChallengeAt(i);
   if(id!=BossId::Count) { found=id; break; }
  }
  if(found==BossId::Count) return "";
  const auto& rec=bossProgress.bosses[static_cast<std::size_t>(found)];
  if(!rec.discovered && rec.defeatCount<=0) return "";
  if(found!=BossId::GoldenChicken && rec.defeated) return "";
  return bossCounterplayCardText(found);
 }
 // Whether a boss trigger under this player would claim their Confirm
 // press (the bossPromptLines guards): bosses route before the
 // Convergence circle, so a claimed player reads the boss line, never
 // a circle line that the press would not honor. The circle (5,-2) and
 // the glass garden (5,2) triggers touch at (5,0), so the overlap is
 // real, not theoretical.
 bool bossSpotClaimsPress(unsigned i) const {
  const auto spot=bossSpotAt(i);
  if(spot==BossId::Count) return false;
  if(spot==BossId::GoldenChicken) return goldenRematchAvailable(bossProgress);
  return !bossProgress.bosses[static_cast<std::size_t>(spot)].defeated;
 }
 // A8: the boss a Confirm press by this player would challenge
 // through the interact routing loop, or Count when no boss branch
 // would fire. Mirrors the routing loop's branch order exactly,
 // including the guards (undefeated regionals/pigs, rematch
 // availability, the open Susano gate), so overlaps resolve the
 // way a real press resolves them: the convergence circle touches the
 // glass garden, and the Ledger Office and Lantern House discs touch
 // on Portland Street, so bossSpotAt alone (first covering trigger,
 // guards ignored) would misroute presses where an earlier boss
 // is defeated or a later boss covers the same ground. (The bell
 // tower and truffle house discs used to overlap; the walking-space
 // layout pushed the bell tower to (-4,9.98), 4.90 from the truffle
 // house, so those two discs are separate now.) The Susano
 // entry mirrors the choice branch's claim: the offer press (any
 // player) or the accept press (host only). The wipe retry
 // intercepts only presses this helper maps to the wiped boss;
 // every other press routes normally. Keep the order in step with
 // bossSpotAt and the routing loop; the regional wipe retry suite
 // pins the helper against real driven presses.
 BossId bossChallengeAt(unsigned i) const {
  const auto alive=[this](BossId id) { return !bossProgress.bosses[static_cast<std::size_t>(id)].defeated; };
  if(world.area==AreaId::Canal && world.nearPressureHouse(i) && alive(BossId::KettleWarden)) return BossId::KettleWarden;
  if(world.area==AreaId::PortlandStreet && world.nearLedgerOffice(i) && alive(BossId::CensusHen)) return BossId::CensusHen;
  if(world.area==AreaId::PortlandStreet && world.nearRailPlatform(i) && alive(BossId::RailConductor)) return BossId::RailConductor;
  if(world.area==AreaId::QuinsigamondLake && world.nearLakeShallows(i) && alive(BossId::BrineMatriarch)) return BossId::BrineMatriarch;
  if(world.area==AreaId::WorcesterCommon && world.nearGeometryHall(i) && alive(BossId::ChalkComb)) return BossId::ChalkComb;
  if(world.area==AreaId::NorwichStreet && world.nearMachineShop(i) && alive(BossId::LatticeBantam)) return BossId::LatticeBantam;
  if(world.area==AreaId::ElmPark && world.nearElmPark(i) && alive(BossId::BlizzardBroody)) return BossId::BlizzardBroody;
  if(world.area==AreaId::QuinsigamondLake && world.nearOrchard(i) && alive(BossId::OrchardHen)) return BossId::OrchardHen;
  if(world.area==AreaId::SouthbridgeStreet && world.nearChimneyworks(i) && alive(BossId::ChimneyRooster)) return BossId::ChimneyRooster;
  if(world.area==AreaId::WorcesterCommon && world.nearBellTower(i) && alive(BossId::Bellringer)) return BossId::Bellringer;
  if(world.area==AreaId::KelleySquare && world.nearLibraryStacks(i) && alive(BossId::ArchivistChick)) return BossId::ArchivistChick;
  if(world.area==AreaId::ShrewsburyStreet && world.nearTradingFloor(i) && alive(BossId::BrothBroker)) return BossId::BrothBroker;
  if(world.area==AreaId::PortlandStreet && world.nearLanternHouse(i) && alive(BossId::LanternFowl)) return BossId::LanternFowl;
  if(world.area==AreaId::WorcesterCommon && world.nearGlassGarden(i) && alive(BossId::Glassbeak)) return BossId::Glassbeak;
  if(world.area==AreaId::KelleySquare && world.nearPorkHouse(i) && alive(BossId::ChashuEmperor)) return BossId::ChashuEmperor;
  if(world.area==AreaId::Canal && world.nearBrothLab(i) && alive(BossId::TonkotsuTitan)) return BossId::TonkotsuTitan;
  if(world.area==AreaId::WorcesterCommon && world.nearTruffleHouse(i) && alive(BossId::TruffleTyrant)) return BossId::TruffleTyrant;
  if(world.area==AreaId::WorcesterCommon && world.nearConvergenceCircle(i) && susanoGateOpen(bossProgress,domain) && !bossProgress.susanoDefeated && (!susanoChoice.active || hostConfirms(static_cast<int>(i)))) return BossId::SusanoChicken;
  if(world.area==AreaId::Market && world.nearGoldenRematch(i) && !world.nearGate(i) && goldenRematchAvailable(bossProgress)) return BossId::GoldenChicken;
  return BossId::Count;
 }
 // A8: whether the wiped boss could be challenged at all right now
 // (guards only, no position). When false the retry is impossible
 // and the offer clears instead of lingering.
 bool wipeRetryChallengeable(BossId id) const {
  if(bossDef(id)==nullptr) return false; // midgame depth 4: a corrupt id is never challengeable (it indexed the boss table)
  if(id==BossId::GoldenChicken) return goldenRematchAvailable(bossProgress);
  if(id==BossId::SusanoChicken) return susanoGateOpen(bossProgress,domain) && !bossProgress.susanoDefeated;
  return !bossProgress.bosses[static_cast<std::size_t>(id)].defeated;
 }
 void clearRegionalWipeRetry() { regionalWipeRetry.reset(); regionalWipeRetryArmed=false; }
 // A8: the retry line for the guide head. Names the boss and the
 // cost (none: a wipe loses no progress, and the retry keeps
 // that). "Press Confirm" renders through GameActivity's binding
 // replace, like every other guide prompt. C2-safe: the wiped
 // boss was just fought, so it is discovered.
 // Build the player up (2026-12-18): every boss encounter costs 15
 // fullness, so repeated wipes walk a party into Starving, where fights
 // start at 90% HP with 9 eggs. Only the Market counter (and Miss
 // Ramen) refill fullness; district shops heal HP only. The wipe offer
 // says so right after the retry clause, advice first, so a trimmed
 // collapsed guide keeps it. Crew slots never eat.
 std::string wipeHungerClause(unsigned presence) const {
  int starving=0; int first=-1;
  for(unsigned i=0;i<12;i++) {
   if((presence&(1u<<i))==0 || companions.isCompanion(static_cast<int>(i))) continue;
   if(tierOf(meal.diners[i].fullness)!=HungerTier::Starving) continue;
   // Only advise eating when it can work: the cheapest single counter
   // item that lifts this player out of Starving must be affordable.
   // A player short on noodle tickets would order, read "Not enough
   // noodle tickets", and still start the retry Starving.
   const int f=std::clamp(meal.diners[i].fullness,0,kMaxFullness);
   int cheapest=-1;
   for(const auto& item:kMenu) if(f+item.fullness>=20 && (cheapest<0 || item.cost<cheapest)) cheapest=item.cost;
   if(cheapest<0 || std::clamp(meal.diners[i].tickets,0,kMaxTickets)<cheapest) return "";
   if(first<0) first=static_cast<int>(i);
   ++starving;
  }
  if(starving==0) return "";
  const auto start=fightStartFor(HungerTier::Starving);
  std::string who;
  if(partyView(presence).solo()) who="you are";
  else if(starving==1) who="P"+std::to_string(first+1)+" is";
  else who=std::to_string(starving)+" players are";
  return " Eat at the Market counter first: "+who+" Starving, so fights start at "+std::to_string(start.health)+"% HP with "+std::to_string(start.eggs)+" eggs.";
 }
 std::string regionalWipeRetryLine(unsigned presence=1u) const {
  if(!regionalWipeRetry.has_value()) return {};
  const auto* def=bossDef(*regionalWipeRetry);
  if(def==nullptr || def->displayName==nullptr) return {}; // corrupt id: no offer reads (midgame depth 4)
  const std::string name=def->displayName;
  // Pigs depth 2: a pig wipe offer is an offer, not an obligation.
  const char* pigClause=bossIsOptionalPig(*regionalWipeRetry)?kOptionalPigClause:"";
  if(regionalWipeRetryArmed) return std::string("Press Confirm again to retry the fight against ")+name+". No progress was lost."+pigClause;
  // The boss's own wipe line closes the offer (boss roster depth,
  // 2026-12-09): the actionable retry clause still leads, and the
  // boss who just won gets the last word. C2-safe for the same
  // reason as the name: the wiped boss was just fought.
  // Reachability (2026-12-12): the host audit's combat bot loses the
  // Golden rematch and Susano every time without crew and wins them with
  // crew. After a second loss to the same boss, a party with crew off
  // and room for companions is told where the crew toggle lives. The
  // retry clause still leads and the boss still gets the last word.
  std::string crewTip;
  { const auto& rec=bossProgress.bosses[static_cast<std::size_t>(*regionalWipeRetry)];
    const int humans=std::popcount(presence&~companions.mask&4095u);
    if(!companions.crewEnabled && rec.defeatCount>=2 && humans>0 && humans<kCrewTargetPartySize) crewTip=std::string(" ")+kCrewHelpTip; }
  return std::string(partyView(presence).solo()?"You fell to ":"The party fell to ")+name+". No progress was lost. Press Confirm to retry the fight."+wipeHungerClause(presence)+pigClause+crewTip+" "+bossWipeFor(*regionalWipeRetry,partyView(presence));
 }
 // F16: one prompt line per present player standing at the convergence
 // circle while the ritual or the secret-gate choice is live, mirroring
 // bossPromptLines' per-player composition. The branch order mirrors
 // the interact routing loop exactly: the open gate wins the press over
 // the ritual, and a non-host press against an active offer falls
 // through to the ritual when the ritual would claim it. Host-only
 // steps surface as notes, never as actionable lines for players whose
 // press would be ignored: the seventh bowl and the choice accept are
 // host-gated only when the session is profile-governed (hostConfirms
 // is always true ungoverned, so solo play reads no host note).
 std::string circlePromptLines(unsigned presence) const {
  std::string out;
  if(world.area!=AreaId::WorcesterCommon) return out;
  const bool governed=profileGoverned();
  const bool gateLive=susanoGateOpen(bossProgress,domain) && !bossProgress.susanoDefeated;
  const bool convLive=convergenceEarned(bossProgress) && !convergence.complete;
  if(!gateLive && !convLive) return out;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) {
   if(!world.nearConvergenceCircle(i)) continue;
   if(bossSpotClaimsPress(i)) continue;
   // A8: while the Susano retry offer is live, a press at the
   // circle that the choice branch would claim arms or fires the
   // retry, never the choice or the ritual, so no circle line
   // reads for this player. A press the choice branch would not
   // claim (a non-host press against an active offer) still falls
   // through to the ritual line below, exactly as routing does.
   if(regionalWipeRetry.has_value() && *regionalWipeRetry==BossId::SusanoChicken && bossChallengeAt(i)==BossId::SusanoChicken) continue;
   const bool convClaimable=convLive && (!convergence.nextUnlocks() || hostConfirms(static_cast<int>(i)));
   std::string line;
   if(gateLive && !susanoChoice.active) {
    line="Press Confirm at the convergence circle to face the choice at the secret gate.";
   } else if(gateLive && hostConfirms(static_cast<int>(i))) {
    line="Press Confirm at the convergence circle to face the choice at the secret gate.";
    if(governed) line+=" (The host accepts the choice.)";
   } else if(convClaimable) {
    // Phase E3: the prompt names the seat to stand at; at the seat
    // it names the press. Shape/text, never color alone.
    if(convergence.nearNextSeat(world.walkers,i))
     line="Press Confirm at the "+std::string(Convergence::seatName(convergence.stepsDone))+" seat to offer Convergence bowl "+std::to_string(std::min(convergence.stepsDone+1,Convergence::stepCount()))+" of 7.";
    else
     line="Walk to the "+std::string(Convergence::seatName(convergence.stepsDone))+" bowl seat on the disc to offer Convergence bowl "+std::to_string(std::min(convergence.stepsDone+1,Convergence::stepCount()))+" of 7.";
    if(governed && convergence.nextUnlocks()) line+=" (The host offers the seventh bowl.)";
   } else if(gateLive) {
    line="The host accepts the choice.";
   } else {
    line="The host offers the seventh bowl.";
   }
   if(out.empty()) out.reserve(80*std::popcount(presence&4095u)); else out+='\n'; // perf depth 4: lazy reserve, empty stays allocation-free
   appendPlayerLabel(out,i); out+=": "; out+=line;
  }
  return out;
 }
 // Interior door prompts (fix batch 0606; interiors depth
 // 2026-12-09): one prompt line per present player standing at a
 // door trigger, mirroring the routing predicates exactly. The
 // Technocopia entrance, lobby exit, elevator, and bulletin board,
 // and the two Southbridge interiors (Miss Ramen, Hurricane Betty's)
 // are Confirm actions routed before talk; without these lines a
 // player at the door is never told what the press does. The
 // Southbridge wording is state-aware (examine, step inside, order)
 // and keeps the routing gate rule, so the prompt never promises a
 // press the gate would win. A boss-claimed press reads the boss
 // line instead, as with the circle prompts.
 bool nearTechnocopiaBulletin(unsigned i) const {
  if(i>=12 || world.area!=AreaId::TechnocopiaLobby) return false;
  const float dx=world.walkers[i].x-kTechnocopiaBulletinX,dz=world.walkers[i].z-kTechnocopiaBulletinZ;
  return dx*dx+dz*dz<=4.f;
 }
 std::string doorPromptLines(unsigned presence) const {
  if(shopVisit.active) return ""; // inside a shop, no street door prompt applies
  std::string out;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) {
   if(bossSpotClaimsPress(i)) continue;
   std::string line;
   if(world.area==AreaId::Market && world.nearMarketFrontDoor(i) && !world.nearGate(i)) line="Press Confirm to step out to Green Street, in front of the Worcester Public Market.";
   else if(world.area==AreaId::PortlandStreet && world.nearTechnocopiaEntrance(i)) line="Press Confirm to enter Technocopia.";
   else if(world.area==AreaId::TechnocopiaLobby && world.nearTechnocopiaExit(i)) line="Press Confirm to leave Technocopia.";
   else if(world.area==AreaId::TechnocopiaLobby && world.nearTechnocopiaElevator(i)) line="Press Confirm to ride the elevator to floor 6.";
   else if(world.area==AreaId::TechnocopiaResearch && world.nearTechnocopiaElevator(i)) line="Press Confirm to ride the elevator to the lobby.";
   else if(nearTechnocopiaBulletin(i)) line="Press Confirm to read the bulletin board.";
   else if(world.area==AreaId::SouthbridgeStreet && missRamen.nearDiner(world.walkers,i) && (!world.nearGate(i) || !stayInAreaReason().empty()))
    line="Press Confirm to step inside Miss Ramen."; // Living Worcester PR4: the door is a door, no examine gate
   else if(world.area==AreaId::SouthbridgeStreet && bettysExterior.nearBettys(world.walkers,i) && !world.nearGate(i)) {
    // Living Worcester remaining-items: exterior beats are
    // physical inspection at five visible features; the prompt
    // names the next feature and only promises Confirm at it.
    if(bettysExterior.sequenceComplete&&bettysInterior.sequenceComplete) line="Press Confirm for a return visit to Hurricane Betty's.";
    else if(bettysExterior.sequenceComplete) line="Press Confirm to step inside Hurricane Betty's.";
    else if(bettysExterior.nearNextFeature(world.walkers,i,world.visits[7]))
     line=std::string("Press Confirm to inspect ")+HurricaneBettysExterior::featureWhere(bettysExterior.nextStepForVisit(world.visits[7]))+" at Hurricane Betty's.";
    else line=std::string("Hurricane Betty's: inspect ")+HurricaneBettysExterior::featureWhere(bettysExterior.nextStepForVisit(world.visits[7]))+".";
   }
   else continue;
   if(out.empty()) out.reserve(80*std::popcount(presence&4095u)); else out+='\n'; // perf depth 4: lazy reserve, empty stays allocation-free
   appendPlayerLabel(out,i); out+=": "; out+=line;
  }
  return out;
 }
 // Feel Alive A10: the chat branch of the interact routing loop,
 // shared by the loop, the chat prompt, and the NPC prompt
 // suppression, so all three agree on which press opens a chat.
 // chatBranchId: the chat speaker id the routing branch would open
 // for this player (a nearby spot, the fortune-read gate for the
 // panel, the gate guard), or -1. The routing loop calls this after
 // every higher branch has had its chance, so it needs no priority
 // check of its own.
 int chatBranchId(unsigned i) const {
  // An open shop door outranks a passing chat walker too (Bram's
  // porter route crosses the Dead City stand's door): see
  // atOpenShopDoor.
  if(i>=12 || chats.active() || world.nearGate(i) || atOpenShopDoor(i)) return -1;
  const int id=chats.nearby(world,i,winter.progress.stage>0);
  if(id<0 || (id==5 && !fortune.complete())) return -1;
  return id;
 }
 // interactClaimedAboveChats: true when an interact branch routed
 // above the chat branch would claim this player's press. Mirrors
 // the routing loop guards exactly, in loop order: every boss
 // trigger (its start always succeeds once the guard holds, since
 // no fight is active here and defeat is the guard), the
 // Technocopia doors (same), the Union Station examine, the
 // Susano and Convergence branches (including their host-confirm
 // inner conditions), the Golden rematch, the fixed landmarks (all
 // unconditional once their guards hold), and the easter eggs. When
 // a new branch is added above the chat branch, it must be added
 // here too, or the chat prompt will lie about the press.
 bool interactClaimedAboveChats(unsigned i) const {
  if(i>=12) return true;
  const auto defeated=[this](BossId id) { return bossProgress.bosses[static_cast<std::size_t>(id)].defeated; };
  const auto area=world.area;
  if(area==AreaId::Canal && world.nearPressureHouse(i) && !defeated(BossId::KettleWarden)) return true;
  if(area==AreaId::PortlandStreet && world.nearLedgerOffice(i) && !defeated(BossId::CensusHen)) return true;
  if(area==AreaId::PortlandStreet && world.nearRailPlatform(i) && !defeated(BossId::RailConductor)) return true;
  if(area==AreaId::QuinsigamondLake && world.nearLakeShallows(i) && !defeated(BossId::BrineMatriarch)) return true;
  if(area==AreaId::WorcesterCommon && world.nearGeometryHall(i) && !defeated(BossId::ChalkComb)) return true;
  if(area==AreaId::NorwichStreet && world.nearMachineShop(i) && !defeated(BossId::LatticeBantam)) return true;
  if(area==AreaId::ElmPark && world.nearElmPark(i) && !defeated(BossId::BlizzardBroody)) return true;
  if(area==AreaId::QuinsigamondLake && world.nearOrchard(i) && !defeated(BossId::OrchardHen)) return true;
  if(area==AreaId::SouthbridgeStreet && world.nearChimneyworks(i) && !defeated(BossId::ChimneyRooster)) return true;
  if(area==AreaId::WorcesterCommon && world.nearBellTower(i) && !defeated(BossId::Bellringer)) return true;
  if(area==AreaId::KelleySquare && world.nearLibraryStacks(i) && !defeated(BossId::ArchivistChick)) return true;
  if(area==AreaId::ShrewsburyStreet && world.nearTradingFloor(i) && !defeated(BossId::BrothBroker)) return true;
  if(area==AreaId::PortlandStreet && world.nearLanternHouse(i) && !defeated(BossId::LanternFowl)) return true;
  if(area==AreaId::PortlandStreet && world.nearTechnocopiaEntrance(i)) return true;
  if(area==AreaId::TechnocopiaLobby && world.nearTechnocopiaExit(i)) return true;
  if(world.inTechnocopia() && world.nearTechnocopiaElevator(i)) return true;
  if(nearTechnocopiaBulletin(i)) return true;
  if(area==AreaId::PortlandStreet && world.nearUnionStation(i) && !world.nearGate(i)) return true;
  if(area==AreaId::WorcesterCommon && world.nearGlassGarden(i) && !defeated(BossId::Glassbeak)) return true;
  if(area==AreaId::KelleySquare && world.nearPorkHouse(i) && !defeated(BossId::ChashuEmperor)) return true;
  if(area==AreaId::Canal && world.nearBrothLab(i) && !defeated(BossId::TonkotsuTitan)) return true;
  if(area==AreaId::WorcesterCommon && world.nearTruffleHouse(i) && !defeated(BossId::TruffleTyrant)) return true;
  if(area==AreaId::WorcesterCommon && world.nearConvergenceCircle(i) && susanoGateOpen(bossProgress,domain) && !bossProgress.susanoDefeated && (!susanoChoice.active || hostConfirms(static_cast<int>(i)))) return true;
  if(area==AreaId::WorcesterCommon && world.nearConvergenceCircle(i) && convergence.nearNextSeat(world.walkers,i) && convergenceEarned(bossProgress) && !convergence.complete && (!convergence.nextUnlocks() || hostConfirms(static_cast<int>(i)))) return true;
  if(area==AreaId::Market && world.nearGoldenRematch(i) && !world.nearGate(i) && goldenRematchAvailable(bossProgress)) return true;
  if(area==AreaId::Market && world.nearMarketFrontDoor(i) && !world.nearGate(i)) return true;
  if(area==AreaId::Market && world.nearGreenHillPark(i) && !world.nearGate(i)) return true;
  if(area==AreaId::WorcesterCommon && turtle.nearStatue(world.walkers,i)) return true;
  if(area==AreaId::WorcesterCommon && worcesterCommon.nearCommon(world.walkers,i) && !world.nearGate(i)) return true;
  if(area==AreaId::WorcesterCommon && world.nearMechanicsHall(i) && !world.nearGate(i)) return true;
  if(area==AreaId::WorcesterCommon && world.nearBancroftTower(i) && !world.nearGate(i)) return true;
  if(area==AreaId::SouthbridgeStreet && missRamen.nearDiner(world.walkers,i) && (!world.nearGate(i) || !stayInAreaReason().empty())) return true;
  if(area==AreaId::SouthbridgeStreet && totalityWall.nearWall(world.walkers,i) && !world.nearGate(i)) return true;
  if(area==AreaId::SouthbridgeStreet && bettysExterior.nearBettys(world.walkers,i) && !world.nearGate(i)) return true;
  if(area==AreaId::Canal && world.nearBlackstoneCanal(i) && !world.nearGate(i)) return true;
  if(area==AreaId::NorwichStreet && world.nearAntiquarianSociety(i) && !world.nearGate(i)) return true;
  if(easterEggs.nearestEgg(world.walkers[i].x,world.walkers[i].z,area)>=0) return true;
  return false;
 }
 // chatWinsForPlayer: the chat branch would win this player's Confirm
 // press (a speaker is near and no higher branch claims the press).
 bool chatWinsForPlayer(unsigned i) const { return chatBranchId(i)>=0 && !interactClaimedAboveChats(i); }
 // One prompt line per present player whose Confirm press would open
 // a chat, naming the speaker.
 std::string chatPromptLines(unsigned presence) const {
  std::string out;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) {
   if(talkPromptSuppressedBySelection(i)) continue;
   const int id=chatBranchId(i);
   if(id<0 || interactClaimedAboveChats(i)) continue;
   if(out.empty()) out.reserve(80*std::popcount(presence&4095u)); else out+='\n'; // perf depth 4: lazy reserve, empty stays allocation-free
   appendPlayerLabel(out,i); out+=": Press Confirm to chat with "; out+=kChatNames[static_cast<std::size_t>(id)]; out+='.';
  }
  // Batch F (R5): the story signal rides the prompt block when a
  // prompt line was emitted, so the indicator appears exactly when
  // the prompt would appear (selection-suppressed lines carry no
  // signal). promptSignalSuffix is empty outside the Market.
  if(!out.empty()) { const std::string sig=promptSignalSuffix(); if(!sig.empty()) out+="\n"+sig; }
  return out;
 }
 // Feel Alive A14: one prompt line per present player standing near a
 // present roster NPC or Southbridge local, for the top of the guide.
 // Mirrors the interact routing guards exactly (nearestNpc + !nearGate),
 // so the prompt names the NPC a press would actually talk to. Roster
 // display names match the routing branch (name + optional title).
 // Landmark overlaps resolve to the landmark in routing (the design
 // keeps NPCs clear of landmark triggers); the prompt is advisory.
 // A10: no NPC prompt when the chat branch would win the press (the
 // cook chat spot sits 0.4 from Mara, inside her talk radius, so the
 // chat wins there during her hours and the NPC prompt would lie).
 std::string npcPromptLines(unsigned presence) const {
  std::string out;
  bool talkPromptEmitted=false;
  std::array<std::string,kSouthbridgeNpcCount+kNpcCount> awayLines;
  std::array<bool,kSouthbridgeNpcCount+kNpcCount> awayEmitted{};
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) {
   if(talkPromptSuppressedBySelection(i)) continue;
   if(chatWinsForPlayer(i)) continue;
   // A door, landmark or egg routed above the chats takes the press
   // (June the cook stands at Miss Ramen's door): no talk prompt then.
   if(interactClaimedAboveChats(i)) continue;
   const char* name=nullptr;
   const char* title=nullptr;
   if(world.area==AreaId::SouthbridgeStreet) {
    const auto nearSb=southbridgeNpcs.nearestNpc(world.walkers[i].x,world.walkers[i].z);
    if(nearSb!=SouthbridgeNpcId::Count && !world.nearGate(i)) name=southbridgeNpcDef(nearSb).name;
   }
   if(name==nullptr) {
    const auto near=npcs.nearestNpc(world.walkers[i].x,world.walkers[i].z);
    if(near!=NpcId::Count && !world.nearGate(i)) { const auto& def=npcDef(near); name=def.name; title=def.title; }
   }
   if(name==nullptr && !world.nearGate(i)) {
    // NPC schedules depth: standing at a windowed NPC's spot outside
    // their hours reads the away line with the return hour instead of
    // silence. Nearest absent spot within the talk radius wins; no
    // Confirm is offered for someone who is not here.
    int awayId=-1;
    const char* awayName=nullptr;
    int awayStart=0,awayEnd=0;
    float bestD=4.f;
    if(world.area==AreaId::SouthbridgeStreet) {
     for(int k=0;k<kSouthbridgeNpcCount;k++) {
      const auto id=static_cast<SouthbridgeNpcId>(k);
      if(southbridgeNpcs.present(id)) continue;
      const auto& def=southbridgeNpcDef(id);
      const float dx=world.walkers[i].x-def.x,dz=world.walkers[i].z-def.z,d=dx*dx+dz*dz;
      if(d<=bestD) { bestD=d; awayId=k; awayName=def.name; awayStart=def.startHour; awayEnd=def.endHour; }
     }
    }
    for(int k=0;k<kNpcCount;k++) {
     const auto id=static_cast<NpcId>(k);
     if(npcs.present(id)) continue;
     const auto& def=npcDef(id);
     if(def.area!=world.area) continue;
     const float dx=world.walkers[i].x-def.x,dz=world.walkers[i].z-def.z,d=dx*dx+dz*dz;
     if(d<=bestD) { bestD=d; awayId=kSouthbridgeNpcCount+k; awayName=def.name; awayStart=def.startHour; awayEnd=def.endHour; }
    }
    if(awayId>=0 && !awayEmitted[static_cast<std::size_t>(awayId)]) {
     // Depth pass 4: the away line is a fact about the spot, not an
     // action for each player standing there; print it once for the
     // party instead of once per walker in the radius.
     awayEmitted[static_cast<std::size_t>(awayId)]=true;
     auto& away=awayLines[static_cast<std::size_t>(awayId)];
     if(away.empty()) away=scheduleAwayText(awayName,awayStart,awayEnd,clock.hour());
     if(!away.empty()) {
      if(out.empty()) out.reserve(64*std::popcount(presence&4095u));
      else out+='\n';
      appendPlayerLabel(out,i);
      out+=": ";
      out+=away;
     }
    }
    continue;
   }
   if(name==nullptr) continue;
   if(out.empty()) out.reserve(64*std::popcount(presence&4095u));
   else out+='\n';
   appendPlayerLabel(out,i);
   out+=": Press Confirm to talk to ";
   out+=name;
   if(title!=nullptr && *title) { out+=" ("; out+=title; out+=')'; }
   out+='.';
   talkPromptEmitted=true;
  }
  // Batch F (R5): the story signal rides the prompt block when a
  // prompt line was emitted, so the indicator appears exactly when
  // the prompt would appear (selection-suppressed lines carry no
  // signal). promptSignalSuffix is empty outside the Market. An away
  // line alone does not carry the signal: nobody is there to talk to.
  if(talkPromptEmitted) { const std::string sig=promptSignalSuffix(); if(!sig.empty()) out+="\n"+sig; }
  return out;
 }
 // Feel Alive A11: the walk-up branch of the interact routing loop,
 // now serving the single-candidate walk-up prompt derivation (the
 // loop itself resolves through talkCandidates since NPC selection
 // Batch 2, because a cycled pick must override the priority order
 // that walkupWinsForPlayer encodes). walkupBranchIndex: the speaker
 // index the routing branch would open for this player (a nearby
 // speaker, the gate guard), or -1. The prompt pairs it with
 // interactClaimedAboveWalkups, so the prompt and the press agree
 // for single-candidate players; multi-candidate players read the
 // selection line instead.
 // City Pantry: a vendor is open by their hour window or, for the
 // rain vendor, while the rain is felt outdoors.
 // The Sunday Hall (sunday_hall.h): open on world days 7, 14, 21...
 // from 9 AM to 4 PM.
 bool sundayHallOpenNow() const { return sundayHallOpen(clock.day,clock.hour()); }
 bool pantryOpen(int vendor) const {
  if(vendor<0 || vendor>=kPantryVendorCount) return false;
  return pantryVendorOpen(kPantryVendors[static_cast<std::size_t>(vendor)],clock.hour(),localWeather().rainFelt());
 }
 // An open district shop door the player stands at outranks ambient
 // walk-up talk, like the Ajitama booth and the sparring mat: eleven
 // doors had a walk-up speaker within reach (Owen at The Conservatory,
 // Sal and Ray at Ledger & Ladle, ...), and the speaker's line ate
 // every order press while the guide promised the bowl (HW-1b). The
 // speaker stays reachable from their far side, outside the door.
 // Roster NPCs and the story bodies still win at a door.
 bool atOpenShopDoor(unsigned i) const {
  if(i>=12 || world.nearGate(i)) return false;
  return openShopAt(world.area,world.walkers[i].x,world.walkers[i].z,bossProgress)!=nullptr;
 }
 int walkupBranchIndex(unsigned i) const {
  if(i>=12 || chats.active() || world.nearGate(i) || atOpenShopDoor(i)) return -1;
  return nearestWalkupSpeaker(world.area,world.walkers[i].x,world.walkers[i].z);
 }
 // interactClaimedAboveWalkups: true when an interact branch routed
 // above the walk-up branch would claim this player's press. Mirrors
 // the routing loop guards exactly, in loop order: everything above
 // the chats (interactClaimedAboveChats), the chat branch itself (a
 // nearby chat spot always opens: chats.open fails only while a chat
 // is active, and the loop returns before the branches then), the
 // Southbridge locals, the Broth Walkers (no gate guard in routing,
 // none here), and roster talk. When a new branch is added above the
 // walk-up branch, it must be added here too, or the walk-up prompt
 // will lie about the press. Roster talk routes before walk-ups, so
 // a roster prompt and a walk-up prompt can never both show for one
 // player: npcPromptLines needs no walk-up suppression.
 // interactClaimedAboveMonologues: the branches above the monologue
 // speakers (everything above the chats, the chat, the Southbridge
 // locals, the Broth Walkers, roster talk). A monologue prompt shows
 // only where none of these takes the press.
 bool interactClaimedAboveMonologues(unsigned i) const {
  if(i>=12) return true;
  if(interactClaimedAboveChats(i)) return true;
  if(chatBranchId(i)>=0) return true;
  if(world.area==AreaId::SouthbridgeStreet) {
   const auto nearSb=southbridgeNpcs.nearestNpc(world.walkers[i].x,world.walkers[i].z);
   if(nearSb!=SouthbridgeNpcId::Count && !world.nearGate(i)) return true;
  }
  if(brothWalkers.nearWalker(world.walkers,i)) return true;
  if(npcs.nearestNpc(world.walkers[i].x,world.walkers[i].z)!=NpcId::Count && !world.nearGate(i)) return true;
  return false;
 }
 // interactClaimedAboveWalkups: interactClaimedAboveMonologues, then
 // the monologue speakers and the story bodies, which route between
 // roster talk and the walk-ups.
 bool interactClaimedAboveWalkups(unsigned i) const {
  if(i>=12) return true;
  if(interactClaimedAboveMonologues(i)) return true;
  // The monologue speakers route after roster talk and before walk-ups:
  // Irene stands 3 from Anselm Crowe in the Canal and Otis 3 from
  // Brother Amos in Kelley Square, and between them the walk-up prompt
  // named the speaker while the press started the monologue.
  if(monologueClaimsPress(i)) return true;
  // Story-quest NPC bodies route after roster talk and before
  // walk-ups (like Anselm Crowe in the Canal), so a body in reach
  // claims the press over a walk-up speaker.
  // At Auntie Lan's cart the body branch yields to the pantry (the
  // debate teams' table stands 0.5 away), so the body claims nothing there.
  if(!world.nearGate(i) && nearestPantryVendor(world.area,world.walkers[i].x,world.walkers[i].z)<0
     && nearStoryNpcBody(world.area,world.walkers[i].x,world.walkers[i].z)) return true;
  return false;
 }
 // walkupWinsForPlayer: the walk-up branch would win this player's
 // Confirm press (a speaker is near and no higher branch claims it).
 bool walkupWinsForPlayer(unsigned i) const { return walkupBranchIndex(i)>=0 && !interactClaimedAboveWalkups(i); }
 // A monologue speaker in reach claims the press (part of
 // interactClaimedAboveWalkups): those branches
 // (Anselm Crowe, Brother Amos Tally, Silas Vane, the visionary, Marty
 // Vale, Odell Fenn, Marisol Vega, Walter Pruitt) route after roster
 // talk and before the story bodies, walk-ups and the shop door.
 bool monologueClaimsPress(unsigned i) const {
  if(i>=12 || world.nearGate(i)) return false;
  const AreaId a=world.area; const float x=world.walkers[i].x,z=world.walkers[i].z;
  return nearCrazyNpc(a,x,z)
   || (eggPreacherPresent() && nearEggPreacher(a,x,z))
   || (falseFlagPresent() && nearFalseFlag(a,x,z))
   || (visionaryPresent() && nearVisionary(a,x,z))
   || (fourChickensPresent() && nearFourChickens(a,x,z))
   || (fourLivesPresent() && nearFourLives(a,x,z))
   || (ajitamaOrDeathPresent() && nearAjitamaOrDeath(a,x,z))
   || (eightChickensPresent() && nearEightChickens(a,x,z));
 }
 // shopOrderWinsForPlayer: a Confirm press here orders at the open
 // district shop door (or, with Guard held, starts its sparring
 // rematch). Mirrors the routing loop above the shop branch: the boss
 // triggers, landmarks and eggs (interactClaimedAboveChats, inside
 // interactClaimedAboveWalkups), the chat, Southbridge, Broth Walker,
 // roster, monologue and story-body branches (also in it), and any
 // talk candidate. Walk-ups, chat walkers and the Stuggle Brother
 // yield to an open door (atOpenShopDoor), so they never block it.
 // The guide offers the bowl only where this holds: a liberated
 // venue's door overlaps a landmark (The Gilded Ladle and Bancroft
 // Tower) or a monologue speaker (Marty Vale at the Dead City stand),
 // and there the press reads the landmark or the speaker instead.
 // stuggleClaimsPress: the Stuggle Brother answers the player
 // standing beside him (within 2), after walk-up talk and before the
 // shop door and every quest object, plaque, WooBox and pet. He used
 // to answer any player's press whenever anyone stood beside him.
 bool stuggleClaimsPress(unsigned i) const {
  if(i>=12 || world.area!=AreaId::KelleySquare || !stuggle.present || atOpenShopDoor(i)) return false;
  return stuggle.nearestPlayerDistance(world.walkers,1u<<i)<=2.f;
 }
 // talkLevelClaimsPress: a branch at or above the talk branches, or
 // the Stuggle Brother, takes this player's press, so none of the
 // prompts for the branches routed after them (the shop door, the
 // rematch, residents, quest objects, the pantry, plaques, WooBoxes,
 // markers, the booth, the mat, pets) may show for this player.
 bool talkLevelClaimsPress(unsigned i) const {
  return interactClaimedAboveWalkups(i) || !talkCandidates(i).empty() || stuggleClaimsPress(i);
 }
 // laterChainObjectAt: the low-priority thing a press at (x,z) would
 // reach once nothing above it claims the press, in routing order (a
 // Wave 2 resident, an Unclaimed Bowl sighting, Stolen Broth evidence,
 // a Wave 3 plaque, a WooBox, a lived-in marker, the booth, the mat, a
 // street pet), as kind*1000+index, or -1. Pets are only near in the
 // current area.
 int laterChainObjectAt(AreaId area,float x,float z) const {
  if(const int w2=wave2Residents.nearest(area,x,z); w2>=0) return 1000+w2;
  if(const int bs=nearestBowlSighting(quests,area,x,z); bs>=0) return 2000+bs;
  if(const int be=nearestBrothEvidence(quests,area,x,z); be>=0) return 3000+be;
  if(const int p3=wave3Lore.nearestPlaque(area,x,z); p3>=0) return 4000+p3;
  if(const int wb=wooBoxes.nearestWooBox(area,x,z); wb>=0) return 5000+wb;
  if(const int wm=nearestWorcesterMarker(area,x,z); wm>=0) return 6000+wm;
  if(completeGameMode && nearAjitamaBooth(area,x,z)) return 7000;
  if(completeGameMode && nearSparringMat(area,x,z)) return 8000;
  if(area==world.area) if(const int pet=streetPets.nearestPet(x,z); pet>=0) return 9000+pet;
  return -1;
 }
 // laterChainTakesPressFromPage: during a long banner, Confirm beside
 // one of those things reaches it rather than turning the page, unless
 // the banner came from a press at that same thing (then Confirm reads
 // on, as at a speaker whose line is paged).
 bool laterChainTakesPressFromPage(unsigned i) const {
  if(i>=12) return false;
  const int here=laterChainObjectAt(world.area,world.walkers[i].x,world.walkers[i].z);
  if(here<0) return false;
  return ambientPressArea!=world.area || laterChainObjectAt(ambientPressArea,ambientPressX,ambientPressZ)!=here;
 }
 // pantryTakesPressFromPage: the same rule for a pantry vendor. A
 // vendor's first line can run long (a new Bowl Builder ingredient is
 // named under it); Confirm at that vendor reads it through before the
 // next line, and Confirm at another vendor still reaches them.
 bool pantryTakesPressFromPage(unsigned i) const {
  if(i>=12) return false;
  const int here=nearestPantryVendor(world.area,world.walkers[i].x,world.walkers[i].z);
  if(here<0) return false;
  return ambientPressArea!=world.area || nearestPantryVendor(ambientPressArea,ambientPressX,ambientPressZ)!=here;
 }
 // readingOnWherePressed: player i made the last world press, that press
 // posted the banner on screen, and they still stand where they pressed
 // (inside 0.6). Not inside a shop: the interior has its own presses.
 // Next fact on the next press: a landmark examine holds for 240 ticks,
 // and a press inside that window used to do nothing at all. Once the
 // player who started it has the banner on its last page (and it has
 // been up half a second, so a double tap can't skip a fact), their next
 // press ends it and the branch shows the next fact.
 template<class Examine> void releaseReadExamine(Examine& e,unsigned i) {
  if(!e.active || e.activePlayer!=static_cast<int>(i) || e.dialogueTicks>210 || ambientPaging()) return;
  e.active=false; e.activePlayer=-1; e.dialogueTicks=0;
  if constexpr(requires { e.activeEgg; }) e.activeEgg=-1;
 }
 bool readingOnWherePressed(unsigned i) const {
  if(i>=12 || shopVisit.active || gearTest.active || static_cast<int>(i)!=ambientPressBy || ambientPressArea!=world.area) return false; // the pressure test's Confirm is a timed press, never a page turn
  if(ambientPressBanner.empty() || ambientText!=ambientPressBanner) return false;
  const float dx=world.walkers[i].x-ambientPressX,dz=world.walkers[i].z-ambientPressZ;
  return dx*dx+dz*dz<=0.36f;
 }
 // ownMonologuePagesLeft: player i is listening to a monologue whose
 // current page is the banner and runs past one screen. Confirm shows
 // the rest of that page before the next one ("Confirm: more" used to
 // skip straight to the next page, so half of each page went unread).
 bool ownMonologuePagesLeft(unsigned i) const {
  if(i>=12) return false;
  const int p=static_cast<int>(i);
  auto own=[&](const auto& m) { return m.active() && m.owner==p && ambientText==m.bannerText(); };
  return own(crazyNpc) || own(eggPreacher) || own(falseFlag) || own(visionary)
   || own(fourChickens) || own(eightChickens) || own(fourLives) || own(ajitamaOrDeath);
 }
 bool shopOrderWinsForPlayer(unsigned i) const {
  if(!atOpenShopDoor(i) || bossChallengeAt(i)!=BossId::Count) return false;
  return !interactClaimedAboveWalkups(i) && talkCandidates(i).empty();
 }
 // One prompt line per present player whose Confirm press would talk
 // to a walk-up speaker, naming the speaker. Same per-player prefix
 // style as npcPromptLines; the line rotates nothing, the talk does.
 // Crazy NPC prompt: one line per present player at Anselm Crowe's
 // spot whose Confirm press would start/advance the rant.
 std::string crazyNpcPromptLines(unsigned presence) const {
  std::string out;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && !world.nearGate(i) && !interactClaimedAboveMonologues(i) &&
      nearCrazyNpc(world.area,world.walkers[i].x,world.walkers[i].z)) {
   if(!out.empty()) out+='\n';
   appendPlayerLabel(out,i);
   out+=crazyNpc.active() && crazyNpc.owner==static_cast<int>(i)
     ?": Press Confirm for the next page of Professor Anselm Crowe's rant, or Dodge to walk away."
     :": Press Confirm to talk to Professor Anselm Crowe. He has opinions. Loud ones.";
  }
  return out;
 }
 // Egg preacher prompt (Boss 2026-12-17): Brother Amos Tally only
 // stands in Kelley Square after the opening four-egg order has
 // resolved (opening victory or a defeat); before that, his sermon
 // has not happened and he is not there to prompt for.
 bool eggPreacherPresent() const { return progress.openingVictory || progress.defeats>0; }
 std::string eggPreacherPromptLines(unsigned presence) const {
  std::string out;
  if(!eggPreacherPresent()) return out;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && !world.nearGate(i) && !interactClaimedAboveMonologues(i) &&
      nearEggPreacher(world.area,world.walkers[i].x,world.walkers[i].z)) {
   if(!out.empty()) out+='\n';
   appendPlayerLabel(out,i);
   out+=eggPreacher.active() && eggPreacher.owner==static_cast<int>(i)
     ?": Press Confirm for the next page of Brother Amos Tally's sermon, or Dodge to walk away."
     :": Press Confirm to talk to Brother Amos Tally. He has been counting eggs for thirty years.";
  }
  return out;
 }
 // False flag prompt (Boss 2026-12-17): Silas Vane only stands in
 // Elm Park after the opening four-egg order has resolved (opening
 // victory or a defeat); before that, there is no incident for him
 // to call staged and he is not there to prompt for.
 bool falseFlagPresent() const { return progress.openingVictory || progress.defeats>0; }
 std::string falseFlagPromptLines(unsigned presence) const {
  std::string out;
  if(!falseFlagPresent()) return out;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && !world.nearGate(i) && !interactClaimedAboveMonologues(i) &&
      nearFalseFlag(world.area,world.walkers[i].x,world.walkers[i].z)) {
   if(!out.empty()) out+='\n';
   appendPlayerLabel(out,i);
   out+=falseFlag.active() && falseFlag.owner==static_cast<int>(i)
     ?": Press Confirm for the next page of Silas Vane's accusation, or Dodge to walk away."
     :": Press Confirm to talk to Silas Vane. He does not believe it was an accident.";
  }
  return out;
 }
 // Visionary prompt (Boss 2026-12-17): Vera Lumen only stands on
 // Worcester Common after the opening four-egg order has resolved
 // (opening victory or a defeat); before that, there is no
 // visionary act for her to worship and she is not there to prompt
 // for.
 bool visionaryPresent() const { return progress.openingVictory || progress.defeats>0; }
 std::string visionaryPromptLines(unsigned presence) const {
  std::string out;
  if(!visionaryPresent()) return out;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && !world.nearGate(i) && !interactClaimedAboveMonologues(i) &&
      nearVisionary(world.area,world.walkers[i].x,world.walkers[i].z)) {
   if(!out.empty()) out+='\n';
   appendPlayerLabel(out,i);
   out+=visionary.active() && visionary.owner==static_cast<int>(i)
     ?": Press Confirm for the next page of Vera Lumen's praise, or Dodge to walk away."
     :": Press Confirm to talk to Vera Lumen. She saw history get slurped into existence.";
  }
  return out;
 }
 // Four chickens prompt (Boss 2026-12-17): Marty Vale only stands
 // on Norwich Street after the player has defeated at least four
 // chickens, counted by sealCount (defeated regional chickens, one
 // seal each, gameplay/boss_progress.h); before that there are not
 // four birds down for him to celebrate.
 bool fourChickensPresent() const { return sealCount(bossProgress)>=4; }
 std::string fourChickensPromptLines(unsigned presence) const {
  std::string out;
  if(!fourChickensPresent()) return out;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && !world.nearGate(i) && !interactClaimedAboveMonologues(i) &&
      nearFourChickens(world.area,world.walkers[i].x,world.walkers[i].z)) {
   if(!out.empty()) out+='\n';
   appendPlayerLabel(out,i);
   out+=fourChickens.active() && fourChickens.owner==static_cast<int>(i)
     ?": Press Confirm for the next page of Marty Vale's celebration, or Dodge to walk away."
     :": Press Confirm to talk to Marty Vale. Four birds down, and he is counting.";
  }
  return out;
 }
 // Four lives prompt (Boss 2026-12-17): Odell Fenn only stands
 // on Shrewsbury Street after at least four chickens are defeated
 // (sealCount>=4, defeated regional chickens); before that, there
 // is no tally of fours for him to count and he is not there to
 // prompt for.
 bool fourLivesPresent() const { return sealCount(bossProgress)>=4; }
 std::string fourLivesPromptLines(unsigned presence) const {
  std::string out;
  if(!fourLivesPresent()) return out;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && !world.nearGate(i) && !interactClaimedAboveMonologues(i) &&
      nearFourLives(world.area,world.walkers[i].x,world.walkers[i].z)) {
   if(!out.empty()) out+='\n';
   appendPlayerLabel(out,i);
   out+=fourLives.active() && fourLives.owner==static_cast<int>(i)
     ?": Press Confirm for the next page of Odell Fenn's tally, or Dodge to walk away."
     :": Press Confirm to talk to Odell Fenn. He is counting the fours.";
  }
  return out;
 }
 // Ajitama or death prompt (Boss 2026-12-17): Marisol Vega only
 // stands on Portland Street after the player has defeated at
 // least four chickens, counted by sealCount (defeated regional
 // chickens, one seal each, gameplay/boss_progress.h); before
 // that there is no revolution for her to declare. At eight
 // defeated chickens she is gone (Boss continuity 2026-12-17):
 // the Golden Chicken ripped her apart with a black hole, as
 // Walter Pruitt recounts, so she is present at four to seven
 // seals and absent from eight on.
 bool ajitamaOrDeathPresent() const { const int seals=sealCount(bossProgress); return seals>=4 && seals<8; }
 std::string ajitamaOrDeathPromptLines(unsigned presence) const {
  std::string out;
  if(!ajitamaOrDeathPresent()) return out;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && !world.nearGate(i) && !interactClaimedAboveMonologues(i) &&
      nearAjitamaOrDeath(world.area,world.walkers[i].x,world.walkers[i].z)) {
   if(!out.empty()) out+='\n';
   appendPlayerLabel(out,i);
   out+=ajitamaOrDeath.active() && ajitamaOrDeath.owner==static_cast<int>(i)
     ?": Press Confirm for the next page of Marisol Vega's declaration, or Dodge to walk away."
     :": Press Confirm to talk to Marisol Vega. The famine of ajitama is over.";
  }
  return out;
 }
 // Eight chickens prompt (Boss 2026-12-17): Walter Pruitt only
 // stands in the Canal District after the player has defeated at
 // least eight chickens, counted by sealCount; by then Marisol
 // Vega and her ajitama-or-death sermon are gone, and Walter is
 // the reckoning that remains.
 bool eightChickensPresent() const { return sealCount(bossProgress)>=8; }
 std::string eightChickensPromptLines(unsigned presence) const {
  std::string out;
  if(!eightChickensPresent()) return out;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && !world.nearGate(i) && !interactClaimedAboveMonologues(i) &&
      nearEightChickens(world.area,world.walkers[i].x,world.walkers[i].z)) {
   if(!out.empty()) out+='\n';
   appendPlayerLabel(out,i);
   out+=eightChickens.active() && eightChickens.owner==static_cast<int>(i)
     ?": Press Confirm for the next page of Walter Pruitt's reckoning, or Dodge to walk away."
     :": Press Confirm to talk to Walter Pruitt. Eight birds down, and he is counting the cost.";
  }
  return out;
 }
 // Story-quest NPC body prompt: one line per present player at a
 // body's Market table whose Confirm press would talk to that
 // body. Mirrors the routing precedence above the body branch
 // (landmarks and boss triggers, chats, Broth Walkers, roster
 // talk), so the prompt never names a body a higher branch would
 // pre-empt in a talk-disc overlap lens.
 int storyNpcBodyBranchIndex(unsigned i) const {
  if(i>=12 || chats.active() || world.nearGate(i)) return -1;
  if(interactClaimedAboveChats(i) || chatBranchId(i)>=0) return -1;
  if(brothWalkers.nearWalker(world.walkers,i)) return -1;
  if(npcs.nearestNpc(world.walkers[i].x,world.walkers[i].z)!=NpcId::Count) return -1;
  // Auntie Lan's cart (4.5,-6) stands 0.5 from the debate teams'
  // table (4.9,-6.3): the pantry prompt claims that press, so the
  // body prompt must not promise it (prompt/press agreement).
  if(nearestPantryVendor(world.area,world.walkers[i].x,world.walkers[i].z)>=0) return -1;
  return nearestStoryNpcBody(world.area,world.walkers[i].x,world.walkers[i].z);
 }
 std::string storyNpcBodyPromptLines(unsigned presence) const {
  std::string out;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) {
   const int body=storyNpcBodyBranchIndex(i);
   if(body<0) continue;
   if(!out.empty()) out+='\n';
   appendPlayerLabel(out,i);
   out+=": Press Confirm to talk to ";
   out+=kStoryNpcBodies[static_cast<std::size_t>(body)].displayName;
   out+='.';
  }
  return out;
 }
 std::string walkupPromptLines(unsigned presence) const {
  std::string out;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) {
   if(talkPromptSuppressedBySelection(i)) continue;
   const int speaker=walkupBranchIndex(i);
   if(speaker<0 || interactClaimedAboveWalkups(i)) continue;
   // The press skips walk-up talk at a diegetic stall (Vera's stall
   // overlaps the Ajitama Toss Booth), so the prompt must too, or it
   // names Vera while Confirm starts the toss.
   if(completeGameMode && (nearAjitamaBooth(world.area,world.walkers[i].x,world.walkers[i].z) ||
                           nearSparringMat(world.area,world.walkers[i].x,world.walkers[i].z))) continue;
   if(out.empty()) out.reserve(80*std::popcount(presence&4095u)); else out+='\n'; // perf depth 4: lazy reserve, empty stays allocation-free
   appendPlayerLabel(out,i); out+=": Press Confirm to talk to "; out+=walkupName(speaker); out+='.';
  }
  // Batch F (R5): the story signal rides the prompt block when a
  // prompt line was emitted, so the indicator appears exactly when
  // the prompt would appear (selection-suppressed lines carry no
  // signal). promptSignalSuffix is empty outside the Market.
  if(!out.empty()) { const std::string sig=promptSignalSuffix(); if(!sig.empty()) out+="\n"+sig; }
  return out;
 }
 // People the Confirm press would actually talk to. Away-lines are
 // not included: nobody is there. Used so the quest line yields the
 // top of the guide, and the voice, to a person in reach.
 std::string nearbyTalkPrompt(unsigned presence) const {
  std::string out;
  auto add=[&](const std::string& block) {
   if(block.find("to talk")==std::string::npos && block.find("to chat")==std::string::npos) return;
   if(!out.empty()) out.push_back('\n');
   out+=block;
  };
  const auto b=talkPromptBlocks(presence);
  add(b.selection); add(b.chat); add(b.npc); add(b.walkup); add(b.crazy);
  add(b.preacher); add(b.falseFlag); add(b.visionary); add(b.fourChickens); add(b.fourLives); add(b.ajitamaOrDeath); add(b.eightChickens); add(b.storyBody);
  return out;
 }
 // The nine talk-prompt blocks, derived once. The exploration guide
 // reads them twice (the talk lead above, then the prompt list when no
 // talk leads), so it derives them once and hands them to both: each
 // block is several string builds, and building them twice was a
 // third of the guide's heap allocations every frame.
 struct TalkPromptBlocks { std::string selection,chat,npc,walkup,crazy,preacher,falseFlag,visionary,fourChickens,fourLives,ajitamaOrDeath,eightChickens,storyBody; };
 TalkPromptBlocks talkPromptBlocks(unsigned presence) const {
  return {selectionPromptLines(presence),chatPromptLines(presence),npcPromptLines(presence),walkupPromptLines(presence),crazyNpcPromptLines(presence),eggPreacherPromptLines(presence),falseFlagPromptLines(presence),visionaryPromptLines(presence),fourChickensPromptLines(presence),fourLivesPromptLines(presence),ajitamaOrDeathPromptLines(presence),eightChickensPromptLines(presence),storyNpcBodyPromptLines(presence)};
 }
 static std::string nearbyTalkPromptFrom(const TalkPromptBlocks& b) {
  std::string out;
  auto add=[&](const std::string& block) {
   if(block.find("to talk")==std::string::npos && block.find("to chat")==std::string::npos) return;
   if(!out.empty()) out.push_back('\n');
   out+=block;
  };
  add(b.selection); add(b.chat); add(b.npc); add(b.walkup); add(b.crazy);
  add(b.preacher); add(b.falseFlag); add(b.visionary); add(b.fourChickens); add(b.fourLives); add(b.ajitamaOrDeath); add(b.eightChickens); add(b.storyBody);
  return out;
 }
 // Batch F (R5): the signal vocabulary, defined once here and reused
 // by the prompt helpers, the guide head, and the counter text
 // (native.cpp). Every signal pairs a symbol with text, uses no hue
 // alone, and names its venue. Derived from persisted record state at
 // display time only: storyPendingQuest for a pending branch, the
 // stage table via questStageView for a beat landing this visit, and
 // storyQuestState for a result readable this visit. No parallel "has
 // new content" flag exists anywhere; reading a signal mutates
 // nothing. Priority at one trigger: Ready, then New, then Done; one
 // line. Story quests only (kind Story, in kStoryQuestOrder); the four
 // hand-built quests have no pending-branch derivation and show no
 // signal. Undiscovered quests show nothing (U0).
 //
 // Underway (guidance fix, 2026-12-17): a pending branch whose event is
 // under way (storyEventUnderway: the brief is taken, the player's part
 // in the world is not done) has no choice to make yet, so it is not
 // Ready. It signals Underway instead, after New and Done, which are
 // things the counter has for the player now.
 enum class StorySignalKind { None, New, Ready, Done, Underway };
 struct StorySignal { StorySignalKind kind; bool fresh; };
 // The first pending branch at this trigger whose choice can be made
 // now, or -1. storyPendingQuest still decides which modal opens.
 int storyChoiceReadyQuest(StoryTrigger trigger,int clock) const {
  for(const int quest:kStoryQuestOrder) {
   const QuestRecord* rec=questRecord(quest);
   if(rec==nullptr || !storyTriggerMatches(*rec,trigger)) continue;
   if(storyAtBranch(quest,clock,quests) && !storyEventUnderway(quest,quests)) return quest;
  }
  return -1;
 }
 StorySignal storySignalFor(StoryTrigger trigger,int clock) const {
  const bool pending=storyPendingQuest(quests,clock,trigger)>=0;
  if(pending && storyChoiceReadyQuest(trigger,clock)>=0) return {StorySignalKind::Ready,false};
  // New: a beat lands this visit when the fine stage is a Visit stage
  // whose threshold is this clock. Prefer a first beat over a later
  // beat; ties go to the first quest in kStoryQuestOrder.
  const QuestDerivationInputs in=derivationInputs();
  StorySignal best{StorySignalKind::None,false};
  for(const int quest:kStoryQuestOrder) {
   const QuestRecord* rec=questRecord(quest);
   if(rec==nullptr || rec->kind!=QuestKind::Story || !storyTriggerMatches(*rec,trigger)) continue;
   const QuestStageView view=questStageView(quest,in);
   if(view.lifecycle!=2 || view.stage==nullptr || view.stage->advanceKind!=StageAdvance::Visit || view.stage->advanceParam!=clock) continue;
   bool fresh=true;
   for(int s=0;s<rec->stageCount;s++) { const QuestStageDef* d=questStage(*rec,s); if(d->advanceKind==StageAdvance::Visit) { fresh=(s==view.fine); break; } }
   if(best.kind==StorySignalKind::None || (fresh && !best.fresh)) best={StorySignalKind::New,fresh};
   if(best.kind==StorySignalKind::New && best.fresh) break;
  }
  if(best.kind!=StorySignalKind::None) return best;
  for(const int quest:kStoryQuestOrder) {
   const QuestRecord* rec=questRecord(quest);
   if(rec==nullptr || rec->kind!=QuestKind::Story || !storyTriggerMatches(*rec,trigger)) continue;
   if(storyQuestState(quests,quest,clock).resultDue) return {StorySignalKind::Done,false};
  }
  if(pending) return {StorySignalKind::Underway,false};
  return {StorySignalKind::None,false};
 }
 std::string storySignalLine(StoryTrigger trigger,int clock) const {
  const StorySignal sig=storySignalFor(trigger,clock);
  const char* venue=trigger==StoryTrigger::Counter?"the counter":"the Market";
  switch(sig.kind) {
   case StorySignalKind::New: return std::string("[!] New at ")+venue+(sig.fresh?": a new story is waiting.":": a new story beat is waiting.");
   case StorySignalKind::Ready: return std::string("[?] Ready at ")+venue+": a story choice is waiting.";
   case StorySignalKind::Done: return std::string("[x] Done at ")+venue+": a finished story has a result to read.";
   case StorySignalKind::Underway: return std::string("[>] Under way: a story needs your part first. Its choice waits at ")+venue+" until then.";
   default: return {};
  }
 }
 std::string counterSignalLine() const { return storySignalLine(StoryTrigger::Counter,story.visits); }
 std::string marketSignalLine() const {
  // The sit-in waits at its ring, not on the screen, so its line says where.
  if(!sitIn.active && storyPendingQuest(quests,world.visits[0],StoryTrigger::Market)==kSitInQuest && storySignalFor(StoryTrigger::Market,world.visits[0]).kind==StorySignalKind::Ready)
   return sitInSat(quests)?"[?] Ready at the Market: tell the sit-in protesters how it went, at their ring in front of the counter.":"[?] Ready at the Market: a sit-in in front of the counter. Press Confirm at the protesters' ring.";
  // The Chairman waits by the side door; the regulars' crate starts it.
  if(!chairman.active && storyPendingQuest(quests,world.visits[0],StoryTrigger::Market)==kChairmanQuest && storySignalFor(StoryTrigger::Market,world.visits[0]).kind==StorySignalKind::Ready)
   return chairmanTried(quests)?"[?] Ready at the Market: tell the regulars at their crate by the west wall how it went with the Chairman.":"[?] Ready at the Market: the Chairman, a cat by the side door. Press Confirm at the regulars' crate by the west wall.";
  // A branch walked away from (or left idle) is set aside until the
  // next Market visit (marketStoryModalOpen's deferral test). The Ready
  // line used to stay up after the ambient note faded, so a player
  // waited in the Market for a choice that could not open this visit.
  { const int pending=storyPendingQuest(quests,world.visits[0],StoryTrigger::Market);
    if(pending>=0 && pending!=kSitInQuest && pending!=kChairmanQuest && world.exploring && world.area==AreaId::Market
       && !marketStoryModalOpen() && storySignalFor(StoryTrigger::Market,world.visits[0]).kind==StorySignalKind::Ready)
     return "[?] Set aside: the story choice you left reopens on your next Market visit. Leave through any gate and come back."; }
  return storySignalLine(StoryTrigger::Market,world.visits[0]);
 }
 // The sit-in's ring takes Confirm: quest 21 is the pending Market
 // branch, its modal is closed, and the eggs are not rolling.
 bool sitInRingWaiting() const {
  return world.exploring && world.area==AreaId::Market && !sitIn.active && !storyQuests.sitIn.open() && storyPendingQuest(quests,world.visits[0],StoryTrigger::Market)==kSitInQuest;
 }
 // The regulars' crate takes Confirm: quest 12 is the pending Market
 // branch, its modal is closed, and nobody is approaching the cat.
 // The gutter survey waits for rain: quest 4 is live with the bowl
 // handed over, the party is in the Market, and no other event runs.
 bool rainSurveyWaiting() const {
  return world.exploring && world.area==AreaId::Market && !rainSurvey.active && !medicinalTrial.active && !listening.active && !unfinishedTable.active && !tastingRun.active && !fourthChair.active && !pressurePanel.active && !chairman.active && !sitIn.active && !stormRun.active && !eggMarch.active
   && rainQuestLive(quests) && rainSurveying(quests) && !regional.has_value();
 }
 std::string rainSurveyWaitingLine() const {
  if(weather.rainFelt()) return "The Topology of Rain: it is raining. Step out to the awning edge with his bowl; he starts calling.";
  return "The Topology of Rain: the gutters are dry. "+weatherForecastText(weather)+". Then stand at the awning edge with his bowl.";
 }
 // The floor waits for the speaker: quest 6's argument is made, the
 // party is in the Market, and no other event runs.
 bool debateFloorWaiting() const {
  return world.exploring && world.area==AreaId::Market && !debateFloor.active && !rainSurvey.active && !medicinalTrial.active && !listening.active && !unfinishedTable.active && !tastingRun.active && !fourthChair.active && !pressurePanel.active && !chairman.active && !sitIn.active && !stormRun.active && !eggMarch.active
   && debateOnFloor(quests) && !regional.has_value();
 }
 // The blind trial waits at the trestle table: quest 9's brief is
 // taken, the party is in the Market, and no other event runs.
 bool medicinalTrialWaiting() const {
  return world.exploring && world.area==AreaId::Market && !medicinalTrial.active && !listening.active && !unfinishedTable.active && !tastingRun.active && !fourthChair.active && !pressurePanel.active && !debateFloor.active && !rainSurvey.active && !chairman.active && !sitIn.active && !stormRun.active && !eggMarch.active
   && trialQuestLive(quests) && trialRunning(quests) && !regional.has_value();
 }
 // The bench waits for the party: quest 10's brief is taken, the party
 // is in the Market, and no other event runs.
 bool listeningWaiting() const {
  return world.exploring && world.area==AreaId::Market && !listening.active && !unfinishedTable.active && !tastingRun.active && !fourthChair.active && !pressurePanel.active && !medicinalTrial.active && !debateFloor.active && !rainSurvey.active && !chairman.active && !sitIn.active && !stormRun.active && !eggMarch.active
   && listenQuestLive(quests) && listenSitting(quests) && !regional.has_value();
 }
 // The table waits for the party: quest 14's brief is taken, the party
 // is in the Market, and no other event runs.
 bool unfinishedTableWaiting() const {
  return world.exploring && world.area==AreaId::Market && !unfinishedTable.active && !tastingRun.active && !fourthChair.active && !pressurePanel.active && !listening.active && !medicinalTrial.active && !debateFloor.active && !rainSurvey.active && !chairman.active && !sitIn.active && !stormRun.active && !eggMarch.active
   && tableQuestLive(quests) && tableSitting(quests) && !regional.has_value();
 }
 // His two-top waits for the party: quest 16's brief is taken, the
 // party is in the Market, and no other event runs.
 bool tastingRunWaiting() const {
  return world.exploring && world.area==AreaId::Market && !tastingRun.active && !fourthChair.active && !pressurePanel.active && !unfinishedTable.active && !listening.active && !medicinalTrial.active && !debateFloor.active && !rainSurvey.active && !chairman.active && !sitIn.active && !stormRun.active && !eggMarch.active
   && orderQuestLive(quests) && orderSitting(quests) && !regional.has_value();
 }
 // The fourth chair waits for the party: quest 19's brief is taken, the
 // party is in the Market, and no other event runs.
 bool fourthChairWaiting() const {
  return world.exploring && world.area==AreaId::Market && !fourthChair.active && !pressurePanel.active && !tastingRun.active && !unfinishedTable.active && !listening.active && !medicinalTrial.active && !debateFloor.active && !rainSurvey.active && !chairman.active && !sitIn.active && !stormRun.active && !eggMarch.active
   && chairQuestLive(quests) && chairSitting(quests) && !regional.has_value();
 }
 // The engineers' cooker waits for the party: quest 7's brief is taken,
 // the party is in the Market, and no other event runs.
 bool pressurePanelWaiting() const {
  return world.exploring && world.area==AreaId::Market && !pressurePanel.active && !fourthChair.active && !tastingRun.active && !unfinishedTable.active && !listening.active && !medicinalTrial.active && !debateFloor.active && !rainSurvey.active && !chairman.active && !sitIn.active && !stormRun.active && !eggMarch.active
   && panelQuestLive(quests) && panelRunning(quests) && !regional.has_value();
 }
 bool chairmanCrateWaiting() const {
  return world.exploring && world.area==AreaId::Market && !chairman.active && !sitIn.active && !storyQuests.chairman.open() && storyPendingQuest(quests,world.visits[0],StoryTrigger::Market)==kChairmanQuest;
 }
 // The prompt suffix carries the counter signal only: a pending
 // counter choice (the line names the counter, so the player knows
 // where to go). It is empty outside the Market, where the prompt
 // helpers run, and empty when no counter signal is live. The Market
 // line lives in the guide head (explorationGuideText), not here, so
 // the Market signal is never duplicated in the guide.
 std::string promptSignalSuffix() const {
  if(world.area!=AreaId::Market) return {};
  return counterSignalLine();
 }
 // Batch F (R5) coherence fix F1: dedupe the prompt signal line at the
 // assembly sites. Each non-empty prompt block (chat, roster, walk-up)
 // appends promptSignalSuffix, so with two or more players at different
 // talk spots the assembled guide and voice text repeat the identical
 // counter line once per live block (2x for Tess+Geno, 3x if all three
 // blocks are live), breaking the "one line" rule above. The helpers
 // keep their suffix (their pins still hold); explorationGuideText and
 // voiceGuideText run the assembled text through this helper, keeping
 // the first occurrence of the live counter line and dropping later
 // exact duplicates. Pure: only exact duplicate lines of the given
 // line are removed; order and every other line are unchanged.
 static std::string dedupeRepeatedLine(const std::string& text,const std::string& line) {
  if(line.empty() || text.empty()) return text;
  // Perf depth 2: compare line views and reserve once; the old form
  // allocated a substring per line plus growth reallocations of the
  // output on every guide derivation. Output bytes unchanged.
  std::string out;
  out.reserve(text.size());
  const std::string_view whole(text);
  const std::string_view needle(line);
  bool seen=false;
  std::size_t pos=0;
  while(pos<text.size()) {
   const std::size_t nl=text.find('\n',pos);
   const std::size_t end=(nl==std::string::npos)?text.size():nl;
   const std::string_view cur=whole.substr(pos,end-pos);
   if(cur==needle) {
    if(seen) { if(nl==std::string::npos) break; pos=nl+1; continue; }
    seen=true;
   }
   if(!out.empty()) out+="\n";
   out+=cur;
   if(nl==std::string::npos) break;
   pos=nl+1;
  }
  return out;
 }
 // NPC interaction selection (Batch 2): every talk target this
 // player could address with a Confirm press right now, in routing
 // loop order (chat, Southbridge, Broth Walker, roster, walk-up),
 // nearest-first within a branch with the nearest-pick tie-break
 // (later index wins ties), so candidates[0] is always the branch
 // the loop would have fired before selection existed. Each branch
 // mirrors its loop guards exactly: chat via chatBranchId (radius,
 // fortune gate, gate guard), Southbridge/roster via presence plus
 // the gate guard, the walker via nearWalker (no gate guard, as in
 // routing), walk-ups via the spot table plus the gate guard, the open shop
 // door guard (atOpenShopDoor) and the
 // active-chat guard from walkupBranchIndex. Pure: the loop, the
 // cycling, and the prompt all derive from this one list.
 TalkCandidateList talkCandidates(unsigned i) const {
  TalkCandidateList out;
  if(i>=12) return out;
  const float px=world.walkers[i].x,pz=world.walkers[i].z;
  const int chatId=chatBranchId(i);
  if(chatId>=0) out.push_back(TalkCandidate{TalkCandidateKind::Chat,chatId,0.f});
  // Within-branch ordering: nearest-first, later index first on ties.
  // The sort key is a total order (ids are unique), so the result is
  // deterministic and its head equals the nearest-pick winner.
  // Perf depth 4: found lists are stack arrays (branch sizes are
  // bounded by their tables), sorted in place, zero heap.
  auto appendNearestFirst=[&](TalkCandidateKind kind,std::pair<float,int>* found,int foundCount) {
   std::sort(found,found+foundCount,[](const std::pair<float,int>& a,const std::pair<float,int>& b) { return a.first<b.first || (a.first==b.first && a.second>b.second); });
   for(int k=0;k<foundCount;k++) out.push_back(TalkCandidate{kind,found[k].second,found[k].first});
  };
  if(world.area==AreaId::SouthbridgeStreet && !world.nearGate(i)) {
   std::array<std::pair<float,int>,kSouthbridgeNpcCount> found{};
   int foundCount=0;
   for(int k=0;k<kSouthbridgeNpcCount;k++) {
    const auto id=static_cast<SouthbridgeNpcId>(k);
    if(!southbridgeNpcs.present(id)) continue;
    const auto& def=southbridgeNpcDef(id);
    const float dx=px-def.x,dz=pz-def.z,d=dx*dx+dz*dz;
    if(d<=4.f) found[static_cast<std::size_t>(foundCount++)]={d,k};
   }
   appendNearestFirst(TalkCandidateKind::Southbridge,found.data(),foundCount);
  }
  if(brothWalkers.nearWalker(world.walkers,i)) out.push_back(TalkCandidate{TalkCandidateKind::BrothWalker,0,0.f});
  if(!world.nearGate(i)) {
   std::array<std::pair<float,int>,kNpcCount> found{};
   int foundCount=0;
   for(int k=0;k<kNpcCount;k++) {
    const auto id=static_cast<NpcId>(k);
    if(!npcs.present(id)) continue;
    const auto& def=npcDef(id);
    const float dx=px-def.x,dz=pz-def.z,d=dx*dx+dz*dz;
    if(d<=4.f) found[static_cast<std::size_t>(foundCount++)]={d,k};
   }
   appendNearestFirst(TalkCandidateKind::Roster,found.data(),foundCount);
  }
  // A diegetic stall outranks walk-up talk (the press skips the
  // walk-up there), so a walk-up beside the booth or mat is not a
  // candidate: otherwise the talk level hid the stall's own prompt.
  const bool atStall=completeGameMode && (nearAjitamaBooth(world.area,px,pz) || nearSparringMat(world.area,px,pz));
  if(!world.nearGate(i) && !chats.active() && !atOpenShopDoor(i) && !atStall) {
   std::array<std::pair<float,int>,kWalkupSpeakerCount> found{};
   int foundCount=0;
   for(int s=0;s<kWalkupSpeakerCount;s++) {
    const auto& spot=kWalkupSpots[static_cast<std::size_t>(s)];
    if(spot.area!=world.area) continue;
    const float dx=px-spot.x,dz=pz-spot.z,d=dx*dx+dz*dz;
    if(d<=4.f) found[static_cast<std::size_t>(foundCount++)]={d,s};
   }
   appendNearestFirst(TalkCandidateKind::Walkup,found.data(),foundCount);
  }
  return out;
 }
 // The display name for a candidate, mirroring the routing branch's
 // naming (roster names carry the title, as in routing and the NPC
 // prompt). Invalid identities name nothing: the prompt never prints
 // a name for a candidate the list did not produce.
 std::string talkCandidateName(const TalkCandidate& c) const {
  switch(c.kind) {
   case TalkCandidateKind::Chat:
    if(c.id<0 || c.id>=static_cast<int>(kChatNames.size())) return "";
    return kChatNames[static_cast<std::size_t>(c.id)];
   case TalkCandidateKind::Southbridge: {
    if(c.id<0 || c.id>=kSouthbridgeNpcCount) return "";
    return southbridgeNpcDef(static_cast<SouthbridgeNpcId>(c.id)).name;
   }
   case TalkCandidateKind::BrothWalker: return "Broth Walker";
   case TalkCandidateKind::Roster: {
    if(c.id<0 || c.id>=kNpcCount) return "";
    const auto& def=npcDef(static_cast<NpcId>(c.id));
    std::string name=def.name;
    if(def.title!=nullptr && *def.title) { name+=" ("; name+=def.title; name+=")"; }
    return name;
   }
   case TalkCandidateKind::Walkup:
    if(c.id<0 || c.id>=kWalkupSpeakerCount) return "";
    return walkupName(c.id);
   default: return "";
  }
 }
 // True when this player's individual talk prompts (chat, NPC,
 // walk-up) are replaced by the selection line: two or more talk
 // candidates, the press actually reaching the talk branches (no
 // higher branch claims it), and no chat modal open (a chat consumes
 // the press, so choosing a talk target is moot until it closes).
 // Single-candidate players keep today's prompts byte-identically.
 bool talkPromptSuppressedBySelection(unsigned i) const {
  if(i>=12 || chats.active() || interactClaimedAboveChats(i)) return false;
  return talkCandidates(i).size()>=2;
 }
 // One selection line per present player with two or more talk
 // candidates: the resolved pick, its position in the list, and the
 // cycle input. Text, never hue alone: the position bracket, the
 // name, and the input instruction carry the choice. The resolved
 // pick is the same derivation the routing loop uses, so the line
 // names the NPC a Confirm press would actually address.
 std::string selectionPromptLines(unsigned presence) const {
  std::string out;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) {
   if(!talkPromptSuppressedBySelection(i)) continue;
   const auto cands=talkCandidates(i);
   const int resolved=resolveTalkSelectionIndex(npcSelections[i],cands);
   if(resolved<0) continue;
   if(out.empty()) out.reserve(80*std::popcount(presence&4095u)); else out+='\n'; // perf depth 4: lazy reserve, empty stays allocation-free
   appendPlayerLabel(out,i); out+=": ["; out+=std::to_string(resolved+1); out+='/'; out+=std::to_string(cands.size()); out+="] "; out+=talkCandidateName(cands[static_cast<std::size_t>(resolved)]); out+=". Flick the right stick to choose, Confirm to talk.";
  }
  return out;
 }
 // Advance (dir>0) or retreat (dir<0) this player's pick through the
 // current candidate list, wrapping. Fewer than two candidates means
 // nothing to choose: a flick is a no-op and no pick is stored, so
 // the default (today's behavior) always holds there.
 void cycleTalkSelection(unsigned i,int dir) {
  if(i>=12 || dir==0) return;
  const auto cands=talkCandidates(i);
  if(cands.size()<2) return;
  const int cur=resolveTalkSelectionIndex(npcSelections[i],cands);
  int next=(cur+(dir>0?1:-1))%static_cast<int>(cands.size()); // sign only: corrupt magnitude cannot overflow (depth 5)
  if(next<0) next+=static_cast<int>(cands.size());
  const auto& pick=cands[static_cast<std::size_t>(next)];
  npcSelections[i]=NpcSelection{pick.kind,pick.id,true};
 }
 // Day 3 G9/G10: the first-time teaching lines for the top of the guide.
 // Each shows until its condition clears this session, then never again
 // this session: the scooter line until a player first mounts, the map
 // line until the map is first opened. "Press Map" renders through the
 // same GameActivity replace() as "Press Confirm" (controller binding,
 // or WORLD MAP on touch). Session-local only: a Continue re-shows each
 // hint once, until the condition clears again that session.
 std::string hintLines() const {
  std::string out;
  // The scooter tip is an outdoor lesson; indoors the mount is
  // refused, so the tip waits until the party is back outside.
  // Text depth 3: both first-time tips share one guide line. Each
  // still clears on its own condition; stacking them as two lines
  // broke the compact complete-game HUD bound.
  if(!scooterMountedThisSession && !world.inTechnocopia()) out+="Tip: Dodge mounts your scooter (2x walking speed).";
  if(!mapOpenedThisSession) { if(!out.empty()) out+=" "; out+="Tip: Press Map to see the world map."; }
  // Opening hour (2026-12-09): pause and the Field Manual were taught
  // only inside the manual itself. During Recovery (the first hour,
  // before the opening victory) the guide names both; the tip clears
  // with the phase, so it never becomes permanent chrome.
  if(objectiveState().phase==ObjectivePhase::Recovery) { if(!out.empty()) out+=" "; out+="Tip: Press Pause for the menu. Moves practice (the Field Manual) is in Pause, then Settings."; }
  return out;
 }
 // C2 spoiler gating: the discovered-boss bitmask for worldText, built
 // from BossRecord.discovered (the map single source, RTBOSS record).
 // Bit i set means BossId i has been discovered (its fight started).
 unsigned discoveredBossMask() const {
  unsigned mask=0;
  for(int i=0;i<static_cast<int>(BossId::Count);i++) if(bossProgress.bosses[static_cast<std::size_t>(i)].discovered) mask|=1u<<static_cast<unsigned>(i);
  return mask;
 }
 // The Market front's guide (market_front.h): the place, the active quest, and the way in.
 std::string marketFrontText() const {
  std::string text=kMarketFrontHeading;
  const auto quest=questGuidance();
  if(!quest.empty()) text+="\n"+quest;
  text+="\n"+std::string(marketFront.genoOutside?kMarketFrontWalkLine:kMarketFrontReturnLine);
  const auto& def=kAreas[static_cast<std::size_t>(AreaId::Market)];
  text+="\nGreen Street runs west to "+areaShortName(def.west)+" and east to "+areaShortName(def.east)+": walk off either end.";
  for(unsigned i=0;i<12;i++) {
   if((lastPresenceMask&(1u<<i))==0) continue;
   const float x=marketFront.walk.walkers[i].x;
   const int side=x<=-5.4f?-1:x>=5.4f?1:0;
   if(side==0) continue;
   const auto guard=livingGateGuard(AreaId::Market,side,bossProgress);
   if(guard==BossId::Count) continue;
   const bool known=bossProgress.bosses[static_cast<std::size_t>(guard)].discovered;
   text+="\n"+playerLabel(i)+" [LOCKED GATE] Defeat the "+(known?bossShortName(guard):std::string("boss guarding this way"))+" to open the way "+(side<0?"west":"east")+" to "+areaShortName(side<0?def.west:def.east)+".";
  }
  return text;
 }
 // Boss play-test 2026-12-13: the on-screen Quest line was the whole numbered objective (six steps,
 // half the screen). The HUD quest is now the current step only: the lead sentence plus step 1 of a
 // numbered list, or the first two sentences of a long one. The full objective stays in the pause
 // menu's Quest Journal and on the map.
 // The first route sentence (the first-gate direction, a guarded-gate
 // form, the Technocopia exit, or the Square hop home that leads into
 // a gate) at or after `from`, or "". A guarded
 // gate the party has not met is two sentences ("A boss guards the east
 // gate here in ... Defeat it first, then take the east gate."); both
 // ride, since the first alone names no move.
 static std::string routeSentenceAfter(const std::string& goal,std::size_t from) {
  std::size_t at=from;
  while(at<goal.size() && goal[at]==' ') ++at;
  while(at<goal.size()) {
   auto dot=goal.find(". ",at);
   std::size_t stop=dot==std::string::npos?goal.size():dot+1;
   const auto starts=[&](const char* p) { return goal.compare(at,std::char_traits<char>::length(p),p)==0; };
   const bool guarded=starts("A boss guards the ");
   if(starts("Take the ") || starts("Exit to Portland Street") || starts("Press Square (Collect) to return to the Market, then ") || (starts("Defeat the ") && goal.find(", guarding the ",at)<stop) || guarded) {
    if(guarded && dot!=std::string::npos) { const auto next=goal.find(". ",dot+2); stop=next==std::string::npos?goal.size():next+1; }
    auto out=goal.substr(at,stop-at);
    while(!out.empty() && out.back()==' ') out.pop_back();
    return out.size()<=160?out:std::string{};
   }
   if(dot==std::string::npos) break;
   at=dot+2;
  }
  return {};
 }
 static std::string compactQuestStep(std::string goal) {
  if(goal.rfind("Next: ",0)==0) goal.erase(0,6);
  bool cut=false;
  const auto two=goal.find(" 2) ");
  if(two!=std::string::npos) { goal.erase(two); cut=true; }
  const auto one=goal.find("1) ");
  if(one!=std::string::npos && (one==0 || goal[one-1]==' ')) goal.erase(one,3);
  if(goal.size()>170) {
   std::size_t end=std::string::npos,at=0;
   int found=0;
   for(int sentence=0;sentence<2;sentence++) { const auto dot=goal.find(". ",at); if(dot==std::string::npos) break; end=dot+1; at=dot+2; ++found; }
   // Two sentences are what the cut keeps. A two-sentence goal has
   // only one ". ", so the loop above stopped after the first and the
   // cut kept one: in the Common the Convergence line lost "on the east
   // side ... press Confirm to offer its bowl". Cut only past two.
   if(found<2) end=std::string::npos;
   if(end!=std::string::npos && end<goal.size()) {
    // The cut kept the place and the seal count but dropped the first
    // gate ("Take the east gate."), the one move a player needs from
    // here, so the HUD Quest line read "A seal holder waits in the
    // Canal District. Seals 0/14. More steps: ..." with no way out.
    // The first route sentence of the dropped tail rides along.
    const std::string kept=routeSentenceAfter(goal,end);
    goal.erase(end); cut=true;
    if(!kept.empty()) goal+=" "+kept;
   }
  }
  while(!goal.empty() && goal.back()==' ') goal.pop_back();
  if(cut) goal+=" More steps: Pause > Quest Journal.";
  return goal;
 }
 // Phase E1 acknowledgement lines: ignored guidance is acknowledged
 // in different words, never repeated verbatim forever. Stage 1
 // names the place; stage 2 names the street/gate direction toward
 // it (landmarks and streets, never coordinates). Both name the
 // recall press. C2: the place is the objective area name, which the
 // objective line already shows; no undiscovered boss is named.
 std::string guidanceAckLine(int stage) const {
  const AreaId target=objectiveState().area;
  const std::string place=(target!=AreaId::Count && world.areaValid())
   ? std::string(areaShortName(target)) : std::string("the next stop");
  if(stage==1)
   return "Quest: Still there when you want it: "+place+". Press {Explore} for directions.";
  const std::string dir=target==AreaId::Count?std::string{}:directionClause(target);
  return "Quest: No rush. "+(dir.empty()?std::string("The way runs toward ")+place+".":dir+" Toward "+place+".")
   +" Press {Explore} anytime.";
 }
 std::string questGuidance() const {
  if(!world.exploring || suite.active || (!campaignJournalActive() && validatedActiveQuest()<0)) return "";
  if(shopVisit.active && shopVisit.isMiss() && recoveryObjectiveActive() && !missInterior.sequenceComplete)
   return "Quest: Cook the #812 at Miss Ramen. Go to June's counter and choose Cook the #812 with June.";
  // Phase E1: after seal 1 the Quest line fades outside its show
  // window; acknowledgement windows replace it with shorter lines.
  const int seals=sealCount(bossProgress);
  if(!guidanceTeachingPhase(seals) && guidanceShowTicksLeft<=0) {
   const int stage=guidanceAckStage(guidanceIgnoredTicks);
   if(stage==1 || stage==2) return guidanceAckLine(stage);
   return "";
  }
  const auto raw=explorationGoal();
  if(showsPostGameStep(raw)) return "Quest: "+postGameStepText();
  auto goal=compactQuestStep(raw);
  return goal.empty()?std::string{}:"Quest: "+goal;
 }
 // Phase E1 one-home rule: the full objective (the six-step Recovery
 // list) lives in the Quest Journal only. The pause place line and
 // the arrival banner carry the current step, like the Quest line.
 std::string placeObjectiveText() const {
  const auto raw=explorationGoal();
  if(showsPostGameStep(raw)) return "Next: "+postGameStepText();
  const auto goal=compactQuestStep(raw);
  return goal.empty()?std::string{}:"Next: "+goal;
 }
 // Phase E1 collapsed standing guide: current step, nearest prompt,
 // clock chip, inside the text budget. Recall (Explore) expands the
 // full guide for the show window; map and journal stay complete.
 std::string collapsedGuideText(unsigned presence) const {
  std::string out;
  // A person in reach leads. The quest stays as a shorter
  // encouragement under them, so the objective does not hide the talk.
  const auto people=nearbyTalkPrompt(presence);
  const auto wipe=regionalWipeRetryLine(presence);
  // Clause-aware trims (as for the prompt slot): the wipe line kept
  // "...first: you are Starving, so..." and lost the end of the clause.
  if(!wipe.empty()) out=guidancePromptTrim(wipe,kCurrentStepBudget);
  else {
   const auto quest=questGuidance();
   if(!quest.empty()) out=guidancePromptTrim(quest,people.empty()?kCurrentStepBudget:96);
  }
  if(!people.empty()) {
   const auto lead=guidanceFirstPromptLine(people);
   if(!lead.empty()) out=out.empty()?lead:lead+"\n"+out;
  }
  std::string prompt;
  const auto bosses=bossPromptLines(presence);
  if(!bosses.empty()) prompt=guidanceFirstPromptLine(bosses);
  // The collapsed slot skipped the street doors and the Convergence
  // seats, so a street's approach line ("NEAR STREET - South street:
  // Quinsigamond Lake ahead.", shown 3.2 units out) stood where Confirm
  // stepped out the Market front door, entered Miss Ramen or
  // Technocopia, rode the elevator or read Betty's sign. Doors and
  // seats now come before gates.
  if(prompt.empty()) { const auto doors=doorPromptLines(presence); if(!doors.empty()) prompt=guidanceFirstPromptLine(doors); }
  if(prompt.empty()) { const auto seats=circlePromptLines(presence); if(!seats.empty()) prompt=guidanceFirstPromptLine(seats); }
  // The spot prompts (plaques, WooBoxes, markers, shops, residents,
  // pantry carts, pets...) never reached the collapsed slot, so after
  // the first seal a WooBox or plaque in reach showed no press at all.
  // They read before a street's approach line: there Confirm takes the
  // spot, and the gate's own line still shows inside its disc.
  if(prompt.empty()) { std::string spots; appendSpotPromptLines(spots,presence); if(!spots.empty()) prompt=guidanceFirstPromptLine(spots); }
  if(prompt.empty()) { const auto gates=gatePromptLines(presence); if(!gates.empty()) prompt=guidanceFirstPromptLine(gates); }
  // Talk is already the lead when someone is in reach. Heal fills
  // the prompt slot only when nobody is.
  if(prompt.empty() && people.empty()) {
   const auto heal=healGuidanceLine(presence);
   if(!heal.empty()) prompt=guidanceFirstPromptLine(heal);
   if(prompt.empty()) { const auto talk=npcPromptLines(presence); if(!talk.empty()) prompt=guidanceFirstPromptLine(talk); }
  }
  if(!prompt.empty()) { if(!out.empty()) out+='\n'; out+=prompt; }
  if(!out.empty()) out+='\n';
  out+=clockText(clock);
  if(outdoors()) { out+=" | "; appendWeatherShortText(out,weather); }
  out+="\n{Explore}: directions";
  return guidanceBudgetTrim(out,kCollapsedGuideBudget);
 }
 bool guidanceCollapsed() const {
  return world.exploring && !suite.active && !shopVisit.active
   && !guidanceTeachingPhase(sealCount(bossProgress)) && guidanceShowTicksLeft<=0;
 }
 // The spot prompts (district shops, sparring rematches, residents,
 // quest objects, pantry carts, Teddy's court, gear, plaques,
 // WooBoxes, markers, the toss booth, the mat, street pets), one
 // line per player in the press-routing order. The expanded guide
 // lists them all; the collapsed guide takes the first.
 // Appends into the caller's text, as the loop did inline, so the
 // expanded guide keeps its allocation count.
 void appendSpotPromptLines(std::string& head,unsigned presence) const {
  for(unsigned i=0;i<12;i++) {
   if((presence&(1u<<i))==0 || world.nearGate(i) || bossChallengeAt(i)!=BossId::Count) continue;
   // One press, one prompt: everything in this chain routes after the
   // talk branches, so where talk (or a landmark, door or egg above it)
   // takes the press, none of these prompts may show; the talk prompt
   // already names what the press does. The Stuggle Brother routes
   // right after walk-up talk and names himself here.
   if(stuggleClaimsPress(i) && !interactClaimedAboveWalkups(i) && talkCandidates(i).empty()) {
    if(!head.empty()) head+="\n";
    appendPlayerLabel(head,i); head+=": Press Confirm to talk to the Stuggle Brother.";
    continue;
   }
   if(talkLevelClaimsPress(i)) continue;
   const BossId rematchId=rematchableBossAt(i);
   const auto rematchSuffix=[&](BossId id) -> std::string {
    if(id==BossId::Count) return "";
    std::string s="Hold Guard + Confirm to sparring-rematch "+bossShortName(id);
    const std::uint64_t best=openWorldBestTicks[static_cast<std::size_t>(id)];
    if(best>0) s+=" (Best this session: "+formatSuiteTime(best)+")";
    if(completeGameMode) {
     s+=" [R3: "+std::string(bossModifierLabel(bossModifier))+"]";
     s+=bossModifier!=BossModifier::Standard?" (win: up to +4 tickets and +25% XP each)":" (win: up to +2 tickets each)";
    }
    return s+".";
   };
   // The day's sparring bounty was only on the counter chalkboard, so
   // a player at that boss's rematch spot never learned the win pays
   // extra today. Own line, for the guide line cap.
   const auto appendBountyLine=[&](BossId id) {
    const std::string b=rematchBountyLine(id);
    if(b.empty()) return;
    head+='\n'; appendPlayerLabel(head,i); head+=": "; head+=b;
   };
   if(const auto* shop=openShopAt(world.area,world.walkers[i].x,world.walkers[i].z,bossProgress)) {
    if(!head.empty()) head+="\n";
    appendPlayerLabel(head,i); head+=": "; head+=districtShopPrompt(*shop);
    // Interiors depth 4: a live different buff is replaced by eating
    // here; state the loss before the press, not after. Own line,
    // like the sparring suffix, for the guide line cap.
    { const int shopIdx=static_cast<int>(shop-kDistrictRamenShops.data());
      const std::string replaceNote=districtShopBuffReplaceNote(activeShopBuff,activeShopBuffTicks,shopBuffFor(shopIdx));
      if(!replaceNote.empty()) { head+='\n'; appendPlayerLabel(head,i); head+=": "; head+=replaceNote; }
      // First-taste rewards, stated before the press (own line, like the
      // buff note). Campaign only: applyRegionalShopFirstTaste runs only
      // in completeGameMode.
      if(completeGameMode) { const std::string tasteNote=regionalShopFirstTasteNote(shopIdx,districtShopsTastedMask,presence,loadouts);
        if(!tasteNote.empty()) { head+='\n'; appendPlayerLabel(head,i); head+=": "; head+=tasteNote; } } }
    if(rematchId!=BossId::Count) { head+='\n'; appendPlayerLabel(head,i); head+=": "; head+=rematchSuffix(rematchId); appendBountyLine(rematchId); } // own line: shop prompt plus sparring suffix outgrew the 200-char guide line cap
   } else if(rematchId!=BossId::Count) {
    if(!head.empty()) head+="\n";
    appendPlayerLabel(head,i); head+=": "; head+=rematchSuffix(rematchId); appendBountyLine(rematchId);
   } else if(const int w2=wave2Residents.nearest(world.area,world.walkers[i].x,world.walkers[i].z); w2>=0) {
    // Named NPC depth (2026-12-09): the resident prompt outranks the
    // plaque and WooBox prompts, matching the routing loop, where
    // the Wave 2 resident branch fires before plaques and WooBoxes.
    // The lenses overlap (Valerie/griffins, Dante/WooBox, Jules/
    // bridges, Tessa/WooBox), so the old order prompted "read the
    // plaque" for a press that talked to the resident.
    if(!head.empty()) head+="\n";
    appendPlayerLabel(head,i); head+=": Press Confirm to talk to "; head+=kWave2Residents[static_cast<std::size_t>(w2)].name; head+='.';
   } else if(const int bs=nearestBowlSighting(quests,world.area,world.walkers[i].x,world.walkers[i].z); bs>=0) {
    // The Ramen That Never Arrived: the next sighting on the courier's
    // trail, routed with the other quest objects before the pantry.
    if(!head.empty()) head+="\n";
    appendPlayerLabel(head,i); head+=": "; head+=bowlSightingPrompt(bs,bowlSightingOpen(kBowlSightings[static_cast<std::size_t>(bs)],clock.hour()));
   } else if(const int be=nearestBrothEvidence(quests,world.area,world.walkers[i].x,world.walkers[i].z); be>=0) {
    // The Stolen Broth: a piece of evidence, routed with the recipe
    // traces, right before the pantry.
    if(!head.empty()) head+="\n";
    appendPlayerLabel(head,i); head+=": "; head+=brothEvidencePrompt(be,brothEvidenceOpen(kBrothEvidence[static_cast<std::size_t>(be)],clock.hour()));
   } else if(const int rt=nearestRecipeTrace(quests,world.area,world.walkers[i].x,world.walkers[i].z); rt>=0) {
    // The Recipe of Someone Who Is Gone: a trace of the dish, routed
    // right before the pantry, so the prompt sits at the same place.
    if(!head.empty()) head+="\n";
    appendPlayerLabel(head,i); head+=": "; head+=recipeTracePrompt(rt);
   } else if(const int sh=nearestSundayHallSpot(world.area,world.walkers[i].x,world.walkers[i].z,sundayHallOpenNow()); sh>=0) {
    // The Sunday Hall: Mo's table and the junk boxes, routed with the
    // quest objects, right before the pantry.
    if(!head.empty()) head+="\n";
    appendPlayerLabel(head,i); head+=": "; appendSundayHallPrompt(head,sh,sundayHallOpenNow());
   } else if(const int pv=nearestPantryVendor(world.area,world.walkers[i].x,world.walkers[i].z); pv>=0) {
    // City Pantry: routed right after the residents and before the
    // plaques, so the prompt sits at the same place in this chain.
    if(!head.empty()) head+="\n";
    appendPlayerLabel(head,i); head+=": "; appendPantryPrompt(head,pv,pantryOpen(pv));
    if(pantryOpen(pv) && pantryNeedMask(pv,presence,loadouts)!=0u) appendPantryGiftNote(head,pv);
    if(noodleSampleForVendor(quests,pv)>=0) head+=" The student wants a sample.";
   } else if(const int pk=nearestPickupSpot(world.area,world.walkers[i].x,world.walkers[i].z,pickup.active); pk>=0) {
    // Teddy's Pickup: Teddy, or a painted ring while he calls, routed
    // right after the pantry carts.
    if(!head.empty()) head+="\n";
    appendPlayerLabel(head,i); head+=": ";
    if(pk<kPickupSpotCount) { head+="Press Confirm to take the pass at "; head+=kPickupSpots[static_cast<std::size_t>(pk)].name; head+='.'; }
    else if(!pickupOpen(clock.hour())) head+="Press Confirm to read the card on the ball rack.";
    else {
     head+="Press Confirm to run Teddy's pickup drill.";
     const int cf=ingredientIndex(kPickupRewardIngredient);
     bool someoneLacks=false;
     for(unsigned p=0;p<12;p++) if((presence&(1u<<p))!=0 && cf>=0 && (loadouts[p].ownedIngredients&(1u<<static_cast<unsigned>(cf)))==0) someoneLacks=true;
     if(someoneLacks) appendPickupRewardNote(head);
    }
   } else if(nearMarguerite(world.area,world.walkers[i].x,world.walkers[i].z)) {
    // The pressure suit (pressure_suit.h): Marguerite's sewing bench on
    // floor 6, routed right after Teddy's court.
    if(!head.empty()) head+="\n";
    appendPlayerLabel(head,i); head+=": "; appendGearPrompt(head,gear,gearOpen(clock.hour()),gearTest.active,gear.owns(i),gear.wears(i));
   } else if(const int gs=gearScrapAt(world.area,world.walkers[i].x,world.walkers[i].z); gs>=0 && !gear.scrapFound(gs)) {
    if(!head.empty()) head+="\n";
    appendPlayerLabel(head,i); head+=": Press Confirm to pick up "; head+=kGearScraps[static_cast<std::size_t>(gs)].name; head+='.';
   } else if(sitInRingWaiting() && sitInNearRing(world.area,world.walkers[i].x,world.walkers[i].z)) {
    // The Great Chicken Sit-In: the ring opens the brief or the debrief.
    if(!head.empty()) head+="\n";
    appendPlayerLabel(head,i); head+=": ";
    head+=sitInSat(quests)?"Press Confirm to tell the protesters how the sit-in went.":"Press Confirm to sit in with the protesters.";
   } else if(chairmanCrateWaiting() && chairmanNearCrate(world.area,world.walkers[i].x,world.walkers[i].z)) {
    // The Alleyway Chairman: the regulars' crate opens the brief or the debrief.
    if(!head.empty()) head+="\n";
    appendPlayerLabel(head,i); head+=": ";
    head+=chairmanTried(quests)?"Press Confirm to tell the regulars how it went with the Chairman.":"Press Confirm to take a saucer of broth from the regulars.";
   } else if(chairman.active && !chairman.saucerDown) {
    const float dx=world.walkers[i].x-chairman.x(),dz=world.walkers[i].z-chairman.z();
    if(dx*dx+dz*dz<=kChairmanSaucerReach2) { if(!head.empty()) head+="\n"; appendPlayerLabel(head,i); head+=": Press Confirm to set the saucer down."; }
   } else if(const int p3=wave3Lore.nearestPlaque(world.area,world.walkers[i].x,world.walkers[i].z); p3>=0) {
    if(!head.empty()) head+="\n";
    appendPlayerLabel(head,i); head+=": Press Confirm to read "; head+=kWave3Plaques[static_cast<std::size_t>(p3)].title; head+='.';
   } else if(const int wb=wooBoxes.nearestWooBox(world.area,world.walkers[i].x,world.walkers[i].z); wb>=0) {
    if(!head.empty()) head+="\n";
    appendPlayerLabel(head,i); head+=": Press Confirm to inspect WooBox \""; head+=kWooBoxes[static_cast<std::size_t>(wb)].title; head+="\" ("; if((wooBoxes.foundMask&(1u<<static_cast<unsigned>(wb)))!=0) head+="already found, "; head+=std::to_string(wooBoxes.foundCount()); head+="/10).";
   } else if(const int wm=nearestWorcesterMarker(world.area,world.walkers[i].x,world.walkers[i].z); wm>=0) {
    if(!head.empty()) head+="\n";
    appendPlayerLabel(head,i); head+=": "; appendWorcesterMarkerPrompt(head,wm);
   } else if(completeGameMode && nearAjitamaBooth(world.area,world.walkers[i].x,world.walkers[i].z)) {
    if(!head.empty()) head+="\n";
    appendPlayerLabel(head,i); head+=": Press Confirm for the 30s Ajitama Toss Challenge (land one egg: +2 Noodle Tickets each; top scorer wears the Golden Crown).";
   } else if(completeGameMode && nearSparringMat(world.area,world.walkers[i].x,world.walkers[i].z)) {
    if(!head.empty()) head+="\n";
    appendPlayerLabel(head,i); head+=": Press Confirm to spar with the Practice Rooster & test your Bowl Loadout.";
   } else if(talkCandidates(i).empty() && !interactClaimedAboveChats(i) && chatBranchId(i)<0) {
    // Cats depth 4: talk branches route before pets, so beside a
    // talk candidate the press talks; prompting a pet press there
    // promised an action the press would not take. Depth 5: the
    // landmark/chat branches above pets claim the press the same
    // way, so the prompt mirrors the full routing order.
    const int petIdx=streetPets.nearestPet(world.walkers[i].x,world.walkers[i].z);
    if(petIdx>=0) {
     const auto& pet=streetPets.pets[static_cast<std::size_t>(petIdx)];
     if(!head.empty()) head+="\n";
     // Prompt and press agree: during cooldown a press explains itself,
     // so the guide names the wait instead of going silent.
     // Corrupt identity never reaches the guide as a null/empty name
     // (cats depth 6); the press branch already fell back this way.
     const char* petName=(pet.name!=nullptr && *pet.name)?pet.name:"your friend";
     const char* petBreed=(pet.breed!=nullptr && *pet.breed)?pet.breed:"friend";
     if(pet.petCooldown>0) { appendPlayerLabel(head,i); head+=": Give "; head+=petName; head+=" some space before petting again."; }
     else {
      // State the heal the press grants, actuals only: at full HP
      // there is no gain to claim (cats depth 4).
      const int heal=std::min(5,std::max(0,arena.build[i].maxHealth-arena.players[i].health));
      appendPlayerLabel(head,i); head+=": Press Confirm to pet "; head+=petName; head+=" the "; head+=petBreed;
      if(heal>0) { head+=" (+"; head+=std::to_string(heal); head+=" HP)"; }
      head+=StreetPets::nightRest(clock.hour())?" (sleeping; pet gently).":".";
     }
    }
   }
  }
 }
 std::string explorationGuideText(unsigned presence,bool separateQuest=false) const {
  const auto defeated=[this](BossId id) { return bossProgress.bosses[static_cast<std::size_t>(id)].defeated; };
  const auto guide=worldText(world,presence&4095u,
   defeated(BossId::KettleWarden),   // canalLiberated: pressure house
   defeated(BossId::CensusHen),      // portlandLiberated: ledger office
   defeated(BossId::Glassbeak),      // commonLiberated: glass garden
   defeated(BossId::TonkotsuTitan),  // titanLiberated: broth lab
   defeated(BossId::TruffleTyrant),  // truffleLiberated: truffle house
   defeated(BossId::ChashuEmperor),  // kelleyLiberated: pork house
   brothWalkers.active(),
   missRamen.sequenceComplete,       // the diner door stands open
   goldenRematchAvailable(bossProgress),
   defeated(BossId::GoldenChicken),
   convergenceAvailable(bossProgress,domain),
   convergence.complete,
   bettysExterior.sequenceComplete, // the Betty's door stands open
   easterEggs.foundMask(),
   susanoGateOpen(bossProgress,domain),
   bossProgress.susanoDefeated,
   defeated(BossId::RailConductor),
   defeated(BossId::BrineMatriarch),
   defeated(BossId::ChalkComb),
   defeated(BossId::LatticeBantam),
   defeated(BossId::BlizzardBroody),
   defeated(BossId::OrchardHen),
   defeated(BossId::ChimneyRooster),
   defeated(BossId::Bellringer),
   defeated(BossId::ArchivistChick),
   defeated(BossId::BrothBroker),
   defeated(BossId::LanternFowl),
   discoveredBossMask(),
   regionalWipeRetry.has_value() && *regionalWipeRetry==BossId::SusanoChicken); // A8: the circle body line drops its press clause while the Susano retry is live
  // Day 3 G3: the objective is the first line of the in-world guide, so
  // the player reads what to do next before the area detail. The guide
  // is an exploration HUD surface (the JNI serves it only while in-world),
  // so the prepend applies only while exploring: outside exploration the
  // guide is the Triangle/EXPLORE line and the objective belongs to the
  // pause menu (placeText) instead. Batch E: the None phase now yields
  // an opening-step line, so the guide head is never empty for lack of
  // an objective; in production the player explores only after a fight
  // outcome, so the None line heads the guide only in constructed
  // exploring states. The G1 equality pin was replaced, not moved:
  // the old equality cannot hold anywhere now because the guide
  // head is never empty, and the Batch E suite (r3_handoff_tests)
  // pins the new shape instead.
  if(!world.exploring) return guide;
  // Phase E1: after the teaching phase, outside the show/recall
  // window the standing guide is the collapsed card, not the full
  // 1,300-1,700 char composition. The full guide returns on recall.
  if(guidanceCollapsed()) return collapsedGuideText(presence);
  // Day 3 G6: the gate prompt rides the top of the guide, after the
  // objective line, so a player standing at a gate reads it without
  // scrolling to the per-player status list at the end. It appears the
  // moment a walker enters a trigger and clears the moment they leave,
  // because the guide is re-derived live from walker positions.
  std::string head;
  head.reserve(1024+(completeGameMode?0:guide.size()));
  // A8: the wipe-retry line reads first, ahead of everything else:
  // it is the standing offer for the wiped boss, and the wiped
  // boss's own challenge prompt is suppressed below while the
  // offer is live. The wording scopes to the wiped boss's
  // trigger; an overlapping earlier trigger lens is a known edge
  // not covered here.
  const auto wipeRetry=regionalWipeRetryLine(presence);
  if(!wipeRetry.empty()) head=wipeRetry;
  // A person the press would talk to leads the quest. The objective
  // stays under them as encouragement, so it does not hide the talk.
  // The wipe offer, when live, stays above both.
  const auto talkBlocks=talkPromptBlocks(presence);
  const std::string people=nearbyTalkPromptFrom(talkBlocks);
  const bool talkLed=!people.empty();
  if(talkLed) { if(!head.empty()) head+='\n'; head+=people; }
  const auto goal=explorationGoal();
  const auto quest=separateQuest?questGuidance():std::string{};
  // Text depth 2: the goal is one derivation but several sentences;
  // in the guide it reads one sentence per line so the head line
  // fits the HUD title and the rest wraps as body text. The goal
  // string itself (pause place line, journal, map) is unchanged.
  if(!quest.empty()) {
   if(!head.empty()) head+='\n';
   head+=quest;
  } else if(goal.find(" 2) ")!=std::string::npos) {
   // Phase E1: a long objective (the 782-char six-step Recovery
   // list) heads the guide as its current step only, whichever
   // surface asked; the full list lives in the Quest Journal.
   if(!head.empty()) head+='\n';
   head+="Quest: "+compactQuestStep(goal);
  } else if(!goal.empty()) {
   if(!head.empty()) head+="\n";
   std::size_t at=0;
   while(true) {
    const auto dot=goal.find(". ",at);
    if(dot==std::string::npos) { head.append(goal,at,std::string::npos); break; }
    head.append(goal,at,dot-at+1);
    // Phone layout (D7 compact HUD, <= 9 lines): a gate direction keeps
    // its arrival warning on its own line ("Take the east gate. A boss
    // waits just inside... Press Square to return..."), one instruction.
    const bool gateClause=completeGameMode && (goal.compare(dot+2,24,"A boss waits just inside")==0 || goal.compare(dot+2,36,"Press Square to return to the Market")==0);
    head+=gateClause?' ':'\n';
    at=dot+2;
   }
  }
  // Midgame depth 2: unspent attribute points were named only in the
  // 320-tick victory banner; a player who missed it carried dead
  // points for seals. The guide keeps naming them (per present
  // player) until spent in the Bowl Builder at the ramen counter.
  // Guidance depth 5: suite mode names its own step (depth 4);
  // the campaign head lines below (unspent points, heal, story,
  // Market signal, victory handoff) stand down under it too.
  for(unsigned i=0;i<12 && !suite.active;i++) {
   if((presence&(1u<<i))==0) continue;
   const int unspent=attributePoints(levels[i]);
   if(unspent<=0) continue;
   if(!head.empty()) head+="\n";
   appendPlayerLabel(head,i); head+=": "; head+=std::to_string(unspent); head+=" unspent attribute point"; if(unspent!=1) head+='s'; head+=". Spend "; head+=unspent==1?"it":"them"; head+=" in the Bowl Builder at the ramen counter.";
  }
  const auto scooterLine=scooterObjectiveLine(presence);
  if(!scooterLine.empty()) { if(!head.empty()) head+="\n"; head+=scooterLine; }
  const auto healLine=suite.active?std::string{}:healGuidanceLine(presence);
  if(!healLine.empty()) { if(!head.empty()) head+="\n"; head+=healLine; }
  // M4 Change 2 (design 3.3): the story-quest guidance line. One
  // line, directly after the campaign objective, naming the first
  // due story quest and its current stage objective. It rides the
  // guide head only while exploring, like the objective line.
  // Batch C (R2): single-active: while the picked quest drives the
  // guide head, the story line stays out (one quest line, not two).
  // During Recovery the pick is dormant, so the story line behaves
  // exactly as today and the Recovery guide is byte-identical.
  const QuestDerivationInputs questIn{quests,story,hospital,fortune,winter,world};
  const auto storyLine=(suite.active||activeQuestGuidanceActive())?std::string{}:storyQuestGuidanceLine(questIn,&bossProgress,world.area);
  if(!storyLine.empty()) { if(!head.empty()) head+="\n"; head+=storyLine; }
  // Batch F (R5): the Market signal line rides the guide head, after
  // the story line and before the handoff, while exploring the Market
  // only; the signal is local to its venue. The counter signal never
  // shows here (the counter text carries it); the prompt suffix below
  // is Counter-first, so a pending counter choice still surfaces in
  // the Market prompt block.
  if(!suite.active && world.area==AreaId::Market) { const auto marketSig=marketSignalLine(); if(!marketSig.empty()) { if(!head.empty()) head+="\n"; head+=marketSig; } }
  // The Topology of Rain: with his bowl in hand, the guide says when
  // the next rain comes and where to stand for it.
  if(!suite.active && rainSurveyWaiting()) { if(!head.empty()) head+="\n"; head+=rainSurveyWaitingLine(); }
  if(!suite.active && debateFloorWaiting()) { if(!head.empty()) head+="\n"; head+=debateFloorWaitingLine(); }
  if(!suite.active && medicinalTrialWaiting()) { if(!head.empty()) head+="\n"; head+=trialWaitingLine(); }
  if(!suite.active && listeningWaiting()) { if(!head.empty()) head+="\n"; head+=listenWaitingLine(); }
  if(!suite.active && unfinishedTableWaiting()) { if(!head.empty()) head+="\n"; head+=tableWaitingLine(); }
  if(!suite.active && tastingRunWaiting()) { if(!head.empty()) head+="\n"; head+=orderWaitingLine(); }
  if(!suite.active && fourthChairWaiting()) { if(!head.empty()) head+="\n"; head+=chairWaitingLine(); }
  if(!suite.active && pressurePanelWaiting()) { if(!head.empty()) head+="\n"; head+=panelWaitingLine(); }
  // Errand notes: the stops a city errand still has open, in the
  // brief's own words, anywhere in the city (errand_notes.h).
  if(!suite.active && !regional.has_value()) { const auto errands=storyErrandLines(quests); if(!errands.empty()) { if(!head.empty()) head+="\n"; head+=errands; } }
  // Batch E (R3): the victory handoff rides after the story line, so
  // the story line's "directly after the campaign objective" placement
  // holds whenever the handoff is absent, and the handoff never pushes
  // the objective or a live prompt out of the first lines. It shows
  // only in the NextSeal phase before the first counter visit.
  // Text depth 3: the goal head already carries the route sentences
  // (one per line), so the guide keeps only handoff sentences the
  // head does not already state. victoryHandoffText itself stays
  // whole for the results and voice views.
  const auto handoff=suite.active?std::string{}:victoryHandoffText();
  if(!handoff.empty()) {
   // Allocation-free (perf_depth2 guide ceiling): sentences are views,
   // checked against the head as it stood before the handoff, and the
   // kept ones append straight into the head.
   const std::string_view hv(handoff);
   const std::size_t headLen=head.size();
   bool any=false;
   std::size_t at=0;
   while(at<hv.size()) {
    // A sentence ends at ". " or at ".\n" (the venue order flow
    // rides its own line since opening depth 2).
    const auto dotSpace=hv.find(". ",at),dotLine=hv.find(".\n",at);
    const auto dot=std::min(dotSpace,dotLine);
    const std::string_view sentence=dot==std::string_view::npos?hv.substr(at):hv.substr(at,dot-at+1);
    if(std::string_view(head).substr(0,headLen).find(sentence)==std::string_view::npos) {
     if(!any) { if(headLen>0) head+='\n'; any=true; } else head+='\n'; // sentence per line (text_depth2 cap)
     head.append(sentence.data(),sentence.size());
    }
    if(dot==std::string_view::npos) break;
    at=dot+2;
   }
  }
  // Day 3 G11: the boss prompt sits before the gate prompt: bosses
  // route before travel, so in the rare lens where a walker stands at
  // both a boss trigger and a gate, the press action reads first, ahead
  // of the crossing prompt. The gate prompt still names the destination
  // below it; the crossing itself needs no press.
  const auto bosses=bossPromptLines(presence);
  if(!bosses.empty()) { if(!head.empty()) head+="\n"; head+=bosses; }
  // Remediation (51998551 partial Sheet 6): gate prompts ride
  // immediately after the boss prompts, before every talk/chat/
  // walk-up line, so guarded-gate feedback can never be buried under
  // NPC talk lines in the guide head (the Portland west guard line
  // was lost behind a talk prompt on device). Boss-before-gate
  // precedence above is unchanged: bosses still route first.
  const auto gates=gatePromptLines(presence);
  if(!gates.empty()) { if(!head.empty()) head+="\n"; head+=gates; }
  // Teach batch (H-FH-2, M5(b)): the named Kettle counterplay card
  // rides the guide head immediately after the boss prompts, once per
  // guide (bossCounterplayCard is presence-wide, not per-player).
  const auto kettle=bossCounterplayCard(presence);
  if(!kettle.empty()) { if(!head.empty()) head+="\n"; head+=kettle; }
  // F16: the convergence-circle prompts ride with the boss prompts
  // (both are Confirm actions at a trigger; bosses route first, so
  // bosses read first, and the circle helper suppresses itself where
  // a boss trigger claims the press).
  const auto circles=circlePromptLines(presence);
  if(!circles.empty()) { if(!head.empty()) head+="\n"; head+=circles; }
  // Technocopia door prompts ride with the other trigger prompts:
  // doors route before talk, so they read before the talk prompts.
  const auto doors=doorPromptLines(presence);
  if(!doors.empty()) { if(!head.empty()) head+="\n"; head+=doors; }
  // District ramen shop & street pet prompts (intuitive hints, low priority)
  // LIVING-WORCESTER-2 Phase 1 fix: check bossChallengeAt (not bossSpotAt) so
  // liberated boss venues display their cozy neighborhood ramen shop prompt!
  appendSpotPromptLines(head,presence);
  if(world.area==AreaId::PortlandStreet && sealCount(bossProgress)>=2 && (world.visited&(1u<<static_cast<unsigned>(AreaId::TechnocopiaLobby)))==0) {
   if(!head.empty()) head+="\n";
   head+="Tip: 44 Portland Street (Technocopia Broth Lab) is open, step inside and take the elevator to Floor 6.";
  }
  // NPC interaction selection (Batch 2): players with two or more
  // talk candidates read the selection line here, first among the
  // talk prompts; their individual chat/NPC/walk-up lines are
  // suppressed by talkPromptSuppressedBySelection, and
  // single-candidate players keep today's prompts unchanged below.
  // When a person is already leading the guide, these blocks are
  // that lead; adding them again would repeat the invitation.
  if(!talkLed) {
  const auto& selection=talkBlocks.selection;
  if(!selection.empty()) { if(!head.empty()) head+="\n"; head+=selection; }
  // Feel Alive A14: NPC talk prompts sit with the boss prompts (both
  // are Confirm actions; bosses route first, so bosses read first).
  const auto& talk=talkBlocks.npc;
  if(!talk.empty()) { if(!head.empty()) head+="\n"; head+=talk; }
  const auto& chatsPrompt=talkBlocks.chat;
  if(!chatsPrompt.empty()) { if(!head.empty()) head+="\n"; head+=chatsPrompt; }
  // Feel Alive A11: walk-up talk prompts ride with the chat prompts
  // (both are Confirm actions; walk-ups route after roster talk, so
  // they read after the NPC and chat lines).
  const auto& walkupsPrompt=talkBlocks.walkup;
  if(!walkupsPrompt.empty()) { if(!head.empty()) head+="\n"; head+=walkupsPrompt; }
  const auto& crazyPrompt=talkBlocks.crazy;
  if(!crazyPrompt.empty()) { if(!head.empty()) head+="\n"; head+=crazyPrompt; }
  const auto& preacherPrompt=talkBlocks.preacher;
  if(!preacherPrompt.empty()) { if(!head.empty()) head+="\n"; head+=preacherPrompt; }
  const auto& falseFlagPrompt=talkBlocks.falseFlag;
  if(!falseFlagPrompt.empty()) { if(!head.empty()) head+="\n"; head+=falseFlagPrompt; }
  const auto& visionaryPrompt=talkBlocks.visionary;
  if(!visionaryPrompt.empty()) { if(!head.empty()) head+="\n"; head+=visionaryPrompt; }
  const auto& fourChickensPrompt=talkBlocks.fourChickens;
  if(!fourChickensPrompt.empty()) { if(!head.empty()) head+="\n"; head+=fourChickensPrompt; }
  const auto& fourLivesPrompt=talkBlocks.fourLives;
  if(!fourLivesPrompt.empty()) { if(!head.empty()) head+="\n"; head+=fourLivesPrompt; }
  const auto& ajitamaOrDeathPrompt=talkBlocks.ajitamaOrDeath;
  if(!ajitamaOrDeathPrompt.empty()) { if(!head.empty()) head+="\n"; head+=ajitamaOrDeathPrompt; }
  const auto& eightChickensPrompt=talkBlocks.eightChickens;
  if(!eightChickensPrompt.empty()) { if(!head.empty()) head+="\n"; head+=eightChickensPrompt; }
  const auto& storyBodyPrompt=talkBlocks.storyBody;
  if(!storyBodyPrompt.empty()) { if(!head.empty()) head+="\n"; head+=storyBodyPrompt; }
  }
  // Feel Alive A10: chat discovery rides with the talk prompts. The
  // Nearby profile lines name who is standing near (a presence fact,
  // shown even where a fight or landmark would win the press); the
  // chat prompt lines name only the presses the chat branch would
  // actually win. Chats route after landmarks and before NPC talk.
  const auto nearby=nearbyProfiles(chats,world,presence&4095u,winter.progress.stage>0,fortune.complete());
  if(!nearby.empty()) { if(!head.empty()) head+="\n"; head+=nearby.substr(0,nearby.size()-1); }
  // Day 3 G9/G10: the first-time hints sit after the action prompts, so
  // they never push the objective or a live prompt out of the first
  // lines, and before the area detail, so a new player reads them
  // without scrolling.
  const auto hints=hintLines();
  if(!hints.empty()) { if(!head.empty()) head+="\n"; head+=hints; }
  // Feel Alive A13: the clock line (day + time) rides the head so it
  // stays visible while exploring; the area detail below is collapsible.
  // The head is never empty while exploring now: the clock always rides
  // it, so the old empty-head early return is gone.
  if(!head.empty()) head+="\n";
  head+=clockText(clock);
  // Weather depth pass 2: the clock line carries the short forecast
  // outdoors, where the sky is visible and the next change matters
  // for planning. Indoors the guide claims no weather (the interior
  // dry contract); pause and the counter carry the full line.
  if(outdoors()) { head+=" | "; appendWeatherShortText(head,weather); }
  // Feel Alive A5: the stay-together statement, co-op only (a solo
  // party cannot stretch a tether). After a clamp the line names the
  // player who was held, for 240 ticks.
  unsigned presentCount=0;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) presentCount++;
  if(presentCount>1) {
   head+="\n";
   if(world.tetherClampTicks>0 && world.lastTetherClampPlayer>=0) head+="Stay together: "+playerLabel(static_cast<unsigned>(world.lastTetherClampPlayer))+" was held at the party edge. Move the party together; a teammate who stops moving stops holding the party.";
   else {
    bool spread=false;
    int lead=-1;
    for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) { lead=static_cast<int>(i); break; }
    if(lead>=0) {
     const float lx=world.walkers[static_cast<unsigned>(lead)].x, lz=world.walkers[static_cast<unsigned>(lead)].z;
     for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && static_cast<int>(i)!=lead) {
      const float dx=world.walkers[i].x-lx, dz=world.walkers[i].z-lz;
      if(dx*dx+dz*dz>20.25f) spread=true;
     }
    }
    if(spread) head+="Hold Guard and Dodge to regroup. The picture stays with the players near the lead.";
    else head+="Stay together: the party travels as one.";
   }
  }
  // Feel Alive A25: the retreat is taught only by the Market arrival
  // line, so the guide names it while exploring away from the Market.
  if(world.area!=AreaId::Market && !world.inTechnocopia()) head+="\n"+marketRetreatLine();
  // Batch F (R5) coherence fix F1: the prompt blocks above each carry
  // the counter signal line, so with several players at different talk
  // spots the same line repeats; keep the first occurrence only.
  if(completeGameMode) {
   const auto nl=guide.find('\n');
   const std::string areaHeader=(nl==std::string::npos)?guide:guide.substr(0,nl);
   return dedupeRepeatedLine(areaHeader+"\n"+head,counterSignalLine());
  }
  head+='\n';
  head+=guide;
  const auto signal=counterSignalLine();
  if(signal.empty()) return head;
  return dedupeRepeatedLine(head,signal);
 }
 // Day 3 G5: the arrival banner. Rides the existing transient-text path
 // (ambientText, 240 ticks = 4 s): the worldText JNI shows it while its
 // timer runs, and the guide returns when it expires. Line 1 is the area
 // name; line 2 is the objective when the objective is here (the most
 // actionable thing on arrival), else the area's arrival line (the same
 // first line the guide shows for that area, one derivation). It yields
 // when another system claimed the transient line on the same tick (a
 // Broth Walker spawn, a Stuggle line): the guide still names the new
 // area, so nothing is lost. Not saved: a load starts with empty
 // ambientText, so no stale banner can survive a Continue.
 void finishDistrictCrossing(AreaId from,unsigned presence) {
  if(!world.crossedGate || world.area==from) return;
  if(marketFrontOnDefeat && world.area==AreaId::Market) {
   const auto& market=kAreas[static_cast<std::size_t>(AreaId::Market)];
   const int side=from==market.west?-1:from==market.east?1:0;
   if(side!=0) {
    marketFront.beginFromStreet(side);
    ambientText.clear(); ambientTextTicks=0;
   }
  }
  if(!marketFront.active) showArrivalBanner(presence);
  progress.changed();
 }
 // Plaques and WooBoxes only announced themselves when a walker stood
 // within reach, so nothing said a district still held one and the
 // ledger's "508 Plaques 3/16" gave no clue where to look. The arrival
 // banner now closes with what is still unfound in this district, by
 // count only (no positions), and says nothing once it is all found.
 std::string areaFindsLeftLine(AreaId area) const {
  if(!progress.openingVictory && progress.defeats<=0) return ""; // the opening keeps its banner clean
  int plaques=0,boxes=0;
  for(std::size_t i=0;i<kHistoricalEasterEggs.size();++i) if(kHistoricalEasterEggs[i].area==area && !easterEggs.found[i]) ++plaques;
  for(const auto& p:kWave3Plaques) if(p.area==area && (wave3Lore.foundMask&(1u<<static_cast<unsigned>(p.index)))==0) ++plaques;
  for(int i=0;i<kWooBoxCount;++i) if(kWooBoxes[static_cast<std::size_t>(i)].area==area && (wooBoxes.foundMask&(1u<<static_cast<unsigned>(i)))==0) ++boxes;
  if(plaques==0 && boxes==0) return "";
  std::string out="Still unfound here: ";
  if(plaques>0) out+=std::to_string(plaques)+(plaques==1?" plaque":" plaques");
  if(plaques>0 && boxes>0) out+=" and ";
  if(boxes>0) out+=std::to_string(boxes)+(boxes==1?" WooBox":" WooBoxes");
  out+=".";
  return out;
 }
 // An open district shop pays a free heal, a 5-minute buff and a
 // passport stamp (and, in a campaign, a first-taste ingredient), but
 // the arrival banner never said one was waiting untasted. Same gate
 // as the finds line; only shops already open are named, so nothing
 // hints at a boss not yet beaten. Two names at most, then a count.
 std::string areaUntastedShopsLine(AreaId area) const {
  if(!progress.openingVictory && progress.defeats<=0) return "";
  std::string names[2]; int n=0;
  for(std::size_t i=0;i<kDistrictRamenShops.size();++i) {
   const auto& shop=kDistrictRamenShops[i];
   if(shop.area!=area) continue;
   if(shop.requiredBoss!=BossId::Count && !bossProgress.bosses[static_cast<std::size_t>(shop.requiredBoss)].defeated) continue;
   if((districtShopsTastedMask&(1u<<static_cast<unsigned>(i)))!=0u) continue;
   if(n<2) names[n]=shop.shopName;
   ++n;
  }
  if(n==0) return "";
  if(n==1) return "Untasted ramen shop here: "+names[0]+".";
  if(n==2) return "Untasted ramen shops here: "+names[0]+" and "+names[1]+".";
  return std::to_string(n)+" untasted ramen shops here.";
 }
 void showArrivalBanner(unsigned presence) {
  if(!world.areaValid()) return; // district depth 5: corrupt area shows no banner
  // Gate audit 2026-12-08: start the camera glide on the crossing
  // tick itself. The camera update at the top of step() ran before
  // travel, so without this the crossing frame renders the new area
  // from the old area's pan for one frame.
  if(!reducedMotion) camera.followExploration(world,presence);
  if(!ambientText.empty() && ambientTextTicks>0) return;
  std::string line;
  // Prefer the current objective direction on arrival, even when this
  // area is only a hop toward it. The generic area line (Portland's
  // Technocopia entrance) must not hide the next gate for four seconds.
  // Phase E1/E2: the arrival banner carries the current step, not
  // the full objective paragraph; the journal keeps the full text.
  line=placeObjectiveText();
  if(line.empty()) line=areaArrivalLine(world.area,missRamen.sequenceComplete,discoveredBossMask());
  const auto ev=evaluateLivingEvent(world.area,clock.minuteOfDay,weather.rainFelt());
  if(ev.active) line+=std::string("\n[")+ev.title+"] "+ev.description;
  const std::string actPrefix=completeGameMode?(std::string(campaignActTitle(campaignActFor(bossProgress)))+"  ·  "):"";
  // District identity pass B: the banner closes with the district's
  // own time-of-day (and rain) atmosphere line from the identity
  // table, so arrival reads as this district at this hour. Interior
  // districts read the outdoor weather through their authored
  // inside lines (roof, footprints, windows); district depth 4.
  const unsigned areaBit=1u<<static_cast<unsigned>(world.area);
  const bool showSign=world.visits[static_cast<std::size_t>(world.area)]<=2 && (districtSignShownMask&areaBit)==0;
  const bool showSettled=bossProgress.susanoDefeated && (districtSettledShownMask&areaBit)==0;
  const std::string detail=districtArrivalDetail(world.area,showSign,showSettled);
  if(showSign) districtSignShownMask|=areaBit;
  if(showSettled) districtSettledShownMask|=areaBit;
  ambientText=actPrefix+"Now entering "+areaShortName(world.area)+".\n"+line+"\n"+districtAtmosphereNote(world.area,clock.hour(),weather,inInterior())+detail;
  std::string finds=areaFindsLeftLine(world.area);
  if(const std::string shops=areaUntastedShopsLine(world.area); !shops.empty()) finds+=(finds.empty()?"":" ")+shops;
  if(!finds.empty()) ambientText+="\n"+finds;
  if(world.visits[static_cast<std::size_t>(world.area)]<=1) { const std::string crew=crewMomentText(CrewMoment::Arrival,companions.mask,static_cast<int>(world.area),areaShortName(world.area)); if(!crew.empty()) ambientText+="\n"+crew; }
  // District depth 4: the detail banner carries new information
  // (sign, landmark, routine) at 341-424 chars, which the fixed
  // 420 ticks ran at 49-61 chars/sec. Detail dwell follows the
  // reading budget; the repeat banner keeps its authored 240,
  // extended by the Longer prompts setting.
  ambientTextTicks=(detail.empty() && finds.empty())?(longerPrompts?360:240):bannerDwellTicks(ambientText,detail.empty()?240:420,longerPrompts);
  if(world.visits[static_cast<std::size_t>(world.area)]<=1) companions.noteCallout(CompanionState::CrewCallout::NewDistrict); // district depth 5: visits bumped by travel, first arrival reads 1
 }
 bool cinematicActive() const { return (cinematicDef!=nullptr && cinematic.active()) || transitionCutscene.active(); }
 // The cinematic camera (M5): follows the active cinematic's timeline,
 // blends back to the gameplay frame over 30 ticks when it ends, and
 // stays at the gameplay frame under reduced motion. Set from Java via
 // setReducedMotion (the "v1.reducedMotion" controller preference; the
 // Settings toggle to change it is M11).
 CinematicCamera camera{};
 bool reducedMotion{};
 bool longerPrompts{};
 // The world map (M12-M14): transient, never saved. One player opens
 // it and owns it; only the owner's Map press (or Dodge) closes it.
 MapState map{};
 // Batch C (R2): the player-picked active quest. Transient, never
 // saved: no save writer reads these fields (verified by grep; see
 // tests/r2_bridge_tests.cpp B-12), and replayStateHash cannot see
 // them, exactly like MapState. activeQuestPick is a quest index
 // 0..23, or -1 for no pick; activeQuestDefeatsSeen is
 // progress.defeats at set time (the defeat generation).
 int activeQuestPick{-1};
 int activeQuestDefeatsSeen{0};
 // Phase E1 guidance on demand (guidance_policy.h): transient, never
 // saved, exactly like MapState and the active-quest pick. The show
 // window counts down while exploring after seal 1; the ignored
 // counter drives the acknowledgement windows. A Continue starts a
 // fresh window, which is the documented cost of no new save record.
 int guidanceShowTicksLeft{kGuidanceShowTicks};
 int guidanceIgnoredTicks{};
 int guidanceObjectiveKey{-1};
 int guidanceAreaSeen{-1};
 int questReminderSpokenKey{-1};
 // Day 3 G9/G10: session-local first-time hint state. Transient, never
 // saved: the scooter hint shows until a player first mounts this
 // session, the map hint until the map is first opened this session.
 // A Continue starts a new session, so each hint can re-show once after
 // a load. That is the documented cost of teaching without a new save
 // record (save-format changes need Boss's word).
 bool scooterMountedThisSession{};
 bool mapOpenedThisSession{};
 // District depth pass 4: arrival-detail shown masks. Transient,
 // never saved, like the hints above. The sign/landmark detail shows
 // once per session while a district is still new (visits<=2: the
 // Market starts at visits=1 and its first return reads 2, and a
 // banner that yielded to a claimed line retries on the next
 // arrival instead of losing the detail forever). The settled-city
 // routine shows once per district per session, not every arrival.
 unsigned districtSignShownMask{};
 unsigned districtSettledShownMask{};
 // The Fourth Egg triggers when the chicken has arrived (entrance text
 // beat "SOMETHING GOLDEN DROPS IN", ticks 80-160) and raises its wing.
 static constexpr int kFourthEggTriggerTick=135;
 // The Bowl Builder modal: opened from the counter, edits a player's
 // loadout. Mutually exclusive with the soy shop.
 BowlBuilder builder{};
 // Living Worcester: the persistent world clock (in-game days and time of
 // day; distinct from the winter romance visit counter and the counter-visit
 // count), the Stuggle Brother, Turtle Boy, Miss Ramen's exterior, the
 // authored NPC roster, the Technocopia research state, and the boss/domain
 // progression. The clock advances once per 60 game ticks in step(); the
 // brother, NPCs, Turtle Boy, and Miss Ramen step in the exploring branch.
 WorldClock clock{};
 StuggleBrother stuggle{};
 TurtleBoy turtle{};
 MissRamenExterior missRamen{};
 MissRamenInterior missInterior{};
 // Hurricane Betty's (Historical Worcester M5): the sole non-ramen
 // storefront on Southbridge Street. Exterior examines until the
 // sequence is complete; the open door then admits the party inside.
 HurricaneBettysExterior bettysExterior{};
 HurricaneBettysInterior bettysInterior{};
 // Totality wall (Art of Worcester M3): the Southbridge art environment.
 TotalityWall totalityWall{};
 // Worcester Common (Historical Worcester M9): the city's oldest public
 // green, examined from the City Hall steps on the west side of the Common.
 WorcesterCommon worcesterCommon{};
 // Union Station (Historical Worcester M10): the 1911 railroad station,
 // examined from Portland Street's east side north.
 UnionStation unionStation{};
 // Mechanics Hall (Historical Worcester M11): the 1857 concert hall,
 // examined from Worcester Common's north-center-east.
 MechanicsHall mechanicsHall{};
 // Blackstone Canal (Historical Worcester M12): the buried canal,
 // examined from the Harding Street trace on the Canal District's east
 // side south, where blue paving marks the canal bed.
 BlackstoneCanal blackstoneCanal{};
 // Bancroft Tower (Historical Worcester M13): the 1900 stone memorial
 // tower, examined from Worcester Common's west side south.
 BancroftTower bancroftTower{};
 // Green Hill Park (Historical Worcester M14): Worcester's largest
 // park, examined from the Market's center-east.
 GreenHillPark greenHillPark{};
 // American Antiquarian Society (Historical Worcester M14): the 1812
 // learned society, examined from Norwich Street's north-center.
 AntiquarianSociety antiquarianSociety{};
 // Historical Easter eggs (Historical Worcester M7): eight plaques and
 // markers in the existing districts, each carrying one verified fact.
 // Discovery persists (RTHISTEGG 1); rereads say so.
 HistoricalEasterEggs easterEggs{};
 // Historical map (Historical Worcester M15): the eighteen mappable
 // sites (eight plaques + ten examinable landmarks and the Totality
 // wall), discovered from the sequences and the field guide. Discovery
 // persists (RTHISTMAP 1); syncHistoricalMap re-derives it every
 // exploration frame, so a save made before this record existed heals
 // itself on load.
 HistoricalMap historicalMap{};
 // Southbridge Street locals (Historical Worcester M6): June, Rosa,
 // Tomas, Eddie. Roster state only; the evidence facts they wire live
 // on the main NpcRoster (see recordSouthbridgeTalkMemory).
 SouthbridgeNpcs southbridgeNpcs{};
 // Historical NPCs (Historical Worcester M16): the locals know their
 // street. Talking to a local appends one history remark (a comment
 // for a discovered site, told once, else a hint for an undiscovered
 // one). Which comments have been told persists (RTHISTNPC 1).
 HistoricalNpcs historicalNpcs{};
 // The Ramen Convergence (Susano M10): the seven-bowl ritual on
 // Worcester Common that unlocks Limitless Ajitama. The only Domain
 // unlock call site in the game.
 Convergence convergence{};
 // The Susano choice (Susano M11): the gate-entry decision at the open
 // secret gate. Transient offer state only; the decision itself is
 // recorded in RTBOSS (susanoDiscovered / susanoChallengeUnlocked).
 SusanoChoice susanoChoice{};
 // Broth Walkers: the rare ambient Dead City filming-location encounter.
 // Steps with exploration; one shared event for the whole party.
 BrothWalkers brothWalkers{};
 NpcRoster npcs{};
 // Walk-up speakers (Feel Alive A11): transient line rotation only,
 // never saved; see gameplay/walkup_speakers.h. No schedule, no
 // memory, no save record.
 WalkupState walkups{};
 // Lived-in Worcester asides (worcester_remarks.h): transient, never saved.
 WorcesterRemarkState worcesterRemarks{};
 // City-life pedestrians (visual ambience only): transient crowd rebuilt
 // from (area, day), never saved; see gameplay/pedestrians.h.
 PedestrianCrowd pedestrians{};
 int pedestrianDay{-1};
 // NPC simulation scheduling (25-NPC merge): transient scheduler for the
 // crowd above. Reset on every crowd rebuild (district entry, day
 // change), never saved; see gameplay/npc_scheduler.h.
 NpcScheduler pedestrianScheduler{};
 // NPC soft position awareness (NPC milestone Batch 1): runtime-only
 // draw offsets for the drawn figures, recomputed every exploring tick
 // by refreshNpcSeparation, never saved; see
 // gameplay/npc_separation.h. The renderer reads them through
 // npcSeparationOffset; talk routing never sees them.
 std::array<SeparationOffset,kSeparationSlots> npcSeparation{};
 // NPC interaction selection (NPC milestone Batch 2): per-player
 // stored talk pick (identity, never an index), the right-stick
 // flick edge state, and the area the picks belong to. Transient,
 // never saved: picks survive modal open/close and reset on area
 // change, so a pick never leaks across areas. The latch and edge
 // track every tick (see step()), including fights and modals, so a
 // stick held across a branch transition never fires a spurious
 // cycle on return to exploration.
 std::array<NpcSelection,12> npcSelections{};
 std::array<bool,12> npcCycleLatch{};
 std::array<int,12> npcCycleEdge{};
 AreaId npcSelectionArea{AreaId::Count};
 // NPC memory (The People Remember): supplementary facts only. Authoritative
 // story state stays in its own modules; see gameplay/npc_memory.h.
 NpcMemoryStore npcMemory{};
 // Option 1B Tensor G5 NPC Social Brain (transient, never saved): pre-warms on
 // proximity (<=4.5 units), locks idle in combat and at thermal_status>=2, and
 // never overrides authoritative memoryDialogue() or quest overrides.
 NpcTpuRuntime npcTpu{};
 bool areaLiberatedForBrain(AreaId area) const {
  std::array<bool,static_cast<std::size_t>(kBossCount)> defeatedMask{};
  for(int b=0;b<kBossCount;b++) defeatedMask[static_cast<std::size_t>(b)]=bossProgress.bosses[static_cast<std::size_t>(b)].defeated;
  return walkupAreaLiberated(area,defeatedMask,progress.openingVictory,technocopia.ramenExeStage);
 }
 NpcBrainContext buildNpcBrainContext(int speakerSlot,unsigned presence) const {
  NpcBrainContext ctx{};
  ctx.speakerSlot=speakerSlot;
  ctx.areaIdx=std::clamp(static_cast<int>(world.area),0,9);
  ctx.areaLiberated=areaLiberatedForBrain(world.area);
  ctx.clockHour=clock.hour();
  ctx.clockMinute=clock.minute();
  ctx.worldDay=clock.day;
  ctx.weatherPhase=std::clamp(static_cast<int>(weather.phase),0,3);
  ctx.wetness=std::clamp(static_cast<float>(weather.wetness)/1000.f,0.f,1.f);
  ctx.outdoors=outdoors();
  int pc=0; for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) ++pc;
  ctx.playerCount=std::clamp(pc,1,4);
  ctx.goldenVictory=progress.openingVictory;
  ctx.bossProgressRatio=std::clamp(static_cast<float>(sealCount(bossProgress))/14.f,0.f,1.f);
  if(speakerSlot>=0 && speakerSlot<kNpcCount) {
   const auto id=static_cast<NpcId>(speakerSlot);
   const auto& st=npcs.npcs[static_cast<std::size_t>(speakerSlot)];
   ctx.familiarity=st.rel.familiarity;
   ctx.trust=st.rel.trust;
   ctx.respect=st.rel.respect;
   ctx.resentment=st.rel.resentment;
   ctx.mood=st.mood;
   ctx.variationPhase=st.lineIndex;
   const auto subj=memorySubjectForNpc(id);
   if(subj<MemorySubject::Count) {
    ctx.speakerTier=static_cast<int>(memorySubjectTier(subj));
    const auto& rec=npcMemory.records[static_cast<std::size_t>(subj)];
    ctx.knownFacts=rec.facts;
    ctx.rumoredFacts=rec.rumored;
   }
  } else if(speakerSlot>=15 && speakerSlot<15+kWalkupSpeakerCount) {
   const int wIdx=speakerSlot-15;
   ctx.speakerTier=0;
   ctx.variationPhase=walkups.lineIndex[static_cast<std::size_t>(wIdx)];
  }
  return ctx;
 }
 int pollNpcTpuPrewarm(unsigned presence,std::uint64_t nowMs,std::array<float,kNpcBrainInputFloats>& outInput) {
  const bool inCombat=bossFightActive() || !world.exploring || suite.active;
  int nearestSlot=-1;
  float nearestDist=1e9f;
  if(!inCombat) {
   presence&=4095u;
   lastPresenceMask=presence;
   for(unsigned i=0;i<12;i++) {
    if((presence&(1u<<i))==0) continue;
    const float px=world.walkers[i].x,pz=world.walkers[i].z;
    if(!std::isfinite(px) || !std::isfinite(pz)) continue;
    for(int k=0;k<kNpcCount;k++) {
     const auto id=static_cast<NpcId>(k);
     if(!npcs.present(id)) continue;
     const auto& def=npcDef(id);
     const float dist=std::hypot(px-def.x,pz-def.z);
     if(dist<nearestDist) { nearestDist=dist; nearestSlot=npcBrainSlotForRoster(id); }
    }
    for(int s=0;s<kWalkupSpeakerCount;s++) {
     const auto& spot=kWalkupSpots[static_cast<std::size_t>(s)];
     if(spot.area!=world.area) continue;
     const float dist=std::hypot(px-spot.x,pz-spot.z);
     if(dist<nearestDist) { nearestDist=dist; nearestSlot=npcBrainSlotForWalkup(s); }
    }
   }
  }
  const NpcBrainContext ctx=nearestSlot>=0?buildNpcBrainContext(nearestSlot,presence):NpcBrainContext{};
  if(npcTpu.tryStartPrewarm(nowMs,inCombat,nearestSlot,nearestDist,ctx,outInput)) return nearestSlot;
  return -1;
 }
 bool submitNpcTpuOutput(int speakerSlot,std::uint64_t nowMs,const std::array<float,kNpcBrainOutputFloats>& rawLogits,float latencyMs) {
  bool authActive=false;
  if(speakerSlot>=0 && speakerSlot<kNpcCount) {
   const auto subj=memorySubjectForNpc(static_cast<NpcId>(speakerSlot));
   if(subj<MemorySubject::Count) authActive=memoryDialogue(npcMemory,subj,memorySnapshot()).line!=nullptr;
  }
  return npcTpu.submitLogits(speakerSlot,nowMs,rawLogits,latencyMs,authActive);
 }
 // Transient Stuggle follow-up state (not saved): whether this visit's shout
 // is a repeat encounter, and whether its memory follow-up already showed.
 bool stuggleRepeatFollowUp{};
 bool stuggleRepeatShown{};
 Technocopia technocopia{};
 // Interiors depth 2026-12-09: bulletin-board signage rotation.
 // Transient, never saved; a Continue restarts the rotation.
 int technocopiaSignIndex{};
 BossProgress bossProgress{};
 DomainState domain{};
 // Susano M4/M5/M6/M9, Fourteen Seals M1/M2: a regional boss encounter launched from the world. The
 // Kettle Warden (Canal), Census Hen (Portland Street), Glassbeak
 // (Worcester Common), Rail Conductor (Portland platform), Brine Matriarch
 // (Quinsigamond Lake shallows), Chashu Emperor (Kelley Square), Tonkotsu Titan
 // (Canal broth lab), Truffle Tyrant (Worcester Common truffle house), and
 // the final Golden Chicken rematch (Market, all fourteen seals) each have
 // a world trigger. The encounter holds its own Arena, so the main arena
 // is untouched while a regional fight runs.
 std::optional<RegionalFight> regional{};
 // Limitless Ajitama edge (Susano M8): true while any present player's
 // interact button is held. Starts true when a regional fight starts,
 // so the Square press that challenged the boss cannot spend the Domain
 // charge by accident; only a fresh press after a release spends it.
 bool domainUseHeld{true};
 bool regionalActive() const { return regional.has_value(); }
 // Shared encounter construction (Batch S1): the ONE home for
 // --- Shop interior visit (playtest fix 2026-12-12) ---
 // Miss Ramen menu layout at the counter: the optional tour beat
 // first while the tour is incomplete, then order x3, eat x3, step
 // outside. Ordering is available as soon as the exterior sequence
 // is done (design default b): the tour is optional and its 50 XP
 // still pays exactly at tour completion, so XP pacing is unchanged.
 // The Miss Ramen errand ends when the party finishes cooking June's house #812 (play-test
 // 2026-12-13). The grant is the one the tour paid: 50 XP once, at the sequenceComplete transition.
 // Green Street's side exits (market_front.h): the party leaves the front by the Market's own side
 // gate on that side, so the guard, the arrival formation, the banner and the autosave all follow
 // the one travel path. A guarded side refuses and the front's text names the lock.
 bool leaveMarketFrontBySide(int side,unsigned player,unsigned presence,Profiler* profiler) {
  if(player>=12 || (side!=-1 && side!=1) || world.area!=AreaId::Market) return false;
  if(livingGateGuard(AreaId::Market,side,bossProgress)!=BossId::Count) return false;
  refreshGateGuards();
  if(world.gateGuarded(side)) return false;
  const auto& def=kAreas[static_cast<std::size_t>(AreaId::Market)];
  const auto saved=world.walkers[player];
  world.walkers[player]={side<0?def.westGateX:def.eastGateX,0.f};
  world.gateCooldown=0; world.resetTetherParticipation();
  const auto before=world.area;
  if(!world.travel(player,presence,profiler)) { world.walkers[player]=saved; return false; }
  marketFront.end();
  finishDistrictCrossing(before,presence);
  world.requireRelease();
  return true;
 }
 void finishMissRamenErrand(unsigned presence) {
  const bool wasComplete=missInterior.sequenceComplete;
  missInterior.sequenceComplete=true;
  missInterior.endBeat();
  if(wasComplete) return;
  awardXp(presence,kMissRamenErrandXp,false,"Miss Ramen errand");
  progress.changed();
  shopVisit.note="JUNE (the cook): \"That is the #812. You cooked it, so now you know it.\"\nErrand complete: you cooked the Miss Ramen house bowl. +"+std::to_string(effectiveXpGrant(kMissRamenErrandXp,false))+" XP each.";
 }
 int missVisitMenuCount() const { return (missInterior.sequenceComplete?0:1)+kMissMenuCount+2; } // tour item + orders + leave + look around (46c833ce removed the eat block)
 std::string missVisitMenuLabel(int cursor,unsigned presence) const {
  const int tourItems=missInterior.sequenceComplete?0:1;
  if(tourItems && cursor==0) {
   return "Cook the #812 with June (the errand)";
  }
  const int action=cursor-tourItems;
  if(action==MissRamenInterior::missLeaveAction()+1) return "Look around the diner";
  if(action>=0 && action<=MissRamenInterior::missLeaveAction()) {
   const int labelPlayer=shopVisit.menuPlayer>=0 && shopVisit.menuPlayer<12?shopVisit.menuPlayer:0;
   int presentCount=0; for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) ++presentCount;
   const bool claimState=presentCount==1 && (presence&(1u<<static_cast<unsigned>(labelPlayer)))!=0;
   return MissRamenInterior::missActionLabel(meal.diners[static_cast<std::size_t>(labelPlayer)],action,claimState);
  }
  return "No action";
 }
 std::string bossVisitMenuLabel(int cursor) const {
  const auto& spec=bossShopSpec(shopVisit.boss);
  const bool known=shopVisit.discovered || shopVisit.boss==BossId::GoldenChicken;
  if(cursor==0) return known?std::string("Order the ")+spec.signatureBowl:"Order the house bowl (the menu lists one bowl)";
  if(cursor==1) return "Look around the shop";
  return "Step back outside";
 }
 std::string shopVisitGreeting(unsigned presence) const {
  if(shopVisit.isMiss()) return "JUNE (the cook): \"Sit down. The board is the menu. Three bowls.\"";
  if(!shopVisit.isBoss() || (!shopVisit.discovered && shopVisit.boss!=BossId::GoldenChicken)) return "";
  const auto& spec=bossShopSpec(shopVisit.boss);
  const unsigned count=std::popcount(presence&4095u);
  const std::string party=count>1?std::string(", for the ")+countWord(count)+" of you":"";
  return std::string(spec.chefName)+": \""+spec.chefGreeting+"\" \"One "+spec.signatureBowl+party+"?\"";
 }
 // The retreat line on the guide and in voice. Square does nothing inside
 // a shop (the interior keeps the party until they walk out), so inside
 // one the line names the door first instead of promising the Market.
 // The touch bar's RETURN TO MARKET button shows only where Square
 // would retreat (not inside a shop: the party walks out first; not
 // with a menu or modal up) and, as before, not in Technocopia, whose
 // guide teaches its doors and elevator instead.
 bool marketRetreatAvailable() const { return retreatToMarketAllowed() && !world.inTechnocopia(); }
 std::string marketRetreatLine() const {
  return shopVisit.active?"Walk out the south door, then press Square (Collect) to return to the Market."
                         :"Press Square (Collect) to return to the Market.";
 }
 std::string shopVisitText(unsigned presence) const {
  if(!shopVisit.active) return "";
  std::string text;
  if(shopVisit.isMiss()) {
   text="MISS RAMEN - inside diner #812, 302 Southbridge Street. June is behind the counter.";
   if(shopVisit.menuOpen) {
    text+="\n"+shopVisitGreeting(presence);
    for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && !companions.isCompanion(static_cast<int>(i))) {
     const auto& d=meal.diners[i];
     text+="\n"+playerLabel(i)+" Fullness "+std::to_string(std::clamp(d.fullness,0,kMaxFullness))+" | Tickets "+std::to_string(std::clamp(d.tickets,0,kMaxTickets))+" | Tray "+std::to_string(std::min(kTrayCapacity,d.trayCount()+d.missTrayCount()))+"/"+std::to_string(kTrayCapacity);
    }
    text+="\n  > "+missVisitMenuLabel(shopVisit.menuCursor,presence);
    text+="\nStick/D-pad up/down: choose. Confirm: order & eat. Dodge: back.";
   } else {
    bool anyCounter=false;
    for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && !companions.isCompanion(static_cast<int>(i)) && shopVisit.nearCounter(i)) anyCounter=true;
    text+=anyCounter?"\nPress Confirm at the counter to read the menu and order. Dodge: leave shop."
                     :"\nWalk to the counter to order from June. Walk out the south door or press Dodge to leave.";
   }
  }
  if(shopVisit.isBoss()) {
   const auto& spec=bossShopSpec(shopVisit.boss);
   const bool known=shopVisit.discovered || shopVisit.boss==BossId::GoldenChicken;
   text=known?std::string("Inside ")+spec.shopName+". "+spec.chefName+" is behind the counter."
             :"Inside a ramen shop. The counter is quiet and the menu lists one bowl.";
   if(shopVisit.menuOpen) {
    unsigned party=0;
    for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) ++party;
    text+="\n"+bossShopOrderArmLine(shopVisit.boss,known,party==0?1:party);
    text+="\n  > "+bossVisitMenuLabel(shopVisit.menuCursor);
    text+="\nStick/D-pad up/down: choose. Confirm: select. Dodge: back.";
   } else {
    bool anyCounter=false;
    for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && !companions.isCompanion(static_cast<int>(i)) && shopVisit.nearCounter(i)) anyCounter=true;
    text+=anyCounter?"\nPress Confirm at the counter to read the menu. Dodge: leave shop."
                     :"\nWalk to the counter to order. Walk out the south door or press Dodge to leave.";
   }
  }
  if(!shopVisit.note.empty()) text+="\n"+shopVisit.note;
  return text;
 }
 bool enterMissRamenVisit(int player,unsigned presence) {
  if(shopVisit.active || player<0 || player>=12 || companions.isCompanion(player)) return false;
  // Living Worcester PR4: entry is no longer gated on the
  // five-press exterior examine. First entry marks the door open
  // (arrival line, district look, historical discovery derive
  // from it) and awards nothing: errand XP still pays exactly
  // once, at cooking completion in finishMissRamenErrand.
  missRamen.sequenceComplete=true;
  world.dismountAll(); // scooters park outside, like every interior
  shopVisit.begin(ShopVisitKind::MissRamen,BossId::Count,true,player,
                  (presence|companions.mask)&4095u,missVisitMenuCount());
  ambientText=shopVisitText(presence); ambientTextTicks=240;
  world.requireRelease();
  return true;
 }
 bool enterBossShopVisit(BossId id,int player,unsigned presence) {
  if(shopVisit.active || player<0 || player>=12 || companions.isCompanion(player)) return false;
  if(bossDef(id)==nullptr || id==BossId::SusanoChicken || regional.has_value()) return false; // Susano exception unchanged
  const bool known=id==BossId::GoldenChicken || bossProgress.bosses[static_cast<std::size_t>(id)].discovered;
  world.dismountAll(); // scooters park outside, like every interior
  pendingBossChallenge.reset(); pendingBossChallengeTicks=0; pendingBossChallengeBy=-1;
  shopVisitBannerPrefix.clear();
  shopVisit.begin(ShopVisitKind::BossShop,id,known,player,
                  (presence|companions.mask)&4095u,3);
  ambientText=shopVisitText(presence); ambientTextTicks=240;
  world.requireRelease();
  return true;
 }
 void leaveShopVisit(unsigned presence,const char* line) {
  shopVisit.end(); shopVisitBannerPrefix.clear();
  ambientText=line; ambientTextTicks=bannerDwellTicks(ambientText,180,longerPrompts);
  world.requireRelease(); meal.requireRelease();
  (void)presence;
 }
 // Ordering the signature bowl starts the fight through the existing
 // starters (discovery marking, intro, accepted-order line all ride
 // them). A defeated regional ordered again is the sparring rematch.
 bool orderBossBowl(unsigned presence) {
  const BossId id=shopVisit.boss;
  const std::string prefix=shopVisitBannerPrefix;
  shopVisitBannerPrefix.clear();
  shopVisit.end();
  bool started=false;
  if(id==BossId::GoldenChicken) started=startGoldenRematch(presence);
  else if(bossProgress.bosses[static_cast<std::size_t>(id)].defeated) started=startOpenWorldRematch(id,presence);
  else started=startRegionalFight(id,presence);
  if(started && id==BossId::GoldenChicken && goldenRematchAvailable(bossProgress) && ambientText.find("final rematch")==std::string::npos)
   ambientText="The Golden Chicken has returned to the Market. Fourteen seals, one final rematch. "+ambientText;
  if(started && !prefix.empty() && ambientText.find(prefix)==std::string::npos)
   ambientText=prefix+"\n"+ambientText;
  world.requireRelease();
  return started;
 }
 // One tick inside a shop. Humans walk; companions follow the lead
 // human in formation and never confirm. The menu cursor is shared
 // (one menu board); the confirming player's tray/tickets pay.
 // Returns true when the tick was consumed by the visit.
 bool stepShopVisit(const std::array<Input,12>& in,unsigned presence) {
  if(!shopVisit.active) return false;
  if(shopVisit.ticks<100000) ++shopVisit.ticks;
  // Lead human for companion formation.
  int lead=-1;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && !companions.isCompanion(static_cast<int>(i))) { lead=static_cast<int>(i); break; }
  if(lead<0) { leaveShopVisit(presence,"The shop empties out. You step back outside."); return true; }
  // Joiners spawn inside at the door, holding nothing.
  for(unsigned i=0;i<12;i++) {
   const bool present=(presence&(1u<<i))!=0 || companions.isCompanion(static_cast<int>(i));
   if(present && (shopVisit.seenMask&(1u<<i))==0 && shopVisit.ticks>1) {
    shopVisit.x[i]=0.f; shopVisit.z[i]=4.2f;
    shopVisit.clearSpawn(shopVisit.x[i],shopVisit.z[i]);
    shopVisit.walkCycles[i]={};
    shopVisit.confirmHeld[i]=shopVisit.dodgeHeld[i]=true; shopVisit.navHeld[i]=false;
   }
   if(present) shopVisit.seenMask|=1u<<i;
  }
  if(shopVisit.menuOpen) {
   shopVisit.menuCount=shopVisit.isMiss()?missVisitMenuCount():shopVisit.menuCount;
   shopVisit.menuCursor=((shopVisit.menuCursor%shopVisit.menuCount)+shopVisit.menuCount)%shopVisit.menuCount;
   for(unsigned i=0;i<12;i++) {
    const bool present=(presence&(1u<<i))!=0 && in[i].connected && !companions.isCompanion(static_cast<int>(i));
    if(!present) { shopVisit.confirmHeld[i]=shopVisit.dodgeHeld[i]=true; shopVisit.navHeld[i]=false; continue; }
    const bool dodgeEdge=in[i].dodge && !shopVisit.dodgeHeld[i];
    shopVisit.dodgeHeld[i]=in[i].dodge;
    if(dodgeEdge) { shopVisit.menuOpen=false; shopVisit.menuPlayer=-1; shopVisit.note.clear(); break; }
    const float z=Arena::safe(in[i].z);
    const int dir=z<-.5f?-1:z>.5f?1:0;
    if(dir!=0 && !shopVisit.navHeld[i]) shopVisit.menuCursor=(shopVisit.menuCursor+dir+shopVisit.menuCount)%shopVisit.menuCount;
    shopVisit.navHeld[i]=std::abs(z)>.3f;
    const bool pressed=!in[i].cancel && (in[i].interact || in[i].fire);
    const bool edge=pressed && !shopVisit.confirmHeld[i];
    shopVisit.confirmHeld[i]=pressed;
    if(!edge) continue;
    if(shopVisit.isMiss()) {
     const int tourItems=missInterior.sequenceComplete?0:1;
     const int cursor=shopVisit.menuCursor;
     if(tourItems && cursor==0) {
      // Play-test 2026-12-13: the errand is cooking, not a question tour. June hands the party her
      // stove and the house #812; finishing the bowl completes the errand (finishMissRamenErrand).
      cooking.missRamenEntry=true; cooking.serveOffered=false; cooking.orderHint.clear();
      cooking.openCooking(loadouts,presence,static_cast<int>(i));
      if(cooking.open) { shopVisit.menuOpen=false; shopVisit.menuPlayer=-1; shopVisit.note.clear(); return true; }
      shopVisit.note="JUNE (the cook): \"The stove is cold today. Try me again.\"";
      ambientText=shopVisitText(presence); ambientTextTicks=240;
      markNpcDialogue(shopVisit.note);
      return true;
     } else {
      const int action=cursor-tourItems;
      if(action==MissRamenInterior::missLeaveAction()+1) {
       // Optional inspection: the five exterior features and five
       // interior beats, preserved verbatim as inspectable content
       // now that they no longer gate the door (PR4). No XP, no
       // progression state moves.
       const int step=shopVisit.lookStep%10; ++shopVisit.lookStep;
       shopVisit.note=step<5
        ? std::string("Outside: ")+MissRamenExterior::exteriorFeature(step)+"."
        : std::string("Inside: ")+MissRamenInterior::interiorBeat(step-5)+".";
      }
      else if(action==MissRamenInterior::missLeaveAction()) { leaveShopVisit(presence,"You step back outside Miss Ramen onto Southbridge Street."); return true; }
      if(action>=0 && action<kMissMenuCount)
       shopVisit.note=MissRamenInterior::missResultText(orderMiss(meal.diners[i],action),action,meal.diners[i]);
      else if(action>=kMissMenuCount && action<MissRamenInterior::missLeaveAction())
       shopVisit.note=MissRamenInterior::missResultText(eatMiss(meal.diners[i],action-kMissMenuCount),action-kMissMenuCount,meal.diners[i]);
     }
    }
    if(shopVisit.isBoss()) {
     const int cursor=shopVisit.menuCursor;
     if(cursor==0) { orderBossBowl(presence); return true; }
     if(cursor==2) { leaveShopVisit(presence,"You step back outside without ordering."); return true; }
     const auto& spec=bossShopSpec(shopVisit.boss);
     const bool known=shopVisit.discovered || shopVisit.boss==BossId::GoldenChicken;
     shopVisit.note=known?std::string(spec.houseDetail)+" "+spec.differentialName+": "+spec.differentialNote
                         :"Stools, steam pots, a menu board with one bowl, and a cook who says nothing yet.";
    }
    break; // one menu action per tick
   }
   ambientText=shopVisitText(presence); ambientTextTicks=240;
   return true;
  }
  // Free walking inside. Confirm at the counter opens the menu;
  // walking out the south door leaves (whole party, like a gate).
  for(unsigned i=0;i<12;i++) {
   const bool human=(presence&(1u<<i))!=0 && in[i].connected && !companions.isCompanion(static_cast<int>(i));
   if(human) {
    const float prevX=shopVisit.x[i],prevZ=shopVisit.z[i];
    float mx=Arena::safe(in[i].x),mz=Arena::safe(in[i].z);
    const float len=std::sqrt(mx*mx+mz*mz);
    if(len>1.f) { mx/=len; mz/=len; }
    shopVisit.x[i]+=mx*kWalkSpeedPerTick;
    shopVisit.z[i]+=mz*kWalkSpeedPerTick;
    shopVisit.resolveCollision(prevX,prevZ,shopVisit.x[i],shopVisit.z[i],i);
    shopVisit.walkCycles[i].step(shopVisit.x[i]-prevX,shopVisit.z[i]-prevZ,true,kWalkSpeedPerTick);
    const bool pressed=!in[i].cancel && in[i].interact;
    const bool edge=pressed && !shopVisit.confirmHeld[i];
    shopVisit.confirmHeld[i]=pressed;
    const bool dodgePressed=in[i].dodge;
    const bool dodgeEdge=dodgePressed && !shopVisit.dodgeHeld[i];
    shopVisit.dodgeHeld[i]=dodgePressed;
    if(dodgeEdge && shopVisit.ticks>30) {
     leaveShopVisit(presence,shopVisit.isMiss()?"You step back outside Miss Ramen onto Southbridge Street.":"You step back outside without ordering.");
     return true;
    }
    if(edge && shopVisit.nearCounter(i)) {
     shopVisit.menuOpen=true; shopVisit.menuPlayer=static_cast<int>(i);
     for(auto& walk:shopVisit.walkCycles) walk.weight=0.f;
     shopVisit.menuCursor=0; shopVisit.note.clear();
     shopVisit.confirmHeld.fill(true); shopVisit.navHeld.fill(true); shopVisit.dodgeHeld.fill(true);
     ambientText=shopVisitText(presence); ambientTextTicks=240;
     markNpcDialogue(shopVisitGreeting(presence));
     return true;
    }
    if(shopVisit.atDoor(i) && shopVisit.ticks>30) {
     leaveShopVisit(presence,shopVisit.isMiss()?"You step back outside Miss Ramen onto Southbridge Street.":"You step back outside without ordering.");
     return true;
    }
   } else if(!companions.isCompanion(static_cast<int>(i))) {
    shopVisit.walkCycles[i].step(0.f,0.f,true,kWalkSpeedPerTick);
   }
  }
  // Companions trail the lead in formation, clear of furniture.
  int ord=0;
  for(unsigned c=0;c<12;c++) {
   if(!companions.isCompanion(static_cast<int>(c))) continue;
   const float ox=(ord%2==0)?-0.95f:0.95f;
   const float oz=0.85f+0.5f*static_cast<float>(ord/2);
   ++ord;
   float tx=std::clamp(shopVisit.x[static_cast<std::size_t>(lead)]+ox,-kShopVisitHalfWidth,kShopVisitHalfWidth);
   float tz=std::clamp(shopVisit.z[static_cast<std::size_t>(lead)]+oz,kShopVisitZMin,4.4f);
   shopVisit.clearSpawn(tx,tz);
   const float prevX=shopVisit.x[c],prevZ=shopVisit.z[c];
   const float dx=tx-prevX,dz=tz-prevZ;
   const float d=std::sqrt(dx*dx+dz*dz);
   if(!std::isfinite(prevX) || !std::isfinite(prevZ) || d>8.f) {
    shopVisit.x[c]=tx; shopVisit.z[c]=tz;
    shopVisit.walkCycles[c]={};
    continue;
   }
   else if(d>0.12f) {
    const float pace=d>1.8f?2.3f:(d>1.0f?1.6f:1.15f);
    const float spd=std::min(d,kWalkSpeedPerTick*pace);
    shopVisit.x[c]+=dx/d*spd; shopVisit.z[c]+=dz/d*spd;
    shopVisit.resolveCollision(prevX,prevZ,shopVisit.x[c],shopVisit.z[c],c);
   }
   shopVisit.walkCycles[c].step(shopVisit.x[c]-prevX,shopVisit.z[c]-prevZ,true,kWalkSpeedPerTick);
  }
  ambientText=shopVisitText(presence); ambientTextTicks=240;
  return true;
 }
 // building a regional fight. The three campaign starters and the
 // suite entry point differ only in their guards and their
 // post-construction marking, so construction itself (entrance
 // flag, Domain-use latch, builds, the emplace chain, soy, spawn)
 // lives here and nowhere else. The else-return-false order is
 // preserved exactly: the flags and applyBuilds() run before the
 // chain, so a refused id leaves the same state the old inline
 // chain left. allowGoldenAndSusano is false for the regional
 // path (startRegionalFight still refuses the Golden Chicken and
 // Susano, pinned by golden_rematch_tests) and true for the
 // rematch, Susano, and suite paths.
 bool constructEncounter(BossId id,unsigned presence,bool allowGoldenAndSusano,bool hungerApplies) {
  activeSparringModifier=BossModifier::Standard; // only startOpenWorldRematch re-latches it
  bossAnnouncedPhase=id==BossId::SusanoChicken?1:(id==BossId::GoldenChicken?1:0); bossAnnouncedEnraged=false;
  regionalCinematicDoneThisFight=false; // re-arm the entrance cinematic where the boss has an intro def; Susano has no intro def, so startRegionalIntro starts nothing for Susano (the suite overrides after construction)
  domainUseHeld=true; // the Square press that challenged the boss must be released first
  applyBuilds();
  companions.syncSlots(presence,false);
  const unsigned cmask=companions.mask;
  const unsigned effPresence=companions.effectivePresence(presence);
  if(id==BossId::KettleWarden) regional.emplace(KettleWardenEncounter{id,presence,cmask});
  else if(id==BossId::CensusHen) regional.emplace(CensusHenEncounter{id,presence,cmask});
  else if(id==BossId::Glassbeak) regional.emplace(GlassbeakEncounter{id,presence,cmask});
  else if(id==BossId::RailConductor) regional.emplace(RailConductorEncounter{id,presence,cmask});
  else if(id==BossId::BrineMatriarch) regional.emplace(BrineMatriarchEncounter{id,presence,cmask});
  else if(id==BossId::ChalkComb) regional.emplace(ChalkCombEncounter{id,presence,cmask});
  else if(id==BossId::LatticeBantam) regional.emplace(LatticeBantamEncounter{id,presence,cmask});
  else if(id==BossId::BlizzardBroody) regional.emplace(BlizzardBroodyEncounter{id,presence,cmask});
  else if(id==BossId::OrchardHen) regional.emplace(OrchardHenEncounter{id,presence,cmask});
  else if(id==BossId::ChimneyRooster) regional.emplace(ChimneyRoosterEncounter{id,presence,cmask});
  else if(id==BossId::Bellringer) regional.emplace(BellringerEncounter{id,presence,cmask});
  else if(id==BossId::ArchivistChick) regional.emplace(ArchivistChickEncounter{id,presence,cmask});
  else if(id==BossId::BrothBroker) regional.emplace(BrothBrokerEncounter{id,presence,cmask});
  else if(id==BossId::LanternFowl) regional.emplace(LanternFowlEncounter{id,presence,cmask});
  else if(id==BossId::ChashuEmperor) regional.emplace(ChashuEmperorEncounter{id,presence,cmask});
  else if(id==BossId::TonkotsuTitan) regional.emplace(TonkotsuTitanEncounter{id,presence,cmask});
  else if(id==BossId::TruffleTyrant) regional.emplace(TruffleTyrantEncounter{id,presence,cmask});
  else if(id==BossId::GoldenChicken && allowGoldenAndSusano) regional.emplace(GoldenChickenEncounter{id,presence,cmask});
  else if(id==BossId::SusanoChicken && allowGoldenAndSusano) regional.emplace(SusanoChickenEncounter{id,presence,cmask});
  else return false;
  regional->applyKaedamaHeat(kaedama.tier);
  regional->applyBuilds(arena.build);
  regional->startAtBuildHealth();
  if(hungerApplies) meal.applyHunger(regional->arena()); // campaign fights start from the party's hunger tier; suite fights never
  // Boss fights are inside ramen shops (Boss 2026-12-08): scooters park
  // outside, like every interior. Without this the party returned from
  // a fight still riding with pre-fight velocity retained (traversal
  // refinement 2026-12-09).
  world.dismountAll();
  std::array<Soy,12> soy; for(unsigned i=0;i<12;i++) soy[i]=progress.combatSoy(i);
  regional->applySoy(soy);
  for(unsigned i=0;i<12;i++) if((effPresence&(1u<<i))!=0) { auto& p=regional->arena().players[i]; p.x=-1.5f+static_cast<float>(i%4); p.z=3.f-1.5f*static_cast<float>(i/4); }
  companions.resetForFight(regional->bossMaxHealth());
  regionalParticipantMask=presence&4095u;
  clearNpcDialogueOnFightStart();
  return true;
 }
 // Start a regional boss fight from its world trigger. The party spawns
 // south of the boss with the session's current builds and soy. Marks the
 // boss discovered and encountered in BossProgress. HP comes from the
 // scaling table (encounterScaling, gameplay/boss_scaling.h), latched at
 // construction from the current presence mask.
 bool startRegionalFight(BossId id,unsigned presence) {
  if(bossDef(id)==nullptr || (presence&4095u)==0u) return false; // corrupt id (incl. negative) / no human, no fight
  if(regional.has_value()) return false;
  if(bossProgress.bosses[static_cast<std::size_t>(id)].defeated) return false;
  clearRegionalWipeRetry(); // A8: a fight starting ends the wipe return
  if(!constructEncounter(id,presence,false,true)) return false;
  auto& r=bossProgress.bosses[static_cast<std::size_t>(id)];
  r.discovered=true; r.encountered=true;
  resetRegionalParticipationSeen();
  forceCloseMap(map); // A19: a fight starting closes the map, so the overlay never hides a live fight.
  const std::string memory=bossMemoryFor(id,r.defeatCount,partyView(presence));
  const std::string intro=memory.empty()?bossIntroFor(id,partyView(presence)):memory;
  // Boss depth 4: the entry flavor rides this banner; the routing
  // branches used to overwrite it, hiding intro and memory lines.
  const char* flavor=bossEntryFlavor(id);
  ambientText=(intro.empty()?"":intro+" ")+(*flavor?std::string(flavor)+" ":"")+
   bossShopOrderAcceptedLine(id,progress.defeats>0,bossProgress.susanoDefeated);
  ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
  return true;
 }
 // Start the Kettle Warden fight from the Canal pressure house.
 bool startKettleFight(unsigned presence) { return startRegionalFight(BossId::KettleWarden,presence); }
 // Start the final Golden Chicken rematch from the Market (Susano M9).
 // Gated on all fourteen seals; unlike a regional boss, the rematch is
 // repeatable after defeat, so the party can return with the Domain (after
 // the Convergence, M10) to earn the secret-gate condition. HP: 1200 solo,
 // +600 per extra player. Returns false when a fight is already active or
 // the seals are incomplete.
 bool startGoldenRematch(unsigned presence) {
  if(regional.has_value() || (presence&4095u)==0u) return false; // no human, no fight
  if(!goldenRematchAvailable(bossProgress)) return false;
  clearRegionalWipeRetry(); // A8: a fight starting ends the wipe return
  if(!constructEncounter(BossId::GoldenChicken,presence,true,true)) return false;
  auto& r=bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
  r.discovered=true; r.encountered=true;
  resetRegionalParticipationSeen();
  forceCloseMap(map); // A19: a fight starting closes the map, so the overlay never hides a live fight.
  // Boss depth 4: once the rematch has been won, the boss greets a
  // returning party with the rematch line, not the fourteen-seals
  // first-rematch intro (and not a stale attempt memory).
  const std::string memory=r.defeated?"":bossMemoryFor(BossId::GoldenChicken,r.defeatCount,partyView(presence));
  const std::string intro=r.defeated?bossRematchFor(BossId::GoldenChicken,partyView(presence))
   :(memory.empty()?bossIntroFor(BossId::GoldenChicken,partyView(presence)):memory);
  ambientText=(intro.empty()?"":intro+" ")+bossShopOrderAcceptedLine(BossId::GoldenChicken,progress.defeats>0,bossProgress.susanoDefeated);
  ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
  return true;
 }
 // Start the Susano Chicken fight from the hidden arena (Susano M11).
 // Gated on the open secret gate (fourteen seals, the Convergence done,
 // the Domain used on the final Golden Chicken, the charge spent) and on
 // the Susano Chicken being unbeaten: victory is the endgame, so there
 // is no rematch. HP: 2000 solo, +500 per extra player. Each attempt
 // counts, and the Domain flag resets for the new attempt.
 bool startSusanoFight(unsigned presence) {
  if(regional.has_value() || (presence&4095u)==0u) return false; // no human, no fight
  if(!susanoGateOpen(bossProgress,domain)) return false;
  if(bossProgress.susanoDefeated) return false;
  clearRegionalWipeRetry(); // A8: a fight starting ends the wipe return
  if(!constructEncounter(BossId::SusanoChicken,presence,true,true)) return false;
  auto& r=bossProgress.bosses[static_cast<std::size_t>(BossId::SusanoChicken)];
  r.discovered=true; r.encountered=true;
  bossProgress.susanoAttemptCount=std::min(100000,std::clamp(bossProgress.susanoAttemptCount,0,100000)+1);
  bossProgress.susanoDomainUsedThisAttempt=false;
  resetRegionalParticipationSeen();
  forceCloseMap(map); // A19: a fight starting closes the map, so the overlay never hides a live fight.
  const std::string memory=bossMemoryFor(BossId::SusanoChicken,r.defeatCount,partyView(presence));
  const std::string intro=memory.empty()?bossIntroFor(BossId::SusanoChicken,partyView(presence)):memory;
  if(!intro.empty()) { ambientText=intro; ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts); }
  return true;
 }
 // Start a Boss Suite encounter (Batch S1): the SAME construction as
 // the campaign starters, with NO campaign guards and NO campaign
 // marking. No defeated check, no seal gate, no Susano gate, no
 // discovery/encountered marking, no attempt counter: a defeated
 // boss, the rematch without seals, and Susano with the gate closed
 // all launch. The entrance cinematic and intro QTE are skipped
 // (D-S7): regionalCinematicDoneThisFight is set so
 // startRegionalIntro returns false. Suite launch and restart MUST
 // use this helper, never restartRegionalFight (its campaign
 // pre-checks fail for rematch/Susano in a fresh suite session).
 // Returns false only when a fight is already active or the id has
 // no encounter.
 bool startSuiteEncounter(BossId id,unsigned presence) {
  if(regional.has_value()) return false;
  if(!constructEncounter(id,presence,true,false)) return false;
  regionalCinematicDoneThisFight=true; // D-S7: no entrance cinematic, no intro QTE; the fight starts immediately
  resetRegionalParticipationSeen();
  forceCloseMap(map);
  return true;
 }
 // Start a Boss Suite opening fight (Batch S2): the same handoff
 // the campaign opening uses (Session::step, opening branch),
 // minus applyFourthEggOutcome: 8 of its 9 statements, in the
 // verified order, with NO campaign guards and NO campaign
 // marking. The statements: progress.beginRun(Opening) (result
 // Active, required for observe()), rearmPhaseCinematics (required
 // or phase cinematics never fire), arena=makeOpeningFight()
 // (Arena{true}, finalPhase 3), applyBuilds(), arena.setPresence(),
 // meal.beginFight(), story.close(), cat.close(). OMITTED:
 // applyFourthEggOutcome (no entrance QTE ran; the entrance
 // cinematic and intro QTE are skipped, D-S7) and
 // startHungryFight's meal.applyHunger (D-S14, hunger disabled).
 // The restart-safety preamble mirrors startHungryFight: a fresh
 // fight owns no cinematic, so a restart mid-cutscene or mid-QTE
 // rebuilds exactly like a fresh launch instead of stranding the
 // session on a stale def. The preset install runs AFTER this in
 // launchSuiteFight (kind Rematch, so the tier soy reads live);
 // installing first, the kind half of the install would be
 // undone by beginRun(Opening).
 // Returns false only when an encounter is already active: an
 // opening fight never overlaps a regional fight. It does not
 // refuse a live opening fight (there is no regional to test on
 // this path); launchSuiteFight owns the double-launch guard,
 // and restarts rebuild unconditionally, like startHungryFight.
 bool startSuiteOpeningFight(unsigned presence) {
  if(regional.has_value()) return false;
  closeQteCooldown=300; blackHoleQteFired=false; bossCluckCountdown=360;
  transitionCutscene.reset(); videoPending=0; cinematicDef=nullptr; cinematic.reset(); phaseCinematicTarget=-1;
  progress.beginRun(RunKind::Opening);
  rearmPhaseCinematics();
  arena=makeOpeningFight();
  applyBuilds();
  companions.syncSlots(presence,false);
  arena.companionMask=companions.mask;
  arena.setPresence(companions.effectivePresence(presence));
  { const int h=std::max(1,CompanionState::countBits(presence)); companions.resetForFight(scalingHealthFor(goldenOpeningScaling(),h)*arena.finalPhase); }
  meal.beginFight();
  story.close();
  cat.close();
  clearNpcDialogueOnFightStart();
  ambientText.clear(); ambientTextTicks=0;
  forceCloseMap(map); // S1 parity with startSuiteEncounter; a no-op when the map is closed
  return true;
 }
 // Record a Susano victory: defeat, the crownless bowl reward, best
 // stage 5, and the standard 100 XP per present player. Unlike a
 // regional victory there is no restaurant to liberate (the hidden arena
 // is not a restaurant) and no seal. Called exactly once per victory.
 // The secret ending: victory unlocks THE FIFTH BOWL achievement and
 // shows the ending line. The achievement persists in RTQUEST (bit 8);
 // the line is a 240-tick ambient banner, the same channel as the
 // Limitless Ajitama announcement.
 void recordSusanoVictory(unsigned presence) {
  auto& r=bossProgress.bosses[static_cast<std::size_t>(BossId::SusanoChicken)];
  const bool repeat=r.victoryCount>0; // Repeat is per boss: the same boss defeated again.
  r.encountered=true; r.defeated=true; r.rewardClaimed=true;
  r.victoryCount=std::min(100000,r.victoryCount+1);
  r.bestPhase=5;
  const bool firstVictoryThisCycle=!bossProgress.susanoDefeated;
  bossProgress.susanoDefeated=true; bossProgress.susanoRewardClaimed=true; bossProgress.susanoBestStage=5;
  quests.unlockAchievement(kAchievementFifthBowl);
  // The epilogue is the ending, not a sparring reward: circle
  // rematch wins do not replay it. A Kaedama cycle resets
  // susanoDefeated, so the next cycle's victory earns it again.
  if(firstVictoryThisCycle) epilogue.open();
  ambientText="THE FIFTH BOWL\nYOU HAVE DEFEATED THE CHICKEN THAT WAS NOT SUPPOSED TO LOSE.";
  ambientTextTicks=240;
  // The Susano reward (the crownless bowl): the victors carry every item
  // in the game. All owned bits for the present players' loadouts (bowls,
  // ingredients, techniques) and all eighteen soy sauces. The equipped
  // slots do not change: the bowl's slots/capacity and the technique
  // level slots still gate what is equipped (computeBuild is the
  // authority). The bits persist in RTLOADOUT and RTPROGRESS.
  const unsigned rewardMask=presence|regionalParticipantMask;
  for(unsigned i=0;i<12;i++) if((rewardMask&(1u<<i))!=0) grantAllItems(loadouts[i]);
  progress.grantAllSoy(rewardMask);
  awardVictoryXp(rewardMask,repeat,BossId::SusanoChicken,false);
  grantVictoryCredit(BossId::SusanoChicken,r.victoryCount,rewardMask,false);
 }
 // Record the best Susano stage reached (a wipe or a victory): the
 // Susano gate fields and the per-boss record both keep the max.
 void recordSusanoBestStage(int stage) {
  if(stage<1 || stage>5) return;
  bossProgress.susanoBestStage=std::max(bossProgress.susanoBestStage,stage);
  auto& r=bossProgress.bosses[static_cast<std::size_t>(BossId::SusanoChicken)];
  r.bestPhase=std::max(r.bestPhase,stage);
 }
 // A mastery tier-up changes combat modifiers immediately, so it is
 // announced like a level-up, never silent: technique and new tier by
 // name. Rides a live banner instead of overwriting it.
 void announceMasteryTierUp(unsigned player,int tech) {
  const std::string line=playerLabel(player)+" mastery: "+kTechniques[static_cast<std::size_t>(tech)].name+
   " is now "+masteryName(masteryTier(mastery[player].xp[static_cast<std::size_t>(tech)]))+".";
  // Text depth 4: riding a live banner appended the line but kept
  // the old dwell, so a tier-up could fade in a few ticks.
  if(!ambientText.empty() && ambientTextTicks>0) { ambientText+="\n"+line; ambientTextTicks=std::max(ambientTextTicks,bannerDwellTicks(ambientText,240,longerPrompts)); }
  else { ambientText=line; ambientTextTicks=bannerDwellTicks(line,240,longerPrompts); }
 }
 // Drain the regional arena's accumulated mastery XP into this Session's
 // mastery state (same rule as drainMasteryXp). A tier-up re-applies
 // builds to both arenas.
 void drainRegionalMasteryXp() {
  if(!regional.has_value()) return;
  bool tierUp=false;
  for(unsigned p=0;p<12;p++) for(int t=0;t<13;t++) {
   const int xp=regional->arena().masteryXp[static_cast<std::size_t>(p)][static_cast<std::size_t>(t)];
   if(xp>0 && !companions.isCompanion(static_cast<int>(p)) && grantMasteryXp(mastery[p],t,xp)) { tierUp=true; announceMasteryTierUp(p,t); }
   regional->arena().masteryXp[static_cast<std::size_t>(p)][static_cast<std::size_t>(t)]=0;
  }
  if(tierUp) { applyBuilds(); regional->applyBuilds(arena.build); }
 }
 // Record a regional victory: defeat, restaurant liberation, the seal
 // (counted from defeated regional chickens; pigs grant no seal), the
 // reward claim, and the standard 100 XP per present player. The final
 // Golden Chicken rematch records bestPhase 3 (all three phases fought)
 // and no seal (the Golden Chicken is tier "golden", not regional).
 // Called exactly once per victory.
 void recordRegionalVictory(BossId id,unsigned presence) {
  if(bossDef(id)==nullptr) return; // corrupt id (incl. negative) mutates nothing
  auto& r=bossProgress.bosses[static_cast<std::size_t>(id)];
  // Pigs depth 4: a corrupt counter repairs into the valid record
  // range before it drives repeat XP or the gate-opening claim; a
  // negative victoryCount read as a first win forever and stayed
  // invalid (unloadable) after the grant.
  r.victoryCount=std::clamp(r.victoryCount,0,100000);
  r.defeatCount=std::clamp(r.defeatCount,0,100000);
  const bool repeat=r.victoryCount>0; // Repeat is per boss: the same boss defeated again.
  r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true;
  r.victoryCount=std::min(100000,r.victoryCount+1);
  r.bestPhase=std::clamp(std::max(r.bestPhase,id==BossId::GoldenChicken?3:1),1,5);
  // Phase 9 (Part XXII, cross-system rewards): combat provides a culinary
  // opportunity. Defeating the Chashu Emperor unlocks a specialized chashu
  // preparation for every present player's loadout. The grant is
  // idempotent (grantIngredient only sets the owned bit), so a rematch
  // does not double-grant. Cooking stays optional for combat: the
  // preparation is a topping, not a combat stat.
  // Pigs depth 3: the unlock line and the grant follow the reward
  // mask (present plus banked participants), not loadout slot 0 and
  // not every slot: a participant newly unlocking it hears the line
  // even when slot 0 already owns it, and absent slots gain nothing.
  const unsigned chashuMask=(presence|regionalParticipantMask)&4095u;
  const int chashuIdx=ingredientIndex("emperor_chashu");
  bool chashuNew=false;
  if(id==BossId::ChashuEmperor && chashuIdx>=0)
   for(unsigned i=0;i<12;i++) if((chashuMask&(1u<<i))!=0 && !(loadouts[i].ownedIngredients&(1u<<static_cast<unsigned>(chashuIdx)))) chashuNew=true;
  if(id==BossId::ChashuEmperor)
   for(unsigned i=0;i<12;i++) if((chashuMask&(1u<<i))!=0) grantIngredient(loadouts[i],"emperor_chashu");
  awardVictoryXp(presence|regionalParticipantMask,repeat,id,false);
  if(chashuNew) { lastVictoryXpText+="\nUnlocked: Emperor Chashu for the Bowl Builder."; if(!ambientText.empty()) { ambientText+="\nUnlocked: Emperor Chashu for the Bowl Builder."; ambientTextTicks=std::max(ambientTextTicks,bannerDwellTicks(ambientText,320,longerPrompts)); } }
  grantVictoryCredit(id,r.victoryCount,presence|regionalParticipantMask,id==BossId::GoldenChicken);
 }
 // Record an opening / hungry-rematch victory against the Golden Chicken.
 // The opening fight IS the Golden Chicken, so its wins count toward the
 // per-boss repeat rule (victoryCount), exactly like a regional win. The
 // record deliberately does NOT mark the boss defeated, liberate the
 // Market, or claim a reward: the final Golden Chicken rematch owns
 // those, and convergenceAvailable keys on defeated. A rematch is a
 // repeat of the same boss, so the second and later wins grant half XP.
 void recordOpeningVictory(unsigned presence) {
  auto& r=bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
  const bool repeat=r.victoryCount>0;
  r.encountered=true;
  r.victoryCount=std::min(100000,r.victoryCount+1);
  awardVictoryXp(presence,repeat,BossId::GoldenChicken,true);
  grantVictoryCredit(BossId::GoldenChicken,r.victoryCount,presence,false);
 }
 // F10: the victory banner text for a regional-fight victory, pure over
 // post-victory state (call after recordRegionalVictory, so the seal
 // count includes this seal and the defeated pig no longer guards).
 // Regional wins name the seal count; pig wins name the opened gate
 // only when the pig guarded a gate per kGateGuards and no living
 // guard remains on it; a Domain Golden win that JUST opened the gate
 // names the gate (a repeat win after the gate stands open reads the
 // plain beaten line, since the opening moment has passed). The
 // Susano victory keeps its own banner (recordSusanoVictory) and never
 // reaches this helper.
 std::string victoryBannerText(BossId id,bool domainWon,bool gateJustOpened) const {
  if(id>=BossId::Count) return ""; // corrupt id renders nothing
  const auto* def=bossDef(id);
  if(def==nullptr || def->displayName==nullptr) return ""; // corrupt id claims no victory (midgame depth 4)
  const std::string name=def->displayName;
  if(domainWon && gateJustOpened) return "The secret gate stands open at Worcester Common. Face what waits beyond it.";
  if(def!=nullptr && std::string(def->tier)=="regional") return name+" is beaten. Seals "+std::to_string(sealCount(bossProgress))+"/"+std::to_string(kSealCount)+"."+sealMilestoneClause(sealCount(bossProgress));
  if(def!=nullptr && std::string(def->tier)=="pig") {
   bool guarded=false,open=true;
   for(const auto& g:kGateGuards) if(g.boss==id) { guarded=true; if(livingGateGuard(g.area,g.side,bossProgress)!=BossId::Count) open=false; }
   // Pigs depth 3: the gate-opening claim belongs to the first win
   // (victoryCount==1 after recordRegionalVictory); a sparring re-win
   // does not re-announce a gate that opened long ago.
   if(guarded && open && bossProgress.bosses[static_cast<std::size_t>(id)].victoryCount<=1) return name+" is beaten. No seal, but the gate it guarded stands open.";
  }
  // Final-step pointer (playability, 2026-12-18): the final Golden win
  // without the Domain closes on the boss's and Geno's finale-sounding
  // lines, so a player read it as the ending. The campaign is not over
  // until the gate opens, so the banner names the step that remains,
  // keyed on the post-win objective phase (one derivation with the HUD
  // Next line). The gate itself stays unnamed here: the gate-opening
  // banner above owns that moment.
  if(id==BossId::GoldenChicken && !domainWon) {
   const auto phase=objectiveState().phase;
   if(phase==ObjectivePhase::Convergence) return name+" is beaten. The run is not over. Next: begin the Ramen Convergence at Worcester Common to wake the Domain.";
   if(phase==ObjectivePhase::DomainCharge) return name+" is beaten. The run is not over."+std::string(canUseDomain(domain)?" Next: order The Four-Ajitama Bowl again and press Confirm during the fight to spend the Domain charge.":" Next: rest until morning to restore the Domain charge, then win the rematch with it spent.");
  }
  return name+" is beaten.";
 }
 // Step an active regional fight. On victory the progress is recorded and
 // the party returns to exploration where the fight started. On a party
 // wipe the fight ends with no progress lost; the boss resets and can be
 // challenged again. A downed player stays down in regional fights (no
 // teammate revive yet: the Arena's revive is gated on combat arenas).
 void stepRegionalFight(const std::array<Input,12>& in,unsigned presence) {
  if(!regional.has_value()) return;
  // Co-op depth 4: no human, no fight. When every human left, the
  // crew kept fighting alone, killed a low boss, and the seal was
  // granted to an empty party. The fight holds until a player
  // returns; the suite harness is exempt (it drives its own party).
  if(presence==0u && !suite.active) return;
  // A regional entrance cinematic freezes the encounter until the QTE
  // resolves (the Fourth Egg pattern, applied to regional fights). The
  // def stays set until the outcome is applied, so this catches the
  // finished-but-unconsumed state too.
  if(cinematicDef!=nullptr && std::string(cinematicDef->trigger)=="regional_entrance") {
   if(!cinematic.finished) stepCinematic(in,presence);
   if(cinematic.finished) applyRegionalIntroOutcome(presence);
   return;
  }
  if(startRegionalIntro(presence)) { stepCinematic(in,presence); return; }
  // Fight readability depth 2: ambient dwell decrements in the live
  // regional fight. The regional branch returns before the
  // exploration decrement, so the intro banner pinned for the whole
  // fight and the telegraph-callout gate never opened. The entrance
  // cinematic above still freezes the dwell, so the intro is read
  // during the entrance and expires during the fight.
  // Soak depth 2 decrements the dwell once per sim tick before this
  // branch runs, so the regional fight no longer decrements it again.
  // Limitless Ajitama (Susano M8): Square (interact) spends the party's
  // daily Domain charge for the rest of this fight. A revive or poison
  // cure in progress (or in range for a held interact) suppresses the
  // spend for that tick (RegionalFight::reviveTargetInRange): one press
  // never both revives a teammate and spends the charge. The charge is
  // party-wide and once per day; a second press does nothing until a new
  // day restores it. The encounter's capabilities gate the spend as well
  // (allowDomain); all regional encounters allow it today. The suite
  // never spends (S1 per-tick guard): the condition below excludes
  // suite fights, while the held latch still tracks every tick.
  // Guard + Confirm is the antidote here too, exactly as in the opening
  // fight (revive/poison playability 2026-12-10): before this, the
  // regional press cured nothing and its Confirm half spent the Domain
  // charge. A Guard-held Confirm is never a Domain press, and the held
  // latch still counts it, so dropping Guard mid-hold is not an edge.
  for(unsigned i=0;i<12;i++) {
   const bool held=(presence&(1u<<i)) && in[i].connected && !in[i].cancel && in[i].guard && in[i].interact;
   if(held && !antidoteHeld[i]) useAntidote(i,regional->arena());
   antidoteHeld[i]=held;
  }
  {
   bool anyInteract=false,anyDomainPress=false;
   for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && in[i].connected && in[i].interact) { anyInteract=true; if(!in[i].guard) anyDomainPress=true; }
   const bool domainEdge=anyDomainPress && !domainUseHeld && !regional->reviveTargetInRange(in,presence);
   domainUseHeld=anyInteract;
   if(domainEdge && !suite.active && canUseDomain(domain)) {
    spendDomainCharge(domain);
    regional->arena().domainActive=true;
    if(regional->id()==BossId::SusanoChicken) bossProgress.susanoDomainUsedThisAttempt=true;
    ambientText="LIMITLESS AJITAMA: eggs without limit for this fight. The charge is spent until a new day.";
    ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
   }
  }
  // The regional arena's events are cleared once per tick here. The main
  // arena gets clearEvents() once per frame from native.cpp, but no caller
  // clears the regional arena's events, so without this the revive guard's
  // (events&(32|2))==0 check would latch forever after the helper's first
  // egg throw or damage taken. The Java side reads events only from the
  // main arena today (the regional presentation gap), so nothing is lost.
  regional->arena().clearEvents();
  // Charge-stack gate (Batch G): the flag is set once per tick by
  // Session, never by the Arena, and only on a live regional fight.
  // The entrance-cinematic early returns above freeze the encounter
  // before this line, so no stack can form while the arena is frozen.
  // Suite fights leave it false (the suite is a harness, not a live
  // fight; the suite opening path below likewise never sets it).
  regional->arena().stackEnabled=!suite.active;
  const int prevBossState=regional->bossState();
  if(companions.mask!=0u) {
   auto effIn=in;
   const auto bstate=static_cast<BossState>(regional->bossState());
   const VisibleZones crewZones=regional->visibleZones();
   companions.synthesizeCombatInputs(effIn,regional->arena(),presence,regional->bossX(),regional->bossZ(),bstate,false,true,&crewZones);
   const int hpBefore=regional->bossHealth();
   regional->step(effIn);
   stepLiveCoopActions(regional->arena(),effIn,companions.effectivePresence(presence));
   stepArenaMechanics(regional->id(),regional->arena(),companions.effectivePresence(presence));
   companions.stepSelfCure(regional->arena());
   companions.observeBossDamage(regional->arena(),hpBefore,regional->bossHealth());
  } else {
   regional->step(in);
   stepLiveCoopActions(regional->arena(),in,presence);
   stepArenaMechanics(regional->id(),regional->arena(),presence);
  }
  if(!suite.active && regional.has_value() && !regional->defeated()) {
   const int phase=regional->id()==BossId::SusanoChicken?regional->susanoStage():regional->bossPhase();
   std::string announcement;
   if(phase>bossAnnouncedPhase) {
    bossAnnouncedPhase=phase;
    announcement=bossPhaseLine(regional->id(),phase);
   }
   if(regional->bossEnraged() && !bossAnnouncedEnraged) {
    bossAnnouncedEnraged=true;
    const std::string line=bossEnrageLine(regional->id());
    if(!line.empty()) announcement=announcement.empty()?line:announcement+"\n"+line; // depth 3: phase and enrage on one hit both read; enrage no longer overwrites the phase line in the same tick
   }
   if(!announcement.empty()) {
    const auto merged=mergeFightAnnouncement(ambientText,ambientTextTicks,announcement,longerPrompts);
    ambientText=merged.first; ambientTextTicks=merged.second;
   }
  }
  // Fight-feel telegraph callout: on the tick a regional/pig boss
  // enters Telegraph, name the attack and its counter in text (the
  // Golden pressure-callout channel). Suite fights stay silent. A
  // longer-lived banner already showing (intro, phase, enrage) keeps
  // its line and gains the callout as its own line; the callout is
  // never dropped (fight readability depth 2).
  if(!suite.active && prevBossState!=static_cast<int>(BossState::Telegraph)
     && regional->bossState()==static_cast<int>(BossState::Telegraph)) {
   const std::string callout=telegraphCallout(regional->id(),regional->attackOrdinal());
   if(!callout.empty()) {
    const auto merged=mergeTelegraphCallout(ambientText,ambientTextTicks,callout,longerPrompts);
    ambientText=merged.first; ambientTextTicks=merged.second;
   }
  }
  if(suite.active) {
   // Suite per-tick guard (S1): bank nothing. Zero the arena
   // accumulators without granting, so tier builds never drift and
   // no XP leaks into the campaign mastery totals.
   for(auto& row:regional->arena().masteryXp) row.fill(0);
  } else drainRegionalMasteryXp();
  if(!suite.active) observeParticipationCredit(); // suite fights earn no campaign credit (S1 per-tick guard)
  if(regional->defeated()) {
   if(!suite.active && regional->id()==BossId::SusanoChicken) companions.noteCallout(CompanionState::CrewCallout::Victory);
   if(suite.active) { latchSuiteResult(true); regional.reset(); return; } // suite tail: latch before the reset (slot 121 falls back after it); suppress every record* call, the banner, and the gate re-arm
   const std::uint64_t fightTicks=regional->arena().ticks;
   const BossId wonId=regional->id();
   if(wonId!=BossId::Count && fightTicks>0) {
    auto& best=openWorldBestTicks[static_cast<std::size_t>(wonId)];
    if(best==0 || fightTicks<best) best=fightTicks;
   }
   const bool bountyPaid=claimDaily508BountyIfMatched(wonId,presence|regionalParticipantMask);
   // The secret-gate condition (Susano M10+): the Domain defeated the
   // final Golden Chicken. domainActive is only set when the party spent
   // its daily charge in this fight, so a Domain victory is exactly a
   // victory with the charge spent. A victory without the Domain leaves
   // the flag clear; the rematch can be fought again. A Susano victory
   // records through its own path (no restaurant to liberate, best stage
   // 5, the crownless bowl).
   if(regional->id()==BossId::SusanoChicken) {
    const bool sparringWin=bossProgress.susanoDefeated; // already fallen: this was the circle rematch
    recordSusanoVictory(presence);
    if(sparringWin && completeGameMode) {
     const int tickets=activeSparringModifier!=BossModifier::Standard?4:2;
     // Endgame depth 4: sparring rewards bank to participants who
     // left before the win, exactly as regional sparring does.
     const unsigned rewardMask=presence|regionalParticipantMask;
     const int grantedTickets=awardPartyTickets(meal,rewardMask,tickets);
     std::string line="Sparring win: +"+std::to_string(grantedTickets)+" tickets each"+ticketCapNote(tickets,grantedTickets)+".";
     if(activeSparringModifier!=BossModifier::Standard && progressionV2Enabled) {
      const int bonusXp=bossVictoryXp(BossId::SusanoChicken,kaedama.tier,false)/4;
      awardXp(rewardMask,bonusXp,true,"Chef's Special sparring bonus");
      line+=" Chef's Special bonus: +"+std::to_string(effectiveXpGrant(bonusXp,true))+" XP each.";
     }
     ambientText+="\n"+line;
    }
    // Boss depth 4: a sparring win closes with the chef reaction
    // authored for this surface; the first-victory outro (crownless
    // bowl, fourteen seals) does not replay on every circle win.
    const std::string outro=sparringWin?bossChefReactionLine(BossId::SusanoChicken)
     :bossOutroFor(BossId::SusanoChicken,partyView(presence));
    if(!outro.empty()) { ambientText=outro+"\n"+ambientText; }
    if(bountyPaid && !pendingBountyNote.empty()) { ambientText+="\n"+pendingBountyNote; pendingBountyNote.clear(); } // FULL-RUN-1 (Batch D): preserve THE FIFTH BOWL banner and 240-tick fade pinned by secret_ending_tests
   } else {
    const bool domainWon=regional->id()==BossId::GoldenChicken && regional->arena().domainActive;
    const bool gateWasOpen=susanoGateOpen(bossProgress,domain);
    const auto wonId=regional->id();
    const bool wasDefeated=wonId!=BossId::Count && bossProgress.bosses[static_cast<std::size_t>(wonId)].defeated;
    const bool marchWin=eggMarch.active && eggMarch.atVenue && wonId==eggMarch.venue.chicken;
    recordRegionalVictory(wonId,presence);
    int victoryTicketsGranted=-1;
    std::string sparringLine;
    if(completeGameMode) {
     const int tickets=wasDefeated?(activeSparringModifier!=BossModifier::Standard?4:2):6;
     victoryTicketsGranted=awardPartyTickets(meal,presence|regionalParticipantMask,tickets);
     if(wasDefeated) sparringLine=victoryTicketsGranted>0?"Sparring win: +"+std::to_string(victoryTicketsGranted)+" tickets each.":"Sparring win: ticket pouch full, no tickets added.";
     if(wasDefeated && activeSparringModifier!=BossModifier::Standard && progressionV2Enabled) {
      const int bonusXp=bossVictoryXp(wonId,kaedama.tier,false)/4;
      awardXp(presence|regionalParticipantMask,bonusXp,true,"Chef's Special sparring bonus");
      sparringLine+=" Chef's Special bonus: +"+std::to_string(effectiveXpGrant(bonusXp,true))+" XP each.";
     }
    }
    if(domainWon) recordDomainOnFinalGolden(domain);
    std::string banner=victoryBannerText(wonId,domainWon,domainWon && !gateWasOpen && susanoGateOpen(bossProgress,domain));
    // On the device (complete-game mode) a first seal win also shows the
    // "SEAL N/14 CLAIMED" summary line below, so the beaten line's own
    // "Seals N/14." said the count twice in one banner. Drop it there;
    // the milestone clause after it stays.
    if(completeGameMode && !wasDefeated && wonId!=BossId::Count && static_cast<int>(wonId)<kSealCount) {
     const std::string count=" Seals "+std::to_string(sealCount(bossProgress))+"/"+std::to_string(kSealCount)+".";
     const auto at=banner.find(count);
     if(at!=std::string::npos) banner.erase(at,count.size());
    }
    const std::string outro=bossOutroFor(wonId,partyView(presence));
    std::string full=!outro.empty()?(outro+"\n"+banner):banner;
    if(completeGameMode) {
     full+="\n"+formatBossVictorySummary(wonId,!wasDefeated,bossProgress,activeSparringModifier,victoryTicketsGranted);
    }
    if(!sparringLine.empty()) full+="\n"+sparringLine;
    if(!lastVictoryXpText.empty()) full+="\n"+lastVictoryXpText;
    // The chef reaction closes the banner (boss roster depth,
    // 2026-12-09): the shop is liberated and serving again. The
    // Susano path above keeps its pinned Fifth Bowl banner; its
    // chef line is authored for the sparring rematch surface.
    full+="\n"+bossChefReactionLine(wonId);
    if(!pendingBountyNote.empty()) { full+="\n"+pendingBountyNote; pendingBountyNote.clear(); }
    { const unsigned banked=regionalParticipantMask&~presence&4095u;
      for(unsigned i=0;i<12;i++) if((banked&(1u<<i))!=0) full+="\n"+playerLabel(i)+" left before the win; victory rewards banked to their slot."; }
    { const std::string crew=crewMomentText(CrewMoment::Victory,companions.mask,sealCount(bossProgress)); if(!crew.empty()) full+="\n"+crew; }
    ambientText=full;
    ambientTextTicks=320;
    // Fourth Egg Syndrome: the march watched the chicken fall.
    if(marchWin) { finishEggMarch(0); ambientText=full+"\n"+ambientText; ambientTextTicks=std::max(320,bannerDwellTicks(ambientText,320,longerPrompts)); }
   }
   endEncounterHunger(presence|regionalParticipantMask); // every campaign boss win takes the hunger step (suite returned above)
   regional.reset();
   // D3 (area-access audit): a fight ends back in live exploration
   // with the walkers exactly where the fight started and the gate
   // cooldown frozen at whatever it was (normally 0: it never ticks
   // during a fight). Without a re-arm, the next exploration tick
   // travels a party standing in a freshly opened gate zone with zero
   // input (the Chalk Comb trigger fully covers the Common south gate,
   // so this was the default outcome there). Re-arm travel()'s own
   // 30-tick cooldown, the same disarm every other transition uses
   // (travel, restore, enter), so the party must still be standing in
   // the gate after the grace window to cross.
   world.gateCooldown=30;
   world.requireRelease();
   return;
  }
  // F4 (G-070): a present-but-disconnected slot is not living on its own
  // (same rule as fightOver and CampaignProgress::observe), and a wipe
  // needs an actual loss (D1: nobody down is a pause, not a wipe). This
  // tail runs after regional->step, so players[i].connected is fresh.
  const bool secondWindHolding=companions.stepSecondWind(regional->arena(),presence);
  const unsigned fightMask=companions.effectivePresence(presence);
  bool any=false,down=false,connectedAlive=false;
  for(unsigned i=0;i<12;i++) if((fightMask&(1u<<i))!=0) { any=true; down=down||regional->arena().players[i].health<=0; connectedAlive=connectedAlive||(regional->arena().players[i].health>0 && regional->arena().players[i].connected); }
  if(!secondWindHolding && any && down && !connectedAlive) {
   if(suite.active) { latchSuiteResult(false); regional.reset(); return; } // suite tail: latch the defeat; suppress the best-stage record and the gate re-arm
   // A wipe records the best stage reached, then resets to stage 1 for
   // the next attempt; no campaign progress is lost. The D3 re-arm
   // applies here too: the guard still holds its own gate, but another
   // walker may stand in a different, open gate, and the wipe tail
   // returns to the same live world with the same frozen cooldown.
   if(regional->id()==BossId::SusanoChicken) recordSusanoBestStage(regional->susanoStage());
   { auto& rec=bossProgress.bosses[static_cast<std::size_t>(regional->id())];
     rec.defeatCount=std::min(100000,rec.defeatCount+1);
     const int reached=regional->id()==BossId::SusanoChicken?regional->susanoStage():regional->bossPhase();
     if(reached>0) rec.bestPhase=std::max(rec.bestPhase,reached); }
   // A8: offer the two-press retry on the wipe return. The offer
   // names the wiped boss and lives only in this area, at this
   // trigger (see the exploring-branch checks). The guide carries
   // the retry line from the wipe tick: clear the stale fight-start
   // announcement, whose ticks decay only in the exploring branch
   // and would otherwise hide the guide for up to 240 ticks after
   // the wipe. No progress is lost, and the retry keeps that.
   regionalWipeRetry=regional->id();
   regionalWipeRetryArmed=false;
   regionalWipeRetryArea=world.area;
   endEncounterHunger(presence|regionalParticipantMask); // a wipe takes the hunger step too (suite returned above)
   regional.reset(); world.gateCooldown=30; world.requireRelease();
   ambientText=crewMomentText(CrewMoment::Wipe,companions.mask,progress.defeats);
   ambientTextTicks=ambientText.empty()?0:180;
  }
 }
 // Interactive boss cinematics: the QTE sequence runs while the entrance
 // (or transition) clock is frozen, so the cinematic always completes
 // inside the stage that triggered it. The entrance's SKIP ARRIVAL is
 // deferred, not lost: it sets entranceTicks to 239 and the entrance
 // ends on the first step after the QTE resolves.
 void stepCinematic(const std::array<Input,12>& in,unsigned presence) {
  if(cinematicDef==nullptr) return;
  cinematic.windowBonus=longerPrompts?30:0;
  cinematic.holdToMashEnabled=holdToMash;
  // M-1 (Grok G-025/G-026): a downed AND disconnected player is not a
  // playable target. They cannot respond and the outcome is moot (0 HP),
  // but presence-only targeting suspends the shared deadline on them
  // for the full 600-tick timeout and hands the group a non-lethal free
  // pass. Filter them from the mask the QTE sees. Living disconnected
  // players still suspend (the fairness promise); downed connected
  // players can still press buttons and still resolve. Health cannot
  // change during a cinematic (the arena is frozen), so the filter is
  // stable within a prompt except for connection flaps.
  unsigned effective=presence&4095u;
  for(unsigned i=0;i<12;i++) if((effective&(1u<<i)) && !in[i].connected && arena.players[i].health<=0) effective&=~(1u<<i);
  cinematic.step(in,effective);
 }
 // Presence observation for renders that advance no ticks (Grok
 // G-037 L-A7): the Java pause overlay stops Session::step entirely
 // (steps==0 at the JNI boundary; Session has no pause handling of
 // its own), so the per-tick L-A1 removal never runs while paused
 // and a leave-and-return or occupant swap entirely inside a pause
 // leaves a stale snapshot. Mirrors stepCinematic's M-1
 // effective-mask filter exactly, then performs ONLY the L-A1
 // removal via QteSequence::observePresence. No state transition, no
 // tick advancement. Called from native frame() when no step ran; a
 // presence change with no intervening render stays invisible until
 // the next render or resume (a JNI call from the Java
 // device-listener path would be needed for full coverage).
 void observeCinematicPresence(const std::array<Input,12>& in,unsigned presence) {
  if(cinematicDef==nullptr) return;
  unsigned effective=presence&4095u;
  for(unsigned i=0;i<12;i++) if((effective&(1u<<i)) && !in[i].connected && arena.players[i].health<=0) effective&=~(1u<<i);
  cinematic.observePresence(effective);
 }
 // The Fourth Egg outcome, applied exactly once when the opening fight
 // begins. Each present player resolves independently: success takes no
 // damage, failure takes 20 (substantial but never lethal: the tutorial
 // rule, floored at 1 HP). A player disconnected when the prompt ended
 // takes no damage (a disconnect is never punished). Called once; the
 // cinematic is consumed here.
 void applyFourthEggOutcome(unsigned presence) {
  if(cinematicDef==nullptr || std::string(cinematicDef->id)!="fourth_egg") return;
  if(cinematic.failed()) {
   camera.shake(20,0.3f); // the strike lands: a short camera shake (disabled under reduced motion)
   // D5: everDisconnected is sticky across the prompt (H-2), so a player
   // who dropped mid-prompt and reconnected before the window expired is
   // not charged for a failure the disconnect caused. The def is
   // single-prompt, so the flag covers the whole sequence (the black-hole
   // caller judges the same flag).
   for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && !cinematic.results[i].success && !cinematic.results[i].disconnected && !cinematic.everDisconnected[i]) {
    auto& p=arena.players[i]; p.health=std::max(1,p.health-20);
   }
  }
  cinematicDef=nullptr; cinematic.reset();
 }
 // Phase-transition cinematics (Cinematic M15/M16 + the cutscene beats,
 // Boss 2026-11-16): when the Golden Chicken's health hits zero in
 // phase 1 or 2, the Session starts the transition CUTSCENE first and
 // freezes the Arena until the ending QTE resolves, so the cutscene
 // always completes inside the phase that triggered it (the Fourth Egg
 // pattern, applied to transitions). The cutscene plays its
 // non-interactive beats (fall, summon/coat or sink/emerge) and then
 // the ending QTE begins (beginPhaseQte). Returns true when a cutscene
 // started. Retries replay the cinematics: the done flags reset on
 // fight start (rearmPhaseCinematics), never anywhere else.
 void rearmPhaseCinematics() { phoenixCinematicDone=false; poltriumphCinematicDone=false; }
 bool startPhaseCinematic(const std::array<Input,12>& in,unsigned presence) {
  if(cinematicDef!=nullptr) return false;
  // Projectile damage can start the transition inside Arena::step before
  // Session sees zero HP. Freeze that already-started transition as well.
  const bool transitioning=arena.boss.state==BossState::Transition;
  if(arena.targetHealth>0 && !transitioning) return false;
  if(arena.boss.state==BossState::Defeated) return false;
  // No living player, no cinematic: with the whole party down the
  // transition proceeds without beats or prompts and the defeat handoff
  // resolves on the next tick, instead of stalling ~3 s on a QTE with
  // no one to answer it. (Connected is not checked: the Arena's
  // per-player connected flag is only refreshed when the Arena steps,
  // so it is stale at trigger time. The QTE suspends on disconnect.)
  bool anyoneAlive=false;
  for(int i=0;i<12;i++) if((presence&(1u<<i))!=0 && arena.players[i].present && arena.players[i].health>0) anyoneAlive=true;
  if(!anyoneAlive) return false;
  const int completedPhase=transitioning?arena.boss.transitionTo-1:arena.boss.phase;
  // The fall renders from the live height when the cinematic starts
  // before the transition, from the stashed pre-transition height when
  // the Arena already began it (beginTransition zeroes the live height).
  const float fallFrom=transitioning?arena.boss.transitionStartHeight:arena.boss.height;
  if(completedPhase==1 && arena.finalPhase>=2 && !phoenixCinematicDone) {
   const auto* def=cinematicDefById("phoenix_awakening");
   if(def==nullptr) return false;
   phoenixCinematicDone=true; phaseCinematicTarget=-1;
   cinematicDef=def; transitionCutscene.begin(1,fallFrom,arena.boss.height,in);
   if(videoArmed && !suite.active) videoPending=1; // the video replaces the beats visually; the runner stays frozen at Fall until handoff or fallback. Suite fights never arm videos (S1): beats run, L2-skippable.
   return true;
  }
  if(completedPhase==2 && arena.finalPhase>=3 && !poltriumphCinematicDone) {
   const auto* def=cinematicDefById("poltriumph");
   if(def==nullptr) return false;
   // No runtime target and no rescuer: the P2 to P3 ending QTE is the
   // group black-hole mash (Boss 2026-11-16), so every present player
   // is prompted and the ricochet targeting is gone. The def pointer
   // stays poltriumph so the freeze branch, the camera timeline, and
   // the outcome routing are unchanged; beginPhaseQte runs the mash
   // prompts under it. The registry def keeps its Dodge+Confirm data
   // (the runner and the acceptance matrix still exercise it); the
   // Session simply no longer starts those prompts.
   poltriumphCinematicDone=true; phaseCinematicTarget=-1;
   cinematicDef=def; transitionCutscene.begin(2,fallFrom,arena.boss.height,in);
   if(videoArmed && !suite.active) videoPending=2; // the video replaces the beats visually; the runner stays frozen at Fall until handoff or fallback. Suite fights never arm videos (S1): beats run, L2-skippable.
   return true;
  }
  return false;
 }
 // Begin the ending QTE once the cutscene beats finish (or are skipped).
 // Phoenix keeps its registry prompts; Poltriumph runs the black-hole
 // mash prompts under the poltriumph def pointer (see
 // startPhaseCinematic). The rescue player is cleared for both: no
 // production path names a rescuer anymore.
 void beginPhaseQte() {
  if(cinematicDef==nullptr) return;
  cinematic.setRescuePlayer(-1);
  if(std::string(cinematicDef->id)=="poltriumph") {
   const auto& mash=blackHoleQteDef();
   cinematic.begin(mash.prompts,mash.promptCount,false); cinematic.stopOnMiss=true;
  } else {
   cinematic.begin(cinematicDef->prompts,cinematicDef->promptCount,false); cinematic.stopOnMiss=true;
  }
 }
 // Advance the cutscene beats one tick; when they finish, begin the
 // ending QTE in the same tick. The QTE itself steps from the next tick.
 // While a video is pending, only the skip scan runs; the beats stay
 // frozen at Fall (the trigger tick reaches here through the fight
 // branch, later ticks through the early return at the top of step()).
 void stepTransitionBeats(const std::array<Input,12>& in,unsigned presence) {
  if(videoPending!=0) { stepVideoPhase(in,presence); return; }
  if(transitionCutscene.step(in,presence)) beginPhaseQte();
 }
 // End the video phase: the single handoff site. Jumps the frozen
 // runner to the ending-QTE render state (preserving the begin()
 // captures), clears the pending video, and begins the ending QTE
 // through the existing beginPhaseQte(). Idempotent: with nothing
 // pending, does nothing, so a stale completion after a native skip
 // or a reset is a no-op. No input state is cleared here: the QTE's
 // 75-tick prelude + seeding neutralizes anything held or pressed
 // during the video (clearing would break the seeding argument).
 void endVideoPhase(bool skipped) {
  if(videoPending==0) return;
  videoPending=0;
  transitionCutscene.jumpToQte(skipped);
  beginPhaseQte();
 }
 // Report a video ending from Java (the videoEnded JNI calls this
 // under arenaMutex; host tests call it directly). The id must match
 // the pending video: stale, duplicate, and wrong-id reports are
 // no-ops. Reason 0 (completed) hands off to the QTE; reason 1
 // (error/missing asset) clears the pending video and nothing else,
 // so the beats run from Fall untouched (the fallback). Any other
 // reason is a no-op. Returns true when the report was accepted.
 bool reportVideoEnded(int videoId,int reason) {
  if(videoPending==0 || videoId!=videoPending) return false;
  if(reason==0) { endVideoPhase(false); return true; }
  if(reason==1) { videoPending=0; return true; }
  return false;
 }
 // Advance the video phase one tick: scan for a skip edge only. The
 // video consumes no sim ticks: this touches no durable field, no
 // RNG, no arena.ticks, no clock, no weather. A skip edge hands off
 // to the QTE with skipped=true.
 void stepVideoPhase(const std::array<Input,12>& in,unsigned presence) {
  if(videoPending==0) return;
  if(transitionCutscene.scanSkip(in,presence)) endVideoPhase(true);
 }
 // The phase-cinematic outcome, applied exactly once when the QTE finishes.
 // Success exempts that player from the transition ring (the ring-dodge
 // mask on the Golden Chicken): every present player is prompted, for
 // the Phoenix group prompts and for the Poltriumph group mash alike,
 // and a player with no fair failure dodges the ring. Anyone else
 // takes the ring damage normally: the ring is a party-wide hazard
 // and the QTE only gives the prompted players a way to avoid it.
 // The targeted branch below (ricochet target plus rescue
 // mitigation) is retained for the def's prompts only; the Session
 // starts the mash and names no target or rescuer, so it never runs
 // in production. A disconnected player takes no damage, as always.
 // Called once; the cinematic is consumed here.
 void applyPhaseCinematicOutcome(unsigned presence) {
  if(cinematicDef==nullptr) return;
  const std::string id(cinematicDef->id);
  if(id!="phoenix_awakening" && id!="poltriumph") return;
  unsigned mask=0;
  if(id=="phoenix_awakening") {
   // Group prompts: every present player resolves independently, and a
   // player must succeed every prompt to dodge the ring (everFairFailed
   // records fair failures across the whole sequence; results[] alone
   // only holds the last prompt). D3: a failure tainted by a disconnect
   // during that prompt does not cost the dodge (H-2); a later fair
   // failure still does.
   for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && !cinematic.everFairFailed[i]) mask|=1u<<i;
  } else if(id=="poltriumph") {
   if(cinematic.promptCount>=1 && cinematic.prompts[0].action==QteAction::Mash) {
    // Group mash (the P2 to P3 ending QTE since Boss 2026-11-16): every
    // present player resolves independently, the same rule as Phoenix:
    // a player with no fair failure dodges the ring. A
    // disconnect-tainted failure does not cost the dodge (D3/H-2).
    for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && !cinematic.everFairFailed[i]) mask|=1u<<i;
   } else {
    // Targeted prompt (the registry def's Dodge+Confirm prompts): only
    // the ricochet target can dodge the ring, either by succeeding the
    // Dodge prompt or by being rescued after failing it. D3: a
    // disconnect-tainted failure does not cost the dodge either.
    // Retained for the def's prompts; the Session starts the mash now.
    if(phaseCinematicTarget>=0 && (!cinematic.everFairFailed[static_cast<unsigned>(phaseCinematicTarget)] || cinematic.rescueSucceeded)) mask|=1u<<static_cast<unsigned>(phaseCinematicTarget);
   }
  }
  arena.boss.ringDodgeMask=mask;
  phaseCinematicTarget=-1;
  cinematicDef=nullptr; cinematic.reset(); transitionCutscene.reset(); videoPending=0;
 }
 // Regional entrance cinematics (Cinematic M17): when a regional fight
 // starts, the boss's intro QTE runs first and the encounter is frozen
 // until it resolves (the Fourth Egg pattern, applied to regional
 // fights). Returns true when a cinematic started.
 bool startRegionalIntro(unsigned /*presence*/) {
  if(!regional.has_value()) return false;
  if(cinematicDef!=nullptr) return false;
  if(regionalCinematicDoneThisFight) return false;
  const auto* def=regionalIntroDef(regional->id());
  if(def==nullptr) return false;
  regionalCinematicDoneThisFight=true;
  cinematicDef=def; cinematic.begin(def->prompts,def->promptCount,false);
  return true;
 }
 // The regional-intro outcome, applied exactly once when the QTE
 // finishes. Each present player resolves independently: success takes no
 // damage, failure takes 20 (substantial but never lethal, the tutorial
 // rule, floored at 1 HP). A player disconnected when the prompt ended
 // takes no damage (a disconnect is never punished). Called once; the
 // cinematic is consumed here.
 void applyRegionalIntroOutcome(unsigned presence) {
  if(cinematicDef==nullptr || !regional.has_value()) return;
  if(std::string(cinematicDef->trigger)!="regional_entrance") return;
  if(cinematic.failed()) {
   camera.shake(20,0.3f); // the strike lands: a short camera shake (disabled under reduced motion)
   // D5: everDisconnected is sticky across the prompt (H-2), as in the
   // Fourth Egg caller above; the regional intro defs are single-prompt.
   for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && !cinematic.results[i].success && !cinematic.results[i].disconnected && !cinematic.everDisconnected[i]) {
    auto& p=regional->arena().players[i]; p.health=std::max(1,p.health-20);
   }
  }
  cinematicDef=nullptr; cinematic.reset();
 }
 // The last ambient dialogue shown (Stuggle Brother, Turtle Boy, or an NPC),
 // for the renderer. Cleared when the player leaves the area or the text
 // expires; never a quest or a modal.
 GenoScene genoScene{};
 // The Market front after a chicken loss (market_front.h). marketFrontOnDefeat is set by the app
 // each frame; host tests that pin the older direct-to-hall placement leave it off.
 MarketFront marketFront{};
 bool marketFrontOnDefeat{};
 // The domain show (Boss 2026-11-16, R2): the vision Geno, Tenka Manmen
 // no Hasha · Ajitama Musō no Shinsen, shows on the first opening
 // victory. Transient like the lesson; domainShowGranted records
 // whether THIS run granted the unlock, so the closing line announces
 // the grant only when it landed.
 DomainShowScene domainShowScene{};
 bool domainShowGranted{};
 std::array<bool,12> antidoteHeld{};
 std::string ambientText{};
 // Phase E2 banner discipline: paging + priority state, transient,
 // never saved. ambientPageSource detects a new banner (page resets
 // to 0); the pending slot holds one lower-priority banner until the
 // live one expires; voiceHold decouples TTS completion from dwell.
 int ambientPage{};
 std::string ambientPageSource;
 // Where the last routed Confirm press stood (transient, never saved):
 // a long banner a press posted at a plaque, WooBox, resident or pet
 // pages on Confirm at that same thing, and yields to any other.
 AreaId ambientPressArea{AreaId::Count};
 float ambientPressX{},ambientPressZ{};
 // Read on where you pressed: who made the last world press, the banner
 // that press posted, and the text before it (captured one step later,
 // after the press branch ran). Transient, never saved.
 int ambientPressBy{-1};
 bool ambientPressCapture{};
 std::string ambientPressPrior,ambientPressBanner;
 std::array<bool,12> ambientConfirmHeld{};
 std::string pendingBannerText;
 int pendingBannerTicks{};
 BannerPriority pendingBannerPriority{BannerPriority::Low};
 std::string voiceHoldText;
 long long voiceHoldUntilTick{};
 std::string npcDialogueBanner;
 std::string npcDialogueSpeech;
 bool npcDialoguePending{};
 // Crazy NPC monologue (Boss 2026-12-14): Professor Anselm Crowe's
 // paged rant state. Transient, never saved; see
 // gameplay/crazy_npc_monologue.h.
 CrazyNpcMonologue crazyNpc{};
 // Egg preacher monologue (Boss 2026-12-17): Brother Amos Tally's
 // paged sermon state. Transient, never saved; see
 // gameplay/egg_preacher_monologue.h.
 EggPreacherMonologue eggPreacher{};
 // False flag monologue (Boss 2026-12-17): Silas Vane's paged
 // accusation state. Transient, never saved; see
 // gameplay/false_flag_monologue.h.
 FalseFlagMonologue falseFlag{};
 // Visionary monologue (Boss 2026-12-17): Vera Lumen's paged
 // praise state. Transient, never saved; see
 // gameplay/visionary_monologue.h.
 VisionaryMonologue visionary{};
 // Four chickens monologue (Boss 2026-12-17): Marty Vale's paged
 // celebration state. Transient, never saved; see
 // gameplay/four_chickens_monologue.h.
 FourChickensMonologue fourChickens{};
 // Eight chickens monologue (Boss 2026-12-17): Walter Pruitt's
 // paged reckoning state. Transient, never saved; see
 // gameplay/eight_chickens_monologue.h.
 EightChickensMonologue eightChickens{};
 // Four lives monologue (Boss 2026-12-17): Odell Fenn's paged
 // tally state. Transient, never saved; see
 // gameplay/four_lives_monologue.h.
 FourLivesMonologue fourLives{};
 // Ajitama or death monologue (Boss 2026-12-17): Marisol Vega's
 // paged declaration state. Transient, never saved; see
 // gameplay/ajitama_or_death_monologue.h.
 AjitamaOrDeathMonologue ajitamaOrDeath{};
 // Called by interaction handlers after they publish a character's line.
 void markNpcDialogue(std::string line) {
  npcDialogueBanner=ambientText;
  npcDialogueSpeech=std::move(line);
  npcDialoguePending=!npcDialogueSpeech.empty();
 }
 void clearNpcDialogueOnFightStart() {
  npcDialogueBanner.clear();
  npcDialogueSpeech.clear();
  npcDialoguePending=false;
  chats.close();
  crazyNpc.dismiss(); crazyNpc.dodgeHeld=false;
  eggPreacher.dismiss(); eggPreacher.dodgeHeld=false;
  falseFlag.dismiss(); falseFlag.dodgeHeld=false;
  visionary.dismiss(); visionary.dodgeHeld=false;
  fourChickens.dismiss(); fourChickens.dodgeHeld=false;
  eightChickens.dismiss(); eightChickens.dodgeHeld=false;
  fourLives.dismiss(); fourLives.dodgeHeld=false;
  ajitamaOrDeath.dismiss(); ajitamaOrDeath.dodgeHeld=false;
 }
 int ambientTextTicks{};
 // XP pop-up (Boss 2026-12-13): transient celebratory card queue,
 // tick-animated, never saved or snapshotted. sessionTick is the
 // deterministic clock its animation reads; it advances once per
 // Session::step and touches no gameplay state.
 XpPopupQueue xpPopups{};
 long long sessionTick{};
 // Post-boss XP feedback (Boss 2026-12-08): the text awardVictoryXp
 // derived for the most recent boss victory (XP gained, level-ups,
 // unlocks). Transient, never saved. The regional banner appends it;
 // the Susano and opening paths ride ambientText directly.
 std::string lastVictoryXpText{};
 std::string pendingBountyNote{}; // daily 508 bounty grant, appended to the victory banner so it is never silent
 // The Perfect Pressure cooking-engineering challenge modal: opened when
 // the q7 engineers quest choice is made. It gates the Pressure Extraction
 // technique and Forged Iron Bowl rewards (the Boiler Tare narrative
 // reward is granted by the dialogue choice itself). Dodge does not close
 // it; the player completes the challenge to earn the rewards.
 PressureChallenge challenge{};
 // Set when the q7 choice is made and the challenge is opened. Cleared on
 // success. If the player closes the challenge without succeeding (only
 // possible if the modal is dismissed another way), the challenge reopens
 // on the next counter visit.
 bool pressureChallengePending{};
 // Set when the player closes a pending challenge with dodge while still
 // at the counter, so it does not reopen on the very next frame. Cleared
 // when the player leaves the counter; returning to the counter reopens it.
 bool pressureChallengeClosedAtCounter{};
 // C9-1: set by a retreat, cleared when no Collect is held in
 // exploration. While set, Collect in the Market does not open the
 // counter, so a held Collect cannot retreat and open the counter
 // on one press. Transient, never saved.
 bool retreatNeedsCollectRelease{};
 // MAKE WORCESTER PLAYABLE Phase 1: the cooking modal, opened from the
 // counter's Cook action. The modal consumes the frame like the Bowl
 // Builder and the pressure challenge; its persistent state is the
 // RTCOOK record (see grantCookingRewards).
 Cooking cooking{};
 Customer customer{}; // Phase 3: Mabel, the morning regular (RTCUST 1)
 bool servingRegular{}; // the open cooking modal serves today's counter regular, not Mabel (set at Cook)
 int lastCookedBroth{-1}, lastCookedTare{-1}; // Phase 3: snapshot of the last finished bowl, taken on Completed before grantCookingRewards clears it; the serve path reads it
 void applyBuilds() { for(unsigned i=0;i<12;i++) { arena.build[i]=computePlayerBuild(levels[i],loadouts[i],&mastery[i]); applyGearToBuild(arena.build[i],gear.wears(i)); } }
 // Drain the arena's accumulated mastery XP grants into this Session's
 // mastery state, then re-apply builds if any tier changed (a tier-up
 // changes combat modifiers immediately).
 void drainMasteryXp() {
  bool tierUp=false;
  for(unsigned p=0;p<12;p++) for(int t=0;t<13;t++) {
   const int xp=arena.masteryXp[static_cast<std::size_t>(p)][static_cast<std::size_t>(t)];
   if(xp>0 && !companions.isCompanion(static_cast<int>(p)) && grantMasteryXp(mastery[p],t,xp)) { tierUp=true; announceMasteryTierUp(p,t); }
   arena.masteryXp[static_cast<std::size_t>(p)][static_cast<std::size_t>(t)]=0;
  }
  if(tierUp) applyBuilds();
 }
 // The single XP entry point: every XP grant in the game flows through
 // here (boss wins, Technocopia quest grants). Loops the present players,
 // banks XP via addXp, grants level-up rewards on any level-up, and
 // re-applies builds once. `isRepeat` halves the amount (integer-halved,
 // minimum 1) for a repeat boss win. Amounts of 0 or less are a no-op.
 // The amount an XP grant actually banks per present player after the
 // Bonus XP shop buff and the repeat-win halving, mirroring addXp.
 // Single derivation so the post-boss banner states the same number
 // the grant banks.
 int effectiveXpGrant(int amount,bool isRepeat) const {
  if(amount<=0) return 0;
  if(activeShopBuff==ShopBuffKind::BonusXp && activeShopBuffTicks>0) amount=(amount*120+99)/100;
  return isRepeat?std::max(1,amount/2):amount;
 }
 void awardXp(unsigned presence,int amount,bool isRepeat,const char* source="") {
  if(amount<=0) return;
  const int effective=effectiveXpGrant(amount,isRepeat);
  if(activeShopBuff==ShopBuffKind::BonusXp && activeShopBuffTicks>0) amount=(amount*120+99)/100;
  XpPopup popup;
  popup.amount=effective;
  popup.source=source?source:"";
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) {
   if(!popup.recipients.empty()) popup.recipients+=", ";
   popup.recipients+=playerLabel(i);
   auto& c=levels[i];
   const int beforeLevel=c.level;
   const unsigned beforeBowls=loadouts[i].ownedBowls;
   const unsigned beforeIngredients=loadouts[i].ownedIngredients;
   const unsigned beforeTechniques=loadouts[i].ownedTechniques;
   if(addXp(c,amount,isRepeat)) {
    grantLevelRewards(i,c.level);
    popup.levelUps.push_back({playerLabel(i),beforeLevel,c.level});
    // What changed, code-verified only: newly granted unlocks by
    // name and a crossed level title, derived from the real grant.
    std::string unlocked;
    const auto note=[&](const std::string& name){ if(!unlocked.empty()) unlocked+=", "; unlocked+=name; };
    for(std::size_t t=0;t<kTechniques.size();t++) if((loadouts[i].ownedTechniques&(1u<<t))!=0 && (beforeTechniques&(1u<<t))==0) note(kTechniques[t].name);
    if(loadouts[i].ownedIngredients!=beforeIngredients) note("new ingredients in the Bowl Builder");
    if(loadouts[i].ownedBowls!=beforeBowls) note("a new bowl in the Bowl Builder");
    if(!unlocked.empty()) { if(!popup.detail.empty()) popup.detail+="\n"; popup.detail+=playerLabel(i)+" unlocked: "+unlocked+"."; }
    if(std::string(levelTitle(c.level))!=levelTitle(beforeLevel)) { if(!popup.detail.empty()) popup.detail+="\n"; popup.detail+=playerLabel(i)+" new title: "+levelTitle(c.level)+"."; }
   }
  }
  applyBuilds();
  if(presence&4095u) progress.changed(); // XP awards must reach the Android autosave trigger.
  if(presence&4095u) xpPopups.enqueue(std::move(popup),sessionTick);
 }
 // The live XP/level-up pop-up marker block for the text surfaces,
 // empty when no card is showing. Display-only.
 std::string xpPopupText() {
  // Phase E2: no pop-up card stacked on a live banner; the queue
  // defers in step() so the award shows after the banner clears.
  if(xpPopupSuppressed(!ambientText.empty() && ambientTextTicks>0)) return "";
  return xpPopupBlock(xpPopups,sessionTick);
 }
 void dismissXpPopups() { xpPopups.clear(); }
 // A boss win grants 100 XP to each present player; a repeat win against
 // the SAME boss grants half. Repeat is per boss, from the boss record:
 // beating a new boss for the first time always grants the full 100,
 // even after other bosses were beaten. (Before this change the rule was
 // per player: any prior boss win halved every later first win, so a
 // first win against a new boss paid 50.) bossWins now counts distinct
 // first-time boss wins and repeatWins counts repeat wins; both are
 // counters only, the repeat decision comes from the boss record.
 // The first-time win also grants the Reinforced Street Bowl. Called
 // exactly once per victory.
 void awardVictoryXp(unsigned presence,bool repeat,BossId id=BossId::Count,bool isOpening=false) {
  // Post-boss XP feedback (Boss 2026-12-08): snapshot each present
  // player's level and owned-unlock masks before the grant so the
  // banner can state exactly what the victory gave: XP banked, any
  // level-up with its attribute point, and every newly unlocked
  // bowl, ingredient, and technique by name. Derived from the real
  // grant, never restated numbers.
  struct Before { int level; unsigned bowls,ingredients,techniques; };
  std::array<Before,12> before{};
  for(unsigned i=0;i<12;i++) before[i]={levels[i].level,loadouts[i].ownedBowls,loadouts[i].ownedIngredients,loadouts[i].ownedTechniques};
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) {
   auto& c=levels[i];
   if(repeat) c.repeatWins=std::min(100000,c.repeatWins+1);
   else { c.bossWins=std::min(100000,c.bossWins+1); grantBowl(loadouts[i],"reinforced_street"); }
  }
  const int xp=progressionV2Enabled?bossVictoryXp(id,kaedama.tier,isOpening):100;
  awardXp(presence,xp,repeat,repeat?"Boss victory (repeat win)":"Boss victory");
  const int gained=effectiveXpGrant(xp,repeat);
  std::string text="Victory: +"+std::to_string(gained)+" XP each";
  if(repeat) text+=" (repeat win, half XP)";
  text+=".";
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) {
   const auto& c=levels[i];
   std::string line;
   if(c.level>before[i].level) {
    const int points=c.level-before[i].level;
    // Playability (2026-12-18): the seven-attribute legend rode every
    // level-up, the longest line on each victory banner, ten-plus times
    // a run. It teaches what a point buys, so it shows until the player
    // has spent one; after that the Bowl Builder's Attributes rows carry
    // the same effects and the banner names only the points.
    int spent=0; for(const int a:c.attributes) spent+=std::max(0,a);
    line=playerLabel(i)+" reached level "+std::to_string(c.level)+" (+"+std::to_string(points)+" attribute point"+(points==1?"":"s")+" to spend in the Bowl Builder"+(spent==0?": Vitality +4 HP, Strength +2% egg damage, Agility +2% walk speed, Technique +2% charge, Endurance -2% stun, Precision +2% egg speed, Culinary Mastery +2% synergy).":").");
    // Midgame depth 2: level titles (levels.h) had no production
    // consumer; name the new title when this level-up crosses a
    // threshold (5/10/15/20/30/40/50), never otherwise.
    if(std::string(levelTitle(c.level))!=levelTitle(before[i].level))
     line+=" New title: "+std::string(levelTitle(c.level))+".";
   } else if(c.level<kMaxLevel) {
    line=playerLabel(i)+": level "+std::to_string(c.level)+", "+std::to_string(c.xp)+"/"+std::to_string(xpForLevel(c.level))+" XP to level "+std::to_string(c.level+1)+".";
   } else {
    line=playerLabel(i)+": level "+std::to_string(c.level)+" (max).";
   }
   std::string unlocks;
   const auto addUnlock=[&](const char* name){ if(!unlocks.empty()) unlocks+=", "; unlocks+=name; };
   for(std::size_t b=0;b<kBowls.size();b++) if((loadouts[i].ownedBowls&(1u<<b))!=0 && (before[i].bowls&(1u<<b))==0) addUnlock(kBowls[b].name);
   for(std::size_t g=0;g<kIngredients.size();g++) if((loadouts[i].ownedIngredients&(1u<<g))!=0 && (before[i].ingredients&(1u<<g))==0) addUnlock(kIngredients[g].name);
   for(std::size_t t=0;t<kTechniques.size();t++) if((loadouts[i].ownedTechniques&(1u<<t))!=0 && (before[i].techniques&(1u<<t))==0) addUnlock(kTechniques[t].name);
   if(!unlocks.empty()) line+=" Unlocked: "+unlocks+".";
   text+="\n"+line;
  }
  lastVictoryXpText=text;
  // Ride the ambient banner when one is already up (the Susano
  // FIFTH BOWL line keeps its text and 240 ticks); otherwise put the
  // XP text up for the regional banner's 320 ticks. The regional
  // path overwrites ambientText with its full banner and appends
  // lastVictoryXpText there, so nothing is lost either way.
  if(!ambientText.empty() && ambientTextTicks>0) ambientText+="\n"+text;
  else { ambientText=text; ambientTextTicks=320; }
 }
 // Level-up rewards: every technique whose minLevel the player has reached
 // is learned (the "Learned from a chef" set plus the level-gated ones), and
 // reaching level 20 grants the Advanced culinary challenge set (Double Soup
 // ingredient and Master Chef Bowl). Noodle ingredients are learned by level
 // (Thin Alkaline 10, Thick Wavy 15, High-Hydration 20, Firm 25), and so
 // are four of the five broth foundations (Paitan 10, Tonkotsu 15, Chicken
 // 20, Vegetable 25); Chintan is the cooking lesson at the counter, not a
 // level grant. Grants are idempotent (owned bitmasks), so re-granting on a
 // later victory is a no-op.
 void grantLevelRewards(unsigned player,int level) {
  auto& l=loadouts[player];
  for(const auto& t:kTechniques) if(level>=t.minLevel) grantTechnique(l,t.id);
  if(level>=10) { grantIngredient(l,"thin_alkaline_noodles"); grantIngredient(l,"paitan_broth"); }
  if(level>=15) { grantIngredient(l,"thick_wavy_noodles"); grantIngredient(l,"tonkotsu_broth"); }
  if(level>=20) { grantIngredient(l,"double_soup"); grantBowl(l,"master_chef"); grantIngredient(l,"high_hydration_noodles"); grantIngredient(l,"chicken_broth"); }
  if(level>=25) { grantIngredient(l,"firm_low_hydration_noodles"); grantIngredient(l,"vegetable_broth"); }
 }
 // Restore helpers for the RTLEVEL / RTLOADOUT / RTMASTERY records. Loadouts
 // validate against the current levels, so restore levels before loadouts.
 // Mastery is independent of levels/loadouts; an older save without mastery
 // keeps the all-Apprentice default. When profile-governed (Phase E), the
 // whole legacy sequence is inert: the begin calls preserve the derived
 // slot state and the restores accept-and-ignore, so slots derive only
 // from profiles. A profile restore clears the bindings (below).
 void beginLevelRestore() { if(profileGoverned()) return; levels={}; legacyWritesSuppressed=false; legacyRestoreVersion=0; }
 void beginLoadoutRestore() { if(profileGoverned()) return; loadouts={startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout()}; }
 void beginMasteryRestore() { if(profileGoverned()) return; mastery={}; }
 void beginProfileRestore() { storeReset(profileStore); slotBindings=SlotBindings{}; hostSlot=0; hostProfileId=kInvalidProfileId; }
 // Legacy record version reader (expansion Phase H): the integer
 // after "MAGIC " on the first line (RTLEVEL/RTLOADOUT carry
 // "MAGIC VERSION HASH", RTMASTERY carries "MAGIC VERSION"). 0 on
 // any parse failure. Callers check the version only AFTER a
 // successful load, so a corrupt record never reaches this check.
 static int legacyRecordVersion(const std::string& text,const std::string& magic) {
  const std::string prefix=magic+' ';
  if(text.rfind(prefix,0)!=0) return 0;
  std::size_t i=prefix.size(); int v=0; bool any=false;
  while(i<text.size() && text[i]>='0' && text[i]<='9') { v=v*10+(text[i]-'0'); ++i; any=true; if(v>99) return 0; }
  return any?v:0;
 }
 // Track the legacy restore version for this epoch (expansion Phase
 // H, D13). The first record adopts its version; a later record with
 // a different version is rejected (return false) and latches
 // suppression, so a mixed-version save can never clobber valid
 // records with fallback defaults.
 bool noteLegacyRestoreVersion(int version) {
  if(version<=0) { legacyWritesSuppressed=true; return false; }
  if(legacyRestoreVersion==0) { legacyRestoreVersion=version; return true; }
  if(legacyRestoreVersion==version) return true;
  legacyWritesSuppressed=true; return false;
 }
 // Living Worcester / boss restores. Each follows the begin*/restore*
 // pattern: the begin resets to defaults, the restore is transactional
 // (a rejected record keeps the defaults, never partial state).
 void beginClockRestore() { clock=WorldClock{}; }
 bool restoreClock(const std::string& text) { WorldClock c; if(!loadWorldClock(text,c)) return false; clock=c; return true; }
 void beginStuggleRestore() { stuggle=StuggleBrother{}; }
 bool restoreStuggle(const std::string& text) { StuggleBrother b; if(!loadStuggle(text,b)) return false; stuggle=b; return true; }
 void beginTurtleRestore() { turtle=TurtleBoy{}; }
 bool restoreTurtle(const std::string& text) { TurtleBoy t; if(!loadTurtleBoy(text,t)) return false; turtle=t; return true; }
 void beginMissRamenRestore() { missRamen=MissRamenExterior{}; }
 bool restoreMissRamen(const std::string& text) { MissRamenExterior m; if(!loadMissRamenExterior(text,m)) return false; missRamen=m; return true; }
 void beginMissInteriorRestore() { missInterior=MissRamenInterior{}; }
 bool restoreMissInterior(const std::string& text) { MissRamenInterior m; if(!loadMissRamenInterior(text,m)) return false; missInterior=m; return true; }
 void beginTotalityWallRestore() { totalityWall=TotalityWall{}; }
 bool restoreTotalityWall(const std::string& text) { TotalityWall m; if(!loadTotalityWall(text,m)) return false; totalityWall=m; return true; }
 void beginWorcesterCommonRestore() { worcesterCommon=WorcesterCommon{}; }
 bool restoreWorcesterCommon(const std::string& text) { WorcesterCommon m; if(!loadWorcesterCommon(text,m)) return false; worcesterCommon=m; return true; }
 void beginUnionStationRestore() { unionStation=UnionStation{}; }
 bool restoreUnionStation(const std::string& text) { UnionStation m; if(!loadUnionStation(text,m)) return false; unionStation=m; return true; }
 void beginMechanicsHallRestore() { mechanicsHall=MechanicsHall{}; }
 bool restoreMechanicsHall(const std::string& text) { MechanicsHall m; if(!loadMechanicsHall(text,m)) return false; mechanicsHall=m; return true; }
 void beginBlackstoneCanalRestore() { blackstoneCanal=BlackstoneCanal{}; }
 bool restoreBlackstoneCanal(const std::string& text) { BlackstoneCanal c; if(!loadBlackstoneCanal(text,c)) return false; blackstoneCanal=c; return true; }
 void beginBancroftTowerRestore() { bancroftTower=BancroftTower{}; }
 bool restoreBancroftTower(const std::string& text) { BancroftTower m; if(!loadBancroftTower(text,m)) return false; bancroftTower=m; return true; }
 void beginGreenHillParkRestore() { greenHillPark=GreenHillPark{}; }
 bool restoreGreenHillPark(const std::string& text) { GreenHillPark m; if(!loadGreenHillPark(text,m)) return false; greenHillPark=m; return true; }
 void beginAntiquarianSocietyRestore() { antiquarianSociety=AntiquarianSociety{}; }
 bool restoreAntiquarianSociety(const std::string& text) { AntiquarianSociety m; if(!loadAntiquarianSociety(text,m)) return false; antiquarianSociety=m; return true; }
 void beginHistoricalEasterEggsRestore() { easterEggs=HistoricalEasterEggs{}; }
 bool restoreHistoricalEasterEggs(const std::string& text) { HistoricalEasterEggs m; if(!loadHistoricalEasterEggs(text,m)) return false; easterEggs=m; return true; }
 void beginHistoricalMapRestore() { historicalMap=HistoricalMap{}; }
 bool restoreHistoricalMap(const std::string& text) { HistoricalMap m; if(!loadHistoricalMap(text,m)) return false; historicalMap=m; return true; }
 // Historical map (Historical Worcester M15): discovery is derived from
 // the landmark sequences and the field guide, polled once per
 // exploration frame. Polling (not event hooks) also self-heals saves
 // made before RTHISTMAP existed: restoring the landmarks and the eggs
 // without a map record fills the map back in on the first frame.
 void syncHistoricalMap() {
  for(int i=0;i<kHistoricalEasterEggCount;i++) if(easterEggs.found[static_cast<std::size_t>(i)]) historicalMap.discover(kHistoricalEasterEggs[static_cast<std::size_t>(i)].eggId);
  if(missRamen.sequenceComplete) historicalMap.discover("miss_ramen");
  if(bettysExterior.sequenceComplete) historicalMap.discover("bettys");
  if(totalityWall.sequenceComplete) historicalMap.discover("totality");
  if(worcesterCommon.sequenceComplete) historicalMap.discover("worcester_common");
  if(unionStation.sequenceComplete) historicalMap.discover("union_station");
  if(mechanicsHall.sequenceComplete) historicalMap.discover("mechanics_hall");
  if(blackstoneCanal.sequenceComplete) historicalMap.discover("blackstone_canal");
  if(bancroftTower.sequenceComplete) historicalMap.discover("bancroft_tower");
  if(greenHillPark.sequenceComplete) historicalMap.discover("green_hill_park");
  if(antiquarianSociety.sequenceComplete) historicalMap.discover("antiquarian");
 }
 void beginBettysExteriorRestore() { bettysExterior=HurricaneBettysExterior{}; }
 bool restoreBettysExterior(const std::string& text) { HurricaneBettysExterior m; if(!loadHurricaneBettysExterior(text,m)) return false; bettysExterior=m; return true; }
 void beginBettysInteriorRestore() { bettysInterior=HurricaneBettysInterior{}; }
 bool restoreBettysInterior(const std::string& text) { HurricaneBettysInterior m; if(!loadHurricaneBettysInterior(text,m)) return false; bettysInterior=m; return true; }
 void beginSouthbridgeNpcsRestore() { southbridgeNpcs=SouthbridgeNpcs{}; }
 bool restoreSouthbridgeNpcs(const std::string& text) { SouthbridgeNpcs m; if(!loadSouthbridgeNpcs(text,m)) return false; southbridgeNpcs=m; return true; }
 void beginHistoricalNpcsRestore() { historicalNpcs=HistoricalNpcs{}; }
 // The gear record (RTGEAR 1) changes builds, so both re-apply them.
 void beginGearRestore() { gear=GearState{}; gearTest=GearTest{}; applyBuilds(); }
 bool restoreGear(const std::string& text) { GearState g; if(!loadGear(text,g)) return false; gear=g; applyBuilds(); return true; }
 bool restoreHistoricalNpcs(const std::string& text) { HistoricalNpcs m; if(!loadHistoricalNpcs(text,m)) return false; historicalNpcs=m; return true; }
 void beginConvergenceRestore() { convergence=Convergence{}; }
 bool restoreConvergence(const std::string& text) { Convergence c; if(!loadConvergence(text,c)) return false; convergence=c; return true; }
 void beginBrothWalkersRestore() { brothWalkers=BrothWalkers{}; }
 bool restoreBrothWalkers(const std::string& text) { BrothWalkers b; if(!loadBrothWalkers(text,b)) return false; brothWalkers=b; return true; }
 void beginNpcRestore() { npcs=NpcRoster{}; }
 bool restoreNpcs(const std::string& text) { NpcRoster r; if(!loadNpcRoster(text,r)) return false; npcs=r; return true; }
 void beginNpcMemoryRestore() { npcMemory=NpcMemoryStore{}; }
 bool restoreNpcMemory(const std::string& text) { NpcMemoryStore m; if(!loadNpcMemory(text,m)) return false; npcMemory=m; return true; }
 // --- NPC memory helpers (The People Remember) ---
 NpcDialogueSnapshot memorySnapshot() const {
  NpcDialogueSnapshot s; s.goldenVictory=progress.openingVictory; s.ownerEvidence=npcs.ownerExploitationEstablished(); s.ramenExeStage=technocopia.ramenExeStage; s.coupleMidConversation=winter.modalActive(); return s;
 }
 static MemorySubject memorySubjectForNpc(NpcId id) {
  switch(id) {
   case NpcId::KindEmployee: return MemorySubject::Mara;
   case NpcId::UnfriendlyChef: return MemorySubject::Okafor;
   case NpcId::TiredEmployee: return MemorySubject::Dev;
   case NpcId::StubbornRegular: return MemorySubject::Abernathy;
   case NpcId::ExploitativeOwner: return MemorySubject::Vance;
   case NpcId::RecipeBroker: return MemorySubject::Silas;
   case NpcId::EstablishedCouple: return MemorySubject::AnaBen;
   case NpcId::ConditionalFriend: return MemorySubject::Priya;
   default: return MemorySubject::Count;
  }
 }
 void acknowledgeMemoryLine(MemorySubject subject,const NpcDialogueLine& line) {
  if(line.factUsed!=NpcFact::None) acknowledgeFact(npcMemory,subject,line.factUsed);
  if(line.variantToNote!=0) noteMemoryVariant(npcMemory,subject,line.variantToNote);
 }
 // Talking to a roster NPC: per-player introduction, party-wide MetBefore,
 // and the first gameplay evidence path (Dev looks exhausted, so talking to
 // him records what the player saw about Vance). When the full three-fact
 // chain is established, the supplementary ExposedDeception fact is set.
 void recordNpcTalkMemory(NpcId near,int player) {
  const auto subject=memorySubjectForNpc(near);
  recordFact(npcMemory,subject,NpcFact::Introduced,NpcKnowledgeSource::Direct,player,clock.day);
  recordFact(npcMemory,subject,NpcFact::MetBefore,NpcKnowledgeSource::Direct,-1,clock.day);
  // RecognizedMural (Historical Worcester M16): the player has examined
  // the Totality wall, so talking to a roster NPC about it means the
  // NPC recognizes the mural. Direct source: the player told them.
  if(totalityWall.sequenceComplete) recordFact(npcMemory,subject,NpcFact::RecognizedMural,NpcKnowledgeSource::Direct,player,clock.day);
  if(near==NpcId::TiredEmployee) npcs.recordEvent(NpcId::ExploitativeOwner,NpcEvent::SawExhaustion);
  if(npcs.ownerExploitationEstablished() && !knowsFact(npcMemory,MemorySubject::Vance,NpcFact::ExposedDeception))
   recordFact(npcMemory,MemorySubject::Vance,NpcFact::ExposedDeception,NpcKnowledgeSource::Quest,player,clock.day);
  // Feel Alive D2: the player tells Dev about the confrontation. Once
  // Vance's deflection has been heard (his ExposedDeception line
  // acknowledged), talking to Dev records the exposure for Dev too, so
  // the aftermath line can fire through the standard acknowledge
  // protocol. Quest source: the fact's provenance is the evidence
  // chain, the same as Vance's record. Recording is idempotent and
  // never touches the acknowledged bit.
  if(near==NpcId::TiredEmployee && acknowledgedFact(npcMemory,MemorySubject::Vance,NpcFact::ExposedDeception))
   recordFact(npcMemory,MemorySubject::Dev,NpcFact::ExposedDeception,NpcKnowledgeSource::Quest,player,clock.day);
 }
 // Ajitama lore (Boss 2026-12-08): after the Golden Chicken loss
 // (the existing post-loss record, progress.defeats), covered NPCs
 // carry the event under their own name for it, shifting a little
 // as seals fall. Appended to their normal talk line; guidance
 // overrides (June/Geno recovery) stay clean.
 // Named NPC conditions (depth pass 2): the rain/night coda for a
 // talk line, derived from live weather and clock. See
 // gameplay/npc_conditions.h.
 NpcCondition npcCondition() const { return npcConditionNow(weather.rainFelt(),clock.hour()); }
 // Every third rotating talk in a district carries one Worcester aside
 // (worcester_remarks.h). Authored one-shots (liberation, recognition,
 // settled, quest overrides, guidance) never call this.
 std::string withWorcesterRemark(std::string text,AreaId area) {
  if(const char* remark=worcesterRemarks.onTalk(area)) { text+="\n"; text+=remark; }
  return text;
 }
 std::string withAjitamaLore(std::string text,AjitamaSpeakerKind kind,int key) const {
  const std::string lore=ajitamaLoreLine(kind,key,progress.defeats>0,sealCount(bossProgress),bossProgress.susanoDefeated);
  if(!lore.empty()) { text+="\n"; text+=lore; }
  return text;
 }
 // Talking to a Southbridge local: Rosa's account wires the former-
 // employee evidence fact, Tomas's lunch-break deflection wires the
 // schedule evidence fact, and the same three-fact chain check runs, so
 // the exploitation chain can complete in live play for the first time.
 // The locals themselves are not memory subjects; the Vance
 // ExposedDeception fact is the memory-visible outcome.
 void recordSouthbridgeTalkMemory(SouthbridgeNpcId id,int player) {
  if(id==SouthbridgeNpcId::RosaFormer) npcs.recordEvent(NpcId::ExploitativeOwner,NpcEvent::HeardFormerEmployee);
  if(id==SouthbridgeNpcId::TomasLineCook) npcs.recordEvent(NpcId::ExploitativeOwner,NpcEvent::HeardScheduling);
  if(npcs.ownerExploitationEstablished() && !knowsFact(npcMemory,MemorySubject::Vance,NpcFact::ExposedDeception))
   recordFact(npcMemory,MemorySubject::Vance,NpcFact::ExposedDeception,NpcKnowledgeSource::Quest,player,clock.day);
 }
 // Batch G (R8, fork 4): the Kuru Kuru cook's stage-gated line. The
 // cook is the counter's voice, and the counter is where 19 quests
 // trigger, so when a counter story quest has a branch choice waiting
 // or a result to read, he says so instead of his rotating line. The
 // conditions ARE the R5 signal predicates (Ready/Done at the counter),
 // so the line and the counter signal can never disagree: branch wins
 // over result, exactly like the signal priority. Generic shapes only:
 // no quest is named, no boss/seal/reward is named, and an undiscovered
 // quest can never trigger either (both predicates read discovered and
 // active state only). Memory lines still win; the stage moving on is
 // the discussed mark (no new record). A branch whose event is under
 // way is Underway, not Ready (guidance fix, 2026-12-17): the cook then
 // says the player's part comes first, last, like the signal.
 const char* cookQuestStageLine() const {
  if(storyChoiceReadyQuest(StoryTrigger::Counter,story.visits)>=0) return "COOK: A choice is waiting at the counter. Someone left a decision open.";
  for(const int quest:kStoryQuestOrder) {
   const QuestRecord* rec=questRecord(quest);
   if(rec==nullptr || rec->kind!=QuestKind::Story || !storyTriggerMatches(*rec,StoryTrigger::Counter)) continue;
   if(storyQuestState(quests,quest,story.visits).resultDue) return "COOK: A finished story has a result to read at the counter.";
  }
  // An event under way: the choice waits on the player's part.
  if(storyPendingQuest(quests,story.visits,StoryTrigger::Counter)>=0) return "COOK: Someone is counting on you out there. Do your part first; the choice keeps until you are back.";
  return nullptr;
 }
 // Batch G (R8, fork 4): Mira's and Eli's stage-gated line. Quest 3,
 // Two Bowls in Winter, is the only quest with driver moments, and the
 // chat line names the LAST OBSERVED moment (its authored node title),
 // never the next one: a next-moment title would leak an unobserved
 // moment, and the between-moments line in winter_romance.h names
 // adoption/epilogue facts before they are reached (R6.7.5, Batch H
 // fix), so between moments the speakers fall back to rotating lines.
 // No new wording: the title is authored modal text. Year Two titles
 // apply once Year Two moments exist; otherwise the first arc's last
 // observed moment stands, including the epilogue after completion.
 const char* winterMomentTitle() const {
  if(winter.continuation.stage>0) return kWinterYearTwo[static_cast<std::size_t>(std::clamp(winter.continuation.stage-1,0,5))].title;
  if(winter.progress.stage>0) return kWinterStory[static_cast<std::size_t>(std::clamp(winter.progress.stage-1,0,5))].title;
  return nullptr;
 }
 // A chat opened (cook, Mira, or Eli): record the introduction and, for the
 // cook, the memory-selected line. The opening victory means the party
 // ordered four ajitama at his counter, so he knows the usual order.
 void applyChatMemory() {
  if(!chats.active()) return;
  const int initiator=chats.initiator;
  if(chats.speaker==0) {
   recordFact(npcMemory,MemorySubject::Cook,NpcFact::Introduced,NpcKnowledgeSource::Direct,initiator,clock.day);
   recordFact(npcMemory,MemorySubject::Cook,NpcFact::MetBefore,NpcKnowledgeSource::Direct,-1,clock.day);
   if(progress.openingVictory) {
    recordFact(npcMemory,MemorySubject::Cook,NpcFact::SawGoldenVictory,NpcKnowledgeSource::Witnessed,initiator,clock.day);
    recordFact(npcMemory,MemorySubject::Cook,NpcFact::KnowsUsualOrder,NpcKnowledgeSource::Direct,initiator,clock.day);
   }
   // RecognizedMural (Historical Worcester M16): the player has examined
   // the Totality wall, so the cook recognizes the mural the player
   // describes. Same Direct-source rule as the world-talk path.
   if(totalityWall.sequenceComplete) recordFact(npcMemory,MemorySubject::Cook,NpcFact::RecognizedMural,NpcKnowledgeSource::Direct,initiator,clock.day);
   const auto line=memoryDialogue(npcMemory,MemorySubject::Cook,memorySnapshot());
   if(line.line!=nullptr) { chats.cookOverride=line.line; acknowledgeMemoryLine(MemorySubject::Cook,line); }
   else if(const char* stageLine=cookQuestStageLine()) { chats.cookOverride=stageLine; }
  } else if(chats.speaker==1) {
   recordFact(npcMemory,MemorySubject::Mira,NpcFact::Introduced,NpcKnowledgeSource::Direct,initiator,clock.day);
   chats.momentTitle=winterMomentTitle();
  } else if(chats.speaker==2) {
   recordFact(npcMemory,MemorySubject::Eli,NpcFact::Introduced,NpcKnowledgeSource::Direct,initiator,clock.day);
   chats.momentTitle=winterMomentTitle();
  }
 }
 // The Stuggle Brother's Susano recognition is his own bool; mirror it into
 // memory once so other systems can read it without duplicating the check.
 void syncStuggleMemory() {
  if(stuggle.susanoRecognized && !knowsFact(npcMemory,MemorySubject::Stuggle,NpcFact::SusanoRecognized))
   recordFact(npcMemory,MemorySubject::Stuggle,NpcFact::SusanoRecognized,NpcKnowledgeSource::Public,-1,clock.day);
 }
 // Researcher memory is read from Technocopia stages (authoritative). When a
 // quest completes, the supplementary fact is set once; the dialogue query
 // reads it. The engineer line surfaces as ambient text on the research
 // floor until the Technocopia modal UI exists (known gap).
 void syncTechnocopiaMemory() {
  if(technocopia.overfittedStage==3 || technocopia.overfittedStage==4)
   recordFact(npcMemory,MemorySubject::BrothOptimizer,NpcFact::HelpedResearch,NpcKnowledgeSource::Quest,-1,clock.day);
  if(technocopia.phHappinessStage>=2 && technocopia.phHappinessStage<=4)
   recordFact(npcMemory,MemorySubject::Chemist,NpcFact::HelpedResearch,NpcKnowledgeSource::Quest,-1,clock.day);
  if(technocopia.ramenExeStage>=3 && technocopia.ramenExeStage<=5) {
   recordFact(npcMemory,MemorySubject::EmbeddedEngineer,NpcFact::HelpedResearch,NpcKnowledgeSource::Quest,-1,clock.day);
   recordFact(npcMemory,MemorySubject::EmbeddedEngineer,NpcFact::QuestCompleted,NpcKnowledgeSource::Quest,-1,clock.day);
   // The Ramen.exe quest IS the temperature-controller repair (Part XVII):
   // the player fixed the equipment, so the repair fact is recorded too.
   // Direct source only (HelpedRepair's mask); party-wide here so an
   // existing save that already finished Ramen.exe heals on the next sync.
   recordFact(npcMemory,MemorySubject::EmbeddedEngineer,NpcFact::HelpedRepair,NpcKnowledgeSource::Direct,-1,clock.day);
  }
 }
 void showEngineerMemoryLine() {
  const auto line=memoryDialogue(npcMemory,MemorySubject::EmbeddedEngineer,memorySnapshot());
  if(line.line!=nullptr) { ambientText=std::string(kTechnocopiaNpcs[2].name)+": "+line.line; ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts); acknowledgeMemoryLine(MemorySubject::EmbeddedEngineer,line); }
 }
 void beginTechnocopiaRestore() { technocopia=Technocopia{}; }
 bool restoreTechnocopia(const std::string& text) { Technocopia t; if(!loadTechnocopia(text,t)) return false; technocopia=t; return true; }
 // NG+ heat tier, Worcester plaques, WooBoxes and the Ramen Passport were tracked in play but
 // never written to the checkpoint, so an app restart dropped them.
 void beginKaedamaRestore() { kaedama=KaedamaState{}; }
 bool restoreKaedama(const std::string& text) { KaedamaState k; if(!loadKaedamaState(text,k)) return false; kaedama=k; return true; }
 void beginWave3LoreRestore() { wave3Lore=Wave3LoreState{}; }
 bool restoreWave3Lore(const std::string& text) { Wave3LoreState w; if(!loadWave3Lore(text,w)) return false; wave3Lore=w; return true; }
 void beginWooBoxesRestore() { wooBoxes=WooBoxState{}; }
 bool restoreWooBoxes(const std::string& text) { WooBoxState w; if(!loadWooBoxes(text,w)) return false; wooBoxes=w; return true; }
 void beginRamenPassportRestore() { districtShopsTastedMask=0u; }
 bool restoreRamenPassport(const std::string& text) { unsigned m{}; if(!loadRamenPassport(text,m)) return false; districtShopsTastedMask=m; return true; }
 void beginBossRestore() { bossProgress=BossProgress{}; }
 bool restoreBossProgress(const std::string& text) { BossProgress p; if(!loadBossProgress(text,p)) return false; bossProgress=p; refreshGateGuards(); return true; }
 void beginDomainRestore() { domain=DomainState{}; }
 bool restoreDomain(const std::string& text) { DomainState d; if(!loadDomainState(text,d)) return false; domain=d; return true; }
 bool restoreLevels(const std::string& text) { if(profileGoverned()) return true; std::array<CharacterLevel,12> c; if(!loadLevels(text,c)) return false; if(!noteLegacyRestoreVersion(legacyRecordVersion(text,"RTLEVEL"))) return false; levels=c; xpPopups.clear(); applyBuilds(); return true; }
 // Profiles (expansion Phase C): transactional restore through the
 // store (a corrupt record leaves the store untouched, and a
 // successful restore adopts the restored roster wholesale with the
 // watermark at the restored nextId). confirmProfilesCommitted is
 // called only after the Java prefs commit succeeds; it advances the
 // M-4 watermark so newly created ids become usable elsewhere.
 // A successful restore drops bindings the rewound store no longer
 // resolves (Phase E re-validation rule); it does not derive.
 bool restoreProfiles(const std::string& text) {
  const SlotBindings before=slotBindings;
  if(!storeRestore(profileStore,text)) return false;
  dropInvalidBindings(profileStore,slotBindings); revalidateHost();
  // Profile depth 2: the restored roster is authoritative. Derive it
  // into the slots (dropped bindings reset fresh in derivation) so a
  // later flush cannot resurrect pre-restore slot progression over
  // the restored profiles. With no bindings left, reset the slots
  // whose bindings the restore dropped.
  if(profileGoverned()) deriveSlotsFromProfiles();
  else {
   bool reset=false;
   for(int i=0;i<12;i++) if(before.slot[static_cast<std::size_t>(i)]!=kInvalidProfileId) { resetSlotProgression(i); reset=true; }
   if(reset) applyBuilds();
  }
  return true;
 }
 void resetSlotProgression(int slot) {
  const auto i=static_cast<std::size_t>(slot);
  levels[i]=CharacterLevel{}; loadouts[i]=startingLoadout(); mastery[i]=TechniqueMastery{};
 }
 void confirmProfilesCommitted() { storeConfirmCommitted(profileStore); }
 // Slot bindings (expansion Phase E): see profile_routing.h. Binding
 // flushes live slot progression into the currently bound profiles
 // first, so switching a slot's profile (or binding another slot,
 // whose derivation resets every slot) never loses progression
 // earned since the last save. Binding then derives immediately
 // (all slots, from the current bindings) and
 // re-applies builds; unbinding never re-derives (runtime state stands
 // until the next load or derivation). Derivation drops bindings the
 // store no longer resolves, then derives from the rest; with no
 // bindings left the session is ungoverned and nothing derives.
 bool profileGoverned() const { return ::ramen::profileGoverned(slotBindings); }
 bool bindSlotProfile(int slot,ProfileId id) {
  // Validate before any side effect: a refused bind (duplicate id,
  // uncommitted id, bad slot) must not flush earnings. The sessions
  // statistic counts at the first played tick after the bind (see
  // the playTicks producer in step).
  if(!canBindSlot(profileStore,slotBindings,slot,id)) return false;
  // Profile depth 4: refuse before any side effect when the resulting
  // bindings would still be invalid (a corrupt duplicate elsewhere),
  // so a refused bind never flushes or half-binds. Rebinding one slot
  // of a duplicate pair repairs it and stays allowed.
  SlotBindings candidate=slotBindings; candidate.slot[static_cast<std::size_t>(slot)]=id;
  if(!validSlotBindings(profileStore,candidate)) return false;
  flushSlotsToProfiles();
  if(!bindSlot(profileStore,slotBindings,slot,id)) return false;
  profileSessionCounted[static_cast<std::size_t>(slot)]=false;
  legacyWritesSuppressed=true;
  if(hostProfileId==kInvalidProfileId) { hostSlot=slot; hostProfileId=id; campaign.hostId=id; }
  else {
   // Binding over the host's slot displaces the host profile: host
   // confirmation must follow a bound slot, never the stale id.
   bool hostStillBound=false;
   for(int i=0;i<12;i++) if(slotBindings.slot[static_cast<std::size_t>(i)]==hostProfileId) hostStillBound=true;
   if(!hostStillBound) revalidateHost();
  }
  return deriveSlotsFromProfiles();
 }
 void unbindSlotProfile(int slot) {
  // Profile depth 3: unbinding a slot that holds no binding is a
  // no-op; it must not flush unflushed earnings as a side effect.
  if(slot<0 || slot>=12 || slotBindings.slot[static_cast<std::size_t>(slot)]==kInvalidProfileId) return;
  flushSlotsToProfiles(); unbindSlot(slotBindings,slot); profileSessionCounted[static_cast<std::size_t>(slot)]=false; revalidateHost();
 }
 // Name the host profile (the lobby calls this after applying the
 // bindings). The id must be bound to a slot; otherwise nothing
 // changes and the call fails closed.
 bool setHostProfile(ProfileId id) {
  // Profile depth 3: the invalid id matches every unbound slot, so
  // naming it host would move host confirmation to an unbound slot.
  if(id==kInvalidProfileId) return false;
  for(int i=0;i<12;i++) if(slotBindings.slot[static_cast<std::size_t>(i)]==id) { hostSlot=i; hostProfileId=id; campaign.hostId=id; return true; }
  return false;
 }
 // Keep the host on a bound slot: the current host binding wins, else
 // the lowest bound slot is promoted, else slot 0 with no profile.
 void revalidateHost() {
  if(hostProfileId!=kInvalidProfileId) for(int i=0;i<12;i++) if(slotBindings.slot[static_cast<std::size_t>(i)]==hostProfileId) { hostSlot=i; campaign.hostId=hostProfileId; return; }
  hostProfileId=kInvalidProfileId; hostSlot=0;
  for(int i=0;i<12;i++) if(slotBindings.slot[static_cast<std::size_t>(i)]!=kInvalidProfileId) { hostSlot=i; hostProfileId=slotBindings.slot[static_cast<std::size_t>(i)]; campaign.hostId=hostProfileId; return; }
  campaign.hostId=kInvalidProfileId;
 }
 // May this slot's confirm resolve an irreversible decision? Always
 // yes when ungoverned (legacy rule); only the host slot when governed.
 // Profile depth 4: the effective host slot derives from the bindings
 // themselves, so a corrupt hostSlot (out of range, or naming an
 // unbound slot) can neither lock every slot out of host confirmation
 // nor hand it to a slot with no profile. Valid state is unchanged:
 // revalidateHost keeps hostSlot on the host binding.
 int effectiveHostSlot() const {
  if(hostProfileId!=kInvalidProfileId) for(int i=0;i<12;i++) if(slotBindings.slot[static_cast<std::size_t>(i)]==hostProfileId) return i;
  for(int i=0;i<12;i++) if(slotBindings.slot[static_cast<std::size_t>(i)]!=kInvalidProfileId) return i;
  return 0;
 }
 bool hostConfirms(int slot) const { return !profileGoverned() || slot==effectiveHostSlot(); }
 // The hostSlot argument for storyStep: the host slot when governed,
 // -1 (legacy any-player rule) when ungoverned.
 int storyHostSlot() const { return profileGoverned()?effectiveHostSlot():-1; }
 void setViewAspect(float aspect) { viewAspect=std::isfinite(aspect) && aspect>0.f?aspect:0.f; }
 // Party camera accommodation (Phase F): fit every present player in
 // the fixed oblique view by moving the camera's gameplay base (pan
 // and zoom only). Runs before camera.update so the return blend and
 // the idle frame use the accommodated base; cinematics, close-ups,
 // and shake still override it, and reduced motion disables it.
 // Co-op depth 3: the party accommodation frames connected present
 // players, matching the exploration follow (depth 2). A
 // present-but-disconnected slot left behind dragged the accommodated
 // pan/zoom halfway across the district forever. With nobody
 // connected, presence stands so the frame holds.
 static unsigned cameraPresence(const std::array<Input,12>& in,unsigned presence) {
  unsigned connected=0;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && in[i].connected) connected|=1u<<i;
  return connected!=0u?connected:presence;
 }
 void updatePartyCamera(const std::array<Input,12>& in,unsigned presence) {
  if(viewAspect<=0.f || reducedMotion) return;
  presence=cameraPresence(in,presence);
  CameraPoint points[12]; int count=0;
  if(regional.has_value()) {
   for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) points[count++]={regional->arena().players[i].x,regional->arena().players[i].z};
  } else if(shopVisit.active) {
   for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) points[count++]={shopVisit.x[i],shopVisit.z[i]};
  } else if(marketFront.active) {
   for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) points[count++]={marketFront.walk.walkers[i].x,marketFront.walk.walkers[i].z};
  } else if(world.exploring) {
   for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) points[count++]={world.walkers[i].x,world.walkers[i].z};
  } else {
   for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) points[count++]={arena.players[i].x,arena.players[i].z};
  }
  if(count==0) return;
  const bool market=(!world.exploring && opening.stage!=OpeningStage::OutsideMarket) || tutorial.active;
  const float halfH=market?marketViewHalfHeight(viewAspect):std::max(6.4f,9.f/viewAspect);
  camera.setGameplayBase(accommodateCameraFrame(gameplayCameraFrame(),points,count,viewAspect,halfH));
 }
 // Presence-only form for host fixtures: every present slot connected.
 void updatePartyCamera(unsigned presence) {
  std::array<Input,12> in{}; for(auto& i:in) i.connected=true;
  updatePartyCamera(in,presence);
 }
 // Roster operations for the lobby (Phase F character select). These
 // mutate the live store only; the lobby persists via saveProfiles +
 // the prefs commit + confirmProfilesCommitted, exactly like the
 // game-side persist path. Deletion drops any binding to the removed
 // profile and revalidates the host, so no dangling binding survives.
 bool profileCreate(int templateIndex,const std::string& displayName,ProfileId& assignedId) { return storeCreateProfile(profileStore,templateIndex,displayName,assignedId); }
 bool profileRename(ProfileId id,const std::string& newName) { return renameProfile(profileStore.roster,id,newName); }
 bool profileDelete(ProfileId id,bool confirmed) {
  // Profile depth 4: validate before any side effect. A refused
  // delete (unconfirmed, invalid or unknown id, corrupt roster) must
  // not flush unflushed slot earnings into profiles.
  if(!confirmed || id==kInvalidProfileId || !validRoster(profileStore.roster) || !findProfile(profileStore.roster,id)) return false;
  int boundSlot=-1;
  for(int i=0;i<12;i++) if(slotBindings.slot[static_cast<std::size_t>(i)]==id) boundSlot=i;
  flushSlotsToProfiles();
  if(!removeProfile(profileStore.roster,id,confirmed)) return false;
  dropInvalidBindings(profileStore,slotBindings); revalidateHost();
  // Profile depth 2: the deleted character does not keep playing
  // from the slot arrays. Derivation resets the now-unbound slot
  // when other bindings remain; otherwise reset it directly.
  if(boundSlot>=0) { if(profileGoverned()) deriveSlotsFromProfiles(); else { resetSlotProgression(boundSlot); applyBuilds(); } }
  return true;
 }
 // Roster listing for the lobby UI: one "T" line per template (index,
 // name, blurb) then one "P" line per profile (id, hex name, level).
 // Tab-separated; names are hex-encoded so the lines stay parseable.
 std::string profileListText() const {
  std::string out;
  for(int i=0;i<kCharacterTemplateCount;i++) { const auto& t=kCharacterTemplates[static_cast<std::size_t>(i)]; out+='T'; out+='\t'; out+=std::to_string(i); out+='\t'; out+=t.name; out+='\t'; out+=t.blurb; out+='\n'; }
  for(std::size_t pi=0;pi<profileStore.roster.profiles.size();pi++) { const auto& p=profileStore.roster.profiles[pi]; if(!validProfile(p)) continue; if(p.id>=profileStore.roster.nextId) continue; bool dup=false; for(std::size_t pj=0;pj<pi;pj++) if(profileStore.roster.profiles[pj].id==p.id) dup=true; if(dup) continue; out+='P'; out+='\t'; out+=std::to_string(p.id); out+='\t'; out+=hexEncodeName(p.displayName); out+='\t'; out+=std::to_string(p.level.level); out+='\n'; } // profile depth 3: the lobby never offers a corrupt profile
  return out;
 }
 bool deriveSlotsFromProfiles() { dropInvalidBindings(profileStore,slotBindings); if(!profileGoverned()) return false; if(!deriveSlotProgression(profileStore,slotBindings,levels,loadouts,mastery)) return false; applyBuilds(); return true; }
 // Participation credit (expansion Phase H): every grant routes
 // through grantCredit, which applies the idempotent event and
 // enforces the credit-log bound. Grants are inert without a
 // campaign identity (campaignId 0) or without a binding for the
 // slot: ungoverned sessions accrue no profile credit, and a guest
 // accrues personal credit without touching campaign state (the
 // applyCredit mechanism never writes CampaignSave). The bound
 // enforcement evicts the oldest ids past 2048; evicted ids never
 // regenerate because victory ordinals advance with the durable
 // victoryCount and act ordinals advance with the durable counters.
 CreditResult grantCredit(int slot,CreditKind kind,int bossId,std::uint64_t eventId,bool campaignCompleted) {
  if(campaign.campaignId==0) return CreditResult::Rejected;
  if(slot<0 || slot>=12) return CreditResult::Rejected;
  const ProfileId id=slotBindings.slot[static_cast<std::size_t>(slot)];
  if(id==kInvalidProfileId) return CreditResult::Rejected;
  CreditEvent event; event.eventId=eventId; event.profileId=id; event.kind=kind; event.bossId=bossId; event.campaignCompleted=campaignCompleted;
  const CreditResult r=applyCredit(profileStore,event,creditLog.ids);
  creditLogEnforceBound(creditLog.ids);
  return r;
 }
 // One act grant (revive/cure/guard): the ordinal is the profile's
 // durable counter for that kind + 1 at grant time, so each act
 // derives a distinct id and a replayed act (same counter after a
 // rollback) derives the same id and dedups. bossId -1: mid-fight
 // acts never set the boss bit.
 void grantActCredit(int slot,CreditKind kind) {
  if(campaign.campaignId==0) return;
  if(slot<0 || slot>=12) return;
  const ProfileId id=slotBindings.slot[static_cast<std::size_t>(slot)];
  if(id==kInvalidProfileId) return;
  if(kind!=CreditKind::Revive && kind!=CreditKind::Support && kind!=CreditKind::Guard) return;
  const CharacterProfile* p=findProfile(profileStore.roster,id);
  if(!p) return;
  // Profile depth 4: clamp a corrupt counter before the ordinal +1
  // (INT_MAX overflowed), and skip a saturated counter entirely: the
  // act grant's only effect is that counter, already at its cap.
  const int rawCounter=kind==CreditKind::Revive?p->statistics.revives:kind==CreditKind::Support?p->statistics.supports:p->statistics.guards;
  if(rawCounter>100000) return; // corrupt past cap; exactly-at-cap still grants/records as before
  const int counter=rawCounter<0?0:rawCounter;
  grantCredit(slot,kind,-1,actCreditEventId(campaign.campaignId,id,kind,counter+1),false);
 }
 // One victory grant per present bound slot: kind Damage (a
 // combat-participation marker, increments no counter, sets the boss
 // bit), ordinal = the boss's victoryCount AFTER the increment.
 // campaignCompleted is true ONLY for a Golden rematch victory
 // (recordRegionalVictory with the Golden Chicken id): the campaign
 // completion policy (Phase H decision H6). Every rematch victory
 // counts, including repeats; opening/Susano/regional victories
 // never complete. Presence gates the grant: a bound slot absent
 // from the victory tick accrues nothing for that victory (a
 // disconnect on the victory tick loses that one grant; the next
 // win of the same boss carries a new ordinal and grants again).
 void grantVictoryCredit(BossId bossId,int victoryCount,unsigned presence,bool campaignCompleted) {
  if(campaign.campaignId==0) return;
  for(int i=0;i<12;i++) {
   if((presence&(1u<<static_cast<unsigned>(i)))==0) continue;
   const ProfileId id=slotBindings.slot[static_cast<std::size_t>(i)];
   if(id==kInvalidProfileId) continue;
   grantCredit(i,CreditKind::Damage,static_cast<int>(bossId),victoryCreditEventId(campaign.campaignId,static_cast<int>(bossId),victoryCount,id),campaignCompleted);
  }
 }
 // Observe one arena's participation counters and grant act credit
 // for the deltas since the last observation. A current value below
 // last-seen means the arena reset (encounter creation, checkpoint
 // restore): re-sync without granting. Last-seen advances even when
 // the campaign id is 0 or the slot is unbound, so no stale credit
 // accrues after a later bind. Event bits are NOT consumed here:
 // they feed the Java snapshot.
 void observeArenaParticipation(Arena& arena,std::array<int,12>& lastRev,std::array<int,12>& lastCure,std::array<int,12>& lastGuard) {
  for(int i=0;i<12;i++) {
   const auto idx=static_cast<std::size_t>(i);
   // A current value below last-seen means the arena reset
   // (encounter creation, checkpoint restore): grant nothing this
   // step and re-sync the baseline DOWN to the current value, so
   // post-reset acts grant normally instead of being swallowed by
   // the stale high-water mark.
   // Profile depth 4: deltas in 64-bit, clamped to the counter cap,
   // so a corrupt baseline or arena counter can neither overflow the
   // subtraction nor loop billions of grants.
   auto delta=[](int current,int last){ const long long d=static_cast<long long>(current)-static_cast<long long>(last); return d<=0?0:(d>100000?100000:static_cast<int>(d)); };
   const int revDelta=delta(arena.reviveCompletions[idx],lastRev[idx]);
   const int cureDelta=delta(arena.cureCompletions[idx],lastCure[idx]);
   const int guardDelta=delta(arena.guardBlocks[idx],lastGuard[idx]);
   lastRev[idx]=arena.reviveCompletions[idx];
   lastCure[idx]=arena.cureCompletions[idx];
   lastGuard[idx]=arena.guardBlocks[idx];
   if(campaign.campaignId==0) continue;
   if(companions.isCompanion(i)) continue;
   if(slotBindings.slot[idx]==kInvalidProfileId) continue;
   for(int k=0;k<revDelta;k++) grantActCredit(i,CreditKind::Revive);
   for(int k=0;k<cureDelta;k++) grantActCredit(i,CreditKind::Support);
   for(int k=0;k<guardDelta;k++) grantActCredit(i,CreditKind::Guard);
  }
 }
 // Observe both arenas (the opening arena and the regional arena
 // when a fight is active). Called once per step from the opening
 // branch and from stepRegionalFight, after the arena step and the
 // mastery drain: the frozen arena yields zero deltas, so observing
 // both unconditionally is safe.
 void observeParticipationCredit() {
  observeArenaParticipation(arena,lastOpeningRevives,lastOpeningCures,lastOpeningGuards);
  if(regional.has_value()) observeArenaParticipation(regional->arena(),lastRegionalRevives,lastRegionalCures,lastRegionalGuards);
 }
 // Reset the regional last-seen counters. Called at every encounter
 // creation (regional, rematch, Susano) so the fresh arena's counters
 // start from a clean baseline; the regression guard in the observer
 // covers every other reset path.
 void resetRegionalParticipationSeen() { lastRegionalRevives={}; lastRegionalCures={}; lastRegionalGuards={}; }
 // Campaign save/restore (expansion Phase H): the RTCAMPAIGN 1
 // record. beginCampaignRestore resets to no-campaign (id 0);
 // restoreCampaign is transactional and drops a host id the
 // restored store does not resolve (the roster restores before the
 // campaign in the Java sequence, so a host id absent from the store
 // is stale). saveCampaignText returns "" when no campaign exists,
 // so Java writes no record. The campaign id is assigned once at
 // load (fresh derivation or the migration event id) and never
 // changes within a campaign.
 void beginCampaignRestore() { campaign=CampaignSave{}; }
 // Assign a fresh campaign id (expansion Phase H): Java supplies a
 // nonce (System.nanoTime()) when no campaign record exists at load.
 // No-op when an id already exists, so a restore followed by an
 // assign can never re-identify a campaign.
 void assignFreshCampaignId(std::uint64_t nonce) { if(campaign.campaignId==0) campaign.campaignId=deriveFreshCampaignId(nonce); }
 bool restoreCampaign(const std::string& text) { CampaignSave c; if(!loadCampaign(text,c)) return false; if(c.hostId!=kInvalidProfileId && findProfile(profileStore.roster,c.hostId)==nullptr) c.hostId=kInvalidProfileId; campaign=c; return true; }
 std::string saveCampaignText() const { if(campaign.campaignId==0) return std::string{}; return saveCampaign(campaign); }
 // Save slots + shop checkpoints (Boss design 2026-12-09): saving
 // happens only outside fights. A boss fight, a gate ambush (a
 // regional fight), or a QTE cinematic refuses the save, so a slot
 // always holds a resumable state. Continue places the party at the
 // furthest valid ramen-shop checkpoint (valid only after that
 // shop's boss is defeated), outside its order trigger.
 bool canSaveNow() const {
  if(suite.active) return false;
  if(regional.has_value()) return false;
  if(cinematic.active()) return false;
  if(bossFightActive()) return false;
  return world.exploring;
 }
 std::string saveRefusalReason() const {
  if(canSaveNow()) return std::string{};
  if(cinematic.active()) return "Cannot save during a cinematic sequence. The checkpoint stands.";
  return "Cannot save during a fight. The checkpoint stands.";
 }
 std::string saveSlotMetaText(int slot) const {
  return saveSlotMeta(slotMetaFor(slot,bossProgress,clock.day));
 }
 std::string checkpointLabel() const {
  const int boss=checkpointBossFor(bossProgress);
  if(boss<0) return "Checkpoint: Worcester Public Market (start)";
  return std::string("Checkpoint: ")+bossShopSpec(static_cast<BossId>(boss)).shopName;
 }
 // Continue placement: party at the checkpoint shop, exploring,
 // no fight state carried over. Presence re-forms around the anchor
 // with the gate-arrival spacing so nobody lands in the trigger.
 void applyCheckpointPlacement(unsigned presence) {
  // D21 (HW-1b): before the opening fight there is no checkpoint to
  // place at. The opening (walk-in, counter, order) resumes from RTOPEN
  // where it was saved. Entering exploration here left the opening
  // outside the Market under a drawn district: the stick moved the
  // hidden opening party and the drawn one never moved. Nothing else
  // starts exploring before the opening fight, so a save that has both
  // was written by this placement; clear it and autosave the repair.
  if(!opening.fightReady()) {
   if(world.exploring) { world.exploring=false; progress.changed(); }
   return;
  }
  const CheckpointPlacement place=checkpointPlacement(bossProgress);
  regional.reset();
  world.area=place.area;
  world.enter(presence);
  // Formation is radial: rows step AWAY from the shop along the
  // shop-to-anchor direction, across is perpendicular. A fixed
  // +z back offset walked a full party into the order trigger at
  // 15 of 18 checkpoint shops (save depth pass 2026-12-10).
  float awayX=0.f,awayZ=1.f;
  if(place.shopCheckpoint) {
   float sx=0.f,sz=0.f;
   if(bossSpotPosition(place.boss,sx,sz)) {
    const float dx=place.x-sx,dz=place.z-sz;
    const float len=std::sqrt(dx*dx+dz*dz);
    if(len>0.001f) { awayX=dx/len; awayZ=dz/len; }
   }
  }
  int placed=0;
  for(unsigned i=0;i<12;i++) {
   if(!(presence&(1u<<i))) continue;
   const float across=(placed%4-1.5f)*0.6f;
   const float back=(placed/4)*0.8f;
   world.walkers[i].x=std::max(-kWalkBoundX,std::min(kWalkBoundX,place.x-awayZ*across+awayX*back));
   world.walkers[i].z=std::max(-kWalkBoundZ,std::min(kWalkBoundZ,place.z+awayX*across+awayZ*back));
   ++placed;
  }
  if(placed==0) { world.walkers[0].x=place.x; world.walkers[0].z=place.z; }
  // D19: the placement moved the party, so it is an autosave trigger
  // like every other district change (no new save record). Android
  // reads the watermark before placing, so the next frame writes the
  // restored state to the slot; a Bundle restore after a background
  // kill (L4: a meeting mid fight) then survives a later force-stop.
  progress.changed();
 }
 // Credit-log save/restore (expansion Phase H): the RTAPPLIED 1
 // record under the "creditApplied" key. Transactional restore: a
 // corrupt record keeps the current log (fail-closed: already-granted
 // ids stay applied, no double grant). No begin call: epoch
 // isolation comes from the event ids (campaign id + profile id),
 // so a stale log cannot collide with a new roster's grants.
 bool restoreCreditLog(const std::string& text) { CreditLog c; if(!loadCreditLog(text,c)) return false; creditLog=c; return true; }
 std::string saveCreditLogText() const { return saveCreditLog(creditLog); }
 void flushSlotsToProfiles() { flushSlotProgression(profileStore,slotBindings,levels,loadouts,mastery); }
 // Legacy saves (expansion Phase H): when the suppression latch is
 // set (a bind or a version mismatch since the last beginLevel-
 // Restore), the writers return "" and Java skips those keys, so a
 // governed session never writes legacy records and the stored
 // fossil is untouched. The G-047 A-E1 merge is REMOVED (superseded
 // by removal). Ungoverned saves write the live arrays exactly as
 // before (byte-identical). The JNI save functions call these; the
 // free saveLevels/saveLoadouts/saveMastery functions keep their
 // plain whole-array semantics.
 std::string saveLevelsText() const { if(legacyWritesSuppressed) return std::string{}; return saveLevels(levels); }
 std::string saveLoadoutsText() const { if(legacyWritesSuppressed) return std::string{}; return saveLoadouts(loadouts); }
 std::string saveMasteryText() const { if(legacyWritesSuppressed) return std::string{}; return saveMastery(mastery); }
 bool restoreLoadouts(const std::string& text) {
  if(profileGoverned()) return true; // inert: the Susano grant below is skipped too; granted items already reached the profiles through flush at save time.
  std::array<PlayerLoadout,12> l; if(!loadLoadouts(text,levels,l)) return false; if(!noteLegacyRestoreVersion(legacyRecordVersion(text,"RTLOADOUT"))) return false; loadouts=l;
  // The Susano reward is durable: a victor carries every item, including
  // items appended to the catalogs after the victory. Re-apply the grant
  // on restore so the owned bits never fall behind the catalog.
  if(bossProgress.susanoRewardClaimed) for(auto& pl:loadouts) grantAllItems(pl);
  applyBuilds(); return true;
 }
 bool restoreMastery(const std::string& text) { if(profileGoverned()) return true; std::array<TechniqueMastery,12> m; if(!loadMastery(text,m)) return false; if(!noteLegacyRestoreVersion(legacyRecordVersion(text,"RTMASTERY"))) return false; mastery=m; applyBuilds(); return true; }
 void beginProgressRestore() { if(cinematicDef==&closeQteDef() || cinematicDef==&blackHoleQteDef()){cinematicDef=nullptr;cinematic.reset();phaseCinematicTarget=-1;}transitionCutscene.reset();videoPending=0;closeQteCooldown=300;blackHoleQteFired=false;bossCluckCountdown=360;genoScene=GenoScene{};marketFront=MarketFront{};domainShowScene=DomainShowScene{};domainShowGranted=false;antidoteHeld.fill(true);progress=CampaignProgress{}; if(opening.fightReady()) progress.kind=RunKind::Legacy; }
 bool openSoy() {
  if(builder.open) return false;
  if(progress.shopOpen) { progress.close(); meal.requireRelease(); return true; }
  if(fortuneBlocking() || !counterAllowed() || !meal.counterOpen || story.active || cat.menuOpen || customer.open || festival.open()) return false;
  progress.open(); return true;
 }
 // The Bowl Builder opens from the counter, like the soy shop, and is
 // mutually exclusive with it. It only edits loadouts; the arena build is
 // re-applied when the modal closes (and again before every fight).
 bool openBowlBuilder() {
  if(progress.shopOpen) return false;
  if(builder.open) { builder.close(); meal.requireRelease(); return true; }
  if(fortuneBlocking() || !counterAllowed() || !meal.counterOpen || story.active || cat.menuOpen || customer.open || festival.open()) return false;
  builder.openBuilder();
  if(completeGameMode) {
   const std::string tip=contextualTips.takeBuilderTip();
   if(!tip.empty()) { ambientText=tip; ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts); }
  }
  return true;
 }
 bool fortuneBlocking() const {
  unsigned visited=world.visited;int districts=0;for(;visited;visited>>=1) districts+=int(visited&1u);
  const bool established=progress.genoGreeted && districts>=3 && world.exploring && world.area==AreaId::Market;
  return fortune.blocking() && opening.stage!=OpeningStage::OutsideMarket && (fortune.page>0 || established);
 }
 // The counter is never reachable during the opening or while a fight is still in progress.
 void prepareFortuneRestore() { fortune.campaign=false; } // restore transaction only; no gameplay frame runs here
 void beginFortuneRestore() { fortune=FortuneEncounter::mainStory(); }
 void beginQuestRestore() { quests=QuestLog{}; }
 void beginHospitalRestore() { hospital=HospitalVisitor{}; }
 void beginChatRestore() { chats=NpcChats{}; chats.close(); }
 bool openNpcChat(unsigned presence) { if(fortuneBlocking() || !counterAllowed() || !world.exploring || winter.modalActive()) return false; const bool opened=chats.request(world,presence&4095u,winter.progress.stage>0,fortune.complete()); if(opened) applyChatMemory(); return opened; }
 bool encounterEnded() const { return (fightOver(arena) && !companions.secondWindPending(arena,lastPresenceMask)) || progress.result!=RunResult::Active; }
 // A19: the map cannot open while a fight is running: drawMap takes
 // precedence over fight rendering while the sim runs, so an open map
 // would hide a live fight. The regional check covers boss fights (the
 // opening arena is over during those); the encounter check covers the
 // opening fight.
 bool mapBlocked() const { return regional.has_value() || !encounterEnded(); }
 // Boss-fight gate (expansion Phase E): true only while a boss fight is
 // actually running, for the Java join-deferral gate. Exploration is
 // never a fight; a live regional encounter is always one; otherwise
 // the Golden fight counts only once the opening reached the fight
 // stage, the run is undecided, and the arena fight is not over. The
 // opening walk (stage before Fight) and the counter (which requires
 // encounterEnded) both read false, so joins stay open there.
 // Session 0.1.51 finding 1: a dialogue modal whose choices are read from
 // the vertical axis (Input::z). Java merges the D-pad hat into that axis
 // while this is true, as it already does for the counter menus; during
 // exploration the axis otherwise means walking, so the hat was dropped
 // and only the stick moved a story choice. The Market story branch (the
 // 2:13 AM shop, the device case) never sets story.active; it is the
 // inline modal marketStoryModalOpen() reports.
 bool choiceModalActive() const { return story.active || marketStoryModalOpen() || chats.active() || customer.open || cat.menuOpen || winter.modalActive() || festival.open() || missInterior.ordering || shopVisit.menuOpen; } // Miss Ramen ordering (0.1.53 hardware finding): the order menu reads nav from the same vertical axis, so it is a choice modal for hat routing; without this term the D-pad hat never folded while ordering and only the stick moved the cursor
 bool openingArenaLayout() const { return !suite.active && progress.kind==RunKind::Opening; }
 bool bossFightActive() const {
  if(suite.active) return suiteFightLive(); // S1/S2: priming makes the opening predicate below true on the select/results screens, and exploring stays false in the suite session, so the suite answers from the live fight alone: an encounter, or the Opening kind on the fight screen. Select and results read false.
  // Regional first (Pixel cert D7, 2026-12-07): gate guards and ambushes
  // start a regional fight from inside exploration and leave
  // world.exploring set underneath, so the exploring check below would
  // hide a live gate fight from the Java combat HUD and the join gate.
  if(regional.has_value()) return true;
  if(world.exploring) return false;
  return arena.combat && opening.fightReady() && progress.result==RunResult::Active && (!fightOver(arena) || companions.secondWindPending(arena,lastPresenceMask));
 }
 bool counterAllowed() const { return !genoScene.active && !domainShowScene.active && opening.fightReady() && encounterEnded(); }
 // Feel Alive Batch E: the moves-tutorial offer is due on arrival
 // page 0 of a fresh campaign, until answered. Returning players
 // (Continue past arrival) never see it; declining is one Confirm.
 // Batch E (R3) decision, documented, no behavior change: the
 // H-FH-1 (Boss 2026-11-21): the tutorial offer is re-offered within
 // a session until the opening fight starts. The offer is due while
 // undecided on any arrival page and while walking to the counter
 // (opening depth 2: Confirm-mashing through the pages no longer
 // loses practice for the session; Dodge accepts, and walking uses
 // no Dodge, so the accept press collides with nothing). It ends
 // when the counter dialogue starts: practice never interrupts the
 // order. The tutorial member is never saved, so a Continue re-arms
 // the offer (the decided flag is transient); no "tutorial declined"
 // state is persisted (that is a save question, not assumed here).
 bool tutorialOfferDue() const { return !tutorial.active && !tutorial.decided && (opening.arrivalActive() || opening.walking()); }
 int counterPanel() const {
  if(!meal.counterOpen) return 0;
  if(cat.menuOpen) return 2;
  if(story.active) return 3;
  if(customer.open) return 4;
  if(storyPendingQuest(quests,story.visits,StoryTrigger::Counter)!=-1) return 5;
  return 1;
 }
 bool backToCounter() {
  if(fortuneBlocking() || !counterAllowed() || !meal.counterOpen) return false;
  if(cat.menuOpen) cat.close();
  else if(customer.open) customer.close();
  else if(story.active) story.close();
  else if(cooking.open) cooking.close();
  else if(builder.open) builder.close();
  else if(festival.open()) festival.close();
  else if(challenge.open) { challenge.open=false; challenge.requireRelease(); }
  else return false;
  meal.requireRelease(); story.requireRelease(); return true;
 }
 bool focusCounterAction(unsigned player,int shortcut) {
  if(player>=12 || !counterAllowed() || fortuneBlocking() || counterPanel()!=1) return false;
  auto& diner=meal.diners[player];
  if(shortcut==4) diner.cursor=kActionFightAgain;
  else if(shortcut==3) {
   // 46c833ce removed the Kuru eat block: Kuru orders are eaten at once,
   // and kFoodCount is now the Miss eat base, so a Kuru tray item has no
   // eat action. Only a carried Miss bowl can be focused (kFoodCount+3
   // would otherwise land on Fight Again).
   int miss=-1; for(int i=0;i<kMissMenuCount;i++) if(diner.missTray[static_cast<std::size_t>(i)]>0) { miss=i; break; }
   if(miss<0) return false;
   diner.cursor=kActionEatMissBase+miss;
  } else return false;
  meal.confirmHeld[player]=true; meal.navHeld[player]=true; return true;
 }
 std::string counterMenuHint(unsigned player) const {
  if(player>=12 || counterPanel()!=1) return "";
  const auto& diner=meal.diners[player];
  std::string selected="Selected: ";
  if(diner.cursor<kFoodCount) {
   const auto& item=kMenu[static_cast<std::size_t>(diner.cursor)];
   selected+="Order "+std::string(item.name)+" ("+std::to_string(item.cost)+" ticket"+(item.cost==1?"":"s")+")";
  } else if(diner.cursor>=kActionEatMissBase && diner.cursor<kActionEatMissBase+kMissMenuCount) {
   const int food=diner.cursor-kActionEatMissBase;
   selected+="Eat "+std::string(kMissMenu[static_cast<std::size_t>(food)].name)+" ("+std::to_string(diner.missTray[static_cast<std::size_t>(food)])+" in tray)";
  } else if(diner.cursor==kActionFightAgain) selected+=counterFightIsPractice()?"Practice against the opening Golden Chicken":"Challenge the Golden Chicken";
  else if(diner.cursor==kActionLeave) selected+="Leave counter";
  else if(diner.cursor==kActionCook) selected+="Cook a bowl";
  else if(diner.cursor==kActionTalk) selected+="Talk to Mabel";
  else if(diner.cursor==kActionFestival) selected+="Super Bowl Ramen Festival";
  else if(diner.cursor==kActionAntidote) selected+="Buy Antidote (2 tickets)";
  else if(diner.cursor==kActionRest) selected+="Rest until morning";
  else if(diner.cursor==kActionKaedama) selected+="Order Kaedama: "+meal.kaedamaNextTitle+(meal.kaedamaArmed?" (press Confirm again to begin the cycle)":" (Second Helping, NG+)");
  else selected+="Talk to Mabel";
  selected+="\n";
  if(diner.fullness>=kTooFullToEat) return selected+"You're full. Fight option selects the chicken challenge.";
  if(diner.trayCount()+diner.missTrayCount()>=kTrayCapacity) return selected+"Your tray is full (6/6). Eat to free a slot.";
  if(diner.trayCount()+diner.missTrayCount()>0) return selected+"Food is on your tray. Choose food picks it to eat right away.";
  return selected+"Order food to eat it right away. Fight option selects the chicken challenge.";
 }
 // Discovery follows existing durable campaign facts, never app-global UI
 // preferences. New campaigns start hidden; restored counter visits stay known.
 bool bowlBuilderKnown() const { return story.visits>0 || hospital.observations>0 || (meal.counterOpen && counterAllowed()); }
 unsigned knownPauseFeatures() const {
  unsigned known=(1u<<0)|(1u<<1)|(1u<<5)|(1u<<6)|(1u<<7);
  if(bowlBuilderKnown()) known|=1u<<2;
  for(int stage:quests.stages) if(stage>0) { known|=1u<<3; break; }
  if(bowlBuilderKnown() || world.exploring || (world.visited&~1u)!=0) known|=1u<<4;
  if(story.catPresent()) known|=1u<<8;
  if(world.visited&(1u<<static_cast<unsigned>(AreaId::Canal))) known|=1u<<9;
  if(counterAllowed()) known|=1u<<10;
  return known;
 }
 // Once per Activity restore, before loading RTSTORY. Missing/invalid story records keep safe defaults.
 void beginStoryRestore() { story=Narrative{}; if(meal.counterOpen && counterAllowed()) story.emit(StoryEvent::CounterVisit); }
 // Interiors have no weather: the Technocopia lobby/research floor and the
 // restaurant interiors (Miss Ramen, Hurricane Betty's) are entered from the
 // world while world.exploring stays true, so outdoors() must exclude them
 // or rain draws inside. (Pixel feedback, 2026-11-08.)
 bool inInterior() const { return shopVisit.active || (world.exploring && world.area==AreaId::Market) || world.area==AreaId::TechnocopiaLobby || world.area==AreaId::TechnocopiaResearch || missInterior.active || missInterior.ordering || bettysInterior.active; }
 bool outdoors() const { if(marketFront.active && world.exploring && !meal.counterOpen && !fortuneBlocking() && !shopVisit.active) return true; /* the Market front is the street outside the hall */ return !meal.counterOpen && !fortuneBlocking() && !inInterior() && (opening.stage==OpeningStage::OutsideMarket || world.exploring); }
 Weather localWeather() const { return outdoors()?weather:Weather{}; }
 CatWeather catWeather() const { return localWeather().rainFelt()?CatWeather::Inclement:CatWeather::Calm; }
 // Hardware test 2026-12-11 (D15): native.cpp calls this every frame before
 // 0..6 step() calls. Resetting a live fight's presence to the humans-only
 // mask hid the crew: with the lone human down, fightOver() saw no living
 // present player, bossFightActive() went false so step() never restored the
 // crew, arena.step() then marked them disconnected, and progress.observe()
 // declared Defeat the frame the human went down. A live main-arena fight
 // keeps the crew in its presence; every other mode sets its own each step.
 void prepareArenaFrame(const std::array<Input,12>& in,unsigned presence) { if(fortuneBlocking() || world.exploring) return; for(int i=0;i<12;i++) if(in[static_cast<std::size_t>(i)].cancel) arena.cancelActions(i); const bool liveFight=arena.combat && opening.fightReady() && progress.result==RunResult::Active && !tutorial.active && !tutorialBoss.active && !targetChallenge.active; arena.setPresence(liveFight?companions.effectivePresence(presence&4095u):(presence&4095u)); }
 // The specific reason exploration is refused, for the HUD (Pixel feedback:
 // the old generic line never named the actual blocker). Empty when
 // exploration is allowed. The order matches beginExploration's checks.
 // A counter branch deferred this visit (collapsed debate, Not now,
 // restaurant/competition/late-night deferral) is not re-offered until
 // the next visit, so it must not block leaving: visits only advance
 // at the counter, and blocking exploration would soft-lock the party
 // there with a modal that cannot reopen. Only a pending branch that
 // can actually open now waits.
 bool counterStoryWaiting() const {
  const int quest=storyPendingQuest(quests,story.visits,StoryTrigger::Counter);
  if(quest<0) return false;
  if(quest==6 && !storyQuests.debate.open() && storyQuests.debate.closedAt==story.visits) return false;
  if(quest==6 && !storyQuests.debate.open() && debateOnFloor(quests)) return false;
  if(quest==15 && !storyQuests.restaurant.open() && storyQuests.restaurant.deferredAt==story.visits) return false;
  if(quest==23 && !storyQuests.competition.open() && storyQuests.competition.deferredAt==story.visits) return false;
  if(quest==13 && !storyQuests.lateNight.open() && storyQuests.lateNight.deferredAt==story.visits) return false;
  if(quest==kStormQuest && (stormRun.active || (!storyQuests.storm.open() && storyQuests.storm.deferredAt==story.visits))) return false;
  if(quest==kBrothQuest && !storyQuests.broth.open() && storyQuests.broth.deferredAt==story.visits) return false;
  if(quest==kEggQuest && (eggMarch.active || (!storyQuests.egg.open() && storyQuests.egg.deferredAt==story.visits))) return false;
  if(quest==kRecipeQuest && !storyQuests.recipe.open() && storyQuests.recipe.deferredAt==story.visits) return false;
  if(quest==kBrothCaseQuest && !storyQuests.brothCase.open() && storyQuests.brothCase.deferredAt==story.visits) return false;
  if(quest==kBowlQuest && !storyQuests.bowl.open() && storyQuests.bowl.deferredAt==story.visits) return false;
  if(quest==kNoodleQuest && !storyQuests.noodle.open() && storyQuests.noodle.deferredAt==story.visits) return false;
  if(quest==kRainQuest && !storyQuests.rain.open() && storyQuests.rain.deferredAt==story.visits) return false;
  if(quest==kMedicinalQuest && !storyQuests.medicinal.open() && storyQuests.medicinal.deferredAt==story.visits) return false;
  if(quest==kListeningQuest && !storyQuests.listening.open() && storyQuests.listening.deferredAt==story.visits) return false;
  if(quest==kTableQuest && !storyQuests.table.open() && storyQuests.table.deferredAt==story.visits) return false;
  if(quest==kOrderQuest && !storyQuests.order.open() && storyQuests.order.deferredAt==story.visits) return false;
  if(quest==kChairQuest && !storyQuests.chair.open() && storyQuests.chair.deferredAt==story.visits) return false;
  if(quest==kPanelQuest && !storyQuests.panel.open() && storyQuests.panel.deferredAt==story.visits) return false;
  return true;
 }
 std::string exploreRefusalReason() const {
  if(tutorial.active || tutorialBoss.active || targetChallenge.active) return "Finish moves practice first.";
  if(progress.shopOpen) return "Close the soy shop first.";
  if(builder.open) return "Close the Bowl Builder first.";
  if(fortuneBlocking()) return "Finish the fortune encounter first.";
  if(!counterAllowed()) return "Finish the fight first.";
  if(story.active) return "Close the story dialogue first.";
  if(cat.menuOpen) return "Close the cat menu first.";
  if(customer.open) return "Close the customer chat first.";
  if(cooking.open) return "Close the cooking modal first.";
  if(challenge.open) return "Close the pressure challenge first.";
  if(festival.open()) return "Close the festival first.";
  if(winter.modalActive()) return "Close the winter event first.";
  if(chats.active()) return "Close the chat first.";
  if(counterStoryWaiting()) return "A story moment is waiting at the counter.";
  return "";
 }
 // A15: why openCounter() would refuse, mirroring exploreRefusalReason.
 // The guard order matches openCounter(): the first failing guard names
 // the reason. Empty when the counter would open.
 std::string counterRefusalReason() const {
  if(progress.shopOpen) return "Close the soy shop first.";
  if(builder.open) return "Close the Bowl Builder first.";
  if(fortuneBlocking()) return "Finish the fortune encounter first.";
  if(chats.active()) return "Close the chat first.";
  if(!counterAllowed()) return "Finish the fight first.";
  if(world.exploring && world.area!=AreaId::Market) return "Return to the Market first.";
  return "";
 }
 // Market cat refusal (2026-12-18): why openCat() would refuse, in its
 // guard order, in the player's words. The HUD used one line for every
 // case ("Cat interaction needs an open counter, the stray to have
 // arrived, and customer dialogue closed."), which named conditions the
 // player could not see and missed most of the real ones. Empty when
 // openCat() would open or close the menu.
 std::string catRefusalReason() const {
  if(progress.shopOpen) return "Close the soy shop first.";
  if(builder.open) return "Close the Bowl Builder first.";
  if(fortuneBlocking()) return "Finish the fortune encounter first.";
  if(chats.active()) return "Close the chat first.";
  if(customer.open) return "Close the customer chat first.";
  if(cooking.open) return "Close the cooking modal first.";
  if(challenge.open) return "Close the pressure challenge first.";
  if(festival.open()) return "Close the festival first.";
  if(!meal.counterOpen) return "Open the ramen counter first.";
  if(!counterAllowed()) return "Finish the fight first.";
  if(cat.menuOpen) return "";
  if(story.active) return "Close the story dialogue first.";
  if(!story.catPresent()) return "The market cat has not arrived yet.";
  return "";
 }
 // The defeat handoff is a story event, not a voluntary menu action.
 // It must not be blocked by a queued counter story; that story remains pending.
 void openingDefeatGuidance() {
  // Session 0.1.51 finding 3: only the first loss is "expected". A
  // rematch loss (progress.defeats counts every campaign defeat) gets
  // its own line instead of repeating the first-loss lesson.
  ambientText=progress.defeats>1
   ? "You're cooked\nThe Golden Chicken is still too strong. Level up, then come back."
   : "You're cooked\nLosing the first Golden Chicken is expected. Level up, then come back.";
  // H-L1 (Boss 2026-11-21): name the errand path while it is still the
  // way to level up. Once the errand is done (F4: the second-defeat
  // lesson names no route back), the clause is dropped; the shared
  // guidance line fires on both defeats, so the gate is the durable
  // sequenceComplete flag, not the defeat count.
  if(!missInterior.sequenceComplete) ambientText+=" The errand, your first cook and serving Mabel pay 100 XP, enough for Level 2.";
  else { bool midPath=false; for(const auto& c:levels) if(c.level<2 && c.xp>0) midPath=true; if(midPath) ambientText+=" The errand paid 50 XP. Your first cook and serving Mabel pay the other 50, enough for Level 2."; }
  ambientText+="\n";
  {
   const auto& geno=npcDef(NpcId::Geno);
   ambientText+=std::string("\n")+geno.name+" ("+geno.title+"):\n";
   // F4: after a second defeat with the errand already complete
   // (RTMISSIN sequenceComplete, durable), the lesson no longer
   // re-sends the party to Miss Ramen; it names the retry instead.
   // The body never re-mentions the name bare (the header carries the
   // full title). F5: the errand-open body says the tour must finish
   // before bowls can be ordered, matching what the tour grants.
   // ADAPTATION (flagged for Boss): the audit's variant said "the
   // bowls are fetched", but sequenceComplete does not imply bowls on
   // a tray (ordering is separate and ticket-gated), so this variant
   // claims only that the errand is done.
   std::string dialogue;
   if(missInterior.sequenceComplete) dialogue="That chicken can wait. The errand is done. Eat well at the counter, open the Bowl Builder to strengthen your bowl and equipment, and return for sovereignty over the Sacred Ajitama when ready.";
   else {
    // Intuitiveness (F7): the route composes from the same first-hop
    // derivation the guide head uses, never a hand-restated copy; the
    // guide carries later hops on arrival.
    const auto genoDir=routeGateText(AreaId::SouthbridgeStreet);
    dialogue="That chicken can wait. "+(genoDir.empty()?std::string("Head to Southbridge Street"):genoDir)+".\nMiss Ramen, the old lunch car diner, still serves its house bowl, the #812. Cook the #812 with June, eat well, and return for sovereignty over the Sacred Ajitama.";
   }
   progress.genoGreeted=false; progress.changed();
   ambientText+=dialogue;
   genoScene.begin(std::move(dialogue));
   // Boss play-test 2026-12-13: the lesson plays at the Market front, 160 Green Street, and the
   // party walks into the hall through the lit doorway once Geno is done.
   if(marketFrontOnDefeat && world.exploring && world.area==AreaId::Market) marketFront.begin();
  }
  ambientTextTicks=1200;
 }
 // The domain show (Boss 2026-11-16, R2): the first opening victory
 // plays a vision in which Geno, Tenka Manmen no Hasha · Ajitama Musō
 // no Shinsen, draws his blade and the light wipes out every boss. The
 // scene starts at the victory observe transition, before the results
 // screen; the results follow on dismiss. The unlock lands at the
 // unlock beat (the Close beat), never at the start: the player watches
 // the demonstration first, then the grant (or the reprise, when the
 // Convergence already granted it).
 void beginDomainShow() {
  domainShowGranted=false;
  domainShowScene.begin();
  setDomainShowLine(DomainShowBeat::Draw);
 }
 void setDomainShowLine(DomainShowBeat beat) {
  const auto& geno=npcDef(NpcId::Geno);
  ambientText=std::string(geno.name)+" ("+geno.title+"):\n"+domainShowBeatLine(beat,domainShowGranted);
  ambientTextTicks=1200;
 }
 // The unlock beat: unlockDomain refuses duplicates, so whichever path
 // granted first wins and this call grants nothing when the Convergence
 // already unlocked the Domain. The return value picks the closing
 // line (grant vs reprise) and is the only record of this run's grant.
 void applyDomainShowGrant() { domainShowGranted=unlockDomain(domain); }
 bool beginExploration(unsigned presence) { if(tutorial.active || tutorialBoss.active || targetChallenge.active || progress.shopOpen || builder.open || fortuneBlocking() || !counterAllowed() || story.active || cat.menuOpen || customer.open || cooking.open || challenge.open || festival.open() || winter.modalActive() || chats.active() || counterStoryWaiting()) return false; progress.retryArmed=false; clearRegionalWipeRetry(); // A28/A8: leaving the post-fight screen disarms the retry; leaving for exploration ends the wipe return
  // Phase E1 recall: Explore while already exploring was a no-op;
  // it now recalls guidance (Quest line, arrow, expanded guide) for
  // the show window and acknowledges the objective afresh.
  if(world.exploring) { guidanceShowTicksLeft=kGuidanceShowTicks; guidanceIgnoredTicks=0; questReminderSpokenKey=-1; }
  if(!world.exploring) {
   const bool returnToFront=meal.counterOpen && marketFront.counterEnteredFromFront;
   marketFront.counterEnteredFromFront=false;
   meal.counterOpen=false; story.close(); cat.close(); customer.close();
   world.enter(presence);
   if(returnToFront) {
    marketFront.beginAtDoor();
    ambientText.clear(); ambientTextTicks=0;
   }
  }
  return true;
 }
 bool restoreWorldState(const std::string& text) { DistrictWorld candidate; if(!loadWorld(text,candidate)) return false; if(candidate.exploring && (!counterAllowed() || meal.counterOpen || story.active || cat.menuOpen || customer.open)) return false; world=candidate; refreshGateGuards(); return true; }
 void beginWinterRestore() { winter=WinterRomance{}; }
 bool openWinter(unsigned presence) { if(progress.shopOpen || builder.open || fortuneBlocking() || chats.active() || !counterAllowed() || !world.exploring || world.area!=AreaId::Canal) return false; winter.arrive(world.visits[1]); const bool opened=winter.open(world,presence&4095u); if(opened) for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) { recordFact(npcMemory,MemorySubject::Mira,NpcFact::Introduced,NpcKnowledgeSource::Direct,static_cast<int>(i),clock.day); recordFact(npcMemory,MemorySubject::Eli,NpcFact::Introduced,NpcKnowledgeSource::Direct,static_cast<int>(i),clock.day); } syncHandBuiltQuestMirrors(); return opened; }
 void beginWorldRestore() { world=DistrictWorld{}; }
 void beginWeatherRestore() { weather=Weather{}; }
 void beginCatRestore() { cat=MarketCat{}; }
 bool openCat() { if(progress.shopOpen || builder.open || fortuneBlocking() || chats.active() || customer.open || cooking.open || challenge.open || festival.open() || !meal.counterOpen || !counterAllowed()) return false; if(cat.menuOpen) { cat.close(); meal.requireRelease(); story.requireRelease(); return true; } return cat.open(story); }
 // Rest until morning (Susano M8): the Session-level rest path. Only at
 // the ramen counter, never during a boss encounter, never with a modal
 // open. Advances the Domain day and the WorldClock together by exactly
 // one day (campaign.h restAtCounter); a new day restores the Domain
 // charge when unlocked. On any guard failure nothing moves.
 bool restUntilMorning() {
  const bool modalOpen=progress.shopOpen || builder.open || challenge.open || cooking.open || customer.open || festival.open() || fortuneBlocking() || story.active || cat.menuOpen || winter.modalActive() || chats.active();
  const bool inBossEncounter=regional.has_value() || !encounterEnded();
  if(!restAtCounter(domain,clock,meal.counterOpen,inBossEncounter,modalOpen)) return false;
  progress.changed(); // the durable clock and Domain day moved: autosave trigger
  // No silent time skip (traversal refinement 2026-12-09): the rest
  // label states the cost before the press; this names the result.
  ambientText="Morning. Day "+std::to_string(clock.day)+" begins at 08:00."+(domain.domainUnlocked?" Domain charge ready.":"");
  ambientTextTicks=300;
  return true;
 }
 // Solo Bowl is a scene at the counter, not a visit counter. Opening the
 // counter does not play it; Square does, and Confirm continues the beats.
 void noteSoloBowl(bool changed) {
  if(hospital.observations>0) quests.discover(0);
  if(hospital.stage==HospitalStage::Routine) quests.activate(0);
  if(changed) { quests.unlockAchievement(0); if(quests.complete(0,3)) { ambientText="Quest complete: Solo Bowl. Reward: Solo Bowl achievement."; ambientTextTicks=bannerDwellTicks(ambientText,300,longerPrompts); } }
 }
 bool watchSoloBowl() {
  if(hospital.stage==HospitalStage::Epilogue) return false;
  const bool changed=hospital.observeCounterVisit();
  noteSoloBowl(changed);
  if(hospital.stage==HospitalStage::Epilogue) hospital.watching=false;
  return changed;
 }
 bool openCounter(const std::array<Input,12>* in=nullptr,unsigned presence=0) { if(progress.shopOpen || builder.open || fortuneBlocking() || chats.active() || !counterAllowed() || (world.exploring && world.area!=AreaId::Market)) return false; progress.retryArmed=false; clearRegionalWipeRetry(); // A28/A8: leaving the post-fight screen disarms the retry; opening the counter ends the wipe return
  if(debateFloor.active) leaveDebateFloor(); // the debate floor never runs on under the counter (every way in, the menu button too)
  if(medicinalTrial.active) leaveMedicinalTrial(); // nor does the blind trial
  if(listening.active) leaveListening(); // nor does the sitting
  if(unfinishedTable.active) leaveUnfinishedTable(); // nor does his table
  if(tastingRun.active) leaveTastingRun(); // nor does the tasting run
  if(fourthChair.active) leaveFourthChair(); // nor does the meal
  if(pressurePanel.active) leavePressurePanel(); // nor does the batch
  if(world.exploring) world.returnMarket(); if(!meal.counterOpen) { marketFront.counterEnteredFromFront=false; meal.open(); { const std::string crew=crewMomentText(CrewMoment::Counter,companions.mask,story.visits); if(!crew.empty()) { ambientText=crew; ambientTextTicks=240; } } story.emit(StoryEvent::CounterVisit); if(in!=nullptr) story.seedTalkRelease(*in,presence); hospital.seedTalk(in,presence); derivePressureChallengePending(); // H4: a restored q7 choice re-arms the challenge for this visit
  deriveStoryLoadoutRewards(); // D9-6: a torn q8/q9/q11/q15/q17/q23 completion re-derives its loadout grants for this visit
  // Tasting: each counter visit, every player tastes one new ingredient
  // (in catalog order) they do not own yet. After eight visits the tasting
  // set is complete; the counter is where tasting happens.
  static const char* kTastingOrder[]={"shio_tare","chicken_fat_oil","scallion_oil","sesame_oil","menma","ajitama","narutomaki","wood_ear"};
  for(auto& l:loadouts) for(const char* id:kTastingOrder) { const int idx=ingredientIndex(id); if(idx>=0 && !(l.ownedIngredients&(1u<<static_cast<unsigned>(idx)))) { grantIngredient(l,id); break; } }
  // Data-driven story quests (Phases C-G): the counter-visit clock is the
  // Narrative's visit count. Sync discovers/activates the quests whose
  // first beat has been reached, and record the Topology of Rain's
  // Topology of Rain's log comes from the gutter survey, not from
  // the weather at the visit (rain_survey.h).
  storySync(quests,story.visits,StoryTrigger::Counter);
  syncHandBuiltQuestMirrors(); // R1 M2: quest 1 follows the counter visit; quests 2 and 3 re-sync idempotently.
 } return true; }
 // C9-1 safe return (Boss decision 2026-11-12): the party walks back
 // to the Worcester Public Market from any outdoor area. The escape
 // valve for pockets whose every street gate is guarded (Canal and
 // Worcester Common with zero defeats): the gates stay guarded and
 // the counter stays Market-only; this is neither a gate crossing
 // nor a counter visit, so it grants no tasting, no Solo Bowl day,
 // no seals, and no XP. Availability mirrors beginExploration's
 // modal list: exploring, outside the Market, no fight, no modal,
 // not in an interior (Technocopia, Betty's), not in the Miss Ramen
 // ordering menu. An active Miss Ramen tour beat ends on retreat.
 // On any refusal nothing changes. On success the party arrives at the
 // Market spawn in exploration, and the Collect release guard is
 // set so a held Collect does not open the counter on arrival.
 // No save-format change: the arrival is ordinary RTWORLD state.
 // Noodles in the Storm (storm_delivery.h): the ride's start, tick and
 // end. The ride is transient: only the earned option reaches the save,
 // through the quest 17 marks byte, and the debrief at the counter
 // resolves it.
 void beginStormRun(unsigned presence) {
  stormRun.start(planStormRun(world.visited,bossProgress),storyQuests.storm.rallyChosen);
  storyQuests.storm.lastRideCold=false;
  meal.counterOpen=false; meal.disarmKaedama(); meal.requireRelease(); story.close(); cat.close(); customer.close(); progress.requireRelease();
  // Out the door into the Market, as Leave does. The clock only runs
  // in exploration, so a refused step-out costs no time.
  beginExploration(presence); world.requireRelease();
  ambientText=std::string("The riders hand you three bowls. They go cold in ")+stormClock(stormRun.secondsLeft())+". "+(stormRun.rally?"Rally the neighbors at the loading dock first.":"Mount your scooter (Dodge) outside and ride.");
  ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
 }
 // Teddy's Pickup: the window runs down every exploration tick; leaving
 // the Canal (or the street) ends the drill with nothing recorded.
 void stepPickup(unsigned presence) {
  if(!pickup.active) return;
  if(!world.exploring || world.area!=AreaId::Canal) { pickup.abandon(); return; }
  onPickupEvent(pickup.tick(),presence);
 }
 void onPickupEvent(PickupEvent ev,unsigned presence) {
  if(ev==PickupEvent::None) return;
  if(ev==PickupEvent::Caught || ev==PickupEvent::Missed) {
   ambientText=std::string(ev==PickupEvent::Caught?"Caught it. ":"Missed. ")+pickupCallText(pickup);
   ambientTextTicks=pickup.ticksLeft;
   return;
  }
  // Finished: the score, and on a win the footwork for whoever lacks it.
  ambientText=pickupResultText(pickup);
  if(pickup.won()) {
   std::string paid;
   for(unsigned p=0;p<12;p++) {
    if((presence&(1u<<p))==0) continue;
    const int idx=ingredientIndex(kPickupRewardIngredient);
    if(idx<0 || (loadouts[p].ownedIngredients&(1u<<static_cast<unsigned>(idx)))!=0) continue;
    grantIngredient(loadouts[p],kPickupRewardIngredient);
    if(!paid.empty()) paid+=", ";
    appendPlayerLabel(paid,p);
   }
   if(!paid.empty()) { ambientText+=" Teddy's footwork: Chicken Fat Oil, -10% dodge cooldown ("+paid+")."; applyBuilds(); progress.changed(); }
  }
  ambientText+="\n";
  ambientText+=kPickupTeddyLines[static_cast<std::size_t>(pickupTeddyLine%static_cast<int>(kPickupTeddyLines.size()))];
  pickupTeddyLine=(pickupTeddyLine+1)%static_cast<int>(kPickupTeddyLines.size());
  ambientTextTicks=ajitamaLoreDwellTicks(ambientText,longerPrompts);
 }
 // The pressure test: the needle sweeps every exploration tick; leaving
 // floor 6 ends the test with nothing lost (the suit stays sewn).
 void stepGearTest() {
  if(!gearTest.active) return;
  if(!world.exploring || world.area!=AreaId::TechnocopiaResearch) { gearTest.abandon(); return; }
  gearTest.tick();
 }
 void onGearBenchPress(unsigned i,unsigned presence) {
  if(gearTest.active) {
   const auto ev=gearTest.press();
   if(ev==GearTestEvent::Miss) ambientText=gearTestMissText(gearTest);
   else if(ev==GearTestEvent::Hit) ambientText=gearTestHitText(gearTest);
   else if(ev==GearTestEvent::Passed) {
    const unsigned added=gear.grant(presence);
    ambientText=kGearPassedText;
    if(added!=0) {
     std::string who;
     for(unsigned p=0;p<12;p++) if((added&(1u<<p))!=0) { if(!who.empty()) who+=", "; appendPlayerLabel(who,p); }
     ambientText+=" Pressure suit worn: stun taken -20%, +"+std::to_string(kGearMaxHealthBonus)+" max health ("+who+").";
     applyBuilds();
    }
    progress.changed();
   }
   ambientTextTicks=ajitamaLoreDwellTicks(ambientText,longerPrompts);
   return;
  }
  if(!gearOpen(clock.hour())) { ambientText=kGearClosedText; ambientTextTicks=ajitamaLoreDwellTicks(ambientText,longerPrompts); return; }
  if(!gear.met) {
   gear.met=true;
   ambientText=kGearMeetText;
   const auto hints=gearHintText(gear);
   if(!hints.empty()) ambientText+="\n"+hints;
   else ambientText+="\nMARGUERITE: You've got all three already? Hand them here.";
   markNpcDialogue(kGearMeetText);
   progress.changed();
  } else if(!gear.sewn) {
   if(gear.allScraps()) {
    gear.sewn=true;
    gearTest.start();
    ambientText=kGearSewText;
    progress.changed();
   } else {
    ambientText="MARGUERITE: Still short. "+std::to_string(gear.scrapCount())+" of "+std::to_string(kGearScrapCount)+".\n"+gearHintText(gear);
   }
  } else if(gear.owns(i)) {
   gear.toggleWorn(i);
   ambientText=gear.wears(i)?"MARGUERITE: Zip it all the way up.":"MARGUERITE: Hang it up properly, don't fold it.";
   ambientText+="\n";
   ambientText+=kGearAfterLines[static_cast<std::size_t>(gearLine%static_cast<int>(kGearAfterLines.size()))];
   gearLine=(gearLine+1)%static_cast<int>(kGearAfterLines.size());
   applyBuilds();
   progress.changed();
  } else {
   gearTest.start();
   ambientText="MARGUERITE: One more for you, then. Same pattern. Watch the gauge and press in the green.";
  }
  ambientTextTicks=ajitamaLoreDwellTicks(ambientText,longerPrompts);
 }
 void stepStormRun(unsigned presence) {
  if(!stormRun.active || !world.exploring) return;
  const auto ev=stormRun.step(world.area,world.walkers,presence&~companions.mask&4095u);
  if(ev==StormEvent::Rallied) { ambientText="The neighbors are out with umbrellas and boats. The bowls cool slower now."; ambientTextTicks=bannerDwellTicks(ambientText,180,longerPrompts); }
  else if(ev==StormEvent::Delivered) {
   const int left=kStormBowls-stormRun.deliveredCount();
   ambientText="Delivered to "+std::string(stormRun.stops[static_cast<std::size_t>(stormRun.lastDelivered)].who)+", still hot. "+std::to_string(left)+(left==1?" bowl":" bowls")+" left, "+stormClock(stormRun.secondsLeft())+" on the clock.";
   ambientTextTicks=bannerDwellTicks(ambientText,180,longerPrompts);
  }
  else if(ev==StormEvent::Finished) endStormRun();
 }
 // Ends the ride (every bowl delivered, the clock ran out, or the party
 // went back to the counter) and records what it earned.
 // The Great Chicken Sit-In (chicken_sitin.h): the eggs' start, tick and
 // end. The sit-in is transient: only the eggs saved reach the save,
 // through the quest 21 marks byte, and the debrief at the ring
 // resolves the option they earned.
 void beginSitIn() {
  sitIn.start(storyQuests.sitIn.attempts%2==1);
  if(storyQuests.sitIn.attempts<100000) ++storyQuests.sitIn.attempts;
  storyQuests.sitIn.lastWalkedOff=false;
  ambientText="You sit down in the ring. The chicken looks at you, then at the curb. The first egg is coming.";
  ambientTextTicks=bannerDwellTicks(ambientText,180,longerPrompts);
 }
 void leaveSitIn() {
  sitIn.abandon(); storyQuests.sitIn.lastWalkedOff=true;
  ambientText="You left the ring. The sit-in goes on without you, and so do the eggs. Press Confirm at the ring to sit in again.";
  ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
 }
 void stepSitIn(unsigned presence) {
  if(!sitIn.active) return;
  if(!world.exploring || world.area!=AreaId::Market || regional.has_value()) { leaveSitIn(); return; }
  const auto ev=sitIn.step(world.walkers,presence&~companions.mask&4095u);
  if(ev==SitInEvent::Caught) { ambientText=sitInCaughtLine(sitIn.saved()-1); ambientTextTicks=150; }
  else if(ev==SitInEvent::Cracked) { ambientText=sitInCrackedLine(sitIn.cracked()-1); ambientTextTicks=150; }
  else if(ev==SitInEvent::Finished) {
   const int saved=sitIn.saved();
   sitInRecord(quests,saved);
   sitIn.abandon();
   progress.changed();
   ambientText="The last egg has stopped rolling: "+std::to_string(saved)+" of "+std::to_string(kSitInEggs)+" saved. Press Confirm at the ring to tell the protesters.";
   ambientTextTicks=bannerDwellTicks(ambientText,300,longerPrompts);
  }
 }
 // The Topology of Rain (rain_survey.h): the gutter survey's start,
 // tick and end. Only the log reaches the save, through quest 4's marks.
 void leaveRainSurvey() {
  if(!rainSurvey.active) return;
  rainSurvey.abandon();
  ambientText="He closes the notebook mid-curve. The survey needs all fifteen drops; the bowl is still yours for the next rain.";
  ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
 }
 void stepRainSurvey(unsigned presence) {
  const unsigned humans=presence&~companions.mask&4095u;
  if(!rainSurvey.active) {
   if(!rainSurveyWaiting() || !weather.rainFelt()) return;
   bool atEdge=false;
   for(unsigned i=0;i<12;i++) if((humans&(1u<<i))!=0 && rainNearSpoutLine(world.area,world.walkers[i].x,world.walkers[i].z)) atEdge=true;
   if(!atEdge) return;
   rainSurvey.start(storyQuests.rain.attempts);
   if(storyQuests.rain.attempts<100000) ++storyQuests.rain.attempts;
   ambientText="The gutters are running. The mathematician opens his notebook at his table. Catch each drop in the bowl: stand under the spout where the water swells.";
   ambientTextTicks=bannerDwellTicks(ambientText,150,longerPrompts);
   return;
  }
  if(!world.exploring || world.area!=AreaId::Market || regional.has_value()) { leaveRainSurvey(); return; }
  const auto ev=rainSurvey.step(world.walkers,humans);
  if(ev==RainEvent::Call) { ambientText=rainCallText(rainSurvey); ambientTextTicks=60; }
  else if(ev==RainEvent::Caught) { ambientText=rainSurvey.lastCaught==static_cast<int>(rainSurvey.calls[static_cast<std::size_t>(rainSurvey.drip-1)])?"Caught. He circles it in his notebook.":"Caught. He frowns at his notebook."; ambientTextTicks=40; }
  else if(ev==RainEvent::Missed) { ambientText="Missed. It splashes on the stones."; ambientTextTicks=40; }
  else if(ev==RainEvent::Finished) {
   rainRecord(quests,rainSurvey.catches,rainSurvey.followed());
   progress.changed();
   ambientText=rainFinishedText(rainSurvey);
   ambientTextTicks=bannerDwellTicks(ambientText,300,longerPrompts);
  }
 }
 // The Great Ramen Debate's floor (debate_floor.h): the podium starts
 // it, the lamp and the objections run it, and holding it records the
 // argued position as quest 6's choice. A lost floor only ends the run.
 void leaveDebateFloor() {
  if(!debateFloor.active) return;
  debateFloor.abandon(); debateFloorDwell=0; debateFloorNeedsStepOff=true;
  ambientText="The moderator lowers the lamp; the room will wait. Step back onto the podium in the courtyard to take the floor again.";
  ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
 }
 void endDebateFloor(const char* text) {
  debateFloor.abandon(); debateFloorDwell=0; debateFloorNeedsStepOff=true;
  ambientText=text; ambientTextTicks=bannerDwellTicks(ambientText,300,longerPrompts);
 }
 void stepDebateFloor(unsigned presence) {
  const unsigned humans=presence&~companions.mask&4095u;
  if(!debateFloor.active) {
   if(!debateFloorWaiting()) { debateFloorDwell=0; return; }
   bool onPodium=false;
   for(unsigned i=0;i<12;i++) if((humans&(1u<<i))!=0 && debateOnPodium(world.area,world.walkers[i].x,world.walkers[i].z)) onPodium=true;
   // After a run ends, the podium waits for the speaker to step off,
   // so a lost floor never restarts under a player who stands still.
   if(!onPodium) { debateFloorDwell=0; debateFloorNeedsStepOff=false; return; }
   if(debateFloorNeedsStepOff) return;
   if(++debateFloorDwell<kPodiumDwellTicks) return;
   debateFloorDwell=0;
   debateFloor.start(debateFloorAttempts,debateFloorPosition(quests));
   if(debateFloorAttempts<100000) ++debateFloorAttempts;
   ambientText="The moderator swings the lamp over the chalk square. Stand in the light to speak; the other teams will throw objections at whoever holds it.";
   ambientTextTicks=bannerDwellTicks(ambientText,150,longerPrompts);
   return;
  }
  if(!world.exploring || world.area!=AreaId::Market || regional.has_value() || !debateOnFloor(quests)) { leaveDebateFloor(); return; }
  const auto ev=debateFloor.step(world.walkers,humans);
  if(ev==FloorEvent::Objection) { ambientText=debateFloorObjectionText(debateFloor); ambientTextTicks=50; }
  else if(ev==FloorEvent::Hit) { ambientText=kDebateFloorHitText; ambientTextTicks=45; }
  else if(ev==FloorEvent::Point) { ambientText=debateFloorPointText(debateFloor); ambientTextTicks=60; }
  else if(ev==FloorEvent::Lost) endDebateFloor(kDebateFloorLostText);
  else if(ev==FloorEvent::TimedOut) endDebateFloor(kDebateFloorTimeText);
  else if(ev==FloorEvent::Won) {
   const int position=debateFloorPosition(quests);
   debateFloor.abandon(); debateFloorDwell=0; debateFloorNeedsStepOff=true;
   if(storyDebateFloorWon(quests,progress,story.visits,progress.openingVictory)) {
    // The completion banner, rewards and XP, as when a counter branch
    // resolves; the banner keeps its "Quest complete: " lead, then
    // the room's applause.
    storyQuests.lastChoiceQuest=kDebateQuest; storyQuests.lastChoiceOption=position;
    storyChoiceFight(presence);
    ambientText+=ambientText.empty()?"The room applauds: motion carried.":" The room applauds: motion carried.";
   } else {
    ambientText="The room applauds, but the moderator has already closed the book on this debate.";
   }
   progress.changed();
   ambientTextTicks=bannerDwellTicks(ambientText,360,longerPrompts);
  }
 }
 // The Medicinal Bowl (medicinal_trial.h): the blind trial's start,
 // tick and end. Only the log reaches the save, through quest 9's marks.
 void leaveMedicinalTrial() {
  if(!medicinalTrial.active) return;
  medicinalTrial.abandon(); medicinalTrialDwell=0; medicinalTrialNeedsStepOff=true;
  ambientText=kTrialLeftText;
  ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
 }
 void stepMedicinalTrial(unsigned presence) {
  const unsigned humans=presence&~companions.mask&4095u;
  if(!medicinalTrial.active) {
   if(!medicinalTrialWaiting()) { medicinalTrialDwell=0; return; }
   bool onStart=false;
   for(unsigned i=0;i<12;i++) if((humans&(1u<<i))!=0 && trialOnStart(world.area,world.walkers[i].x,world.walkers[i].z)) onStart=true;
   // After a trial ends, the X waits for the party to step off, so a
   // finished trial never restarts under a player who stands still.
   if(!onStart) { medicinalTrialDwell=0; medicinalTrialNeedsStepOff=false; return; }
   if(medicinalTrialNeedsStepOff) return;
   if(++medicinalTrialDwell<kTrialStartDwell) return;
   medicinalTrialDwell=0;
   medicinalTrial.start(storyQuests.medicinal.attempts);
   if(storyQuests.medicinal.attempts<100000) ++storyQuests.medicinal.attempts;
   ambientText="The researcher lifts one lid: the Vinegar Tare. Follow that bowl through her colleague's swaps, then stand on the mat in front of it.";
   ambientTextTicks=bannerDwellTicks(ambientText,150,longerPrompts);
   return;
  }
  if(!world.exploring || world.area!=AreaId::Market || regional.has_value() || !trialQuestLive(quests) || !trialRunning(quests)) { leaveMedicinalTrial(); return; }
  const auto ev=medicinalTrial.step(world.walkers,humans);
  if(ev==TrialEvent::RoundStart && medicinalTrial.round>0) { ambientText="Trial "+std::to_string(medicinalTrial.round+1)+": she lifts the lid on the tare again."; ambientTextTicks=60; }
  else if(ev==TrialEvent::Claim) { ambientText=trialClaimText(medicinalTrial); ambientTextTicks=90; }
  else if(ev==TrialEvent::Right || ev==TrialEvent::Wrong) { ambientText=trialRevealText(medicinalTrial); ambientTextTicks=90; }
  else if(ev==TrialEvent::Finished) {
   trialRecord(quests,medicinalTrial.correct,medicinalTrial.contradictions);
   progress.changed();
   ambientText=trialFinishedText(medicinalTrial);
   ambientTextTicks=bannerDwellTicks(ambientText,300,longerPrompts);
   medicinalTrialNeedsStepOff=true;
  }
 }
 // The Listening Bowl (listening_bowl.h): the sitting's start, tick and
 // end. Only the log reaches the save, through quest 10's marks.
 void leaveListening() {
  if(!listening.active) return;
  listening.abandon(); listeningDwell=0; listeningNeedsStepOff=true;
  ambientText=kListenLeftText;
  ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
 }
 void stepListening(unsigned presence) {
  const unsigned humans=presence&~companions.mask&4095u;
  if(!listening.active) {
   if(!listeningWaiting()) { listeningDwell=0; return; }
   bool onStool=false;
   for(unsigned i=0;i<12;i++) if((humans&(1u<<i))!=0 && listenOnStool(world.area,world.walkers[i].x,world.walkers[i].z)) onStool=true;
   // After a sitting ends, the stool waits for the party to stand up,
   // so a finished sitting never restarts under a player who stays put.
   if(!onStool) { listeningDwell=0; listeningNeedsStepOff=false; return; }
   if(listeningNeedsStepOff) return;
   if(++listeningDwell<kListenStoolDwell) return;
   listeningDwell=0;
   listening.start(storyQuests.listening.attempts);
   if(storyQuests.listening.attempts<100000) ++storyQuests.listening.attempts;
   ambientText="He puts his hands round his tea and starts. Stay close enough to hear him, and walk out to meet anything loud before it reaches the bench.";
   ambientTextTicks=bannerDwellTicks(ambientText,150,longerPrompts);
   return;
  }
  if(!world.exploring || world.area!=AreaId::Market || regional.has_value() || !listenQuestLive(quests) || !listenSitting(quests)) { leaveListening(); return; }
  const auto ev=listening.step(world.walkers,humans);
  if(ev==ListenEvent::Coming) { ambientText=listenComingText(listening); ambientTextTicks=90; }
  else if(ev==ListenEvent::Hushed && listening.lastNoise>=0) { ambientText=listening.noises[static_cast<std::size_t>(listening.lastNoise)].def().hush; ambientTextTicks=120; }
  else if(ev==ListenEvent::Drowned && listening.lastNoise>=0) { ambientText=listening.noises[static_cast<std::size_t>(listening.lastNoise)].def().drown; ambientTextTicks=150; }
  else if(ev==ListenEvent::Finished) {
   listenRecord(quests,listening.heard,listening.skepticSpoke);
   progress.changed();
   ambientText=listenFinishedText(listening);
   ambientTextTicks=bannerDwellTicks(ambientText,300,longerPrompts);
   listeningNeedsStepOff=true;
  }
 }
 // The Unfinished Table (unfinished_table.h): the sitting's start, tick
 // and end. Only the log reaches the save, through quest 14's marks.
 void leaveUnfinishedTable() {
  if(!unfinishedTable.active) return;
  unfinishedTable.abandon(); unfinishedTableDwell=0; unfinishedTableNeedsStepOff=true;
  ambientText=kTableLeftText;
  ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
 }
 void stepUnfinishedTable(unsigned presence) {
  const unsigned humans=presence&~companions.mask&4095u;
  if(!unfinishedTable.active) {
   if(!unfinishedTableWaiting()) { unfinishedTableDwell=0; return; }
   bool onStool=false;
   for(unsigned i=0;i<12;i++) if((humans&(1u<<i))!=0 && tableOnStool(world.area,world.walkers[i].x,world.walkers[i].z)) onStool=true;
   // After a sitting ends, the stool waits for the party to stand up,
   // so a finished sitting never restarts under a player who stays put.
   if(!onStool) { unfinishedTableDwell=0; unfinishedTableNeedsStepOff=false; return; }
   if(unfinishedTableNeedsStepOff) return;
   if(++unfinishedTableDwell<kTableStoolDwell) return;
   unfinishedTableDwell=0;
   unfinishedTable.start(storyQuests.table.attempts);
   if(storyQuests.table.attempts<100000) ++storyQuests.table.attempts;
   return;
  }
  if(!world.exploring || world.area!=AreaId::Market || regional.has_value() || !tableQuestLive(quests) || !tableSitting(quests)) { leaveUnfinishedTable(); return; }
  const auto ev=unfinishedTable.step(world.walkers,humans);
  if(ev==TableEvent::Finished) {
   tableRecord(quests,unfinishedTable.placed,unfinishedTable.friendSeated());
   progress.changed();
   ambientText=tableFinishedText(unfinishedTable);
   ambientTextTicks=bannerDwellTicks(ambientText,300,longerPrompts);
   unfinishedTableNeedsStepOff=true;
  } else if(ev!=TableEvent::None) {
   ambientText=tableEventText(unfinishedTable,ev);
   const bool long_=ev==TableEvent::Remember || ev==TableEvent::Placed || ev==TableEvent::FriendSits || ev==TableEvent::Begin;
   ambientTextTicks=bannerDwellTicks(ambientText,long_?240:120,longerPrompts);
  }
 }
 // The Perfect Pressure (pressure_panel.h): the batch's start, tick and
 // end. Only the ending it earned reaches the save, through quest 7's
 // marks.
 void leavePressurePanel() {
  if(!pressurePanel.active) return;
  pressurePanel.abandon(); pressurePanelDwell=0; pressurePanelNeedsStepOff=true;
  ambientText=kPanelLeftText;
  ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
 }
 void stepPressurePanel(unsigned presence) {
  const unsigned humans=presence&~companions.mask&4095u;
  if(!pressurePanel.active) {
   if(!pressurePanelWaiting()) { pressurePanelDwell=0; return; }
   bool atTable=false;
   for(unsigned i=0;i<12;i++) if((humans&(1u<<i))!=0 && panelAtTable(world.area,world.walkers[i].x,world.walkers[i].z)) atTable=true;
   // After a batch ends, the table waits for the party to step away, so a
   // finished batch never restarts under a player who stays put.
   if(!atTable) { pressurePanelDwell=0; pressurePanelNeedsStepOff=false; return; }
   if(pressurePanelNeedsStepOff) return;
   if(++pressurePanelDwell<kPanelStartDwell) return;
   pressurePanelDwell=0;
   pressurePanel.start();
   if(storyQuests.panel.attempts<100000) ++storyQuests.panel.attempts;
   return;
  }
  if(!world.exploring || world.area!=AreaId::Market || regional.has_value() || !panelQuestLive(quests) || !panelRunning(quests)) { leavePressurePanel(); return; }
  const auto ev=pressurePanel.step(world.walkers,humans);
  if(ev==PanelEvent::Finished) {
   panelRecord(quests,pressurePanel.earned());
   progress.changed();
   ambientText=panelFinishedText(pressurePanel);
   ambientTextTicks=bannerDwellTicks(ambientText,300,longerPrompts);
   pressurePanelNeedsStepOff=true;
  } else if(ev!=PanelEvent::None && !(ev==PanelEvent::Spoon && ambientTextTicks>0)) {
   ambientText=panelEventText(pressurePanel,ev);
   const bool long_=ev==PanelEvent::Begin || ev==PanelEvent::Tasted || ev==PanelEvent::GenoTasted || ev==PanelEvent::Burst || ev==PanelEvent::PackedUp;
   ambientTextTicks=bannerDwellTicks(ambientText,long_?240:150,longerPrompts);
  }
 }
 // The Fourth Chair (fourth_chair.h): the meal's start, tick and end.
 // Only the ending it earned reaches the save, through quest 19's marks.
 void leaveFourthChair() {
  if(!fourthChair.active) return;
  fourthChair.abandon(); fourthChairDwell=0; fourthChairNeedsStepOff=true;
  ambientText=kChairLeftText;
  ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
 }
 void stepFourthChair(unsigned presence) {
  const unsigned humans=presence&~companions.mask&4095u;
  if(!fourthChair.active) {
   if(!fourthChairWaiting()) { fourthChairDwell=0; return; }
   bool onSeat=false;
   for(unsigned i=0;i<12;i++) if((humans&(1u<<i))!=0 && chairOnSeat(world.area,world.walkers[i].x,world.walkers[i].z)) onSeat=true;
   // After a meal ends, the chair waits for the party to stand up, so a
   // finished meal never restarts under a player who stays put.
   if(!onSeat) { fourthChairDwell=0; fourthChairNeedsStepOff=false; return; }
   if(fourthChairNeedsStepOff) return;
   if(++fourthChairDwell<kChairSitDwell) return;
   fourthChairDwell=0;
   fourthChair.start(storyQuests.chair.attempts);
   if(storyQuests.chair.attempts<100000) ++storyQuests.chair.attempts;
   return;
  }
  if(!world.exploring || world.area!=AreaId::Market || regional.has_value() || !chairQuestLive(quests) || !chairSitting(quests)) { leaveFourthChair(); return; }
  const auto ev=fourthChair.step(world.walkers,humans);
  if(ev==ChairEvent::Finished) {
   chairRecord(quests,fourthChair.earned());
   progress.changed();
   ambientText=chairFinishedText(fourthChair);
   ambientTextTicks=bannerDwellTicks(ambientText,300,longerPrompts);
   fourthChairNeedsStepOff=true;
  } else if(ev!=ChairEvent::None) {
   ambientText=chairEventText(fourthChair,ev);
   const bool long_=ev==ChairEvent::Begin || ev==ChairEvent::Poured || ev==ChairEvent::JuneArrives || ev==ChairEvent::JuneSits || ev==ChairEvent::FriendLeft;
   ambientTextTicks=bannerDwellTicks(ambientText,long_?240:150,longerPrompts);
  }
 }
 // The Impossible Order (impossible_order.h): the tasting run's start,
 // tick and end. Only the log reaches the save, through quest 16's marks.
 void leaveTastingRun() {
  if(!tastingRun.active) return;
  tastingRun.abandon(); tastingRunDwell=0; tastingRunNeedsStepOff=true;
  ambientText=kOrderLeftText;
  ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
 }
 void stepTastingRun(unsigned presence) {
  const unsigned humans=presence&~companions.mask&4095u;
  if(!tastingRun.active) {
   if(!tastingRunWaiting()) { tastingRunDwell=0; return; }
   bool onStool=false;
   for(unsigned i=0;i<12;i++) if((humans&(1u<<i))!=0 && orderOnStool(world.area,world.walkers[i].x,world.walkers[i].z)) onStool=true;
   // After a run ends, the stool waits for the party to stand up, so a
   // finished run never restarts under a player who stays put.
   if(!onStool) { tastingRunDwell=0; tastingRunNeedsStepOff=false; return; }
   if(tastingRunNeedsStepOff) return;
   if(++tastingRunDwell<kOrderStoolDwell) return;
   tastingRunDwell=0;
   tastingRun.start(storyQuests.order.attempts);
   if(storyQuests.order.attempts<100000) ++storyQuests.order.attempts;
   return;
  }
  if(!world.exploring || world.area!=AreaId::Market || regional.has_value() || !orderQuestLive(quests) || !orderSitting(quests)) { leaveTastingRun(); return; }
  const auto ev=tastingRun.step(world.walkers,humans);
  if(ev==OrderEvent::Finished) {
   orderRecord(quests,tastingRun.saneMet,tastingRun.oddMet);
   progress.changed();
   ambientText=orderFinishedText(tastingRun);
   ambientTextTicks=bannerDwellTicks(ambientText,300,longerPrompts);
   tastingRunNeedsStepOff=true;
  } else if(ev!=OrderEvent::None) {
   ambientText=orderEventText(tastingRun,ev);
   const bool long_=ev==OrderEvent::Read || ev==OrderEvent::Met || ev==OrderEvent::Begin;
   ambientTextTicks=bannerDwellTicks(ambientText,long_?240:150,longerPrompts);
  }
 }
 // The Alleyway Chairman (alley_chairman.h): the approach's start, tick
 // and end. Only the outcome reaches the save, through quest 12's marks.
 void beginChairman() {
  chairman.start(storyQuests.chairman.attempts,world.walkers);
  if(storyQuests.chairman.attempts<100000) ++storyQuests.chairman.attempts;
  storyQuests.chairman.lastWalkedOff=false;
  chairmanConfirmHeld.fill(true);
  ambientText="You take the saucer. It is warm and very full. The Chairman is by the side door, watching it. Walk while it watches the door; freeze when its ears twitch.";
  ambientTextTicks=bannerDwellTicks(ambientText,180,longerPrompts);
 }
 void leaveChairman() {
  chairman.abandon(); storyQuests.chairman.lastWalkedOff=true;
  ambientText="You left with the saucer. The Chairman watches you go. Press Confirm at the regulars' crate to try again.";
  ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
 }
 void stepChairman(const std::array<Input,12>& in,unsigned presence) {
  if(!chairman.active) { chairmanConfirmHeld.fill(true); return; }
  if(!world.exploring || world.area!=AreaId::Market || regional.has_value()) { leaveChairman(); return; }
  const unsigned humans=presence&~companions.mask&4095u;
  unsigned edges=0;
  for(unsigned i=0;i<12;i++) {
   const bool down=(humans&(1u<<i))!=0 && in[i].connected && !in[i].cancel && (in[i].interact || in[i].fire);
   if(down && !chairmanConfirmHeld[i]) edges|=1u<<i;
   chairmanConfirmHeld[i]=down;
  }
  const bool sitting=chairman.phase==ChairmanPhase::Sit;
  const auto ev=chairman.step(world.walkers,humans,edges);
  if(ev==ChairmanEvent::Twitch) { ambientText="Its ears twitch."; ambientTextTicks=40; }
  else if(ev==ChairmanEvent::Look) { ambientText="The Chairman is looking. Nobody moves."; ambientTextTicks=60; }
  else if(ev==ChairmanEvent::SaucerDown) { ambientText="You set the saucer down. The Chairman turns and looks at you. Hold still."; ambientTextTicks=150; }
  else if(ev==ChairmanEvent::Flinch) { ambientText=sitting?chairmanSitFlinchLine():chairmanFlinchLine(chairman); ambientTextTicks=bannerDwellTicks(ambientText,150,longerPrompts); }
  else if(ev==ChairmanEvent::Accepted || ev==ChairmanEvent::Left || ev==ChairmanEvent::Bored) {
   chairmanRecord(quests,ev==ChairmanEvent::Accepted,chairman.flinches,ev==ChairmanEvent::Bored);
   chairman.abandon();
   progress.changed();
   ambientText=ev==ChairmanEvent::Accepted?"The Chairman drinks. Press Confirm at the regulars' crate to tell them."
    :ev==ChairmanEvent::Bored?"The Chairman got bored and walked off down the alley. Press Confirm at the regulars' crate to tell them."
    :"Three flinches. The Chairman is over the fence. Press Confirm at the regulars' crate to tell them.";
   ambientTextTicks=bannerDwellTicks(ambientText,300,longerPrompts);
  }
 }
 void endStormRun() {
  if(stormRun.active) stormRun.abandon();
  const int option=stormRun.outcome();
  const int hot=stormRun.deliveredCount();
  if(option>=0) {
   stormSetRidden(quests,option);
   ambientText="The storm run is over: "+std::to_string(hot)+" of "+std::to_string(kStormBowls)+" bowls arrived hot. Go back to the counter and tell the riders.";
  } else {
   stormResetChain(quests); storyQuests.storm.lastRideCold=true;
   ++storyQuests.storm.coldRuns;
   if(storyQuests.storm.coldRuns>=kStormMaxColdRuns) {
    quests.choices[kStormQuest]=2;
    quests.chosenAt[kStormQuest]=static_cast<std::uint8_t>(std::clamp(story.visits,0,255));
    quests.complete(kStormQuest,2); // Failed delivery: Sad ending, no Rider's Tare granted
    progress.changed();
    ambientText="Every bowl went cold a second time! The riders close up for the night. The storm shift is lost, and there is no Rider's Tare this time.";
   } else {
    ambientText="Every bowl went cold ("+std::to_string(storyQuests.storm.coldRuns)+"/"+std::to_string(kStormMaxColdRuns)+"). One more chance at the counter before the delivery fails!";
   }
  }
  storyQuests.storm.close(); storyQuests.storm.deferredAt=-1;
  progress.changed();
  ambientTextTicks=bannerDwellTicks(ambientText,300,longerPrompts);
 }
 // Fourth Egg Syndrome (fourth_egg_march.h): the march's start, tick and end.
 // The march is transient: only the earned option reaches the save,
 // through the quest 11 marks byte, and the debrief at the counter
 // resolves it.
 void beginEggMarch(unsigned presence) {
  EggVenue venue=planEggVenue(world.visited,bossProgress);
  // Liberation needs the opening won (storyChoose's needsVictory gate);
  // without it the venue is the speech alone, so a won fight can never
  // leave a debrief the counter refuses to resolve.
  if(!progress.openingVictory) venue.chicken=BossId::Count;
  meal.counterOpen=false; meal.disarmKaedama(); meal.requireRelease(); story.close(); cat.close(); customer.close(); progress.requireRelease();
  if(venue.area==AreaId::Count) {
   // No district the march can walk to yet (fresh campaign): nothing
   // starts, and the activists ask again next visit.
   storyQuests.egg.deferredAt=story.visits;
   beginExploration(presence); world.requireRelease();
   ambientText="The activists look at the map. Every street out of the Market is still guarded. They will wait until the way is open.";
   ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
   return;
  }
  // The march starts before the step outside, so the counter no
  // longer reads quest 11 as waiting; it forms behind the leader once
  // the party is out the door.
  eggMarch.start(venue,world.area,0.f,0.f);
  beginExploration(presence); world.requireRelease();
  unsigned lead=0; while(lead<11 && ((presence&~companions.mask)&(1u<<lead))==0) ++lead;
  eggMarch.start(venue,world.area,world.walkers[lead].x,world.walkers[lead].z);
  ambientText="The march falls in behind you with its banners. Lead them to "+eggVenueLine(venue)+". They walk slower than you: keep them close and bring them through each gate.";
  ambientTextTicks=bannerDwellTicks(ambientText,260,longerPrompts);
 }
 void stepEggMarch(unsigned presence) {
  if(!eggMarch.active || !world.exploring || regional.has_value()) return;
  const auto ev=eggMarch.step(world.area,world.walkers,presence&~companions.mask&4095u);
  auto say=[&](const std::string& line,int ticks) { ambientText=line; ambientTextTicks=bannerDwellTicks(line,ticks,longerPrompts); };
  if(ev==EggEvent::LeftBehind) say("The march stopped. They will not follow a leader they cannot see. Go back for them before they lose heart.",200);
  else if(ev==EggEvent::Rejoined) say("The march picks up its banners and follows again.",150);
  else if(ev==EggEvent::ArrivedAtVenue) say(eggMarch.venue.chicken!=BossId::Count?"The march has reached the restaurant. Press Confirm to face the chicken at full strength, or hold here with them for the speech.":"The march has reached the shop. Hold here with them while they give the speech.",260);
  else if(ev==EggEvent::SpeechDone) finishEggMarch(1);
  else if(ev==EggEvent::Dispersed) finishEggMarch(-1);
 }
 // Ends the march: an earned option (0 the fight, 1 the speech) is
 // recorded for the debrief; -1 means the march went home.
 void finishEggMarch(int option) {
  eggMarch.abandon();
  if(option>=0) {
   eggSetMarched(quests,option);
   ambientText=std::string(eggOutcomeLine(option))+" Go back to the counter and tell the activists.";
  } else {
   eggResetChain(quests); storyQuests.egg.lastMarchDispersed=true;
   ++storyQuests.egg.dispersals;
   if(storyQuests.egg.dispersals>=kEggMaxDispersals) {
    storyChoose(quests,progress,kEggQuest,2,story.visits,progress.openingVictory);
    storyQuests.egg.lastMarchDispersed=false;
    ambientText="The march lost heart a second time and went home for good! Everyone settles for three eggs, and there is no Four-Egg Tare this time.";
   } else {
    ambientText="The march lost heart and went home ("+std::to_string(storyQuests.egg.dispersals)+"/"+std::to_string(kEggMaxDispersals)+"). One final march remains at the counter!";
   }
  }
  storyQuests.egg.close(); storyQuests.egg.deferredAt=-1;
  progress.changed();
  ambientTextTicks=bannerDwellTicks(ambientText,300,longerPrompts);
 }
 // Whether Collect (Square) would return the party to the Market right
 // now. The touch bar's RETURN TO MARKET button reads the same answer,
 // so it never offers a retreat that Square would refuse.
 bool retreatToMarketAllowed() const {
  if(!world.exploring || world.area==AreaId::Market || missInterior.ordering || shopVisit.active || bettysInterior.active) return false; // Technocopia interiors included: Collect always recovers (playtest 2026-12-08)
  if(meal.counterOpen || progress.shopOpen || builder.open || fortuneBlocking() || !counterAllowed() || regional.has_value() || story.active || cat.menuOpen || customer.open || cooking.open || challenge.open || festival.open() || winter.modalActive() || chats.active()) return false;
  return true;
 }
 bool retreatToMarket(unsigned presence) {
  if(!retreatToMarketAllowed()) return false;
  if(!world.retreatToMarket(presence)) return false;
  progress.changed(); // the Android autosave trigger: the party's district changed (no new save record)
  missInterior.endBeat(); // the retreat interrupts the tour beat
  retreatNeedsCollectRelease=true;
  ambientText=partyView(presence).solo()?"You return to the Worcester Public Market.":"The party returns to the Worcester Public Market.";
  ambientTextTicks=240;
  // The retreat is not a shortcut through the storm: it ends the ride,
  // and the bowls not yet delivered go cold.
  if(stormRun.active) endStormRun();
  // Leaving the march behind sends it home: a retreat is not a
  // shortcut to the venue.
  if(eggMarch.active) finishEggMarch(-1);
  return true;
 }
 // F1 (Canal retreat softlock): the Market story branch consumes the
 // exploration frame while pending but renders nowhere in the world
 // view, so a player who misses the counter-only text sees only the
 // stuck return banner. These expose the pending branch so native.cpp
 // can show it. Open iff the party is exploring in the Market and a
 // Market story quest is pending and not deferred this visit.
 bool marketStoryModalOpen() const {
  if(!world.exploring || world.area!=AreaId::Market) return false;
  const int quest=storyPendingQuest(quests,world.visits[0],StoryTrigger::Market);
  if(quest<0) return false;
  if(quest==13) return storyQuests.lateNight.open() || storyQuests.lateNight.deferredAt!=world.visits[0];
  if(quest==kSitInQuest) return storyQuests.sitIn.open() && !sitIn.active;
  if(quest==kChairmanQuest) return storyQuests.chairman.open() && !chairman.active;
  if(quest==storyQuests.marketDeferredQuest && world.visits[0]==storyQuests.marketDeferredAt) return false;
  return true;
 }
 std::string marketStoryModalText() const {
  if(!marketStoryModalOpen()) return "";
  if(storyPendingQuest(quests,world.visits[0],StoryTrigger::Market)==kSitInQuest) return sitInModalText(quests,storyQuests.sitIn);
  if(storyPendingQuest(quests,world.visits[0],StoryTrigger::Market)==kChairmanQuest) return chairmanModalText(quests,storyQuests.chairman);
  return storyText(quests,world.visits[0],StoryTrigger::Market,false,storyQuests.selection,&storyQuests.debate,&storyQuests.restaurant,&storyQuests.competition,&storyQuests.lateNight,clock.minuteOfDay);
 }
 // Quest rewards for the Bowl Builder: completing a story quest grants the
 // bowls, techniques, and ingredients its data promises, to all four
 // players (matching the soy grant, which goes to every player). The mapping
 // follows the catalog's unlock strings: the Perfect Pressure quest is the
 // engineering quest (Pressure Extraction + Forged Iron Bowl); the restaurant
 // owner's quest is the black-garlic restaurant quest (Artisan Bowl + Black
 // Garlic Mayu); the lab researcher studies ingredients (Kombu); the
 // struggling restaurant's topping is Chashu; the activists are fiery
 // (Chili Oil); the delivery riders' hearty tare is Miso; the Last Bowl is
 // the major late-game quest (Imperial Bowl); and completing all 20 story
 // quests is the legendary questline (Legendary Worcester Bowl).
 void grantStoryLoadoutRewards(int quest) {
  for(auto& l:loadouts) {
   if(quest==7) { grantTechnique(l,"pressure_extraction"); grantBowl(l,"forged_iron"); }
   if(quest==8) { grantBowl(l,"artisan"); grantIngredient(l,"black_garlic_mayu"); }
   if(quest==9) grantIngredient(l,"kombu");
   if(quest==15) grantIngredient(l,"chashu");
   if(quest==11) grantIngredient(l,"chili_oil");
   if(quest==17) grantIngredient(l,"miso_tare");
   if(quest==23) grantBowl(l,"imperial");
  }
  // Completing the full 20-quest line is the legendary questline.
  if(allStoryQuestsComplete()) for(auto& l:loadouts) grantBowl(l,"legendary_worcester");
 }
 bool allStoryQuestsComplete() const {
  for(int quest:kStoryQuestOrder) if(quests.stages[static_cast<std::size_t>(quest)]!=3) return false;
  return true;
 }
 // H4 (G-006 section 5, G-008 T1): pressureChallengePending is transient
 // and is never saved, so a restore after the quest-7 choice would lose
 // the Perfect Pressure challenge (and its rewards) forever: the choice
 // is one-shot, the rewards are granted only on challenge success. Derive
 // the flag from durable state instead: the choice was made and some
 // loadout still lacks a reward. The grants are idempotent, and the
 // Susano all-items grant owns all three, so the predicate is false once
 // the rewards are earned. Called at each counter visit (openCounter)
 // and after the quest restore (native.cpp restoreQuests); never during
 // a tick, so closing the challenge at the counter still suppresses the
 // reopen for the rest of the visit. No save record is added.
 bool loadoutMissingPressureRewards(const PlayerLoadout& l) const {
  const int t=techniqueIndex("pressure_extraction"), b=bowlIndex("forged_iron"), g=ingredientIndex("pressure_broth");
  if(t<0 || b<0 || g<0) return true;
  return !(l.ownedTechniques&(1u<<static_cast<unsigned>(t))) || !(l.ownedBowls&(1u<<static_cast<unsigned>(b))) || !(l.ownedIngredients&(1u<<static_cast<unsigned>(g)));
 }
 void derivePressureChallengePending() {
  if(quests.choices[7]==0 || quests.marks[7]!=0) return;
  for(const auto& l:loadouts) if(loadoutMissingPressureRewards(l)) { pressureChallengePending=true; pressureChallengeClosedAtCounter=false; return; }
 }
 // D9-6 (Boss 2026-11-22): story loadout rewards are derived from
 // durable RTQUEST state, modeled exactly on derivePressureChallenge-
 // Pending (H4). A NEW RTQUEST beside OLD RTLOADOUTs (a rejected
 // RTLOADOUT falls back to defaults beside a newer RTQUEST) loses the
 // choice's loadout grants; this re-derives them from quests.stages
 // alone. Quest 7 is EXCLUDED: its rewards are earned only on Perfect
 // Pressure challenge success, and H4 re-arms the challenge instead.
 // Ownership only, never auto-equip; grants are idempotent bit-sets.
 // Called at each counter visit (openCounter) and after the quest
 // restore (native.cpp restoreQuests); never during a tick. No save
 // record is added.
 void deriveStoryLoadoutRewards() {
  for(int q:{8,9,11,15,17,23}) if(quests.stages[static_cast<std::size_t>(q)]==3) grantStoryLoadoutRewards(q);
  if(allStoryQuestsComplete()) for(auto& l:loadouts) grantBowl(l,"legendary_worcester");
 }
 // R1 M2: the driver mirrors for quests 1..3, the single writer of
 // stages 1..3 (discover/activate/complete with the D9-5 ending codes;
 // see gameplay/quest_views.h). Called on counter visits, fortune and
 // winter steps, and after each driver/quest restore (native.cpp), so
 // a torn bundle self-heals. It is idempotent and a no-op on fresh
 // driver state; it is replay-hash-neutral ONLY for replays whose
 // paths never trigger a mirror (mirrors intentionally advance
 // QuestLog.stages, hence saveQuests output, when a driver has
 // advanced). Quest 0 keeps its own mirror in openCounter.
 void syncHandBuiltQuestMirrors() {
  // Quest depth pass 2: hand-built completions were silent (story
  // completions announce in PR #69). Announce each newly completed
  // quest once, on the transition only: restores and repeat syncs
  // with the stage already complete stay quiet.
  const std::array<std::uint8_t,4> before{quests.stages[0],quests.stages[1],quests.stages[2],quests.stages[3]};
  mirrorHandBuiltQuests(quests,story,fortune,winter);
  // Quest depth 4: name the achievement each completion grants, and
  // join simultaneous completions into one banner instead of letting
  // the last overwrite the rest. An existing quest-complete banner
  // from this same visit (Solo Bowl in openCounter) is kept and the
  // new completions append to it.
  std::string banner;
  for(int q=1;q<=3;q++) if(before[static_cast<std::size_t>(q)]!=3 && quests.stages[static_cast<std::size_t>(q)]==3) {
   const QuestRecord* rec=questRecord(q);
   if(rec==nullptr) continue;
   if(!banner.empty()) banner+=" ";
   banner+=std::string("Quest complete: ")+rec->title+".";
   if(rec->reward.achievement>=0 && rec->reward.achievement<kAchievementCount)
    banner+=" Reward: "+std::string(kAchievementNames[static_cast<std::size_t>(rec->reward.achievement)])+" achievement.";
  }
  if(!banner.empty()) {
   if(ambientTextTicks>0 && ambientText.starts_with("Quest complete: ")) ambientText+=" "+banner;
   else ambientText=banner;
   // Quest depth 5: dwell follows the reading budget (and Longer
   // prompts) like every other banner; a fixed 300 ticks gave a
   // two-completion banner under half its reading time.
   ambientTextTicks=bannerDwellTicks(ambientText,300,longerPrompts);
  }
 }
 void storyChoiceFight(unsigned presence) {
  if(storyQuests.lastChoiceQuest==-1) return;
  const int quest=storyQuests.lastChoiceQuest, option=storyQuests.lastChoiceOption;
  storyQuests.lastChoiceQuest=-1;
  // Quest depth 4: completing the last of the 20 story quests grants
  // the Legendary Worcester Bowl below; capture whether this
  // completion newly grants it so the banner can name it.
  const int legendaryIdx=bowlIndex("legendary_worcester");
  bool legendaryNew=false;
  if(allStoryQuestsComplete() && legendaryIdx>=0)
   for(const auto& l:loadouts) if((l.ownedBowls&(1u<<static_cast<unsigned>(legendaryIdx)))==0) legendaryNew=true;
  if(quest==7) {
   // Perfect Pressure: the engineers' loadout rewards (Pressure Extraction
   // technique + Forged Iron Bowl) are earned through the cooking-engineering
   // challenge, not granted by the dialogue choice. The Boiler Tare
   // narrative reward was already granted by storyChoose. Open the challenge
   // modal; the loadout rewards are granted on success. The legendary-bowl
   // questline check still runs here (completing all 20 story quests is
   // independent of the challenge).
   pressureChallengePending=true;
   challenge.openChallenge();
   if(allStoryQuestsComplete()) for(auto& l:loadouts) grantBowl(l,"legendary_worcester");
  } else {
   grantStoryLoadoutRewards(quest);
  }
  if(progressionV2Enabled) awardXp(presence,kStoryQuestCompletionXp,false,"Story quest complete");
  // Completion feedback (quest/errand depth audit 2026-12-09): the
  // choice grants soy/achievement (storyChoose), loadout parts
  // (grantStoryLoadoutRewards) and XP with no announcement; the
  // result text arrives next visit and the journal names rewards,
  // but the completion moment itself was silent. Announce it on the
  // ambient banner, naming every granted part. Quest 7's loadout
  // parts are challenge-earned, not granted here, so they are not
  // named as granted. Text only; no grant logic changes.
  {
   const QuestRecord* rec=questRecord(quest);
   std::string banner="Quest complete: "+std::string(rec!=nullptr&&rec->title!=nullptr?rec->title:"")+".";
   std::string parts;
   auto addPart=[&](const std::string& name){ if(!parts.empty()) parts+=", "; parts+=name; };
   const QuestOptionDef* opt=storyOption(quest,option);
   if(opt!=nullptr) {
    if(opt->reward.soy>=0 && opt->reward.soy<static_cast<int>(kSoy.size())) addPart(kSoy[static_cast<std::size_t>(opt->reward.soy)].name);
    else if(opt->reward.achievement>=0 && opt->reward.achievement<kAchievementCount) addPart(std::string(kAchievementNames[static_cast<std::size_t>(opt->reward.achievement)])+" achievement");
   }
   if(rec!=nullptr && quest!=7) {
    if(rec->reward.bowl>=0 && rec->reward.bowl<static_cast<int>(kBowls.size())) addPart(kBowls[static_cast<std::size_t>(rec->reward.bowl)].name);
    if(rec->reward.technique>=0 && rec->reward.technique<static_cast<int>(kTechniques.size())) addPart(std::string(kTechniques[static_cast<std::size_t>(rec->reward.technique)].name)+" technique");
    if(rec->reward.ingredient>=0 && rec->reward.ingredient<static_cast<int>(kIngredients.size())) addPart(std::string(kIngredients[static_cast<std::size_t>(rec->reward.ingredient)].name)+" ingredient");
   }
   if(legendaryNew) addPart(kBowls[static_cast<std::size_t>(legendaryIdx)].name);
   if(!parts.empty()) banner+=" Reward: "+parts+".";
   if(progressionV2Enabled) banner+=" +"+std::to_string(effectiveXpGrant(kStoryQuestCompletionXp,false))+" XP each.";
   ambientText=banner; ambientTextTicks=bannerDwellTicks(ambientText,300,longerPrompts);
  }
  if(quest==21 && option==2) startHungryFight(presence);
 }
 // A fresh fight owns no cinematic: the def/QTE/target clear sits with
 // the runner reset, or a restart mid-cutscene strands the Session: the
 // def stays set with an unbegun QTE, the runner is reset, and the
 // freeze branch swallows every step forever (arena ticks frozen, no
 // re-trigger). Found by the video-cutscene tests 2026-11-16; the
 // strand pre-exists video (beats strand identically) and is reachable
 // on device via pause-menu Restart, which has no cinematic guard.
 void startHungryFight(unsigned presence) { closeQteCooldown=300;blackHoleQteFired=false;bossCluckCountdown=360;rearmPhaseCinematics();transitionCutscene.reset();videoPending=0;cinematicDef=nullptr;cinematic.reset();phaseCinematicTarget=-1;if(fortuneBlocking() || genoScene.active || domainShowScene.active) return; forceCloseMap(map); progress.beginRun(RunKind::Rematch); clearNpcDialogueOnFightStart(); ambientText.clear(); ambientTextTicks=0; winter.progress.close(); winter.continuation.close(); world.returnMarket(); arena=makeOpeningFight(); applyBuilds(); companions.syncSlots(presence,false); arena.companionMask=companions.mask; arena.setPresence(companions.effectivePresence(presence)); { const int h=std::max(1,CompanionState::countBits(presence)); companions.resetForFight(scalingHealthFor(goldenOpeningScaling(),h)*arena.finalPhase); } meal.applyHunger(arena); meal.beginFight(); story.close(); cat.close(); }
 // RESTART FIGHT: resets only the fight (with current hunger). During the opening it only resets the hidden fight.
 void restartFight(unsigned presence) { if(fortuneBlocking() || genoScene.active || domainShowScene.active) return; if(!opening.fightReady()) { rearmPhaseCinematics();transitionCutscene.reset();videoPending=0;cinematicDef=nullptr;cinematic.reset();phaseCinematicTarget=-1;arena=makeOpeningFight(); meal.counterOpen=false; return; } startHungryFight(presence); }
 // REGIONAL RESTART (Batch S0, A7): rebuilds the active regional
 // fight from the SAME constructor the trigger used, with the same
 // presence mask and the same builds, without touching boss
 // progress. The wipe path is unchanged; restart is an additional
 // option from the pause menu. Returns false (fight intact) when
 // no regional fight is active, when a scene blocks restarts, or
 // when the constructor's guards no longer pass. The guards are
 // pre-checked BEFORE the live fight is discarded, so a refused
 // restart never strands the player in exploration. The
 // constructors mark discovery and (for Susano) count the attempt,
 // so bossProgress is snapshotted before reconstruction and
 // restored after: RTBOSS is byte-identical across a restart. A
 // pending regional entrance cinematic is cleared with the old
 // fight, or the fresh fight would run the stale intro and then
 // re-arm a second one. Restart drains nothing: mastery XP the
 // discarded attempt already banked through stepRegionalFight
 // stays banked, exactly as on a wipe, and a spent Domain charge
 // is not refunded, exactly as on a wipe.
 bool restartRegionalFight(unsigned presence) {
  if(fortuneBlocking() || genoScene.active || domainShowScene.active) return false;
  if(!regional.has_value()) return false;
  const BossId id=regional->id();
  if(id==BossId::GoldenChicken) { if(!goldenRematchAvailable(bossProgress)) return false; }
  else if(id==BossId::SusanoChicken) { if(!susanoGateOpen(bossProgress,domain) || bossProgress.susanoDefeated) return false; }
  else if(bossProgress.bosses[static_cast<std::size_t>(id)].defeated) return false;
  const BossProgress progressBefore=bossProgress;
  const bool introPending=cinematicDef!=nullptr && std::string(cinematicDef->trigger)=="regional_entrance";
  regional.reset();
  if(introPending) { cinematicDef=nullptr; cinematic.reset(); }
  bool started=false;
  if(id==BossId::GoldenChicken) started=startGoldenRematch(presence);
  else if(id==BossId::SusanoChicken) started=startSusanoFight(presence);
  else started=startRegionalFight(id,presence);
  bossProgress=progressBefore;
  return started;
 }
 // A8: rebuild the wiped encounter from the no-fight state, through
 // the same constructors the A7 restart uses, with the same
 // snapshot/restore discipline: bossProgress is byte-identical
 // across the retry (a Susano retry does not count a new attempt),
 // the entrance cinematic replays, and Susano restarts at stage 1.
 // Guards mirror restartRegionalFight; on any failure the offer
 // clears and no fight starts (fail closed). The offer always
 // clears on entry: a retry press is spent whether or not the
 // rebuild succeeds, so a stale offer never re-fires.
 bool retryRegionalWipeFight(unsigned presence) {
  if(!regionalWipeRetry.has_value()) return false;
  const BossId id=*regionalWipeRetry;
  clearRegionalWipeRetry();
  if(fortuneBlocking() || genoScene.active || domainShowScene.active) return false;
  if(regional.has_value()) return false;
  if(!wipeRetryChallengeable(id)) return false;
  const BossProgress progressBefore=bossProgress;
  bool started=false;
  if(id==BossId::GoldenChicken) started=startGoldenRematch(presence);
  else if(id==BossId::SusanoChicken) started=startSusanoFight(presence);
  else started=startRegionalFight(id,presence);
  bossProgress=progressBefore;
  return started;
 }
 // BOSS SUITE (Batch S1, Opening path S2): the real state machine. The suite runs a
 // fresh session (lobby bindings restored read-only at entry) and
 // steps from the top of step(), before the clock, weather, and
 // Domain-day advances, so it costs zero world time. Fights reuse
 // the campaign encounter constructors through startSuiteEncounter
 // (guard-free, no campaign marking) and the campaign opening
 // handoff through startSuiteOpeningFight; the suite tails suppress
 // every record* call. Tier presets overwrite the in-memory slot
 // arrays plus progress kind (Rematch) and progress result
 // (Active) deterministically at entry and on every tier switch,
 // over whatever the restore derived. The S0 stub API at the bottom of
 // this block is retained for S0-test compatibility:
 // enterBossSuiteStub forwards to enterBossSuite, the three mirror
 // fields track the real struct, and bossSuiteStubText returns the
 // frozen S0 text. Production code uses the real methods only;
 // retiring the stub API needs an S0-test update owned by the
 // coordinator.
 void syncSuiteMirrors() {
  bossSuiteStub=suite.active;
  bossSuiteStubDodgeHeld=suite.dodgeHeld;
  bossSuiteStubExitRequested=suite.exitRequested;
 }
 static int countPresence(unsigned presence) {
  int n=0;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) n++;
  return n;
 }
 // Install a tier preset over all 12 slots, deterministically: the
 // same tier always yields the same slot state, whatever the
 // restore derived. Levels, loadouts, and mastery come from the
 // tier tables in gameplay/boss_suite.h; soy needs kind Rematch
 // (combatSoy returns None while kind is Opening) plus the
 // equipped soy and owned bits. progress.result is Active so the
 // fight reads live. Profiles, slot bindings, campaign progress,
 // and the credit log are untouched: presets own slot state only.
 void installSuitePreset(SuiteTier tier) {
  const CharacterLevel level=suiteTierLevel(tier);
  const PlayerLoadout loadout=suiteTierLoadout(tier);
  const TechniqueMastery mst=suiteTierMastery(tier);
  for(int i=0;i<12;i++) {
   levels[i]=level;
   loadouts[i]=loadout;
   mastery[i]=mst;
   progress.equipped[static_cast<std::size_t>(i)]=suiteTierSoy(tier);
   progress.owned[static_cast<std::size_t>(i)]=suiteTierSoyOwned(tier);
  }
  progress.kind=RunKind::Rematch;
  progress.result=RunResult::Active;
  if(suite.kitsApplied) applySuiteKits();
  applyBuilds();
 }
 // RT-8: lay each slot's chosen kit over the tier preset (in-memory
 // only, like the preset itself): the bowl and its ingredients, the
 // sauce (with its owned bit), and the antidote count. Techniques,
 // level and mastery stay the tier's. Every slot gets its kit, so a
 // player who left or never touched the screen fights with the kit it
 // holds (the tier default unless they changed it).
 void applySuiteKits() {
  for(int i=0;i<12;i++) {
   const auto& k=suite.kits[static_cast<std::size_t>(i)];
   auto& l=loadouts[i];
   l.bowl=k.items.bowl;
   l.ingredients=k.items.ingredients;
   l.ownedBowls|=k.items.ownedBowls;
   l.ownedIngredients|=k.items.ownedIngredients;
   const Soy soy=validSoy(k.soy)?k.soy:Soy::None;
   progress.equipped[static_cast<std::size_t>(i)]=soy;
   progress.owned[static_cast<std::size_t>(i)]|=1u|(1u<<static_cast<unsigned>(soy));
   meal.diners[static_cast<std::size_t>(i)].antidotes=std::clamp(k.antidotes,0,kSuiteKitMaxAntidotes);
  }
 }
 // RT-8: open the item loadout for the chosen row. Kits persist for the
 // session while the tier is unchanged; a new tier rebuilds them from
 // that tier's preset. Each present slot's latches seed from its current
 // input so the Confirm that opened the screen cannot also act on it.
 void openSuiteLoadout(SuiteFightKind kind,BossId id,const std::array<Input,12>& in,unsigned presence) {
  if(!suite.kitsBuilt || suite.kitsTier!=suite.tier) {
   for(auto& k:suite.kits) k=suiteDefaultKit(suite.tier);
   suite.kitsTier=suite.tier;
   suite.kitsBuilt=true;
  }
  for(unsigned i=0;i<12;i++) {
   auto& k=suite.kits[i];
   k.ready=false;
   k.row=static_cast<int>(SuiteKitRow::Ready);
   k.seen=(presence&(1u<<i))!=0;
   k.navHeld=k.sideHeld=true;
   k.confirmHeld=in[i].interact; k.dodgeHeld=in[i].dodge;
  }
  suite.pendingKind=kind;
  suite.pendingBoss=id;
  suite.kitPresent=presence;
  suite.screen=SuiteScreen::Loadout;
 }
 // RT-8: start the pending fight with every slot's kit. Nobody blocks:
 // the host starts whenever they choose, and AWAY or late slots go with
 // the kit they hold.
 bool startSuiteFightWithKits(unsigned presence) {
  suite.kitsApplied=true;
  if(launchSuiteFight(suite.pendingKind,suite.pendingBoss,presence)) return true;
  suite.screen=SuiteScreen::Select; // defensive: a refused launch never strands the loadout screen
  return false;
 }
 // RT-8: one loadout tick. Each present, connected slot drives its own
 // kit with its own latches; the host's Start row launches, the host's
 // Back returns to boss select, anyone else's Back clears their Ready.
 void stepSuiteLoadout(const std::array<Input,12>& in,unsigned presence,int host) {
  suite.kitPresent=presence;
  unsigned connected=0;
  for(unsigned i=0;i<12;i++) {
   if((presence&(1u<<i))==0) continue;
   auto& k=suite.kits[i];
   const Input& p=in[i];
   if(!p.connected) continue;
   connected|=1u<<i;
   if(!k.seen) { k.seen=true; k.navHeld=k.sideHeld=true; k.confirmHeld=p.interact; k.dodgeHeld=p.dodge; continue; } // late joiner: seed latches, act next tick
   const float z=Arena::safe(p.z),x=Arena::safe(p.x);
   int nav=0,side=0;
   if(z<-0.5f) { if(!k.navHeld) nav=-1; k.navHeld=true; } else if(z>0.5f) { if(!k.navHeld) nav=1; k.navHeld=true; } else if(z<=0.3f && z>=-0.3f) k.navHeld=false;
   if(x<-0.5f) { if(!k.sideHeld) side=-1; k.sideHeld=true; } else if(x>0.5f) { if(!k.sideHeld) side=1; k.sideHeld=true; } else if(x<=0.3f && x>=-0.3f) k.sideHeld=false;
   const bool confirm=p.interact && !k.confirmHeld;
   const bool back=p.dodge && !k.dodgeHeld;
   k.confirmHeld=p.interact; k.dodgeHeld=p.dodge;
   const bool isHost=static_cast<int>(i)==host;
   if(nav!=0) k.row=(k.row+nav+kSuiteKitRowCount)%kSuiteKitRowCount;
   if(side!=0 && !k.ready) {
    switch(static_cast<SuiteKitRow>(k.row)) {
     case SuiteKitRow::Bowl: suiteKitCycleBowl(k,side); break;
     case SuiteKitRow::Sauce: suiteKitCycleSoy(k,side); break;
     case SuiteKitRow::Antidotes: suiteKitStepAntidotes(k,side); break;
     case SuiteKitRow::Ingredient: { const int n=static_cast<int>(kIngredients.size()); k.browse=((k.browse+side)%n+n)%n; break; }
     default: break;
    }
   }
   if(confirm) {
    switch(static_cast<SuiteKitRow>(k.row)) {
     case SuiteKitRow::Ingredient: if(!k.ready) suiteKitToggleIngredient(k,k.browse); break;
     case SuiteKitRow::QuickStart: { const SuiteKit d=suiteDefaultKit(suite.tier); k.items=d.items; k.soy=d.soy; k.antidotes=d.antidotes; k.ready=!isHost; k.row=static_cast<int>(SuiteKitRow::Ready); break; }
     case SuiteKitRow::Ready:
      if(isHost) { suite.kitConnected=connected; startSuiteFightWithKits(presence); return; }
      k.ready=!k.ready; break;
     default: break;
    }
   }
   if(back) {
    if(isHost) { suite.screen=SuiteScreen::Select; return; }
    k.ready=false;
   }
  }
  suite.kitConnected=connected;
 }
 // Enter the suite (the enterBossSuite JNI calls this on every
 // surface creation). Idempotent: the struct resets only on first
 // activation, so selection, tier, attempts, and best times
 // survive rotation and surface recreation. The opening priming
 // and the preset install run on EVERY call: a restore overlay can
 // reset the opening to newGame() (the startOpening JNI) and a
 // restore can re-derive slot state, and both repairs are
 // deterministic overwrites of suite-owned state. The session is
 // never reset here: lobby bindings survive.
 void enterBossSuite() {
  if(!suite.active) { suite=BossSuite{}; suite.active=true; }
  opening=MarketOpening::afterOrder(); // MANDATORY: without Fight-stage priming, every Java HUD fight branch reads the suite as a dialogue scene
  installSuitePreset(suite.tier);
  syncSuiteMirrors();
 }
 // True while a suite fight of either kind is live: the fight
 // screen with a live encounter, or the fight screen on the
 // Opening kind (the main arena holds that fight, so there is no
 // regional to test). Select and results read false. The one
 // predicate for the Java fight flag (bossFightActive), the
 // launch guard, and the restart guard.
 bool suiteFightLive() const {
  if(!suite.active || suite.screen!=SuiteScreen::Fight) return false;
  if(regional.has_value()) return true;
  return suite.fightKind==SuiteFightKind::Opening;
 }
 // Launch a suite fight from the select screen (or the results
 // retry): install the currently selected tier, start the
 // guard-free fight, latch the fight, count the attempt. The
 // two-argument form launches encounters (the S1 shape); the
 // kind form launches either kind. Returns false when a fight is
 // already live, when the suite is inactive, when the Opening
 // kind names any boss but the Golden Chicken, or when the id
 // has no encounter; the screen stays where it was.
 bool launchSuiteFight(BossId id,unsigned presence) { return launchSuiteFight(SuiteFightKind::Encounter,id,presence); }
 bool launchSuiteFight(SuiteFightKind kind,BossId id,unsigned presence) {
  if(!suite.active || suiteFightLive()) return false;
  if(kind==SuiteFightKind::Opening) {
   if(id!=BossId::GoldenChicken) return false;
   if(!startSuiteOpeningFight(presence)) return false;
   // The preset installs AFTER the handoff: beginRun sets kind
   // Opening, and combatSoy reads None while kind is Opening, so
   // installing first would silently drop the tier soy. The
   // install sets kind Rematch (the S1 soy mechanism) and
   // re-applies builds over the fresh arena. No fight mechanic
   // reads kind (only combatSoy, observe's openingVictory flag,
   // and progressText key on it), so the fight itself is the
   // opening fight, with the tier soy live and openingVictory
   // staying clear on a suite victory.
   installSuitePreset(suite.tier);
   suite.screen=SuiteScreen::Fight;
   suite.fightKind=SuiteFightKind::Opening;
   suite.fightBoss=BossId::GoldenChicken;
   suite.fightRow=suiteTimeRowFor(kind,id); // S3: the persisted-times row; 14 is the Opening row
   suite.fightTier=suite.tier;
   suite.fightPartySize=std::max(1,countPresence(presence));
   suite.openingAttempts=std::min(100000,suite.openingAttempts+1); // soak depth 4: attempt counters saturate
   return true;
  }
  installSuitePreset(suite.tier);
  if(!startSuiteEncounter(id,presence)) return false;
  suite.screen=SuiteScreen::Fight;
  suite.fightKind=SuiteFightKind::Encounter;
  suite.fightBoss=id;
  suite.fightRow=suiteTimeRowFor(kind,id); // S3: the persisted-times row
  suite.fightTier=suite.tier;
  suite.fightPartySize=std::max(1,countPresence(presence));
  suite.attempts[static_cast<std::size_t>(id)]=std::min(100000,suite.attempts[static_cast<std::size_t>(id)]+1); // soak depth 4
  return true;
 }
 // Restart the live suite fight (the restartSuiteFight JNI, from
 // the suite pause menu). The guard-free helpers restart rematch
 // and Susano fights that restartRegionalFight refuses in a fresh
 // suite session, and rebuild the opening fight through the same
 // handoff a fresh launch uses (restarting mid-cutscene or
 // mid-QTE rebuilds cleanly: the handoff preamble clears the
 // cinematic state). Returns false unless a suite fight is live.
 bool restartSuiteFight(unsigned presence) {
  if(!suiteFightLive()) return false;
  if(suite.fightKind==SuiteFightKind::Opening) {
   if(!startSuiteOpeningFight(presence)) { suite.screen=SuiteScreen::Select; return false; }
   installSuitePreset(suite.tier); // restart equals a fresh launch: the same preset, the same construction
   suite.fightBoss=BossId::GoldenChicken;
   suite.fightRow=suiteTimeRowFor(suite.fightKind,suite.fightBoss); // S3: restart re-fights the same row; re-derived so restart never depends on launch state
   suite.fightTier=suite.tier;
   suite.fightPartySize=std::max(1,countPresence(presence));
   suite.openingAttempts=std::min(100000,suite.openingAttempts+1); // soak depth 4: attempt counters saturate
   return true;
  }
  if(!regional.has_value()) return false;
  const BossId id=regional->id();
  regional.reset();
  if(cinematicDef!=nullptr && std::string(cinematicDef->trigger)=="regional_entrance") { cinematicDef=nullptr; cinematic.reset(); } // a pending entrance cinematic must not freeze the restarted fight (the suite skips entrances)
  installSuitePreset(suite.tier); // restart equals a fresh launch: the same preset, the same construction
  if(!startSuiteEncounter(id,presence)) { suite.screen=SuiteScreen::Select; return false; }
  suite.fightBoss=id;
  suite.fightRow=suiteTimeRowFor(suite.fightKind,suite.fightBoss); // S3: restart re-fights the same row; re-derived so restart never depends on launch state
  suite.fightTier=suite.tier;
  suite.fightPartySize=std::max(1,countPresence(presence));
  suite.attempts[static_cast<std::size_t>(id)]=std::min(100000,suite.attempts[static_cast<std::size_t>(id)]+1); // soak depth 4
  return true;
 }
 // Abandon the live suite fight back to the select screen (the
 // abandonSuiteFight JNI, from the suite pause menu). No defeat,
 // no best-time update, no campaign marking: the fight simply
 // ends. An opening fight restores the arena to the fresh
 // session-default construction (makeOpeningFight), the state a
 // fresh suite session holds, and the cinematic state clears
 // with it. Returns false unless a suite fight is live.
 bool abandonSuiteFight() {
  if(!suite.active || suite.screen!=SuiteScreen::Fight) return false;
  if(suite.fightKind==SuiteFightKind::Opening) {
   arena=makeOpeningFight();
   cinematicDef=nullptr; cinematic.reset(); transitionCutscene.reset(); videoPending=0; phaseCinematicTarget=-1;
   suite.screen=SuiteScreen::Select;
   return true;
  }
  regional.reset();
  if(cinematicDef!=nullptr && std::string(cinematicDef->trigger)=="regional_entrance") { cinematicDef=nullptr; cinematic.reset(); }
  suite.screen=SuiteScreen::Select;
  return true;
 }
 // Latch a suite result BEFORE regional.reset(): the arena ticks
 // and phase/stage live on the encounter, and snapshot slot 121
 // falls back to the idle main arena once the encounter is gone.
 // Victory updates the session-only best time for the
 // boss/tier/start-party-size key; defeat records no best time.
 // S3 also latches the persisted-times row (from the fight latch)
 // and the session best BEFORE the update, which the results
 // delta line and the trailer read. Called from the suite tails
 // in stepRegionalFight only.
 void latchSuiteResult(bool victory) {
  if(!regional.has_value()) return;
  suite.resultKind=SuiteFightKind::Encounter;
  suite.resultBoss=regional->id();
  suite.resultVictory=victory;
  suite.resultTicks=regional->arena().ticks;
  suite.resultPhase=regional->susanoStage()>0?regional->susanoStage():regional->bossPhase();
  suite.resultPartySize=suite.fightPartySize;
  suite.resultTier=suite.fightTier;
  suite.resultRow=suite.fightRow;
  suite.resultPriorBest=victory?suite.bestTimeForResult():-1; // latched BEFORE the update below, or every delta would read zero; defeat keeps -1: no delta is ever computed for a defeat
  suite.recordResultVictory();
  suite.screen=SuiteScreen::Results;
 }
 // Latch a suite Opening result BEFORE any reset: the arena ticks
 // and boss phase live on the main arena, and the suite tail must
 // capture them on the resolving tick. The Opening best-time key
 // is separate from the rematch key (same BossId, different
 // fight); recordResultVictory owns the key choice. S3 also latches
 // the persisted-times row (from the fight latch) and the session
 // best BEFORE the update, which the results delta line and the
 // trailer read. Called from the suite tail in stepSuiteOpeningFight only.
 void latchSuiteOpeningResult(bool victory) {
  suite.resultKind=SuiteFightKind::Opening;
  suite.resultBoss=BossId::GoldenChicken;
  suite.resultVictory=victory;
  suite.resultTicks=arena.ticks;
  suite.resultPhase=arena.boss.phase;
  suite.resultPartySize=suite.fightPartySize;
  suite.resultTier=suite.fightTier;
  suite.resultRow=suite.fightRow;
  suite.resultPriorBest=victory?suite.bestTimeForResult():-1; // latched BEFORE the update below, or every delta would read zero; defeat keeps -1: no delta is ever computed for a defeat
  suite.recordResultVictory();
  suite.screen=SuiteScreen::Results;
 }
 // Step a live suite Opening fight (Batch S2): the campaign
 // main-fight tail (the branch at the end of step(), after the
 // counter and retry prelude) with suite tails and suite
 // per-tick guards. The order mirrors the campaign tail exactly:
 // phase-cinematic freeze, close/black-hole QTE freeze, phase
 // cinematic start, QTE starts, antidote plus per-tick soy,
 // arena step, ring shake, mastery and participation guards,
 // cluck countdown, observe plus the suite tail. The suite
 // branch returns before the step head, so none of this runs
 // through the campaign tail; duplicating the branch order here
 // (not the fight mechanics, which stay in Arena and the QTE
 // helpers) is what keeps the suite fight the campaign fight.
 void stepSuiteOpeningFight(const std::array<Input,12>& in,unsigned presence) {
  // Defensive: a resolved run never steps again. The latch moves
  // the screen to Results on the resolving tick, so this only
  // fires if a caller steps a stale fight directly.
  if(progress.result!=RunResult::Active) return;
  if(cinematicDef!=nullptr && (std::string(cinematicDef->id)=="phoenix_awakening" || std::string(cinematicDef->id)=="poltriumph")) {
   if(transitionCutscene.inBeats()) { stepTransitionBeats(in,presence); return; }
   if(!cinematic.finished) stepCinematic(in,presence);
   if(cinematic.finished) applyPhaseCinematicOutcome(presence);
   return;
  }
  if(cinematicDef==&closeQteDef()) {
   if(!cinematic.finished)stepCinematic(in,presence);
   if(cinematic.finished)applyCloseQteOutcome(in,presence);
   return;
  }
  if(cinematicDef==&blackHoleQteDef()) {
   if(!cinematic.finished)stepCinematic(in,presence);
   if(cinematic.finished)applyBlackHoleQteOutcome(presence);
   return;
  }
  if(startPhaseCinematic(in,presence)) { stepTransitionBeats(in,presence); return; }
  if(startBlackHoleQte(presence)) { stepCinematic(in,presence); return; }
  if(startCloseQte(in,presence)) {stepCinematic(in,presence);return;}
  for(unsigned i=0;i<12;i++) {
   const bool held=(presence&(1u<<i)) && in[i].connected && !in[i].cancel && in[i].guard && in[i].interact;
   if(held && !antidoteHeld[i]) useAntidote(i);
   antidoteHeld[i]=held;arena.soy[i]=progress.combatSoy(i);
  }
  if(companions.mask!=0u) {
   auto effIn=in;
   companions.synthesizeCombatInputs(effIn,arena,presence,arena.boss.x,arena.boss.z,arena.boss.state,true,true);
   const int hpBefore=arena.targetHealth;
   arena.chickenPressureEnabled=chickenPressure;
   arena.step(effIn);
   companions.stepSelfCure(arena);
   companions.observeBossDamage(arena,hpBefore,arena.targetHealth);
  } else {
   arena.chickenPressureEnabled=chickenPressure;
   arena.step(in);
  }
  afterChickenPressureStep();
  if(arena.boss.ringImpact) camera.shake(20,0.3f); // the transition ring lands: a short camera shake (disabled under reduced motion)
  // Suite per-tick guards (S2, mirroring S1's regional guards):
  // mastery XP banks nothing (zero the accumulators without
  // granting, so tier builds never drift), participation credit
  // is never observed, and hunger never ticks (D-S14). There is
  // no Domain-spend site on the main-arena path: the spend block
  // lives in stepRegionalFight only, and the main arena never
  // sets domainActive, so the Domain guard here is structural
  // and the S2 suite pins the charge intact across the fight.
  for(auto& row:arena.masteryXp) row.fill(0);
  if(arena.combat && arena.targetHealth>0 && arena.boss.state!=BossState::Defeated &&
     (arena.boss.state==BossState::Flight || arena.boss.state==BossState::Approach || arena.boss.state==BossState::Recovery)) {
   if(--bossCluckCountdown<=0) {
    bossCluckCountdown=720;
    for(auto& p:arena.players) if(p.connected) p.events|=65536u;
   }
  }
  const bool suiteSwHolding=companions.stepSecondWind(arena,presence);
  const bool suiteWon=arena.poltriumphDefeated && arena.boss.phase==3 && arena.targetHealth==0;
  if((!suiteSwHolding || suiteWon) && progress.observe(arena,companions.effectivePresence(presence))) {
   // Suite tail: latch boss, ticks, and phase on the resolving
   // tick, and suppress every campaign effect of the campaign
   // tail: no recordOpeningVictory, no beginDomainShow, no
   // defeat guidance, no world.enter, no meal.reward.
   // observe() itself moves only the suite-owned progress
   // counters (victories/defeats/result); kind is Rematch, so
   // openingVictory stays clear, and the exit reset plus
   // re-restore erase the counters (pinned by the S2 isolation
   // extension in the S2 suite).
   latchSuiteOpeningResult(progress.result==RunResult::Victory);
  }
  // No meal.reward: the campaign tail grants win tickets once
  // poltriumphDefeated lands; the suite grants nothing.
 }
 // One suite tick. The host slot (lowest present AND connected,
 // recomputed every tick) drives the screens; other players'
 // inputs are ignored on the screens, and a fight steps all
 // present players normally. Selection survives host changes. The
 // edge latches are single global latches in the S0 stub shape:
 // each tick compares the current host input against the stored
 // latch, with NO re-seed on a host change, so a Back edge held by
 // a newly handed-over host fires on the first tick (pinned by the
 // S0 handover tests). Edge tracking runs every tick, including
 // during fights, so the latches reflect reality when the results
 // screen appears. With no host the latches are preserved, so a
 // hold carried across a full disconnect cannot fire as a fresh
 // edge on reconnect, but a live fight still steps: presence
 // survives disconnect, and the campaign fight never freezes for
 // a lost controller.
 void stepBossSuite(const std::array<Input,12>& in,unsigned presence) {
  int host=-1;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && in[i].connected) { host=static_cast<int>(i); break; }
  suite.lastHost=host;
  if(host<0) {
   syncSuiteMirrors();
   if(suite.screen==SuiteScreen::Fight) {
    if(regional.has_value()) { updatePartyCamera(in,presence); camera.update(cinematicDef,cinematic,reducedMotion); stepRegionalFight(in,presence); }
    else if(suite.fightKind==SuiteFightKind::Opening) { updatePartyCamera(in,presence); camera.update(cinematicDef,cinematic,reducedMotion); stepSuiteOpeningFight(in,presence); }
   }
   return;
  }
  const Input& h=in[static_cast<std::size_t>(host)];
  const float z=Arena::safe(h.z);
  const float x=Arena::safe(h.x);
  bool navUp=false,navDown=false,tierLeft=false,tierRight=false;
  if(z<-0.5f) { if(!suite.navHeld) navUp=true; suite.navHeld=true; }
  else if(z>0.5f) { if(!suite.navHeld) navDown=true; suite.navHeld=true; }
  else if(z<=0.3f && z>=-0.3f) suite.navHeld=false;
  if(x<-0.5f) { if(!suite.tierHeld) tierLeft=true; suite.tierHeld=true; }
  else if(x>0.5f) { if(!suite.tierHeld) tierRight=true; suite.tierHeld=true; }
  else if(x<=0.3f && x>=-0.3f) suite.tierHeld=false;
  const bool confirmEdge=h.interact && !suite.confirmHeld;
  const bool dodgeEdge=h.dodge && !suite.dodgeHeld;
  suite.confirmHeld=h.interact;
  suite.dodgeHeld=h.dodge;
  const SuiteScreen screenBefore=suite.screen;
  if(suite.screen==SuiteScreen::Select) {
   if(navUp) suite.selection=(suite.selection+kSuiteRowCount-1)%kSuiteRowCount;
   if(navDown) suite.selection=(suite.selection+1)%kSuiteRowCount;
   if(tierLeft) { suite.tier=suiteTierPrev(suite.tier); suite.kitsApplied=false; installSuitePreset(suite.tier); }
   if(tierRight) { suite.tier=suiteTierNext(suite.tier); suite.kitsApplied=false; installSuitePreset(suite.tier); }
   if(confirmEdge) openSuiteLoadout(suiteRowKind(suite.selection),suiteRowBoss(suite.selection),in,presence); // RT-8: choose items before the fight
   if(dodgeEdge && suite.screen==SuiteScreen::Select) suite.exitRequested=true; // Confirm wins a same-tick tie: a launch must not also request exit
  } else if(suite.screen==SuiteScreen::Loadout) {
   stepSuiteLoadout(in,presence,host);
  } else if(suite.screen==SuiteScreen::Results) {
   if(suite.resultsTicks<100000) ++suite.resultsTicks;
   // Session A O3: a fresh Confirm edge on the transition tick was
   // consumed by the latch while the screen still read Fight, so the
   // first X on Results was sometimes ignored. The queued edge
   // retries after a short dwell; a level held from before the
   // transition never queues (no edge on that tick).
   if(confirmEdge || (suite.pendingRetry && suite.resultsTicks>=20)) { suite.pendingRetry=false; launchSuiteFight(suite.resultKind,suite.resultBoss,presence); }
   if(dodgeEdge && suite.screen==SuiteScreen::Results) suite.screen=SuiteScreen::Select; // Confirm wins a same-tick tie: a retry must not bounce to select and strand the live fight
  } else if(regional.has_value()) {
   updatePartyCamera(in,presence);
   camera.update(cinematicDef,cinematic,reducedMotion);
   stepRegionalFight(in,presence);
  } else if(suite.fightKind==SuiteFightKind::Opening) {
   updatePartyCamera(in,presence);
   camera.update(cinematicDef,cinematic,reducedMotion);
   stepSuiteOpeningFight(in,presence);
  } else {
   suite.screen=SuiteScreen::Select; // the fight ended without a latch (defensive): never strand the suite on a dead fight screen
  }
  if(screenBefore==SuiteScreen::Fight && suite.screen==SuiteScreen::Results) { suite.resultsTicks=0; if(confirmEdge) suite.pendingRetry=true; }
  syncSuiteMirrors();
 }
 // The suite text for the Java HUD ladder: the results card on the
 // results screen, the select list otherwise. On the fight screen
 // the ladder shows the fight branch instead (fightActiveCached),
 // so this value is transient there and never displayed.
 std::string bossSuiteText() const {
  if(!suite.active) return "";
  if(suite.screen==SuiteScreen::Results) return suite.resultsText();
  if(suite.screen==SuiteScreen::Loadout) return suite.loadoutText();
  return suite.selectText();
 }
 // --- S0 stub compatibility (retained; see the header comment) ---
 void enterBossSuiteStub() { enterBossSuite(); }
 void clearBossSuiteStub() { suite=BossSuite{}; syncSuiteMirrors(); }
 std::string bossSuiteStubText() const {
  std::string out="BOSS SUITE\nStub select screen. The full select screen arrives in S1.\n\n";
  for(const auto& def:kBossDefs) out+=std::string(def.displayName)+" - "+def.district+"\n";
  out+="\nPress Dodge to return to the start menu.";
  return out;
 }
 // Replay-opening clear (D1, video challenge 2026-11-16): the replay
 // path (startOpening + resetArena) restarts the opening without
 // touching cinematic state, so a replay issued while a video was
 // paused stranded the Session with videoPending set and the opening
 // frozen at the top-of-step scan branch (the Java player stayed
 // paused and invisible, with no affordance). The startOpening JNI
 // calls this clear, with the SAME member list as the restart fix
 // above. It is deliberately a per-site clear, not a shared helper:
 // centralizing the cinematic clear is a follow-up (C3), and the
 // per-site member lists differ. It does not rearm the done flags:
 // the opening-completion path rearms when the replayed opening
 // reaches the fight. It does not disarm videoArmed.
 void clearCinematicStateForReplayOpening() { transitionCutscene.reset(); videoPending=0; cinematicDef=nullptr; cinematic.reset(); phaseCinematicTarget=-1; }
 // Technocopia rewards: granted exactly once when the quest flags say they
 // are due. Ingredients go to all four players (matching the story-quest
 // reward rule); XP goes to each present player. Called from step() so a
 // reward granted by a quest completion lands on the next frame.
 void grantTechnocopiaRewards(unsigned presence) {
  bool changed=false;
  if(technocopia.calibratedTareDue()) { for(auto& l:loadouts) grantIngredient(l,"calibrated_tare"); technocopia.markCalibratedTareGranted(); changed=true; }
  if(technocopia.precisionTareDue()) { for(auto& l:loadouts) grantIngredient(l,"precision_tare_blueprint"); technocopia.markPrecisionTareGranted(); changed=true; }
  if(technocopia.overfittedXpDue()) { awardXp(presence,50,false,"Technocopia"); technocopia.markOverfittedXpGranted(); changed=true; }
  if(technocopia.ramenExeXpDue()) { awardXp(presence,50,false,"Technocopia"); for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) { recordFact(npcMemory,MemorySubject::EmbeddedEngineer,NpcFact::HelpedRepair,NpcKnowledgeSource::Direct,static_cast<int>(i),clock.day); } technocopia.markRamenExeXpGranted(); changed=true; }
  if(changed) applyBuilds();
  syncTechnocopiaMemory();
 }
 // Cooking rewards (MAKE WORCESTER PLAYABLE Phase 1): called exactly once
 // per finished bowl, on the frame step() returns Completed. The first
 // bowl with a broth foundation pays 25 XP once per broth (the RTCOOK
 // mask makes the grant idempotent across saves and restores); a bowl
 // finished with the house Chintan lesson grants Chintan to all four
 // loadouts. Bowls cooked and the best score persist in RTCOOK.
 void grantCookingRewards(unsigned presence) {
  const int broth=cooking.completedBroth;
  if(broth<0 || broth>=static_cast<int>(kIngredients.size())) return;
  const std::string id=kIngredients[static_cast<std::size_t>(broth)].id;
  const int bit=cookingBrothBit(id);
  // Nobody present, or a completion that is not a broth foundation:
  // consume nothing. A presence-0 grant would burn the one-time
  // first-bowl milestone on an empty party.
  if(bit<0 || (presence&4095u)==0u) { cooking.completedBroth=-1; cooking.completedTare=-1; cooking.completedWasHouseLesson=false; return; }
  cooking.firstCookedMask&=63; // repair corrupt bits before the milestone test
  bool firstForBroth=false;
  if((cooking.firstCookedMask&(1<<bit))==0) { cooking.firstCookedMask|=(1<<bit); firstForBroth=true; }
  if(!cooking.firstBowlDone) cooking.firstBowlDone=true;
  if(cooking.completedWasHouseLesson && broth==22) for(auto& l:loadouts) grantIngredient(l,"chintan_broth");
  cooking.bowlsCooked=std::min(100000,std::clamp(cooking.bowlsCooked,0,100000)+1);
  cooking.bestScore=std::max(std::clamp(cooking.bestScore,-1,100),std::clamp(cooking.evaluation.overall,0,100));
  progress.changed(); // Repeat bowls still change durable cooking statistics.
  // Grants announced on the Done screen the player is already reading,
  // not only as ambient text ticking down behind the modal.
  std::string note;
  if(cooking.completedWasHouseLesson && broth==22) note="Chintan Broth learned: granted to every loadout.";
  std::string cookMsg;
  if(firstForBroth) {
   int xp=kCookingFirstBowlXp;
   if(activeShopBuff==ShopBuffKind::BonusXp && activeShopBuffTicks>0) xp=(xp*120+99)/100; // awardXp applies the shop buff; state the actual grant
   awardXp(presence,kCookingFirstBowlXp,false,"First cook");
   if(!note.empty()) note+=" ";
   note+="First bowl with "+std::string(kIngredients[static_cast<std::size_t>(broth)].name)+": +"+std::to_string(xp)+" XP to each present player.";
   if(completeGameMode) {
    cookMsg=applyCookingBrothMilestone(cooking.firstCookedMask,presence,loadouts,meal,xp);
    applyBuilds();
    if(const std::string nx=brothNextUnlockLine(presence); !nx.empty()) cookMsg+=" "+nx;
   }
  }
  // Daily Broth Special: cooking today's chalkboard broth pays the
  // stated bonus once per day. Missed days never punish; the bonus
  // simply waits for the next serve. Gated with the chalkboard itself
  // (completeGameMode), like the cooking milestones above.
  if(completeGameMode && (presence&4095u)!=0u && kaedama.lastDailyBrothDay!=clock.day &&
     id==computeDailySpecial(clock.day,bossProgress).brothId) {
   kaedama.lastDailyBrothDay=clock.day;
   awardXp(presence,kDailyBrothBonusXp,false,"Daily broth bonus");
   progress.changed();
   const std::string daily="Daily Broth Special served: +"+std::to_string(effectiveXpGrant(kDailyBrothBonusXp,false))+" XP each.";
   cookMsg=cookMsg.empty()?daily:cookMsg+" "+daily;
  }
  if(!cookMsg.empty()) { ambientText=cookMsg; ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts); }
  if(!cookMsg.empty()) { if(!note.empty()) note+=" "; note+=cookMsg; }
  cooking.grantNote=note;
  cooking.completedBroth=-1; cooking.completedTare=-1; cooking.completedWasHouseLesson=false;
 }
 // A first bowl with a new broth paid tickets, but nothing said the
 // 2nd and 4th new broths unlock Paitan and Chicken Broth for the Bowl
 // Builder, so the kitchen milestones (applyCookingBrothMilestone)
 // came as a surprise. After a non-milestone first cook this names the
 // next unlock and, when a present player already owns a broth not yet
 // cooked, which one to try. "" past the last milestone, at one, or
 // when every present loadout already owns the reward.
 std::string brothNextUnlockLine(unsigned presence) const {
  int count=0;
  for(int b=0;b<kCookingBrothCount;++b) if((cooking.firstCookedMask&(1<<b))!=0) ++count;
  if(count!=1 && count!=3) return "";
  const char* rewardId=count==1?"paitan_broth":"chicken_broth";
  const int reward=ingredientIndex(rewardId);
  if(reward<0) return "";
  auto anyOwns=[&](int idx,bool all) {
   bool any=false,every=true,seen=false;
   for(unsigned i=0;i<12;++i) {
    if((presence&(1u<<i))==0) continue;
    seen=true;
    const bool o=(loadouts[i].ownedIngredients&(1u<<static_cast<unsigned>(idx)))!=0;
    any=any||o; every=every&&o;
   }
   return all?(seen&&every):any;
  };
  if(anyOwns(reward,true)) return "";
  std::string out="One more new broth unlocks "+std::string(kIngredients[static_cast<std::size_t>(reward)].name)+" for the Bowl Builder";
  for(int b=0;b<kCookingBrothCount;++b) {
   if((cooking.firstCookedMask&(1<<b))!=0) continue;
   const int idx=ingredientIndex(kCookingBrothIds[static_cast<std::size_t>(b)]);
   if(idx<0 || idx==reward || !anyOwns(idx,false)) continue;
   out+=": try "+std::string(kIngredients[static_cast<std::size_t>(idx)].name);
   break;
  }
  return out+".";
 }
 void beginCookingRestore() { cooking=Cooking{}; }
 bool restoreCooking(const std::string& text) { Cooking c; if(!loadCooking(text,c)) return false; cooking=c; return true; }
 void beginCustomerRestore() { customer=Customer{}; }
 bool restoreCustomer(const std::string& text) { Customer c; if(!loadCustomer(text,c)) return false; customer=c; return true; }
 // Phase 3: serve the last finished bowl to Mabel. The cooking rewards
 // were already granted on Completed; this path only evaluates the serve
 // (match + grade), persists the outcome in RTCUST, pays the one-time
 // first-service XP, and opens the verdict modal. A mismatch or a rough
 // bowl leaves the order open for another try.
 // Phase 9: grant the next unowned festival tasting ingredient to every
 // loadout that lacks it. Returns the first id granted (for display), or
 // empty when the pool is owned. Naturally bounded by the pool itself, so
 // the festival competition and tasting cannot farm ingredients.
 std::string grantFestivalTasting(std::string* namesOut=nullptr) {
  std::string granted; std::string names;
  for(auto& l:loadouts) for(const char* id:kFestivalTastingOrder) {
   const int idx=ingredientIndex(id);
   if(idx>=0 && !(l.ownedIngredients&(1u<<static_cast<unsigned>(idx)))) {
    grantIngredient(l,id);
    if(granted.empty()) granted=id;
    // Diverged loadouts taste different ingredients; name every
    // distinct grant, not only the first loadout's.
    const std::string name=kIngredients[static_cast<std::size_t>(idx)].name;
    if(names.find(name)==std::string::npos) { if(!names.empty()) names+=" and "; names+=name; }
    break;
   }
  }
  if(namesOut!=nullptr) *namesOut=names;
  return granted;
 }
 // Pool ingredients at least one loadout still lacks: the honest
 // remainder the hub and competition state before commitment.
 int festivalTastingPoolLeft() const {
  int left=0;
  for(const char* id:kFestivalTastingOrder) {
   const int idx=ingredientIndex(id); if(idx<0) continue;
   for(const auto& l:loadouts) if(!(l.ownedIngredients&(1u<<static_cast<unsigned>(idx)))) { left++; break; }
  }
  return left;
 }
 // Preview of the next tasting grant: distinct next ingredient per
 // loadout, named before commitment. Grants nothing.
 std::string festivalNextTastingNames() const {
  std::string names;
  for(const auto& l:loadouts) for(const char* id:kFestivalTastingOrder) {
   const int idx=ingredientIndex(id);
   if(idx>=0 && !(l.ownedIngredients&(1u<<static_cast<unsigned>(idx)))) {
    const std::string name=kIngredients[static_cast<std::size_t>(idx)].name;
    if(names.find(name)==std::string::npos) { if(!names.empty()) names+=" and "; names+=name; }
    break;
   }
  }
  return names;
 }
 void refreshFestivalContext(unsigned presence=0) {
  festival.contextHour=clock.hour(); festival.contextRaining=weather.rainFelt();
  festival.contextSeals=sealCount(bossProgress); festival.contextComplete=bossProgress.susanoDefeated;
  festival.contextShellShock=progress.defeats>0; festival.tastingPoolLeft=festivalTastingPoolLeft();
  festival.nextTastingNames=festivalNextTastingNames();
  int party=0; for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) party++;
  if(party>0) festival.contextParty=party;
 }
 void serveCustomerBowl(unsigned presence) {
  const auto verdict=evaluateServe(lastCookedBroth,lastCookedTare,cooking.evaluation.overall,customer.orderState==2);
  customer.served=std::min(100000,customer.served+1);
  progress.changed();
  const bool firstSatisfied=verdict.satisfied && customer.orderState!=3;
  if(verdict.satisfied) customer.orderState=3;
  if(firstSatisfied) awardXp(presence,kCustomerFirstServiceXp,false,"Mabel's first service");
  // Economy depth 4: only the first satisfied service pays tickets and
  // fullness, like the XP. Repeat bowls still earn her verdict, but
  // cooking the same bowl forever is not a ticket farm.
  int mabelGranted=0; int mabelFullness=15; bool mabelAny=false;
  if(firstSatisfied && completeGameMode) {
   mabelGranted=awardPartyTickets(meal,presence,3);
   for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) { mabelAny=true; const int before=std::clamp(meal.diners[i].fullness,0,kMaxFullness); meal.diners[i].fullness=before; if(before<kMaxFullness) meal.diners[i].fullness=std::min(kMaxFullness,before+15); mabelFullness=std::min(mabelFullness,meal.diners[i].fullness-before); }
   if(!mabelAny) mabelFullness=0;
  }
  customer.verdict=verdict.line;
  if(firstSatisfied && completeGameMode) customer.verdict+=" ("+ticketGrantPhrase(mabelGranted)+", +"+std::to_string(mabelFullness)+" fullness for the party.)";
  customer.showVerdict=true; customer.openTalk();
 }
 // The maximum player level (for the Stuggle Brother's high-level line and
 // other level-gated ambient content).
 int maxPlayerLevel() const { int m=1; for(const auto& c:levels) m=std::max(m,c.level); return m; }
 bool useAntidote(unsigned player) { return useAntidote(player,arena); }
 // The antidote cures the player in the arena they are fighting in.
 // Revive/poison playability (2026-12-10): it used to read the opening
 // arena only, so in every regional fight Guard + Confirm cured nothing.
 bool useAntidote(unsigned player,Arena& target) {
  if(player>=12 || genoScene.active || domainShowScene.active || cinematicActive() || fortuneBlocking() || progress.shopOpen || builder.open || !target.players[player].present) return false;
  auto& p=target.players[player];auto& d=meal.diners[player];
  if(p.health<=0 || p.poisonDoses==0 || d.antidotes<=0) return false;
  --d.antidotes;p.poisonDoses=0;p.poisonTicks=0;p.events|=16384;progress.changed();return true;
 }
 void step(const std::array<Input,12>& in,unsigned presence,Profiler* profiler=nullptr) {
  ProfileSpan simulation(profiler,ProfileMetric::CpuSimulation);
  ++sessionTick; // XP pop-up animation clock (presentation only)
  presence&=4095u;
  lastPresenceMask=presence;
  // Co-op party flow (2026-12-09): presence churn. A pad joining or
  // leaving used to be silent, a mid-fight joiner never entered the
  // arena (presence only synced when the crew mask changed), a leaver
  // stayed as a ghost the wipe logic kept counting, and an exploration
  // joiner spawned at the authored grid however far the party had
  // walked. Now: arena presence syncs on every change, joiners arrive
  // beside the party (exploration) or on their pad with brief
  // protection (fight), and every join/leave is announced by slot tag
  // and name (text, never color alone).
  const unsigned joined=presenceSeeded?(presence&~prevStepPresence):0u;
  const unsigned left=presenceSeeded?(prevStepPresence&~presence):0u;
  // Co-op depth 5: exploration joiner/reconnect edges. The modal
  // joiner rule never reached free exploration: a slot joining (or
  // reconnecting) already holding Confirm fired the interact
  // routing on its first tick (talk, examine, arm an order), holding
  // Collect retreated the whole party to the Market or opened the
  // counter, holding lockToggle cycled the Chef's Special modifier,
  // a held aim flick cycled the talk pick, and guard+dodge regrouped
  // the party. Seed every held latch for newly present/connected
  // slots; release-then-press acts, an idle joiner's next press is
  // not eaten.
  unsigned connectedNow=0u;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && in[i].connected) connectedNow|=1u<<i;
  const unsigned freshSlots=presenceSeeded?(connectedNow&~prevStepConnected):0u;
  prevStepConnected=connectedNow;
  for(unsigned i=0;i<12;i++) {
   if((freshSlots&(1u<<i))!=0) {
    world.confirmHeld[i]=true;
    rematchModHeld[i]=true;
    npcCycleLatch[i]=true;
    collectJoinHeld[i]=in[i].collect;
    regroupJoinHeld[i]=in[i].guard && in[i].dodge;
   } else {
    if(!in[i].collect || (presence&(1u<<i))==0 || !in[i].connected) collectJoinHeld[i]=false;
    if(!(in[i].guard && in[i].dodge) || (presence&(1u<<i))==0 || !in[i].connected) regroupJoinHeld[i]=false;
   }
  }
  prevStepPresence=presence;
  presenceSeeded=true;
  {
   const bool inLiveFight=regional.has_value() || bossFightActive();
   if(regional.has_value()) regionalParticipantMask|=presence;
   const unsigned prevMask=companions.mask;
   companions.syncSlots(presence,inLiveFight);
   // Co-op depth 2: a human joining into a companion's slot mid-fight
   // displaced the companion but inherited its body: downed, poisoned,
   // stunned, mid-charge. The joiner starts fresh instead (full build
   // health, brief revive protection, clean status), at the slot's
   // current position so the party picture does not jump.
   if(inLiveFight) {
    const unsigned displaced=prevMask&presence&~companions.mask;
    if(displaced!=0u) {
     Arena& fightArena=regional.has_value()?regional->arena():arena;
     for(unsigned i=0;i<12;i++) if((displaced&(1u<<i))!=0) {
      auto& pl=fightArena.players[i];
      const float px=pl.x,pz=pl.z;
      pl=Player{};
      pl.x=px; pl.z=pz; pl.present=true; pl.connected=in[i].connected;
      pl.health=fightArena.build[i].maxHealth>0?fightArena.build[i].maxHealth:100;
      pl.lockPrevHealth=pl.health;
      pl.reviveProtectionTicks=60;
     }
    }
   }
   if(joined!=0u || left!=0u || companions.crewEnabled || companions.mask!=prevMask) {
    if(regional.has_value()) {
     regional->arena().companionMask=companions.mask;
     regional->arena().setPresence(companions.effectivePresence(presence));
    } else if(bossFightActive()) {
     arena.companionMask=companions.mask;
     arena.setPresence(companions.effectivePresence(presence));
    }
   }
   if(joined!=0u || left!=0u) {
    int lead=-1;
    for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && (joined&(1u<<i))==0) { lead=static_cast<int>(i); break; }
    if(lead<0) for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) { lead=static_cast<int>(i); break; }
    std::string note;
    for(unsigned i=0;i<12;i++) if((joined&(1u<<i))!=0) {
     int caughtUpTo=0;
     if(!companions.isCompanion(static_cast<int>(i))) {
      int best=1;
      for(unsigned j=0;j<12;j++) if(j!=i && (presence&(1u<<j))!=0 && !companions.isCompanion(static_cast<int>(j))) best=std::max(best,levels[j].level);
      const int share=std::max(1,best/2);
      if(levels[i].level<share) {
       while(levels[i].level<share && levels[i].level<kMaxLevel) {
        addXp(levels[i],xpForLevel(levels[i].level),false);
        grantLevelRewards(i,levels[i].level);
       }
       bool partyWon=false;
       for(unsigned j=0;j<12;j++) if(j!=i && (presence&(1u<<j))!=0 && levels[j].bossWins>0) partyWon=true;
       if(partyWon) grantBowl(loadouts[i],"reinforced_street");
       applyBuilds();
       caughtUpTo=levels[i].level;
      }
     }
     if(inLiveFight) {
      Arena& ar=regional.has_value()?regional->arena():arena;
      auto& p=ar.players[i];
      p.x=Arena::pad(static_cast<int>(i)); p.z=Arena::padZ(static_cast<int>(i));
      // Arena depth 4: pads overlap differential footprints by
      // layout; construction clears them, a mid-fight joiner
      // placed on the raw pad re-embedded in furniture.
      if(regional.has_value()) clearBossShopSpawn(regional->id(),p.x,p.z,0.32f,ar.playerHalfWidth());
      if(caughtUpTo>1) {
       ar.build[i]=arena.build[i];
       if(p.health>0) {
        const int maxHp=ar.build[i].maxHealth>0?ar.build[i].maxHealth:100;
        p.health=maxHp;
        p.lockPrevHealth=maxHp;
       }
      }
      if(p.health>0) p.reviveProtectionTicks=std::max(p.reviveProtectionTicks,60);
     } else if(world.exploring && lead>=0 && static_cast<int>(i)!=lead) {
      // Co-op depth 3: one arrival spot per slot. The old parity offset
      // stacked every simultaneous joiner onto two spots, and idle
      // separation never resolved the stack (3 distinct spots of 12
      // after 240 ticks). Offsets reflect inward at the walk bounds so
      // a lead in a corner does not clamp joiners onto the lead.
      static constexpr float kJoinOffset[12][2]={{-1.35f,-0.85f},{0.95f,0.85f},{-0.95f,0.85f},{0.95f,-0.85f},{-0.95f,-0.85f},{1.35f,0.f},{-1.35f,0.f},{0.f,1.35f},{0.f,-1.35f},{1.35f,0.85f},{-1.35f,0.85f},{1.35f,-0.85f}};
      float ox=kJoinOffset[i][0], oz=kJoinOffset[i][1];
      const float lx=world.walkers[static_cast<unsigned>(lead)].x, lz=world.walkers[static_cast<unsigned>(lead)].z;
      if(lx+ox>6.8f || lx+ox<-6.8f) ox=-ox;
      if(lz+oz>8.8f || lz+oz<-8.8f) oz=-oz;
      world.walkers[i].x=std::clamp(lx+ox,-6.8f,6.8f);
      world.walkers[i].z=std::clamp(lz+oz,-8.8f,8.8f);
      world.tetherParticipated[i]=false;
      world.tetherIdleTicks[i]=0;
     }
     if(!note.empty()) note+=" ";
     note+=playerLabel(i)+" joined the party.";
     if(caughtUpTo>1) note+=" Caught up to level "+std::to_string(caughtUpTo)+".";
    }
    for(unsigned i=0;i<12;i++) if((left&(1u<<i))!=0) {
     if(pendingBossChallengeBy==static_cast<int>(i)) { pendingBossChallenge.reset(); pendingBossChallengeTicks=0; pendingBossChallengeBy=-1; }
     // Co-op depth 3: a leaver's in-progress actions end with the
     // leave. A held charge or revive channel used to survive in the
     // slot and fire or resume stale on a later rejoin.
     if(inLiveFight) { Arena& ar=regional.has_value()?regional->arena():arena; ar.cancelActions(static_cast<int>(i)); }
     if(!note.empty()) note+=" ";
     note+=playerLabel(i)+" left the party.";
    }
    // Co-op depth 4: the last human leaving a live fight holds it.
    if(inLiveFight && presence==0u) note+=" The fight holds until a player returns.";
    // Co-op depth 3: the join/leave note appends to a live banner
    // instead of replacing it, so churn never eats a victory or
    // objective line the party is still reading.
    // Soak depth 2: a new churn note replaces the previous churn note
    // instead of stacking under it, so join/leave every tick keeps the
    // banner bounded (it grew to megabytes) while non-churn lines the
    // party is reading stay.
    if(!ambientText.empty() && ambientTextTicks>0) {
     std::string kept; kept.reserve(ambientText.size());
     std::size_t at=0;
     while(at<ambientText.size()) {
      const auto nl=ambientText.find('\n',at);
      const std::string_view line(ambientText.data()+at,(nl==std::string::npos?ambientText.size():nl)-at);
      const bool churn=line.find(" joined the party.")!=std::string_view::npos || line.find(" left the party.")!=std::string_view::npos;
      if(!churn && !line.empty()) { if(!kept.empty()) kept+='\n'; kept.append(line.data(),line.size()); }
      if(nl==std::string::npos) break;
      at=nl+1;
     }
     ambientText=kept.empty()?note:kept+"\n"+note;
     ambientTextTicks=std::max(ambientTextTicks,bannerDwellTicks(ambientText,240,longerPrompts));
    }
    else { ambientText=note; ambientTextTicks=bannerDwellTicks(note,240,longerPrompts); }
   }
   // Crew callouts: observe fight beats and surface one pending line
   // only when the ambient banner is free, so objective/victory text
   // always wins. Crew-off is a no-op (checksum-safe).
   {
    const Arena& calloutArena=regional.has_value()?regional->arena():arena;
    companions.observeCallouts(calloutArena,presence&~companions.mask,inLiveFight);
    if(ambientText.empty() || ambientTextTicks<=0) {
     std::string line=companions.takeCallout();
     if(!line.empty()) postBanner(line,bannerDwellTicks(line,180,longerPrompts),BannerPriority::Low);
    }
   }
  }
  // Boss Suite (Batch S1): the suite consumes the frame before
  // the video scan, the clock, the weather, and every branch below,
  // so it costs zero world time.
  if(suite.active) { stepBossSuite(in,presence); return; }
  // District shop buff (economy depth 3): the 5-minute duration ticks on
  // every session step, exploration and fights alike, and the kind syncs
  // into both arenas so the combat buffs (dodge, charged throw, revive,
  // guard) apply wherever the party fights. Expiry clears both together.
  if(activeShopBuffTicks>0) {
   --activeShopBuffTicks;
   if(activeShopBuffTicks==0) activeShopBuff=ShopBuffKind::None;
  }
  arena.shopBuffKind=activeShopBuffTicks>0?static_cast<int>(activeShopBuff):0;
  if(regional.has_value()) regional->arena().shopBuffKind=arena.shopBuffKind;
  // LIVING-WORCESTER-2 Phase 1: Practice Rooster warm-up tutorial boss
  // Companion isolation: NPC crew companions stand peacefully as spectators and NEVER
  // auto-move, auto-throw, or skip/advance tutorial steps on the player's behalf.
  if(tutorialBoss.active) {
   const unsigned humanMask=((presence&~companions.mask)&4095u)!=0u?((presence&~companions.mask)&4095u):(presence&4095u);
   const unsigned eff=companions.effectivePresence(humanMask);
   if(ambientTextTicks>0 && --ambientTextTicks==0) ambientText.clear();
   arena.setPresence(eff);
   arena.fightTargetValid=true;
   arena.fightTargetX=tutorialBoss.bossX;
   arena.fightTargetZ=tutorialBoss.bossZ;
   auto tutIn=in;
   for(unsigned c=0;c<12;++c) {
    if(companions.isCompanion(static_cast<int>(c)) && (humanMask&(1u<<c))==0u) {
     tutIn[c]=Input{};
    }
   }
   if(!tutorialBoss.awaitingConfirm) {
    // The Rooster owns hit detection; the hidden target must leave eggs in flight.
    const int targetHealth=arena.targetHealth;
    arena.targetHealth=0;
    arena.step(tutIn,profiler);
    arena.targetHealth=targetHealth;
   }
   if(tutorialBoss.tick(tutIn,humanMask,arena)) {
    arena.endFightTarget();
    ambientText=tutorialBoss.skipped
     ?"Practice Rooster: Warm-up skipped, go show Worcester what you've got!"
     :PracticeRoosterTutorial::outroLineFor(tutorialBoss.lastStepActor);
    ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
   } else if(tutorialBoss.lastHitTicks==90) {
    ambientText=tutorialTargetHitBanner();
    ambientTextTicks=120;
   }
   return;
  }
  // LIVING-WORCESTER-2 Phase 6: Fifth Bowl Epilogue modal (skippable via Dodge or Confirm)
  if(epilogue.active) {
   if(ambientTextTicks>0 && --ambientTextTicks==0) ambientText.clear();
   epilogue.step(in,presence);
   return;
  }
  // Pre-rendered video cutscene: while a video is pending, the step
  // performs ONLY the skip-edge scan and returns, before the camera,
  // weather, and clock block below. The video consumes no sim ticks
  // (no durable field, no RNG, no arena.ticks, no clock, no weather
  // advances), so RTCLOCK/RTWEATHER lag a hypothetical beat run by
  // 1-2 in-game minutes: accepted drift, recorded in DECISIONS (the
  // replay driver never arms video, so replays are unaffected).
  // Steps keep flowing (unlike pause), which preserves the Java
  // one-shot clearing, collectMask delivery, and prepareArenaFrame
  // behavior exactly as during beats.
  if(videoPending!=0) { stepVideoPhase(in,presence); return; }
  // NPC interaction selection (Batch 2): the cycle-flick edge tracks
  // EVERY tick, including fights and modals, so a stick held across
  // a branch transition never fires a spurious cycle on return to
  // exploration. The edge is consumed only by the exploring branch;
  // a flick that starts during a fight or modal is spent there. A
  // non-finite stick reading is never a flick (both comparisons are
  // false), and a disconnected player's latch clears.
  for(unsigned i=0;i<12;i++) {
   const bool held=(presence&(1u<<i))!=0 && in[i].connected && (in[i].aimX>0.5f || in[i].aimX<-0.5f);
   npcCycleEdge[i]=!npcCycleLatch[i] && held ? (in[i].aimX>0.5f?1:-1) : 0;
   npcCycleLatch[i]=held;
  }
  // A19: the map owner left the roster or dropped their controller:
  // close the map. Ownership is single-owner and closeMap requires the
  // owner, so without this the map would stay open with no one able to
  // close it. D4: presence survives a disconnect, so the presence check
  // alone strands the overlay on a dropped controller; the connected
  // check closes it (a momentary blip costs the map, which reopens with
  // one press). An ownerless open map (owner<0) closes too: it is stuck
  // the same way, and the short-circuit keeps the shift defined.
  if(map.open && (map.owner<0 || (presence&(1u<<static_cast<unsigned>(map.owner)))==0 || !in[static_cast<unsigned>(map.owner)].connected)) forceCloseMap(map);
  // Day 3 G9/G10: sticky first-time hint observations, read before any
  // early return: the map can be open in any branch (it is a HUD
  // overlay, never a pause), and a scooter can only be riding after a
  // world.step, so observing here catches both on the tick after the
  // change. One tick of lag is invisible: the hint clears on the frame
  // after the player mounts or opens the map.
  if(map.open) mapOpenedThisSession=true;
  for(const auto& s:world.scooters) if(s.riding && s.owned && world.exploring && !world.inTechnocopia()) scooterMountedThisSession=true; // depth 6: only a real outdoor ride clears the mount tip, not a corrupt riding flag
  refreshGateGuards(); // gate guards: fresh before any branch can travel (see refreshGateGuards)
  if(genoScene.active) {
   if(genoScene.step(in,presence)) { progress.genoGreeted=true;progress.changed();world.requireRelease();meal.requireRelease();ambientTextTicks=0; }
   return;
  }
  // The domain show (Boss 2026-11-16, R2): while the vision runs, the
  // arena freezes and no other branch can fire; the farewell plays
  // after dismiss, and the results screen follows the dismiss. Beat
  // changes refresh the line; the Close beat applies the unlock first
  // so the closing line announces the grant only when it landed. The
  // dismiss re-requires release so a held Confirm cannot retry the
  // fight on the first post-dismiss tick.
  if(domainShowScene.active) {
   const auto prevBeat=domainShowScene.beat();
   if(domainShowScene.step(in,presence)) { progress.requireRelease();world.requireRelease();meal.requireRelease();ambientTextTicks=0; }
   else if(domainShowScene.beat()!=prevBeat) {
    if(domainShowScene.beat()==DomainShowBeat::Close) applyDomainShowGrant();
    setDomainShowLine(domainShowScene.beat());
   }
   return;
  }
  // The camera runs first, from last tick's cinematic state (one tick of
  // lag is invisible at 60 Hz); this placement also guarantees the return
  // blend and the shake countdown advance on every tick, including the
  // early-return branches below. Party accommodation refreshes the
  // gameplay base first, so the idle frame and the return blend rest on
  // the accommodated view (a no-op until the renderer sets an aspect).
  updatePartyCamera(in,presence);
  camera.update(cinematicDef,cinematic,reducedMotion);
  // Phase-transition cutscene: while the chicken transforms, hold a camera
  // close-up on it (the QTE cinematic has already resolved, so the camera
  // would otherwise drop back to the gameplay frame). The cutscene beats
  // hold the same close-up: the QTE timeline does not drive the camera
  // until the ending QTE begins. Reduced motion pins the camera to the
  // gameplay frame instead.
  if((arena.boss.state==ramen::BossState::Transition || transitionCutscene.inBeats()) && !reducedMotion) camera.holdCloseUp(arena.boss.x,arena.boss.z,1.6f);
  // Seamless exploration follow (Stream 4, decision M-S4): while the
  // party explores with no cinematic and no transition close-up, pan the
  // camera to the party centroid in continuous world coordinates. The
  // follow defers to a return blend or shake inside followExploration.
  // Reduced motion wins: the follow is gated off here, and update()
  // above already pinned the fixed gameplay frame.
  if(world.exploring && !marketFront.active && !shopVisit.active && !regional.has_value() && !cinematicActive() && arena.boss.state!=ramen::BossState::Transition && !reducedMotion) camera.followExploration(world,cameraPresence(in,presence)); // a disconnected walker's stale position must not pull the party camera; a regional fight draws arena coordinates: the exploration pan (the trigger spot) warped every Common arena (Boss playtest 2026-12-08)
  weather.step(); // One active fixed tick; opening/dialogue included, Android pause excluded.
  clock.step(); // The world clock advances with gameplay (1 in-game minute per 60 ticks).
  // Profile depth 2: playTicks/sessions producers. A bound slot that
  // is present (and not companion-driven) accrues one play tick per
  // sim tick, saturating at the validProfile cap; the first such
  // tick after a bind counts one session. Ungoverned sessions accrue
  // nothing, so the bench checksum path is untouched.
  if(profileGoverned()) for(unsigned i=0;i<12;i++) {
   if((presence&(1u<<i))==0 || companions.isCompanion(static_cast<int>(i))) continue;
   const ProfileId id=slotBindings.slot[static_cast<std::size_t>(i)];
   if(id==kInvalidProfileId) continue;
   // Profile depth 4: a corrupt duplicate binding accrues once, from
   // the first slot, never double sessions/playTicks per tick.
   bool duplicate=false;
   for(unsigned j=0;j<i;j++) if(slotBindings.slot[static_cast<std::size_t>(j)]==id) duplicate=true;
   if(duplicate) continue;
   if(CharacterProfile* p=findProfile(profileStore.roster,id); p) {
    // Profile depth 3: clamp corrupt counters back into range so
    // the tick never leaves an unloadable profile behind.
    p->statistics.sessions=std::clamp(p->statistics.sessions,0,100000);
    p->statistics.playTicks=std::clamp(p->statistics.playTicks,0,100000000);
    if(!profileSessionCounted[static_cast<std::size_t>(i)]) { profileSessionCounted[static_cast<std::size_t>(i)]=true; if(p->statistics.sessions<100000) ++p->statistics.sessions; }
    if(p->statistics.playTicks<100000000) ++p->statistics.playTicks;
   }
  }
  // Soak depth 2: second-scale timers tick with the clock on every sim
  // tick, not only in exploration. The banner dwell, the boss-order arm
  // window, and the district-shop XP cooldown used to freeze for whole
  // fights and modal visits (a 90-tick TEAM OPENING banner stayed up for
  // an entire fight; an armed order outlived a Bowl Builder visit and
  // confirmed stale on return; the shop cooldown text promised seconds
  // that never elapsed outside exploration). Suite and video returns
  // above consume no sim ticks, so they stay frozen there by design;
  // tutorial/epilogue keep their own decrement before their returns.
  // Phase E2 paging: a multi-page banner is player-paced. Confirm
  // advances the page (only when the press has no stronger claim:
  // no gate, boss, shop, or chat target for that player), Dodge
  // dismisses it, and the timer holds while pages remain so lore
  // never pins on a 29-44 s dwell nor expires mid-read.
  if(ambientPressCapture) { ambientPressCapture=false; if(ambientText!=ambientPressPrior) ambientPressBanner=ambientText; }
  if(ambientText!=ambientPageSource) { ambientPageSource=ambientText; ambientPage=0; }
  if(world.exploring && ambientPaging()) {
   for(unsigned i=0;i<12;i++) {
    const bool present=(presence&(1u<<i))!=0 && in[i].connected && !companions.isCompanion(static_cast<int>(i));
    const bool pressed=present && !in[i].cancel && (in[i].interact || in[i].fire);
    const bool edge=pressed && !ambientConfirmHeld[i];
    ambientConfirmHeld[i]=pressed;
    if(!edge) continue;
    // A world claim wins over a page turn: gate, boss, door/landmark,
    // any talk candidate, and the spot interactions (Sunday Hall,
    // recipe trace, pantry vendor, pickup court). Paging is for a
    // press that would otherwise do nothing.
    // D18: beside the speaker of a paged NPC line, or at the shop door
    // whose chef's line is paged, Confirm turns the page; the talk or
    // order acts on the last page (it used to re-post page 1).
    const auto cands=talkCandidates(i);
    const DistrictRamenShop* door=openShopAt(world.area,world.walkers[i].x,world.walkers[i].z,bossProgress);
    bool ownLine=false;
    if(!shopVisit.active && !npcDialogueBanner.empty() && ambientText==npcDialogueBanner) {
     for(std::size_t c=0;c<cands.size() && !ownLine;c++) { const std::string name=talkCandidateName(cands[c]); ownLine=!name.empty() && ambientText.rfind(name+": ",0)==0; }
     if(door!=nullptr && ambientText.rfind(std::string(door->chefName)+": ",0)==0) ownLine=true;
    }
    // Read on where you pressed: the player who posted this banner, still
    // standing where they pressed, turns its pages before anything at
    // that spot gets a second press (Betty's sign used to answer with a
    // "walk to the plaque" hint, a Convergence seat speech with the
    // talker beside the circle). The press that posted it was not taken
    // by the gate or a boss door (it would have travelled or stepped
    // inside), so those wait for the last page too. Guard+Confirm and an
    // armed boss challenge still win.
    const bool readOn=readingOnWherePressed(i) && !in[i].guard && pendingBossChallengeBy!=static_cast<int>(i);
    if(!readOn && (world.nearGate(i) || bossChallengeAt(i)!=BossId::Count || interactClaimedAboveChats(i)
       || (!cands.empty() && !ownLine && !(ownMonologuePagesLeft(i) && !interactClaimedAboveMonologues(i)))
       || nearestSundayHallSpot(world.area,world.walkers[i].x,world.walkers[i].z,sundayHallOpenNow())>=0
       || nearestRecipeTrace(quests,world.area,world.walkers[i].x,world.walkers[i].z)>=0
       || pantryTakesPressFromPage(i)
       || nearestPickupSpot(world.area,world.walkers[i].x,world.walkers[i].z,pickup.active)>=0
       || nearMarguerite(world.area,world.walkers[i].x,world.walkers[i].z)
       || (gearScrapAt(world.area,world.walkers[i].x,world.walkers[i].z)>=0 && !gear.scrapFound(gearScrapAt(world.area,world.walkers[i].x,world.walkers[i].z)))
       || (sitInRingWaiting() && sitInNearRing(world.area,world.walkers[i].x,world.walkers[i].z))
       || (chairmanCrateWaiting() && chairmanNearCrate(world.area,world.walkers[i].x,world.walkers[i].z))
       || (!ownMonologuePagesLeft(i) && (nearCrazyNpc(world.area,world.walkers[i].x,world.walkers[i].z)
          || (eggPreacherPresent() && nearEggPreacher(world.area,world.walkers[i].x,world.walkers[i].z))
          || (falseFlagPresent() && nearFalseFlag(world.area,world.walkers[i].x,world.walkers[i].z))
          || (visionaryPresent() && nearVisionary(world.area,world.walkers[i].x,world.walkers[i].z))
          || (fourChickensPresent() && nearFourChickens(world.area,world.walkers[i].x,world.walkers[i].z))
          || (eightChickensPresent() && nearEightChickens(world.area,world.walkers[i].x,world.walkers[i].z))
          || (fourLivesPresent() && nearFourLives(world.area,world.walkers[i].x,world.walkers[i].z))
          || (ajitamaOrDeathPresent() && nearAjitamaOrDeath(world.area,world.walkers[i].x,world.walkers[i].z))))
       || (nearStoryNpcBody(world.area,world.walkers[i].x,world.walkers[i].z) && nearestPantryVendor(world.area,world.walkers[i].x,world.walkers[i].z)<0)
       || stuggleClaimsPress(i)
       || (in[i].guard && rematchableBossAt(i)!=BossId::Count)
       || laterChainTakesPressFromPage(i))) continue; // Anselm, Amos, Silas, Vera, Marty, Odell, Marisol, the story bodies and the Stuggle Brother answer themselves; a Guard+Confirm rematch, and a resident, sighting, evidence, plaque, WooBox, marker, the booth, the mat or a pet take the press unless the banner came from a press at that same thing
    // E3: a Convergence seat press (or secret-gate choice) wins over a page turn.
    if(!readOn && !ownMonologuePagesLeft(i) && world.area==AreaId::WorcesterCommon && world.nearConvergenceCircle(i)
       && (convergence.nearNextSeat(world.walkers,i) || susanoGateOpen(bossProgress,domain))) continue;
    if(door!=nullptr && !readOn && !ownLine && !ownMonologuePagesLeft(i)) continue;
    ++ambientPage;
    // Reading the secret gate's offer keeps it open: its last page says
    // how to accept, and the accept press comes after it. (A Confirm on
    // "more" used to accept the offer and start the Susano fight before
    // the warning about wipes was on screen.)
    if(readOn && susanoChoice.active && susanoChoice.activePlayer==static_cast<int>(i)) susanoChoice.dialogueTicks=std::max(susanoChoice.dialogueTicks,240);
    ambientTextTicks=std::max(ambientTextTicks,bannerDwellTicks(ambientText,240,longerPrompts));
    world.requireRelease();
    break;
   }
   // Player-paced hold is for talk/lore pages; generic long banners
   // (victory, arrival) expire on their authored schedule, with
   // Confirm paging available inside that window.
   if(bannerPriorityOf(ambientText)==BannerPriority::Talk && ambientTextTicks<60) ambientTextTicks=60;
   // A long banner you pressed for waits while you stand where you
   // pressed. The landmark facts, Betty's sign, the Convergence seats and
   // the secret gate's offer speak as "PLAYER 1:", which the talk hold
   // above does not count, so a three- or four-page fact vanished after
   // 6 s on page 1 unless the player kept pressing. Walk away and it
   // runs out on its own schedule.
   if(ambientTextTicks<60 && ambientPressBy>=0 && (presence&(1u<<static_cast<unsigned>(ambientPressBy)))!=0
      && readingOnWherePressed(static_cast<unsigned>(ambientPressBy))) ambientTextTicks=60;
  } else {
   for(unsigned i=0;i<12;i++) ambientConfirmHeld[i]=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel && (in[i].interact || in[i].fire);
  }
  if(ambientTextTicks>0 && --ambientTextTicks==0) {
   ambientText.clear(); ambientPage=0; ambientPageSource.clear();
   // Phase E2: the pending lower-priority banner takes the slot.
   if(!pendingBannerText.empty()) {
    ambientText=pendingBannerText; ambientTextTicks=pendingBannerTicks;
    ambientPageSource=ambientText; ambientPage=0;
    pendingBannerText.clear(); pendingBannerTicks=0;
   }
  }
  // Phase E2: XP pop-ups defer while a banner is live (no stacking,
  // no lost award: card start ticks shift with the banner).
  if(!ambientText.empty() && ambientTextTicks>0 && !xpPopups.entries.empty())
   for(auto& entry:xpPopups.entries) ++entry.startTick;
  // Phase E1 guidance clock: objective or area change reopens the
  // show window; time exploring outside the objective area with the
  // same objective counts toward acknowledgement. Teaching phase
  // (before seal 1) never fades, so the counters simply stay armed.
  if(world.exploring && !suite.active && !regional.has_value()) { // not in a fight tick (alloc ceiling)
   const auto o=objectiveState();
   const int key=(static_cast<int>(o.phase)<<16)|(static_cast<int>(o.seal)<<8)|(validatedActiveQuest()+1);
   if(key!=guidanceObjectiveKey) { guidanceObjectiveKey=key; guidanceShowTicksLeft=kGuidanceShowTicks; guidanceIgnoredTicks=0; }
   if(static_cast<int>(world.area)!=guidanceAreaSeen) { guidanceAreaSeen=static_cast<int>(world.area); guidanceShowTicksLeft=kGuidanceShowTicks; }
   if(guidanceShowTicksLeft>0) --guidanceShowTicksLeft;
   if(!guidanceTeachingPhase(sealCount(bossProgress)) && o.area!=AreaId::Count && world.area!=o.area) {
    if(guidanceIgnoredTicks<kGuidanceAck2Ticks+kGuidanceAckShowTicks) ++guidanceIgnoredTicks;
   } else if(o.area!=AreaId::Count && world.area==o.area) guidanceIgnoredTicks=0;
  }
  if(pendingBossChallengeTicks>0 && --pendingBossChallengeTicks==0) { pendingBossChallenge.reset(); pendingBossChallengeBy=-1; }
  for(auto& cd:shopCooldownTicks) if(cd>0) --cd;
  syncDomainDay(domain,clock); // The Domain day follows the WorldClock (Susano M8): a new day restores the charge when unlocked.
  advanceMemoryDay(npcMemory,clock.day); // NPC memory recency: a new day re-arms acknowledged lines.
  if(fortuneBlocking()) {
   if(fortune.step(in,presence)) {
    opening.requireRelease(); meal.requireRelease(); story.requireRelease(); cat.requireRelease();
    world.requireRelease(); winter.progress.requireRelease(); winter.continuation.requireRelease();
   }
   syncHandBuiltQuestMirrors(); // R1 M2: quest 2 follows the fortune page.
   return; // No ordering/combat/economy/story/care/travel can run through the mandatory encounter.
  }
  // Leave-after-defeat re-entry: always re-enter exploration, but fire
  // Geno's guidance only while it is still owed (Boss 2026-11-12: the
  // every-Leave re-fire is a defect). The exploring-branch guard below
  // shares this owed predicate; the defeat-transition call in the step
  // tail keeps firing on each loss, as pinned by geno_tests.
  if(!progress.openingVictory && progress.result==RunResult::Defeat && !world.exploring && !meal.counterOpen && !regional.has_value()) { progress.retryArmed=false; world.enter(presence); if(!progress.genoGreeted) openingDefeatGuidance(); return; }
  // The Market front (market_front.h): the party walks the facade until it takes the lit
  // doorway, then the hall (world.area Market) takes over unchanged. Anything that moved the
  // party elsewhere (counter, shop, fight, travel) ends the scene first.
  if(marketFront.active) {
   if(!world.exploring || world.area!=AreaId::Market || meal.counterOpen || shopVisit.active || regional.has_value()) marketFront.end();
   else {
    if(!map.open) {
     if(marketFront.step(in,presence)) {
      ambientText.clear(); ambientTextTicks=0;
      if(openCounter(&in,presence)) {
       marketFront.counterEnteredFromFront=true;
       meal.requireRelease();
       return;
      }
      // If a modal blocks the counter, remain inside the Market at the entry.
      for(unsigned j=0;j<12;j++) { world.walkers[j].x=kMarketFrontDoorX-.9f+.6f*float(j%4); world.walkers[j].z=kMarketFrontDoorZ-1.6f-.6f*float(j/4); }
      world.requireRelease();
     }
     else {
      if(companions.mask!=0u) companions.stepOpeningFormation(marketFront.walk,presence);
      unsigned exitPlayer=0;
      const int side=marketFront.exitSide(in,presence,exitPlayer);
      if(side!=0 && !companions.isCompanion(static_cast<int>(exitPlayer)) && leaveMarketFrontBySide(side,exitPlayer,presence,profiler)) return;
     }
    }
    return;
   }
  }
  if(progress.shopOpen) { progress.stepShop(in,presence,meal); if(!progress.shopOpen) meal.requireRelease(); return; }
  if(builder.open) { if(builder.step(in,presence,levels,loadouts)) progress.changed(); if(!builder.open) { applyBuilds(); meal.requireRelease(); } return; }
  if(challenge.open) {
   // Perfect Pressure modal: consumes the frame like the Bowl Builder.
   // Success grants the engineers' loadout rewards (Pressure Extraction +
   // Forged Iron Bowl) and clears the pending flag. Closing with dodge
   // grants nothing; the challenge reopens on the next counter visit.
   const bool success=challenge.step(in,presence);
   if(success) { grantStoryLoadoutRewards(7); for(auto& l:loadouts) grantIngredient(l,"pressure_broth"); pressureChallengePending=false; pressureChallengeClosedAtCounter=false; applyBuilds(); meal.requireRelease(); }
   else if(challenge.failed) { quests.marks[7]=1; pressureChallengePending=false; pressureChallengeClosedAtCounter=false; ambientText="The pressure cooker's safety seal blew after 3 bad batches! The engineers scrap the prototype (no Forged Iron Bowl or Pressure Extraction)."; ambientTextTicks=bannerDwellTicks(ambientText,300,longerPrompts); progress.changed(); meal.requireRelease(); }
   else if(!challenge.open) { pressureChallengeClosedAtCounter=true; meal.requireRelease(); }
   return;
  }
  if(cooking.open) {
   // MAKE WORCESTER PLAYABLE Phase 1: the cooking modal consumes the
   // frame like the Bowl Builder. Completing a bowl grants the one-time
   // first-bowl rewards; closing with dodge abandons the bowl and grants
   // nothing. The counter stays open underneath.
   // Phase 3: serving (Done-screen Confirm with an order active) hands
   // the finished bowl to Mabel; the snapshot below is taken before the
   // cooking rewards clear the completed fields, because the serve path
   // reads the bowl's broth and tare.
   const auto outcome=cooking.step(in,presence);
   if(outcome==CookingOutcome::Completed) { lastCookedBroth=cooking.completedBroth; lastCookedTare=cooking.completedTare; grantCookingRewards(presence); if(cooking.restaurantEntry) { storyQuests.restaurant.pendingOverall=cooking.evaluation.overall; cooking.restaurantEntry=false; } if(cooking.competitionEntry) { storyQuests.competition.pending=judgeCompetitionBowl(cooking.evaluation); storyQuests.competition.hasPending=true; cooking.competitionEntry=false; } if(cooking.festivalEntry) { festival.pending=judgeCompetitionBowl(cooking.evaluation); festival.hasPending=true; if(festival.pending.remember) { const std::string won=grantFestivalTasting(&festival.lastRewardNames); festival.lastReward=won; festival.lastRewardName=won.empty()?"":kIngredients[static_cast<std::size_t>(ingredientIndex(won.c_str()))].name; } else { festival.lastReward.clear(); festival.lastRewardName.clear(); festival.lastRewardNames.clear(); } cooking.festivalEntry=false; } if(cooking.lateNightEntry) { lateNightSetCooked(quests); cooking.lateNightEntry=false; } if(cooking.missRamenEntry) { cooking.missRamenEntry=false; finishMissRamenErrand(presence); } applyBuilds(); meal.requireRelease(); }
   else if(outcome==CookingOutcome::Served) { if(servingRegular) serveRegularBowl(presence); else serveCustomerBowl(presence); servingRegular=false; meal.requireRelease(); }
   else if(outcome==CookingOutcome::Closed) { meal.requireRelease(); }
   return;
  }
  // Phase 9: after the cooking modal closes, reopen the festival at the
  // competition result if a festival bowl was just judged. The festival
  // reopens here (not in the cooking block) because the cooking modal is
  // still open on the Done screen when the bowl is judged.
  if(!cooking.open && festival.hasPending && !festival.open()) { refreshFestivalContext(presence); festival.begin(FestivalStage::CompetitionResult); meal.requireRelease(); return; }
  if(customer.open) {
   // Phase 3: the customer talk modal consumes the frame like the story
   // dialogue. It opens from the counter Talk action and from a serve.
   const int oldOrder=customer.orderState;
   customer.step(in,presence);
   if(customer.orderState!=oldOrder) progress.changed();
   meal.requireRelease(); story.requireRelease();
   if(meal.openTicks<100000) ++meal.openTicks;
   return;
  }
  if(festival.open()) {
   // Phase 9: the festival hub consumes the frame. Tasted grants the
   // next unowned tasting ingredient; CookRequested opens the cooking
   // modal flagged as the festival entry; Closed leaves the festival.
   refreshFestivalContext(presence);
   const auto outcome=festival.step(in,presence);
   if(outcome==FestivalOutcome::Tasted) {
    const std::string tasted=grantFestivalTasting(&festival.lastTastedNames);
    if(!tasted.empty()) progress.changed(); // a tasted ingredient is durable; bump the autosave revision like every other grant
    refreshFestivalContext(presence);
    festival.lastTasted=tasted;
    festival.lastTastedName=tasted.empty()?"":kIngredients[static_cast<std::size_t>(ingredientIndex(tasted.c_str()))].name;
    meal.requireRelease();
   } else if(outcome==FestivalOutcome::CookRequested) {
    cooking.festivalEntry=true; cooking.serveOffered=false; cooking.orderHint.clear();
    cooking.openCooking(loadouts,presence,meal.lastActor);
    meal.requireRelease();
   } else if(outcome==FestivalOutcome::Closed) {
    meal.requireRelease();
   }
   return;
  }
  if(shopVisit.active) { stepShopVisit(in,presence); return; }
  if(missInterior.ordering) {
   // Miss Ramen ordering (Day 2 task 8): the ordering menu consumes the
   // frame like the other modals. The menu text rides ambientText so it
   // stays visible while the menu is open; leaving clears it.
   const auto outcome=missInterior.stepOrder(in,presence,meal);
   if(missInterior.ordering) { ambientText=missInterior.orderText(meal,presence,clock.hour(),weather.rainFelt(),sealCount(bossProgress),bossProgress.susanoDefeated); ambientTextTicks=240; }
   else { ambientText.clear(); ambientTextTicks=0; world.requireRelease(); meal.requireRelease(); }
   (void)outcome;
   return;
  }
  if(regional.has_value()) { stepRegionalFight(in,presence); return; } // a regional boss fight consumes the frame
  stepHungerReminders(presence); // every exploration and open-counter tick; fights return above
  if(!meal.counterOpen) pressureChallengeClosedAtCounter=false; // leaving the counter re-arms the reopen
  if(pressureChallengePending && meal.counterOpen && !pressureChallengeClosedAtCounter) { challenge.openChallenge(); return; }
  // Feel Alive Batch E: the moves tutorial consumes the frame while
  // active (pre-fight only; session.arena is its practice arena).
  if(targetChallenge.active) {
   arena.setPresence(presence&4095u);
   arena.step(in,profiler);
   targetChallenge.step(arena,presence&4095u,reducedMotion);
   ambientText=targetChallenge.bannerText();
   ambientTextTicks=90;
   if(targetChallenge.finished) {
    targetChallengeCrownPlayer=targetChallenge.winnerPlayer();
    if(completeGameMode && targetChallengeCrownPlayer>=0) {
     const int tossGranted=awardPartyTickets(meal,presence,2);
     ambientText+=" ("+ticketGrantPhrase(tossGranted)+" & Golden Crown!)";
     ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
    }
    // A scoreless toss paid nothing and said nothing, so it read as a
    // missing reward. Say why, and that the booth takes another go.
    else if(completeGameMode) {
     ambientText+=" No egg landed, so no tickets this time. The booth is open for another try.";
     ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
    }
   }
   return;
  }
  if(tutorial.active) {
   const unsigned humanMask=((presence&~companions.mask)&4095u)!=0u?((presence&~companions.mask)&4095u):(presence&4095u);
   auto tutIn=in;
   for(unsigned c=0;c<12;++c) {
    if(companions.isCompanion(static_cast<int>(c)) && (humanMask&(1u<<c))==0u) {
     tutIn[c]=Input{};
    }
   }
   arena.setPresence(humanMask);
   arena.targetReducedMotion=reducedMotion;
   tutorial.qte.windowBonus=longerPrompts?30:0;
   tutorial.qte.holdToMashEnabled=holdToMash;
   tutorial.step(tutIn,humanMask,arena);
   if(!tutorial.active) opening.requireRelease();
   if(!tutorial.active && tutorial.roosterAfterPractice) {
    tutorial.roosterAfterPractice=false;
    arena=Arena(false);
    arena.setPresence(humanMask);
    for(unsigned i=0;i<12;i++) if((humanMask&(1u<<i))!=0) arena.players[i].inventory=6;
    startPracticeRooster(humanMask);
    tutorialBoss.quickSparring=true;
    tutorialBoss.step=TutorialStep::WinAndContinue;
   }
   if(arena.lastTargetHitTicks==90) {
    ambientText=arena.targetHitCallout();
    ambientTextTicks=120;
   }
   return;
  }
  // The tutorial offer: a fresh Dodge edge from a human player on any arrival page accepts.
  // Confirm is never consumed here; it falls through to the opening.
  const unsigned offerHumanMask=((presence&~companions.mask)&4095u)!=0u?((presence&~companions.mask)&4095u):(presence&4095u);
  if(tutorialOfferDue() && tutorial.offerStep(in,offerHumanMask)) {
   tutorial.begin(offerHumanMask,arena,completeGameMode);
   tutorial.roosterAfterPractice=completeGameMode;
   return;
  }
  if(!opening.fightReady()) {
   // THE FOURTH EGG (Section 6): the opening entrance's interactive
   // cinematic. The entrance clock freezes while the QTE runs, so the
   // QTE always completes inside the entrance stage.
   if(opening.stage!=OpeningStage::Entrance) cinematicDoneThisEntrance=false;
   if(cinematicActive()) { stepCinematic(in,presence); return; }
   if(opening.stage==OpeningStage::Entrance && opening.entranceTicks>=kFourthEggTriggerTick && !cinematicDoneThisEntrance) {
    cinematicDoneThisEntrance=true;
    const auto* def=cinematicDefById("fourth_egg");
    if(def!=nullptr) { cinematicDef=def; cinematic.begin(def->prompts,def->promptCount,true);cinematic.stopOnMiss=true; }
   }
   // The opening's own fight is the unmodified standard fight: hunger never changes it.
   if(opening.step(in,presence)) {
    progress.beginRun(RunKind::Opening); rearmPhaseCinematics(); arena=makeOpeningFight(); applyBuilds();
    companions.syncSlots(presence,false);
    arena.companionMask=companions.mask;
    arena.setPresence(companions.effectivePresence(presence));
    { const int h=std::max(1,CompanionState::countBits(presence)); companions.resetForFight(scalingHealthFor(goldenOpeningScaling(),h)*arena.finalPhase); }
    meal.beginFight(); story.close(); cat.close(); applyFourthEggOutcome(presence);
   } else if(companions.mask!=0u && opening.walking()) {
    companions.stepOpeningFormation(opening,presence);
   }
   return;
  }
  if(world.exploring) {
   // A8: the wipe-retry offer lives only on the wipe return.
   // Travel clears it (the latched area no longer matches, which
   // covers street-gate travel, retreat, and interior entries);
   // an impossible retry clears it (guards failed); leaving the
   // trigger zone disarms it, and the offer stays, re-armable on
   // return. Presence, not connection, decides the zone: a
   // disconnected player's walker still stands at the trigger.
   if(regionalWipeRetry.has_value()) {
    if(world.area!=regionalWipeRetryArea || !wipeRetryChallengeable(*regionalWipeRetry)) clearRegionalWipeRetry();
    else {
     bool anyoneAtSpot=false;
     for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && bossChallengeAt(i)==*regionalWipeRetry) anyoneAtSpot=true;
     if(!anyoneAtSpot) regionalWipeRetryArmed=false;
    }
   }
   if(!progress.openingVictory && progress.result==RunResult::Defeat && !progress.genoGreeted) { openingDefeatGuidance();return; }
   if(chats.active()) { chats.step(in,presence); if(!chats.active()) world.requireRelease(); return; }
   // A10: no Dodge/Collect chat hijack here anymore; chats open on
   // Confirm in the interact routing loop below.
   if(world.area==AreaId::Canal) {
    winter.arrive(world.visits[1]); const bool wasWinter=winter.modalActive();
    winter.step(in,presence,world); // covered by CPU Simulation; preserve original counter-only NPC metric scope
    syncHandBuiltQuestMirrors(); // R1 M2: quest 3 follows the winter arc.
    if(wasWinter || winter.modalActive()) { world.requireRelease(); return; }
   }
   if(world.area==AreaId::Market && world.visits[0]!=storyQuests.lastMarketVisit) { storyQuests.lastMarketVisit=world.visits[0]; storySync(quests,world.visits[0],StoryTrigger::Market); }
   // A2: the Market branch step runs only in the Market, mirroring the
   // sync line above. Outside the Market a pending branch must not
   // consume the frame; the display surfaces it awaited have landed
   // (R2/R4 journal and map, F1 modal).
   // D20: clear the Collect release guard on the first tick no Collect
   // is held, before anything can consume the frame. The clear used to
   // sit in the Collect routing below, which a Market story branch
   // skipped, so after a retreat into the Market the next Collect was
   // swallowed as the retreat's own press. Same rule, earlier.
   { bool held=false; for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel && in[i].collect) held=true; if(!held) retreatNeedsCollectRelease=false; }
   // A Collect press that the routing below would not honour (the
   // retreat's own held press, a joiner's carried-over press) must not
   // defer the branch either, so the story sees only live presses.
   std::array<Input,12> storyIn=in;
   for(unsigned i=0;i<12;i++) if(retreatNeedsCollectRelease || collectJoinHeld[i]) storyIn[i].collect=false;
   if(world.area==AreaId::Market && !sitIn.active && !chairman.active && storyPendingQuest(quests,world.visits[0],StoryTrigger::Market)!=-1 && storyStep(storyQuests,storyIn,presence,quests,progress,world.visits[0],StoryTrigger::Market,progress.openingVictory,clock.minuteOfDay,storyHostSlot())) { storyChoiceFight(presence); world.requireRelease(); return; }
   // The Great Chicken Sit-In: the brief or debrief took the sit-in; the
   // eggs start rolling in the Market.
   if(storyQuests.sitIn.startSitIn) { storyQuests.sitIn.startSitIn=false; beginSitIn(); world.requireRelease(); return; }
   // The Alleyway Chairman: the brief or debrief handed over a saucer.
   if(storyQuests.chairman.startApproach) { storyQuests.chairman.startApproach=false; beginChairman(); world.requireRelease(); return; }
   // D13: a branch the player walked away from says where it went, so
   // the story never vanishes without a word. The player keeps walking
   // this same tick.
   if(storyQuests.marketWalkedAway) { storyQuests.marketWalkedAway=false; ambientText="The story can wait. It will be here on your next Market visit."; ambientTextTicks=180; }
   // Phase 9: the shop at 2:13 AM asked for a bowl for the chef. Open
   // the cooking modal flagged as the late-night entry (never a Mabel
   // serve); the bowl is recorded as cooked on completion. The Market is
   // the location (not the counter), so this check lives here, after the
   // Market story check. The head cook defaults to the lowest present
   // slot (no counter lastActor at the Market).
   if(storyQuests.lateNight.openCooking) {
    storyQuests.lateNight.openCooking=false;
    cooking.lateNightEntry=true; cooking.serveOffered=false; cooking.orderHint.clear();
    cooking.openCooking(loadouts,presence);
    world.requireRelease(); return;
   }
   // Living Worcester: schedules, the Stuggle Brother, Turtle Boy, and
   // Technocopia all step with exploration. The clock already advanced at
   // the top of step(); these systems read it.
   npcs.step(clock,world.area);
   if(pedestrians.area!=world.area || pedestrianDay!=clock.day) { pedestrians=makePedestrianCrowd(world.area,clock.day); pedestrianDay=clock.day; pedestrianScheduler.reset(pedestrians); }
   // Scheduled crowd step (25-NPC merge): the crowd steps through the
   // scheduler at distance-based rates (30/10/2 Hz by band) with
   // render interpolation between sim steps. The legacy per-tick
   // stepPedestrianCrowd is unchanged and remains available for
   // comparison. Focus is the centroid of the present walkers, as in
   // DistrictWorld::refresh (12 walkers on current main).
   float focusX=0,focusZ=0; int focusCount=0;
   for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) { focusX+=world.walkers[i].x; focusZ+=world.walkers[i].z; ++focusCount; }
   if(focusCount) { focusX/=static_cast<float>(focusCount); focusZ/=static_cast<float>(focusCount); } else { focusX=world.walkers[0].x; focusZ=world.walkers[0].z; }
   stepPedestrianCrowdScheduled(pedestrians,pedestrianScheduler,focusX,focusZ);
   southbridgeNpcs.step(clock,world.area);
   turtle.stepInteraction();
   missRamen.stepInteraction();
   missInterior.stepInteraction();
   totalityWall.stepInteraction();
   worcesterCommon.stepInteraction();
   unionStation.stepInteraction();
   mechanicsHall.stepInteraction();
   blackstoneCanal.stepInteraction();
   bancroftTower.stepInteraction();
   greenHillPark.stepInteraction();
   antiquarianSociety.stepInteraction();
   easterEggs.stepInteraction();
   bettysExterior.stepInteraction();
   bettysInterior.stepInteraction();
   convergence.stepInteraction();
   syncHistoricalMap(); // The historical map fills in from completed examines and first reads (M15).
   // The offer and its banner stay up while the player who drew it is
   // still at the circle: the choice is a five-stage fight, and four
   // seconds after the last page was too short to decide. Walking away
   // lets the banner end and starts the 240-tick window as before.
   if(susanoChoice.active && susanoChoice.activePlayer>=0 && world.nearConvergenceCircle(static_cast<unsigned>(susanoChoice.activePlayer))
      && ambientText==susanoChoice.offerText(presence)) {
    susanoChoice.dialogueTicks=std::max(susanoChoice.dialogueTicks,240);
    ambientTextTicks=std::max(ambientTextTicks,60); // the offer waits for the answer, like a talk page
   }
   susanoChoice.stepChoice();
   // Broth Walkers step with exploration. Leaving the event district
   // resolves the encounter offscreen; entering an eligible district
   // rolls the rare spawn once per visit. Blocked during cinematics,
   // regional fights, chats, and the winter modal.
   if(brothWalkers.active() && world.area!=brothWalkers.district) brothWalkers.leaveDistrict();
   brothWalkers.step(world.walkers,presence);
   brothWalkers.stepInteraction();
   if(brothWalkers.maybeSpawn(world.area,clock.day,world.visits[static_cast<std::size_t>(world.area)],cinematicDef!=nullptr || regional.has_value() || chats.active() || winter.modalActive()) && (ambientText.empty() || ambientTextTicks==0)) { ambientText=brothWalkers.text(presence); ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts); } // spawn announcement yields to a live banner
   if(world.area==AreaId::KelleySquare) {
    StuggleContext sctx; sctx.raining=weather.rainFelt(); sctx.liberatedRestaurants=sealCount(bossProgress); sctx.maxPlayerLevel=maxPlayerLevel(); sctx.susanoDefeated=bossProgress.susanoDefeated; sctx.chickenNearby=false; sctx.kelleyVisits=world.visits[2];
    stuggle.step(world.walkers,presence,clock,sctx);
    syncStuggleMemory();
    if(stuggle.currentDialogue!=-3) stuggleRepeatShown=false;
    // Keep an armed shop or gate prompt visible until the next Confirm or expiry.
    const bool showStuggleText=!pendingBossChallenge.has_value() || pendingBossChallengeTicks<=1;
    const bool stuggleKnewBefore=knowsFact(npcMemory,MemorySubject::Stuggle,NpcFact::MetBefore);
    if(stuggle.tryVibeCheck(world.walkers,presence,sctx,clock)) {
     recordFact(npcMemory,MemorySubject::Stuggle,NpcFact::MetBefore,NpcKnowledgeSource::Direct,-1,clock.day);
     // Phase 7: the VIBE CHECK is the brother's performance, and the player
     // is present for it. Attending is witnessed, not direct: the player
     // watches his act, they do not perform it with him.
     recordFact(npcMemory,MemorySubject::Stuggle,NpcFact::AttendedPerformance,NpcKnowledgeSource::Witnessed,-1,clock.day);
     for(unsigned p=0;p<12;p++) if((presence&(1u<<p))!=0) { const float dx=world.walkers[p].x-stuggle.x,dz=world.walkers[p].z-stuggle.z; if(dx*dx+dz*dz<=16.f) recordFact(npcMemory,MemorySubject::Stuggle,NpcFact::Introduced,NpcKnowledgeSource::Direct,static_cast<int>(p),clock.day); }
     stuggleRepeatFollowUp=stuggleKnewBefore;
     if(showStuggleText) { ambientText=stuggle.currentText(); ambientTextTicks=150; }
    }
    // A repeat encounter's follow-up, from memory: the mandatory VIBE CHECK
    // still fires first, then the repeat line replaces the generic
    // follow-up once. The generic follow-up must not overwrite it while
    // the -3 dialogue is showing.
    else if(showStuggleText && stuggle.currentDialogue==-3 && stuggleRepeatFollowUp) {
     const auto line=memoryDialogue(npcMemory,MemorySubject::Stuggle,memorySnapshot());
     if(line.line!=nullptr) { ambientText=std::string("STUGGLE BROTHER: \"")+line.line+"\""; ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts); acknowledgeMemoryLine(MemorySubject::Stuggle,line); stuggleRepeatShown=true; }
     else { ambientText=stuggle.currentText(); ambientTextTicks=60; }
     stuggleRepeatFollowUp=false;
    }
    else if(showStuggleText && !stuggle.currentText().empty() && stuggle.activity!=StuggleActivity::ShoutVibeCheck && !(stuggle.currentDialogue==-3 && stuggleRepeatShown) && (ambientText.empty() || ambientTextTicks==0 || ambientText.rfind("STUGGLE BROTHER",0)==0 || ambientText.rfind("PEDESTRIAN",0)==0)) { ambientText=stuggle.currentText(); ambientTextTicks=60; } // routine ambient line yields to a live banner (text presentation 2026-12-09)
   }
   if(world.area==AreaId::TechnocopiaResearch) { technocopia.discover(); showEngineerMemoryLine(); }
   grantTechnocopiaRewards(presence);
   refreshNpcSeparation(); // Draw offsets: after every position update, before any routing return.
   // NPC interaction selection (Batch 2): picks reset on area change
   // (a pick never leaks across areas), then this tick's flick edges
   // cycle the picks. Picks survive modal open/close because this
   // block runs only on free-exploration ticks and the stored
   // identities persist in the Session members.
   if(streetPets.area!=world.area || streetPets.day!=clock.day) streetPets.rebuildForArea(world.area,clock.day);
   float petPx[12]{},petPz[12]{};
   for(unsigned pi=0;pi<12;pi++) { petPx[pi]=world.walkers[pi].x; petPz[pi]=world.walkers[pi].z; }
   streetPets.step(petPx,petPz,presence,clock.hour(),weather.rainFelt());
   coop.tickTimers();
   coopEmotes.tick();
   if(completeGameMode) {
    for(unsigned mi=0;mi<12;mi++) {
     const bool down=(presence&(1u<<mi))!=0 && in[mi].connected && !in[mi].cancel && in[mi].lockToggle;
     if(down && !rematchModHeld[mi] && rematchableBossAt(mi)!=BossId::Count) {
      bossModifier=cycleBossModifier(bossModifier);
      ambientText=std::string("CHEF'S SPECIAL ARMED: ")+bossModifierLabel(bossModifier)+(bossModifier!=BossModifier::Standard?" (+25% XP & up to +2 Bonus Tickets on a sparring-rematch win!)":" (standard sparring rewards)");
      ambientTextTicks=bannerDwellTicks(ambientText,200,longerPrompts);
     }
     rematchModHeld[mi]=down;
    }
   }
   for(unsigned ri=0;ri<12;ri++) {
    if((presence&(1u<<ri))!=0 && in[ri].connected && !in[ri].cancel && in[ri].guard && in[ri].dodge && !regroupJoinHeld[ri]) {
     if(coop.regroupPartyToLeader(world,presence,static_cast<int>(ri))) {
      { const std::string line=playerLabel(ri)+" called the party to regroup!";
        if(!ambientText.empty() && ambientTextTicks>90) { if(ambientText.find(line)==std::string::npos) ambientText+="\n"+line; ambientTextTicks=std::max(ambientTextTicks,bannerDwellTicks(ambientText,150,longerPrompts)); }
        else { ambientText=line; ambientTextTicks=bannerDwellTicks(line,150,longerPrompts); } }
      break;
     }
    }
   }
   // Interiors depth 4: walking away cancels the armed order, as the
   // arm line promises. The arm held for its full 5 s after the
   // arming player left the shop (or the guarded gate), so returning
   // and pressing started a fight they thought they had declined.
   if(pendingBossChallenge.has_value() && pendingBossChallengeBy>=0) {
    const unsigned by=static_cast<unsigned>(pendingBossChallengeBy);
    const int side=world.gateSide(by);
    const bool atShop=bossSpotAt(by)==*pendingBossChallenge;
    const bool atGuardedGate=side!=0 && streetGateGuard(world.area,side)==*pendingBossChallenge;
    if(!atShop && !atGuardedGate) { pendingBossChallenge.reset(); pendingBossChallengeTicks=0; pendingBossChallengeBy=-1; }
   }
   pendingBossChallengeFresh=false; // an arm from an earlier tick may now be completed
   if(world.area!=npcSelectionArea) { npcSelections={}; npcSelectionArea=world.area; }
   for(unsigned i=0;i<12;i++) if(npcCycleEdge[i]!=0) cycleTalkSelection(i,npcCycleEdge[i]);
   // Crazy NPC monologue upkeep: Dodge, walking away, leaving the
   // area, or a disconnect ends the rant cleanly and stops its
   // speech; nothing about it is saved.
   if(crazyNpc.active()) {
    const int owner=crazyNpc.owner;
    const bool ownerHere=owner>=0 && owner<12 && (presence&(1u<<static_cast<unsigned>(owner)))!=0
      && in[static_cast<unsigned>(owner)].connected
      && nearCrazyNpc(world.area,world.walkers[static_cast<unsigned>(owner)].x,world.walkers[static_cast<unsigned>(owner)].z);
    const bool dodgeEdge=ownerHere && in[static_cast<unsigned>(owner)].dodge && !crazyNpc.dodgeHeld;
    if(ownerHere) crazyNpc.dodgeHeld=in[static_cast<unsigned>(owner)].dodge;
    if(!ownerHere || dodgeEdge) {
     crazyNpc.dismiss(); crazyNpc.dodgeHeld=false;
     if(ambientText.rfind("[!] ANSELM CROWE",0)==0) { ambientText.clear(); ambientTextTicks=0; }
     voice.stop();
    }
   }
   // Egg preacher upkeep: Dodge, walking away, leaving the area, or
   // a disconnect ends the sermon cleanly and stops its speech.
   if(eggPreacher.active()) {
    const int owner=eggPreacher.owner;
    const bool ownerHere=owner>=0 && owner<12 && (presence&(1u<<static_cast<unsigned>(owner)))!=0
      && in[static_cast<unsigned>(owner)].connected
      && nearEggPreacher(world.area,world.walkers[static_cast<unsigned>(owner)].x,world.walkers[static_cast<unsigned>(owner)].z);
    const bool dodgeEdge=ownerHere && in[static_cast<unsigned>(owner)].dodge && !eggPreacher.dodgeHeld;
    if(ownerHere) eggPreacher.dodgeHeld=in[static_cast<unsigned>(owner)].dodge;
    if(!ownerHere || dodgeEdge) {
     eggPreacher.dismiss(); eggPreacher.dodgeHeld=false;
     if(ambientText.rfind("[!] AMOS TALLY",0)==0) { ambientText.clear(); ambientTextTicks=0; }
     voice.stop();
    }
   }
   // False flag upkeep: Dodge, walking away, leaving the area, or
   // a disconnect ends the accusation cleanly and stops its speech.
   if(falseFlag.active()) {
    const int owner=falseFlag.owner;
    const bool ownerHere=owner>=0 && owner<12 && (presence&(1u<<static_cast<unsigned>(owner)))!=0
      && in[static_cast<unsigned>(owner)].connected
      && nearFalseFlag(world.area,world.walkers[static_cast<unsigned>(owner)].x,world.walkers[static_cast<unsigned>(owner)].z);
    const bool dodgeEdge=ownerHere && in[static_cast<unsigned>(owner)].dodge && !falseFlag.dodgeHeld;
    if(ownerHere) falseFlag.dodgeHeld=in[static_cast<unsigned>(owner)].dodge;
    if(!ownerHere || dodgeEdge) {
     falseFlag.dismiss(); falseFlag.dodgeHeld=false;
     if(ambientText.rfind("[!] SILAS VANE",0)==0) { ambientText.clear(); ambientTextTicks=0; }
     voice.stop();
    }
   }
   // Visionary upkeep: Dodge, walking away, leaving the area, or
   // a disconnect ends the praise cleanly and stops its speech.
   if(visionary.active()) {
    const int owner=visionary.owner;
    const bool ownerHere=owner>=0 && owner<12 && (presence&(1u<<static_cast<unsigned>(owner)))!=0
      && in[static_cast<unsigned>(owner)].connected
      && nearVisionary(world.area,world.walkers[static_cast<unsigned>(owner)].x,world.walkers[static_cast<unsigned>(owner)].z);
    const bool dodgeEdge=ownerHere && in[static_cast<unsigned>(owner)].dodge && !visionary.dodgeHeld;
    if(ownerHere) visionary.dodgeHeld=in[static_cast<unsigned>(owner)].dodge;
    if(!ownerHere || dodgeEdge) {
     visionary.dismiss(); visionary.dodgeHeld=false;
     if(ambientText.rfind("[!] VERA LUMEN",0)==0) { ambientText.clear(); ambientTextTicks=0; }
     voice.stop();
    }
   }
   // Four chickens upkeep: Dodge, walking away, leaving the area,
   // or a disconnect ends the celebration cleanly and stops speech.
   if(fourChickens.active()) {
    const int owner=fourChickens.owner;
    const bool ownerHere=owner>=0 && owner<12 && (presence&(1u<<static_cast<unsigned>(owner)))!=0
      && in[static_cast<unsigned>(owner)].connected
      && nearFourChickens(world.area,world.walkers[static_cast<unsigned>(owner)].x,world.walkers[static_cast<unsigned>(owner)].z);
    const bool dodgeEdge=ownerHere && in[static_cast<unsigned>(owner)].dodge && !fourChickens.dodgeHeld;
    if(ownerHere) fourChickens.dodgeHeld=in[static_cast<unsigned>(owner)].dodge;
    if(!ownerHere || dodgeEdge) {
     fourChickens.dismiss(); fourChickens.dodgeHeld=false;
     if(ambientText.rfind("[!] MARTY VALE",0)==0) { ambientText.clear(); ambientTextTicks=0; }
     voice.stop();
    }
   }
   // Four lives upkeep: Dodge, walking away, leaving the area, or
   // a disconnect ends the tally cleanly and stops its speech.
   if(fourLives.active()) {
    const int owner=fourLives.owner;
    const bool ownerHere=owner>=0 && owner<12 && (presence&(1u<<static_cast<unsigned>(owner)))!=0
      && in[static_cast<unsigned>(owner)].connected
      && nearFourLives(world.area,world.walkers[static_cast<unsigned>(owner)].x,world.walkers[static_cast<unsigned>(owner)].z);
    const bool dodgeEdge=ownerHere && in[static_cast<unsigned>(owner)].dodge && !fourLives.dodgeHeld;
    if(ownerHere) fourLives.dodgeHeld=in[static_cast<unsigned>(owner)].dodge;
    if(!ownerHere || dodgeEdge) {
     fourLives.dismiss(); fourLives.dodgeHeld=false;
     if(ambientText.rfind("[!] ODELL FENN",0)==0) { ambientText.clear(); ambientTextTicks=0; }
     voice.stop();
    }
   }
   // Ajitama or death upkeep: Dodge, walking away, leaving the
   // area, or a disconnect ends the declaration cleanly and stops
   // its speech.
   if(ajitamaOrDeath.active()) {
    const int owner=ajitamaOrDeath.owner;
    const bool ownerHere=owner>=0 && owner<12 && (presence&(1u<<static_cast<unsigned>(owner)))!=0
      && in[static_cast<unsigned>(owner)].connected
      && nearAjitamaOrDeath(world.area,world.walkers[static_cast<unsigned>(owner)].x,world.walkers[static_cast<unsigned>(owner)].z);
    const bool dodgeEdge=ownerHere && in[static_cast<unsigned>(owner)].dodge && !ajitamaOrDeath.dodgeHeld;
    if(ownerHere) ajitamaOrDeath.dodgeHeld=in[static_cast<unsigned>(owner)].dodge;
    if(!ownerHere || dodgeEdge) {
     ajitamaOrDeath.dismiss(); ajitamaOrDeath.dodgeHeld=false;
     if(ambientText.rfind("[!] MARISOL VEGA",0)==0) { ambientText.clear(); ambientTextTicks=0; }
     voice.stop();
    }
   }
   // Eight chickens upkeep: Dodge, walking away, leaving the
   // area, or a disconnect ends the reckoning cleanly.
   if(eightChickens.active()) {
    const int owner=eightChickens.owner;
    const bool ownerHere=owner>=0 && owner<12 && (presence&(1u<<static_cast<unsigned>(owner)))!=0
      && in[static_cast<unsigned>(owner)].connected
      && nearEightChickens(world.area,world.walkers[static_cast<unsigned>(owner)].x,world.walkers[static_cast<unsigned>(owner)].z);
    const bool dodgeEdge=ownerHere && in[static_cast<unsigned>(owner)].dodge && !eightChickens.dodgeHeld;
    if(ownerHere) eightChickens.dodgeHeld=in[static_cast<unsigned>(owner)].dodge;
    if(!ownerHere || dodgeEdge) {
     eightChickens.dismiss(); eightChickens.dodgeHeld=false;
     if(ambientText.rfind("[!] WALTER PRUITT",0)==0) { ambientText.clear(); ambientTextTicks=0; }
     voice.stop();
    }
   }
   // Interaction routing (interact button, edge-triggered via the world's
   // confirmHeld): Turtle Boy first, then the nearest present NPC, then
   // the Stuggle Brother. A handled interaction consumes the frame so the
   // same press does not also trigger gate travel.
   for(unsigned i=0;i<12;i++) {
    if((presence&(1u<<i))==0 || !in[i].connected || in[i].cancel || !in[i].interact) continue;
    if(companions.isCompanion(static_cast<int>(i))) continue; // companions never confirm anything in exploration
    const bool down=true,edge=down && !world.confirmHeld[i];
    if(!edge) continue;
    ambientPressArea=world.area; ambientPressX=world.walkers[i].x; ambientPressZ=world.walkers[i].z;
    ambientPressBy=static_cast<int>(i); ambientPressPrior=ambientText; ambientPressCapture=true;
    if(isPortlandMarketReturn(world.area,world.gateSide(i)) && openRecoveryMarketReturn()) continue; // the gate owns this press
    // A8: the regional wipe retry claims the press before every
    // other branch, but only when the press would challenge the
    // wiped boss through normal routing (bossChallengeAt). The
    // first edge arms; the second rebuilds the encounter. A press
    // anywhere else, or at another boss's trigger, routes
    // normally. The press is consumed either way, like every
    // handled interaction, so the same press never also travels.
    // Fourth Egg Syndrome: at the venue with the march, Confirm faces
    // the chicken at full strength (the sparring rematch), ahead of the
    // shop entry and the wipe retry the same spot would otherwise take.
    if(eggMarch.active && eggMarch.atVenue && eggMarch.venue.chicken!=BossId::Count && !companions.isCompanion(static_cast<int>(i))) {
     clearRegionalWipeRetry(); pendingBossChallenge.reset(); pendingBossChallengeTicks=0; pendingBossChallengeBy=-1;
     if(startOpenWorldRematch(eggMarch.venue.chicken,presence)) {
      ambientText="The march chants behind you. "+ambientText;
      ambientTextTicks=std::max(ambientTextTicks,bannerDwellTicks(ambientText,200,longerPrompts));
     }
     world.requireRelease(); return;
    }
    if(regionalWipeRetry.has_value() && bossChallengeAt(i)==*regionalWipeRetry) {
     if(!regionalWipeRetryArmed || pendingBossChallengeFresh) { regionalWipeRetryArmed=true; pendingBossChallengeFresh=true; world.requireRelease(); return; }
     retryRegionalWipeFight(presence);
     world.requireRelease(); return;
    }
    // Boss shop entry (playtest fix 2026-12-12): the first Confirm
    // at a boss trigger steps inside the ramen shop. Boss triggers
    // are radius-2 discs with no visible edge, and the same Confirm
    // pets cats, talks, and examines, so a single press must never
    // start a fight the player did not mean to start: entering is
    // safe, ordering the signature bowl at the counter inside is
    // the deliberate act, and walking out leaves without fighting.
    // The Susano choice keeps its own two-step offer (exception
    // unchanged), and the Golden opening fight is untouched.
    {
     const BossId challenge=bossChallengeAt(i);
     if(challenge!=BossId::Count && challenge!=BossId::SusanoChicken) {
      enterBossShopVisit(challenge,static_cast<int>(i),presence);
      return;
     }
    }
    // NPC interaction selection (Batch 2): this press's talk
    // candidates, resolved once. The boss, door, landmark, and egg
    // branches below return on firing without mutating talk state,
    // so this resolution stays valid at the talk branches. The
    // resolved candidate is the stored pick when it is still a
    // candidate, else candidates[0]: the priority winner, exactly
    // today's behavior when the player never flicks.
    const auto talkCands=talkCandidates(i);
    const int resolvedTalk=resolveTalkSelectionIndex(npcSelections[i],talkCands);
    const TalkCandidateKind resolvedKind=resolvedTalk>=0?talkCands[static_cast<std::size_t>(resolvedTalk)].kind:TalkCandidateKind::Count;
    const int resolvedId=resolvedTalk>=0?talkCands[static_cast<std::size_t>(resolvedTalk)].id:-1;
    if(world.area==AreaId::Canal && world.nearPressureHouse(i) && !bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated) {
     if(startKettleFight(presence)) {
      world.requireRelease(); return;
     }
    }
    if(world.area==AreaId::PortlandStreet && world.nearLedgerOffice(i) && !bossProgress.bosses[static_cast<std::size_t>(BossId::CensusHen)].defeated) {
     if(startRegionalFight(BossId::CensusHen,presence)) {
      world.requireRelease(); return;
     }
    }
    // The Rail Conductor (Fourteen Seals M1): Square at the Union Station
    // platform (Portland Street east side south) challenges the Conductor.
    // Routes before the Union Station examine: the platform sits 4.0 from
    // the station marker. The east gate (6,0) sits 2.24 away, so the
    // Conductor GUARDS the east gate (see kGateGuards): the boss wins the
    // overlap lens (no !nearGate guard on this branch anymore; the M2 gate
    // rule is superseded for boss branches) and travel through the gate
    // stays blocked until the Conductor is beaten. After the Conductor is
    // beaten the platform is quiet and the examine works.
    if(world.area==AreaId::PortlandStreet && world.nearRailPlatform(i) && !bossProgress.bosses[static_cast<std::size_t>(BossId::RailConductor)].defeated) {
     if(startRegionalFight(BossId::RailConductor,presence)) {
      world.requireRelease(); return;
     }
    }
    // The Brine Matriarch (Fourteen Seals M2): Square in the Quinsigamond
    // Lake shallows (east side south) challenges the Matriarch. The lake
    // holds no other landmark, egg, or fixed NPC, and the west gate
    // (-6,0) sits 11.18 away, so no gate guard is needed. After the
    // Matriarch is beaten the shallows are quiet.
    if(world.area==AreaId::QuinsigamondLake && world.nearLakeShallows(i) && !bossProgress.bosses[static_cast<std::size_t>(BossId::BrineMatriarch)].defeated) {
     if(startRegionalFight(BossId::BrineMatriarch,presence)) {
      world.requireRelease(); return;
     }
    }
    // The Chalk Comb (Fourteen Seals M3): Square at the geometry hall on
    // Worcester Common's south side (0,3) challenges the Comb. The hall is
    // a lecture hall at Clark University, a short walk down Main Street
    // from the Common; Clark itself is not a modeled area, so the trigger
    // sits on the Common's south side to make that walk legible. The
    // Truffle House sits 5.10 away, the Convergence circle 7.07 away,
    // Mechanics Hall 5.39 away, Turtle Boy 3.0 away, the Burnside plaque
    // 2.83 away (outside the trigger radius, so the plaque still reads),
    // and the east gate 7.16 away. The south gate (0,8.78) sits 0.3 away,
    // inside the trigger: the hall fully covers the gate, so the Comb
    // GUARDS the south gate (see kGateGuards) and the party cannot travel
    // to Kelley Square until the Comb is beaten. After the Comb is beaten
    // the hall is quiet.
    if(world.area==AreaId::WorcesterCommon && world.nearGeometryHall(i) && !bossProgress.bosses[static_cast<std::size_t>(BossId::ChalkComb)].defeated) {
     if(startRegionalFight(BossId::ChalkComb,presence)) {
      world.requireRelease(); return;
     }
    }
    // The Lattice Bantam (Fourteen Seals M4): Square at the machine shop
    // on Norwich Street's south-east side (3,3) challenges the Bantam.
    // The shop is a machine shop at Worcester Polytechnic Institute, a
    // short walk from Norwich Street; WPI itself is not a modeled area,
    // so the trigger sits on Norwich Street to make that walk legible.
    // The American Antiquarian Society sits 5.83 away and the east gate
    // to Worcester Common 4.61 away, so no landmark or gate conflict
    // exists and no gate guard is needed. After the Bantam is beaten the
    // shop is quiet.
    if(world.area==AreaId::NorwichStreet && world.nearMachineShop(i) && !bossProgress.bosses[static_cast<std::size_t>(BossId::LatticeBantam)].defeated) {
     if(startRegionalFight(BossId::LatticeBantam,presence)) {
      world.requireRelease(); return;
     }
    }
    // The Blizzard Broody (Fourteen Seals M5): Square at the Elm Park
    // snowfield on Worcester Common's north side (0,-3.5) challenges the
    // Broody. The snowfield is a snowfield at Elm Park, a short walk west
    // along Highland Street from the Common; Elm Park itself is not a
    // modeled area, so the trigger sits on the Common's north side to make
    // that walk legible. The 1850 convention marker and Mechanics Hall
    // both sit 2.5 away, Turtle Boy 3.5 away, and the geometry hall 6.5
    // away, so no landmark, plaque, or gate conflict exists. After the
    // Broody is beaten the snowfield is quiet.
    if(world.area==AreaId::ElmPark && world.nearElmPark(i) && !bossProgress.bosses[static_cast<std::size_t>(BossId::BlizzardBroody)].defeated) {
     if(startRegionalFight(BossId::BlizzardBroody,presence)) {
      world.requireRelease(); return;
     }
    }
    // The Orchard Hen (Fourteen Seals M6): Square at the orchard on
    // Quinsigamond Lake's north-east side (3,-3) challenges the Hen. The
    // orchard is an orchard at Green Hill Park, a short walk north from
    // the lake; Green Hill Park itself is not a modeled area, so the
    // trigger sits on the lake's north side to make that walk legible.
    // The lake shallows sit 5.39 away and the west gate to Southbridge
    // Street 9.96 away, so no landmark, plaque, or gate conflict exists.
    // After the Hen is beaten the orchard is quiet.
    if(world.area==AreaId::QuinsigamondLake && world.nearOrchard(i) && !bossProgress.bosses[static_cast<std::size_t>(BossId::OrchardHen)].defeated) {
     if(startRegionalFight(BossId::OrchardHen,presence)) {
      world.requireRelease(); return;
     }
    }
    // The Chimney Rooster (Fourteen Seals M7): Square at the chimneyworks
    // on Southbridge Street's south side (0,3) challenges the Rooster.
    // The chimneyworks is a chimney works on Vernon Hill, a short walk
    // south from Southbridge Street; Vernon Hill itself is not a modeled
    // area, so the trigger sits on the street's south side to make that
    // walk legible. Miss Ramen sits 7.07 away, Hurricane Betty's 7.07
    // away, the Totality wall 5.0 away, and the north gate to Portland
    // Street 6.8 away, so no landmark, plaque, or gate conflict exists.
    // After the Rooster is beaten the flue is clear.
    if(world.area==AreaId::SouthbridgeStreet && world.nearChimneyworks(i) && !bossProgress.bosses[static_cast<std::size_t>(BossId::ChimneyRooster)].defeated) {
     if(startRegionalFight(BossId::ChimneyRooster,presence)) {
      world.requireRelease(); return;
     }
    }
    // The Bellringer (Fourteen Seals M8): Square at the bell tower on
    // Worcester Common's south-west side (-4,4.5) challenges the
    // Bellringer. The bell tower is a bell tower at the College of the
    // Holy Cross, a short walk west from the Common; Holy Cross itself
    // is not a modeled area, so the trigger sits on the Common's
    // south-west side to make that walk legible. The Truffle House sits
    // 2.69 away, the Elm Park marker egg 3.20 away, the geometry hall
    // 4.27 away, and the south gate to Kelley Square 4.06 away, so no
    // landmark, plaque, or gate conflict exists. After the Bellringer is
    // beaten the echo is still.
    if(world.area==AreaId::WorcesterCommon && world.nearBellTower(i) && !bossProgress.bosses[static_cast<std::size_t>(BossId::Bellringer)].defeated) {
     if(startRegionalFight(BossId::Bellringer,presence)) {
      world.requireRelease(); return;
     }
    }
    // The Archivist Chick (Fourteen Seals M9): Square at the library
    // stacks on Kelley Square's north-east side (3,-3) challenges the
    // Archivist. The stacks are library stacks at the downtown library,
    // a short walk north from Kelley Square; the library itself is not
    // a modeled area, so the trigger sits on the square's north-east
    // side to make that walk legible. The pork house sits 8.06 away,
    // the west gate to Canal 9.49 away, the east gate to Southbridge
    // Street 4.24 away, and the north gate to Worcester Common 6.51
    // away, so no landmark, plaque, or gate conflict exists. After the
    // Archivist is beaten the record is closed.
    if(world.area==AreaId::KelleySquare && world.nearLibraryStacks(i) && !bossProgress.bosses[static_cast<std::size_t>(BossId::ArchivistChick)].defeated) {
     if(startRegionalFight(BossId::ArchivistChick,presence)) {
      world.requireRelease(); return;
     }
    }
    // The Broth Broker (Fourteen Seals M10): Square at the trading
    // floor on the Market's south-east side (5,3) challenges the
    // Broker. The trading floor is a trading floor on Shrewsbury
    // Street, a short walk east from the Market; Shrewsbury Street
    // itself is not a modeled area, so the trigger sits on the Market's
    // south-east side to make that walk legible. The counter sits 9.60
    // away, the east gate to Canal 3.16 away, and the west gate to
    // Portland Street 11.40 away, so no landmark, plaque, or gate
    // conflict exists. After the Broker is beaten the chart is still.
    if(world.area==AreaId::ShrewsburyStreet && world.nearTradingFloor(i) && !bossProgress.bosses[static_cast<std::size_t>(BossId::BrothBroker)].defeated) {
     if(startRegionalFight(BossId::BrothBroker,presence)) {
      world.requireRelease(); return;
     }
    }
    // The Lantern Fowl (Fourteen Seals M11): Square at the lantern
    // house on Portland Street's west side (-5,-2) challenges the
    // Fowl. The lantern house is a lantern house at Lincoln Square, a
    // short walk north from Portland Street; Lincoln Square itself is
    // not a modeled area, so the trigger sits on the street's west side
    // to make that walk legible. The ledger office sits 4.00 away,
    // Union Station 10.00 away, the rail platform 10.77 away, the
    // Salisbury Mansion marker 7.00 away, and the west gate to
    // Worcester Common 2.50 away, so the Fowl GUARDS the west gate
    // jointly with the Census Hen (see kGateGuards): the gate opens only
    // once both are beaten. After the Fowl is beaten the lantern is dark.
    if(world.area==AreaId::PortlandStreet && world.nearLanternHouse(i) && !bossProgress.bosses[static_cast<std::size_t>(BossId::LanternFowl)].defeated) {
     if(startRegionalFight(BossId::LanternFowl,presence)) {
      world.requireRelease(); return;
     }
    }
    // Technocopia (Day 3 G4): the makerspace at 44 Portland Street is
    // advertised in worldText and routed by the map, but no production
    // code called enterTechnocopiaLobby / takeElevator / exitTechnocopia,
    // so the door never opened. The entry trigger is the stoop at the
    // Printers Building glass doorway (2,-9.98); the Salisbury Mansion
    // marker (2,-2) sits 7.98 away, Union Station (5,-2) 8.53, the east
    // gate (6,0) 10.75, so no landmark, plaque, or gate conflict exists
    // and no gate guard is needed. The entry routes before the Union
    // Station examine in code order, but the two radius-2 discs do not
    // overlap; the station stays examinable from its own spot at (5,-2),
    // outside the entry disc. The lobby exit (left, -5,0) and elevator (right, 5,0) are
    // 10 apart, so they never overlap; the floor 6 elevator shares the
    // (5,0) trigger. Entry spawns the party at x = -5, inside the exit
    // trigger, and the elevator spawns at x = 5, inside the elevator
    // trigger; requireRelease() makes the entering press unable to fire
    // the exit or elevator, so a second deliberate press is needed to
    // turn straight around. The pH and ratio mini-games have no interact
    // trigger (their quests advance through dialogue), so no station
    // branch shadows the elevator. Every entry has a working exit: the
    // lobby exits to Portland Street, floor 6 returns by elevator.
    if(world.area==AreaId::PortlandStreet && world.nearTechnocopiaEntrance(i)) {
     if(world.enterTechnocopiaLobby(presence)) {
      progress.changed(); // district changed: autosave trigger, as at a street gate
      ambientText=technocopiaLobbyLine(clock.hour(),bossProgress.susanoDefeated);
      ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
      world.requireRelease(); return;
     }
    }
    if(world.area==AreaId::TechnocopiaLobby && world.nearTechnocopiaExit(i)) {
     if(world.exitTechnocopia(presence)) {
      progress.changed(); // district changed: autosave trigger, as at a street gate
      ambientText="You step back out onto Portland Street.";
      ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
      world.requireRelease(); return;
     }
    }
    if(world.inTechnocopia() && world.nearTechnocopiaElevator(i)) {
     if(world.takeElevator(presence)) {
      progress.changed(); // district changed: autosave trigger, as at a street gate
      ambientText=world.area==AreaId::TechnocopiaResearch?technocopiaFloor6Line(clock.hour(),bossProgress.susanoDefeated):technocopiaLobbyReturnLine(clock.hour(),bossProgress.susanoDefeated);
      ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
      world.requireRelease(); return;
     }
    }
    // Interiors depth 2026-12-09: the lobby bulletin board reads the
    // authored signage rotation (kTechnocopiaSignage had no production
    // reader). One sign per press, transient rotation, no reward.
    if(nearTechnocopiaBulletin(i)) {
     // Text depth 4: a corrupt negative rotation indexed the signage
     // table out of bounds; the rotation wraps into range.
     technocopiaSignIndex=((technocopiaSignIndex%7)+7)%7;
     ambientText=std::string("Bulletin board:\n")+kTechnocopiaSignage[static_cast<std::size_t>(technocopiaSignIndex)];
     technocopiaSignIndex=(technocopiaSignIndex+1)%7;
     ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
     world.requireRelease(); return;
    }
    // Union Station (Historical Worcester M10): Square on Portland
    // Street's east side north examines the 1911 station, one verified
    // fact per press. The Census Hen routes first; the Salisbury
    // Mansion marker sits 3.0 away and the fixed landmarks route before
    // the eggs; the east gate (6,0) sits 2.24 away, so the M2 gate rule
    // guards this branch exactly as the Totality wall and the Common do.
    if(world.area==AreaId::PortlandStreet && world.nearUnionStation(i) && !world.nearGate(i)) {
     releaseReadExamine(unionStation,i);
     unionStation.interact(static_cast<int>(i),world.visits[4],presence);
     ambientText=unionStation.text(presence); ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
     world.requireRelease(); return;
    }
    if(world.area==AreaId::WorcesterCommon && world.nearGlassGarden(i) && !bossProgress.bosses[static_cast<std::size_t>(BossId::Glassbeak)].defeated) {
     if(startRegionalFight(BossId::Glassbeak,presence)) {
      world.requireRelease(); return;
     }
    }
    if(world.area==AreaId::KelleySquare && world.nearPorkHouse(i) && !bossProgress.bosses[static_cast<std::size_t>(BossId::ChashuEmperor)].defeated) {
     if(startRegionalFight(BossId::ChashuEmperor,presence)) {
      world.requireRelease(); return;
     }
    }
    if(world.area==AreaId::Canal && world.nearBrothLab(i) && !bossProgress.bosses[static_cast<std::size_t>(BossId::TonkotsuTitan)].defeated) {
     if(startRegionalFight(BossId::TonkotsuTitan,presence)) {
      world.requireRelease(); return;
     }
    }
    if(world.area==AreaId::WorcesterCommon && world.nearTruffleHouse(i) && !bossProgress.bosses[static_cast<std::size_t>(BossId::TruffleTyrant)].defeated) {
     if(startRegionalFight(BossId::TruffleTyrant,presence)) {
      world.requireRelease(); return;
     }
    }
    // The Susano choice (Susano M11): Square at the convergence circle
    // once the secret gate stands open. The first press offers the
    // choice (the five stages, the crownless bowl, the warning that a
    // wipe restarts at stage 1); a second press within 240 ticks accepts
    // it and the Susano Chicken wakes. Letting the offer lapse turns back
    // with nothing recorded but the discovery. The choice is offered only
    // while the Susano Chicken is unbeaten: victory is the endgame, so
    // there is no rematch. The accept path starts the fight first and
    // consumes the offer only on success, so a failed start leaves the
    // offer standing. The choice routes BEFORE the Convergence: since
    // the R2 decision the ritual can stay runnable after the unlock, so
    // both branches can be live at once, and the open gate wins the
    // press. The ritual stays reachable while the gate is closed and
    // again after Susano is beaten.
    if(world.area==AreaId::WorcesterCommon && world.nearConvergenceCircle(i) && susanoGateOpen(bossProgress,domain) && !bossProgress.susanoDefeated) {
     if(!susanoChoice.active) {
      susanoChoice.offer(static_cast<int>(i));
      bossProgress.susanoDiscovered=true;
      ambientText=susanoChoice.offerText(presence); ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
      world.requireRelease(); return;
     }
     if(hostConfirms(static_cast<int>(i)) && startSusanoFight(presence)) {
      susanoChoice.confirm(static_cast<int>(i));
      bossProgress.susanoChallengeUnlocked=true;
      ambientText=partyView(presence).solo()
       ?"The Susano Chicken wakes in the hidden arena. Five stages stand between you and the crownless bowl."
       :"The Susano Chicken wakes in the hidden arena. Five stages stand between the party and the crownless bowl.";
      ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
      world.requireRelease(); return;
     }
    }
    // The Ramen Convergence (Susano M10): Square at the convergence
    // circle on Worcester Common once all fourteen seals are collected
    // and the Golden Chicken is beaten. Seven bowls, two seals each;
    // the seventh bowl unlocks Limitless Ajitama unless the Domain is
    // already awake (the domain show granted it first), in which case
    // the ritual still completes and grants nothing. One of two Domain
    // unlock call sites in the game. Routes after the Susano choice:
    // when the secret gate stands open the choice wins the press.
    if(world.area==AreaId::WorcesterCommon && world.nearConvergenceCircle(i) && convergence.nearNextSeat(world.walkers,i) && convergenceEarned(bossProgress) && !convergence.complete) {
     // Host authority (Phase F): bowls 1-6 are a shared ritual, but the
     // seventh bowl unlocks the Domain, so when governed only the host
     // slot may offer it. A non-host press is ignored (no consume, no
     // return): the host's own press later in the same tick still lands.
     if(!convergence.nextUnlocks() || hostConfirms(static_cast<int>(i))) {
      convergence.interact(static_cast<int>(i),presence,bossProgress,domain);
      ambientText=convergence.text(presence); ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
      world.requireRelease(); return;
     }
    }
    // The final Golden Chicken rematch (Susano M9): Square at the west
    // side of the Market once all fourteen seals are collected. The
    // rematch stays open after defeat (no defeated check here): the party
    // returns with the Domain after the Convergence to earn the secret
    // gate, and a rematch is always worth another bowl.
    if(world.area==AreaId::Market && world.nearGoldenRematch(i) && !world.nearGate(i) && goldenRematchAvailable(bossProgress)) {
     if(startGoldenRematch(presence)) {
      ambientText="The Golden Chicken has returned to the Market. Fourteen seals, one final rematch. "+ambientText;
      ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
      world.requireRelease(); return;
     }
    }
    // Green Hill Park (Historical Worcester M14): Square at the
    // Market's center-east examines Worcester's largest park, one
    // verified fact per press. The Golden rematch sits 7.28 away
    // and its boss trigger routes first; Mara sits 2.83 away and
    // Okafor 2.24 away, both outside the NPC talk radius, and the
    // fixed landmarks route before NPC talk; the Smiley and
    // Valentines plaques sit outside the egg radius and the fixed
    // landmarks route before the eggs. The east gate sits 4.5 away,
    // well outside the trigger, so no gate conflict exists; the M2
    // gate guard is kept for consistency with the other landmarks.
    // The Green Street doors (market_front.h): Confirm steps the whole party out to the Market
    // front at 160 Green Street; the lit doorway out there walks it back in.
    if(world.area==AreaId::Market && world.nearMarketFrontDoor(i) && !world.nearGate(i)) {
     marketFront.beginAtDoor(); ambientText.clear(); ambientTextTicks=0;
     world.requireRelease(); return;
    }
    if(world.area==AreaId::Market && world.nearGreenHillPark(i) && !world.nearGate(i)) {
     releaseReadExamine(greenHillPark,i);
     greenHillPark.interact(static_cast<int>(i),world.visits[0],presence);
     ambientText=greenHillPark.text(presence); ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
     world.requireRelease(); return;
    }
    if(world.area==AreaId::WorcesterCommon && turtle.nearStatue(world.walkers,i)) {
     releaseReadExamine(turtle,i);
     turtle.interact(static_cast<int>(i),world.visits[3],presence);
     ambientText=turtle.text(presence); ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
     world.requireRelease(); return;
    }
    // Worcester Common (Historical Worcester M9): Square at the City Hall
    // steps examines the Common, one verified fact per press. Boss
    // triggers and the Convergence route first, so a press at the (-5,0)
    // midpoint challenges the Truffle Tyrant; the west gate (-6,0) sits
    // 2.24 from the steps, so the M2 gate rule guards this branch exactly
    // as the Totality wall does.
    if(world.area==AreaId::WorcesterCommon && worcesterCommon.nearCommon(world.walkers,i) && !world.nearGate(i)) {
     releaseReadExamine(worcesterCommon,i);
     worcesterCommon.interact(static_cast<int>(i),world.visits[3],presence);
     ambientText=worcesterCommon.text(presence); ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
     world.requireRelease(); return;
    }
    // Mechanics Hall (Historical Worcester M11): Square on Worcester
    // Common's north-center-east examines the 1857 concert hall, one
    // verified fact per press. The Convergence circle sits 3.0 away and
    // routes before the landmarks; the 1850 convention marker sits 4.0
    // away and the Burnside plaque 3.0 away, so the fixed landmarks
    // route before the eggs; Turtle Boy sits 2.83 away and routes first
    // at the statue. The Common has no north gate and the nearest gate,
    // east (6,0), sits 4.47 away, well outside the trigger, so no
    // gate conflict exists; the M2 gate guard is kept for consistency
    // with the other landmarks.
    if(world.area==AreaId::WorcesterCommon && world.nearMechanicsHall(i) && !world.nearGate(i)) {
     releaseReadExamine(mechanicsHall,i);
     mechanicsHall.interact(static_cast<int>(i),world.visits[3],presence);
     ambientText=mechanicsHall.text(presence); ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
     world.requireRelease(); return;
    }
    // Bancroft Tower (Historical Worcester M13): Square on Worcester
    // Common's west side center examines the 1900 stone memorial tower,
    // one verified fact per press. The truffle house sits 2.24 away
    // and its boss trigger routes first; the Worcester Common examine
    // sits 2.24 away and routes before this branch; the Elm Park marker
    // and the 1850 convention marker sit 2.83 away and the fixed
    // landmarks route before the eggs; Turtle Boy sits 4.0 away and
    // routes first at the statue. The west gate (-6,0) sits 2.0 away,
    // so the gate's radius-1 zone and the tower's radius-2 zone
    // overlap, and the M2 gate rule guards this branch exactly as the
    // Common, the station, and the canal do.
    if(world.area==AreaId::WorcesterCommon && world.nearBancroftTower(i) && !world.nearGate(i)) {
     releaseReadExamine(bancroftTower,i);
     bancroftTower.interact(static_cast<int>(i),world.visits[3],presence);
     ambientText=bancroftTower.text(presence); ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
     world.requireRelease(); return;
    }
    // Miss Ramen (Historical Worcester M3/M4): Square near the diner
    // examines the outside until the exterior sequence is complete; the
    // open door then admits the party to the interior, one beat per
    // press. Once the interior sequence is complete too, Square opens the
    // ordering menu instead of replaying the tour beats (Day 2 task 8).
    // The interior is game fiction (counter, stools, menu, cook);
    // only the car itself is a verified fact. The diner trigger overlaps
    // the west gate (G-008 T3: (-6,-0.5) is inside both radii), so the M2
    // gate rule guards this branch: a player at the gate travels. The
    // exception is the Recovery stay: while stayInAreaReason blocks the
    // crossing, a press in the overlap examines the diner instead of
    // dying between the gate rule and the stay block.
    if(world.area==AreaId::SouthbridgeStreet && missRamen.nearDiner(world.walkers,i) && (!world.nearGate(i) || !stayInAreaReason().empty())) {
     // Living Worcester PR4: Confirm steps inside directly. The
     // five exterior features and interior beats survive as
     // optional inspection ("Look around the diner" at the
     // counter) and as visible geometry; they no longer gate the
     // door. Errand XP timing is unchanged (cooking completion).
     enterMissRamenVisit(static_cast<int>(i),presence);
     world.requireRelease(); return;
    }
    // Totality wall (Art of Worcester M3): Square near the wall examines
    // it, one verified fact per press. LICENSE_PENDING: a reference, not
    // a reproduction; the examine describes facts, never claims a license.
    // A player standing at a gate travels (the NPC rule from M2): the
    // Southbridge north cross-street gate (0,-8.78) sits 6.78 from the wall
    // at (0,-2), outside its radius-2 trigger, so a north-gate press
    // travels without this guard; the guard stays as belt-and-braces.
    if(world.area==AreaId::SouthbridgeStreet && totalityWall.nearWall(world.walkers,i) && !world.nearGate(i)) {
     releaseReadExamine(totalityWall,i);
     totalityWall.interact(static_cast<int>(i),world.visits[7],presence);
     ambientText=totalityWall.text(presence); ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
     world.requireRelease(); return;
    }
    // Hurricane Betty's (Historical Worcester M5): Square near the
    // storefront examines the outside until the exterior sequence is
    // complete; the open door then admits the party to the interior,
    // one beat per press. The interior is game fiction (counter,
    // stools, chalkboard, cook, the one house bowl); only the address
    // and the slogan are verified facts. The house bowl is not ramen.
    // Guarded by the M2 gate rule like the other Southbridge branches:
    // a player at a gate travels instead of examining (L1).
    if(world.area==AreaId::SouthbridgeStreet && bettysExterior.nearBettys(world.walkers,i) && !world.nearGate(i)) {
     if(bettysExterior.sequenceComplete && bettysInterior.sequenceComplete) {
      // Interiors depth 2: after the tour, a press is a return visit,
      // not a replay of the first step inside. Betty's has no ordering
      // menu and no reward by design; the return lines say so plainly
      // and rotate on the persisted interaction count.
      static constexpr const char* kBettyReturnLines[3]={
       "Back at Betty's. One bowl, no noodles, same stool. The cook nods like you never left.",
       "Betty's again. The chalkboard still reads ONE BOWL. Nothing to order, nothing to win, just the room.",
       "Return visit to Betty's. Warm room, low counter, one bowl that is not ramen. That is the whole menu, again."};
      ambientText=kBettyReturnLines[static_cast<std::size_t>(((bettysInterior.totalInteractions%3)+3)%3)];
      bettysInterior.totalInteractions=std::clamp(bettysInterior.totalInteractions+1,0,100000);
      ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
     } else if(bettysExterior.sequenceComplete) {
      releaseReadExamine(bettysInterior,i);
      bettysInterior.interact(static_cast<int>(i),world.visits[7],presence);
      // Tour count parity with Miss Ramen: the beat count and the
      // leaving-restarts rule are stated, not discovered.
      ambientText=bettysInterior.text(presence)+"\nTour beat "+std::to_string(std::clamp(bettysInterior.interactionsThisVisit,0,HurricaneBettysInterior::stepCount()))+" of "+std::to_string(HurricaneBettysInterior::stepCount())+". Stay on Southbridge Street until the #812 is cooked; leaving restarts the count."; ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
     } else if(bettysExterior.nearNextFeature(world.walkers,i,world.visits[7])) {
      releaseReadExamine(bettysExterior,i);
      bettysExterior.interact(static_cast<int>(i),world.visits[7],presence);
      ambientText=bettysExterior.text(presence); ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
     } else {
      // Physical inspection: a press away from the next feature
      // consumes nothing and points at the feature instead.
      ambientText=std::string("Hurricane Betty's: walk to ")+HurricaneBettysExterior::featureWhere(bettysExterior.nextStepForVisit(world.visits[7]))+" and press Confirm to inspect it.";
      ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
     }
     world.requireRelease(); return;
    }
    // Blackstone Canal (Historical Worcester M12): Square at the
    // Harding Street trace examines the buried canal, one verified fact
    // per press. The Tonkotsu Titan's broth lab sits 4.0 away and
    // its boss trigger routes first, so a press at the (-5,0) midpoint
    // challenges the Titan; the canal marker sits 6.4 away and the
    // fixed landmarks route before the eggs; Priya stands 5.0 away,
    // Dev 2.83 away, and the landmarks route before NPC talk. The
    // west gate (-6,0) sits 2.24 away, inside the trigger's reach
    // for a player standing at the gate, so the M2 gate rule guards
    // this branch exactly as Union Station does.
    if(world.area==AreaId::Canal && world.nearBlackstoneCanal(i) && !world.nearGate(i)) {
     releaseReadExamine(blackstoneCanal,i);
     blackstoneCanal.interact(static_cast<int>(i),world.visits[1],presence);
     ambientText=blackstoneCanal.text(presence); ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
     world.requireRelease(); return;
    }
    // American Antiquarian Society (Historical Worcester M14):
    // Square at Norwich Street's north-center examines the 1812
    // learned society, one verified fact per press. Norwich Street
    // holds no other landmark, no Easter egg, no boss trigger, and
    // no fixed NPC, so nothing overlaps the trigger; the east gate
    // sits 6.32 away, so no gate conflict exists. The Broth Walkers
    // spawn here, but the fixed landmarks route before them. The M2
    // gate guard is kept for consistency with the other landmarks.
    if(world.area==AreaId::NorwichStreet && world.nearAntiquarianSociety(i) && !world.nearGate(i)) {
     releaseReadExamine(antiquarianSociety,i);
     antiquarianSociety.interact(static_cast<int>(i),world.visits[8],presence);
     ambientText=antiquarianSociety.text(presence); ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
     world.requireRelease(); return;
    }
    // Historical Easter eggs (Historical Worcester M7): Square near a
    // plaque reads it, one verified fact per plaque. Discovery persists
    // (RTHISTEGG 1); a reread says so. Boss triggers and the fixed
    // landmarks stay first; the eggs route before NPC talk, the Stuggle
    // Brother, and the Broth Walkers, so a wandering Stuggle Brother or
    // a shuffling walker never steals the plaque press.
    {
     const int egg=easterEggs.nearestEgg(world.walkers[i].x,world.walkers[i].z,world.area);
     if(egg>=0) {
      releaseReadExamine(easterEggs,i);
      easterEggs.interact(static_cast<int>(i),egg,presence);
      ambientText=easterEggs.text(presence);
      if(!easterEggs.lastWasReread) ambientText+="\n"+plaqueFieldGuideCountLine();
      ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
      world.requireRelease(); return;
     }
    }
    // Feel Alive A10: chats open on Confirm here, after every fight,
    // door, landmark, and plaque branch and before NPC talk. The chat
    // discs are small (1.2, the couple 1.5) and the NPC talk radius is
    // 2.0, so routing chats first preserves both: the chat wins inside
    // its disc, the NPC wins in the ring around it. (Mara stands 0.4
    // from the cook spot; routing NPCs first would make the cook chat
    // unreachable by controller during her hours.) The gate guard
    // matches the NPC branches: a player standing at a gate travels.
    // Dodge and Collect never open a chat anymore (the old hijack).
    // NPC selection (Batch 2): the chat branch fires only when the
    // resolved pick is this chat. A cycled pick skips the chat and
    // falls through to the picked branch below.
    {
     const int chatId=chatBranchId(i);
     if(chatId>=0 && resolvedKind==TalkCandidateKind::Chat && resolvedId==chatId && chats.open(chatId,static_cast<int>(i))) { applyChatMemory(); world.requireRelease(); return; }
    }
    // Southbridge Street locals (Historical Worcester M6): Square near
    // a present local talks to them. Landmarks are checked first, so a
    // player standing by the diner, the wall, or Betty's still examines
    // the landmark; the locals stand clear of those triggers.
    // NPC selection (Batch 2): the branch talks to the resolved pick
    // instead of the nearest local; uncycled, the pick IS the
    // nearest local (same ordering, same tie-break), so the branch
    // behaves exactly as before.
    if(world.area==AreaId::SouthbridgeStreet && resolvedKind==TalkCandidateKind::Southbridge && resolvedId>=0 && resolvedId<kSouthbridgeNpcCount) {
     const auto nearSb=static_cast<SouthbridgeNpcId>(resolvedId);
     if(!world.nearGate(i)) {
      recordSouthbridgeTalkMemory(nearSb,static_cast<int>(i));
      // During Recovery, June still talks as herself. The errand is
      // one encouragement after her line, not a replacement.
      std::string juneNudge;
      if(nearSb==SouthbridgeNpcId::JuneCook && recoveryObjectiveActive()) {
       if(missInterior.sequenceComplete) juneNudge="\"Errand's done. Order when you're ready.\"";
       else juneNudge="\"Step inside when you want the #812. We'll cook it together.\"";
      }
      // Historical NPCs (M16): the local's rotating line, then one
      // history remark when they know something about this street.
      std::string talkText=std::string(southbridgeNpcDef(nearSb).name)+": "+southbridgeNpcs.talk(nearSb);
      if(const char* remark=historicalNpcs.remarkFor(nearSb,historicalMap)) { talkText+="\n"; talkText+=remark; }
      else talkText=withWorcesterRemark(talkText,world.area);
      ambientText=withAjitamaLore(withNpcConditionCoda(talkText,NpcCodaKind::Southbridge,static_cast<int>(nearSb),npcCondition()),AjitamaSpeakerKind::Southbridge,static_cast<int>(nearSb)); appendQuestNudge(ambientText,juneNudge); markNpcDialogue(ambientText); ambientTextTicks=ajitamaLoreDwellTicks(ambientText,longerPrompts);
      world.requireRelease(); return;
     }
    }
    // Broth Walkers (Dead City filming-location encounter): Square near
    // a shuffling walker starts the interaction. Boss triggers stay
    // first; the walker never interrupts a fight.
    // NPC selection (Batch 2): the walker fires only when it is the
    // resolved pick; a cycled pick skips it like the other branches.
    if(brothWalkers.nearWalker(world.walkers,i) && resolvedKind==TalkCandidateKind::BrothWalker) {
     brothWalkers.interact(static_cast<int>(i),presence);
     ambientText=brothWalkers.text(presence); markNpcDialogue(ambientText); ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
     world.requireRelease(); return;
    }
    // NPC selection (Batch 2): roster talk addresses the resolved
    // pick instead of the nearest NPC; uncycled, the pick IS the
    // nearest NPC, so the branch behaves exactly as before.
    if(resolvedKind==TalkCandidateKind::Roster && resolvedId>=0 && resolvedId<kNpcCount) {
     const NpcId near=static_cast<NpcId>(resolvedId);
     if(!world.nearGate(i)) { // a player standing at a gate travels; the gate is not a chat spot (Silas stands 1.5 from Market's east gate and used to eat every travel press from 10:00 to 16:00, stranding the party)
     recordNpcTalkMemory(near,static_cast<int>(i));
     const auto subject=memorySubjectForNpc(near);
     const auto line=memoryDialogue(npcMemory,subject,memorySnapshot());
     const auto& def=npcDef(near); std::string displayName=def.name; if(def.title!=nullptr && *def.title) { displayName+=" ("; displayName+=def.title; displayName+=")"; }
     if(line.line!=nullptr) { ambientText=withAjitamaLore(displayName+": "+line.line,AjitamaSpeakerKind::Roster,static_cast<int>(near)); markNpcDialogue(ambientText); ambientTextTicks=ajitamaLoreDwellTicks(ambientText,longerPrompts); acknowledgeMemoryLine(subject,line); world.requireRelease(); return; }
     // Quest encouragement rides after the person's own line.
     // Memory above stays the whole talk. A discovered quest at
     // its nudge stage, and Geno's Recovery errand, append one
     // line; neither replaces the rotating conversation, and
     // rotation is consumed so the person still has something new
     // to say next time.
     std::string questNudge;
     const QuestDerivationInputs questIn{quests,story,hospital,fortune,winter,world};
     if(const char* overrideLine=questDialogueOverrideForNpc(near,questIn)) questNudge=overrideLine;
     if(near==NpcId::Geno && recoveryObjectiveActive()) {
      if(missInterior.sequenceComplete) questNudge="\"The errand is done. Eat, strengthen your bowl, and challenge the chicken again when you want to.\"";
      else { const auto genoDir=firstGateDirection(AreaId::SouthbridgeStreet,false); questNudge="\"When you want the errand: "+(genoDir.empty()?std::string("head to Southbridge Street"):genoDir+" toward Southbridge Street")+", and cook the #812 at Miss Ramen.\""; }
     }
     // Named NPC depth: the familiarity-5 recognition talk is
     // authored and one-shot, so the TPU line never replaces it
     // (same guard as the walk-up liberation line).
     const bool recognitionTalk=npcs.recognitionDue(near);
     const std::string baseLine=npcs.talk(near);
     const char* tpuLine=recognitionTalk?nullptr:npcTpu.consumeDialogueLine(npcBrainSlotForRoster(near),areaLiberatedForBrain(world.area),npcTpu.lastPollMs,static_cast<int>(partyView(presence).total()));
     const std::string rosterLine=withNpcConditionCoda(displayName+": "+(tpuLine!=nullptr?std::string(tpuLine):baseLine),NpcCodaKind::Roster,static_cast<int>(near),npcCondition());
     ambientText=withAjitamaLore(recognitionTalk?rosterLine:withWorcesterRemark(rosterLine,world.area),AjitamaSpeakerKind::Roster,static_cast<int>(near)); appendQuestNudge(ambientText,questNudge); markNpcDialogue(ambientText); ambientTextTicks=ajitamaLoreDwellTicks(ambientText,longerPrompts);
     world.requireRelease(); return;
     }
    }
    // Crazy NPC monologue (Boss 2026-12-14): Confirm at Professor
    // Anselm Crowe's Canal spot starts his verbatim rant, page by
    // page; each further Confirm advances, the press past the last
    // page ends it, and talking again restarts it. Player-initiated
    // and repeatable, never forced, no save state. Routes after
    // roster talk and before walk-ups; his spot overlaps no other
    // trigger, so the press is unambiguous.
    if(!world.nearGate(i) && nearCrazyNpc(world.area,world.walkers[i].x,world.walkers[i].z)) {
     if(crazyNpc.advance(static_cast<int>(i))<0) {
      ambientText.clear(); ambientTextTicks=0; voice.stop();
     } else {
      ambientText=crazyNpc.bannerText();
      markNpcDialogue(crazyNpc.speechText());
      ambientTextTicks=ajitamaLoreDwellTicks(crazyNpc.pageText(),longerPrompts);
     }
     world.requireRelease(); return;
    }
    // Egg preacher monologue (Boss 2026-12-17): Confirm at Brother
    // Amos Tally's Kelley Square spot starts his verbatim sermon,
    // page by page; each further Confirm advances, the press past
    // the last page ends it, and talking again restarts it. He is
    // only present after the opening four-egg order has resolved.
    // Player-initiated and repeatable, never forced, no save state.
    // Routes after roster talk and Crowe, before walk-ups.
    if(eggPreacherPresent() && !world.nearGate(i) && nearEggPreacher(world.area,world.walkers[i].x,world.walkers[i].z)) {
     if(eggPreacher.advance(static_cast<int>(i))<0) {
      ambientText.clear(); ambientTextTicks=0; voice.stop();
     } else {
      ambientText=eggPreacher.bannerText();
      markNpcDialogue(eggPreacher.speechText());
      ambientTextTicks=ajitamaLoreDwellTicks(eggPreacher.pageText(),longerPrompts);
     }
     world.requireRelease(); return;
    }
    // False flag monologue (Boss 2026-12-17): Confirm at Silas
    // Vane's Elm Park spot starts his verbatim accusation, page by
    // page; each further Confirm advances, the press past the last
    // page ends it, and talking again restarts it. He is only
    // present after the opening four-egg order has resolved.
    // Player-initiated and repeatable, never forced, no save state.
    // Routes after roster talk, Crowe, and Amos, before walk-ups.
    if(falseFlagPresent() && !world.nearGate(i) && nearFalseFlag(world.area,world.walkers[i].x,world.walkers[i].z)) {
     if(falseFlag.advance(static_cast<int>(i))<0) {
      ambientText.clear(); ambientTextTicks=0; voice.stop();
     } else {
      ambientText=falseFlag.bannerText();
      markNpcDialogue(falseFlag.speechText());
      ambientTextTicks=ajitamaLoreDwellTicks(falseFlag.pageText(),longerPrompts);
     }
     world.requireRelease(); return;
    }
    // Visionary monologue (Boss 2026-12-17): Confirm at Vera
    // Lumen's Worcester Common spot starts her verbatim praise,
    // page by page; each further Confirm advances, the press past
    // the last page ends it, and talking again restarts it. She is
    // only present after the opening four-egg order has resolved.
    // Player-initiated and repeatable, never forced, no save state.
    // Routes after roster talk, Crowe, Amos, and Silas, before
    // walk-ups.
    if(visionaryPresent() && !world.nearGate(i) && nearVisionary(world.area,world.walkers[i].x,world.walkers[i].z)) {
     if(visionary.advance(static_cast<int>(i))<0) {
      ambientText.clear(); ambientTextTicks=0; voice.stop();
     } else {
      ambientText=visionary.bannerText();
      markNpcDialogue(visionary.speechText());
      ambientTextTicks=ajitamaLoreDwellTicks(visionary.pageText(),longerPrompts);
     }
     world.requireRelease(); return;
    }
    // Four chickens monologue (Boss 2026-12-17): Confirm at Marty
    // Vale's Norwich Street spot starts his verbatim celebration,
    // page by page; each further Confirm advances, the press past
    // the last page ends it, and talking again restarts it. He is
    // only present after at least four chickens are defeated
    // (sealCount>=4). Player-initiated and repeatable, never
    // forced, no save state. Routes after roster talk, Crowe,
    // Amos, Silas, and Vera, before walk-ups.
    if(fourChickensPresent() && !world.nearGate(i) && nearFourChickens(world.area,world.walkers[i].x,world.walkers[i].z)) {
     if(fourChickens.advance(static_cast<int>(i))<0) {
      ambientText.clear(); ambientTextTicks=0; voice.stop();
     } else {
      ambientText=fourChickens.bannerText();
      markNpcDialogue(fourChickens.speechText());
      ambientTextTicks=ajitamaLoreDwellTicks(fourChickens.pageText(),longerPrompts);
     }
     world.requireRelease(); return;
    }
    // Four lives monologue (Boss 2026-12-17): Confirm at Odell
    // Fenn's Shrewsbury Street spot starts his verbatim tally,
    // page by page; each further Confirm advances, the press past
    // the last page ends it, and talking again restarts it. He is
    // only present after at least four chickens are defeated
    // (sealCount>=4). Player-initiated and repeatable, never
    // forced, no save state. Routes after roster talk, Crowe,
    // Amos, Silas, Vera, and Marty, before walk-ups.
    if(fourLivesPresent() && !world.nearGate(i) && nearFourLives(world.area,world.walkers[i].x,world.walkers[i].z)) {
     if(fourLives.advance(static_cast<int>(i))<0) {
      ambientText.clear(); ambientTextTicks=0; voice.stop();
     } else {
      ambientText=fourLives.bannerText();
      markNpcDialogue(fourLives.speechText());
      ambientTextTicks=ajitamaLoreDwellTicks(fourLives.pageText(),longerPrompts);
     }
     world.requireRelease(); return;
    }
    // Ajitama or death monologue (Boss 2026-12-17): Confirm at
    // Marisol Vega's Portland Street spot starts her verbatim
    // declaration, page by page; each further Confirm advances,
    // the press past the last page ends it, and talking again
    // restarts it. She is only present after at least four
    // chickens are defeated (sealCount>=4). Player-initiated and
    // repeatable, never forced, no save state. Routes after
    // roster talk, Crowe, Amos, Silas, Vera, Marty, and Odell,
    // before walk-ups.
    if(ajitamaOrDeathPresent() && !world.nearGate(i) && nearAjitamaOrDeath(world.area,world.walkers[i].x,world.walkers[i].z)) {
     if(ajitamaOrDeath.advance(static_cast<int>(i))<0) {
      ambientText.clear(); ambientTextTicks=0; voice.stop();
     } else {
      ambientText=ajitamaOrDeath.bannerText();
      markNpcDialogue(ajitamaOrDeath.speechText());
      ambientTextTicks=ajitamaLoreDwellTicks(ajitamaOrDeath.pageText(),longerPrompts);
     }
     world.requireRelease(); return;
    }
    // Eight chickens monologue (Boss 2026-12-17): Confirm at
    // Walter Pruitt's Canal District spot starts his verbatim
    // reckoning, page by page. Only present after at least eight
    // chickens are defeated (sealCount>=8). Player-initiated and
    // repeatable, never forced, no save state. Routes after
    // Marty, before walk-ups.
    if(eightChickensPresent() && !world.nearGate(i) && nearEightChickens(world.area,world.walkers[i].x,world.walkers[i].z)) {
     if(eightChickens.advance(static_cast<int>(i))<0) {
      ambientText.clear(); ambientTextTicks=0; voice.stop();
     } else {
      ambientText=eightChickens.bannerText();
      markNpcDialogue(eightChickens.speechText());
      ambientTextTicks=ajitamaLoreDwellTicks(eightChickens.pageText(),longerPrompts);
     }
     world.requireRelease(); return;
    }
    // Story-quest NPC bodies (Boss 2026-12-15, mandatory-spine
    // subset): Confirm at a body's Market table shows its
    // state-derived talk line on the transient banner, exactly
    // like roster talk. Read-only by construction
    // (storyNpcBodyTalkText takes the log by const reference):
    // no clock advance, no discovery, no branch choice, no
    // grant; beats, the choice, and the result stay at the
    // counter. Routes after roster talk and before walk-ups,
    // like Anselm Crowe; companions never reach here (the loop
    // skips them above).
    if(!world.nearGate(i) && nearestPantryVendor(world.area,world.walkers[i].x,world.walkers[i].z)<0) {
     const int body=nearestStoryNpcBody(world.area,world.walkers[i].x,world.walkers[i].z);
     if(body>=0) {
      ambientText=storyNpcBodyTalkText(body,quests,story.visits);
      markNpcDialogue(ambientText);
      ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
      world.requireRelease(); return;
     }
    }
    // Feel Alive A11: walk-up speakers. Square near a speaker talks
    // to them: one rotating line per press, "Name: line", 240 ticks,
    // the same transient banner roster talk uses. The branch sits
    // after roster talk (significant NPCs win ties in lens overlaps)
    // and before the Stuggle Brother (the speaker is the more
    // specific interaction for this player's press). No memory, no
    // save record: the rotation is transient and a Continue restarts
    // it at the first line. NPC selection (Batch 2): the branch
    // talks to the resolved pick instead of the nearest speaker;
    // uncycled, the pick IS the nearest speaker. walkupWinsForPlayer
    // no longer guards this branch: it encodes the priority order,
    // which a cycled pick deliberately overrides (it would return
    // false whenever a higher talk branch's condition holds, even
    // though the player picked the speaker). The prompt and the
    // press still agree by construction: single-candidate players
    // read walkupWinsForPlayer through the walk-up prompt, and
    // multi-candidate players read the selection line, which uses
    // this same resolution.
    // Feel Alive D1: in a liberated area the first talk shows the
    // speaker's liberation line once per session, from the same
    // durable state the guide and the engineer line read.
    if(resolvedKind==TalkCandidateKind::Walkup && resolvedId>=0 && resolvedId<kWalkupSpeakerCount && !world.nearGate(i) &&
       !(completeGameMode && (nearAjitamaBooth(world.area,world.walkers[i].x,world.walkers[i].z) ||
                              nearSparringMat(world.area,world.walkers[i].x,world.walkers[i].z)))) {
     // A diegetic stall the player is standing at outranks ambient
     // walk-up talk: Vera's stall overlaps the Ajitama Toss Booth, and
     // her line used to eat every booth press (triage 2026-12-09).
     const int speaker=resolvedId;
     std::array<bool,static_cast<std::size_t>(kBossCount)> defeatedMask{};
     for(int b=0;b<kBossCount;b++) defeatedMask[static_cast<std::size_t>(b)]=bossProgress.bosses[static_cast<std::size_t>(b)].defeated;
     const bool areaLib=walkupAreaLiberated(walkupArea(speaker),defeatedMask,progress.openingVictory,technocopia.ramenExeStage);
     const bool firstLib=areaLib && !walkups.liberatedShown[static_cast<std::size_t>(speaker)];
     const bool recognitionTalk=!firstLib && walkups.recognitionDue(speaker);
     const std::string baseLine=walkups.talk(speaker,areaLib);
     const char* tpuLine=(firstLib||recognitionTalk)?nullptr:npcTpu.consumeDialogueLine(npcBrainSlotForWalkup(speaker),areaLib,npcTpu.lastPollMs,static_cast<int>(partyView(presence).total()));
     ambientText=withAjitamaLore(firstLib?std::string(walkupName(speaker))+": "+baseLine:(recognitionTalk?withNpcConditionCoda(std::string(walkupName(speaker))+": "+(tpuLine!=nullptr?std::string(tpuLine):baseLine),NpcCodaKind::Walkup,speaker,npcCondition()):withWorcesterRemark(withNpcConditionCoda(std::string(walkupName(speaker))+": "+(tpuLine!=nullptr?std::string(tpuLine):baseLine),NpcCodaKind::Walkup,speaker,npcCondition()),world.area)),AjitamaSpeakerKind::Walkup,speaker); markNpcDialogue(ambientText); ambientTextTicks=ajitamaLoreDwellTicks(ambientText,longerPrompts);
     world.requireRelease(); return;
    }
    // The Stuggle Brother starts his walk on The Peanut's door, so he
    // yields an open shop door to the order too (stuggleClaimsPress).
    if(stuggleClaimsPress(i)) {
     StuggleContext sctx; sctx.raining=weather.rainFelt(); sctx.liberatedRestaurants=sealCount(bossProgress); sctx.maxPlayerLevel=maxPlayerLevel(); sctx.susanoDefeated=bossProgress.susanoDefeated; sctx.chickenNearby=false; sctx.kelleyVisits=world.visits[2];
     stuggle.interact(sctx);
     syncStuggleMemory();
     ambientText=stuggle.currentText(); markNpcDialogue(ambientText); ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
     world.requireRelease(); return;
    }
    // LIVING-WORCESTER-2 Phase 2 (D-LW3): Hold Guard (L1) + Confirm at any
    // defeated boss venue launches a House Sparring Rematch; plain Confirm
    // eats at the liberated neighborhood ramen shop.
    if(!world.nearGate(i) && in[i].guard) {
     const BossId rematchId=rematchableBossAt(i);
     if(rematchId!=BossId::Count && enterBossShopVisit(rematchId,static_cast<int>(i),presence)) {
      return; // ordering at the counter starts the sparring rematch
     }
    }
    // District Ramen Shops: order a signature Worcester bowl (heals party + grants XP treat, never locks movement).
    if(!world.nearGate(i)) {
     if(const auto* shop=openShopAt(world.area,world.walkers[i].x,world.walkers[i].z,bossProgress)) {
      const int shopIdx=static_cast<int>(shop-kDistrictRamenShops.data());
      // Interiors depth 2: the result banner states actuals. The heal
      // is the pressing player's real gain (0 at full HP), the XP treat
      // is named when granted and its cooldown named when it is not;
      // the old banner repeated "HP restored" with no numbers either way.
      // Interiors depth 4: track every present player's actual gain;
      // the banner states the party range, not only the presser's.
      int healMin=0,healMax=0; bool healSeen=false;
      for(unsigned p=0;p<12;p++) {
       if((presence&(1u<<p))==0) continue;
       // Interiors depth 6: corrupt health clamps before the heal;
       // INT_MAX health overflowed the addition and stated a
       // negative party gain.
       const int before=std::clamp(arena.players[p].health,0,arena.build[p].maxHealth);
       arena.players[p].health=std::min(arena.build[p].maxHealth,before+shop->healAmount);
       const int actual=arena.players[p].health-before;
       if(!healSeen || actual<healMin) healMin=actual;
       if(!healSeen || actual>healMax) healMax=actual;
       healSeen=true;
      }
      std::string unlockNote;
      int xpGranted=0; int xpCooldownLeft=0;
      if(shopIdx>=0 && shopIdx<kDistrictShopCount) {
       const unsigned bit=1u<<static_cast<unsigned>(shopIdx);
       const bool firstTaste=(districtShopsTastedMask&bit)==0u;
       districtShopsTastedMask|=bit;
       activeShopBuff=shopBuffFor(shopIdx);
       activeShopBuffTicks=kShopBuffDurationTicks;
       if(firstTaste && completeGameMode) {
        unlockNote=applyRegionalShopFirstTaste(shopIdx,districtShopsTastedMask,presence,loadouts,meal);
        if(const std::string goal=masterTasterGoalLine(districtShopsTastedMask); !goal.empty()) unlockNote+="\n"+goal;
        applyBuilds();
        progress.changed();
       }
       if(shopCooldownTicks[static_cast<std::size_t>(shopIdx)]<=0) {
        const int xp=progressionV2Enabled?(firstTaste?kDistrictShopFirstXp:kDistrictShopRepeatXp):shop->bonusXp;
        awardXp(presence,xp,false,firstTaste?"First taste at a district shop":"District shop bowl");
        xpGranted=effectiveXpGrant(xp,false);
        shopCooldownTicks[static_cast<std::size_t>(shopIdx)]=3600; // 1 min cooldown on bonus XP
       } else { auto& cd=shopCooldownTicks[static_cast<std::size_t>(shopIdx)]; cd=std::min(cd,3600); xpCooldownLeft=cd; } // depth 6: corrupt cooldown cannot overflow the banner seconds
      }
      coopEmotes.trigger(static_cast<int>(i),CoopEmoteKind::RamenTime);
      const std::string greeting=chefMilestoneGreeting(districtShopChefLine(shopIdx,clock.hour(),weather.rainFelt()).c_str(),quests.hasAchievement(kAchievementFifthBowl),kaedama.tier,wooBoxes.allFound(),weather.rainFelt());
      ambientText=greeting+" ("+districtShopHealNote(healMin,healMax)+" | "+std::string(shopBuffLabel(activeShopBuff))+" 5 min | "+formatRamenPassport(districtShopsTastedMask)+")";
      if(xpGranted>0) ambientText+=" +"+std::to_string(xpGranted)+" XP.";
      else if(xpCooldownLeft>0) ambientText+=" XP treat on cooldown, again in "+std::to_string((xpCooldownLeft+59)/60)+"s.";
      if(!unlockNote.empty()) ambientText+="\n"+unlockNote;
      markNpcDialogue(greeting);
      ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
      world.requireRelease(); return;
     }
    }
    // LIVING-WORCESTER-2 Phase 5: Wave 2 Elm Park & Shrewsbury Street walk-up residents
    if(!world.nearGate(i)) {
     const int w2=wave2Residents.nearest(world.area,world.walkers[i].x,world.walkers[i].z);
     if(w2>=0) {
      const bool liberated=(world.area==AreaId::ShrewsburyStreet && bossProgress.bosses[static_cast<std::size_t>(BossId::BrothBroker)].defeated) ||
                           (world.area==AreaId::ElmPark && bossProgress.bosses[static_cast<std::size_t>(BossId::BlizzardBroody)].defeated);
      const bool firstLib=liberated && !wave2Residents.liberatedTold[static_cast<std::size_t>(w2)];
      const bool settledTalk=bossProgress.susanoDefeated && !wave2Residents.settledTold[static_cast<std::size_t>(w2)];
      std::string residentLine=wave2Residents.talk(w2,liberated,bossProgress.susanoDefeated);
      if(!firstLib) residentLine=withNpcConditionCoda(residentLine,NpcCodaKind::Wave2,w2,npcCondition());
      if(!firstLib && !settledTalk) residentLine=withWorcesterRemark(residentLine,world.area);
      // Depth pass 4: the settled line IS the lore settled coda for
      // the four lore residents; appending lore on that talk printed
      // the same coda twice under the full war line.
      ambientText=settledTalk?residentLine:withAjitamaLore(residentLine,AjitamaSpeakerKind::Wave2,w2);
      markNpcDialogue(ambientText);
      // Playtest fix 2026-12-12: resident talk uses the lore dwell
      // like the other five lore sites; the generic banner dwell
      // capped at 600 ticks/10 s cut Shell Shock (and its TTS) off
      // mid-sentence.
      ambientTextTicks=ajitamaLoreDwellTicks(ambientText,longerPrompts);
      world.requireRelease(); return;
     }
    }
    // The Ramen That Never Arrived (unclaimed_bowl.h): while the trail
    // is followed, only the next sighting waits in its district; two of
    // them keep hours. Finding one advances the quest 22 marks count.
    if(!world.nearGate(i)) {
     const int bs=nearestBowlSighting(quests,world.area,world.walkers[i].x,world.walkers[i].z);
     if(bs>=0) {
      const auto& d=kBowlSightings[static_cast<std::size_t>(bs)];
      if(!bowlSightingOpen(d,clock.hour())) ambientText=d.closed;
      else { bowlMarkSighting(quests,bs); ambientText=bowlSightingFoundText(quests,bs); progress.changed(); }
      ambientTextTicks=ajitamaLoreDwellTicks(ambientText,longerPrompts);
      world.requireRelease(); return;
     }
    }
    // The Stolen Broth (stolen_broth_case.h): while the case is open,
    // each piece of evidence waits in its district; the cart and the
    // dock keep hours. Taking one records it in the quest 8 marks byte;
    // the lab-bench debrief at the counter reads what is held.
    if(!world.nearGate(i)) {
     const int be=nearestBrothEvidence(quests,world.area,world.walkers[i].x,world.walkers[i].z);
     if(be>=0) {
      const auto& d=kBrothEvidence[static_cast<std::size_t>(be)];
      if(!brothEvidenceOpen(d,clock.hour())) ambientText=d.closed;
      else { brothCaseTake(quests,be); ambientText=brothEvidenceTakenText(quests,be); progress.changed(); }
      ambientTextTicks=ajitamaLoreDwellTicks(ambientText,longerPrompts);
      world.requireRelease(); return;
     }
    }
    // The Recipe of Someone Who Is Gone (recipe_trail.h): while the
    // chef's search is on, a trace of the dish waits in four districts.
    // Finding one records it in the quest 20 marks byte; the counter
    // debrief reads the count. Before the pantry, after the residents.
    if(!world.nearGate(i)) {
     const int rt=nearestRecipeTrace(quests,world.area,world.walkers[i].x,world.walkers[i].z);
     if(rt>=0) {
      recipeMarkTrace(quests,rt);
      ambientText=recipeTraceFoundText(quests,rt);
      ambientTextTicks=ajitamaLoreDwellTicks(ambientText,longerPrompts);
      progress.changed();
      world.requireRelease(); return;
     }
    }
    // The Sunday Hall (sunday_hall.h): Mo's buyers want a piece of old
    // Worcester described by its history; dig through the boxes, bring
    // it back, three a Sunday, and Mo pays in kind. Closed, Mo's board
    // says which day is the next Sunday. Before the pantry.
    if(!world.nearGate(i)) {
     const bool hallOpen=sundayHallOpenNow();
     const int sh=nearestSundayHallSpot(world.area,world.walkers[i].x,world.walkers[i].z,hallOpen);
     if(sh>=0) {
      if(!hallOpen) {
       ambientText=sundayHallClosedText(clock.day,clock.hour());
      } else {
       sundayHall.syncDay(clock.day);
       if(sh<kSundayHallBoxCount) {
        ambientText=sundayHall.digBox(sh);
       } else {
        const int asked=sundayHall.request();
        switch(sundayHall.talkMo()) {
         case SundayHallState::MoResult::Ask:
         case SundayHallState::MoResult::Repeat:
          ambientText=sundayHallAskText(asked,sundayHall.finds); break;
         case SundayHallState::MoResult::Delivered: {
          ambientText=sundayHallDeliveredText(asked);
          if(sundayHall.finds<kSundayHallFinds) { ambientText+="\n"; ambientText+=sundayHallAskText(sundayHall.request(),sundayHall.finds); sundayHall.asked=true; break; }
          sundayHall.paid=true;
          std::string paid;
          for(unsigned p=0;p<12;p++) {
           if((presence&(1u<<p))==0) continue;
           const int ing=sundayHallPayIngredient(loadouts[p]);
           if(ing<0) continue;
           loadouts[p].ownedIngredients|=1u<<static_cast<unsigned>(ing);
           if(!paid.empty()) paid+=", ";
           appendPlayerLabel(paid,p); paid+=": "; paid+=kIngredients[static_cast<std::size_t>(ing)].name;
          }
          ambientText+="\nMO: Three for three. My buyers pay me, I pay you, in kind.";
          if(!paid.empty()) { ambientText+=" ("; ambientText+=paid; ambientText+=")"; applyBuilds(); progress.changed(); }
          else ambientText+=" You've got every noodle and broth I could trade for, so take this: a fold chart, folds drawn like a map. Don't ask me of what.";
          break;
         }
         case SundayHallState::MoResult::Done:
          ambientText="MO: That's my three buyers. Come back next Sunday, the boxes turn over."; break;
        }
        markNpcDialogue(ambientText);
       }
      }
      ambientTextTicks=ajitamaLoreDwellTicks(ambientText,longerPrompts);
      world.requireRelease(); return;
     }
    }
    // City Pantry (exploration 2026-12-13): a district vendor, open
    // by hour or by rain, hands their noodle or broth to every present
    // player who lacks it; a closed stall's sign says when to return.
    // After the residents (named people win a shared lens), before
    // plaques, WooBoxes and pets.
    if(!world.nearGate(i)) {
     const int pv=nearestPantryVendor(world.area,world.walkers[i].x,world.walkers[i].z);
     if(pv>=0) {
      if(!pantryOpen(pv)) {
       ambientText=kPantryVendors[static_cast<std::size_t>(pv)].closedLine;
      } else {
       const unsigned need=pantryNeedMask(pv,presence,loadouts);
       std::string recipients;
       for(unsigned p=0;p<12;p++) if((need&(1u<<p))!=0) { if(!recipients.empty()) recipients+=", "; appendPlayerLabel(recipients,p); }
       const std::string vendorLine=cityPantry.talk(pv,need,loadouts,recipients);
       ambientText=vendorLine;
       if(need!=0u) { applyBuilds(); progress.changed(); }
       // The Last Noodle (noodle_samples.h): a noodle maker also hands
       // over a field sample for the student, once, while she waits.
       if(const int ns=noodleSampleForVendor(quests,pv); ns>=0) {
        noodleTakeSample(quests,ns);
        ambientText+="\n"+noodleSampleTakenText(quests,ns);
        progress.changed();
       }
       markNpcDialogue(vendorLine);
      }
      ambientTextTicks=ajitamaLoreDwellTicks(ambientText,longerPrompts);
      world.requireRelease(); return;
     }
    }
    // Teddy's Pickup (pickup_court.h): Teddy starts the drill in his
    // hours; while he calls, a press in a painted ring takes the pass
    // (the called ring catches, any other misses). After the pantry.
    if(!world.nearGate(i)) {
     const int pk=nearestPickupSpot(world.area,world.walkers[i].x,world.walkers[i].z,pickup.active);
     if(pk>=0) {
      bool anyRiding=false;
      for(unsigned p=0;p<12;p++) if((presence&(1u<<p))!=0 && world.scooters[p].riding) anyRiding=true;
      if(pk<kPickupSpotCount) {
       if(world.scooters[i].riding) { ambientText="TEDDY: Feet only. Off the scooter."; ambientTextTicks=120; }
       else onPickupEvent(pickup.take(pk),presence);
      } else if(!pickupOpen(clock.hour())) {
       ambientText=kPickupClosedText;
       ambientTextTicks=ajitamaLoreDwellTicks(ambientText,longerPrompts);
      } else if(anyRiding) {
       ambientText="TEDDY: Nobody rolls onto my court. Park the scooters and come back on your feet.";
       ambientTextTicks=ajitamaLoreDwellTicks(ambientText,longerPrompts);
      } else {
       pickup.start(static_cast<unsigned>(clock.day)*1440u+static_cast<unsigned>(clock.minuteOfDay));
       ambientText=std::string(kPickupStartText)+"\n"+pickupCallText(pickup);
       ambientTextTicks=std::max(pickup.ticksLeft,ajitamaLoreDwellTicks(ambientText,longerPrompts));
       markNpcDialogue(kPickupStartText);
      }
      world.requireRelease(); return;
     }
    }
    // The pressure suit (pressure_suit.h): Marguerite's bench (talk,
    // the scraps, the pressure test, taking the suit off and on) and the
    // three scraps lying in the city. After Teddy's court.
    if(!world.nearGate(i)) {
     if(nearMarguerite(world.area,world.walkers[i].x,world.walkers[i].z)) { onGearBenchPress(i,presence); world.requireRelease(); return; }
     const int gs=gearScrapAt(world.area,world.walkers[i].x,world.walkers[i].z);
     if(gs>=0 && !gear.scrapFound(gs)) {
      gear.findScrap(gs);
      ambientText=gearScrapFoundText(gear,gs);
      ambientTextTicks=ajitamaLoreDwellTicks(ambientText,longerPrompts);
      progress.changed();
      world.requireRelease(); return;
     }
    }
    // The Great Chicken Sit-In (chicken_sitin.h): Confirm at the ring
    // opens the brief, or the debrief once the eggs have rolled.
    if(!world.nearGate(i) && sitInRingWaiting() && sitInNearRing(world.area,world.walkers[i].x,world.walkers[i].z)) {
     if(storyQuests.marketDeferredQuest==kSitInQuest) storyQuests.marketDeferredQuest=-1;
     storyQuests.sitIn.begin(sitInSat(quests)?SitInStage::Debrief:SitInStage::Brief);
     world.requireRelease(); return;
    }
    // The Alleyway Chairman (alley_chairman.h): Confirm at the regulars'
    // crate opens the brief, or the debrief once the approach is over.
    if(!world.nearGate(i) && chairmanCrateWaiting() && chairmanNearCrate(world.area,world.walkers[i].x,world.walkers[i].z)) {
     if(storyQuests.marketDeferredQuest==kChairmanQuest) storyQuests.marketDeferredQuest=-1;
     storyQuests.chairman.begin(chairmanTried(quests)?ChairmanStage::Debrief:ChairmanStage::Brief);
     world.requireRelease(); return;
    }
    // LIVING-WORCESTER-2 Phase 4: Wave 3 verified Worcester plaques & painted WooBoxes
    // (low priority: after gates, bosses, NPCs, and district ramen shops; before Street Pets).
    if(!world.nearGate(i)) {
     const int p3=wave3Lore.nearestPlaque(world.area,world.walkers[i].x,world.walkers[i].z);
     if(p3>=0) {
      const bool newPlaque=(wave3Lore.foundMask&(1u<<static_cast<unsigned>(p3)))==0;
      ambientText=wave3Lore.examine(p3,partyView(presence));
      if(newPlaque) ambientText+="\n"+plaqueFieldGuideCountLine();
      ambientTextTicks=bannerDwellTicks(ambientText,300,longerPrompts);
      progress.changed();
      world.requireRelease(); return;
     }
     const int wb=wooBoxes.nearestWooBox(world.area,world.walkers[i].x,world.walkers[i].z);
     if(wb>=0) {
      bool newlyFound=false;
      ambientText=wooBoxes.inspect(wb,newlyFound);
      if(newlyFound) {
       if(progressionV2Enabled) { awardXp(presence,50,false,"Woo Box found"); ambientText+=" (+"+std::to_string(effectiveXpGrant(50,false))+" XP each)"; }
       if(completeGameMode) {
        int found=0;
        for(int b=0;b<10;b++) if((wooBoxes.foundMask&(1u<<static_cast<unsigned>(b)))!=0u) ++found;
        const std::string ms=applyWooBoxMilestoneReward(found,presence,loadouts,meal);
        if(!ms.empty()) { applyBuilds(); ambientText+="\n"+ms; }
        else if(const std::string nx=wooBoxNextRewardLine(found); !nx.empty()) ambientText+="\n"+nx;
       }
       progress.changed();
      }
      // Text depth 4: dwell after the XP/milestone appends, not before.
      markNpcDialogue(ambientText);
      ambientTextTicks=bannerDwellTicks(ambientText,300,longerPrompts);
      world.requireRelease(); return;
     }
     // Lived-in Worcester markers (worcester_markers.h): a picture or a
     // quiet place on the district edge. Reading gives nothing and
     // saves nothing; a quiet place is only a place to stop.
     const int wm=nearestWorcesterMarker(world.area,world.walkers[i].x,world.walkers[i].z);
     if(wm>=0) {
      ambientText=worcesterMarkerText(wm);
      ambientTextTicks=ajitamaLoreDwellTicks(ambientText,longerPrompts);
      world.requireRelease(); return;
     }
    }
    // Complete-Game Phase 4: Diegetic Ajitama Toss Booth & Practice Rooster Sparring Mat
    if(completeGameMode && !world.nearGate(i)) {
     if(nearAjitamaBooth(world.area,world.walkers[i].x,world.walkers[i].z)) {
      arena=Arena(false);
      arena.setPresence(presence&4095u);
      for(unsigned p=0;p<12;p++) if((presence&(1u<<p))!=0) arena.players[p].inventory=12;
      targetChallenge.start();
      ambientText="AJITAMA TOSS CHALLENGE! Hit the moving target, Golden 3X rings pay triple points!";
      ambientTextTicks=bannerDwellTicks(ambientText,180,longerPrompts);
      world.requireRelease(); return;
     }
     if(nearSparringMat(world.area,world.walkers[i].x,world.walkers[i].z)) {
      arena=Arena(false);
      arena.targetMoves=true;
      arena.setPresence(presence&4095u);
      for(unsigned p=0;p<12;p++) if((presence&(1u<<p))!=0) arena.players[p].inventory=8;
      tutorialBoss.start();
      ambientText=PracticeRoosterTutorial::introLine();
      ambientTextTicks=bannerDwellTicks(ambientText,240,longerPrompts);
      world.requireRelease(); return;
     }
    }
    // Street Pets (LOWEST priority — never steals a gate, boss, shop, landmark, or NPC press):
    // plays a 1.5s non-blocking petting animation (tail wag / purr / rising hearts) and restores +5 HP.
    if(!world.nearGate(i)) {
     const int petIdx=streetPets.nearestPet(world.walkers[i].x,world.walkers[i].z);
     if(petIdx>=0) {
      const auto& nearPet=streetPets.pets[static_cast<std::size_t>(petIdx)];
      if(nearPet.petCooldown>0) {
       // Cooldown is real: no repeat heal, and the refusal says why.
       ambientText=std::string("Give ")+(nearPet.name!=nullptr&&*nearPet.name?nearPet.name:"your friend")+" some space before petting again.";
       ambientTextTicks=bannerDwellTicks(ambientText,120,longerPrompts);
       world.requireRelease(); return;
      }
      ambientText=streetPets.pet(petIdx,static_cast<int>(i),weather.rainFelt(),progress.defeats>0,clock.hour(),bossProgress.susanoDefeated);
      // A refused petting (corrupt identity) grants no heal: the
      // empty line used to heal anyway and print a bare "(+5 HP)".
      if(ambientText.empty()) ambientText="Your friend is not up for petting right now.";
      else {
       const int healed=std::min(5,std::max(0,arena.build[i].maxHealth-arena.players[i].health));
       arena.players[i].health+=healed;
       if(healed>0) ambientText+=" (+"+std::to_string(healed)+" HP)";
      }
      ambientTextTicks=bannerDwellTicks(ambientText,180,longerPrompts);
      world.requireRelease(); return;
     }
    }
   }
   // C9-1 safe return: Collect (Square) while exploring outside the
   // Market returns the party to the Market; in the Market it opens
   // the counter, as before. A retreat consumes the frame like a
   // handled interaction, so the arrival tick does not also walk or
   // travel. A refused retreat consumes nothing: walking continues.
   // The release guard is cleared on the first tick no Collect is
   // held, so a fresh press after a retreat opens the counter.
   bool collectDown=false; for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel && in[i].collect) collectDown=true;
   if(!collectDown) retreatNeedsCollectRelease=false;
   bool counter=false,retreat=false;
   // Co-op depth 5: a joiner/reconnector still holding Collect from
   // before they arrived does not retreat the party or open the
   // counter; their press counts after a release.
   for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel && in[i].collect && !collectJoinHeld[i]) { if(world.area==AreaId::Market) counter=true; else retreat=true; }
   bool consumed=false;
   if(counter && !retreatNeedsCollectRelease) { if(stormRun.active) endStormRun(); if(eggMarch.active) finishEggMarch(-1); if(sitIn.active) leaveSitIn(); if(chairman.active) leaveChairman(); if(rainSurvey.active) leaveRainSurvey(); if(debateFloor.active) leaveDebateFloor(); if(medicinalTrial.active) leaveMedicinalTrial(); if(listening.active) leaveListening(); if(unfinishedTable.active) leaveUnfinishedTable(); if(tastingRun.active) leaveTastingRun(); if(fourthChair.active) leaveFourthChair(); if(pressurePanel.active) leavePressurePanel(); openCounter(&in,presence); consumed=true; }
   else if(retreat) consumed=retreatToMarket(presence);
   if(!consumed) {
    // Day 3 G5: street-gate travel is the only area change world.step()
    // can make — the Technocopia entries run in the routing loop above
    // and return before this line, each with its own ambient line — so an
    // area change across this call is exactly one travel. Announce it.
    // Gate boss interaction: pressing Confirm while standing at a street
    // gate either challenges the living gate guard through the same
    // two-press deliberate challenge as a boss trigger (instead of
    // leaving the player stuck at a locked barrier) OR occasionally
    // offers a regional boss ambush on an open gate (D-4: always
    // decline-able via Dodge/Circle; disabled solo until Seal 3 is
    // earned). Fire never offers, arms, or starts a boss fight, and
    // companion slots never confirm a gate.
    bool gateBossStarted=false;
    if(pendingGateAmbush.has_value()) {
     bool anyoneAtAmbushGate=false;
     for(unsigned i=0;i<12;i++) {
      if((presence&(1u<<i))==0 || !in[i].connected || in[i].cancel || companions.isCompanion(static_cast<int>(i))) { ambushDeclineDodgeHeld[i]=false; continue; }
      const bool dodgeDown=in[i].dodge;
      const bool dodgeEdge=dodgeDown && !ambushDeclineDodgeHeld[i];
      ambushDeclineDodgeHeld[i]=dodgeDown;
      if(world.area==pendingGateAmbushArea && world.gateSide(i)==pendingGateAmbushSide) {
       anyoneAtAmbushGate=true;
       if(dodgeEdge) {
        pendingGateAmbush.reset();
        lastGateAmbushAt=gateInteractions;
        ambientText="You slip past the ambush and keep moving.";
        ambientTextTicks=bannerDwellTicks(ambientText,180,longerPrompts);
        const auto areaBefore=world.area;
        if(world.travel(i,presence,profiler)) finishDistrictCrossing(areaBefore,presence);
        world.requireRelease();
        gateBossStarted=true;
        break;
       }
      }
     }
     if(!gateBossStarted && (!anyoneAtAmbushGate || world.area!=pendingGateAmbushArea)) pendingGateAmbush.reset();
    } else {
     for(unsigned i=0;i<12;i++) ambushDeclineDodgeHeld[i]=((presence&(1u<<i))!=0 && in[i].connected && in[i].dodge);
    }
    if(!gateBossStarted && world.gateCooldown==0 && stayInAreaReason().empty()) {
     for(unsigned i=0;i<12;i++) {
      if((presence&(1u<<i))==0 || !in[i].connected || in[i].cancel) continue;
      if(companions.isCompanion(static_cast<int>(i))) continue; // companions never challenge a gate
      const bool down=in[i].interact;
      const bool edge=down && !world.confirmHeld[i];
      if(!edge) continue;
      const int side=world.gateSide(i);
      if(side==0) continue;
      const auto dest=world.gateDestination(i);
      const auto guard=streetGateGuard(world.area,side);
      if(guard!=BossId::Count) {
       // The guard points at its shop; Confirm steps inside it.
       // Ordering at the counter starts the fight, walking out
       // leaves the gate still guarded. C2: an undiscovered guard's
       // shop stays unnamed in the banner.
       pendingGateAmbush.reset();
       if(enterBossShopVisit(guard,static_cast<int>(i),presence)) {
        const bool known=bossProgress.bosses[static_cast<std::size_t>(guard)].discovered;
        shopVisitBannerPrefix="The "+bossShortName(guard)+" blocks the "+std::string(gateSideWord(side))+" gate.";
        ambientText=shopVisitBannerPrefix+" Step inside "+(known?bossShopSpec(guard).shopName:"the ramen shop")+". "+ambientText;
        ambientTextTicks=bannerDwellTicks(ambientText,300,longerPrompts);
        gateBossStarted=true;
        break;
       }
      } else if(pendingGateAmbush.has_value() && pendingGateAmbushArea==world.area && pendingGateAmbushSide==side && !pendingBossChallengeFresh) {
       const BossId ambush=*pendingGateAmbush;
       pendingGateAmbush.reset();
       lastGateAmbushAt=gateInteractions;
       if(enterBossShopVisit(ambush,static_cast<int>(i),presence)) {
        shopVisitBannerPrefix=bossProgress.bosses[static_cast<std::size_t>(ambush)].discovered
         ?"Gate ambush! The "+bossShortName(ambush)+" waits inside."
         :"Gate ambush! A ramen shop waits inside.";
        ambientText=shopVisitBannerPrefix+" "+ambientText;
        ambientTextTicks=bannerDwellTicks(ambientText,300,longerPrompts);
        gateBossStarted=true;
        break;
       }
      } else {
       ++gateInteractions;
       const auto ambush=gateAmbushBoss(world.area,side,dest,presence);
       if(ambush!=BossId::Count) {
        pendingGateAmbush=ambush;
        pendingGateAmbushSide=side;
        pendingGateAmbushArea=world.area;
        pendingBossChallengeFresh=true; // the offer renders before any accept can land
        ambientText=(bossProgress.bosses[static_cast<std::size_t>(ambush)].discovered
         ?"Gate ambush! The "+bossShortName(ambush)+" waits inside "+bossShopSpec(ambush).shopName
         :std::string("Gate ambush! A ramen shop waits inside"))
         +" beyond the "+std::string(gateSideWord(side))+" gate. Press Confirm to step inside, or Dodge (Circle) to slip past.";
        ambientTextTicks=bannerDwellTicks(ambientText,300,longerPrompts);
        world.requireRelease();
        gateBossStarted=true;
        break;
       }
      }
     }
    }
    // Gate-less Tier A walk-through: a human walker who pushes
    // through the arch mouth to the seam (the walk bound) crosses
    // into the next district with no Confirm press. Standing in the
    // trigger disc still offers the guard/ambush Confirm above; the
    // seam itself is never a press. Guarded streets and the
    // Southbridge stay-lock remain physical barriers: the guard
    // check here and travel()'s mask refuse, the stay-lock empties
    // this whole block, and both explain themselves in the prompt.
    // Companions never trigger a crossing; the party travel carries
    // every walker (companions, idle, disconnected) together, so a
    // dropped pad cannot strand or split the party at a seam.
    if(!gateBossStarted && world.gateCooldown==0 && stayInAreaReason().empty() && !pendingGateAmbush.has_value() && !world.inTechnocopia()) {
     for(unsigned i=0;i<12;i++) {
      if((presence&(1u<<i))==0 || !in[i].connected || in[i].cancel) continue;
      if(companions.isCompanion(static_cast<int>(i))) continue;
      const int side=world.gateSide(i);
      if(side==0) continue;
      const bool pushing=(side==-1 && in[i].x<-0.25f) || (side==1 && in[i].x>0.25f) || (side==-2 && in[i].z>0.25f) || (side==2 && in[i].z<-0.25f);
      if(!pushing) continue;
      const auto& wp=world.walkers[i];
      const bool atSeam=(side==-1 && wp.x<=-kWalkBoundX+0.15f) || (side==1 && wp.x>=kWalkBoundX-0.15f) || (side==-2 && wp.z>=kWalkBoundZ-0.15f) || (side==2 && wp.z<=-kWalkBoundZ+0.15f);
      if(!atSeam) continue;
      if(streetGateGuard(world.area,side)!=BossId::Count) continue;
      // The gate waits for the players who are already on their way.
      // Someone farther than 8 units is not coming and does not hold
      // the street. Someone inside 3.2 is at the mouth.
      bool coming=false;
      for(unsigned j=0;j<12;j++) {
       if(j==i || (presence&(1u<<j))==0 || !in[j].connected || companions.isCompanion(static_cast<int>(j))) continue;
       const float dx=world.walkers[j].x-wp.x, dz=world.walkers[j].z-wp.z, d=dx*dx+dz*dz;
       if(d>10.24f && d<64.f) coming=true;
      }
      if(coming) {
       if(ambientText.find("The gate is waiting")==std::string::npos && ambientTextTicks<30) {
        ambientText="The gate is waiting for the players still coming. Hold Guard and Dodge to regroup.";
        ambientTextTicks=bannerDwellTicks(ambientText,120,longerPrompts);
       }
       continue;
      }
      const auto areaBefore=world.area;
      if(world.travel(i,presence,profiler)) {
       finishDistrictCrossing(areaBefore,presence);
       world.requireRelease();
       gateBossStarted=true;
       break;
      }
     }
    }
    if(!gateBossStarted) {
     const auto areaBefore=world.area;
     world.step(in,presence,profiler,stayInAreaReason().empty());
     if(world.mountRefusedIndoors) { ambientText="Scooters stay outside. Dodge mounts your scooter outdoors only."; ambientTextTicks=240; }
     else if(world.mountRefusedUnowned) { ambientText="You have no scooter to mount."; ambientTextTicks=240; }
     if(companions.mask!=0u) companions.stepExplorationFormation(world,presence);
     finishDistrictCrossing(areaBefore,presence);
    }
   }
   stepStormRun(presence);
   stepEggMarch(presence);
   stepPickup(presence);
   stepGearTest();
   stepSitIn(presence);
   stepChairman(in,presence);
   stepRainSurvey(presence);
   stepDebateFloor(presence);
   stepMedicinalTrial(presence);
   stepListening(presence);
   stepUnfinishedTable(presence);
   stepTastingRun(presence);
   stepFourthChair(presence);
   stepPressurePanel(presence);
   if(world.exploring && world.area==AreaId::Canal) { winter.arrive(world.visits[1]); syncHandBuiltQuestMirrors(); } return;
  }
  // The counter anti-mash clock measures frames spent at the counter, not meal.step calls:
  // the cat menu, the customer story, and a pending story branch all consume the frame,
  // and a Leave pressed right after resolving a branch must not be swallowed for lack of meal ticks.
  if(meal.counterOpen) {
   { ProfileSpan npc(profiler,ProfileMetric::Npc); cat.tick(story); }
   if(cat.menuOpen) { cat.stepMenu(in,presence,story,meal); meal.requireRelease(); story.requireRelease(); if(meal.openTicks<100000) ++meal.openTicks; return; }
   if(hospital.watching) {
    const bool changed=hospital.watchBeat(in,presence);
    noteSoloBowl(changed);
    meal.requireRelease(); story.requireRelease();
    if(meal.openTicks<100000) ++meal.openTicks;
    return;
   }
   if(!story.active && !story.ready && hospital.stage!=HospitalStage::Epilogue) {
    bool talkEdge=false;
    for(unsigned i=0;i<12;i++) {
     const bool connected=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
     const bool down=connected && in[i].collect;
     talkEdge=talkEdge || (down && !hospital.talkHeld[i]);
     hospital.talkHeld[i]=down;
    }
    if(talkEdge) {
     hospital.watching=true; hospital.lineTicks=0; hospital.confirmHeld.fill(true);
     noteSoloBowl(false);
     meal.requireRelease(); story.requireRelease();
     if(meal.openTicks<100000) ++meal.openTicks;
     return;
    }
   }
   const int stageBefore=story.stage;
   const bool wasStory=story.active;
   { ProfileSpan npc(profiler,ProfileMetric::Npc); story.step(in,presence); }
   // The Right Ramen is one sitting. Acknowledging a beat closes the page
   // (chats and the winter talks share that machine and stay one page).
   // Here the next beat opens immediately, and the confirm latch is
   // re-armed so the press that advanced this beat cannot skip the next.
   if(wasStory && story.stage>stageBefore && story.stage<kCustomerScenes) {
    story.ready=true; story.active=true; story.selection=0; story.lineTicks=0; story.requireRelease();
   }
   syncHandBuiltQuestMirrors(); // R1 M2: quest 1 follows narrative acknowledgements at the counter.
   if(wasStory || story.active) { meal.requireRelease(); if(meal.openTicks<100000) ++meal.openTicks; return; }
   if(storyPendingQuest(quests,story.visits,StoryTrigger::Counter)!=-1) {
    if(storyPendingQuest(quests,story.visits,StoryTrigger::Counter)==kStormQuest && !storyQuests.storm.open()) storyQuests.storm.plannedSeconds=(planStormRun(world.visited,bossProgress).budgetTicks+59)/60;
    if(storyPendingQuest(quests,story.visits,StoryTrigger::Counter)==kEggQuest && !storyQuests.egg.open()) storyQuests.egg.venueLine=eggVenueLine(planEggVenue(world.visited,bossProgress));
    if(storyStep(storyQuests,in,presence,quests,progress,story.visits,StoryTrigger::Counter,progress.openingVictory,clock.minuteOfDay,storyHostSlot())) { storyChoiceFight(presence); meal.requireRelease(); if(meal.openTicks<100000) ++meal.openTicks; return; }
    // F4: a dodge the branch declined is a fresh edge for the counter.
    // The meal's dodge latch is stale-true from open(): the branch
    // consumed every frame since, so meal.step never observed a release,
    // and the consumed path re-arms the latch each tick. Clear it for
    // the dodging players so the meal step below sees the edge and
    // closes the counter by its own rule (after the 60-tick guard).
    // No dodge down, no change: deferred modals fall through unchanged.
    for(unsigned i=0;i<12;i++) if(in[i].dodge) meal.dodgeHeld[i]=false;
   }
   // Phase 6: the restaurant chain asked for a signature bowl. Open the
   // cooking modal flagged as the competition entry (never a Mabel serve);
   // the bowl's overall is recorded on completion below.
   if(storyQuests.restaurant.openCooking) {
    storyQuests.restaurant.openCooking=false;
    cooking.restaurantEntry=true; cooking.serveOffered=false; cooking.orderHint.clear();
    cooking.openCooking(loadouts,presence,meal.lastActor);
    meal.requireRelease(); if(meal.openTicks<100000) ++meal.openTicks; return;
   }
   // Noodles in the Storm: the brief took the run. The counter closes
   // the way Leave closes it, and the ride starts in the Market.
   if(storyQuests.storm.startRun) { storyQuests.storm.startRun=false; beginStormRun(presence); return; }
   // Fourth Egg Syndrome: the brief took the march. The counter closes
   // the way Leave closes it, and the march starts in the Market.
   if(storyQuests.egg.startMarch) { storyQuests.egg.startMarch=false; beginEggMarch(presence); return; }
   // Phase 8: the Last Bowl competition asked for an entry. Open the
   // cooking modal flagged as the competition entry (never a Mabel serve);
   // the bowl is judged on completion below.
   if(storyQuests.competition.openCooking) {
    storyQuests.competition.openCooking=false;
    cooking.competitionEntry=true; cooking.serveOffered=false; cooking.orderHint.clear();
    cooking.openCooking(loadouts,presence,meal.lastActor);
    meal.requireRelease(); if(meal.openTicks<100000) ++meal.openTicks; return;
   }
   syncKaedamaOffer();
   const auto action=meal.step(in,presence);
   if(action==CounterAction::Leave) { story.close(); progress.requireRelease(); }
   if(action==CounterAction::Kaedama) { if(startKaedamaCycle(presence)) { story.close(); progress.requireRelease(); } }
   if(action==CounterAction::FightAgain) startHungryFight(presence);
   if(action==CounterAction::Talk) { customer.nextRegular=dailyRegularWaitingLine(); customer.openTalk(); }
   if(action==CounterAction::Festival) { refreshFestivalContext(presence); festival.begin(FestivalStage::Hub); meal.requireRelease(); }
   if(action==CounterAction::Rest) restUntilMorning();
   if(action==CounterAction::Cook) {
    // Phase 3: the cooking modal shows the active order and offers to
    // serve the finished bowl. The hint is fixed at open: the Talk
    // action is unreachable while the modal is open.
    // Once Mabel's order is done, the day's counter regular takes the
    // serve: the rotating regulars (counter_regulars.h) were written
    // and tested but no game path ever served them.
    servingRegular=!customer.orderActive() && dailyRegularWaiting();
    cooking.serveOffered=customer.orderActive() || servingRegular;
    cooking.orderHint=servingRegular?counterRegularOrderHint(clock.day):customer.orderHint();
    cooking.serveTo=servingRegular?std::string(dailyCounterRegular(clock.day).name):std::string("Mabel");
    cooking.openCooking(loadouts,presence,meal.lastActor);
   }
   return;
  }
  if(encounterEnded()) for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && in[i].connected && in[i].collect && !in[i].cancel) { openCounter(&in,presence); return; }
  // Feel Alive A28: the post-fight retry is a two-press confirm step
  // (the A2 pause-menu restart pattern), not a first-edge restart.
  // Any player's stray Confirm used to restart the fight for the
  // whole party. The first edge arms (the prompt in progressText
  // changes to "press again to confirm"); a second edge, after
  // release, starts the fight. Any player may confirm: the arm is
  // party-visible, so no ownership and no disconnect strand. Leaving
  // the screen disarms (requireRelease, openCounter, beginExploration).
  if(encounterEnded() && progress.result!=RunResult::Active) {
   for(unsigned i=0;i<12;i++) { bool down=(presence&(1u<<i)) && in[i].connected && !in[i].cancel && in[i].interact; bool edge=down&&!progress.confirmHeld[i]; progress.confirmHeld[i]=down;
    if(edge) { if(!progress.retryArmed) { progress.retryArmed=true; return; } startHungryFight(presence); return; }
   }
  }
  if(progress.result==RunResult::Defeat) return; // Joining cannot silently resume a resolved encounter.
  // Phase-transition cutscenes freeze the Arena until the ending QTE
  // resolves. The def stays set until the outcome is applied, so this
  // catches the finished-but-unconsumed state too
  // (QteSequence::active() is false once the QTE finishes; cinematicDef
  // is the consumption flag). The beats run before the QTE: while the
  // runner is in beats, the QTE has not begun and only beats advance.
  if(cinematicDef!=nullptr && (std::string(cinematicDef->id)=="phoenix_awakening" || std::string(cinematicDef->id)=="poltriumph")) {
   if(transitionCutscene.inBeats()) { stepTransitionBeats(in,presence); return; }
   if(!cinematic.finished) stepCinematic(in,presence);
   if(cinematic.finished) applyPhaseCinematicOutcome(presence);
   return;
  }
  if(cinematicDef==&closeQteDef()) {
   if(!cinematic.finished)stepCinematic(in,presence);
   if(cinematic.finished)applyCloseQteOutcome(in,presence);
   return;
  }
  if(cinematicDef==&blackHoleQteDef()) {
   if(!cinematic.finished)stepCinematic(in,presence);
   if(cinematic.finished)applyBlackHoleQteOutcome(presence);
   return;
  }
  if(startPhaseCinematic(in,presence)) { stepTransitionBeats(in,presence); return; }
  if(startBlackHoleQte(presence)) { stepCinematic(in,presence); return; }
  if(startCloseQte(in,presence)) {stepCinematic(in,presence);return;}
  for(unsigned i=0;i<12;i++) {
   const bool held=(presence&(1u<<i)) && in[i].connected && !in[i].cancel && in[i].guard && in[i].interact;
   if(held && !antidoteHeld[i]) useAntidote(i);
   antidoteHeld[i]=held;arena.soy[i]=progress.combatSoy(i);
  }
  // Co-op depth 4: no human, no fight (Golden arena form). The crew
  // must not finish, or be finished by, the Golden Chicken while
  // every human is gone; the fight holds until a player returns.
  if(presence==0u && !suite.active && bossFightActive()) return;
  // Charge-stack gate (Batch G): the flag reads the live fight
  // predicate, so the opening walk, the counter, QTE/cinematic freezes
  // (early returns above), and the results screen all read false.
  arena.stackEnabled=bossFightActive();
  arena.openingShopLayout=openingArenaLayout();
  arena.chickenPressureEnabled=chickenPressure;
  if(companions.mask!=0u) {
   auto effIn=in;
   companions.synthesizeCombatInputs(effIn,arena,presence,arena.boss.x,arena.boss.z,arena.boss.state,true,true);
   const int hpBefore=arena.targetHealth;
   { ProfileSpan physics(profiler,ProfileMetric::Physics); arena.step(effIn,profiler); }
   companions.stepSelfCure(arena);
   companions.observeBossDamage(arena,hpBefore,arena.targetHealth);
  } else {
   { ProfileSpan physics(profiler,ProfileMetric::Physics); arena.step(in,profiler); }
  }
  afterChickenPressureStep();
  if(arena.boss.ringImpact) camera.shake(20,0.3f); // the transition ring lands: a short camera shake (disabled under reduced motion)
  drainMasteryXp(); // Move the arena's accumulated mastery XP into the Session.
  observeParticipationCredit(); // Grant act credit for revive/cure/guard deltas.
  // Menacing cluck: the countdown ticks only while the boss idles
  // (Flight/Approach/Recovery), never during telegraphs or execution,
  // and never while a cinematic freezes the fight (this branch returns
  // early then). On fire, every connected player carries the sound-only
  // bit for one frame; Java plays one cue and masks it out of haptics.
  if(arena.combat && arena.targetHealth>0 && arena.boss.state!=BossState::Defeated &&
     (arena.boss.state==BossState::Flight || arena.boss.state==BossState::Approach || arena.boss.state==BossState::Recovery)) {
   if(--bossCluckCountdown<=0) {
    bossCluckCountdown=720;
    for(auto& p:arena.players) if(p.connected) p.events|=65536u;
   }
  }
  const bool secondWindHolding=companions.stepSecondWind(arena,presence);
  const bool openingWon=arena.poltriumphDefeated && arena.boss.phase==3 && arena.targetHealth==0;
  if((!secondWindHolding || openingWon) && progress.observe(arena,companions.effectivePresence(presence))) {
   if(progress.kind!=RunKind::Opening && !suite.active) endEncounterHunger(presence); // Market rematch end; the scripted opening and suite fights are excluded
   if(progress.result==RunResult::Victory) {
    companions.noteCallout(CompanionState::CrewCallout::Victory);
    // A campaign Market win completes the opening however the fight
    // started. After a lost opening both retries (results "Cross:
    // retry" and the counter's "Challenge the Golden Chicken again")
    // run startHungryFight, a Rematch, and observe() sets
    // openingVictory only for an Opening run, so the campaign stayed
    // in Recovery forever (human_path_audit, 2026-12-09). The Boss
    // Suite tail is separate and still leaves openingVictory clear.
    if(!progress.openingVictory) { progress.openingVictory=true; progress.changed(); }
    // The first opening victory (victoryCount 0->1) plays the domain
    // show; repeat victories show the normal results screen. The
    // record itself stays victoryCount-only, never defeated.
    const bool firstOpeningWin=bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].victoryCount==0;
    recordOpeningVictory(presence);
    arena.stackEnabled=false; // the fight is over: no stack on the results screen
    if(firstOpeningWin) beginDomainShow();
   }
   else if(progress.result==RunResult::Defeat) {
    arena.boss.orbActive=false; arena.boss.clearVolley(); arena.boss.impact=false; for(auto& egg:arena.eggs) egg.active=false;
    for(int i=0;i<12;i++) arena.cancelActions(i);
    arena.stackEnabled=false; // the fight is over: charges are cancelled and no stack survives
    // The opening defeat sends the player outside (Pixel feedback): no
    // immediate retry at the counter. Chef Geno greets them outside the
    // Market with an errand at another ramen shop (Boss 2026-11-15):
    // fetch bowls from Miss Ramen on Southbridge Street, by the
    // unguarded west route, and bring them back for the party. The
    // retry stays available later, from the Market counter. The
    // greeting covers unfinished opening fights, retries and older
    // imported saves. Geno repeats the guidance on each loss until
    // the chicken is beaten.
    if(!progress.openingVictory) {
     meal.counterOpen=false; story.close(); cat.close(); customer.close();
     world.enter(presence);
     openingDefeatGuidance();
    }
   }
  }
  if(arena.poltriumphDefeated && !meal.fightRewarded) { const int granted=meal.reward(presence); if(!ambientText.empty()) { ambientText+="\n"+(granted>0?"+"+std::to_string(granted)+" Noodle Tickets each.":std::string("Ticket pouch full, no tickets added.")); ambientTextTicks=std::max(ambientTextTicks,bannerDwellTicks(ambientText,240,longerPrompts)); } }
 }
};
}
