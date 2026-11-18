// boss_build_bench.cpp - per-frame CPU cost of each boss model builder, on the device.
// Built by tools/bench/run-boss-bench.sh with the engine's own compile flags and run over adb.
// Prints, per boss: vertices built per frame and the mean build time across 600 animation ticks.
#include <chrono>
#include <cstdio>
#include "gameplay/mesh.h"
#include "gameplay/models.h"
#include "gameplay/bosses/regional_models_a.h"
#include "gameplay/bosses/regional_models_b.h"
#include "gameplay/bosses/regional_models_c.h"
#include "gameplay/bosses/susano_model.h"
using namespace ramen;
static std::size_t vertexCount(const Model& m) { std::size_t n=0; for (const auto& p : m.parts) n += p.mesh.vertices.size(); return n; }
static volatile std::size_t sink;
template<class F> static void bench(const char* name, F build) {
  for (int t = 0; t < 60; ++t) sink = vertexCount(build(t)); // warm up
  std::size_t verts = 0, parts = 0;
  const auto t0 = std::chrono::steady_clock::now();
  for (int t = 0; t < 600; ++t) { const Model m = build(t); verts = vertexCount(m); parts = m.parts.size(); sink = verts; }
  const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count() / 600.0;
  std::printf("%-16s parts %4zu  vertices %6zu  build_us %8.1f\n", name, parts, verts, us);
}
int main() {
  bench("GoldenChicken", [](int t){ GoldenChicken b; return buildChickenModel(b,600,t,0.f,true); });
  bench("KettleWarden", [](int t){ KettleWarden b; return buildKettleWardenModel(b,t); });
  bench("CensusHen", [](int t){ CensusHen b; return buildCensusHenModel(b,t); });
  bench("Glassbeak", [](int t){ Glassbeak b; return buildGlassbeakModel(b,t); });
  bench("RailConductor", [](int t){ RailConductor b; return buildRailConductorModel(b,t); });
  bench("BrineMatriarch", [](int t){ BrineMatriarch b; return buildBrineMatriarchModel(b,t); });
  bench("ChalkComb", [](int t){ ChalkComb b; return buildChalkCombModel(b,t); });
  bench("LatticeBantam", [](int t){ LatticeBantam b; return buildLatticeBantamModel(b,t); });
  bench("BlizzardBroody", [](int t){ BlizzardBroody b; return buildBlizzardBroodyModel(b,t); });
  bench("OrchardHen", [](int t){ OrchardHen b; return buildOrchardHenModel(b,t); });
  bench("ChimneyRooster", [](int t){ ChimneyRooster b; return buildChimneyRoosterModel(b,t); });
  bench("Bellringer", [](int t){ Bellringer b; return regionalModelsC::buildBellringerModel(b,t); });
  bench("ArchivistChick", [](int t){ ArchivistChick b; return regionalModelsC::buildArchivistChickModel(b,t); });
  bench("BrothBroker", [](int t){ BrothBroker b; return regionalModelsC::buildBrothBrokerModel(b,t); });
  bench("LanternFowl", [](int t){ LanternFowl b; return regionalModelsC::buildLanternFowlModel(b,t); });
  bench("ChashuEmperor", [](int t){ ChashuEmperor b; return regionalModelsC::buildChashuEmperorModel(b,t); });
  bench("TonkotsuTitan", [](int t){ TonkotsuTitan b; return regionalModelsC::buildTonkotsuTitanModel(b,t); });
  bench("TruffleTyrant", [](int t){ TruffleTyrant b; return regionalModelsC::buildTruffleTyrantModel(b,t); });
  bench("SusanoChicken", [](int t){ SusanoChicken b; return buildSusanoModel(b,t); });
}
