#include <cassert>
#include <cmath>
#include <cstdio>
#include <string>
#include "gameplay/arena.h"
#include "gameplay/boss_modifiers.h"
#include "gameplay/coop_actions.h"
#include "gameplay/coop_emotes.h"
#include "gameplay/living_events.h"
#include "gameplay/moves_tutorial.h"
#include "gameplay/session.h"
#include "gameplay/street_pets.h"
#include "gameplay/target_challenge.h"
#include "gameplay/tutorial_boss.h"

using namespace ramen;

static void testMovingTutorialTargetAndPartyAttribution() {
 MovesTutorial tut;
 Arena a(false);
 tut.begin(0x3u, a); // P1 and P2 present
 assert(a.targetMoves);
 const float x0 = a.targetX;
 std::array<Input, 12> in{};
 in[0].connected = true; in[1].connected = true;
 for (int t = 0; t < 25; ++t) a.step(in);
 assert(std::abs(a.targetX - x0) > 0.1f);
 // Lock-on follows moving target
 assert(std::abs(a.fightTargetPosX() - a.targetX) < 1e-4f);

 // P2 hits the moving target directly
 a.eggs[0] = {a.targetX, a.targetZ + 0.4f, 0.f, -15.f, 0.f, 1, true, 15, 0.9f, 0.5f, true, false};
 a.step(in);
 assert(a.lastTargetHitPlayer == 1);
 assert(a.lastTargetHitTicks == 90);
 assert(a.lastTargetHitCharged);
 assert(a.targetHitCounts[1] == 1);
 const std::string callout = a.targetHitCallout();
 assert(callout.find("P2 HIT THE TARGET!") != std::string::npos);
 assert(callout.find("CHARGED!") != std::string::npos);

 // P1 also hits -> scoreboard lists both
 a.eggs[1] = {a.targetX, a.targetZ + 0.4f, 0.f, -15.f, 0.f, 0, true, 10, 0.9f, 0.5f, false, false};
 a.step(in);
 assert(a.lastTargetHitPlayer == 0);
 const std::string sb = a.targetHitCallout();
 assert(sb.find("P1=1") != std::string::npos);
 assert(sb.find("P2=1") != std::string::npos);

 tut.finish(a);
 assert(!a.targetMoves);
}

static void testPracticeRoosterHitAttribution() {
 PracticeRoosterTutorial tb;
 Arena a(false);
 a.setPresence(0x3u);
 tb.start();
 tb.step = TutorialStep::CollectAndThrow;
 a.eggs[0] = {tb.bossX, tb.bossZ + 0.35f, 0.f, -12.f, 0.f, 1, true, 10, 0.9f, 0.5f, false, false};
 std::array<Input, 12> in{};
 in[0].connected = true; in[1].connected = true;
 tb.tick(in, 0x3u, a);
 assert(tb.lastHitPlayer == 1);
 assert(tb.lastHitTicks == 90);
 assert(tb.hitCounts[1] == 1);
 assert(tb.lastHitCallout() == "P2 HIT THE PRACTICE ROOSTER!");
}

static void testBossStaggerAndBrothFlow() {
 Arena a(true);
 a.combatJuiceEnabled = true;
 a.setPresence(0x3u);
 a.targetHealth = 1000;
 std::array<Input, 12> in{};
 in[0].connected = true; in[1].connected = true;

 // 4 charged hits (+30 each = 120 >= 100) trigger 150-tick stagger
 for (int k = 0; k < 4; ++k) {
  a.eggs[0] = {a.boss.x, a.boss.z + 0.3f, 0.f, -18.f, 0.f, 0, true, 20, 0.9f + a.boss.height, 0.5f, true, false};
  a.step(in);
 }
 assert(a.bossStaggerTicks > 0);
 const int hpBefore = a.targetHealth;
 a.eggs[0] = {a.boss.x, a.boss.z + 0.3f, 0.f, -18.f, 0.f, 0, true, 20, 0.9f + a.boss.height, 0.5f, false, false};
 a.step(in);
 // +30% bonus stagger damage on 20 base -> >= 26
 assert(hpBefore - a.targetHealth >= 26);

 // Broth Flow fills via setups & shares -> 480-tick active flow
 CoopActionState coop;
 coop.triggerSetupOpening(0); // +40
 coop.triggerSetupOpening(1); // +40
 // Revive cover only applies over a downed teammate in reach.
 a.players[1].health = 0;
 a.players[1].x = a.players[0].x;
 a.players[1].z = a.players[0].z;
 assert(coop.applyReviveCover(a, 0x3u, 0)); // +25 => 105 >= 100
 assert(coop.brothFlowActive());
 assert(coop.brothFlowTicks == 480);
}

static void testLivingEventsAndPetRecognition() {
 const auto port = evaluateLivingEvent(AreaId::PortlandStreet, 8 * 60);
 assert(port.active);
 const auto shrews = evaluateLivingEvent(AreaId::ShrewsburyStreet, 19 * 60);
 assert(shrews.active);
 assert(evaluateLivingEvent(AreaId::ElmPark, 12 * 60).active);
 assert(evaluateLivingEvent(AreaId::WorcesterCommon, 12 * 60).active);
 assert(evaluateLivingEvent(AreaId::QuinsigamondLake, 12 * 60).active);

 StreetPets pets;
 pets.rebuildForArea(AreaId::ElmPark, 1);
 const std::string first = pets.pet(0, 0, false);
 assert(!first.empty());
 assert(pets.areaBefriended(AreaId::ElmPark));
 const std::string second = pets.pet(0, 0, false);
 assert(second.find("remembers your last visit") != std::string::npos);
}

static void testTargetChallengeEmotesAndBossModifiers() {
 TargetChallenge ch;
 Arena a(false);
 a.setPresence(0x3u);
 ch.start();
 assert(ch.active);
 // Advance into golden window (ticksElapsed >= 270)
 for (int t = 0; t < 275; ++t) ch.step(a, 0x3u, false);
 assert(ch.goldenWindow);
 a.eggs[0] = {ch.targetX, ch.targetZ + 0.35f, 0.f, -14.f, 0.f, 1, true, 10, 0.9f, 0.5f, true, false};
 ch.step(a, 0x3u, false);
 assert(ch.scores[1] == 6); // 2 (charged) * 3 (golden)
 assert(ch.winnerPlayer() == 1);

 CoopEmotes emotes;
 emotes.trigger(2, CoopEmoteKind::RamenTime);
 assert(emotes.active[2] == CoopEmoteKind::RamenTime);
 assert(std::string(CoopEmotes::label(emotes.active[2])) == "RAMEN TIME!");
 for (int t = 0; t < kCoopEmoteDurationTicks; ++t) emotes.tick();
 assert(emotes.active[2] == CoopEmoteKind::None);

 BossModifier m = BossModifier::Standard;
 m = cycleBossModifier(m);
 assert(m == BossModifier::ExtraSpicy);
 m = cycleBossModifier(m);
 assert(m == BossModifier::DoubleSetup);
 m = cycleBossModifier(m);
 assert(m == BossModifier::SpeedBroth);
 m = cycleBossModifier(m);
 assert(m == BossModifier::Standard);
}

int main() {
 testMovingTutorialTargetAndPartyAttribution();
 testPracticeRoosterHitAttribution();
 testBossStaggerAndBrothFlow();
 testLivingEventsAndPetRecognition();
 testTargetChallengeEmotesAndBossModifiers();
 std::printf("aaa_wave2_contract_tests: ALL PASSED\n");
 return 0;
}
