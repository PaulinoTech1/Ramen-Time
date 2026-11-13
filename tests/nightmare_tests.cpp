// Golden Chicken NIGHTMARE difficulty overhaul: host checks for the new systems.
// Ricochet, explicit transitions with ring hazards, ash hazards, Golden Egg Orbit,
// Scramble, stun immunity, combos, target rotation, 4-player HP scaling, RTARENA 3.
#include "gameplay/arena.h"
#include "gameplay/checkpoint.h"
#include <cstdlib>
#include <iostream>
#include <source_location>
namespace {
long checks = 0;
void check(bool v,const std::source_location where=std::source_location::current()) { ++checks; if(!v) { std::cerr << "nightmare check " << checks << " failed at line " << where.line() << '\n'; std::exit(1); } }
using namespace ramen;
using Inputs = std::array<Input,12>;
Inputs idle() { Inputs in{}; for(auto& i : in) i.connected = true; return in; }
}
int main() {
 // Ricochet: glancing Charge reflects and keeps charging; head-on still stuns.
 { GoldenChicken g; g.enterPoltriumph(); g.x = GoldenChicken::kMaxX-.5f; g.z = 0; g.directionX = .8f; g.directionZ = .6f;
   g.state = BossState::Execute; g.attack = BossAttack::Charge; g.timer = 1000; g.elapsed = 0;
   std::array<CombatantView,12> v{}; v[0] = {0, 2, true};
   for(int t = 0; t < 10; ++t) g.step(v);
   check(g.directionX < 0 && g.state == BossState::Execute && !g.selfStunned && g.rebounds >= 1); // reflected, not stunned
   // Rebound cap: after four reflections the charge ends in Recovery, never loops forever.
   for(int t = 0; t < 500 && g.state == BossState::Execute; ++t) g.step(v);
   check(g.state == BossState::Recovery && g.rebounds == 4);
 }
 { GoldenChicken g; g.enterPoltriumph(); g.x = GoldenChicken::kMaxX-.5f; g.z = 0; g.directionX = .9f; g.directionZ = .4359f;
   g.state = BossState::Execute; g.attack = BossAttack::Charge; g.timer = 60; g.elapsed = 0;
   std::array<CombatantView,12> v{}; v[0] = {0, 2, true};
   for(int t = 0; t < 10 && g.state == BossState::Execute; ++t) g.step(v);
   check(g.state == BossState::Recovery && g.selfStunned && g.timer == 150); // near head-on: classic self-stun
 }
 { // Corner: both components reflect at once and the boss escapes instead of stalling.
   GoldenChicken g; g.enterPoltriumph(); g.x = GoldenChicken::kMaxX-.1f; g.z = 4.4f; g.velX = .2f; g.velZ = .2f;
   g.state = BossState::Execute; g.attack = BossAttack::TerribleGeometry; g.timer = 150; g.elapsed = 0;
   std::array<CombatantView,12> v{}; v[0] = {0, 2, true};
   g.step(v);
   check(g.velX < 0 && g.velZ < 0 && g.rebounds == 1);
   const float cx = g.x, cz = g.z;
   for(int t = 0; t < 5; ++t) g.step(v);
   check(g.x < cx && g.z < cz); // moving away from the corner, not ping-ponging in place
 }
 // Transition fires exactly once: ring only at the end, then it clears.
 { Arena a(true); a.finalPhase = 2; a.setPresence(1); a.targetHealth = 10;
   a.eggs[0] = {0, -1.9f, 0, -12, 0, 0, true, 10};
   auto in = idle();
   a.step(in);
   check(a.boss.state == BossState::Transition && a.boss.phase == 2 && a.targetHealth == 600);
   for(int t = 0; t < 88; ++t) { a.step(in); check(a.boss.state == BossState::Transition && !a.boss.ringImpact); }
   a.step(in); // the 90th tick: the transformation completes and the ring bursts
   check(a.boss.state == BossState::Approach && a.boss.phase == 2 && a.targetHealth == 600 && a.boss.ringImpact);
   a.step(in);
   check(!a.boss.ringImpact); // the ring is a single tick, not a lingering field
 }
 // No duplicate transition: a lingering hit mid-transformation does not restart it.
 { Arena a(true); a.finalPhase = 2; a.setPresence(1); a.targetHealth = 10;
   a.eggs[0] = {0, -1.9f, 0, -12, 0, 0, true, 10};
   auto in = idle();
   a.step(in);
   check(a.boss.state == BossState::Transition);
   for(int t = 0; t < 44; ++t) a.step(in); // timer 89 -> 45
   a.targetHealth = 0; // a lingering hit during the transformation
   a.step(in);
   check(a.boss.state == BossState::Transition && a.boss.timer == 44); // still transforming, timer not reset
   for(int t = 0; t < 44; ++t) a.step(in);
   check(a.boss.state == BossState::Approach && a.boss.phase == 2 && a.boss.ringImpact);
 }
 // Transition ring damage: a player inside radius 3.0 at the burst takes 25.
 { Arena a(true); a.finalPhase = 2; a.setPresence(1); a.targetHealth = 10;
   a.eggs[0] = {0, -1.9f, 0, -12, 0, 0, true, 10};
   a.players[0].x = 0; a.players[0].z = -2;
   auto in = idle();
   a.step(in);
   for(int t = 0; t < 90; ++t) a.step(in);
   check(a.players[0].health == 70 && (a.players[0].events & 32) != 0);
 }
 // Ash hazards: Burnt Egg arms two flame zones that expire after 180 ticks and burn 8 per 30 ticks.
 { Arena a(true); a.finalPhase = 2; a.setPresence(1);
   a.boss.enterPhoenix(); a.boss.state = BossState::Telegraph; a.boss.attack = BossAttack::BurntEgg;
   a.boss.timer = 1; a.boss.elapsed = 0; a.boss.markX = 0; a.boss.markZ = 0;
   auto in = idle();
   a.step(in); // Telegraph -> Execute arms the hazards
   check(a.boss.hazardActive[0] && a.boss.hazardActive[1] && a.boss.hazardTimer[0] == 180);
   a.players[0].x = a.boss.hazardX[0]; a.players[0].z = a.boss.hazardZ[0];
   a.step(in);
   check(a.players[0].health == 92 && a.hazardCooldown[0] == 30);
   for(int t = 0; t < 29; ++t) a.step(in);
   check(a.players[0].health == 92); // cooldown: no damage while it ticks down
   a.step(in);
   check(a.players[0].health == 84);
   for(int t = 0; t < 180; ++t) a.step(in);
   check(!a.boss.hazardActive[0] && !a.boss.hazardActive[1]); // hazards expire
 }
 // Golden Egg Orbit blocks throws: an egg crossing an orbiter dies and is counted.
 { Arena a(true); a.finalPhase = 1; a.setPresence(1);
   a.boss.enterPhoenix(); a.boss.phase = 1; a.boss.x = 0; a.boss.z = 0;
   a.boss.state = BossState::Execute; a.boss.attack = BossAttack::Orbit; a.boss.timer = 180; a.boss.elapsed = 0;
   a.boss.orbActive = true; a.boss.orbitAngle[0] = 0; a.boss.orbitAngle[1] = 1.5708f; a.boss.orbitAngle[2] = 3.1416f; a.boss.orbitAngle[3] = 4.7124f;
   check(a.boss.orbitBlocks(1.2f, 0) && !a.boss.orbitBlocks(3.f, 0) && !a.boss.orbitBlocks(0, 3.f));
   a.eggs[0] = {1.5f, 0, -12, 0, 0, 0, true, 10};
   auto in = idle();
   a.step(in);
   check(!a.eggs[0].active && a.boss.telemetry.eggsBlocked == 1);
 }
 // Scramble: four marks are set during the telegraph and the impact lands only at elapsed 30.
 { GoldenChicken b; b.phase = 1; b.x = 0; b.z = 0;
   std::array<CombatantView,12> v{}; v[0] = {0, 2, true};
   b.startTelegraph(BossAttack::Scramble, v, 0);
   check(b.markCount == 4 && b.mark2X[0] == 0 && b.mark2Z[0] == 2);
   for(int t = 0; t < 20; ++t) { b.step(v); if(b.state == BossState::Execute) check(!b.impact || b.elapsed >= 30); }
   // Run the execute to the impact tick.
   while(b.state == BossState::Telegraph) b.step(v);
   while(b.elapsed < 30) b.step(v);
   check(b.impact && b.elapsed == 30);
 }
 // Stun immunity: no stun loop. A second scream inside 150 ticks does not re-stun.
 { Arena s(true); s.finalPhase = 2; s.setPresence(3);
   s.boss.phase = 2; s.boss.x = 0; s.boss.z = 0; s.players[0].x = 1; s.players[0].z = 0;
   auto si = idle();
   auto scream = [&]() { s.boss.state = BossState::Execute; s.boss.attack = BossAttack::Scream; s.boss.timer = 1; s.boss.elapsed = 0; s.boss.hitMask = 0; s.step(si); };
   scream();
   check(s.players[0].stunTicks == 45 && s.players[0].stunImmuneTicks == 150);
   for(int t = 0; t < 45; ++t) s.step(si);
   check(s.players[0].stunTicks == 0 && s.players[0].stunImmuneTicks == 105);
   scream();
   check(s.players[0].stunTicks == 0); // immune: the scream still hurts, it does not stun again
   s.players[0].health = 100; // keep the subject alive through the boss's own follow-up attacks
   for(int t = 0; t < 105; ++t) s.step(si);
   check(s.players[0].stunImmuneTicks == 0);
   s.players[0].health = 100;
   scream();
   check(s.players[0].stunTicks == 45); // immunity expired: the stun lands again
 }
 // Combos happen and terminate: the boss keeps returning to movement states.
 { GoldenChicken b; std::array<CombatantView,12> v{}; v[0] = {0, 2, true};
   int movementEntries = 0; BossState prev = b.state;
   for(int t = 0; t < 20000; ++t) { b.step(v); if((b.state == BossState::Approach || b.state == BossState::Flight) && prev != b.state) ++movementEntries; prev = b.state; }
   check(b.telemetry.combos > 0 && movementEntries > 10);
 }
 // Target rotation: selectTarget never picks the same player three selections in a row
 // while an alternative is alive (a combo follow-up may still strike the same player).
 { GoldenChicken b; b.phase = 1; b.x = 0; b.z = 0;
   std::array<CombatantView,12> v{}; v[0] = {0, 2, true}; v[1] = {-3, -1, true};
   std::array<int,12> alive{0, 1, -1, -1};
   int last = -1, streak = 0;
   for(int i = 0; i < 500; ++i) { int t = b.selectTarget(v, alive, 2); if(t == last) { ++streak; check(streak <= 2); } else { last = t; streak = 1; } }
   check(b.timesTargeted[0] > 0 && b.timesTargeted[1] > 0);
 }
 { // Integration: over a long fight both players are actually targeted.
   GoldenChicken b; std::array<CombatantView,12> v{}; v[0] = {0, 2, true}; v[1] = {-3, -1, true};
   for(int t = 0; t < 20000; ++t) b.step(v);
   check(b.timesTargeted[0] > 0 && b.timesTargeted[1] > 0);
 }
 // Royal Peck gating: never offered while the player refuses to linger; offered once they do.
 { GoldenChicken b; b.phase = 1; b.x = 0; b.z = 0; b.seed = 12345;
   std::array<CombatantView,12> v{}; v[0] = {0, 2, true}; std::array<int,12> alive{0, -1, -1, -1};
   b.closeTicks[0] = 0; bool sawRoyal = false;
   for(int i = 0; i < 200; ++i) if(b.selectAttack(v, alive, 1, 0) == BossAttack::RoyalPeck) sawRoyal = true;
   check(!sawRoyal);
   b.closeTicks[0] = 120; sawRoyal = false;
   for(int i = 0; i < 200; ++i) if(b.selectAttack(v, alive, 1, 0) == BossAttack::RoyalPeck) sawRoyal = true;
   check(sawRoyal);
 }
 // Teleport chains: a second arrival follows, and the chain never exceeds two.
 { GoldenChicken b; b.enterPhoenix(); std::array<CombatantView,12> v{}; v[0] = {0, 2, true}; v[1] = {-3, -1, true};
   for(int t = 0; t < 20000; ++t) { b.step(v); check(b.chainCount <= 2); }
   check(b.telemetry.chains > 0);
 }
 // Enraged: double scream and a shorter approach.
 { GoldenChicken b; b.enterPhoenix(); b.enraged = true;
   std::array<CombatantView,12> v{}; v[0] = {0, 2, true};
   b.startTelegraph(BossAttack::Scream, v, 0);
   check(b.screamSecond);
   b.enraged = false; b.startTelegraph(BossAttack::Scream, v, 0);
   check(!b.screamSecond);
   b.enraged = true; b.state = BossState::Recovery; b.timer = 1; b.step(v);
   check(b.state == BossState::Approach && b.timer == std::max(12,GoldenChicken::approachTicks(2)-10));
   b.state = BossState::Recovery; b.timer = 1; b.enraged = false; b.step(v);
   check(b.state == BossState::Approach && b.timer == GoldenChicken::approachTicks(2));
 }
 // False Phoenix: the silhouettes chain into a real Phase II attack from the true spot.
 { GoldenChicken b; b.enterPhoenix(); b.state = BossState::Telegraph; b.attack = BossAttack::Feint; b.timer = 1; b.target = 0;
   std::array<CombatantView,12> v{}; v[0] = {0, 2, true};
   b.step(v); // Telegraph -> Execute
   check(b.state == BossState::Execute && b.attack == BossAttack::Feint);
   b.step(v); // elapsed 1: the lie ends
   check(b.state == BossState::Telegraph && (b.attack == BossAttack::Scream || b.attack == BossAttack::Fire));
 }
 // Pinball Peck: rebounds and proximity arm the peck.
 { GoldenChicken b; b.enterPoltriumph(); b.x = 0; b.z = 0; b.velX = .18f; b.velZ = 0;
   b.state = BossState::Execute; b.attack = BossAttack::PinballPeck; b.timer = 90; b.elapsed = 0; b.target = 0;
   std::array<CombatantView,12> v{}; v[0] = {0, 2, true};
   for(int t = 0; t < 70; ++t) b.step(v);
   check(b.pinballArmed && b.impact);
 }
 // Floor Frenzy: impacts march through the four marks at elapsed 10/25/40/55.
 { GoldenChicken b; b.enterPoltriumph(); b.state = BossState::Execute; b.attack = BossAttack::FloorFrenzy; b.timer = 60; b.elapsed = 0;
   b.mark2X[0] = 0; b.mark2Z[0] = 0; b.mark2X[1] = 1; b.mark2Z[1] = 1; b.mark2X[2] = -1; b.mark2Z[2] = 1; b.mark2X[3] = 0; b.mark2Z[3] = -1;
   std::array<CombatantView,12> v{}; v[0] = {0, 2, true};
   for(int t = 0; t < 10; ++t) b.step(v);
   check(b.impact && b.frenzyIndex == 0 && b.frenzyX == 0 && b.frenzyZ == 0);
   for(int t = 0; t < 15; ++t) b.step(v);
   check(b.impact && b.frenzyIndex == 1);
   for(int t = 0; t < 15; ++t) b.step(v);
   check(b.impact && b.frenzyIndex == 2);
   for(int t = 0; t < 15; ++t) b.step(v);
   check(b.impact && b.frenzyIndex == 3);
 }
 // Spiral Peck: the boss runs a circle and the peck point tracks it.
 { GoldenChicken b; b.enterPoltriumph(); b.x = 0; b.z = 0; b.spiralCX = 0; b.spiralCZ = 0; b.spiralAngle = 0;
   b.state = BossState::Execute; b.attack = BossAttack::SpiralPeck; b.timer = 90; b.elapsed = 0;
   std::array<CombatantView,12> v{}; v[0] = {0, 2, true};
   for(int t = 0; t < 10; ++t) b.step(v);
   check(b.impact && (b.x != 0 || b.z != 0) && b.spiralPX != b.x);
 }
 // Terrible Geometry: the boss ricochets and the contact danger is live.
 { GoldenChicken b; b.enterPoltriumph(); b.x = 0; b.z = 0; b.velX = .2f; b.velZ = 0;
   b.state = BossState::Execute; b.attack = BossAttack::TerribleGeometry; b.timer = 150; b.elapsed = 0;
   std::array<CombatantView,12> v{}; v[0] = {0, 2, true};
   for(int t = 0; t < 20; ++t) b.step(v);
   check(b.impact && (b.x != 0 || b.z != 0) && b.danger(b.x, b.z));
 }
 // 4-player HP scaling: latched once at fight start, never re-scaled, fixtures untouched.
 { Arena a(true); a.setPresence(1); a.step(idle()); check(a.phaseMaxHealth == 600 && a.targetHealth == 600); }
 { Arena a(true); a.setPresence(3); a.step(idle()); check(a.phaseMaxHealth == 1050 && a.targetHealth == 1050); }
 { Arena a(true); a.setPresence(7); a.step(idle()); check(a.phaseMaxHealth == 1500 && a.targetHealth == 1500); }
 { Arena a(true); a.setPresence(15); a.step(idle()); check(a.phaseMaxHealth == 1950 && a.targetHealth == 1950); }
 { Arena a(true); a.setPresence(1); a.step(idle()); a.setPresence(15); a.step(idle()); check(a.phaseMaxHealth == 600 && a.targetHealth == 600); }
 { Arena a(false); a.step(idle()); check(a.phaseMaxHealth == 600 && a.targetHealth == 100); }
 { Arena a(true); a.targetHealth = 10; a.step(idle()); check(a.phaseMaxHealth == 600 && a.targetHealth == 10); }
 // RTARENA 3: round-trip with the full nightmare state, then a 600-tick deterministic continuation.
 { Arena a(true); a.finalPhase = 3; a.setPresence(15);
   auto in = idle();
   for(int t = 0; t < 200; ++t) a.step(in);
   a.boss.state = BossState::Transition; a.boss.transitionTo = 3; a.boss.timer = 45;
   a.boss.velX = .15f; a.boss.velZ = -.1f; a.boss.rebounds = 2; a.boss.wallCooldown = 3;
   a.boss.lastTarget = 1; a.boss.targetStreak = 2; a.boss.comboCooldown = 1; a.boss.chainCount = 1; a.boss.telegraphBonus = 15;
   a.boss.timesTargeted[0] = 3; a.boss.timesTargeted[1] = 5; a.boss.closeTicks[0] = 130; a.boss.dodgedLast[1] = true;
   a.boss.comboNext = BossAttack::Dive; a.boss.comboPending = true; a.boss.lastAttack = BossAttack::Fire;
   a.boss.enraged = true; a.boss.screamSecond = true;
   a.boss.orbitAngle[0] = 1.f; a.boss.orbitTimer = 90;
   a.boss.mark2X[0] = 1.f; a.boss.mark2Z[0] = 2.f; a.boss.markCount = 2;
   a.boss.hazardX[0] = -1.5f; a.boss.hazardZ[0] = 0; a.boss.hazardTimer[0] = 120; a.boss.hazardActive[0] = true;
   a.boss.feintX[0] = 2.f; a.boss.feintZ[0] = -1.f;
   a.boss.frenzyX = 1.f; a.boss.frenzyZ = 1.f; a.boss.frenzyIndex = 2;
   a.boss.spiralCX = .5f; a.boss.spiralCZ = -.5f; a.boss.spiralAngle = 1.5f; a.boss.spiralPX = 1.f; a.boss.spiralPZ = .5f;
   a.boss.pinballArmed = true; a.boss.pinballRebounds = 1;
   a.players[0].stunImmuneTicks = 120; a.hazardCooldown[0] = 15;
   const auto text = saveArenaState(a);
   Arena b;
   check(loadArenaState(text, b) && saveArenaState(b) == text);
   check(b.boss.state == BossState::Transition && b.boss.transitionTo == 3 && b.boss.velX == .15f && b.boss.comboPending && b.boss.enraged && b.boss.orbitTimer == 90 && b.boss.hazardActive[0] && b.players[0].stunImmuneTicks == 120 && b.phaseMaxHealth == 1950 && b.scalingLatched);
   for(int t = 0; t < 600; ++t) { a.step(in); b.step(in); check(saveArenaState(a) == saveArenaState(b)); }
 }
 // Legacy saves load with the new fields defaulted.
 { Arena legacy; legacy.setPresence(1);
   StateWriter w; w.version = 2; fields(w, legacy); const auto payload = w.stream.str();
   Arena loaded;
   check(loadArenaState("RTARENA 2 " + std::to_string(stateHash(payload)) + "\n" + payload, loaded) && loaded.phaseMaxHealth == 600 && !loaded.scalingLatched && !loaded.boss.enraged && loaded.boss.transitionTo == 0 && loaded.boss.chainCount == 0);
   StateWriter w1; w1.version = 1; fields(w1, legacy); const auto payload1 = w1.stream.str();
   Arena loaded1;
   check(loadArenaState("RTARENA 1 " + std::to_string(stateHash(payload1)) + "\n" + payload1, loaded1));
 }
 std::cout << "Nightmare: ricochet reflection/corner/cap, single-fire transitions with ring timing and damage, ash hazards with expiry and cooldown, orbit egg blocking, scramble telegraph, stun immunity, combo termination, target rotation, Royal Peck gating, teleport chains, enraged double scream, False Phoenix, Pinball/Floor/Spiral/Terrible Geometry, 4-player HP scaling, RTARENA 3 round-trip and continuation, legacy v1/v2 loads PASS (" << checks << " checks)\n";
}
