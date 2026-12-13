// Environment models (Cinematic Combat and Visual Overhaul, M9,
// Section 25). The market hall and the ramen counter, built from the M6
// mesh primitives as Models, so the renderer draws them with drawModel.
// They reproduce the current drawMarketHall/drawCounter box()
// compositions part for part (same positions, sizes, and colours), and
// the M10 light now shades them. The district (drawDistrict) stays as
// box() calls: it is deeply session-dependent (details, LOD chunks,
// gates, NPCs, walkers, the winter cat), and converting it is a larger
// native.cpp rewrite than fits this milestone without a compile check;
// the pattern here is the one to follow for it.
#pragma once
#include "market_space.h"
#include <array>
#include "mesh.h"
#include "procedural_textures.h"
#include "visuals.h"
#include "player_number.h"
#include "hunger_mark.h"
#include "restaurant.h"
#include "scenes/market_showcase.h"
namespace ramen {
// The 24 checker tiles of the market hall floor, in the loop order
// drawMarketHall uses (x from -7 to 7 step 2, z from -5 to 5 step 2,
// only where ((x+z)/2)%2==0). The caller fills tileWet[i] from
// Weather::surfaceWetness(x, z) for the matching pair.
inline constexpr auto kMarketHallTiles=[] {
 std::array<std::array<int,2>,33> tiles{}; std::size_t at=0;
 for(int ix=0;ix<11;ix++) for(int iz=0;iz<6;iz++) if((ix+iz)%2==0) tiles[at++]={-10+ix*2,-5+iz*2};
 return tiles;
}();
// R1 residency split: Layer A is the weather-independent hall shell,
// stalls, signs, lanterns, and all marketDress joinery/trim. It is built
// once and kept resident by the renderer across weather changes.
inline Model buildMarketHallStaticModel() {
 Model m;
 auto add=[&](float x,float y,float z,float hx,float hy,float hz,float r,float g,float b) {
  m.parts.push_back(ModelPart{transformMesh(boxMesh(hx,hy,hz),x,y,z,0),r,g,b});
 };
 add(0,-.22f,0,kMarketFloorHalfWidth,.2f,10.78f,.25f,.27f,.29f); // floor
 add(0,.6f,-11.28f,kMarketFloorHalfWidth,.65f,.15f,.19f,.25f,.29f); // back wall
 for(float side:{-1.f,1.f}) add(side*kMarketFloorHalfWidth,.6f,0,.15f,.65f,10.78f,.19f,.25f,.29f);
 for(int x=-8;x<=8;x+=4) { // five stalls
  add(static_cast<float>(x),.65f,-10.48f,1.6f,.65f,.6f,.28f,.15f,.09f); // counter (verbatim: furniture flatness is correct)
  // Stage F sculpts the awning, sign, and lantern through the
  // showcase builders, each gated by showcaseValid with the
  // verbatim legacy box as the fallback, so the hall can never
  // render blank or worse than the legacy scene.
  const auto stallAwning=buildShowcaseStallAwning(static_cast<float>(x));
  if(showcaseValid(stallAwning,kShowcaseStallAwningBudget)) {
   for(const auto& p:stallAwning.parts) m.parts.push_back(p);
  } else {
   add(static_cast<float>(x),1.35f,-10.48f,1.7f,.08f,.7f,.8f,.62f,.35f); // awning
  }
  const auto stallSign=buildShowcaseStallSign(static_cast<float>(x));
  if(showcaseValid(stallSign,kShowcaseStallSignBudget)) {
   for(const auto& p:stallSign.parts) m.parts.push_back(p);
  } else {
   add(static_cast<float>(x),2.6f,-10.88f,1.5f,.3f,.12f,.55f,.12f,.1f); // sign
  }
  if(x==0) { // Kuru Kuru logo plaque: center stall only, gated like the other sculpted cores; a failed gate omits the plaque and the sign stays flat red.
   const auto logoPlaque=buildKuruKuruLogoPlaque();
   if(showcaseValid(logoPlaque,kShowcaseLogoPlaqueBudget)) {
    for(const auto& p:logoPlaque.parts) m.parts.push_back(p);
   }
  }
  const auto stallLantern=buildShowcaseStallLantern(static_cast<float>(x));
  if(showcaseValid(stallLantern,kShowcaseStallLanternBudget)) {
   for(const auto& p:stallLantern.parts) m.parts.push_back(p);
  } else {
   add(static_cast<float>(x),3.5f,-10.78f,.16f,.25f,.16f,1,.72f,.3f); // lantern
  }
 }
 const auto dress=marketDress();
 for(const auto& part:dress.parts) m.parts.push_back(part);
 return m;
}
// Layer B is only the weather-varying floor surfaces: wet sheen, puddles,
// and the checker tiles whose colour follows per-tile surface wetness.
inline Model buildMarketHallWeatherModel(float wet,const std::array<float,kMarketHallTiles.size()>& tileWet) {
 Model m;
 auto add=[&](float x,float y,float z,float hx,float hy,float hz,float r,float g,float b,float rough,int tile=-1) {
  m.parts.push_back(ModelPart{transformMesh(boxMesh(hx,hy,hz),x,y,z,0),r,g,b,rough,0.f,tile});
 };
 if(wet>0.f) {
  add(0,-.015f,4.44f,kMarketFloorHalfWidth,.004f,6.34f,.25f-.08f*wet,.27f-.06f*wet,.29f-.03f*wet,.79f-.46f*wet);
  for(int i=0;i<3;i++) add(-5.f+5.f*static_cast<float>(i),.035f,1.5f+static_cast<float>(i),.55f*wet,.003f,.16f*wet,.23f,.31f,.39f,.16f,static_cast<int>(AtlasTile::Water));
 }
 for(std::size_t i=0;i<kMarketHallTiles.size();i++) {
  const float tw=tileWet[i];
  const float glaze=static_cast<float>((i*13)%7)*.009f;
  add(static_cast<float>(kMarketHallTiles[i][0]),0,static_cast<float>(kMarketHallTiles[i][1]),.98f,.015f,.98f,
      .32f+glaze-.13f*tw,.37f+glaze-.14f*tw,.38f+glaze-.12f*tw,.69f-.52f*tw,static_cast<int>(AtlasTile::Ceramic));
 }
 return m;
}
inline Model buildMarketHallWeatherModel(float wet,float tileWet) {
 std::array<float,kMarketHallTiles.size()> tiles{}; tiles.fill(tileWet);
 return buildMarketHallWeatherModel(wet,tiles);
}
inline Model buildMarketHallModel(float wet,const std::array<float,kMarketHallTiles.size()>& tileWet) {
 return mergeModels(buildMarketHallStaticModel(),buildMarketHallWeatherModel(wet,tileWet));
}

// Displays stay on the stall fronts and outside the walking and service lanes.
inline Model buildMarketDisplayModel() {
 Model model;
 constexpr std::array<std::array<float,3>,5> colors{{
  {.80f,.42f,.24f}, {.40f,.68f,.61f}, {.92f,.71f,.38f}, {.57f,.48f,.72f}, {.84f,.63f,.40f}
 }};
 auto add=[&](Mesh mesh,float x,float y,float z,float r,float g,float b,float rough,int tile=-1) {
  model.parts.push_back({transformMesh(std::move(mesh),x,y,z,0.f),r,g,b,rough,0.f,tile});
 };
 for(std::size_t i=0;i<colors.size();++i) {
  const auto& tint=colors[i];
  const float x=-8.f+4.f*static_cast<float>(i);
  add(boxMesh(.44f,.022f,.20f),x+.63f,1.38f,-9.54f,.56f,.31f,.16f,.63f,static_cast<int>(AtlasTile::Wood));
  for(int bowl=0;bowl<2;++bowl) {
   // The lathe turns over at the lip and continues down into the bowl.
   add(latheMesh({{0.f,.09f},{.09f,.155f},{.116f,.158f},{.117f,.139f},{.045f,.073f},{.046f,0.f}},10),
       x+.43f+.40f*static_cast<float>(bowl),1.40f,-9.54f,tint[0],tint[1],tint[2],.27f);
  }
  add(boxMesh(.021f,.21f,.016f),x-1.18f,2.62f,-9.64f,.34f,.24f,.16f,.57f);
  add(boxMesh(.31f,.17f,.018f),x-1.18f,2.27f,-9.64f,tint[0],tint[1],tint[2],.83f,static_cast<int>(AtlasTile::Apron));
 }
 return model;
}

// The opening uses a smaller play space than the district's Market shell.
// The teal threshold, clear approach, and two sides of the entrance line up
// with MarketOpening::blockedWalking and its doorway trigger.
inline Model buildMarketArrivalModel() {
 Model model;
 auto add=[&](float x,float y,float z,float sx,float sy,float sz,std::array<float,3> tint,float rough,int tile=-1) {
  model.parts.push_back({transformMesh(boxMesh(sx,sy,sz),x,y,z,0.f),tint[0],tint[1],tint[2],rough,0.f,tile});
 };
 constexpr int brick=static_cast<int>(AtlasTile::Brick), metal=static_cast<int>(AtlasTile::Metal);
 constexpr int glass=static_cast<int>(AtlasTile::Glass), ceramic=static_cast<int>(AtlasTile::Ceramic);
 constexpr std::array<float,3> stone{.77f,.65f,.49f}, frame{.16f,.25f,.28f};
 // Fill the frame around the playable plaza with a recessed side street and
 // a low contrast roofline. The opening collision and door stay on the plaza.
 add(0,-.18f,.8f,16.f,.05f,8.f,{.16f,.22f,.28f},.89f);
 for(float side:{-1.f,1.f}) {
  add(side*8.85f,-.11f,.1f,1.83f,.04f,6.f,{.26f,.36f,.40f},.82f,static_cast<int>(AtlasTile::Stone));
  add(side*10.65f,-.062f,.1f,.065f,.03f,6.f,{.48f,.53f,.51f},.76f);
 }
 for(int i=-2;i<=2;++i) {
  const float at=5.3f*static_cast<float>(i);
  const float height=2.2f+.52f*static_cast<float>((i+3)%3);
  add(at,height*.5f,-7.45f,2.56f,height*.5f,.55f,{.26f,.32f,.39f},.90f);
  add(at,height,-7.42f,2.63f,.09f,.62f,{.36f,.41f,.46f},.86f);
  if(i==0) continue;
  for(float window:{-.95f,.95f}) add(at+window,height-.62f,-6.87f,.34f,.28f,.034f,{.62f,.48f,.34f},.75f);
 }
 add(0,-.04f,0,7.f,.04f,5.f,{.27f,.34f,.37f},.85f,static_cast<int>(AtlasTile::Ground));
 for(int z=-3;z<=4;++z) {
  const float depth=static_cast<float>(z);
  for(float x:{-.78f,.78f}) add(x,.005f,depth,.755f,.005f,.48f,{.45f,.52f,.52f},.55f,ceramic);
 }
 for(float side:{-1.f,1.f}) {
  const float x=side*4.05f;
  add(x,1.47f,-4.35f,2.83f,1.47f,.36f,{.64f,.34f,.25f},.88f,brick);
  add(x,.28f,-3.96f,2.80f,.28f,.07f,stone,.77f);
  for(float offset:{-1.35f,1.35f}) {
   const float window=x+offset;
   add(window,1.74f,-3.95f,.87f,.80f,.075f,frame,.49f,metal);
   add(window,1.76f,-3.86f,.76f,.66f,.025f,{.42f,.69f,.74f},.19f,glass);
   add(window,1.76f,-3.82f,.025f,.66f,.025f,frame,.49f);
   add(window,1.58f,-3.82f,.76f,.025f,.025f,frame,.49f);
   add(window,.98f,-3.86f,.92f,.06f,.14f,stone,.74f);
  }
  add(side*1.28f,1.47f,-3.91f,.14f,1.47f,.14f,stone,.78f);
  add(side*1.30f,2.26f,-3.69f,.12f,.18f,.08f,{.99f,.68f,.29f},.25f);
 }
 add(0,2.96f,-4.15f,6.92f,.09f,.48f,stone,.74f);
 add(0,3.15f,-4.05f,2.24f,.16f,.52f,{.59f,.19f,.18f},.69f);
 for(int stripe=-4;stripe<=4;++stripe) {
  add(.46f*static_cast<float>(stripe),2.82f,-3.62f,.225f,.07f,.53f,
      stripe%2==0?std::array<float,3>{.91f,.70f,.42f}:std::array<float,3>{.74f,.23f,.20f},.82f);
 }
 add(0,.023f,-3.44f,1.14f,.01f,.26f,{.24f,.68f,.66f},.48f,ceramic);
 return model;
}
// The ramen counter (drawCounter without drawMarketHall/drawCustomer,
// which the caller draws separately). The diners sit at the counter with
// fullness bars and food trays. Twelve seats (expansion Phase F, D9):
// slots 0-3 keep their exact authored seats, colors, and fullness
// geometry, so a 4-player counter is unchanged part for part except the
// player number glyph (which replaces the dot markers, see below);
// slots 4-11 extend the row symmetrically at the same 1.2 spacing and
// the counter body/top extend to cover them. Colors are the 12 player
// colors (identical to playerColor in models.h, pinned by test).
// Numbers identify the diners: the 7-segment number glyph
// (player_number.h) sits at 1.85 for every seat, in the diner's color on
// a dark plate. The old (slot % 4) + 1 dots in tiers of four are gone:
// the number itself identifies the player, so no tier is needed, and the
// part count follows playerNumberPartCount instead of the dot count.
inline constexpr std::array<float,12> kCounterSeatX{{-1.8f,-0.6f,0.6f,1.8f,-3.0f,3.0f,-4.2f,4.2f,-5.4f,5.4f,-6.6f,6.6f}};
inline Model buildCounterModel(const Restaurant& r,unsigned presence) {
 Model m;
 auto add=[&](float x,float y,float z,float hx,float hy,float hz,float cr,float cg,float cb) {
  m.parts.push_back(ModelPart{transformMesh(boxMesh(hx,hy,hz),x,y,z,0),cr,cg,cb});
 };
 add(0,.55f,-9.08f,6.9f,.55f,.4f,.36f,.2f,.11f); // counter body
 add(0,1.13f,-9.08f,7.05f,.05f,.48f,.82f,.66f,.42f); // counter top
 add(0,2.25f,-9.63f,1.6f,.25f,.06f,.75f,.14f,.1f); // menu board
 for(int k=0;k<kFoodCount;k++) add(-1.2f+.6f*static_cast<float>(k),2.25f,-9.56f,.22f,.12f,.02f,.95f,.9f,.75f);
 add(0,.95f,-9.73f,.3f,.55f,.25f,.92f,.92f,.9f); // ticket machine
 add(0,1.72f,-9.73f,.22f,.22f,.22f,.85f,.7f,.55f);
 add(0,2.04f,-9.73f,.25f,.12f,.25f,1,1,1);
 static constexpr float colors[12][3]={{.2f,.68f,.95f},{1,.52f,.18f},{.7f,.4f,.9f},{.3f,.82f,.5f},{.92f,.92f,.88f},{.05f,.55f,.55f},{.9f,.15f,.2f},{.12f,.42f,.28f},{.62f,.86f,1.f},{.9f,.3f,.6f},{.55f,.38f,.2f},{.6f,.9f,.25f}};
 static constexpr float food[kFoodCount][3]={{1,.78f,.25f},{.45f,.25f,.12f},{.9f,.55f,.2f},{.92f,.88f,.75f},{.55f,.75f,.35f}};
 for(int i=0;i<12;i++) {
  if((presence&(1u<<i))==0) continue;
  const auto& c=colors[i]; const auto& d=r.diners[static_cast<std::size_t>(i)];
  const float x=kCounterSeatX[static_cast<std::size_t>(i)], z=-7.78f;
  add(x,.65f,z,.27f,.5f,.25f,c[0],c[1],c[2]); // seated body
  add(x,1.3f,z,.23f,.22f,.23f,.85f,.72f,.56f); // head
  add(x-.16f,.18f,z,.1f,.18f,.18f,.1f,.13f,.18f); // left foot
  add(x+.16f,.18f,z,.1f,.18f,.18f,.1f,.13f,.18f); // right foot
  appendPlayerNumber(m,x,1.85f,z,i+1,c[0],c[1],c[2]); // number, not dots: the digit identifies the diner
  add(x,2.1f,z,.4f,.03f,.05f,.15f,.12f,.1f); // fullness backdrop
  add(x-.4f+.4f*static_cast<float>(d.fullness)/100.f,2.11f,z+.01f,.4f*static_cast<float>(d.fullness)/100.f,.035f,.055f,.95f,.6f,.15f); // fullness fill
  if(tierOf(d.fullness)==HungerTier::Starving) appendHungerMark(m,x,2.40f,z); // Starving: red H above the fullness bar
  int slot=0;
  for(int k=0;k<kFoodCount;k++) for(int n=0;n<d.tray[static_cast<std::size_t>(k)];n++,slot++)
   add(x-.25f+.1f*static_cast<float>(slot),1.25f,-8.78f,.045f,.05f,.045f,food[k][0],food[k][1],food[k][2]); // tray items
 }
 return m;
}
} // namespace ramen
