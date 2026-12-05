#pragma once
#include "camera.h"
#include "shadow_map.h"
#include <array>
#include <cmath>
namespace ramen {
struct BoxInstance {
  float x, y, z, sx, sy, sz, r, g, b;
};
// Exact legacy box corner order and face brightness, now a resident indexed cube.
inline constexpr int kCubeFaces[] = {0, 1, 2, 0, 2, 3, 4, 6, 5, 4, 7, 6, 0, 4, 5, 0, 5, 1,
                                     3, 2, 6, 3, 6, 7, 1, 5, 6, 1, 6, 2, 0, 3, 7, 0, 7, 4};
inline constexpr float kCubeCorners[8][3] = {{-1, -1, -1}, {1, -1, -1}, {1, 1, -1}, {-1, 1, -1},
                                             {-1, -1, 1},  {1, -1, 1},  {1, 1, 1},  {-1, 1, 1}};
inline constexpr float kCubeShade[] = {.7f, .85f, .6f, 1.f, .75f, .65f};
struct CubeData {
  std::array<float, 24 * 4> vertices{};
  std::array<unsigned char, 36> indices{};
};
inline constexpr CubeData indexedCube() {
  CubeData out;
  for (int face = 0; face < 6; face++) {
    std::array<int, 4> unique{};
    int n = 0;
    for (int j = 0; j < 6; j++) {
      int corner = kCubeFaces[face * 6 + j], at = 0;
      for (; at < n; at++)
        if (unique[at] == corner)
          break;
      if (at == n) {
        unique[n++] = corner;
        for (int axis = 0; axis < 3; axis++)
          out.vertices[(face * 4 + at) * 4 + axis] = kCubeCorners[corner][axis];
        out.vertices[(face * 4 + at) * 4 + 3] = kCubeShade[face];
      }
      out.indices[face * 6 + j] = static_cast<unsigned char>(face * 4 + at);
    }
  }
  return out;
}
inline bool boxVisible(const BoxInstance &b, const CameraFrame &c, float aspect, float half) {
  const float invHalf = 1.f / half;
  const float invHalfX = invHalf / aspect;
  constexpr float kInv20 = 0.05f;
  constexpr float margin = .00001f;
  const float ex = std::abs(b.sx) * invHalfX;
  const float ey = (std::abs(b.sy * c.tiltY) + std::abs(b.sz * c.tiltZ)) * invHalf;
  const float ez = (std::abs(b.sz * c.tiltY) + std::abs(b.sy * c.tiltZ)) * kInv20;
  const float yBase = b.y * c.tiltY + c.offsetY;
  const float zBase = -b.y * c.tiltZ;
  const float limX = 1.f + margin + ex;
  const float limY = 1.f + margin + ey;
  const float limZ = 1.f + margin + ez;
  auto intersects = [&](float cx, float cz) {
    const float x = (cx - c.panX) * invHalfX;
    if (!(std::abs(x) <= limX))
      return false;
    const float dz = cz - c.panZ;
    const float y = (yBase - dz * c.tiltZ) * invHalf;
    if (!(std::abs(y) <= limY))
      return false;
    const float z = (-dz * c.tiltY + zBase) * kInv20;
    return std::abs(z) <= limZ;
  };
  if (intersects(b.x, b.z))
    return true;
  // Shadow reach: the box top's shadow lands displaced by
  // -sun.xz/sun.y * topHeight, so an off-screen caster on the sun
  // side still shadows the screen edge. Without this the shadow
  // frustum margin never sees the caster and edge shadows pop.
  const float top = b.y + std::abs(b.sy);
  if (top <= 0.f)
    return false;
  constexpr float kSunShiftX = kShadowSunDir[0] / kShadowSunDir[1];
  constexpr float kSunShiftZ = kShadowSunDir[2] / kShadowSunDir[1];
  return intersects(b.x - kSunShiftX * top, b.z - kSunShiftZ * top);
}
// Face normal dot sun for a cube face shade (kCubeShade order
// -z,+z,-y,+y,+x,-x), mirroring the box vertex shader's slope bias.
inline float cubeFaceNdl(float shade) {
  const float len = std::sqrt(kShadowSunDir[0] * kShadowSunDir[0] +
                              kShadowSunDir[1] * kShadowSunDir[1] +
                              kShadowSunDir[2] * kShadowSunDir[2]);
  float ndl = 0.f;
  if (shade > .925f)
    ndl = kShadowSunDir[1] / len;
  else if (shade > .8f)
    ndl = kShadowSunDir[2] / len;
  else if (shade > .725f)
    ndl = kShadowSunDir[0] / len;
  return std::clamp(ndl, 0.f, 1.f);
}
} // namespace ramen
