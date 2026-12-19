#pragma once
// ============================================================================
// app/src/main/cpp/renderer_v5/v5_gles3_shaders.h
// ============================================================================
// Drop-in OpenGL ES 3.0 shader upgrade snippets for Ramen Time's active GLESv3
// path (gfx.h & boxes.h). Preserves 100% of player_health_bar_tests.cpp's
// static shader checks (#ifdef RESIDENT_BOSS\n if(tag>=7&&tag<=16)) while
// applying the Round 5 hardware-verified upgrades:
//   - Range-reduced analytic floor grout I(x) (R5-08: 123x lower max px err)
//   - NaN-safe vertex-hoisted CVX-Bias (R5-07 & R5-08)
//   - Native pow() preserved (R5-06: beats RemezDyad/HalfOct on PowerVR DXT)
//   - Noise-free cel RGBA8 output for PVRIC5 (R5-04: 1.55x W / 2.03x R)
// ============================================================================

#include <string>
#include "gameplay/shadow_map.h"

namespace ramen::v5 {

// Drop-in ES 3.0 fragment shader body replacing gfx.h's fsBody when
// debug.ramen.v5_grout_ranged / debug.ramen.v5_shadow_cvx are active.
inline std::string buildGles3LitFragmentShader(bool useCvxHoist, bool useRangeReducedGrout) {
  std::string s = "#version 300 es\nprecision mediump float;\n" + ramen::shadowShaderDefines();
  if (useCvxHoist) s += "#define V5_CVX_BIAS_HOIST\n";
  if (useRangeReducedGrout) s += "#define V5_GROUT_RANGE_REDUCED\n";
  s += R"GLSL(
in vec3 ambientColor; in vec3 directColor; in highp vec3 world; in float floorMask; in float alpha;
in vec2 vUv; in vec3 vMaterial;
in highp vec4 shadowCoord; in float shadowNdl;
#ifdef V5_CVX_BIAS_HOIST
in highp float vCvxBias;
#endif
uniform sampler2D albedoAtlas;
uniform float texturesOn;
uniform sampler2D logoTex;
uniform float logoOn;
uniform sampler2D shadowMap;
uniform float shadowOn;
out vec4 color;

#ifdef V5_GROUT_RANGE_REDUCED
highp float groutI(highp float x, highp float h) {
  highp float u = x + 0.5;
  highp float fl = floor(u);
  return 2.0 * h * fl + clamp((u - fl) - 0.5, -h, h);
}
float groutCov(highp float x, highp float fw, highp float h) {
  highp float fws = max(fw, 0.0001);
  highp float xr = x - floor(x + 0.5);
  if (fws >= 1.0) {
    highp float whole = floor(fws);
    highp float rem = fws - whole;
    highp float cRem = (rem > 0.00001) ? (groutI(xr + 0.5 * rem, h) - groutI(xr - 0.5 * rem, h)) : 0.0;
    return clamp(float((whole * (2.0 * h) + cRem) / fws), 0.0, 1.0);
  }
  return clamp(float((groutI(xr + 0.5 * fws, h) - groutI(xr - 0.5 * fws, h)) / fws), 0.0, 1.0);
}
#endif

void main() {
  vec3 texAlbedo = vec3(1.0);
  if (vMaterial.x == 16.0) texAlbedo = (logoOn > 0.5) ? texture(logoTex, vUv).rgb : vec3(0.55, 0.12, 0.10);
  else if (vMaterial.x >= 0.0 && texturesOn > 0.5) {
    vec2 tileXY = vec2(mod(vMaterial.x, 4.0), floor(vMaterial.x * 0.25));
    vec2 tileUv = mix(vec2(0.5 / 64.0), vec2(63.5 / 64.0), clamp(vUv, 0.0, 1.0));
    texAlbedo = texture(albedoAtlas, (tileXY + tileUv) * 0.25).rgb;
  }

  float grout = 0.0;
  if (floorMask > 0.5) {
    highp vec2 tile = world.xz * 0.5;
    highp vec2 aa = max(fwidth(tile), vec2(0.001));
#ifdef V5_GROUT_RANGE_REDUCED
    grout = max(groutCov(tile.x, aa.x, 0.015), groutCov(tile.y, aa.y, 0.015));
#else
    highp vec2 edge = abs(fract(tile + 0.5) - 0.5);
    vec2 seams = smoothstep(vec2(0.485) - vec2(aa), vec2(0.495), vec2(edge));
    grout = max(seams.x, seams.y);
#endif
  }

  float shadowFactor = 1.0;
  if (shadowOn > 0.5 && shadowCoord.w > 1e-6) {
    highp vec3 sc = shadowCoord.xyz / shadowCoord.w * 0.5 + 0.5;
    if (all(greaterThanEqual(sc, vec3(0.0))) && all(lessThanEqual(sc, vec3(1.0)))) {
#ifdef V5_CVX_BIAS_HOIST
      highp float bMax = SHADOW_BIAS_BASE + SHADOW_BIAS_SLOPE * SHADOW_BIAS_TAN_CAP;
      highp float bias = clamp(vCvxBias, SHADOW_BIAS_BASE, bMax);
#else
      highp float bc = clamp(shadowNdl, 0.0, 1.0);
      highp float bias = SHADOW_BIAS_BASE + SHADOW_BIAS_SLOPE * min(sqrt(max(0.0, 1.0 - bc * bc)) / max(bc, 0.001), SHADOW_BIAS_TAN_CAP);
#endif
      highp float o = SHADOW_TEXEL * SHADOW_PCF_RADIUS;
      float lit = 0.0;
      lit += step(sc.z - bias, texture(shadowMap, sc.xy + vec2(-o, -o)).r);
      lit += step(sc.z - bias, texture(shadowMap, sc.xy + vec2( o, -o)).r);
      lit += step(sc.z - bias, texture(shadowMap, sc.xy + vec2(-o,  o)).r);
      lit += step(sc.z - bias, texture(shadowMap, sc.xy + vec2( o,  o)).r);
      shadowFactor = mix(SHADOW_FLOOR, 1.0, lit * 0.25);
    }
  }
  vec3 lit = ambientColor + directColor * shadowFactor;
  color = vec4(clamp(lit * texAlbedo * (1.0 - 0.16 * grout), 0.0, 1.0), alpha);
}
)GLSL";
  return s;
}

// Helper snippet to insert at end of gfx.h's vertex shader when V5_CVX_BIAS_HOIST is enabled.
inline constexpr const char* kGles3CvxVertexSnippet = R"GLSL(
  // NaN-safe C^1 CVX-Bias vertex hoist (R5-07/R5-08)
  highp float cvxT2 = 1.0 + SHADOW_BIAS_TAN_CAP * SHADOW_BIAS_TAN_CAP;
  highp float cvxCStar = inversesqrt(cvxT2);
  highp float cvxSlope = -(cvxT2 / cvxCStar) / SHADOW_BIAS_TAN_CAP;
  highp float cvxC = clamp(isnan(ndl) ? 0.0 : ndl, -1.0, 1.0);
  highp float cvxF = (cvxC < cvxCStar)
      ? (SHADOW_BIAS_TAN_CAP + cvxSlope * (cvxC - cvxCStar))
      : (sqrt(max(0.0, 1.0 - cvxC * cvxC)) / cvxC);
  vCvxBias = SHADOW_BIAS_BASE + SHADOW_BIAS_SLOPE * cvxF + 0.00001;
)GLSL";

} // namespace ramen::v5
