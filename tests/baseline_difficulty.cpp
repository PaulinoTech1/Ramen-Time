// Baseline difficulty probe for the Golden Chicken overhaul (Priority 1).
// Host-only deterministic simulation: scripted bot policies play the Arena
// (gameplay/arena.h) so the current tuning can be measured before any change.
// Bots are NOT human players. A bot win proves the mechanics allow a win with
// that policy; it says nothing about human win rates. No device/FPS claim.
#include "gameplay/arena.h"
#ifdef RAMEN_SESSION_WITNESS
#include "gameplay/session.h"
#endif
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>
namespace {
using namespace ramen;
long checks = 0;
void require(bool v, const char* why) {
 ++checks;
 if (!v) { std::cerr << "baseline assertion failed: " << why << '\n'; std::exit(1); }
}
float clampf(float v, float lo, float hi) { return std::max(lo, std::min(hi, v)); }
float dist2(float ax, float az, float bx, float bz) {
 float dx = ax - bx, dz = az - bz;
 return dx * dx + dz * dz;
}

struct Metrics {
 const char* policy = "";
 const char* outcome = "timeout";
 long ticks = 0;
 long phaseTicks[4] = {0, 0, 0, 0}; // index by phase 1..3
 long phaseAttacks[4] = {0, 0, 0, 0};
 long phaseDamage[4] = {0, 0, 0, 0};
 long stateTicks[7] = {}; // Includes Transition; index by BossState.
 long eggsThrown = 0, eggsHit = 0, dodges = 0, poisoned = 0, deaths = 0;
 long damageTaken = 0;
 long eggsBlocked = 0, combos = 0, chains = 0, transitions = 0, dodgesSeen = 0; // boss telemetry, read at the end of the run
};

struct Bot {
 // Per-slot memory. Everything here is observable game state or the bot's own
 // past observations; the bot never reads future inputs or hidden state.
 float lastBossX = 0, lastBossZ = 0;
 bool haveLastBoss = false;
 float strafeDir = 1;
 bool dodgedTelegraph = false;
 int padTarget = -1;
};

// Lead the boss using its observed per-tick velocity (finite difference).
void aimAt(Arena& a, Input& in, int slot, Bot& bot, float leadScale) {
 const auto& p = a.players[slot];
 const auto& b = a.boss;
 float vx = 0, vz = 0;
 if (bot.haveLastBoss) { vx = (b.x - bot.lastBossX) * 60.f; vz = (b.z - bot.lastBossZ) * 60.f; }
 float dx = b.x - p.x, dz = b.z - p.z;
 float d = std::sqrt(dx * dx + dz * dz);
 float travel = clampf(d / 12.f, .1f, 2.f);
 float tx = b.x + vx * travel * leadScale - p.x;
 float tz = b.z + vz * travel * leadScale - p.z;
 float len = std::sqrt(tx * tx + tz * tz);
 if (len > .001f) { in.aimX = tx / len; in.aimZ = tz / len; }
}

// Skilled policy: hold a 3.5-5.5 range band and strafe, throw uncharged eggs on
// cooldown with a lead, restock at supply pads below 5 eggs, dodge telegraphed
// attacks that threaten the current position, sidestep travelling orbs, flee
// marked zones and hazards, and hold fire while the Golden Egg Orbit is up
// (thrown eggs are destroyed by the orbiters, so throwing wastes inventory).
void skilledInput(Arena& a, int slot, Bot& bot, Input& in) {
 const auto& p = a.players[slot];
 const auto& b = a.boss;
 in.connected = true;
 float dx = b.x - p.x, dz = b.z - p.z;
 float d = std::sqrt(dx * dx + dz * dz);
 float bx = d > .001f ? dx / d : 0, bz = d > .001f ? dz / d : 1; // boss direction
 float mx = 0, mz = 0;                                          // movement
 bool wantDodge = false, dodgeSet = false;
 float dodgeX = 0, dodgeZ = 0;

 // Continuous flee: hazards, the transformation ring, and attacks whose danger
 // zone moves during Execute. A single dodge cannot cover a moving zone.
 float fleeX = 0, fleeZ = 0;
 for(int h = 0; h < 4; ++h) if(b.hazardActive[h]) { // Burnt Egg ash zones
  float hx = p.x - b.hazardX[h], hz = p.z - b.hazardZ[h];
  if(hx * hx + hz * hz < 2.25f) { float hl = std::max(.001f, std::sqrt(hx * hx + hz * hz)); fleeX = hx / hl; fleeZ = hz / hl; }
 }
 if(b.state == BossState::Transition && d < 3.5f) { fleeX = -bx; fleeZ = -bz; } // the ring bursts at radius 3.0
 if(b.state == BossState::Telegraph && b.attack == BossAttack::Scream && d < 4.6f) { fleeX = -bx; fleeZ = -bz; } // outrun the 4.0 ring, not just dodge it
 if(b.state == BossState::Execute && b.attack == BossAttack::FloorFrenzy) {
  float fx = p.x - b.frenzyX, fz = p.z - b.frenzyZ;
  if(fx * fx + fz * fz < 3.24f) { float fl = std::max(.001f, std::sqrt(fx * fx + fz * fz)); fleeX = fx / fl; fleeZ = fz / fl; }
 }
 if(b.state == BossState::Execute && b.attack == BossAttack::SpiralPeck) {
  float sx = p.x - b.spiralPX, sz = p.z - b.spiralPZ;
  if(sx * sx + sz * sz < 3.24f) { float sl = std::max(.001f, std::sqrt(sx * sx + sz * sz)); fleeX = sx / sl; fleeZ = sz / sl; }
 }
 if(b.state == BossState::Execute && b.attack == BossAttack::TerribleGeometry && d < 2.f) { fleeX = -bx; fleeZ = -bz; }
 if(b.state == BossState::Execute && b.attack == BossAttack::PinballPeck && !b.pinballArmed) {
  // The boss is rebounding along a line: step sideways off it.
  float vl = std::max(.001f, std::sqrt(b.velX * b.velX + b.velZ * b.velZ));
  mx = -b.velZ / vl * bot.strafeDir; mz = b.velX / vl * bot.strafeDir;
 }

 // Orb evasion during Execute: sidestep perpendicular to orb travel.
 if (b.state == BossState::Execute && (b.attack == BossAttack::Electric || b.attack == BossAttack::BurntEgg)) {
  float nearest=9.f;
  auto avoid=[&](float x,float z,float vx,float vz) {
   float odx=x-p.x,odz=z-p.z,d2=odx*odx+odz*odz;
   if(d2<nearest) { float speed=std::hypot(vx,vz); if(speed>.001f) { nearest=d2; mx=-vz/speed*bot.strafeDir; mz=vx/speed*bot.strafeDir; } }
  };
  if(b.orbActive) avoid(b.orbX,b.orbZ,b.orbVX,b.orbVZ);
  for(const auto& egg:b.volley) if(egg.active) avoid(egg.x,egg.z,egg.vx,egg.vz);
 }
 // Dodge decision: exactly one trigger per telegraph, 12 ticks before execute.
 if (b.state == BossState::Telegraph && b.timer == 12 && !bot.dodgedTelegraph && p.dodgeCooldown <= 0 && p.dodgeTime <= 0) {
  bool threaten = false;
  float tx = 0, tz = 0; // dodge direction
  switch (b.attack) {
   case BossAttack::Cluck: // radius 3.0 around boss
    if (d < 3.6f) { threaten = true; tx = -bx; tz = -bz; }
    break;
   case BossAttack::Scream: // radius 4.0 around boss
    if (d < 4.6f) { threaten = true; tx = -bx; tz = -bz; }
    break;
   case BossAttack::Dive:
   case BossAttack::Teleport: { // radius 1.6 around the mark
    float md = std::sqrt(dist2(p.x, p.z, b.markX, b.markZ));
    if (md < 2.4f) {
     threaten = true;
     float ax = p.x - b.markX, az = p.z - b.markZ, al = std::max(.001f, md);
     tx = ax / al; tz = az / al;
    }
    break;
   }
   case BossAttack::Thunderclap: // radius 3.0, then a delayed 4.5 pulse
    if (d < 5.1f) { threaten = true; tx = -bx; tz = -bz; }
    break;
   case BossAttack::Scramble: { // four marks, radius 1.2 each
    float best = 1e9f; int bi = -1;
    for (int i = 0; i < 4; ++i) { float dd = dist2(p.x, p.z, b.mark2X[i], b.mark2Z[i]); if (dd < best) { best = dd; bi = i; } }
    if (bi >= 0 && best < 4.f) {
     threaten = true;
     float ax = p.x - b.mark2X[bi], az = p.z - b.mark2Z[bi], al = std::max(.001f, std::sqrt(best));
     tx = ax / al; tz = az / al;
    }
    break;
   }
   case BossAttack::RoyalPeck: // 1.4 reach in front of boss, radius 1.8
    if (d < 2.6f) { threaten = true; tx = -bz * bot.strafeDir; tz = bx * bot.strafeDir; }
    break;
   case BossAttack::FloorFrenzy: { // first mark of the sequence
    float fd = std::sqrt(dist2(p.x, p.z, b.frenzyX, b.frenzyZ));
    if (fd < 1.8f) {
     threaten = true;
     float ax = p.x - b.frenzyX, az = p.z - b.frenzyZ, al = std::max(.001f, fd);
     tx = ax / al; tz = az / al;
    }
    break;
   }
   case BossAttack::Fire: // cone along boss facing; step sideways
    if (d < 5.f) { threaten = true; tx = -bz * bot.strafeDir; tz = bx * bot.strafeDir; }
    break;
   case BossAttack::Peck: // 1.2 reach in front of boss
   case BossAttack::Grab:  // 1.5 reach in front of boss
    if (d < 2.2f) { threaten = true; tx = -bz * bot.strafeDir; tz = bx * bot.strafeDir; }
    break;
   case BossAttack::Charge: // 0.9 body radius while charging along facing
    if (d < 3.f) { threaten = true; tx = -b.directionZ * bot.strafeDir; tz = b.directionX * bot.strafeDir; }
    break;
   default: break;
  }
  if (threaten) { wantDodge = true; dodgeX = tx; dodgeZ = tz; bot.dodgedTelegraph = true; }
 }
 if (b.state != BossState::Telegraph) bot.dodgedTelegraph = false;

 if (wantDodge) {
  mx = dodgeX; mz = dodgeZ; dodgeSet = true;
 } else if (fleeX != 0 || fleeZ != 0) {
  mx = fleeX; mz = fleeZ; // fleeing a zone outranks the range band
 } else if (mx == 0 && mz == 0) {
  if (p.inventory <= 4) {
   // Restock: nearest supply pad.
   int best = 0; float bestD = 1e9f;
   for (int i = 0; i < Arena::kSupplyCount; ++i) {
    float dd = dist2(p.x, p.z, Arena::supplyX(i), Arena::supplyZ(i));
    if (dd < bestD) { bestD = dd; best = i; }
   }
   bot.padTarget = best;
   float px = Arena::supplyX(best) - p.x, pz = Arena::supplyZ(best) - p.z;
   float pl = std::sqrt(px * px + pz * pz);
   if (pl > .05f) { mx = px / pl; mz = pz / pl; }
   if (a.nearSupply(p.x, p.z) && p.refillTicks == 0) in.collect = true;
  } else if (d < 3.5f) {
   mx = -bx; mz = -bz; // too close: back off
  } else if (d > 5.5f) {
   mx = bx; mz = bz; // too far: close in for reliable egg hits
  } else {
   mx = -bz * bot.strafeDir; mz = bx * bot.strafeDir; // strafe in the band
   if (p.x < -a.playerHalfWidth()+.5f || p.x > a.playerHalfWidth()-.5f || p.z < -4.f || p.z > 4.5f) bot.strafeDir = -bot.strafeDir;
  }
 }
 in.x = mx; in.z = mz;
 if (dodgeSet) in.dodge = true;
 aimAt(a, in, slot, bot, 1.f);
 // Uncharged throws only: 10 damage per 0.2s beats 30 per 1.2s charged.
 // Hold fire while the orbiters are up: those eggs are destroyed, not wasted.
 bool orbitUp = b.state == BossState::Execute && b.attack == BossAttack::Orbit && b.orbActive;
 if (p.inventory > 0 && p.throwCooldown <= 0 && p.dodgeTime <= 0 && d < 8.f && !orbitUp) in.fire = true;
 bot.lastBossX = b.x; bot.lastBossZ = b.z; bot.haveLastBoss = true;
}

// Passive policy: stand at spawn, throw on cooldown, never move, dodge or collect.
void passiveInput(Arena& a, int slot, Bot& bot, Input& in) {
 const auto& p = a.players[slot];
 in.connected = true;
 aimAt(a, in, slot, bot, 0.f);
 if (p.inventory > 0 && p.throwCooldown <= 0 && p.dodgeTime <= 0) in.fire = true;
 bot.lastBossX = a.boss.x; bot.lastBossZ = a.boss.z; bot.haveLastBoss = true;
}

Metrics run(const char* policy, int presence, bool skilled, long capTicks = 36000, std::uint32_t seed = 0x52414d45u) {
#ifdef RAMEN_SESSION_WITNESS
 Session scene; scene.opening=MarketOpening::afterOrder(); scene.fortune.page=3;
 scene.applyBuilds(); Arena& a=scene.arena;
#else
 Arena a(true);
#endif
 a.boss.seed=seed;
 a.finalPhase = 3;
 a.setPresence(static_cast<unsigned>(presence));
 std::array<Bot, 4> bots{};
 Metrics m;
 m.policy = policy;
 BossState prevState = a.boss.state;
 int prevPhase = a.boss.phase;
 int prevHealth[4] = {100, 100, 100, 100};
 for (long t = 0; t < capTicks; ++t) {
  std::array<Input, 12> in{};
  for (int i = 0; i < 4; ++i)
   if ((presence & (1 << i)) != 0) {
    if (skilled) skilledInput(a, i, bots[i], in[i]);
    else passiveInput(a, i, bots[i], in[i]);
   }
  int phaseBefore = a.boss.phase;
  BossState stateBefore = a.boss.state;
#ifdef RAMEN_SESSION_WITNESS
  if(scene.cinematicActive()) {
   // Obey the displayed prompt with a fresh input; no QTE bypass.
   for(int i=0;i<4;i++) {
    in[i]={}; in[i].connected=(presence&(1<<i))!=0;
    if(scene.cinematic.state==QteState::AwaitingInput) {
     const auto action=scene.cinematic.activePrompt().action;
     if(action==QteAction::Dodge) in[i].dodge=true;
     if(action==QteAction::Confirm) in[i].interact=true;
    }
   }
  }
  scene.step(in,static_cast<unsigned>(presence));
#else
  a.step(in);
#endif
  ++m.ticks;
  if (a.boss.phase >= 1 && a.boss.phase <= 3) {
   ++m.phaseTicks[a.boss.phase];
   ++m.stateTicks[static_cast<int>(a.boss.state)];
  }
  if (a.boss.state == BossState::Telegraph && prevState != BossState::Telegraph) ++m.phaseAttacks[a.boss.phase];
  (void)stateBefore;
  if (a.boss.phase != prevPhase) { prevPhase = a.boss.phase; (void)phaseBefore; }
  for (int i = 0; i < 4; ++i) {
   const auto& p = a.players[i];
   if (((presence & (1 << i)) == 0)) continue;
   if (p.health < prevHealth[i]) { m.damageTaken += prevHealth[i] - p.health; m.phaseDamage[a.boss.phase] += prevHealth[i] - p.health; }
   if (p.health == 0 && prevHealth[i] > 0) ++m.deaths;
   prevHealth[i] = p.health;
   if ((p.events & 2u) != 0) ++m.eggsThrown;
   if ((p.events & 4u) != 0) ++m.eggsHit;
   if ((p.events & 8u) != 0) ++m.dodges;
   if ((p.events & 4096u) != 0) ++m.poisoned;
  }
  a.clearEvents();
  // Invariants: the boss and players never leave the arena or go non-finite.
  // Note: Dive/Teleport marks clamp to x in [-6.5, 6.5], 0.5 beyond the boss's
  // normal movement clamp of [-6, 6]; the invariant uses the wider bound.
  require(a.boss.x >= GoldenChicken::kMarkMinX && a.boss.x <= GoldenChicken::kMarkMaxX && a.boss.z >= -4.f && a.boss.z <= 4.5f, "boss stays in arena");
  require(std::isfinite(a.boss.x) && std::isfinite(a.boss.z) && std::isfinite(a.boss.height), "boss position finite");
  for (int i = 0; i < 4; ++i) require(std::isfinite(a.players[i].x) && std::isfinite(a.players[i].z), "player position finite");
  if (a.boss.phase == 3 && a.boss.state == BossState::Defeated) {
#ifdef RAMEN_SESSION_WITNESS
   require(scene.phoenixCinematicDone && scene.poltriumphCinematicDone,"Session victory witnesses both transition QTEs");
#endif
   m.outcome = "victory"; break;
  }
  bool anyAlive = false;
  for (int i = 0; i < 4; ++i)
   if ((presence & (1 << i)) != 0 && a.players[i].health > 0) anyAlive = true;
  if (!anyAlive) { m.outcome = "defeat"; break; }
  prevState = a.boss.state;
 }
 m.eggsBlocked = a.boss.telemetry.eggsBlocked;
 m.combos = a.boss.telemetry.combos;
 m.chains = a.boss.telemetry.chains;
 m.transitions = a.boss.telemetry.transitions;
 m.dodgesSeen = a.boss.telemetry.dodgesSeen;
 return m;
}

void print(const Metrics& m) {
 double minutes = m.ticks / 3600.0;
 double hitRate = m.eggsThrown > 0 ? 100.0 * m.eggsHit / m.eggsThrown : 0;
 long attacks = m.phaseAttacks[1] + m.phaseAttacks[2] + m.phaseAttacks[3];
 long idle = m.stateTicks[static_cast<int>(BossState::Flight)] + m.stateTicks[static_cast<int>(BossState::Recovery)];
 std::printf("BASELINE policy=%s outcome=%s ticks=%ld (%.1fs)\n", m.policy, m.outcome, m.ticks, m.ticks / 60.0);
 std::printf("  phases: P1=%ldt (%.1fs) P2=%ldt (%.1fs) P3=%ldt (%.1fs)\n", m.phaseTicks[1], m.phaseTicks[1] / 60.0, m.phaseTicks[2],
             m.phaseTicks[2] / 60.0, m.phaseTicks[3], m.phaseTicks[3] / 60.0);
 std::printf("  attacks initiated: total=%ld (%.1f/min) P1=%ld P2=%ld P3=%ld\n", attacks, minutes > 0 ? attacks / minutes : 0, m.phaseAttacks[1],
             m.phaseAttacks[2], m.phaseAttacks[3]);
 std::printf("  player damage taken: %ld (%.1f/min) P1=%ld P2=%ld P3=%ld; deaths=%ld poisoned=%ld\n", m.damageTaken,
             minutes > 0 ? m.damageTaken / minutes : 0, m.phaseDamage[1], m.phaseDamage[2], m.phaseDamage[3], m.deaths, m.poisoned);
 std::printf("  eggs: thrown=%ld hit=%ld rate=%.1f%%; dodges=%ld\n", m.eggsThrown, m.eggsHit, hitRate, m.dodges);
 std::printf("  boss time: flight=%ldt recovery=%ldt approach=%ldt telegraph=%ldt execute=%ldt; idle(flight+recovery)=%.1f%%\n",
             m.stateTicks[static_cast<int>(BossState::Flight)], m.stateTicks[static_cast<int>(BossState::Recovery)],
             m.stateTicks[static_cast<int>(BossState::Approach)], m.stateTicks[static_cast<int>(BossState::Telegraph)],
             m.stateTicks[static_cast<int>(BossState::Execute)],
             m.ticks > 0 ? 100.0 * idle / m.ticks : 0);
 std::printf("  boss telemetry: eggsBlocked=%ld combos=%ld chains=%ld transitions=%ld dodgesSeen=%ld\n", m.eggsBlocked, m.combos, m.chains, m.transitions, m.dodgesSeen);
}
} // namespace
int main(int argc,char** argv) {
#ifdef RAMEN_SESSION_WITNESS
 std::cout<<"FULL SESSION: starting loadout, no manual upgrades, live QTE inputs; host simulation only\n";
#endif
 if(argc>1 && (std::string(argv[1])=="--seeds" || std::string(argv[1])=="--seeds-4p")) {
  const int presence=std::string(argv[1])=="--seeds-4p"?15:1;
  int wins=0;
  for(unsigned i=0;i<12;i++) {
   const auto seed=0x52414d45u+i*7919u;
   const auto result=run(presence==15?"skilled-party-seed":"skilled-solo-seed",presence,true,36000,seed);
   std::cout<<"SEED "<<seed<<" "; print(result);
   if(std::string(result.outcome)=="victory") ++wins;
  }
  std::cout<<"SEED_SWEEP players="<<(presence==15?4:1)<<" wins="<<wins<<" attempts=12; scripted policy, not human acceptance\n";
  return 0;
 }
 print(run("skilled-solo", 1, true));
 print(run("passive-solo", 1, false));
 print(run("skilled-4p", 15, true));
 std::cout << "baseline checks=" << checks << " PASS; deterministic scripted bots, not human playtest data\n";
 return 0;
}
