// Shared visual-test assertions for the Ramen Time visual re-haul.
// Header-only and dependency-light: mesh.h only, plus the standard
// library. Every visual suite (player models, boss models, the 10 scene
// suites, vistas, pedestrians, street kit, atmosphere, render cost,
// polish kit) uses these helpers so the scene-contract rules are asserted
// the same way everywhere. The helpers return bool; suites wrap them in
// their own require() so a failure reports the suite's own message.
// No em dashes in this file by convention.
// Scene contract: ~/workspace/ramen-time-visual-rehaul/03-scene-contract.md
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "../gameplay/mesh.h"

namespace ramen::visual_test {

// Scene-contract constants (03-scene-contract.md, global rules).
inline constexpr float kTriggerRadius = 2.0f; // no opaque prop inside a radius-2 trigger
inline constexpr float kGateClearance = 0.3f; // no opaque prop within 0.3 of a gate plate
inline constexpr float kMinLaneWidth = 2.4f; // primary walking lanes stay at least 2.4 clear

// A ground-plane position (x, z). Prop, trigger, and gate positions are
// all Vec2; heights are irrelevant to the clearance rules.
struct Vec2 { float x{}, z{}; };

// Standard gate plates (gameplay/world.h, kAreas): west (-6.5,0),
// east (6.5,0), north (0,-3.8), south (0,3.8). A suite for an area with
// no north or south gate still passes the full set, because the check is
// distance-based and props are nowhere near the absent gates.
inline constexpr std::array<Vec2, 4> kStandardGates{{
    {-6.5f, 0.f}, {6.5f, 0.f}, {0.f, -3.8f}, {0.f, 3.8f}}};

inline float distance2d(Vec2 a, Vec2 b) {
  const float dx = a.x - b.x, dz = a.z - b.z;
  return std::sqrt(dx * dx + dz * dz);
}

// Total triangle count of a model (3 vertices per triangle).
inline int modelTriangles(const Model& m) {
  int total = 0;
  for (const auto& p : m.parts) total += static_cast<int>(p.mesh.vertices.size()) / 3;
  return total;
}

// Exact structural equality: same part count, and per part the same
// colour, material params, texture slot, and bit-identical vertices.
// Used by assertDeterministic; a builder that varies by seed, time, or
// call count fails it.
inline bool sameModel(const Model& a, const Model& b) {
  if (a.parts.size() != b.parts.size()) return false;
  for (std::size_t i = 0; i < a.parts.size(); i++) {
    const auto& pa = a.parts[i], & pb = b.parts[i];
    if (pa.r != pb.r || pa.g != pb.g || pa.b != pb.b) return false;
    if (pa.roughness != pb.roughness || pa.metalness != pb.metalness) return false;
    if (pa.textureSlot != pb.textureSlot) return false;
    if (pa.mesh.vertices.size() != pb.mesh.vertices.size()) return false;
    for (std::size_t v = 0; v < pa.mesh.vertices.size(); v++) {
      const auto& va = pa.mesh.vertices[v], & vb = pb.mesh.vertices[v];
      if (va.x != vb.x || va.y != vb.y || va.z != vb.z) return false;
      if (va.nx != vb.nx || va.ny != vb.ny || va.nz != vb.nz) return false;
      if (va.shade != vb.shade || va.u != vb.u || va.v != vb.v) return false;
    }
  }
  return true;
}

// Budget: part count at most maxParts, triangle count at most
// maxTriangles, every part mesh valid (validMesh: vertex count a multiple
// of 3, unit normals, shade and UVs in range, finite positions), and
// every part colour in [0,1]. Budgets come from 03-scene-contract.md.
inline bool assertModelWithinBudget(const Model& m, int maxTriangles, int maxParts) {
  if (static_cast<int>(m.parts.size()) > maxParts) return false;
  if (modelTriangles(m) > maxTriangles) return false;
  for (const auto& p : m.parts) {
    if (!validMesh(p.mesh)) return false;
    if (!(p.r >= 0.f && p.r <= 1.f && p.g >= 0.f && p.g <= 1.f && p.b >= 0.f && p.b <= 1.f)) return false;
  }
  return true;
}

// Trigger clearance: no prop may sit strictly inside a trigger circle.
// A prop exactly on the radius boundary is clear, matching "inside a
// radius-2 trigger" in the scene contract. The radius overload lets a
// suite assert a stricter local radius; the default is kTriggerRadius.
inline bool assertNoPropInTrigger(const std::vector<Vec2>& propPositions,
                                  const std::vector<Vec2>& triggerPositions, float radius) {
  for (const auto& prop : propPositions)
    for (const auto& trigger : triggerPositions)
      if (distance2d(prop, trigger) < radius) return false;
  return true;
}
inline bool assertNoPropInTrigger(const std::vector<Vec2>& propPositions,
                                  const std::vector<Vec2>& triggerPositions) {
  return assertNoPropInTrigger(propPositions, triggerPositions, kTriggerRadius);
}

// Gate clearance: no prop may sit strictly within kGateClearance of a
// gate plate. A prop exactly at the clearance distance is clear. The
// gates overload lets a suite pass its own area's gates; the default is
// kStandardGates.
inline bool assertClearOfGates(const std::vector<Vec2>& propPositions,
                               const std::vector<Vec2>& gatePositions) {
  for (const auto& prop : propPositions)
    for (const auto& gate : gatePositions)
      if (distance2d(prop, gate) < kGateClearance) return false;
  return true;
}
inline bool assertClearOfGates(const std::vector<Vec2>& propPositions) {
  return assertClearOfGates(propPositions,
      std::vector<Vec2>(kStandardGates.begin(), kStandardGates.end()));
}

// Palette distinction: no two models may share the same colour multiset.
// Colours are quantized to 0..255 per channel first, so builders that
// round differently at float precision do not produce false failures.
// Part order does not matter (a multiset), but part count does: a model
// with two red parts is distinct from a model with one red part. This is
// the grayscale and red-green deficiency guard: identity must come from
// silhouette and palette, not from a single shared colour.
inline bool assertDistinctPalettes(const std::vector<Model>& models) {
  auto paletteOf = [](const Model& m) {
    std::vector<int> keys;
    for (const auto& p : m.parts) {
      const int r = std::clamp(static_cast<int>(std::lround(p.r * 255.f)), 0, 255);
      const int g = std::clamp(static_cast<int>(std::lround(p.g * 255.f)), 0, 255);
      const int b = std::clamp(static_cast<int>(std::lround(p.b * 255.f)), 0, 255);
      keys.push_back((r << 16) | (g << 8) | b);
    }
    std::sort(keys.begin(), keys.end());
    return keys;
  };
  std::vector<std::vector<int>> palettes;
  for (const auto& m : models) palettes.push_back(paletteOf(m));
  for (std::size_t i = 0; i < palettes.size(); i++)
    for (std::size_t j = i + 1; j < palettes.size(); j++)
      if (palettes[i] == palettes[j]) return false;
  return true;
}

// Determinism: build the model twice from the same builder and require
// identical parts. Static kit geometry is cached once per GL context and
// must not change after a save restore or an LOD churn, so any builder
// with a hidden seed, clock, or call-count dependence fails here.
inline bool assertDeterministic(const std::function<Model()>& buildFn) {
  return sameModel(buildFn(), buildFn());
}

} // namespace ramen::visual_test
