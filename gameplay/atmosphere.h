// Lighting and atmosphere, C++ side (visual re-haul, stream 20).
// Pure computation, no rendering, no save format change, no gameplay
// change. The shader side is NOT changed here: the outputs below are
// consumed by the unlanded patch in docs/atmosphere-shader-unlanded.patch,
// which stream 1 (shaders) owns. This header only computes the values.
//
// Inputs are the existing in-game clock (WorldClock, minuteOfDay),
// the existing weather (Weather, surface wetness, particle count),
// and the area (AreaId). Everything is deterministic: same clock,
// weather, and area always give the same frame, so a save restore
// never changes the look, and no wall clock, RNG, or per-frame
// allocation is involved. No per-frame rebuilt geometry and no
// full-screen pass are needed: the frame is a few floats per frame.
//
// Rules from 03-scene-contract.md and 01-audit.md section 1:
// - Weather is outdoor only. Interiors (Market hall, Technocopia
//   lobby, Technocopia floor 6) stay dry: wet sheen and rain are
//   reported as zero inside regardless of the weather outside.
// - One directional light plus ambient (mesh.h kDefaultLight), three
//   warm interior light pools, one rim term: this header scales the
//   existing light, it does not add a light.
// - Rain stays inside the existing 96-streak budget (192 vertices,
//   3072-byte upload, one GL_LINES draw, docs/performance.md).
// - Tints stay stylized and readable: boss telegraphs (amber warning,
//   red execute, native.cpp drawRegionalFight) and the HUD must stay
//   readable from the fixed oblique camera under every tint. The
//   contrast helpers below are the check for that, not a guess.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include "mesh.h"
#include "weather.h"
#include "world.h"
#include "world_clock.h"
namespace ramen {
// A linear RGB colour, channels in [0,1]. Tint channels are chromatic
// multipliers; brightness is a separate scalar so a dark night is a
// dim cool tint, not a black one.
struct Rgb { float r{}, g{}, b{}; };
// Depth 6: std::clamp passes NaN through, so one corrupt tint,
// sheen, or fog value poisoned every channel downstream. Non-finite
// inputs fail closed to the dry/dark bound; valid values unchanged.
inline float finiteClamp(float v,float lo,float hi) {
 return std::isnan(v)?lo:std::clamp(v,lo,hi);
}
inline Rgb clampedRgb(float r,float g,float b) {
 return {finiteClamp(r,0.f,1.f),finiteClamp(g,0.f,1.f),finiteClamp(b,0.f,1.f)};
}
inline Rgb lerpRgb(const Rgb& a,const Rgb& b,float t) {
 const float u=finiteClamp(t,0.f,1.f);
 const Rgb x=clampedRgb(a.r,a.g,a.b),y=clampedRgb(b.r,b.g,b.b);
 return {x.r+(y.r-x.r)*u,x.g+(y.g-x.g)*u,x.b+(y.b-x.b)*u};
}
inline Rgb mulRgb(const Rgb& a,const Rgb& b) { return clampedRgb(a.r*b.r,a.g*b.g,a.b*b.b); }
inline Rgb scaleRgb(const Rgb& a,float s) { return clampedRgb(a.r*s,a.g*s,a.b*s); }
inline bool rgbInRange(const Rgb& c,float lo,float hi) {
 return c.r>=lo && c.r<=hi && c.g>=lo && c.g<=hi && c.b>=lo && c.b<=hi;
}
// --- Bounds (all asserted by tests/atmosphere_tests.cpp) ---
inline constexpr int kAtmosphereRainMax=kRainMax; // 96 streaks, existing budget
inline constexpr int kAtmosphereRainVerticesMax=kRainMax*2; // 192 vertices
inline constexpr int kAtmosphereRainUploadBytesMax=kRainMax*8*4; // 3072 bytes: 8 floats per streak
inline constexpr float kAtmosphereTintMin=0.40f; // no tint channel may go below this
inline constexpr float kAtmosphereTintMax=1.0f;
inline constexpr float kAtmosphereBrightnessMin=0.55f; // night floor: never darker than this
inline constexpr float kAtmosphereBrightnessMax=1.0f;
inline constexpr float kAtmosphereFogNear=8.0f; // no fog inside this distance from the camera pan
inline constexpr float kAtmosphereFogFar=20.0f; // full fog at this distance
inline constexpr float kAtmosphereFogMax=0.35f; // fog never hides a telegraph or the HUD
inline constexpr float kAtmosphereWetSheenMax=1.0f; // sheen factor range 0..1
inline constexpr float kAtmosphereInteriorBrightnessMin=0.85f; // interiors stay lit at night
// Telegraph colours, copied from native.cpp drawRegionalFight: amber
// while telegraphing, red while executing, gold boss box otherwise.
// The ring colours are (1, 0.8, 0.1) and (1.0, 0.38, 0.12).
// DEV-138 (Batch dev138): the old red (0.9, 0.2, 0.1) rendered flat at
// 2.50:1 against the device-measured Kettle floor (59,61,66), below the
// 3:1 bar. The new red brightens G to 0.38 (flat top 3.61:1) while
// staying red (G well below amber's 0.80) and keeping the hue coding.
// Boxes render flat (tint*shade, top shade 1.0), so the flat top IS the
// rendered colour; see the DEV-138 pins in tests/atmosphere_tests.cpp.
inline constexpr Rgb kTelegraphAmber{1.0f,0.8f,0.1f};
inline constexpr Rgb kTelegraphRed{1.0f,0.38f,0.12f};
inline constexpr Rgb kTelegraphGold{0.85f,0.56f,0.12f};
// Execute inner ring (Batch N1, DEV-138/G-065): the red execute ring
// reads ~110 in a device grayscale capture against a ~80 floor (only
// ~30 of separation), so the execute state was FAIL-leaning in
// grayscale. The outer ring keeps its red (the hue coding and the 1.8
// WCAG floor below are unchanged); the second, inner ring the execute
// state already draws (stateRings) is now white, a value carrier that
// reads 255 flat against the 61 floor. Shape and value carry the
// state, never hue alone (A21).
inline constexpr Rgb kTelegraphExecuteInner{1.0f,1.0f,1.0f};
// World egg pickups (Batch dev138, DEV-138/G-065): the N1 mid warm tan
// (0.72, 0.55, 0.26) was modelled as a lit flat box and predicted
// 3.04:1, but the device measured 2.61:1. The sampled ground egg is a
// decorative scatter egg, rendered through the GPU EGGS program in
// gfx.h (ambient + direct bands + contact AO), which costs ~30% of the
// luminance the flat model predicted; pile eggs are flat boxes and
// already passed. The new brighter warm tan (0.92, 0.68, 0.32) keeps
// the same hue family (R:G:B ~ 1:0.74:0.35) and clears 3:1 under the
// real scatter model (worst 3.82 over indoor/outdoor x band-1 normals
// x AO 0.80/0.838) and as a flat pile-box top (5.51) and front (4.00),
// all against the device-measured Kettle floor. The brightest scatter
// centre stays ~41 luma clear of the amber ring; the egg-vs-red luma
// separation is only ~14, carried by shape (ground blob vs ring) and
// hue instead. The pile base (0.55, 0.45, 0.22) sits ~35 luma below the
// representative egg; shape and colour still distinguish them, and the
// base is not a telegraph, so that gap is accepted. Used by native.cpp
// at all four world-egg sites (piles, opening in-flight, regional
// in-flight, opening arena) and by the decorative scatter-egg albedo
// in app/src/main/cpp/gfx.h (a commented literal copy of this value:
// the GLSL string cannot take the constant, so keep the two in sync).
// The HUD egg counter is a text glyph, not a ground pickup, and is
// unchanged.
inline constexpr Rgb kEggPickup{0.92f,0.68f,0.32f};
// The ground a telegraph ring sits on: the district floor in
// native.cpp drawDistrict, box(0,-.22f,0,8,.2f,6,.27f,.28f,.29f).
// Market hall floor is (0.25, 0.27, 0.29), darker, so the district
// floor is the harder contrast case and the one asserted.
inline constexpr Rgb kDistrictGround{0.27f,0.28f,0.29f};
// The ground the DEV-138 hardware protocol samples: the Kettle Warden
// arena floor in native.cpp drawArenaDressing,
// box(0,.01f,0,14,.02f,9.5f,.23f,.24f,.26f), device-measured as rendered
// RGB (59,61,66). The district floor above is the tint-sweep ground;
// the Kettle floor is the DEV-138 bar ground.
inline constexpr Rgb kKettleFloor{59.f/255.f,61.f/255.f,66.f/255.f};
// DEV-138 bar: a ground egg or telegraph ring must clear 3:1 WCAG
// against the rendered Kettle floor on its lit face (the face the
// device protocol samples). This is separate from the tinted floors
// below (kTelegraphRedMinContrast 1.8), which bound how far a tint may
// wash a telegraph out; the 3:1 bar is the lit-face requirement.
inline constexpr float kDev138MinContrast=3.0f;
// HUD text and backing: the HUD is drawn at window resolution and is
// never tinted by the scene tint, so its contrast is tint independent.
inline constexpr Rgb kHudText{1.0f,1.0f,1.0f};
inline constexpr Rgb kHudBacking{0.12f,0.12f,0.12f};
inline constexpr float kTelegraphAmberMinContrast=2.0f;
inline constexpr float kTelegraphRedMinContrast=1.8f;
inline constexpr float kHudMinContrast=7.0f;
// Grayscale separation floor (Batch dev138, DEV-138): the white execute
// inner ring must clear the device-measured Kettle floor by far more
// than the red outer ring's ~76 (255 vs 61 luma), so the execute state
// reads in grayscale. Pinned in tests/atmosphere_tests.cpp against the
// real flat-box render (top face = albedo), not the N1 litShade model,
// which the device proved wrong for boxes.
inline constexpr float kExecuteInnerMinGraySeparation=100.f;
// --- Interiors ---
// Interiors stay dry: Market hall, Technocopia lobby, Technocopia
// floor 6. Market is listed here even though Session::inInterior()
// does not cover it, because the scene contract calls the Market hall
// an interior and it must never show rain, puddles, or wet actors.
inline bool isInteriorArea(AreaId area) {
 return area==AreaId::Market || area==AreaId::TechnocopiaLobby ||
  area==AreaId::TechnocopiaResearch;
}
// --- Time of day tint ---
// Deterministic keyframes over minuteOfDay (WorldClock). Warm morning,
// neutral midday, warm dusk, cool night. Linear interpolation between
// keyframes, so the tint moves smoothly and never jumps at an hour
// boundary. The tint is chromatic only (max channel 1.0); brightness
// is the separate scalar, so night is dim and cool, never black.
struct TintKey { int minute; Rgb tint; float brightness; };
inline constexpr std::array<TintKey,9> kTimeOfDayKeys{{
 {0,{0.72f,0.80f,1.00f},0.62f}, // night, cool blue
 {300,{0.74f,0.80f,0.98f},0.64f}, // 05:00, pre-dawn
 {420,{1.00f,0.84f,0.62f},0.92f}, // 07:00, warm morning
 {540,{0.99f,0.92f,0.80f},1.00f}, // 09:00, morning easing to neutral
 {720,{1.00f,1.00f,1.00f},1.00f}, // 12:00, neutral midday
 {960,{0.99f,0.94f,0.86f},0.98f}, // 16:00, afternoon
 {1080,{1.00f,0.70f,0.44f},0.86f}, // 18:00, warm dusk
 {1170,{0.90f,0.62f,0.50f},0.74f}, // 19:30, dusk fading
 {1260,{0.72f,0.80f,1.00f},0.64f}, // 21:00, night again
}};
struct TimeTint { Rgb tint; float brightness; };
inline TimeTint timeOfDayTint(int minuteOfDay) {
 const int m=std::clamp(minuteOfDay,0,1439);
 const auto& keys=kTimeOfDayKeys;
 for(std::size_t i=0;i+1<keys.size();i++) {
  if(m>=keys[i].minute && m<keys[i+1].minute) {
   const float span=static_cast<float>(keys[i+1].minute-keys[i].minute);
   const float t=span>0.f?static_cast<float>(m-keys[i].minute)/span:0.f;
   return {lerpRgb(keys[i].tint,keys[i+1].tint,t),
    keys[i].brightness+(keys[i+1].brightness-keys[i].brightness)*t};
  }
 }
 // 21:00 to midnight: ease into the 00:00 keyframe so the tint and
 // brightness are continuous across the day wrap, no midnight jump.
 const float span=static_cast<float>(1440-keys.back().minute);
 const float t=span>0.f?static_cast<float>(m-keys.back().minute)/span:0.f;
 return {lerpRgb(keys.back().tint,keys.front().tint,t),
  keys.back().brightness+(keys.front().brightness-keys.back().brightness)*t};
}
inline TimeTint timeOfDayTint(const WorldClock& clock) {
 return timeOfDayTint(clock.minuteOfDay);
}
// Interiors keep the warm pools: blend the outdoor tint 60 percent
// toward warm interior light and never let brightness fall below the
// interior floor, so a night visit to the hall or the research floor
// stays readable. The blend is fixed, so interiors are deterministic.
inline TimeTint interiorTint(const TimeTint& outdoor) {
 static constexpr Rgb kInteriorWarm{1.0f,0.88f,0.70f};
 return {lerpRgb(outdoor.tint,kInteriorWarm,0.6f),
  std::max(finiteClamp(outdoor.brightness,0.f,1.f),kAtmosphereInteriorBrightnessMin)};
}
// Apply a tint to a base colour: chromatic tint times brightness.
// This is what the shader patch does to litColor in the lit model
// path only; telegraph rings drawn through the legacy box path keep
// their untinted colour, so tinting the ground can only raise
// telegraph contrast, never lower the ring itself.
inline Rgb tintedColour(const Rgb& colour,const TimeTint& tint) {
 return clampedRgb(colour.r*tint.tint.r*tint.brightness,
  colour.g*tint.tint.g*tint.brightness,
  colour.b*tint.tint.b*tint.brightness);
}
// --- Directional light ---
// The existing light (mesh.h kDefaultLight) scaled by the time tint
// brightness. Direction, ambient/diffuse ratio, and the three warm
// interior pools and rim term in the shader are untouched.
inline DirectionalLight atmosphereLight(const TimeTint& tint) {
 const float b=finiteClamp(tint.brightness,kAtmosphereBrightnessMin,kAtmosphereBrightnessMax);
 return DirectionalLight{kDefaultLight.dx,kDefaultLight.dy,kDefaultLight.dz,
  kDefaultLight.ambient*b,kDefaultLight.diffuse*b};
}
// CPU-side lit colour for one base colour and one normal: the same
// product the shader computes (albedo times light times shade), with
// the time tint applied. Used by the host tests and by any CPU-side
// colour check; the GPU path stays in the shader.
inline Rgb tintedLitColour(const Rgb& base,float nx,float ny,float nz,const TimeTint& tint) {
 const float shade=litShade(nx,ny,nz,atmosphereLight(tint));
 return tintedColour(scaleRgb(base,shade),tint);
}
// --- Wet sheen ---
// Surface wetness from Weather, gated by interior: interiors report
// dry (0) regardless of weather. Outdoors the factor is the weather
// surface wetness at that point, 0..1, matching environment.h where
// the hall floor darkens by wetness and puddles appear with wet.
inline float surfaceWetnessAt(AreaId area,const Weather& weather,float x,float z) {
 if(isInteriorArea(area)) return 0.f;
 return std::clamp(weather.surfaceWetness(x,z),0.f,1.f);
}
inline float wetSheenFactor(AreaId area,const Weather& weather,float x,float z) {
 return std::clamp(surfaceWetnessAt(area,weather,x,z),0.f,kAtmosphereWetSheenMax);
}
// Wet ground turns glossier: roughness falls with sheen, specular
// rises with sheen. Both stay in range for any base roughness and
// any sheen, and dry ground (sheen 0) is unchanged.
inline float wetRoughness(float baseRoughness,float sheen) {
 return finiteClamp(finiteClamp(baseRoughness,0.05f,1.f)-finiteClamp(sheen,0.f,1.f)*0.55f,0.05f,1.f);
}
inline float wetSpecular(float sheen) {
 return finiteClamp(sheen,0.f,1.f)*0.35f;
}
// --- Rain ---
// Rain streak parameters inside the existing 96-streak budget. The
// count is Weather::particleCount() outdoors and zero indoors; the
// length and per-end brightness match rainBatch() (0.18 length,
// 0.55 tail, 0.85 head) and the colour matches drawRain()
// (0.42, 0.62, 0.82). No new allocation: the batch is the existing
// fixed 3072-byte stack array.
struct RainParams {
 int streaks{}; // 0..96
 int vertices{}; // streaks * 2, max 192
 int uploadBytes{}; // streaks * 32, max 3072
 float length{0.18f};
 float tailBrightness{0.55f};
 float headBrightness{0.85f};
 Rgb colour{0.42f,0.62f,0.82f};
};
inline RainParams rainParams(AreaId area,const Weather& weather) {
 RainParams p;
 p.streaks=isInteriorArea(area)?0:std::clamp(weather.particleCount(),0,kAtmosphereRainMax);
 p.vertices=p.streaks*2;
 p.uploadBytes=p.streaks*8*4;
 return p;
}
inline bool validRainParams(const RainParams& p) {
 return p.streaks>=0 && p.streaks<=kAtmosphereRainMax &&
  p.vertices==p.streaks*2 && p.vertices<=kAtmosphereRainVerticesMax &&
  p.uploadBytes==p.streaks*32 && p.uploadBytes<=kAtmosphereRainUploadBytesMax &&
  p.length>0.f && p.length<=0.5f &&
  p.tailBrightness>=0.f && p.tailBrightness<=1.f &&
  p.headBrightness>=p.tailBrightness && p.headBrightness<=1.f &&
  rgbInRange(p.colour,0.f,1.f);
}
// --- Fog / atmosphere by distance ---
// Cheap distance fog: zero near the camera pan, rising linearly to a
// capped maximum at the far edge of the playable ground. Monotonic in
// distance, so nearer geometry is never foggier than farther geometry.
// The cap (0.35) keeps telegraphs and the HUD readable at full range.
// Distance is measured in world units on the ground plane from the
// camera pan (CameraFrame panX/panZ); the fixed oblique camera never
// moves per area, so the pan is the stable reference.
inline float fogFactor(float distance) {
 if(!(distance>0.f)) return 0.f;
 const float t=(distance-kAtmosphereFogNear)/(kAtmosphereFogFar-kAtmosphereFogNear);
 return std::clamp(t,0.f,1.f)*kAtmosphereFogMax;
}
inline float fogFactorAt(float x,float z,float panX,float panZ) {
 const float dx=x-panX, dz=z-panZ;
 return fogFactor(std::sqrt(dx*dx+dz*dz));
}
// Fog colour: cool grey-blue pulled toward the time tint, so fog at
// dusk reads warm and fog at night reads cool, matching the tint.
inline Rgb fogColour(const TimeTint& tint) {
 static constexpr Rgb kFogBase{0.55f,0.60f,0.68f};
 return tintedColour(kFogBase,tint);
}
inline Rgb applyFog(const Rgb& colour,float fog,const Rgb& fogCol) {
 return lerpRgb(colour,fogCol,finiteClamp(fog,0.f,kAtmosphereFogMax));
}
// --- Contrast: telegraphs and HUD ---
// Relative luminance with sRGB linearisation, and the WCAG contrast
// ratio. Telegraph readability uses the shipped path: telegraph rings
// are legacy boxes (game.vert mode 0, litColor = base * shade) and the
// shader patch deliberately leaves that path untinted, so the ring
// keeps its full colour while the ground under it is tinted. Tinting
// the ground can only raise the ratio, never lower the ring itself.
// telegraphContrastBothTinted is the stricter hypothetical where the
// rings were tinted too; amber still clears it at every minute, red
// dips to about 1.28 on cool nights because a cool tint dims red
// faster than blue ground, which is why the patch keeps rings untinted.
inline float relativeLuminance(const Rgb& c) {
 auto lin=[](float v) {
  const float u=finiteClamp(v,0.f,1.f);
  return u<=0.04045f?u/12.92f:std::pow((u+0.055f)/1.055f,2.4f);
 };
 return 0.2126f*lin(c.r)+0.7152f*lin(c.g)+0.0722f*lin(c.b);
}
inline float contrastRatio(const Rgb& a,const Rgb& b) {
 const float la=relativeLuminance(a), lb=relativeLuminance(b);
 const float hi=std::max(la,lb), lo=std::min(la,lb);
 return (hi+0.05f)/(lo+0.05f);
}
inline float telegraphContrast(const Rgb& telegraph,const Rgb& ground,const TimeTint& tint) {
 return contrastRatio(telegraph,tintedColour(ground,tint));
}
// Grayscale value (Batch dev138, DEV-138): Rec.601 luma of an sRGB
// colour, the value a device grayscale capture measures. Values are
// 0..1; multiply by 255 for the device scale. Render models (the N1
// litShade model was wrong and is gone): flat boxes render tint*shade,
// so a lit top face (shade 1.0) renders its albedo exactly and a front
// face (shade 0.85) renders albedo*0.85; scatter eggs render through
// the GPU EGGS program in gfx.h, modelled in
// tests/atmosphere_tests.cpp. The models reproduce the device numbers:
// Kettle floor (0.23,0.24,0.26) renders (59,61,66) exactly, red top
// 2.50 vs 2.49 measured, white top 10.87 vs 10.87, amber top 7.20 vs
// 7.07, and the old scatter egg (0.72,0.55,0.26) at indoor band-1 AO
// 0.80 renders (170,108,37) vs the device sample (175,109,38).
inline float grayLuma(const Rgb& c) { const Rgb x=clampedRgb(c.r,c.g,c.b); return 0.299f*x.r+0.587f*x.g+0.114f*x.b; }
inline float telegraphContrastBothTinted(const Rgb& telegraph,const Rgb& ground,const TimeTint& tint) {
 return contrastRatio(tintedColour(telegraph,tint),tintedColour(ground,tint));
}
inline bool telegraphReadable(const TimeTint& tint,const Rgb& ground=kDistrictGround) {
 return telegraphContrast(kTelegraphAmber,ground,tint)>=kTelegraphAmberMinContrast &&
  telegraphContrast(kTelegraphRed,ground,tint)>=kTelegraphRedMinContrast;
}
inline float hudContrastRatio() { return contrastRatio(kHudText,kHudBacking); }
// --- One frame ---
// Everything the renderer needs for one frame, computed once per
// frame from the clock, weather, and area. No per-vertex or
// per-material work: the shader applies tint, fog, and sheen from
// these few values.
struct AtmosphereFrame {
 TimeTint time; // time-of-day tint and brightness
 DirectionalLight light; // existing light, scaled by brightness
 bool interior{}; // true in the Market hall and both Technocopia interiors
 bool raining{}; // true only outdoors while weather intensity is above zero
 RainParams rain{}; // rain streaks inside the 96-streak budget
 Rgb fogCol{}; // fog colour for this time of day
};
inline AtmosphereFrame computeAtmosphere(const WorldClock& clock,const Weather& weather,AreaId area) {
 AtmosphereFrame frame;
 frame.interior=isInteriorArea(area);
 const TimeTint outdoor=timeOfDayTint(clock);
 frame.time=frame.interior?interiorTint(outdoor):outdoor;
 frame.light=atmosphereLight(frame.time);
 frame.raining=!frame.interior && weather.raining();
 frame.rain=rainParams(area,weather);
 frame.fogCol=fogColour(frame.time);
 return frame;
}
inline AtmosphereFrame computeAtmosphere(const WorldClock& clock,AreaId area) {
 return computeAtmosphere(clock,Weather{},area);
}
inline bool validAtmosphereFrame(const AtmosphereFrame& frame) {
 return rgbInRange(frame.time.tint,kAtmosphereTintMin,kAtmosphereTintMax) &&
  frame.time.brightness>=kAtmosphereBrightnessMin &&
  frame.time.brightness<=kAtmosphereBrightnessMax &&
  frame.light.ambient>=0.f && frame.light.ambient<=1.f &&
  frame.light.diffuse>=0.f && frame.light.diffuse<=1.f &&
  validRainParams(frame.rain) &&
  rgbInRange(frame.fogCol,0.f,1.f) &&
  telegraphReadable(frame.time);
}
} // namespace ramen
