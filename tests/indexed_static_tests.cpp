// RT-11 (B): lossless static indexing + existing compact-vertex error bounds.
// HOST ONLY. Packs the static scene models the way GpuScene::packStaticParts
// does (compactFromLit per vertex), indexes them with buildStaticIndex, checks
// that expanding the indices reproduces the packed list byte for byte, and
// measures the max error the EXISTING 32-byte compaction already introduces
// (no new quantization is added by indexing).
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "gameplay/tensor_g5_engine.h"
#include "gameplay/actor_pose.h"
using GpuVertex = ramen::g5::CompactLitVertex;
#include "gameplay/indexed_static.h"
#include "gameplay/environment.h"
#include "gameplay/models.h"
#include "gameplay/polish_kit.h"
#include "gameplay/scenes/canal_scene.h"
#include "gameplay/scenes/common_scene.h"
#include "gameplay/scenes/kelley_scene.h"
#include "gameplay/scenes/lake_scene.h"
#include "gameplay/scenes/market_scene.h"
#include "gameplay/scenes/norwich_scene.h"
#include "gameplay/scenes/portland_scene.h"
#include "gameplay/scenes/southbridge_scene.h"
#include "gameplay/scenes/technocopia_scene.h"

static int checks = 0, failures = 0;
static void require(bool v, const char* what) {
  ++checks;
  if (!v) { ++failures; std::printf("FAIL: %s\n", what); }
}

struct Totals { std::size_t verts = 0, unique = 0; };

static void checkModel(const char* name, const ramen::Model& m, Totals& all, double& maxPos, double& maxNrmDeg, double& maxUv, double& maxCol) {
  std::vector<GpuVertex> packed;
  double pos = 0, nrm = 0, uv = 0, col = 0;
  for (const auto& part : m.parts) {
    const float slot = static_cast<float>(part.textureSlot);
    for (const auto& v : part.mesh.vertices) {
      const auto c = ramen::g5::compactFromLit(v.x, v.y, v.z, v.nx, v.ny, v.nz, part.r, part.g, part.b, v.shade, v.u, v.v, slot, part.roughness, part.metalness);
      packed.push_back(c);
      pos = std::max({pos, double(std::fabs(c.x - v.x)), double(std::fabs(c.y - v.y)), double(std::fabs(c.z - v.z))});
      float dx, dy, dz;
      ramen::g5::decodeOctNormal(c.octNx, c.octNy, dx, dy, dz);
      const float len = std::sqrt(v.nx * v.nx + v.ny * v.ny + v.nz * v.nz);
      if (len > 1e-6f) {
        const float dl = std::sqrt(dx * dx + dy * dy + dz * dz);
        double d = (dx * v.nx + dy * v.ny + dz * v.nz) / (dl * len);
        d = std::max(-1.0, std::min(1.0, d));
        nrm = std::max(nrm, std::acos(d) * 180.0 / 3.14159265358979323846);
      }
      const double du = std::fabs(double(c.u) / 65535.0 * 4.0 - std::clamp(v.u * 0.25f, 0.f, 1.f) * 4.0);
      const double dv = std::fabs(double(c.v) / 65535.0 * 4.0 - std::clamp(v.v * 0.25f, 0.f, 1.f) * 4.0);
      uv = std::max({uv, du, dv});
      col = std::max({col, std::fabs(c.r / 255.0 - std::clamp(part.r, 0.f, 1.f)), std::fabs(c.g / 255.0 - std::clamp(part.g, 0.f, 1.f)), std::fabs(c.b / 255.0 - std::clamp(part.b, 0.f, 1.f))});
    }
  }
  std::vector<GpuVertex> unique;
  std::vector<std::uint32_t> idx;
  ramen::buildStaticIndex(packed, unique, idx);
  require(ramen::staticIndexLossless(packed, unique, idx), name);
  const double before = double(packed.size()) * 32.0;
  const double after = double(unique.size()) * 32.0 + double(idx.size()) * 4.0;
  std::printf("INDEXED_STATIC %-44s verts=%6zu unique=%6zu bytes %.0f -> %.0f (%.1f%%) pos_err=%.6g normal_err_deg=%.5f uv_err=%.6g colour_err=%.6g\n",
              name, packed.size(), unique.size(), before, after, before > 0 ? 100.0 * (1.0 - after / before) : 0.0, pos, nrm, uv, col);
  all.verts += packed.size();
  all.unique += unique.size();
  maxPos = std::max(maxPos, pos); maxNrmDeg = std::max(maxNrmDeg, nrm); maxUv = std::max(maxUv, uv); maxCol = std::max(maxCol, col);
}

int main() {
  Totals all{};
  double maxPos = 0, maxNrm = 0, maxUv = 0, maxCol = 0;
  std::array<float, ramen::kMarketHallTiles.size()> tileWet{};
  checkModel("Market hall", ramen::mergeModels(ramen::buildMarketHallModel(0.f, tileWet), ramen::mergeModels(ramen::buildMarketSceneModel(), ramen::buildMarketPolishModel())), all, maxPos, maxNrm, maxUv, maxCol);
  checkModel("Canal", ramen::buildCanalSceneModel(), all, maxPos, maxNrm, maxUv, maxCol);
  checkModel("Kelley Square", ramen::buildKelleySceneModel(), all, maxPos, maxNrm, maxUv, maxCol);
  checkModel("Worcester Common", ramen::buildCommonSceneModel(), all, maxPos, maxNrm, maxUv, maxCol);
  checkModel("Portland Street", ramen::buildPortlandSceneModel(), all, maxPos, maxNrm, maxUv, maxCol);
  checkModel("Southbridge Street", ramen::buildSouthbridgeScene(), all, maxPos, maxNrm, maxUv, maxCol);
  checkModel("Norwich Street", ramen::buildNorwichSceneModel(true), all, maxPos, maxNrm, maxUv, maxCol);
  checkModel("Quinsigamond Lake", ramen::buildLakeSceneModel(0.f), all, maxPos, maxNrm, maxUv, maxCol);
  checkModel("Technocopia Lobby", ramen::buildTechnocopiaLobbyModel(), all, maxPos, maxNrm, maxUv, maxCol);
  checkModel("Technocopia Floor 6 high", ramen::buildTechnocopiaFloor6Model(true), all, maxPos, maxNrm, maxUv, maxCol);
  for (int slot = 0; slot < 12; ++slot) {
    ramen::Player p{};
    p.present = true; p.connected = true; p.health = 100 - slot * 3; p.facingZ = 1.f;
    char name[32];
    std::snprintf(name, sizeof name, "Player slot %d (resident)", slot);
    checkModel(name, ramen::buildPlayerModel(slot, ramen::actorBase(p), 0, true, false, 0, true), all, maxPos, maxNrm, maxUv, maxCol);
  }
  const double before = double(all.verts) * 32.0, after = double(all.unique) * 32.0 + double(all.verts) * 4.0;
  std::printf("INDEXED_STATIC TOTAL verts=%zu unique=%zu bytes %.0f -> %.0f (%.1f%% less vertex+index traffic)\n", all.verts, all.unique, before, after, 100.0 * (1.0 - after / before));
  std::printf("COMPACT_BOUNDS max_position_err=%.6g max_normal_err_deg=%.5f max_uv_err=%.6g max_colour_err=%.6g (existing 32-byte format; indexing adds 0)\n", maxPos, maxNrm, maxUv, maxCol);
  require(maxPos == 0.0, "positions stay exact fp32");
  std::printf("INDEXED_STATIC_CHECKS=%d FAILURES=%d\n", checks, failures);
  return failures ? 1 : 0;
}
