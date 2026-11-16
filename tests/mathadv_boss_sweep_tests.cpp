// Operation Mathematical Advantage, Phase 1 follow-on: the boss
// state-sweep probe.
//
// This suite classifies, for every boss model and every fight
// state, exactly how the live builders depend on ticks, height,
// facing, hit flash, and boss state, and verifies the slot-key
// design that would let boss models live in GPU slots on the
// Phase 1 pattern. It changes no production behavior: no
// production file includes the experiment header, and every
// assertion here compares builder outputs against each other or
// against the proposed uniform application.
//
// Sections:
//  1. Input surface: mutating every field the builders do not
//     read (attack choice, mechanic fields, timers, telemetry)
//     leaves the model bit-identical, per boss. Positive controls
//     prove the fields the builders DO read change the model.
//  2. State sweep: all 19 bosses (Golden x 3 phases, Susano x 5
//     stages) x all 7 BossStates x 3 tick pairs. Per-part motion
//     classification (static / Y / XZ / XYZ translation /
//     non-translation). Pins the moving-part table.
//  3. Periods: modulo-period motions repeat exactly (Kettle 60,
//     Glassbeak 360, Golden flap/flames 120, stars 90);
//     unbounded-tick motions have no small integer period.
//  4. Height probe: per-part height response (rides +h / fixed /
//     leg rule / other) at heights 0, 0.1, 1.0, 2.2. Settles the
//     Phase 1 height question per boss.
//  5. Facing probe: regionals ignore direction (bit-identical);
//     Golden/Susano rotate rigidly (Y unchanged, radial distances
//     preserved, rotation equivalence within 1e-5).
//  6. Flash probe: hit flash changes colors only, never vertices,
//     on all 19 bosses; per-part recolor sets pinned, including
//     the saturated-white parts and the Golden exclusions.
//  7. Part-count stability and the Golden health bar: counts are
//     constant except for the Golden's documented conditional
//     parts; the bar is the last two parts and only the bar
//     responds to targetHealth.
//  8. Key derivation and soundness: the minimal slot key per boss
//     is DERIVED by varying each candidate field alone, then
//     verified by randomized sampling (equal key => identical
//     static core at canonical pose).
//  9. Uniform-application equivalence and residency: the shader
//     tag-1/tag-7 application of the local core reproduces the
//     direct world build within 1e-5; offset-sharing groups
//     ground the draw-split counts; residency bytes tabulated.
//
// Deterministic: identical runs print identical counts and
// tables. No timings are asserted. GPU time is unmeasured and
// never claimed.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "gameplay/bosses/regional_models_a.h"
#include "gameplay/bosses/regional_models_b.h"
#include "gameplay/bosses/regional_models_c.h"
#include "gameplay/bosses/susano_model.h"
#include "gameplay/experiments/boss_state_sweep.h"
#include "gameplay/models.h"
#include "gameplay/opening.h"

namespace {
using namespace ramen;
using namespace ramen::experiment;

long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::cerr << "mathadv_boss_sweep assertion failed: " << what << "\n";
    std::exit(1);
  }
}

// ---- Model comparison helpers ------------------------------------
bool partBitEqual(const ModelPart& a, const ModelPart& b) {
  if (a.mesh.vertices.size() != b.mesh.vertices.size()) return false;
  if (a.r != b.r || a.g != b.g || a.b != b.b || a.roughness != b.roughness ||
      a.metalness != b.metalness || a.textureSlot != b.textureSlot)
    return false;
  for (std::size_t i = 0; i < a.mesh.vertices.size(); i++) {
    const auto& va = a.mesh.vertices[i];
    const auto& vb = b.mesh.vertices[i];
    if (va.x != vb.x || va.y != vb.y || va.z != vb.z || va.nx != vb.nx || va.ny != vb.ny ||
        va.nz != vb.nz || va.shade != vb.shade || va.u != vb.u || va.v != vb.v)
      return false;
  }
  return true;
}
bool modelsBitEqual(const Model& a, const Model& b) {
  if (a.parts.size() != b.parts.size()) return false;
  for (std::size_t i = 0; i < a.parts.size(); i++)
    if (!partBitEqual(a.parts[i], b.parts[i])) return false;
  return true;
}
bool partVertsBitEqual(const ModelPart& a, const ModelPart& b) {
  if (a.mesh.vertices.size() != b.mesh.vertices.size()) return false;
  for (std::size_t i = 0; i < a.mesh.vertices.size(); i++) {
    const auto& va = a.mesh.vertices[i];
    const auto& vb = b.mesh.vertices[i];
    if (va.x != vb.x || va.y != vb.y || va.z != vb.z || va.nx != vb.nx || va.ny != vb.ny ||
        va.nz != vb.nz || va.shade != vb.shade || va.u != vb.u || va.v != vb.v)
      return false;
  }
  return true;
}
std::uint64_t modelDigest(const Model& m, const std::set<std::size_t>& skipParts) {
  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&](std::uint32_t v) {
    h ^= v;
    h *= 1099511628211ull;
  };
  auto mixf = [&](float f) {
    std::uint32_t b = 0;
    std::memcpy(&b, &f, sizeof(b));
    mix(b);
  };
  for (std::size_t i = 0; i < m.parts.size(); i++) {
    if (skipParts.count(i) != 0) continue;
    const auto& p = m.parts[i];
    mixf(p.r);
    mixf(p.g);
    mixf(p.b);
    mixf(p.roughness);
    mixf(p.metalness);
    mix(static_cast<std::uint32_t>(p.textureSlot));
    for (const auto& v : p.mesh.vertices) {
      mixf(v.x);
      mixf(v.y);
      mixf(v.z);
      mixf(v.nx);
      mixf(v.ny);
      mixf(v.nz);
      mixf(v.shade);
      mixf(v.u);
      mixf(v.v);
    }
  }
  return h;
}
std::size_t modelVerts(const Model& m) {
  std::size_t n = 0;
  for (const auto& p : m.parts) n += p.mesh.vertices.size();
  return n;
}
const char* motionName(BossMotionKind k) {
  switch (k) {
    case BossMotionKind::Static: return "static";
    case BossMotionKind::TranslateY: return "transY";
    case BossMotionKind::TranslateXZ: return "transXZ";
    case BossMotionKind::TranslateXYZ: return "transXYZ";
    case BossMotionKind::NonTranslation: return "nontrans";
  }
  return "?";
}
const char* heightName(BossHeightKind k) {
  switch (k) {
    case BossHeightKind::RidesHeight: return "rides";
    case BossHeightKind::Fixed: return "fixed";
    case BossHeightKind::LegResponse: return "leg";
    case BossHeightKind::Other: return "other";
  }
  return "?";
}
const char* stateName(BossState s) {
  switch (s) {
    case BossState::Approach: return "Approach";
    case BossState::Telegraph: return "Telegraph";
    case BossState::Execute: return "Execute";
    case BossState::Recovery: return "Recovery";
    case BossState::Defeated: return "Defeated";
    case BossState::Flight: return "Flight";
    case BossState::Transition: return "Transition";
  }
  return "?";
}
constexpr std::array<BossState, 7> kAllStates = {BossState::Approach, BossState::Telegraph,
                                                 BossState::Execute,   BossState::Recovery,
                                                 BossState::Defeated,  BossState::Flight,
                                                 BossState::Transition};

// ---- Uniform boss-case harness -----------------------------------
// One case per boss. Inputs cover every builder input plus the
// mutation flag; the wrapper builds the boss struct, applies the
// inputs, optionally mutates every non-input field, and calls the
// public builder (anime with legacy fallback, as drawn).
struct BossInputs {
  BossState state = BossState::Approach;
  int ticks = 600;
  float flash = 0.f;
  float x = 0.f, z = 0.f, h = 0.f, dx = 0.f, dz = 1.f;
  bool enraged = false;
  bool selfStunned = false;
  int phase = 1;  // Golden phase 1..3, Susano stage 1..5
  bool bar = false;
  int targetHealth = 600;
  bool mutate = false;
};
struct BossCase {
  const char* name;
  int bossId;  // BossId ordinal, boss_registry.h order
  Model (*build)(const BossInputs&);
  int expectedParts;  // at default inputs (bar off for Golden)
  bool rotates;       // builder reads direction (Golden, Susano)
};

// Per-boss wrappers. The mutate branch sets every field the
// builder must ignore; the input fields are applied identically
// in both branches so any difference is a builder read.
Model buildCaseKettle(const BossInputs& in) {
  KettleWarden b{};
  b.state = in.state;
  b.x = in.x;
  b.z = in.z;
  b.height = in.h;
  b.directionX = in.dx;
  b.directionZ = in.dz;
  if (in.mutate) {
    b.attack = KettleAttack::BoilerFatigue;
    b.timer = 7;
    b.elapsed = 99;
    b.target = 3;
    b.hitMask = 0xffu;
    b.impact = true;
    b.seed = 0x12345678u;
    b.panelX[0] = 1.f;
    b.panelZ[1] = -1.f;
    b.panelVented[0] = true;
    b.panelBurst[1] = true;
    b.panelCount = 3;
    b.suctionX = 2.f;
    b.suctionZ = -2.f;
    b.burstDirX = 1.f;
    b.burstFired = true;
    b.vesselX = 1.f;
    b.vesselStress = 3;
    b.vesselRuptured = true;
    b.attacksInitiated = 5;
    b.attacksHit = 4;
    b.damageDealt = 100;
  }
  return buildKettleWardenModel(b, in.ticks, in.flash);
}
Model buildCaseCensus(const BossInputs& in) {
  CensusHen b{};
  b.state = in.state;
  b.x = in.x;
  b.z = in.z;
  b.height = in.h;
  b.directionX = in.dx;
  b.directionZ = in.dz;
  if (in.mutate) {
    b.attack = CensusAttack::RedTape;
    b.timer = 7;
    b.elapsed = 99;
    b.target = 3;
    b.hitMask = 0xffu;
    b.impact = true;
    b.seed = 0x12345678u;
    b.auditX = 1.f;
    b.auditActive = true;
    b.debtX = -1.f;
    b.debtArmed = true;
    b.debtSettled = true;
    b.tapeZ[0] = 1.f;
    b.tapeActive = true;
    b.suctionX = 2.f;
    b.attacksInitiated = 5;
    b.damageDealt = 100;
  }
  return buildCensusHenModel(b, in.ticks, in.flash);
}
Model buildCaseGlassbeak(const BossInputs& in) {
  Glassbeak b{};
  b.state = in.state;
  b.x = in.x;
  b.z = in.z;
  b.height = in.h;
  b.directionX = in.dx;
  b.directionZ = in.dz;
  if (in.mutate) {
    b.attack = GlassAttack::ShatteredPath;
    b.timer = 7;
    b.elapsed = 99;
    b.target = 3;
    b.hitMask = 0xffu;
    b.impact = true;
    b.seed = 0x12345678u;
    b.sweepZ = 3.f;
    b.prismIndex = 2;
    b.shardX[0] = 1.f;
    b.shardBurst = true;
    b.suctionX = 2.f;
    b.attacksInitiated = 5;
    b.damageDealt = 100;
  }
  return buildGlassbeakModel(b, in.ticks, in.flash);
}
Model buildCaseRail(const BossInputs& in) {
  RailConductor b{};
  b.state = in.state;
  b.x = in.x;
  b.z = in.z;
  b.height = in.h;
  b.directionX = in.dx;
  b.directionZ = in.dz;
  if (in.mutate) {
    b.attack = RailAttack::MissedConnection;
    b.timer = 7;
    b.elapsed = 99;
    b.target = 3;
    b.hitMask = 0xffu;
    b.impact = true;
    b.seed = 0x12345678u;
    b.laneX[0] = 1.f;
    b.corridorX[0] = 0.f;
    b.corridorTargetX[1] = 0.f;
    b.strikeX = 1.f;
    b.strikeArmed = true;
    b.suctionX = 2.f;
    b.attacksInitiated = 5;
    b.damageDealt = 100;
  }
  return buildRailConductorModel(b, in.ticks, in.flash);
}
Model buildCaseBrine(const BossInputs& in) {
  BrineMatriarch b{};
  b.state = in.state;
  b.x = in.x;
  b.z = in.z;
  b.height = in.h;
  b.directionX = in.dx;
  b.directionZ = in.dz;
  if (in.mutate) {
    b.attack = BrineAttack::FloatingIslands;
    b.timer = 7;
    b.elapsed = 99;
    b.target = 3;
    b.hitMask = 0xffu;
    b.impact = true;
    b.seed = 0x12345678u;
    b.sweepX = 3.f;
    b.poolX = 1.f;
    b.scoopArmed = true;
    b.islandX[0] = 1.f;
    b.suctionX = 2.f;
    b.attacksInitiated = 5;
    b.damageDealt = 100;
  }
  return buildBrineMatriarchModel(b, in.ticks, in.flash);
}
Model buildCaseChalk(const BossInputs& in) {
  ChalkComb b{};
  b.state = in.state;
  b.x = in.x;
  b.z = in.z;
  b.height = in.h;
  b.directionX = in.dx;
  b.directionZ = in.dz;
  if (in.mutate) {
    b.attack = ChalkAttack::ProofByContradiction;
    b.timer = 7;
    b.elapsed = 99;
    b.target = 3;
    b.hitMask = 0xffu;
    b.impact = true;
    b.seed = 0x12345678u;
    b.laneX0 = 1.f;
    b.thirdX = 1.f;
    b.loopX = 1.f;
    b.stepX[0] = 1.f;
    b.falseStep = 2;
    b.suctionX = 2.f;
    b.attacksInitiated = 5;
    b.damageDealt = 100;
  }
  return buildChalkCombModel(b, in.ticks, in.flash);
}
Model buildCaseLattice(const BossInputs& in) {
  LatticeBantam b{};
  b.state = in.state;
  b.x = in.x;
  b.z = in.z;
  b.height = in.h;
  b.directionX = in.dx;
  b.directionZ = in.dz;
  if (in.mutate) {
    b.attack = LatticeAttack::ToleranceStack;
    b.timer = 7;
    b.elapsed = 99;
    b.target = 3;
    b.hitMask = 0xffu;
    b.impact = true;
    b.seed = 0x12345678u;
    b.beamX[0] = 1.f;
    b.loadBeam = 2;
    b.chainX = 0.f;
    b.zoneX[0] = 1.f;
    b.suctionX = 2.f;
    b.attacksInitiated = 5;
    b.damageDealt = 100;
  }
  return buildLatticeBantamModel(b, in.ticks, in.flash);
}
Model buildCaseBlizzard(const BossInputs& in) {
  BlizzardBroody b{};
  b.state = in.state;
  b.x = in.x;
  b.z = in.z;
  b.height = in.h;
  b.directionX = in.dx;
  b.directionZ = in.dz;
  if (in.mutate) {
    b.attack = BlizzardAttack::IceShear;
    b.timer = 7;
    b.elapsed = 99;
    b.target = 3;
    b.hitMask = 0xffu;
    b.impact = true;
    b.seed = 0x12345678u;
    b.packX = 1.f;
    b.whiteX = 1.f;
    b.whiteoutDissipated = true;
    b.shearX = 1.f;
    b.suctionX = 2.f;
    b.attacksInitiated = 5;
    b.damageDealt = 100;
  }
  return buildBlizzardBroodyModel(b, in.ticks, in.flash);
}
Model buildCaseOrchard(const BossInputs& in) {
  OrchardHen b{};
  b.state = in.state;
  b.x = in.x;
  b.z = in.z;
  b.height = in.h;
  b.directionX = in.dx;
  b.directionZ = in.dz;
  if (in.mutate) {
    b.attack = OrchardAttack::SeedExchange;
    b.timer = 7;
    b.elapsed = 99;
    b.target = 3;
    b.hitMask = 0xffu;
    b.impact = true;
    b.seed = 0x12345678u;
    b.rootX[0] = 1.f;
    b.harvestX = 1.f;
    b.harvestRadius = 3.f;
    b.seedX[0] = 1.f;
    b.suctionX = 2.f;
    b.attacksInitiated = 5;
    b.damageDealt = 100;
  }
  return buildOrchardHenModel(b, in.ticks, in.flash);
}
Model buildCaseChimney(const BossInputs& in) {
  ChimneyRooster b{};
  b.state = in.state;
  b.x = in.x;
  b.z = in.z;
  b.height = in.h;
  b.directionX = in.dx;
  b.directionZ = in.dz;
  if (in.mutate) {
    b.attack = ChimneyAttack::FlueReversal;
    b.timer = 7;
    b.elapsed = 99;
    b.target = 3;
    b.hitMask = 0xffu;
    b.impact = true;
    b.seed = 0x12345678u;
    b.curtainX = 0.f;
    b.draftX = 1.f;
    b.flueX = 1.f;
    b.suctionX = 2.f;
    b.attacksInitiated = 5;
    b.damageDealt = 100;
  }
  return buildChimneyRoosterModel(b, in.ticks, in.flash);
}
Model buildCaseBellringer(const BossInputs& in) {
  Bellringer b{};
  b.state = in.state;
  b.x = in.x;
  b.z = in.z;
  b.height = in.h;
  b.directionX = in.dx;
  b.directionZ = in.dz;
  if (in.mutate) {
    b.attack = BellringerAttack::ResonantFloor;
    b.timer = 7;
    b.elapsed = 99;
    b.target = 3;
    b.hitMask = 0xffu;
    b.impact = true;
    b.seed = 0x12345678u;
    b.waveRadius = 3.f;
    b.silenceX = 1.f;
    b.floorX = 1.f;
    b.suctionX = 2.f;
    b.attacksInitiated = 5;
    b.damageDealt = 100;
  }
  return regionalModelsC::buildBellringerModel(b, in.ticks, in.flash);
}
Model buildCaseArchivist(const BossInputs& in) {
  ArchivistChick b{};
  b.state = in.state;
  b.x = in.x;
  b.z = in.z;
  b.height = in.h;
  b.directionX = in.dx;
  b.directionZ = in.dz;
  if (in.mutate) {
    b.attack = ArchivistAttack::RevisedEdition;
    b.timer = 7;
    b.elapsed = 99;
    b.target = 3;
    b.hitMask = 0xffu;
    b.impact = true;
    b.seed = 0x12345678u;
    b.footX = 1.f;
    b.noteX = 1.f;
    b.revX = 1.f;
    b.suctionX = 2.f;
    b.attacksInitiated = 5;
    b.damageDealt = 100;
  }
  return regionalModelsC::buildArchivistChickModel(b, in.ticks, in.flash);
}
Model buildCaseBroker(const BossInputs& in) {
  BrothBroker b{};
  b.state = in.state;
  b.x = in.x;
  b.z = in.z;
  b.height = in.h;
  b.directionX = in.dx;
  b.directionZ = in.dz;
  if (in.mutate) {
    b.attack = BrothBrokerAttack::LiquidityCrisis;
    b.timer = 7;
    b.elapsed = 99;
    b.target = 3;
    b.hitMask = 0xffu;
    b.impact = true;
    b.seed = 0x12345678u;
    b.marginX = 1.f;
    b.haltX = 1.f;
    b.crisisX = 1.f;
    b.suctionX = 2.f;
    b.attacksInitiated = 5;
    b.damageDealt = 100;
  }
  return regionalModelsC::buildBrothBrokerModel(b, in.ticks, in.flash);
}
Model buildCaseLantern(const BossInputs& in) {
  LanternFowl b{};
  b.state = in.state;
  b.x = in.x;
  b.z = in.z;
  b.height = in.h;
  b.directionX = in.dx;
  b.directionZ = in.dz;
  if (in.mutate) {
    b.attack = LanternFowlAttack::FinalIllumination;
    b.timer = 7;
    b.elapsed = 99;
    b.target = 3;
    b.hitMask = 0xffu;
    b.impact = true;
    b.seed = 0x12345678u;
    b.judgeX = 1.f;
    b.pathX = 1.f;
    b.pathDirX = 1.f;
    b.illumX = 1.f;
    b.suctionX = 2.f;
    b.attacksInitiated = 5;
    b.damageDealt = 100;
  }
  return regionalModelsC::buildLanternFowlModel(b, in.ticks, in.flash);
}
Model buildCaseChashu(const BossInputs& in) {
  ChashuEmperor b{};
  b.state = in.state;
  b.x = in.x;
  b.z = in.z;
  b.height = in.h;
  b.directionX = in.dx;
  b.directionZ = in.dz;
  if (in.mutate) {
    b.attack = ChashuAttack::RollingRoast;
    b.timer = 7;
    b.elapsed = 99;
    b.target = 3;
    b.hitMask = 0xffu;
    b.impact = true;
    b.seed = 0x12345678u;
    b.heat = 3;
    b.impactX = 1.f;
    b.impactMarked = true;
    b.rollX = 1.f;
    b.suctionX = 2.f;
    b.attacksInitiated = 5;
    b.damageDealt = 100;
  }
  return regionalModelsC::buildChashuEmperorModel(b, in.ticks, in.flash);
}
Model buildCaseTonkotsu(const BossInputs& in) {
  TonkotsuTitan b{};
  b.state = in.state;
  b.x = in.x;
  b.z = in.z;
  b.height = in.h;
  b.directionX = in.dx;
  b.directionZ = in.dz;
  if (in.mutate) {
    b.attack = TonkotsuAttack::EmulsionFailure;
    b.timer = 7;
    b.elapsed = 99;
    b.target = 3;
    b.hitMask = 0xffu;
    b.impact = true;
    b.seed = 0x12345678u;
    b.emulsion = EmulsionState::Separating;
    b.attackEmulsion = EmulsionState::Unstable;
    b.separatingTicks = 240;
    b.cageX = 1.f;
    b.cageActive = true;
    b.cageWeakAngle = 90;
    b.slickX[0] = 1.f;
    b.slickCount = 3;
    b.slickActive = true;
    b.suctionX = 2.f;
    b.attacksInitiated = 5;
    b.damageDealt = 100;
    b.separationsForced = 2;
  }
  return regionalModelsC::buildTonkotsuTitanModel(b, in.ticks, in.flash);
}
Model buildCaseTruffle(const BossInputs& in) {
  TruffleTyrant b{};
  b.state = in.state;
  b.x = in.x;
  b.z = in.z;
  b.height = in.h;
  b.directionX = in.dx;
  b.directionZ = in.dz;
  if (in.mutate) {
    b.attack = TruffleAttack::CriticsRejection;
    b.timer = 7;
    b.elapsed = 99;
    b.target = 3;
    b.hitMask = 0xffu;
    b.impact = true;
    b.seed = 0x12345678u;
    b.plateX = 1.f;
    b.plateMarked = true;
    b.trial = TrialState::Judged;
    b.trialReal = 1;
    b.trialX[0] = 1.f;
    b.trialSteam[0] = true;
    b.trialCorrect = true;
    b.nextAttackSpoiled = true;
    b.nextAttackHastened = true;
    b.attackSpoiled = true;
    b.judgment = CriticsJudgment::Approval;
    b.suctionX = 2.f;
    b.attacksInitiated = 5;
    b.damageDealt = 100;
    b.trialsPresented = 3;
  }
  return regionalModelsC::buildTruffleTyrantModel(b, in.ticks, in.flash);
}
Model buildCaseGolden(const BossInputs& in) {
  GoldenChicken b{};
  b.state = in.state;
  b.x = in.x;
  b.z = in.z;
  b.height = in.h;
  b.directionX = in.dx;
  b.directionZ = in.dz;
  b.phase = in.phase;
  b.enraged = in.enraged;
  b.selfStunned = in.selfStunned;
  if (in.mutate) {
    b.attack = BossAttack::Dive;
    b.timer = 7;
    b.elapsed = 99;
    b.target = 3;
    b.hitMask = 0xffu;
    b.ringDodgeMask = 0xffu;
    b.ordinary = true;
    b.seed = 0x12345678u;
    b.transitionTo = 2;
    b.velX = 1.f;
    b.velZ = -1.f;
    b.rebounds = 3;
    b.wallCooldown = 5;
    b.lastTarget = 2;
    b.targetStreak = 4;
    b.comboCooldown = 9;
    b.chainCount = 2;
    b.telegraphBonus = 3;
    b.timesTargeted[0] = 7;
    b.closeTicks[1] = 8;
    b.dodgedLast[0] = true;
    b.comboNext = BossAttack::Fire;
    b.comboPending = true;
    b.lastAttack = BossAttack::Scream;
    b.screamSecond = true;
    b.orbitAngle[0] = 1.f;
    b.orbitTimer = 9;
    b.mark2X[0] = 1.f;
    b.markCount = 3;
    b.hazardX[0] = 1.f;
    b.hazardTimer[0] = 9;
    b.hazardActive[0] = true;
    b.hazardPoison[0] = true;
    b.hazardFresh[0] = true;
    b.poisonPoolPlanted = true;
    b.feintX[0] = 1.f;
    b.frenzyX = 1.f;
    b.frenzyIndex = 2;
    b.spiralAngle = 1.f;
    b.spiralPX = 1.f;
    b.pinballArmed = true;
    b.pinballRebounds = 2;
    b.telemetry.attacksInitiated = 9;
    b.damageDealt = 100;
    b.suctionX = 2.f;
    b.orbActive = true;
    b.orbX = 1.f;
    b.orbLife = 9;
    b.impact = true;
    b.ringImpact = true;
    b.blackHoleActive = true;
    b.blackHoleX = 1.f;
    b.volley[0].active = true;
    b.volley[0].x = 1.f;
    b.volleyTargets = 3;
    b.volleyRotation = 2;
    b.fireballs[0].active = true;
    b.fireballs[0].x = 1.f;
    b.flightX = 1.f;
    b.markX = 1.f;
  }
  return buildChickenModel(b, in.targetHealth, in.ticks, in.flash, in.bar, 600);
}
Model buildCaseSusano(const BossInputs& in) {
  SusanoChicken b{};
  b.state = in.state;
  b.x = in.x;
  b.z = in.z;
  b.height = in.h;
  b.directionX = in.dx;
  b.directionZ = in.dz;
  b.stage = in.phase;
  b.enraged = in.enraged;
  if (in.mutate) {
    const auto atks = SusanoChicken::stageAttacks(2);
    b.attack = atks[1];
    b.timer = 7;
    b.elapsed = 99;
    b.target = 3;
    b.hitMask = 0xffu;
    b.impact = true;
    b.seed = 0x12345678u;
    b.markX = 1.f;
    b.markR = 3.f;
    b.sweepZ = 1.f;
    b.sweepAttack = true;
    b.transitionTo = 3;
    b.attacksInitiated = 5;
    b.damageDealt = 100;
  }
  return buildSusanoModel(b, in.ticks, in.flash);
}

const std::array<BossCase, 19> kCases = {{
    {"kettle_warden", 0, &buildCaseKettle, 24, false},
    {"census_hen", 1, &buildCaseCensus, 26, false},
    {"glassbeak", 2, &buildCaseGlassbeak, 22, false},
    {"rail_conductor", 3, &buildCaseRail, 25, false},
    {"brine_matriarch", 4, &buildCaseBrine, 27, false},
    {"chalk_comb", 5, &buildCaseChalk, 21, false},
    {"lattice_bantam", 6, &buildCaseLattice, 23, false},
    {"blizzard_broody", 7, &buildCaseBlizzard, 19, false},
    {"orchard_hen", 8, &buildCaseOrchard, 20, false},
    {"chimney_rooster", 9, &buildCaseChimney, 22, false},
    {"bellringer", 10, &buildCaseBellringer, 12, false},
    {"archivist_chick", 11, &buildCaseArchivist, 14, false},
    {"broth_broker", 12, &buildCaseBroker, 13, false},
    {"lantern_fowl", 13, &buildCaseLantern, 12, false},
    {"golden_chicken", 14, &buildCaseGolden, 16, true},
    {"chashu_emperor", 15, &buildCaseChashu, 21, false},
    {"tonkotsu_titan", 16, &buildCaseTonkotsu, 16, false},
    {"truffle_tyrant", 17, &buildCaseTruffle, 14, false},
    {"susano_chicken", 18, &buildCaseSusano, 20, true},
}};
// Expected part count at default inputs. Only the Golden
// varies by phase (phase 2 adds six flame parts).
int expectedPartsFor(const BossCase& c, int phase) {
  if (c.bossId == 14 && phase == 2) return c.expectedParts + 6;
  return c.expectedParts;
}
std::vector<int> phasesFor(const BossCase& c) {
  if (c.bossId == 14) return {1, 2, 3};
  if (c.bossId == 18) return {1, 2, 3, 4, 5};
  return {1};
}

// ---- Section 1: input surface ------------------------------------
// Mutating every non-input field leaves the model bit-identical.
// Positive controls: changing a real input (ticks for a moving
// boss, state for a telegraph reader, flash) changes the model,
// so the mutation check is not vacuously true.
void sectionInputSurface() {
  for (const auto& c : kCases) {
    for (int ph : phasesFor(c)) {
      BossInputs in{};
      in.phase = ph;
      const Model base = c.build(in);
      require(base.parts.size() == static_cast<std::size_t>(expectedPartsFor(c, ph)),
              "section 1: unexpected default part count");
      BossInputs mutated = in;
      mutated.mutate = true;
      const Model alt = c.build(mutated);
      require(modelsBitEqual(base, alt), "section 1: non-input mutation changed the model");
    }
  }
  // Positive controls: a moving boss changes with ticks.
  {
    BossInputs a{};
    a.ticks = 600;
    BossInputs b{};
    b.ticks = 601;
    require(!modelsBitEqual(buildCaseKettle(a), buildCaseKettle(b)),
            "section 1 control: kettle must move with ticks");
  }
  // A telegraph reader changes with state.
  {
    BossInputs a{};
    BossInputs b{};
    b.state = BossState::Telegraph;
    require(!modelsBitEqual(buildCaseLantern(a), buildCaseLantern(b)),
            "section 1 control: lantern must change with telegraph");
  }
  // Flash changes a model.
  {
    BossInputs a{};
    BossInputs b{};
    b.flash = 0.5f;
    require(!modelsBitEqual(buildCaseCensus(a), buildCaseCensus(b)),
            "section 1 control: census must change with flash");
  }
  std::cout << "section 1: input surface proven for all 19 bosses x "
               "phases/stages; non-input fields ignored, controls live\n";
}

// ---- Section 2: full state sweep ---------------------------------
// Expected moving-part counts, from the builder source, per
// variant and state. Variant order: the 17 regionals, then
// Golden phases 1..3, then Susano stages 1..5. State order:
// Approach, Telegraph, Execute, Recovery, Defeated, Flight,
// Transition.
struct Variant {
  const BossCase* c;
  int phase;
};
std::vector<Variant> allVariants() {
  std::vector<Variant> out;
  for (const auto& c : kCases)
    for (int ph : phasesFor(c)) out.push_back({&c, ph});
  return out;
}
const std::array<std::array<int, 7>, 25> kExpectedMoving = {{
    {{1, 1, 1, 1, 1, 1, 1}},  // kettle
    {{0, 0, 0, 0, 0, 0, 0}},  // census
    {{3, 3, 3, 3, 3, 3, 3}},  // glassbeak
    {{0, 0, 0, 0, 0, 0, 0}},  // rail
    {{0, 0, 0, 0, 0, 0, 0}},  // brine
    {{0, 0, 0, 0, 0, 0, 0}},  // chalk
    {{0, 0, 0, 0, 0, 0, 0}},  // lattice
    {{3, 3, 3, 3, 3, 3, 3}},  // blizzard
    {{0, 0, 0, 0, 0, 0, 0}},  // orchard
    {{2, 2, 2, 2, 2, 2, 2}},  // chimney
    {{0, 2, 3, 0, 0, 0, 0}},  // bellringer
    {{0, 0, 0, 0, 0, 0, 0}},  // archivist
    {{2, 2, 2, 2, 2, 2, 2}},  // broker
    {{0, 0, 0, 0, 0, 0, 0}},  // lantern
    {{2, 2, 2, 2, 2, 2, 2}},  // golden p1
    {{8, 8, 8, 8, 8, 8, 8}},  // golden p2
    {{0, 0, 0, 0, 0, 0, 0}},  // golden p3
    {{0, 0, 0, 0, 0, 0, 0}},  // chashu
    {{3, 3, 3, 3, 3, 3, 3}},  // tonkotsu
    {{2, 2, 2, 2, 2, 2, 2}},  // truffle
    {{0, 0, 0, 0, 0, 0, 0}},  // susano s1
    {{0, 0, 0, 0, 0, 0, 0}},  // susano s2
    {{0, 0, 0, 0, 0, 0, 0}},  // susano s3
    {{0, 0, 0, 0, 0, 0, 0}},  // susano s4
    {{0, 0, 0, 0, 0, 0, 0}},  // susano s5
}};
std::map<std::string, std::set<std::size_t>> gMovingUnion;
std::map<std::string, std::map<std::size_t, BossMotionKind>> gMotionKinds;

void sectionStateSweep() {
  const auto variants = allVariants();
  require(variants.size() == 25, "section 2: variant count");
  const std::array<std::pair<int, int>, 3> tickPairs = {
      std::make_pair(600, 601), std::make_pair(601, 602), std::make_pair(1000, 1001)};
  for (std::size_t vi = 0; vi < variants.size(); vi++) {
    const Variant& v = variants[vi];
    std::set<std::size_t> unionMoving;
    std::map<std::size_t, BossMotionKind> kinds;
    for (std::size_t si = 0; si < kAllStates.size(); si++) {
      for (const auto& pr : tickPairs) {
        BossInputs a{};
        a.phase = v.phase;
        a.state = kAllStates[si];
        a.ticks = pr.first;
        BossInputs b = a;
        b.ticks = pr.second;
        const Model ma = v.c->build(a);
        const Model mb = v.c->build(b);
        require(ma.parts.size() == mb.parts.size(), "section 2: part count changed with ticks");
        int moving = 0;
        for (std::size_t i = 0; i < ma.parts.size(); i++) {
          const BossMotionKind k = classifyPartMotion(ma.parts[i].mesh, mb.parts[i].mesh).kind;
          if (k != BossMotionKind::Static) {
            moving++;
            unionMoving.insert(i);
            auto it = kinds.find(i);
            if (it == kinds.end())
              kinds[i] = k;
            else
              require(it->second == k, "section 2: motion kind of a part changed across ticks");
            // A moving part keeps its vertex count (translation
            // or scale, never a topology change).
            require(ma.parts[i].mesh.vertices.size() == mb.parts[i].mesh.vertices.size(),
                    "section 2: moving part changed vertex count");
          }
        }
        require(moving == kExpectedMoving[vi][si], "section 2: moving count mismatch");
      }
      // Colors never move with ticks at fixed flash: any part
      // whose vertices are static must be fully bit-equal, and
      // moving parts must keep their colors.
      {
        BossInputs a{};
        a.phase = v.phase;
        a.state = kAllStates[si];
        a.ticks = 600;
        BossInputs b = a;
        b.ticks = 601;
        const Model ma = v.c->build(a);
        const Model mb = v.c->build(b);
        for (std::size_t i = 0; i < ma.parts.size(); i++) {
          require(ma.parts[i].r == mb.parts[i].r && ma.parts[i].g == mb.parts[i].g &&
                      ma.parts[i].b == mb.parts[i].b,
                  "section 2: color changed with ticks at fixed flash");
        }
      }
    }
    const std::string key = std::string(v.c->name) + "/p" + std::to_string(v.phase);
    gMovingUnion[key] = unionMoving;
    gMotionKinds[key] = kinds;
    std::cout << "sweep " << key << ": moving parts";
    for (const auto& kv : kinds)
      std::cout << " #" << kv.first << "=" << motionName(kv.second);
    std::cout << "\n";
  }
  // Self-stun adds exactly three orbiting star parts to the
  // Golden in every phase (TranslateXZ), on top of the base set.
  for (int ph = 1; ph <= 3; ph++) {
    BossInputs a{};
    a.phase = ph;
    a.ticks = 600;
    BossInputs b = a;
    b.selfStunned = true;
    const Model ma = buildCaseGolden(a);
    const Model mb = buildCaseGolden(b);
    require(mb.parts.size() == ma.parts.size() + 3, "section 2: stun must add 3 star parts");
    BossInputs c = b;
    c.ticks = 601;
    const Model mc = buildCaseGolden(c);
    int moving = 0;
    for (std::size_t i = 0; i < mb.parts.size(); i++) {
      if (classifyPartMotion(mb.parts[i].mesh, mc.parts[i].mesh).kind != BossMotionKind::Static) moving++;
    }
    const int baseMoving = kExpectedMoving[14 + (ph - 1)][0];
    require(moving == baseMoving + 3, "section 2: stunned moving count");
    // The stars are the last three parts before the bar (bar off
    // here), and they orbit in X/Z.
    for (std::size_t i = mb.parts.size() - 3; i < mb.parts.size(); i++)
      require(classifyPartMotion(mb.parts[i].mesh, mc.parts[i].mesh).kind == BossMotionKind::TranslateXZ,
              "section 2: stun stars must orbit in X/Z");
  }
  std::cout << "section 2: 25 variants x 7 states x 3 tick pairs swept; "
               "moving table pinned\n";
}

// ---- Section 3: periods ------------------------------------------
// A motion with integer period P repeats exactly after P ticks.
// Bounded check: P in {1..720} for the periodic movers; the
// unbounded-tick movers must have NO period in 1..720.
int findPeriod(const BossCase& c, int phase, BossState state, int ticks, int maxP) {
  BossInputs base{};
  base.phase = phase;
  base.state = state;
  base.ticks = ticks;
  const Model m0 = c.build(base);
  for (int p = 1; p <= maxP; p++) {
    BossInputs alt = base;
    alt.ticks = ticks + p;
    if (modelsBitEqual(m0, c.build(alt))) return p;
  }
  return 0;
}
void sectionPeriods() {
  // Kettle steam wisp: sin over ticks % 60.
  require(findPeriod(kCases[0], 1, BossState::Approach, 600, 720) == 60,
          "section 3: kettle period must be 60");
  // Glassbeak: orbit ticks % 90 and bob ticks % 40 => lcm 360.
  require(findPeriod(kCases[2], 1, BossState::Approach, 600, 720) == 360,
          "section 3: glassbeak period must be 360");
  // Golden flap: sin over ticks % 120.
  require(findPeriod(kCases[14], 1, BossState::Approach, 600, 720) == 120,
          "section 3: golden phase 1 period must be 120");
  // Golden flames: (ticks % 60) sway and (ticks % 40) bob, plus
  // the 120 flap => lcm 120.
  require(findPeriod(kCases[14], 2, BossState::Approach, 600, 720) == 120,
          "section 3: golden phase 2 period must be 120");
  // Golden stunned stars: ticks % 90 orbit; phase 3 has no other
  // motion, so the stunned phase-3 model repeats at 90.
  {
    BossInputs base{};
    base.phase = 3;
    base.selfStunned = true;
    base.ticks = 600;
    const Model m0 = buildCaseGolden(base);
    int found = 0;
    for (int p = 1; p <= 720; p++) {
      BossInputs alt = base;
      alt.ticks = 600 + p;
      if (modelsBitEqual(m0, buildCaseGolden(alt))) {
        found = p;
        break;
      }
    }
    require(found == 90, "section 3: golden stun-star period must be 90");
  }
  // Unbounded-tick movers: no period in 1..720.
  require(findPeriod(kCases[7], 1, BossState::Approach, 600, 720) == 0,
          "section 3: blizzard must have no small integer period");
  require(findPeriod(kCases[9], 1, BossState::Approach, 600, 720) == 0,
          "section 3: chimney must have no small integer period");
  require(findPeriod(kCases[12], 1, BossState::Approach, 600, 720) == 0,
          "section 3: broker must have no small integer period");
  require(findPeriod(kCases[16], 1, BossState::Approach, 600, 720) == 0,
          "section 3: tonkotsu must have no small integer period");
  require(findPeriod(kCases[17], 1, BossState::Approach, 600, 720) == 0,
          "section 3: truffle must have no small integer period");
  // Bellringer Execute rings: sin over ticks * 0.3, unbounded.
  require(findPeriod(kCases[10], 1, BossState::Execute, 600, 720) == 0,
          "section 3: bellringer execute must have no small integer period");
  // Tick-free bosses repeat at period 1 trivially; pin two.
  require(findPeriod(kCases[1], 1, BossState::Approach, 600, 720) == 1,
          "section 3: census must be tick-free");
  require(findPeriod(kCases[18], 3, BossState::Approach, 600, 720) == 1,
          "section 3: susano must be tick-free");
  std::cout << "section 3: periods pinned (60/360/120/120/90); "
               "unbounded movers have no small period\n";
}

// ---- Section 4: height probe -------------------------------------
// Height response per part, holding everything else fixed.
// Kinds: rides +h, fixed, leg rule max(0, h - 0.22), other
// (flap-modulated wings). The series is built at ticks 601,
// where the Golden flap is nonzero: at ticks 600 the flap is
// exactly zero and the wings would (correctly) classify as
// riding. Every other part's height response is tick-independent,
// verified by the fixed-tick construction of the builders.
//
// Selection first: every dispatched builder validates the anime
// model against bounding-box SPAN bounds and falls back to the
// legacy builder when the span is out of range. Parts that stay
// fixed while the rest rides make the span grow with h, so the
// anime/legacy selection itself is height-dependent for five
// variants. The probe scans for each variant's selection
// boundary (first h, at 0.05 resolution, where the total vertex
// count differs from h = 0) and classifies height response
// strictly INSIDE the anime regime. The Golden phase-2 boundary
// is live at runtime (the bird flies to 2.2); the four regional
// boundaries are latent (regional height is always 0).
std::map<std::string, std::map<std::size_t, BossHeightKind>> gHeightKinds;
std::map<std::string, float> gBoundaries;  // -1: no boundary in [0, 2.2]
void sectionHeight() {
  // 4a: selection boundaries.
  for (const auto& v : allVariants()) {
    const std::string key = std::string(v.c->name) + "/p" + std::to_string(v.phase);
    BossInputs base{};
    base.phase = v.phase;
    base.ticks = 601;
    const std::size_t v0 = modelVerts(v.c->build(base));
    float boundary = -1.f;
    for (int i = 1; i <= 44; i++) {
      BossInputs in = base;
      in.h = static_cast<float>(i) * 0.05f;
      if (modelVerts(v.c->build(in)) != v0) {
        boundary = in.h;
        break;
      }
    }
    gBoundaries[key] = boundary;
    std::cout << "selection " << key << ": v0=" << v0 << " boundary=" << boundary << "\n";
  }
  const std::map<std::string, float> expectedBoundaries = {
      {"chalk_comb/p1", 0.35f},     {"blizzard_broody/p1", 0.35f},
      {"orchard_hen/p1", 0.35f},    {"chimney_rooster/p1", 0.45f},
      {"golden_chicken/p2", 1.85f},
  };
  for (const auto& v : allVariants()) {
    const std::string key = std::string(v.c->name) + "/p" + std::to_string(v.phase);
    auto it = expectedBoundaries.find(key);
    if (it != expectedBoundaries.end())
      require(std::fabs(gBoundaries[key] - it->second) < 1e-6f,
              "section 4a: selection boundary mismatch");
    else
      require(gBoundaries[key] < 0.f, "section 4a: unexpected selection boundary");
  }
  // 4b: height classification inside the anime regime. Probe
  // heights: 0, 0.1, and h2, where h2 = 1.0 unless the boundary
  // forces it lower (0.3 for the four group-B regionals: below
  // every boundary, above the 0.22 leg knee).
  for (const auto& v : allVariants()) {
    const std::string key = std::string(v.c->name) + "/p" + std::to_string(v.phase);
    const float h2 = gBoundaries[key] > 0.f && gBoundaries[key] < 1.0f ? 0.3f : 1.0f;
    const std::array<float, 3> heights = {0.f, 0.1f, h2};
    std::vector<Model> built;
    for (float h : heights) {
      BossInputs in{};
      in.phase = v.phase;
      in.h = h;
      in.ticks = 601;
      built.push_back(v.c->build(in));
    }
    // No builder changes part counts or colors with height, and
    // no builder changes vertex counts with height, inside one
    // selection regime.
    for (std::size_t i = 1; i < built.size(); i++) {
      require(built[i].parts.size() == built[0].parts.size(),
              "section 4: part count changed with height");
      for (std::size_t p = 0; p < built[0].parts.size(); p++) {
        require(built[i].parts[p].r == built[0].parts[p].r &&
                    built[i].parts[p].g == built[0].parts[p].g &&
                    built[i].parts[p].b == built[0].parts[p].b,
                "section 4: color changed with height");
        require(built[i].parts[p].mesh.vertices.size() ==
                    built[0].parts[p].mesh.vertices.size(),
                "section 4: vertex count changed with height");
      }
    }
    std::map<std::size_t, BossHeightKind> kinds;
    for (std::size_t p = 0; p < built[0].parts.size(); p++) {
      kinds[p] = classifyPartHeight(built[0].parts[p].mesh, built[1].parts[p].mesh,
                                    built[2].parts[p].mesh, 0.1f, h2);
    }
    gHeightKinds[key] = kinds;
    std::map<BossHeightKind, int> counts;
    for (const auto& kv : kinds) counts[kv.second]++;
    std::cout << "height " << key << ":";
    for (const auto& kv : counts) std::cout << " " << heightName(kv.first) << "=" << kv.second;
    std::cout << "\n";
  }
  // Expected height-kind multisets (part counts per kind).
  struct Expect {
    const char* key;
    int rides, fixed, leg, other;
  };
  const std::array<Expect, 25> expects = {{
      {"kettle_warden/p1", 24, 0, 0, 0},     {"census_hen/p1", 26, 0, 0, 0},
      {"glassbeak/p1", 22, 0, 0, 0},         {"rail_conductor/p1", 25, 0, 0, 0},
      {"brine_matriarch/p1", 27, 0, 0, 0},   {"chalk_comb/p1", 19, 2, 0, 0},
      {"lattice_bantam/p1", 23, 0, 0, 0},    {"blizzard_broody/p1", 17, 2, 0, 0},
      {"orchard_hen/p1", 18, 2, 0, 0},       {"chimney_rooster/p1", 20, 2, 0, 0},
      {"bellringer/p1", 12, 0, 0, 0},        {"archivist_chick/p1", 14, 0, 0, 0},
      {"broth_broker/p1", 13, 0, 0, 0},      {"lantern_fowl/p1", 12, 0, 0, 0},
      {"golden_chicken/p1", 12, 0, 2, 2},    {"golden_chicken/p2", 12, 6, 2, 2},
      {"golden_chicken/p3", 14, 0, 2, 0},    {"chashu_emperor/p1", 21, 0, 0, 0},
      {"tonkotsu_titan/p1", 16, 0, 0, 0},    {"truffle_tyrant/p1", 14, 0, 0, 0},
      {"susano_chicken/p1", 14, 4, 2, 0},    {"susano_chicken/p2", 18, 0, 2, 0},
      {"susano_chicken/p3", 18, 0, 2, 0},    {"susano_chicken/p4", 18, 0, 2, 0},
      {"susano_chicken/p5", 15, 3, 2, 0},
  }};
  for (const auto& e : expects) {
    const auto& kinds = gHeightKinds[e.key];
    std::map<BossHeightKind, int> counts;
    for (const auto& kv : kinds) counts[kv.second]++;
    require(counts[BossHeightKind::RidesHeight] == e.rides, "section 4: rides count");
    require(counts[BossHeightKind::Fixed] == e.fixed, "section 4: fixed count");
    require(counts[BossHeightKind::LegResponse] == e.leg, "section 4: leg count");
    require(counts[BossHeightKind::Other] == e.other, "section 4: other count");
  }
  // The Golden wings' Other kind is exactly the flap rule:
  // wing Y offset = h + sin((ticks % 120) * .55) * (h > .1 ? .4 : .05).
  // The amplitude step sits strictly above h = 0.1 (at exactly
  // 0.1 the low amplitude applies), so compare h = 0.1 against
  // h = 0.2. The wing part is taken from the measured moving
  // set, not a hardcoded index.
  {
    const auto& moving = gMovingUnion["golden_chicken/p1"];
    require(moving.size() == 2, "section 4: golden p1 must have 2 flapping parts");
    const std::size_t wingPart = *moving.begin();
    const float flap = std::sin(0.55f);  // ticks 601: 601 % 120 == 1
    auto wingY = [&](float h, int ticks) {
      BossInputs in{};
      in.phase = 1;
      in.h = h;
      in.ticks = ticks;
      const Model m = buildCaseGolden(in);
      return m.parts[wingPart].mesh.vertices[0].y;
    };
    const float dStep = wingY(0.2f, 601) - wingY(0.1f, 601);
    const float dHigh = wingY(2.2f, 601) - wingY(1.0f, 601);
    // Step: dh 0.1 + flap * (0.4 - 0.05); high step: dh 1.2,
    // flap amplitude equal at both ends.
    require(std::fabs(dStep - (0.1f + flap * 0.35f)) < 1e-5f,
            "section 4: golden flap amplitude step above h=0.1");
    require(std::fabs(dHigh - 1.2f) < 1e-5f, "section 4: golden flap rides at high h");
    // At ticks 600 the flap is zero and wings ride exactly.
    require(std::fabs((wingY(2.2f, 600) - wingY(0.f, 600)) - 2.2f) < 1e-5f,
            "section 4: golden wings ride +h when flap is zero");
  }
  // Leg extension: the leg rule max(0, h - 0.22) holds out to
  // the top of the anime regime: legs gain exactly (hHi - 1.0)
  // between h = 1.0 and hHi, with X/Z bit-identical. For Golden
  // phase 2 the anime regime ends at 1.85, so hHi = 1.5 there.
  for (int bossId : {14, 18}) {
    const BossCase& c = kCases[static_cast<std::size_t>(bossId)];
    for (int ph : phasesFor(c)) {
      const std::string key = std::string(c.name) + "/p" + std::to_string(ph);
      const float hHi = (bossId == 14 && ph == 2) ? 1.5f : 2.2f;
      BossInputs lo{};
      lo.phase = ph;
      lo.h = 1.0f;
      lo.ticks = 601;
      BossInputs hi = lo;
      hi.h = hHi;
      const Model mLo = c.build(lo);
      const Model mHi = c.build(hi);
      for (const auto& kv : gHeightKinds[key]) {
        if (kv.second != BossHeightKind::LegResponse) continue;
        const auto& a = mLo.parts[kv.first];
        const auto& b = mHi.parts[kv.first];
        for (std::size_t i = 0; i < a.mesh.vertices.size(); i++) {
          require(a.mesh.vertices[i].x == b.mesh.vertices[i].x &&
                      a.mesh.vertices[i].z == b.mesh.vertices[i].z,
                  "section 4: leg X/Z must be height-independent");
          require(std::fabs((b.mesh.vertices[i].y - a.mesh.vertices[i].y) - (hHi - 1.0f)) < 1e-5f,
                  "section 4: leg must gain exactly hHi - 1.0");
        }
      }
    }
  }
  std::cout << "section 4: selection boundaries pinned; height "
               "response pinned for all 25 variants; flap amplitude "
               "rule and leg extension verified\n";
}


// ---- Section 5: facing probe -------------------------------------
// Regionals: direction is ignored (bit-identical across facings).
// Golden/Susano: direction rotates rigidly about Y (Y coordinates
// unchanged, radial distances preserved, and the rotated model
// equals the zero-facing model rotated by yaw within 1e-5).
void sectionFacing() {
  const std::array<std::pair<float, float>, 4> facings = {
      std::make_pair(0.f, 1.f), std::make_pair(1.f, 0.f), std::make_pair(-0.6f, 0.8f),
      std::make_pair(0.f, -1.f)};
  for (const auto& v : allVariants()) {
    BossInputs base{};
    base.phase = v.phase;
    base.ticks = 600;
    const Model m0 = v.c->build(base);
    for (const auto& f : facings) {
      BossInputs in = base;
      in.dx = f.first;
      in.dz = f.second;
      const Model m = v.c->build(in);
      require(m.parts.size() == m0.parts.size(), "section 5: part count changed with facing");
      if (!v.c->rotates) {
        require(modelsBitEqual(m0, m), "section 5: regional must ignore direction");
      } else {
        // Y unchanged, colors unchanged, vertex counts unchanged,
        // and each vertex keeps its distance from the Y axis.
        for (std::size_t p = 0; p < m0.parts.size(); p++) {
          const auto& a = m0.parts[p];
          const auto& b = m.parts[p];
          require(a.r == b.r && a.g == b.g && a.b == b.b,
                  "section 5: color changed with facing");
          require(a.mesh.vertices.size() == b.mesh.vertices.size(),
                  "section 5: vertex count changed with facing");
          for (std::size_t i = 0; i < a.mesh.vertices.size(); i++) {
            const auto& va = a.mesh.vertices[i];
            const auto& vb = b.mesh.vertices[i];
            require(va.y == vb.y, "section 5: rotation must preserve Y");
            const float ra = va.x * va.x + va.z * va.z;
            const float rb = vb.x * vb.x + vb.z * vb.z;
            require(std::fabs(ra - rb) < 1e-4f, "section 5: rotation must preserve radius");
          }
        }
        // Rotation equivalence, per part: rotating the
        // zero-facing model by yaw = atan2(dx, dz) reproduces
        // the faced model within 1e-5 (place() rotates by
        // exactly that yaw). The exception is parts placed
        // absolutely, which must be bit-identical across
        // facings: since the Amaterasu shroud (Boss 2026-11-16)
        // the phase-2 flames rotate with facing like every
        // other part, so in these builds (calm, bar off) no part
        // takes the absolute branch; the guard below stays for
        // any future absolute part.
        const float yaw = std::atan2(f.first, f.second);
        const float c = std::cos(yaw);
        const float s = std::sin(yaw);
        for (std::size_t p = 0; p < m0.parts.size(); p++) {
          float maxDev = 0.f;
          bool bitIdentical = true;
          for (std::size_t i = 0; i < m0.parts[p].mesh.vertices.size(); i++) {
            const auto& va = m0.parts[p].mesh.vertices[i];
            const auto& vb = m.parts[p].mesh.vertices[i];
            if (va.x != vb.x || va.y != vb.y || va.z != vb.z || va.nx != vb.nx ||
                va.ny != vb.ny || va.nz != vb.nz)
              bitIdentical = false;
            const float rx = va.x * c + va.z * s;
            const float rz = -va.x * s + va.z * c;
            maxDev = std::max(maxDev, std::fabs(rx - vb.x));
            maxDev = std::max(maxDev, std::fabs(rz - vb.z));
            const float rnx = va.nx * c + va.nz * s;
            const float rnz = -va.nx * s + va.nz * c;
            maxDev = std::max(maxDev, std::fabs(rnx - vb.nx));
            maxDev = std::max(maxDev, std::fabs(rnz - vb.nz));
          }
          if (maxDev < 1e-5f) continue;
          require(bitIdentical, "section 5: part must rotate or stay absolute");
          require(v.c->bossId == 14 && v.phase == 2 && p < 6,
                  "section 5: only phase-2 flames may be absolute");
        }
      }
    }
  }
  // Degenerate direction (0, 0): Golden/Susano fall back to +z,
  // bit-identical to the (0, 1) build.
  for (int bossId : {14, 18}) {
    const BossCase& c = kCases[static_cast<std::size_t>(bossId)];
    for (int ph : phasesFor(c)) {
      BossInputs a{};
      a.phase = ph;
      a.ticks = 600;
      BossInputs b = a;
      b.dx = 0.f;
      b.dz = 0.f;
      require(modelsBitEqual(c.build(a), c.build(b)),
              "section 5: degenerate direction must equal +z");
    }
  }
  // Stun stars and the health bar are absolute too: bit-identical
  // across facings (stars orbit in world space, the bar hangs
  // above the boss centre). Both are non-core draws, so their
  // facing is (0, 0) in the resident design.
  for (int ph = 1; ph <= 3; ph++) {
    BossInputs a{};
    a.phase = ph;
    a.ticks = 600;
    a.selfStunned = true;
    a.bar = true;
    BossInputs b = a;
    b.dx = 1.f;
    b.dz = 0.f;
    const Model m0 = buildCaseGolden(a);
    const Model m1 = buildCaseGolden(b);
    require(m0.parts.size() == m1.parts.size(), "section 5: stunned part count");
    // Last 5 parts: 3 stars then the 2-part bar.
    for (std::size_t i = m0.parts.size() - 5; i < m0.parts.size(); i++)
      require(partBitEqual(m0.parts[i], m1.parts[i]),
              "section 5: stars and bar must ignore facing");
  }
  std::cout << "section 5: regionals ignore direction; Golden/Susano "
               "rotate rigidly about Y\n";
}

// ---- Section 6: flash probe --------------------------------------
// Hit flash changes colors only, never vertices, on all 19
// bosses. Every part either recolors under flash, is saturated
// white (all channels 1.0, so the flash formula is the identity),
// or is a Golden part the per-part flash() lambda never touches
// (eyes, flames, stars, health bar). Eleven distinct flash
// steps produce eleven distinct models per variant, so the
// quantized flash key is exact, not approximate.
bool partSaturated(const ModelPart& p) {
  return p.r >= 1.f - 1e-6f && p.g >= 1.f - 1e-6f && p.b >= 1.f - 1e-6f;
}
std::set<std::size_t> goldenExclusions(int phase, bool stunned, bool bar, std::size_t parts) {
  std::set<std::size_t> out;
  if (phase == 2) {
    for (std::size_t i = 0; i < 6; i++) out.insert(i);  // flames
    out.insert(9);
    out.insert(10);  // eyes
  } else {
    out.insert(3);
    out.insert(4);  // eyes
  }
  std::size_t tail = parts;
  if (bar) {
    out.insert(tail - 1);
    out.insert(tail - 2);
    tail -= 2;
  }
  if (stunned) {
    out.insert(tail - 1);
    out.insert(tail - 2);
    out.insert(tail - 3);
  }
  return out;
}
void sectionFlash() {
  const std::array<int, 19> expectedSaturated = {
      0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 3, 1, 0};
  for (const auto& v : allVariants()) {
    BossInputs base{};
    base.phase = v.phase;
    base.ticks = 600;
    const Model m0 = v.c->build(base);
    BossInputs flashed = base;
    flashed.flash = 0.5f;
    const Model m1 = v.c->build(flashed);
    require(m0.parts.size() == m1.parts.size(), "section 6: part count changed with flash");
    int saturated = 0;
    int recolored = 0;
    for (std::size_t i = 0; i < m0.parts.size(); i++) {
      require(partVertsBitEqual(m0.parts[i], m1.parts[i]),
              "section 6: vertices changed with flash");
      const bool sameColor = m0.parts[i].r == m1.parts[i].r && m0.parts[i].g == m1.parts[i].g &&
                             m0.parts[i].b == m1.parts[i].b;
      if (sameColor) {
        if (partSaturated(m0.parts[i]))
          saturated++;
        else
          require(v.c->bossId == 14, "section 6: non-saturated part kept its color");
      } else {
        recolored++;
      }
    }
    if (v.c->bossId != 14) {
      require(saturated == expectedSaturated[static_cast<std::size_t>(v.c->bossId)],
              "section 6: saturated-white part count");
      require(recolored + saturated == static_cast<int>(m0.parts.size()),
              "section 6: every part accounted for");
    }
    require(recolored > 0, "section 6: flash must recolor at least one part");
    // Eleven distinct flash steps, eleven distinct models.
    std::set<std::uint64_t> digests;
    for (int step = 0; step <= 10; step++) {
      BossInputs in = base;
      in.flash = bossFlashValue(step);
      digests.insert(modelDigest(v.c->build(in), {}));
    }
    require(digests.size() == 11, "section 6: flash steps must give 11 distinct models");
  }
  // Golden exclusions: verify by index and fixed color, in the
  // calm, enraged, stunned, and bar-shown forms.
  for (int ph = 1; ph <= 3; ph++) {
    for (bool stunned : {false, true}) {
      for (bool bar : {false, true}) {
        BossInputs base{};
        base.phase = ph;
        base.selfStunned = stunned;
        base.bar = bar;
        base.ticks = 600;
        const Model m0 = buildCaseGolden(base);
        const auto excl = goldenExclusions(ph, stunned, bar, m0.parts.size());
        BossInputs flashed = base;
        flashed.flash = 0.5f;
        const Model m1 = buildCaseGolden(flashed);
        for (std::size_t i = 0; i < m0.parts.size(); i++) {
          const bool sameColor = m0.parts[i].r == m1.parts[i].r &&
                                 m0.parts[i].g == m1.parts[i].g && m0.parts[i].b == m1.parts[i].b;
          if (excl.count(i) != 0) {
            require(sameColor, "section 6: golden excluded part must keep its color");
          } else if (!partSaturated(m0.parts[i])) {
            require(!sameColor, "section 6: golden non-excluded part must recolor");
          }
        }
        // Excluded parts carry their known fixed colors.
        for (std::size_t i : excl) {
          const auto& p = m0.parts[i];
          const bool eye = p.r == 0.03f && p.g == 0.03f && p.b == 0.03f;
          const bool flame = p.r == 0.05f && p.g == 0.02f && p.b == 0.06f;
          const bool star = p.r == 1.f && p.g == 1.f && p.b == 0.3f;
          const bool backing = p.r == 0.12f && p.g == 0.1f && p.b == 0.1f;
          const bool fill = p.r == 0.9f && p.g == 0.17f && p.b == 0.12f;
          require(eye || flame || star || backing || fill,
                  "section 6: golden excluded part must carry a known fixed color");
        }
      }
    }
  }
  std::cout << "section 6: flash is color-only on all 19 bosses; "
               "saturated/excluded parts pinned; 11 steps distinct\n";
}

// ---- Section 7: part counts and the health bar -------------------
// Part counts are constant across states, ticks, flash, height,
// and facing, except for the Golden's documented conditional
// parts: +1 hackle when enraged, +3 stars when stunned, +2 bar
// when shown. The bar is the last two parts; only the fill
// responds to targetHealth, as a width (scale) change.
void sectionCountsAndBar() {
  for (const auto& v : allVariants()) {
    BossInputs canonical{};
    canonical.phase = v.phase;
    canonical.ticks = 600;
    const std::size_t baseCount = v.c->build(canonical).parts.size();
    for (BossState s : kAllStates) {
      for (int ticks : {0, 600, 601, 100000}) {
        for (float flash : {0.f, 0.5f, 1.f}) {
          for (float h : {0.f, 2.2f}) {
            BossInputs in = canonical;
            in.state = s;
            in.ticks = ticks;
            in.flash = flash;
            in.h = h;
            in.dx = 1.f;
            in.dz = 0.f;
            require(v.c->build(in).parts.size() == baseCount,
                    "section 7: part count must be state/tick/flash/height/facing stable");
          }
        }
      }
    }
  }
  // Golden conditional-part formula, over the full grid.
  for (int ph = 1; ph <= 3; ph++) {
    BossInputs canonical{};
    canonical.phase = ph;
    canonical.ticks = 600;
    const std::size_t baseCount = buildCaseGolden(canonical).parts.size();
    for (bool enraged : {false, true}) {
      for (bool stunned : {false, true}) {
        for (bool bar : {false, true}) {
          BossInputs in = canonical;
          in.enraged = enraged;
          in.selfStunned = stunned;
          in.bar = bar;
          const std::size_t expect = baseCount + (enraged ? 1u : 0u) + (stunned ? 3u : 0u) +
                                     (bar ? 2u : 0u);
          require(buildCaseGolden(in).parts.size() == expect,
                  "section 7: golden conditional-part formula");
        }
      }
    }
  }
  // Bar structure: last two parts; backing fixed; fill width
  // follows frac = clamp(targetHealth / 600); non-bar parts
  // ignore targetHealth entirely.
  for (int ph = 1; ph <= 3; ph++) {
    BossInputs noBar{};
    noBar.phase = ph;
    noBar.ticks = 600;
    const Model plain = buildCaseGolden(noBar);
    auto barModel = [&](int hp) {
      BossInputs in = noBar;
      in.bar = true;
      in.targetHealth = hp;
      return buildCaseGolden(in);
    };
    const Model full = barModel(600);
    require(full.parts.size() == plain.parts.size() + 2, "section 7: bar adds two parts");
    for (std::size_t i = 0; i < plain.parts.size(); i++)
      require(partBitEqual(plain.parts[i], full.parts[i]),
              "section 7: bar must not affect other parts");
    const std::size_t backIdx = full.parts.size() - 2;
    const std::size_t fillIdx = full.parts.size() - 1;
    auto fillWidth = [&](const Model& m) {
      float lo = 1e9f, hi = -1e9f;
      for (const auto& vtx : m.parts[fillIdx].mesh.vertices) {
        lo = std::min(lo, vtx.x);
        hi = std::max(hi, vtx.x);
      }
      return hi - lo;
    };
    const Model half = barModel(300);
    const Model empty = barModel(0);
    const Model negative = barModel(-50);
    const Model over = barModel(601);
    require(partBitEqual(full.parts[backIdx], half.parts[backIdx]),
            "section 7: bar backing must ignore targetHealth");
    require(partBitEqual(full.parts[backIdx], empty.parts[backIdx]),
            "section 7: bar backing must ignore targetHealth");
    require(std::fabs(fillWidth(half) - 0.5f * fillWidth(full)) < 1e-4f,
            "section 7: half health must give half fill width");
    require(fillWidth(empty) < 1e-6f, "section 7: zero health must give zero fill width");
    require(partBitEqual(empty.parts[fillIdx], negative.parts[fillIdx]),
            "section 7: negative health must clamp like zero");
    require(partBitEqual(full.parts[fillIdx], over.parts[fillIdx]),
            "section 7: over-max health must clamp like full");
    require(classifyPartMotion(full.parts[fillIdx].mesh, half.parts[fillIdx].mesh).kind ==
                BossMotionKind::NonTranslation,
            "section 7: fill change must be a scale change, not a translation");
    // The bar rides height (it is drawn at 3.01 + h): classify
    // the backing and fill across h = 0, 0.1, 1.0.
    BossInputs bh0 = noBar;
    bh0.bar = true;
    bh0.h = 0.f;
    BossInputs bh01 = bh0;
    bh01.h = 0.1f;
    BossInputs bh10 = bh0;
    bh10.h = 1.0f;
    const Model bm0 = buildCaseGolden(bh0);
    const Model bm01 = buildCaseGolden(bh01);
    const Model bm10 = buildCaseGolden(bh10);
    require(classifyPartHeight(bm0.parts[backIdx].mesh, bm01.parts[backIdx].mesh,
                               bm10.parts[backIdx].mesh, 0.1f, 1.0f) ==
                BossHeightKind::RidesHeight,
            "section 7: bar backing must ride height");
    require(classifyPartHeight(bm0.parts[fillIdx].mesh, bm01.parts[fillIdx].mesh,
                               bm10.parts[fillIdx].mesh, 0.1f, 1.0f) ==
                BossHeightKind::RidesHeight,
            "section 7: bar fill must ride height");
  }
  std::cout << "section 7: part counts stable; golden conditional "
               "formula holds; bar is a 2-part scale change\n";
}

// ---- Section 8: key derivation and soundness ---------------------
// The static core of a variant is its parts minus the moving
// union (section 2) minus Golden extras (stars/bar, which sit
// past the canonical part count). The minimal slot key is
// derived by varying each candidate field alone at canonical
// pose, then verified by randomized sampling: equal key must
// give an identical core.
bool coreEqual(const Model& a, const Model& b, const std::set<std::size_t>& skip,
               std::size_t baseParts) {
  if (a.parts.size() < baseParts || b.parts.size() < baseParts) return false;
  for (std::size_t i = 0; i < baseParts; i++) {
    if (skip.count(i) != 0) continue;
    if (!partBitEqual(a.parts[i], b.parts[i])) return false;
  }
  return true;
}
std::uint64_t coreDigest(const Model& m, const std::set<std::size_t>& skip, std::size_t baseParts) {
  std::set<std::size_t> full = skip;
  for (std::size_t i = baseParts; i < m.parts.size(); i++) full.insert(i);
  return modelDigest(m, full);
}
// Ordering for BossCacheKey map use (the header defines == only).
struct KeyLess {
  bool operator()(const BossCacheKey& a, const BossCacheKey& b) const {
    if (a.boss != b.boss) return a.boss < b.boss;
    if (a.phase != b.phase) return a.phase < b.phase;
    if (a.telegraph != b.telegraph) return a.telegraph < b.telegraph;
    if (a.execute != b.execute) return a.execute < b.execute;
    if (a.enraged != b.enraged) return a.enraged < b.enraged;
    if (a.selfStunned != b.selfStunned) return a.selfStunned < b.selfStunned;
    if (a.barPresent != b.barPresent) return a.barPresent < b.barPresent;
    return a.flashStep < b.flashStep;
  }
};
struct DerivedKey {
  bool telegraph = false;
  bool execute = false;
  bool enraged = false;
  bool phase = false;
  bool flash = false;
};
std::map<std::string, DerivedKey> gDerivedKeys;
std::map<std::string, std::size_t> gBaseParts;
void sectionKeys() {
  // Expected telegraph sensitivity of the core (from the builder
  // source: windup/headDip readers whose telegraph response is
  // in a static part, plus Lantern's pupil radius).
  const std::set<int> telegraphSensitive = {0, 1, 3, 4, 5, 6, 7, 8, 9, 13, 14, 18};
  for (const auto& v : allVariants()) {
    const std::string key = std::string(v.c->name) + "/p" + std::to_string(v.phase);
    BossInputs canonical{};
    canonical.phase = v.phase;
    canonical.ticks = 600;
    const Model canon = v.c->build(canonical);
    const std::size_t baseParts = canon.parts.size();
    gBaseParts[key] = baseParts;
    const std::set<std::size_t>& skip = gMovingUnion[key];
    DerivedKey dk;
    // State partition: the five non-telegraph, non-execute
    // states share one core; Telegraph and Execute are tested
    // against it.
    const std::uint64_t dApproach = coreDigest(canon, skip, baseParts);
    for (BossState s :
         {BossState::Recovery, BossState::Defeated, BossState::Flight, BossState::Transition}) {
      BossInputs in = canonical;
      in.state = s;
      require(coreDigest(v.c->build(in), skip, baseParts) == dApproach,
              "section 8: non-telegraph states must share the core");
    }
    {
      BossInputs in = canonical;
      in.state = BossState::Telegraph;
      const bool differs = coreDigest(v.c->build(in), skip, baseParts) != dApproach;
      dk.telegraph = differs;
      require(differs == (telegraphSensitive.count(v.c->bossId) != 0),
              "section 8: telegraph sensitivity mismatch");
    }
    {
      BossInputs in = canonical;
      in.state = BossState::Execute;
      dk.execute = coreDigest(v.c->build(in), skip, baseParts) != dApproach;
      require(!dk.execute, "section 8: no core may depend on Execute");
    }
    // Enraged (Golden/Susano only; regionals have no such field).
    if (v.c->bossId == 14 || v.c->bossId == 18) {
      BossInputs in = canonical;
      in.enraged = true;
      dk.enraged = coreDigest(v.c->build(in), skip, baseParts) != dApproach;
      require(dk.enraged, "section 8: enraged must change the core");
    }
    // Flash: all 11 steps distinct on the core.
    {
      std::set<std::uint64_t> digests;
      for (int step = 0; step <= 10; step++) {
        BossInputs in = canonical;
        in.flash = bossFlashValue(step);
        digests.insert(coreDigest(v.c->build(in), skip, baseParts));
      }
      dk.flash = digests.size() == 11;
      require(dk.flash, "section 8: flash steps must give 11 distinct cores");
    }
    // Ticks: 24 tick values, one core.
    for (int ticks : {0, 1, 2, 3, 7, 13, 60, 61, 90, 120, 121, 180, 240, 300, 360, 361, 600, 601,
                      602, 1000, 1001, 12345, 65536, 100000}) {
      BossInputs in = canonical;
      in.ticks = ticks;
      require(coreDigest(v.c->build(in), skip, baseParts) == dApproach,
              "section 8: core must be tick-free");
    }
    // Golden negative controls: stun, bar, and targetHealth do
    // not touch the core.
    if (v.c->bossId == 14) {
      BossInputs stunned = canonical;
      stunned.selfStunned = true;
      require(coreEqual(canon, v.c->build(stunned), skip, baseParts),
              "section 8: stun must not touch the core");
      BossInputs barred = canonical;
      barred.bar = true;
      barred.targetHealth = 37;
      require(coreEqual(canon, v.c->build(barred), skip, baseParts),
              "section 8: bar must not touch the core");
    }
    gDerivedKeys[key] = dk;
  }
  // Phase/stage sensitivity: canonical cores across phases.
  for (int bossId : {14, 18}) {
    const BossCase& c = kCases[static_cast<std::size_t>(bossId)];
    std::set<std::uint64_t> digests;
    for (int ph : phasesFor(c)) {
      const std::string key = std::string(c.name) + "/p" + std::to_string(ph);
      BossInputs in{};
      in.phase = ph;
      in.ticks = 600;
      digests.insert(coreDigest(c.build(in), gMovingUnion[key], gBaseParts[key]));
      gDerivedKeys[key].phase = true;
    }
    require(digests.size() == phasesFor(c).size(),
            "section 8: phases/stages must give distinct cores");
  }
  // Sampling soundness: 48 pseudo-random states per variant;
  // equal minimal key => identical core.
  std::uint32_t rng = 0x9e3779b9u;
  auto nextRand = [&]() {
    rng = rng * 1664525u + 1013904223u;
    return rng;
  };
  for (const auto& v : allVariants()) {
    const std::string key = std::string(v.c->name) + "/p" + std::to_string(v.phase);
    const DerivedKey& dk = gDerivedKeys[key];
    const std::set<std::size_t>& skip = gMovingUnion[key];
    const std::size_t baseParts = gBaseParts[key];
    std::map<BossCacheKey, Model, KeyLess> seen;
    for (int sample = 0; sample < 48; sample++) {
      BossInputs in{};
      in.phase = v.phase;
      in.state = kAllStates[nextRand() % 7];
      in.ticks = static_cast<int>(nextRand() % 100000);
      const int step = static_cast<int>(nextRand() % 11);
      in.flash = bossFlashValue(step);
      in.enraged = (nextRand() % 2) == 0;
      in.selfStunned = (nextRand() % 2) == 0;
      in.bar = (nextRand() % 2) == 0;
      in.targetHealth = static_cast<int>(nextRand() % 700) - 50;
      BossCacheKey ck{};
      ck.boss = static_cast<std::uint8_t>(v.c->bossId);
      ck.phase = static_cast<std::uint8_t>(v.phase);
      ck.telegraph = dk.telegraph && in.state == BossState::Telegraph;
      ck.execute = dk.execute && in.state == BossState::Execute;
      ck.enraged = dk.enraged && in.enraged;
      ck.flashStep = static_cast<std::uint8_t>(dk.flash ? step : 0);
      // Fields the key omits must be inert: rebuild the same
      // sample with selfStunned/bar/targetHealth zeroed and
      // require the same core.
      const Model m = v.c->build(in);
      auto it = seen.find(ck);
      if (it == seen.end()) {
        seen[ck] = m;
      } else {
        require(coreEqual(it->second, m, skip, baseParts),
                "section 8: equal key must give an identical core");
      }
      BossInputs zeroed = in;
      zeroed.selfStunned = false;
      zeroed.bar = false;
      zeroed.targetHealth = 600;
      require(coreEqual(m, v.c->build(zeroed), skip, baseParts),
              "section 8: stun/bar/health must be inert on the core");
    }
  }
  for (const auto& v : allVariants()) {
    const std::string key = std::string(v.c->name) + "/p" + std::to_string(v.phase);
    const DerivedKey& dk = gDerivedKeys[key];
    std::cout << "key " << key << ": {boss";
    if (dk.phase) std::cout << ", phase";
    if (dk.telegraph) std::cout << ", telegraph";
    if (dk.execute) std::cout << ", execute";
    if (dk.enraged) std::cout << ", enraged";
    if (dk.flash) std::cout << ", flashStep";
    std::cout << "}\n";
  }
  std::cout << "section 8: minimal keys derived by single-field "
               "variation and verified by sampling\n";
}

struct MirrorVert {
  float x, y, z, nx, ny, nz;
};
MirrorVert mirrorPose(const MeshVertex& v, int tag, float ax, float ay, float az, float fx,
                      float fy) {
  float x = v.x, y = v.y, z = v.z, nx = v.nx, ny = v.ny, nz = v.nz;
  if (tag == 1 || tag >= 3) {
    const float fl = std::sqrt(fx * fx + fy * fy);
    if (fl > 0.001f) {
      const float c = fy / fl;
      const float s = fx / fl;
      const float rx = x * c + z * s;
      const float rz = -x * s + z * c;
      const float rnx = nx * c + nz * s;
      const float rnz = -nx * s + nz * c;
      x = rx;
      z = rz;
      nx = rnx;
      nz = rnz;
    }
  }
  x += ax;
  z += ay;
  if (tag == 1 || tag == 5 || tag == 6) y += az;
  return {x, y, z, nx, ny, nz};
}
// ---- Section 8b: the Golden phase-2 legacy regime --------------
// Above h = 1.85 the phase-2 dispatcher returns the legacy model
// (2220 verts, 22 parts: the Amaterasu shroud raised the legacy
// flame parts from 36 to 72 vertices each). The legacy regime is
// live at runtime: the bird flies to 2.2. This section proves
// the legacy regime has the same slot structure as the anime regime: the same
// moving set, the same key fields, the same height kinds, and a
// uniform application that reproduces the dispatched high-h
// builds from the legacy builder's h = 0 model. The slot key
// therefore gains one selection bit (anime vs legacy regime),
// determined by the dispatcher's existing validation, never by
// a hardcoded height.
Model buildLegacyGoldenP2(const BossInputs& in) {
  GoldenChicken b{};
  b.state = in.state;
  b.x = in.x;
  b.z = in.z;
  b.height = in.h;
  b.directionX = in.dx;
  b.directionZ = in.dz;
  b.phase = 2;
  b.enraged = in.enraged;
  b.selfStunned = in.selfStunned;
  return buildLegacyChickenModel(b, in.targetHealth, in.ticks, in.flash, in.bar, 600);
}
void sectionLegacyRegime() {
  // Regime sides: the dispatcher returns anime at 1.80 and
  // legacy at 1.85, and the 1.85 output is bit-identical to the
  // legacy builder evaluated directly.
  {
    BossInputs in{};
    in.phase = 2;
    in.ticks = 601;
    in.h = 1.80f;
    require(modelVerts(buildCaseGolden(in)) == 3708,
            "section 8b: dispatcher must return anime at h=1.80");
    in.h = 1.85f;
    const Model disp = buildCaseGolden(in);
    require(modelVerts(disp) == 2220, "section 8b: dispatcher must return legacy at h=1.85");
    require(modelsBitEqual(disp, buildLegacyGoldenP2(in)),
            "section 8b: dispatcher at 1.85 must equal the legacy builder");
  }
  // Moving set in the legacy regime: same 8 parts, same kinds.
  std::set<std::size_t> legacyMoving;
  {
    BossInputs a{};
    a.phase = 2;
    a.h = 2.2f;
    a.ticks = 600;
    BossInputs b = a;
    b.ticks = 601;
    const Model ma = buildCaseGolden(a);
    const Model mb = buildCaseGolden(b);
    require(ma.parts.size() == 22, "section 8b: legacy p2 must have 22 parts");
    for (std::size_t i = 0; i < ma.parts.size(); i++) {
      const BossMotionKind k =
          classifyPartMotion(ma.parts[i].mesh, mb.parts[i].mesh).kind;
      if (k != BossMotionKind::Static) {
        legacyMoving.insert(i);
        if (i < 6)
          require(k == BossMotionKind::TranslateXYZ, "section 8b: legacy flames must flicker in place");
        else
          require(k == BossMotionKind::TranslateY, "section 8b: legacy wings must flap");
      }
    }
    require(legacyMoving.size() == 8, "section 8b: legacy moving count");
    require(legacyMoving.count(15) != 0 && legacyMoving.count(16) != 0,
            "section 8b: legacy wings must be parts 15-16");
  }
  // Key sensitivity of the legacy core (direct legacy builds at
  // h = 0): telegraph, enraged, and flash matter; the other
  // states share one core; ticks do not touch the core.
  {
    BossInputs canonical{};
    canonical.phase = 2;
    canonical.ticks = 600;
    const Model canon = buildLegacyGoldenP2(canonical);
    const std::uint64_t d0 = coreDigest(canon, legacyMoving, 22);
    for (BossState st :
         {BossState::Recovery, BossState::Defeated, BossState::Flight, BossState::Transition}) {
      BossInputs in = canonical;
      in.state = st;
      require(coreDigest(buildLegacyGoldenP2(in), legacyMoving, 22) == d0,
              "section 8b: legacy non-telegraph states must share the core");
    }
    BossInputs tele = canonical;
    tele.state = BossState::Telegraph;
    require(coreDigest(buildLegacyGoldenP2(tele), legacyMoving, 22) != d0,
            "section 8b: legacy telegraph must change the core");
    BossInputs enr = canonical;
    enr.enraged = true;
    require(coreDigest(buildLegacyGoldenP2(enr), legacyMoving, 22) != d0,
            "section 8b: legacy enraged must change the core");
    std::set<std::uint64_t> digests;
    for (int step = 0; step <= 10; step++) {
      BossInputs in = canonical;
      in.flash = bossFlashValue(step);
      digests.insert(coreDigest(buildLegacyGoldenP2(in), legacyMoving, 22));
    }
    require(digests.size() == 11, "section 8b: legacy flash steps must give 11 cores");
    for (int ticks : {0, 1, 60, 120, 600, 601, 100000}) {
      BossInputs in = canonical;
      in.ticks = ticks;
      require(coreDigest(buildLegacyGoldenP2(in), legacyMoving, 22) == d0,
              "section 8b: legacy core must be tick-free");
    }
    // The legacy bar adds two parts and does not touch the core.
    BossInputs barred = canonical;
    barred.bar = true;
    barred.targetHealth = 37;
    const Model bm = buildLegacyGoldenP2(barred);
    require(bm.parts.size() == 24, "section 8b: legacy bar must add two parts");
    require(coreEqual(canon, bm, legacyMoving, 22),
            "section 8b: legacy bar must not touch the core");
  }
  // Height kinds in the legacy regime (direct legacy builds at
  // 0, 0.1, 1.0): flames fixed, legs leg-rule, rest rides.
  std::map<std::size_t, BossHeightKind> legacyKinds;
  {
    BossInputs b0{};
    b0.phase = 2;
    b0.ticks = 601;
    BossInputs b1 = b0;
    b1.h = 0.1f;
    BossInputs b2 = b0;
    b2.h = 1.0f;
    const Model m0 = buildLegacyGoldenP2(b0);
    const Model m1 = buildLegacyGoldenP2(b1);
    const Model m2 = buildLegacyGoldenP2(b2);
    std::map<BossHeightKind, int> counts;
    for (std::size_t i = 0; i < m0.parts.size(); i++) {
      legacyKinds[i] = classifyPartHeight(m0.parts[i].mesh, m1.parts[i].mesh, m2.parts[i].mesh,
                                          0.1f, 1.0f);
      counts[legacyKinds[i]]++;
    }
    require(counts[BossHeightKind::RidesHeight] == 12, "section 8b: legacy rides count");
    require(counts[BossHeightKind::Fixed] == 6, "section 8b: legacy fixed count");
    require(counts[BossHeightKind::LegResponse] == 2, "section 8b: legacy leg count");
    require(counts[BossHeightKind::Other] == 2, "section 8b: legacy other count");
  }
  // Mirror: the legacy h = 0 model, posed by the tag/uniform
  // scheme, reproduces the dispatched builds at 1.85, 2.0, 2.2.
  {
    BossInputs localIn{};
    localIn.phase = 2;
    localIn.ticks = 600;
    const Model localModel = buildLegacyGoldenP2(localIn);
    float worstDev = 0.f;
    for (const auto& f : {std::make_pair(0.f, 1.f), std::make_pair(1.f, 0.f)}) {
      for (float h : {1.85f, 2.0f, 2.2f}) {
        for (const auto& pos : {std::make_pair(0.f, 0.f), std::make_pair(2.5f, -1.5f)}) {
          BossInputs direct = localIn;
          direct.x = pos.first;
          direct.z = pos.second;
          direct.h = h;
          direct.dx = f.first;
          direct.dz = f.second;
          const Model directModel = buildCaseGolden(direct);
          require(directModel.parts.size() == 22, "section 8b: dispatched legacy part count");
          for (std::size_t pIdx = 0; pIdx < 22; pIdx++) {
            if (legacyMoving.count(pIdx) != 0) continue;
            const BossHeightKind hk = legacyKinds[pIdx];
            const int tag = hk == BossHeightKind::Fixed ? 7 : 1;
            const float az =
                hk == BossHeightKind::LegResponse ? std::max(0.f, h - 0.22f) : h;
            const auto& lp = localModel.parts[pIdx];
            const auto& dp = directModel.parts[pIdx];
            require(lp.mesh.vertices.size() == dp.mesh.vertices.size(),
                    "section 8b: legacy vertex count changed with pose");
            for (std::size_t i = 0; i < lp.mesh.vertices.size(); i++) {
              const MirrorVert mv = mirrorPose(lp.mesh.vertices[i], tag, pos.first, pos.second,
                                               az, f.first, f.second);
              const auto& dv = dp.mesh.vertices[i];
              worstDev = std::max(worstDev, std::fabs(mv.x - dv.x));
              worstDev = std::max(worstDev, std::fabs(mv.y - dv.y));
              worstDev = std::max(worstDev, std::fabs(mv.z - dv.z));
              worstDev = std::max(worstDev, std::fabs(mv.nx - dv.nx));
              worstDev = std::max(worstDev, std::fabs(mv.ny - dv.ny));
              worstDev = std::max(worstDev, std::fabs(mv.nz - dv.nz));
            }
          }
        }
      }
    }
    require(worstDev < 1e-5f, "section 8b: legacy mirror must match the dispatched build");
    std::cout << "section 8b: legacy regime verified (mirror max dev " << worstDev << ")\n";
  }
}

// ---- Section 9: uniform equivalence and residency ---------------
// The shader tag-1/tag-7 application of the local core must
// reproduce the direct world build within 1e-5: the mirror is a
// transcription of the gfx.h RESIDENT_ACTORS tag block (rotate
// for tags 1 and >= 3, translate actor.xy always, actor.z in Y
// only for tags 1/5/6). Tag assignment follows the height kind:
// rides -> tag 1 with actor.z = h; fixed -> tag 7; leg -> tag 1
// with actor.z = max(0, h - 0.22). Regionals use a zero facing
// uniform (they ignore direction); Golden/Susano use the facing.
void sectionMirrorAndResidency() {
  float worstDev = 0.f;
  const std::array<std::pair<float, float>, 3> facings = {
      std::make_pair(0.f, 1.f), std::make_pair(1.f, 0.f), std::make_pair(-0.6f, 0.8f)};
  // Mirror heights stay inside the anime regime: 0, 0.1, and the
  // top of the regime (2.2, or just below the boundary).
  const std::array<std::pair<float, float>, 2> positions = {std::make_pair(0.f, 0.f),
                                                            std::make_pair(2.5f, -1.5f)};
  for (const auto& v : allVariants()) {
    const std::string key = std::string(v.c->name) + "/p" + std::to_string(v.phase);
    const std::set<std::size_t>& skip = gMovingUnion[key];
    const std::size_t baseParts = gBaseParts[key];
    // No core part may carry the Other height kind: wings are
    // moving parts and are excluded from the core.
    for (const auto& kv : gHeightKinds[key]) {
      if (kv.first < baseParts && skip.count(kv.first) == 0)
        require(kv.second != BossHeightKind::Other, "section 9: core part has Other height kind");
    }
    BossInputs local{};
    local.phase = v.phase;
    local.ticks = 600;
    const Model localModel = v.c->build(local);
    const float hMax = gBoundaries[key] > 0.f ? gBoundaries[key] - 0.05f : 2.2f;
    const std::array<float, 3> heights = {0.f, 0.1f, hMax};
    for (const auto& f : facings) {
      for (float h : heights) {
        for (const auto& pos : positions) {
          BossInputs direct = local;
          direct.x = pos.first;
          direct.z = pos.second;
          direct.h = h;
          direct.dx = f.first;
          direct.dz = f.second;
          const Model directModel = v.c->build(direct);
          const float fx = v.c->rotates ? f.first : 0.f;
          const float fy = v.c->rotates ? f.second : 0.f;
          for (std::size_t p = 0; p < baseParts; p++) {
            if (skip.count(p) != 0) continue;
            const BossHeightKind hk = gHeightKinds[key][p];
            const int tag = hk == BossHeightKind::Fixed ? 7 : 1;
            const float az =
                hk == BossHeightKind::LegResponse ? std::max(0.f, h - 0.22f) : h;
            const auto& lp = localModel.parts[p];
            const auto& dp = directModel.parts[p];
            require(lp.mesh.vertices.size() == dp.mesh.vertices.size(),
                    "section 9: vertex count changed with pose");
            for (std::size_t i = 0; i < lp.mesh.vertices.size(); i++) {
              const MirrorVert mv =
                  mirrorPose(lp.mesh.vertices[i], tag, pos.first, pos.second, az, fx, fy);
              const auto& dv = dp.mesh.vertices[i];
              worstDev = std::max(worstDev, std::fabs(mv.x - dv.x));
              worstDev = std::max(worstDev, std::fabs(mv.y - dv.y));
              worstDev = std::max(worstDev, std::fabs(mv.z - dv.z));
              worstDev = std::max(worstDev, std::fabs(mv.nx - dv.nx));
              worstDev = std::max(worstDev, std::fabs(mv.ny - dv.ny));
              worstDev = std::max(worstDev, std::fabs(mv.nz - dv.nz));
            }
          }
        }
      }
    }
    // Second key, one pose: Telegraph + flash step 5.
    {
      BossInputs localKey = local;
      localKey.state = BossState::Telegraph;
      localKey.flash = bossFlashValue(5);
      const Model lm = v.c->build(localKey);
      BossInputs directKey = localKey;
      directKey.x = 2.5f;
      directKey.z = -1.5f;
      directKey.h = hMax;
      directKey.dx = 1.f;
      directKey.dz = 0.f;
      const Model dm = v.c->build(directKey);
      const float fx = v.c->rotates ? 1.f : 0.f;
      const float fy = v.c->rotates ? 0.f : 0.f;
      for (std::size_t p = 0; p < baseParts; p++) {
        if (skip.count(p) != 0) continue;
        const BossHeightKind hk = gHeightKinds[key][p];
        const int tag = hk == BossHeightKind::Fixed ? 7 : 1;
        const float az =
            hk == BossHeightKind::LegResponse ? std::max(0.f, hMax - 0.22f) : hMax;
        for (std::size_t i = 0; i < lm.parts[p].mesh.vertices.size(); i++) {
          const MirrorVert mv =
              mirrorPose(lm.parts[p].mesh.vertices[i], tag, 2.5f, -1.5f, az, fx, fy);
          const auto& dv = dm.parts[p].mesh.vertices[i];
          worstDev = std::max(worstDev, std::fabs(mv.x - dv.x));
          worstDev = std::max(worstDev, std::fabs(mv.y - dv.y));
          worstDev = std::max(worstDev, std::fabs(mv.z - dv.z));
        }
      }
    }
    // Shade range: the tag encode needs base shade in [0, 1].
    float shadeLo = 1e9f, shadeHi = -1e9f;
    for (const auto& part : localModel.parts)
      for (const auto& vtx : part.mesh.vertices) {
        shadeLo = std::min(shadeLo, vtx.shade);
        shadeHi = std::max(shadeHi, vtx.shade);
      }
    require(shadeLo >= 0.f && shadeHi <= 1.f, "section 9: vertex shade must be in [0, 1]");
    std::cout << "shade " << key << ": [" << shadeLo << ", " << shadeHi << "]\n";
  }
  require(worstDev < 1e-5f, "section 9: uniform application must match the direct build");
  std::cout << "section 9: mirror max deviation " << worstDev << " (bound 1e-5)\n";
}

// Offset-sharing groups: moving parts that share one uniform
// triple across three tick pairs share one dynamic draw.
// Non-translation parts are stream-rebuilt, never slotted.
std::map<std::string, int> gDynamicGroups;
std::map<std::string, int> gStreamParts;
void sectionDrawSplit() {
  const std::array<std::pair<int, int>, 3> pairs = {
      std::make_pair(600, 601), std::make_pair(601, 602), std::make_pair(1000, 1001)};
  for (const auto& v : allVariants()) {
    const std::string key = std::string(v.c->name) + "/p" + std::to_string(v.phase);
    const std::set<std::size_t>& moving = gMovingUnion[key];
    // Per part: first state where it moves, and its delta triple
    // there. Non-translation parts go to the stream set.
    std::map<std::size_t, std::array<std::array<float, 3>, 3>> deltas;
    std::set<std::size_t> stream;
    for (std::size_t part : moving) {
      bool found = false;
      for (BossState s : kAllStates) {
        if (found) break;
        std::array<std::array<float, 3>, 3> triple{};
        bool movesHere = false;
        BossMotionKind kind = BossMotionKind::Static;
        for (std::size_t pi = 0; pi < pairs.size(); pi++) {
          BossInputs a{};
          a.phase = v.phase;
          a.state = s;
          a.ticks = pairs[pi].first;
          BossInputs b = a;
          b.ticks = pairs[pi].second;
          const Model ma = v.c->build(a);
          const Model mb = v.c->build(b);
          kind = classifyPartMotion(ma.parts[part].mesh, mb.parts[part].mesh).kind;
          if (kind != BossMotionKind::Static) movesHere = true;
          const auto& va = ma.parts[part].mesh.vertices[0];
          const auto& vb = mb.parts[part].mesh.vertices[0];
          triple[pi] = {vb.x - va.x, vb.y - va.y, vb.z - va.z};
        }
        if (movesHere) {
          found = true;
          if (kind == BossMotionKind::NonTranslation)
            stream.insert(part);
          else
            deltas[part] = triple;
        }
      }
      require(found, "section 9b: moving part must move in some state");
    }
    // Group translation parts by equal delta triples.
    std::vector<std::vector<std::size_t>> groups;
    for (const auto& kv : deltas) {
      bool placed = false;
      for (auto& g : groups) {
        const auto& ref = deltas[g[0]];
        bool equal = true;
        for (std::size_t pi = 0; pi < pairs.size() && equal; pi++)
          for (int axis = 0; axis < 3; axis++)
            if (std::fabs(kv.second[pi][static_cast<std::size_t>(axis)] -
                          ref[pi][static_cast<std::size_t>(axis)]) > 1e-5f)
              equal = false;
        if (equal) {
          g.push_back(kv.first);
          placed = true;
          break;
        }
      }
      if (!placed) groups.push_back({kv.first});
    }
    gDynamicGroups[key] = static_cast<int>(groups.size());
    gStreamParts[key] = static_cast<int>(stream.size());
    std::cout << "split " << key << ": " << groups.size() << " dynamic groups, " << stream.size()
              << " stream parts\n";
  }
  // Pinned group counts, from the measured sharing.
  const std::map<std::string, std::pair<int, int>> expects = {
      {"kettle_warden/p1", {1, 0}},     {"census_hen/p1", {0, 0}},
      {"glassbeak/p1", {3, 0}},         {"rail_conductor/p1", {0, 0}},
      {"brine_matriarch/p1", {0, 0}},   {"chalk_comb/p1", {0, 0}},
      {"lattice_bantam/p1", {0, 0}},    {"blizzard_broody/p1", {3, 0}},
      {"orchard_hen/p1", {0, 0}},       {"chimney_rooster/p1", {2, 0}},
      {"bellringer/p1", {1, 3}},        {"archivist_chick/p1", {0, 0}},
      {"broth_broker/p1", {1, 0}},      {"lantern_fowl/p1", {0, 0}},
      {"golden_chicken/p1", {1, 0}},    {"golden_chicken/p2", {7, 0}},
      {"golden_chicken/p3", {0, 0}},    {"chashu_emperor/p1", {0, 0}},
      {"tonkotsu_titan/p1", {1, 0}},    {"truffle_tyrant/p1", {0, 2}},
      {"susano_chicken/p1", {0, 0}},    {"susano_chicken/p2", {0, 0}},
      {"susano_chicken/p3", {0, 0}},    {"susano_chicken/p4", {0, 0}},
      {"susano_chicken/p5", {0, 0}},
  };
  for (const auto& e : expects) {
    require(gDynamicGroups[e.first] == e.second.first, "section 9b: dynamic group count");
    require(gStreamParts[e.first] == e.second.second, "section 9b: stream part count");
  }
  // Residency table: core verts/bytes and slot draws.
  std::size_t maxCoreVerts = 0;
  for (const auto& v : allVariants()) {
    const std::string key = std::string(v.c->name) + "/p" + std::to_string(v.phase);
    BossInputs in{};
    in.phase = v.phase;
    in.ticks = 600;
    const Model m = v.c->build(in);
    std::size_t coreVerts = 0, dynVerts = 0;
    bool hasLegs = false;
    for (std::size_t p = 0; p < m.parts.size(); p++) {
      if (gMovingUnion[key].count(p) != 0)
        dynVerts += m.parts[p].mesh.vertices.size();
      else
        coreVerts += m.parts[p].mesh.vertices.size();
      if (gHeightKinds[key][p] == BossHeightKind::LegResponse) hasLegs = true;
    }
    maxCoreVerts = std::max(maxCoreVerts, coreVerts);
    const int slotDraws = 1 + (hasLegs ? 1 : 0) + gDynamicGroups[key];
    std::cout << "residency " << key << ": core " << coreVerts << " verts (" << coreVerts * 60
              << " B), dynamic " << dynVerts << " verts, slot draws " << slotDraws << "\n";
  }
  std::cout << "section 9b: largest core " << maxCoreVerts << " verts ("
            << maxCoreVerts * 60 << " B); one 65536-vert slot holds any boss core\n";
  require(maxCoreVerts < 65536, "section 9b: every core must fit one slot");
}

}  // namespace

int main() {
  sectionInputSurface();
  sectionStateSweep();
  sectionPeriods();
  sectionHeight();
  sectionFacing();
  sectionFlash();
  sectionCountsAndBar();
  sectionKeys();
  sectionLegacyRegime();
  sectionMirrorAndResidency();
  sectionDrawSplit();
  std::cout << "mathadv_boss_sweep: " << checks << " checks passed\n";
  return 0;
}
