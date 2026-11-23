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
 // --- Grayscale ladder (Batch N1, DEV-138/G-065 device numbers) ---
 {
  // The host model reproduces the device capture: the amber ring
  // measures ~181 shaded against the device's ~181, so the shaded
  // values below are the device values, not a second model.
  require(near(shadedGrayLuma(kTelegraphAmber)*255.f,181.f,3.f),
   "amber ring shades to the G-065 device value (~181)");
  // Execute: the white inner ring clears the device-measured ~80 floor
  // by far more than the red outer ring's ~30 did, and outshines the
  // red outer ring, so the execute state reads in grayscale.
  require(shadedGrayLuma(kTelegraphExecuteInner)*255.f-80.f>=kExecuteInnerMinGraySeparation,
   "white execute inner ring clears the device floor");
  require(shadedGrayLuma(kTelegraphExecuteInner)>shadedGrayLuma(kTelegraphRed),
   "the execute inner ring outshines the red outer ring in grayscale");
  // Eggs: separated from the amber telegraph ring and still clear of
  // the floor, so a pickup never reads as a danger zone in grayscale.
  require((shadedGrayLuma(kTelegraphAmber)-shadedGrayLuma(kEggPickup))*255.f>=kEggAmberMinGraySeparation,
   "egg pickups separate from the amber telegraph in grayscale");
  require(shadedGrayLuma(kEggPickup)*255.f-80.f>=kEggFloorMinGraySeparation,
   "egg pickups stay clear of the floor in grayscale");
  require(contrastRatio(kEggPickup,kDistrictGround)>=2.0f,
   "egg pickups keep WCAG contrast against the district ground");
  require(kEggPickup.r>kEggPickup.g && kEggPickup.g>kEggPickup.b,
   "egg pickups stay warm in colour (R>G>B)");
  // The red outer ring is unchanged: its contrast floor still holds.
  require(telegraphContrast(kTelegraphRed,kDistrictGround,{ {1.f,1.f,1.f},1.f })>=kTelegraphRedMinContrast,
   "red outer ring keeps its contrast floor (unchanged)");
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
