// First boss fight blocks (Boss photo evidence 2026-12-10, Photo 3:
// paused Worcester Public Market, Golden Chicken fight): the floor
// reads as flat yellow and blue walk-through blocks. The offenders
// are the six solid-gold counter racks (0.8 x 1.5 x 0.8), the two
// solid-gold venue lantern boxes (0.9 x 1.5 x 0.9), and the twelve
// solid spawn-pad rectangles (1.7 x 1.6, player colours). Opening
// scene only: the Golden rematch keeps its ceremonial gold racks,
// and regional fights keep their pads. Collision is untouched: it
// derives from the spec boxes, not from the draw, and the composed
// parts stay inside the same bounding boxes.
#include "gameplay/opening_arena_blocks.h"
#include "gameplay/boss_arenas.h"
#include "gameplay/boss_shops.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace ramen;
static long checks = 0;
static void require(bool ok, const char* msg) {
  ++checks;
  if (!ok) { std::fprintf(stderr, "FAIL: %s\n", msg); std::exit(1); }
}
static bool near(float a, float b) { return std::abs(a - b) < 0.001f; }
static bool isGold(float r, float g, float b) {
  return near(r, 0.96f) && near(g, 0.76f) && near(b, 0.20f);
}

int main() {
  // Spec pin: the exact boxes the composed draw replaces. If the
  // spec moves, this test forces the composed draw to be revisited.
  {
    const auto racks = bossShopDifferentialProps(BossId::GoldenChicken);
    require(racks.size() == 6, "GoldenChicken has exactly 6 differential props");
    for (int i = 0; i < 6; ++i) {
      const auto& st = racks[static_cast<std::size_t>(i)];
      require(near(std::abs(st.x), 5.8f) && near(st.y, 0.75f) && near(st.z, -2.f + 1.35f * float(i / 2)), // RT-9: racks moved clear of the corner pillars and ticket machine
              "rack positions flank the counter");
      require(near(st.hx, 0.4f) && near(st.hy, 0.75f) && near(st.hz, 0.3f), "rack size 0.8 x 1.5 x 0.6"); // RT-9
      require(isGold(st.r, st.g, st.b), "rack is solid trim gold");
    }
    const auto& spec = bossArenaSpec(BossId::GoldenChicken);
    require(spec.structureCount == 4, "GoldenChicken venue has 4 structures");
    for (int s = 1; s <= 2; ++s) {
      const auto& st = spec.structures[static_cast<std::size_t>(s)];
      require(near(std::abs(st.x), 5.8f) && near(st.y, 0.75f) && near(st.z, -4.2f), "lantern structure position");
      require(near(st.hx, 0.45f) && near(st.hy, 0.75f) && near(st.hz, 0.45f), "lantern size 0.9 x 1.5 x 0.9");
      require(near(st.r, 0.94f) && near(st.g, 0.74f) && near(st.b, 0.22f), "lantern is solid gold");
    }
  }
  // Collision pin: the racks still collide exactly as before (the
  // collider derivation reads the spec, never the draw).
  {
    const auto coll = bossShopColliders(BossId::GoldenChicken);
    int racks = 0;
    for (int i = 0; i < coll.count; ++i) {
      const auto& c = coll.props[static_cast<std::size_t>(i)];
      if (near(std::abs(c.x), 5.8f) && near(c.hx, 0.4f) && near(c.hz, 0.3f)) ++racks; // RT-9: rack depth 0.6
    }
    require(racks == 6, "all 6 rack footprints still collide");
  }
  // Composed rack: 11 parts, all inside the original 0.8 x 1.5 x 0.8
  // box, no solid block, gold only on the top-edge trim.
  {
    const auto parts = composedRackParts(5.8f, -1.5f);
    require(parts.size() == 11, "rack composes into 11 parts");
    int gold = 0;
    for (const auto& p : parts) {
      require(p.x - p.hx >= 5.8f - 0.4f - 0.001f && p.x + p.hx <= 5.8f + 0.4f + 0.001f, "rack part inside x bounds");
      require(p.y - p.hy >= -0.001f && p.y + p.hy <= 1.5f + 0.001f, "rack part inside y bounds");
      require(p.z - p.hz >= -1.5f - 0.4f - 0.001f && p.z + p.hz <= -1.5f + 0.4f + 0.001f, "rack part inside z bounds");
      require(!(p.hx >= 0.4f && p.hy >= 0.75f && p.hz >= 0.4f), "no part is a solid rack-sized block");
      if (isGold(p.r, p.g, p.b)) {
        ++gold;
        require(p.y > 1.4f, "gold appears only on the top-edge trim");
      }
    }
    require(gold == 1, "exactly one gold part (the top trim)");
    // The posts stand on the floor: the rack reads as furniture, not
    // a floating block.
    bool floorPost = false;
    for (const auto& p : parts) if (near(p.y - p.hy, 0.f) && near(p.hx, 0.07f)) floorPost = true;
    require(floorPost, "rack posts stand on the floor");
  }
  // Composed lantern: 3 parts, all inside the original 0.9 x 1.5 x
  // 0.9 box, no solid gold box at all.
  {
    const auto parts = composedLanternParts(-5.8f, -4.2f);
    require(parts.size() == 3, "lantern composes into 3 parts");
    for (const auto& p : parts) {
      require(p.x - p.hx >= -5.8f - 0.45f - 0.001f && p.x + p.hx <= -5.8f + 0.45f + 0.001f, "lantern part inside x bounds");
      require(p.y - p.hy >= -0.001f && p.y + p.hy <= 1.5f + 0.001f, "lantern part inside y bounds");
      require(p.z - p.hz >= -4.2f - 0.45f - 0.001f && p.z + p.hz <= -4.2f + 0.45f + 0.001f, "lantern part inside z bounds");
      require(!(near(p.r, 0.94f) && near(p.g, 0.74f) && near(p.b, 0.22f)), "no part is the solid gold lantern box");
    }
  }
  // Pad outline: 5 parts, all inside the 1.7 x 1.6 pad footprint,
  // no solid fill (filled area under 40% of the footprint), centre
  // marker present, player colour kept.
  {
    const auto parts = padOutlineParts(0.f, 0.f, 0.12f, 0.41f, 0.57f);
    require(parts.size() == 5, "pad outline is 5 parts");
    float filled = 0.f;
    bool marker = false;
    for (const auto& p : parts) {
      require(p.x - p.hx >= -0.85f - 0.001f && p.x + p.hx <= 0.85f + 0.001f, "outline part inside pad x bounds");
      require(p.z - p.hz >= -0.8f - 0.001f && p.z + p.hz <= 0.8f + 0.001f, "outline part inside pad z bounds");
      require(near(p.r, 0.12f) && near(p.g, 0.41f) && near(p.b, 0.57f), "outline keeps the player colour");
      require(p.y + p.hy <= 0.065f + 0.001f, "outline stays flat on the floor");
      filled += 4.f * p.hx * p.hz;
      if (near(p.x, 0.f) && near(p.z, 0.f)) marker = true;
    }
    require(marker, "centre marker present");
    require(filled < 0.4f * 1.7f * 1.6f, "outline fills under 40% of the pad (no solid block)");
  }
  std::printf("first_fight_blocks %ld checks pass\n", checks);
  return 0;
}
