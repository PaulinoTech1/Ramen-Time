// OPENING-ARENA COMPOSED BLOCKS (Boss photo evidence 2026-12-10,
// Photo 3: paused Worcester Public Market, Golden Chicken first boss
// fight). The floor read as flat yellow and blue walk-through
// blocks: the six solid-gold counter racks (0.8 x 1.5 x 0.8), the
// two solid-gold venue lantern boxes (0.9 x 1.5 x 0.9), and the
// twelve solid spawn-pad rectangles (1.7 x 1.6, player colours).
// Opening scene only: the Golden rematch keeps its ceremonial gold
// racks and regional fights keep their pads.
// Every composed part stays inside the original bounding box, so
// collision (derived from the spec boxes in boss_shops.h, never from
// the draw) is untouched, and the venue footprint is unchanged.
#pragma once
#include <array>
namespace ramen {
struct SmallBox {
  float x, y, z, hx, hy, hz, r, g, b;
};
// One GoldenRack as composed parts: four dark-wood corner posts, three
// shelf boards with small ajitama bowls, and a thin gold trim on the
// top edge only. 11 parts, all inside the 0.8 x 1.5 x 0.8 box centred
// at (x, 0.75, z).
inline constexpr int kComposedRackParts = 11;
inline std::array<SmallBox, kComposedRackParts> composedRackParts(float x, float z) {
  const float postR = 0.25f, postG = 0.17f, postB = 0.10f;  // dark wood
  const float shelfR = 0.45f, shelfG = 0.30f, shelfB = 0.16f;  // wood
  const float bowlR = 0.92f, bowlG = 0.88f, bowlB = 0.78f;  // ajitama bowl
  const float trimR = 0.96f, trimG = 0.76f, trimB = 0.20f;  // gold, top edge only
  return {{
      {x - 0.32f, 0.75f, z - 0.32f, 0.07f, 0.75f, 0.07f, postR, postG, postB},
      {x + 0.32f, 0.75f, z - 0.32f, 0.07f, 0.75f, 0.07f, postR, postG, postB},
      {x - 0.32f, 0.75f, z + 0.32f, 0.07f, 0.75f, 0.07f, postR, postG, postB},
      {x + 0.32f, 0.75f, z + 0.32f, 0.07f, 0.75f, 0.07f, postR, postG, postB},
      {x, 0.28f, z, 0.38f, 0.035f, 0.38f, shelfR, shelfG, shelfB},
      {x, 0.75f, z, 0.38f, 0.035f, 0.38f, shelfR, shelfG, shelfB},
      {x, 1.22f, z, 0.38f, 0.035f, 0.38f, shelfR, shelfG, shelfB},
      {x, 0.37f, z, 0.13f, 0.05f, 0.13f, bowlR, bowlG, bowlB},
      {x, 0.84f, z, 0.13f, 0.05f, 0.13f, bowlR, bowlG, bowlB},
      {x, 1.31f, z, 0.13f, 0.05f, 0.13f, bowlR, bowlG, bowlB},
      {x, 1.47f, z, 0.40f, 0.03f, 0.40f, trimR, trimG, trimB},
  }};
}
// One venue lantern structure as composed parts: a dark post, a warm
// pale lantern, and a cap. 3 parts, all inside the 0.9 x 1.5 x 0.9
// box centred at (x, 0.75, z). No solid gold box.
inline constexpr int kComposedLanternParts = 3;
inline std::array<SmallBox, kComposedLanternParts> composedLanternParts(float x, float z) {
  return {{
      {x, 0.75f, z, 0.12f, 0.75f, 0.12f, 0.20f, 0.16f, 0.12f},
      {x, 1.15f, z, 0.30f, 0.30f, 0.30f, 0.98f, 0.88f, 0.66f},
      {x, 1.47f, z, 0.35f, 0.03f, 0.35f, 0.30f, 0.20f, 0.12f},
  }};
}
// One spawn pad as an outline: four edge strips plus a small centre
// marker, in the player's pad colour. 5 parts, all inside the 1.7 x
// 1.6 pad footprint centred at (px, pz), flat on the floor (top
// 0.05, above the 0.035 shadow plane, below the old 0.065 pad top).
// The pad still marks the stand spot and the egg supply sits inside
// it; it no longer reads as a solid coloured block.
inline constexpr int kPadOutlineParts = 5;
inline std::array<SmallBox, kPadOutlineParts> padOutlineParts(float px, float pz, float r, float g, float b) {
  return {{
      {px, 0.03f, pz - 0.75f, 0.85f, 0.02f, 0.05f, r, g, b},
      {px, 0.03f, pz + 0.75f, 0.85f, 0.02f, 0.05f, r, g, b},
      {px - 0.80f, 0.03f, pz, 0.05f, 0.02f, 0.70f, r, g, b},
      {px + 0.80f, 0.03f, pz, 0.05f, 0.02f, 0.70f, r, g, b},
      {px, 0.03f, pz, 0.18f, 0.02f, 0.18f, r, g, b},
  }};
}
}  // namespace ramen
