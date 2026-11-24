// Lighting and atmosphere tests (visual re-haul, stream 20).
// Covers gameplay/atmosphere.h: time-of-day tint range across the
// clock, interiors dry under rain, rain inside the 96-streak budget,
// fog monotonic with distance, and telegraph/HUD contrast preserved
// under every tint. No save format, gameplay, or shader change is
// asserted here: the shader side is an unlanded patch only.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "gameplay/atmosphere.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"atmosphere assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
// DEV-138 scatter-egg render model: the GPU EGGS program in
// app/src/main/cpp/gfx.h, vertex stage. ambient = mix(outdoor, indoor)
// + rim term (warm lantern pools omitted: they only add light, so
// pool=0 is the dimmest, worst case); direct = (.82,.68,.46) * band(ndl)
// with bands 1.0 / 0.68 / 0.42 at ndl thresholds 0.62 / 0.30; total =
// (ambient + direct) * ao; rendered = albedo * total (materialShade 1,
// shadow factor 1 on the lit face, specular omitted: at most ~0.011,
// and omitting it only dims the result). Sun kShadowSunDir
// (0.35,1,0.65); rim direction (0,0.55,0.85). The normal is normalized
// here; ao is the contact-AO factor (0.80 at the device-sampled point,
// 0.838 at the brightest centre).
Rgb scatterEgg(const Rgb& albedo,bool indoor,float nx,float ny,float nz,float ao) {
 const float nl=std::sqrt(nx*nx+ny*ny+nz*nz);
 nx/=nl; ny/=nl; nz/=nl;
 const float sl=std::sqrt(0.35f*0.35f+1.f+0.65f*0.65f);
 const float sx=0.35f/sl,sy=1.f/sl,sz=0.65f/sl;
 const float rl=std::sqrt(0.55f*0.55f+0.85f*0.85f);
 const float ry=0.55f/rl,rz=0.85f/rl;
 const float ndl=nx*sx+ny*sy+nz*sz;
 const float band=ndl>0.62f?1.f:ndl>0.30f?0.68f:0.42f;
 const float rim=1.f-std::fmax(0.f,ny*ry+nz*rz);
 Rgb amb=indoor?Rgb{0.34f,0.28f,0.24f}:Rgb{0.28f,0.32f,0.40f};
 amb.r+=0.09f*rim*rim; amb.g+=0.07f*rim*rim; amb.b+=0.05f*rim*rim;
 const float tr=(amb.r+0.82f*band)*ao,tg=(amb.g+0.68f*band)*ao,tb=(amb.b+0.46f*band)*ao;
 return Rgb{std::fmin(1.f,albedo.r*tr),std::fmin(1.f,albedo.g*tg),std::fmin(1.f,albedo.b*tb)};
}
Weather rainWeather() {
 Weather w;
 w.phase=WeatherPhase::Rain; w.phaseTicks=0; w.wetness=1000; w.particleTick=0;
 return w;
}
} // namespace
int main() {
 // --- Tint values stay in range across the whole clock ---
 {
  for(int minute=0;minute<1440;minute++) {
   const TimeTint t=timeOfDayTint(minute);
   require(rgbInRange(t.tint,kAtmosphereTintMin,kAtmosphereTintMax),"tint channels stay in range at every minute of the day");
   require(t.brightness>=kAtmosphereBrightnessMin && t.brightness<=kAtmosphereBrightnessMax,"tint brightness stays in range at every minute of the day");
  }
  // Deterministic: the same minute always gives the same tint.
  require(timeOfDayTint(480).tint.r==timeOfDayTint(480).tint.r &&
   timeOfDayTint(480).brightness==timeOfDayTint(480).brightness,"the same minute of day always gives the same tint");
  // Named periods: warm morning, neutral midday, warm dusk, cool night.
  const TimeTint morning=timeOfDayTint(420); // 07:00
  require(morning.tint.r>=morning.tint.b && morning.tint.r>0.9f,"07:00 morning tint is warm (red above blue)");
  const TimeTint midday=timeOfDayTint(720); // 12:00
  require(near(midday.tint.r,1.f) && near(midday.tint.g,1.f) && near(midday.tint.b,1.f) &&
   near(midday.brightness,1.f),"12:00 midday tint is neutral at full brightness");
  const TimeTint dusk=timeOfDayTint(1080); // 18:00
  require(dusk.tint.r>=dusk.tint.g && dusk.tint.g>=dusk.tint.b && dusk.tint.r>0.9f,"18:00 dusk tint is warm (red above green above blue)");
  const TimeTint night=timeOfDayTint(0); // 00:00
  require(night.tint.b>=night.tint.r && night.brightness<0.7f,"00:00 night tint is cool and dim");
  // No jump at keyframe boundaries: adjacent minutes differ by little.
  for(int minute=0;minute<1439;minute++) {
   const TimeTint a=timeOfDayTint(minute), b=timeOfDayTint(minute+1);
   require(std::fabs(a.tint.r-b.tint.r)<0.02f && std::fabs(a.tint.g-b.tint.g)<0.02f &&
    std::fabs(a.tint.b-b.tint.b)<0.02f && std::fabs(a.brightness-b.brightness)<0.02f,
    "the tint moves smoothly with no jump between adjacent minutes");
  }
  // The WorldClock overload reads minuteOfDay.
  WorldClock clock; clock.minuteOfDay=720;
  require(near(timeOfDayTint(clock).brightness,1.f),"timeOfDayTint reads the WorldClock minuteOfDay");
 }
 // --- Interiors report dry under rain ---
 {
  const Weather rain=rainWeather();
  require(rain.intensity()==1000 && rain.particleCount()==96,"the rain fixture is full rain at 96 streaks");
  for(AreaId interior:{AreaId::Market,AreaId::TechnocopiaLobby,AreaId::TechnocopiaResearch}) {
   require(isInteriorArea(interior),"Market, Technocopia lobby, and Technocopia floor 6 are interiors");
   require(wetSheenFactor(interior,rain,0.f,2.f)==0.f,"wet sheen is zero inside under full rain");
   require(surfaceWetnessAt(interior,rain,0.f,2.f)==0.f,"surface wetness is zero inside under full rain");
   require(rainParams(interior,rain).streaks==0,"rain streaks are zero inside under full rain");
   require(rainParams(interior,rain).uploadBytes==0,"rain upload is zero inside under full rain");
   WorldClock clock; clock.minuteOfDay=720;
   const AtmosphereFrame frame=computeAtmosphere(clock,rain,interior);
   require(frame.interior && !frame.raining && frame.rain.streaks==0,"the atmosphere frame reports dry and not raining inside");
   require(frame.time.brightness>=kAtmosphereInteriorBrightnessMin,"interiors stay lit (brightness floor) even at night");
  }
  // Outdoors the same weather is wet: the gate is the area, not the weather.
  require(wetSheenFactor(AreaId::Canal,rain,0.f,2.f)==1.f,"wet sheen is full outdoors on exposed ground under full rain");
  require(rainParams(AreaId::Canal,rain).streaks==96,"rain streaks are full outdoors under full rain");
  // Clear weather outdoors is dry too.
  require(wetSheenFactor(AreaId::Canal,Weather{},0.f,2.f)==0.f,"wet sheen is zero outdoors in clear weather");
  require(rainParams(AreaId::Canal,Weather{}).streaks==0,"rain streaks are zero outdoors in clear weather");
  // Wet sheen follows surface wetness: half wetness gives half sheen.
  Weather half=rain; half.wetness=500;
  require(near(wetSheenFactor(AreaId::Canal,half,0.f,2.f),0.5f),"wet sheen is half at half wetness outdoors");
  // Wet ground is glossier, dry ground is unchanged.
  require(near(wetRoughness(0.85f,0.f),0.85f),"dry ground keeps its base roughness");
  require(wetRoughness(0.85f,1.f)<0.85f && wetRoughness(0.85f,1.f)>=0.05f,"fully wet ground is glossier but roughness stays in range");
  require(near(wetSpecular(0.f),0.f) && wetSpecular(1.f)>0.f,"wet specular is zero when dry and positive when wet");
 }
 // --- Rain parameters stay within the 96-streak budget ---
 {
  const Weather rain=rainWeather();
  for(AreaId area:{AreaId::Market,AreaId::Canal,AreaId::KelleySquare,AreaId::WorcesterCommon,
   AreaId::PortlandStreet,AreaId::TechnocopiaLobby,AreaId::TechnocopiaResearch,
   AreaId::SouthbridgeStreet,AreaId::NorwichStreet,AreaId::QuinsigamondLake}) {
   const RainParams p=rainParams(area,rain);
   require(validRainParams(p),"rain parameters are valid in every area under full rain");
   require(p.streaks<=kAtmosphereRainMax && p.vertices<=kAtmosphereRainVerticesMax &&
    p.uploadBytes<=kAtmosphereRainUploadBytesMax,"rain stays inside the 96-streak, 192-vertex, 3072-byte budget in every area");
  }
  // Gathering rain is a partial count, never above the budget.
  Weather gathering; gathering.phase=WeatherPhase::Gathering; gathering.phaseTicks=150; gathering.wetness=500;
  const RainParams g=rainParams(AreaId::Canal,gathering);
  require(g.streaks==48 && g.vertices==96 && g.uploadBytes==1536,"gathering rain at half intensity is 48 streaks, 96 vertices, 1536 bytes");
  require(near(g.length,0.18f) && near(g.tailBrightness,0.55f) && near(g.headBrightness,0.85f),
   "rain streak length and end brightness match the existing rainBatch values");
 }
 // --- Fog factor is monotonic with distance ---
 {
  require(fogFactor(0.f)==0.f && fogFactor(4.f)==0.f,"fog is zero near the camera pan");
  require(near(fogFactor(20.f),kAtmosphereFogMax) && near(fogFactor(100.f),kAtmosphereFogMax),
   "fog reaches its cap at the far distance and never exceeds it");
  float prev=-1.f;
  for(float d=0.f;d<=30.f;d+=0.5f) {
   const float f=fogFactor(d);
   require(f>=prev,"fog never decreases as distance grows");
   require(f>=0.f && f<=kAtmosphereFogMax,"fog stays in range at every distance");
   prev=f;
  }
  require(fogFactorAt(0.f,0.f,0.f,0.f)==0.f,"fog at the camera pan is zero");
  require(fogFactorAt(0.f,0.f,0.f,0.f)<=fogFactorAt(7.f,0.f,0.f,0.f) &&
   fogFactorAt(7.f,0.f,0.f,0.f)<=fogFactorAt(14.f,0.f,0.f,0.f),
   "fog grows with distance from the camera pan");
  // Fog never hides a colour outright: applying full fog keeps the
  // result between the colour and the fog colour.
  const Rgb fogged=applyFog(kTelegraphAmber,kAtmosphereFogMax,{0.55f,0.60f,0.68f});
  require(fogged.r>=0.55f && fogged.r<=1.f,"full fog keeps the telegraph colour visible, not replaced");
 }
 // --- Telegraph and HUD contrast is preserved under every tint ---
 {
  // Untinted baseline: both telegraph colours clear the district ground.
  require(telegraphContrast(kTelegraphAmber,kDistrictGround,{ {1.f,1.f,1.f},1.f })>=kTelegraphAmberMinContrast,
   "amber telegraph clears the district ground untinted");
  require(telegraphContrast(kTelegraphRed,kDistrictGround,{ {1.f,1.f,1.f},1.f })>=kTelegraphRedMinContrast,
   "red telegraph clears the district ground untinted");
  // Every minute of the day, shipped path (rings untinted, ground
  // tinted): amber and red still clear the tinted ground, so a tint
  // can never wash a telegraph out.
  for(int minute=0;minute<1440;minute++) {
   const TimeTint t=timeOfDayTint(minute);
   require(telegraphReadable(t),"telegraphs stay readable under the tint at every minute of the day");
  }
  // Stricter hypothetical, rings tinted too: amber still clears it at
  // every minute. Red dips on cool nights (about 1.28 at 00:00) in
  // this hypothetical only; the shipped path leaves rings untinted,
  // so the real night red ratio is above 3.5. The patch must keep
  // the legacy box/telegraph path untinted for exactly this reason.
  for(int minute=0;minute<1440;minute++) {
   const TimeTint t=timeOfDayTint(minute);
   require(telegraphContrastBothTinted(kTelegraphAmber,kDistrictGround,t)>=kTelegraphAmberMinContrast,
    "amber telegraph clears the tinted ground even if the ring were tinted, at every minute");
   require(telegraphContrastBothTinted(kTelegraphRed,kDistrictGround,t)>=1.25f,
    "red telegraph keeps at least 1.25 contrast even if the ring were tinted, at every minute");
  }
  // Interiors use the warmer interior tint: still readable.
  for(int minute=0;minute<1440;minute+=60) {
   require(telegraphReadable(interiorTint(timeOfDayTint(minute))),"telegraphs stay readable under the interior tint at every hour");
  }
  // HUD: white text on the dark backing, never tinted, high contrast.
  require(hudContrastRatio()>=kHudMinContrast,"HUD white text on its dark backing clears the contrast floor");
  require(hudContrastRatio()>telegraphContrast(kTelegraphRed,kDistrictGround,{ {1.f,1.f,1.f},1.f }),
   "HUD text contrast exceeds telegraph contrast, as the fixed text requires");
  // The light model keeps the old face ratios under every tint: the
  // top face stays brightest, the bottom darkest, at noon and at night.
  for(int minute:{0,720,1080}) {
   const TimeTint t=timeOfDayTint(minute);
   const DirectionalLight light=atmosphereLight(t);
   require(litShade(0,1,0,light)>litShade(0,0,1,light) && litShade(0,0,1,light)>litShade(0,-1,0,light),
    "the directional light keeps top brighter than front brighter than bottom under every tint");
   require(light.ambient>=0.f && light.ambient<=1.f && light.diffuse>=0.f && light.diffuse<=1.f,
    "the atmosphere light ambient and diffuse stay in range under every tint");
  }
 }
 // --- DEV-138 rendered-colour contrast (Batch dev138, 2026-11-23) ---
 // N1 modelled boxes as lit (litShade 0.9138) and scatter eggs as flat;
 // the device proved both wrong: the ground egg still measured 2.61:1
 // and the red ring 2.49:1. Boxes render FLAT (tint*shade, top shade
 // 1.0, so a lit top face renders its albedo exactly), and scatter
 // eggs render through the GPU EGGS program (gfx.h). The pins below
 // use those real models against the device-measured Kettle floor
 // (59,61,66), the ground the hardware protocol samples. The scatter
 // model is calibrated first: with the pre-fix egg albedo it must
 // reproduce the device egg sample, or the model has drifted from the
 // shader and the pins below mean nothing.
 {
  // Calibration: the old egg (0.72,0.55,0.26) under the scatter model
  // at the device-sampled point (indoor, up normal, AO 0.80) renders
  // (173,109,38), the device sample (175,109,38) within a few counts.
  const Rgb calibrated=scatterEgg(Rgb{0.72f,0.55f,0.26f},true,0.f,1.f,0.f,0.80f);
  require(std::fabs(calibrated.r*255.f-175.f)<=6.f && std::fabs(calibrated.g*255.f-109.f)<=6.f && std::fabs(calibrated.b*255.f-38.f)<=6.f,
   "scatter model reproduces the device egg sample with the pre-fix albedo");
  // Red outer ring: the flat top clears 3:1, and so does a 50/50
  // top/front edge-blend pixel, so the ring reads even on its edges.
  require(contrastRatio(kTelegraphRed,kKettleFloor)>=kDev138MinContrast,
   "red outer ring flat top clears 3:1 against the Kettle floor");
  const Rgb redFront=scaleRgb(kTelegraphRed,0.85f);
  const Rgb redEdge{(kTelegraphRed.r+redFront.r)*0.5f,(kTelegraphRed.g+redFront.g)*0.5f,(kTelegraphRed.b+redFront.b)*0.5f};
  require(contrastRatio(redEdge,kKettleFloor)>=kDev138MinContrast,
   "red outer ring edge blend still clears 3:1 against the Kettle floor");
  // Ground (scatter) egg: every band-1 surface point, indoor and out,
  // at the sampled AO values, clears 3:1. Worst is 3.82.
  const float normals[4][3]={{0.f,1.f,0.f},{0.f,0.8f,0.6f},{0.3f,0.8f,0.5f},{0.f,0.9f,0.44f}};
  for(bool indoor:{true,false}) for(const auto& n:normals) for(float ao:{0.80f,0.838f}) {
   require(contrastRatio(scatterEgg(kEggPickup,indoor,n[0],n[1],n[2],ao),kKettleFloor)>=kDev138MinContrast,
    "scatter egg clears 3:1 at every band-1 point, indoor and outdoor");
  }
  // Representative indoor point, by name: (221,135,46), 3.93:1.
  require(contrastRatio(scatterEgg(kEggPickup,true,0.f,1.f,0.f,0.80f),kKettleFloor)>=kDev138MinContrast,
   "scatter egg representative indoor point clears 3:1");
  // Brightest scatter centre stays clear of the amber ring in
  // grayscale, so a pickup never reads as a danger zone.
  const float brightLuma=grayLuma(scatterEgg(kEggPickup,true,0.f,1.f,0.f,0.838f))*255.f;
  require(grayLuma(kTelegraphAmber)*255.f-brightLuma>=40.f,
   "brightest scatter egg centre stays 40 luma clear of the amber ring");
  // Pile eggs are flat boxes: top and front both clear 3:1.
  require(contrastRatio(kEggPickup,kKettleFloor)>=kDev138MinContrast,
   "pile egg flat top clears 3:1 against the Kettle floor");
  require(contrastRatio(scaleRgb(kEggPickup,0.85f),kKettleFloor)>=kDev138MinContrast,
   "pile egg front face clears 3:1 against the Kettle floor");
  // Amber and white are untouched and still read: amber 7.20, white 10.87.
  require(contrastRatio(kTelegraphAmber,kKettleFloor)>=7.0f,
   "amber telegraph still clears 7:1 against the Kettle floor");
  require(contrastRatio(kTelegraphExecuteInner,kKettleFloor)>=10.0f,
   "white execute inner ring still clears 10:1 against the Kettle floor");
  // Execute: the white inner ring clears the Kettle floor by far more
  // than the red outer ring, so the execute state reads in grayscale.
  require(grayLuma(kTelegraphExecuteInner)*255.f-grayLuma(kKettleFloor)*255.f>=kExecuteInnerMinGraySeparation,
   "white execute inner ring clears the Kettle floor in grayscale");
  require(grayLuma(kTelegraphExecuteInner)>grayLuma(kTelegraphRed),
   "the execute inner ring outshines the red outer ring in grayscale");
  require(kEggPickup.r>kEggPickup.g && kEggPickup.g>kEggPickup.b,
   "egg pickups stay warm in colour (R>G>B)");
 }
 // --- A full frame is valid in every area, at every hour, in rain ---
 {
  const Weather rain=rainWeather();
  for(int hour=0;hour<24;hour++) {
   WorldClock clock; clock.minuteOfDay=hour*60;
   for(AreaId area:{AreaId::Market,AreaId::Canal,AreaId::KelleySquare,AreaId::WorcesterCommon,
    AreaId::PortlandStreet,AreaId::TechnocopiaLobby,AreaId::TechnocopiaResearch,
    AreaId::SouthbridgeStreet,AreaId::NorwichStreet,AreaId::QuinsigamondLake}) {
    const AtmosphereFrame frame=computeAtmosphere(clock,rain,area);
    require(validAtmosphereFrame(frame),"a full atmosphere frame is valid in every area at every hour in rain");
    require(frame.raining==(!isInteriorArea(area)),"raining is reported only outdoors");
   }
  }
  // No-weather overload is clear, dry, and valid.
  WorldClock clock; clock.minuteOfDay=720;
  const AtmosphereFrame frame=computeAtmosphere(clock,AreaId::Canal);
  require(!frame.raining && frame.rain.streaks==0 && validAtmosphereFrame(frame),
   "the no-weather frame is clear, dry, and valid");
 }
 std::cout<<"atmosphere_tests: "<<checks<<" checks passed\n";
 return 0;
}
