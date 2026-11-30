// Directional shadow map math (AAA lighting, Phase 1A). Pure computation,
// no GL includes, no gameplay state: the renderer consumes the fitted
// matrix, the host tests pin it. The light direction here is the single
// source of truth for the sun: the shader injects kShadowSunDir into its
// preamble, so the shadow frustum and the lighting band cannot disagree.
// All matrices are column-major, OpenGL convention, for use with
// glUniformMatrix4fv(transpose = GL_FALSE).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include "camera.h"
namespace ramen {
// The shader's sun direction, unnormalized, exactly as the literal the
// vertex shader used before this header existed. Do not change one
// without the other; the shader injects these values as a #define.
inline constexpr float kShadowSunDir[3] = {0.35f, 1.0f, 0.65f};
inline constexpr int kShadowMapSize = 1024; // depth texture edge, texels
inline constexpr int kShadowPcfTaps = 4;    // 2x2 manual taps in the shader
inline constexpr float kShadowPcfRadius = 1.0f; // tap offset in texels (was 0.5: same taps, softer edge)
inline constexpr float kShadowBiasBase = 0.0015f;  // depth units, facing surfaces
inline constexpr float kShadowBiasSlope = 0.0019f; // per unit tan(angle to sun); covers the 1.5-texel PCF footprint (A2)
inline constexpr float kShadowBiasTanCap = 4.2f;   // tan cap: max bias 0.0095, under the peter-pan bound
inline constexpr float kShadowFloor = 0.2f;        // direct light kept in shadow
inline constexpr float kShadowFrustumMargin = 2.0f; // world units, off-screen casters
inline constexpr float kShadowMinHeight = -1.0f;    // below the lowest floor
inline constexpr float kShadowMaxHeight = 10.5f;    // above the tallest caster (backdrop wall top 10.0, native.cpp)
inline constexpr float kShadowWorldX = 24.0f; // frustum clamp, world units
inline constexpr float kShadowWorldZ = 20.0f;

inline float shadowTexelSize(int mapSize) { return 1.0f / static_cast<float>(mapSize); }
// GLSL preamble shared by the lit, egg, and box shaders: the sun
// direction, bias, floor, and texel size come from the constants above,
// so the shaders and this header cannot disagree. Host-safe (no GL).
inline std::string shadowShaderDefines() {
 auto num = [](float v) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%.6g", static_cast<double>(v));
  std::string s(buf);
  if(s.find_first_of(".eE") == std::string::npos) s += ".0";
  return s;
 };
 std::string d;
 d += "#define SHADOW_SUN_DIR vec3(" + num(kShadowSunDir[0]) + "," + num(kShadowSunDir[1]) + "," + num(kShadowSunDir[2]) + ")\n";
 d += "#define SHADOW_BIAS_BASE " + num(kShadowBiasBase) + "\n";
 d += "#define SHADOW_BIAS_SLOPE " + num(kShadowBiasSlope) + "\n";
 d += "#define SHADOW_BIAS_TAN_CAP " + num(kShadowBiasTanCap) + "\n";
 d += "#define SHADOW_FLOOR " + num(kShadowFloor) + "\n";
 d += "#define SHADOW_TEXEL " + num(shadowTexelSize(kShadowMapSize)) + "\n";
 d += "#define SHADOW_PCF_RADIUS " + num(kShadowPcfRadius) + "\n";
 return d;
}
// Slope-scale bias from the existing normal/light dot product. The
// depth error across the PCF footprint grows with tan(angle to sun),
// so the slope term is tan-based, not linear in (1-ndl): a linear
// term under-covers grazing receivers (measured on the gameplay fit,
// A2). The tan cap bounds the total under 0.01 normalized depth so
// contact shadows stay attached. Host mirror of the shader formula.
inline float shadowBias(float ndl) {
 const float c = std::clamp(ndl, 0.0f, 1.0f);
 const float tanT = std::sqrt(std::max(0.0f, 1.0f - c * c)) / std::max(c, 0.001f);
 return kShadowBiasBase + kShadowBiasSlope * std::min(tanT, kShadowBiasTanCap);
}

struct ShadowVec3 { float x{}, y{}, z{}; };
inline ShadowVec3 shadowAdd(ShadowVec3 a, ShadowVec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShadowVec3 shadowSub(ShadowVec3 a, ShadowVec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShadowVec3 shadowScale(ShadowVec3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float shadowDot(ShadowVec3 a, ShadowVec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShadowVec3 shadowCross(ShadowVec3 a, ShadowVec3 b) {
 return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline float shadowLength(ShadowVec3 a) { return std::sqrt(shadowDot(a, a)); }
inline ShadowVec3 shadowNormalize(ShadowVec3 a) {
 const float len = shadowLength(a);
 return len > 1e-6f ? shadowScale(a, 1.0f / len) : ShadowVec3{0.0f, 1.0f, 0.0f};
}

struct ShadowMatrix { float m[16]{}; }; // column-major: m[col*4+row]
inline ShadowMatrix shadowIdentity() {
 ShadowMatrix r{};
 r.m[0] = 1.0f; r.m[5] = 1.0f; r.m[10] = 1.0f; r.m[15] = 1.0f;
 return r;
}
inline ShadowMatrix shadowMultiply(const ShadowMatrix& a, const ShadowMatrix& b) {
 ShadowMatrix r{};
 for(int col = 0; col < 4; col++)
  for(int row = 0; row < 4; row++) {
   float sum = 0.0f;
   for(int k = 0; k < 4; k++) sum += a.m[k * 4 + row] * b.m[col * 4 + k];
   r.m[col * 4 + row] = sum;
  }
 return r;
}
inline ShadowVec3 shadowTransformPoint(const ShadowMatrix& m, ShadowVec3 p) {
 const float x = m.m[0] * p.x + m.m[4] * p.y + m.m[8] * p.z + m.m[12];
 const float y = m.m[1] * p.x + m.m[5] * p.y + m.m[9] * p.z + m.m[13];
 const float z = m.m[2] * p.x + m.m[6] * p.y + m.m[10] * p.z + m.m[14];
 const float w = m.m[3] * p.x + m.m[7] * p.y + m.m[11] * p.z + m.m[15];
 if(std::fabs(w) < 1e-6f) return {x, y, z};
 return {x / w, y / w, z / w};
}
// LookAt view matrix. Falls back to a Z-up reference when the view
// direction is parallel to world up (a straight-down light), so the
// basis is always orthonormal and never NaN.
inline ShadowMatrix shadowLookAt(ShadowVec3 eye, ShadowVec3 target, ShadowVec3 up) {
 const ShadowVec3 f = shadowNormalize(shadowSub(target, eye));
 ShadowVec3 r = shadowCross(f, up);
 if(shadowLength(r) < 1e-4f) r = shadowCross(f, ShadowVec3{0.0f, 0.0f, 1.0f});
 r = shadowNormalize(r);
 const ShadowVec3 u = shadowCross(r, f);
 ShadowMatrix m{};
 m.m[0] = r.x; m.m[1] = u.x; m.m[2] = -f.x;
 m.m[4] = r.y; m.m[5] = u.y; m.m[6] = -f.y;
 m.m[8] = r.z; m.m[9] = u.z; m.m[10] = -f.z;
 m.m[12] = -shadowDot(r, eye); m.m[13] = -shadowDot(u, eye); m.m[14] = shadowDot(f, eye);
 m.m[15] = 1.0f;
 return m;
}
// Ortho projection. View-space depth d (positive distance in front of
// the eye) maps to NDC z in [-1, 1]: near -> -1, far -> +1.
inline ShadowMatrix shadowOrtho(float left, float right, float bottom, float top, float nearPlane, float farPlane) {
 ShadowMatrix m{};
 m.m[0] = 2.0f / (right - left);
 m.m[5] = 2.0f / (top - bottom);
 m.m[10] = -2.0f / (farPlane - nearPlane);
 m.m[12] = -(right + left) / (right - left);
 m.m[13] = -(top + bottom) / (top - bottom);
 m.m[14] = -(farPlane + nearPlane) / (farPlane - nearPlane);
 m.m[15] = 1.0f;
 return m;
}

struct ShadowFit {
 ShadowMatrix matrix{};
 float left{}, right{}, bottom{}, top{}, nearPlane{}, farPlane{};
 float texelWorldX{}, texelWorldY{};
 float xMin{}, xMax{}, zMin{}, zMax{}; // fitted world box (y is the height constants)
 bool valid{};
};
// Fit one ortho shadow frustum to the fixed oblique camera view.
// frame/aspect/halfHeight are the live projection (the same values the
// color pass uses). The world box is the visible band of the oblique
// projection plus a margin for off-screen casters, clamped to the world
// box so extreme cinematic tilts cannot explode the frustum. The
// light-space translation snaps to the texel grid and the ortho
// bounds snap outward from the shifted fitted box, so small camera
// moves keep the same world-to-texel mapping (no shimmer) and the
// frustum moves in whole-texel steps. Snapping the bounds alone
// does not stabilize the mapping: the view matrix tracks the pan
// continuously (Grok G-021). Only the depth translation moves
// smoothly.
// Invalid inputs return valid=false.
inline ShadowFit shadowFit(const CameraFrame& frame, float aspect, float halfHeight, int mapSize) {
 ShadowFit fit{};
 if(!(aspect > 0.0f) || !(halfHeight > 0.0f) || mapSize <= 0) return fit;
 const float margin = kShadowFrustumMargin;
 const float tiltY = std::clamp(frame.tiltY, 0.0f, 2.0f);
 const float tiltZ = std::max(0.2f, frame.tiltZ);
 const float halfW = halfHeight * aspect;
 float xMin = frame.panX - halfW - margin, xMax = frame.panX + halfW + margin;
 // Screen y = (y*tiltY - (z-panZ)*tiltZ + offsetY) / halfHeight; solve
 // the visible band |sy| <= 1 over the caster height range.
 float zMin = frame.panZ + (kShadowMinHeight * tiltY + frame.offsetY - halfHeight) / tiltZ - margin;
 float zMax = frame.panZ + (kShadowMaxHeight * tiltY + frame.offsetY + halfHeight) / tiltZ + margin;
 xMin = std::max(-kShadowWorldX, xMin); xMax = std::min(kShadowWorldX, xMax);
 zMin = std::max(-kShadowWorldZ, zMin); zMax = std::min(kShadowWorldZ, zMax);
 if(!(xMax > xMin)) { xMin -= 1.0f; xMax += 1.0f; }
 if(!(zMax > zMin)) { zMin -= 1.0f; zMax += 1.0f; }
 const ShadowVec3 center{(xMin + xMax) * 0.5f, (kShadowMinHeight + kShadowMaxHeight) * 0.5f, (zMin + zMax) * 0.5f};
 const ShadowVec3 extent{(xMax - xMin) * 0.5f, (kShadowMaxHeight - kShadowMinHeight) * 0.5f, (zMax - zMin) * 0.5f};
 const ShadowVec3 lightDir = shadowNormalize(ShadowVec3{kShadowSunDir[0], kShadowSunDir[1], kShadowSunDir[2]});
 const float dist = shadowLength(extent) + margin;
 const ShadowVec3 eye = shadowAdd(center, shadowScale(lightDir, dist));
 ShadowMatrix view = shadowLookAt(eye, center, ShadowVec3{0.0f, 1.0f, 0.0f});
 float minX = 0.0f, maxX = 0.0f, minY = 0.0f, maxY = 0.0f, minD = 0.0f, maxD = 0.0f;
 bool first = true;
 for(int i = 0; i < 8; i++) {
  const ShadowVec3 corner{
   (i & 1) ? xMax : xMin,
   (i & 2) ? kShadowMaxHeight : kShadowMinHeight,
   (i & 4) ? zMax : zMin};
  const ShadowVec3 v = shadowTransformPoint(view, corner);
  const float d = -v.z; // view space looks down -Z; depth is positive distance
  if(first) { minX = maxX = v.x; minY = maxY = v.y; minD = maxD = d; first = false; }
  else {
   minX = std::min(minX, v.x); maxX = std::max(maxX, v.x);
   minY = std::min(minY, v.y); maxY = std::max(maxY, v.y);
   minD = std::min(minD, d); maxD = std::max(maxD, d);
  }
 }
 const float nearPlane = std::max(0.01f, minD - margin);
 const float farPlane = maxD + margin;
 if(!(farPlane > nearPlane)) return fit;
 // Snap the light-space translation to the texel grid (Grok G-021):
 // quantizing the view matrix translation keeps a fixed world
 // point's shadow UV bit-stable between whole-texel steps. Snapping
 // the ortho bounds alone cannot do this: the unsnapped view matrix
 // tracks the pan continuously, so the UV crawls even while the
 // bounds sit still. The fitted box shifts by the same delta, and
 // the bounds snap outward from the shifted box, so the snapped
 // frustum still covers the fitted corners and the bounds stay
 // texel-aligned.
 const float texelX = (maxX - minX) / static_cast<float>(mapSize);
 const float texelY = (maxY - minY) / static_cast<float>(mapSize);
 if(!(texelX > 0.0f) || !(texelY > 0.0f)) return fit;
 const float snapX = std::round(view.m[12] / texelX) * texelX - view.m[12];
 const float snapY = std::round(view.m[13] / texelY) * texelY - view.m[13];
 view.m[12] += snapX;
 view.m[13] += snapY;
 minX += snapX; maxX += snapX; minY += snapY; maxY += snapY;
 const float left = std::floor(minX / texelX) * texelX;
 const float bottom = std::floor(minY / texelY) * texelY;
 fit.left = left; fit.right = std::ceil(maxX / texelX) * texelX;
 fit.bottom = bottom; fit.top = std::ceil(maxY / texelY) * texelY;
 fit.nearPlane = nearPlane; fit.farPlane = farPlane;
 fit.texelWorldX = texelX; fit.texelWorldY = texelY;
 fit.xMin = xMin; fit.xMax = xMax; fit.zMin = zMin; fit.zMax = zMax;
 fit.matrix = shadowMultiply(shadowOrtho(fit.left, fit.right, fit.bottom, fit.top, nearPlane, farPlane), view);
 fit.valid = true;
 return fit;
}
} // namespace ramen
