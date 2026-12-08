// Sprint A material kit (visual re-haul, Ramen_Time_Visual_Guide PDF p. 3, 22-23).
// The kit is code, not assets: every mesh is generated from the mesh.h
// primitives (box, sphere, cylinder, cone), never loaded from a file, so the
// game stays offline-first and about 5 MB. There is no texture pipeline
// with files: materials are PBR-lite params (roughness, metalness, atlas
// tile) on top of the procedural albedo atlas (procedural_textures.h).
// The atlas tiles are detail maps; the part's base colour carries the hue.
// Flat parts keep textureSlot -1 and render exactly as before.
//
// Conventions:
// - Every builder returns a Model in LOCAL space, base at y=0, front toward
//   +z. Place a builder with transformModel (translate, rotate about Y).
// - Variation is deterministic: a seed picks patch placement, shade jitter,
//   and stone offsets through kitHash, so a kit model never changes after a
//   save restore or an LOD churn.
// - No cars, parked cars, traffic, or car props anywhere in the kit (canon).
//   The builder inventory kKitBuilders is the full list; the render-cost
//   harness asserts no entry names a vehicle.
// - Pink granite is reserved for the Burnside Fountain basin only
//   (03-scene-contract.md). Only buildFountainBasin emits it.
// - No save format change: the kit is visual only. RTWORLD stays version 6.
// - No gameplay move: kit placements in buildAreaKitModel sit outside the
//   walk bounds (facades at z about +/-10.28) and are reference layouts for
//   the harness. Sprint B/C places them against the trigger audit.
//
// Cache slot scheme (decided in Sprint A, per 03-scene-contract.md):
// GpuScene has 6 static slots (gfx.h:24). Slot 0 is the counter, slot 1 is
// the wet hall, slots 2-5 are the four players (native.cpp:169,178,184).
// Slots 0 and 1 are Market-only, so the kit needs exactly one slot:
// one combined static model per area, swapped on gate travel into slot 0
// outside the Market. In the Market the kit merges into the hall model
// (Sprint B1 native.cpp change). The slot count does not grow.
// Per frame the kit costs one cached draw and zero dynamic upload bytes:
// the model is uploaded once per GL context, not per frame.
#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include "mesh.h"
#include "world.h"
namespace ramen {
// Render-cost constants (gfx.h:15,24; native.cpp cached()).
// Scratch holds 8,190 LitVertex per flush; cached() throws past 65,536
// packed vertices; one LitVertex is 15 floats, 60 bytes.
inline constexpr std::size_t kKitScratchVertices=8190;
inline constexpr std::size_t kKitStaticCacheVertexLimit=65536;
inline constexpr std::size_t kKitLitVertexBytes=60;
inline constexpr int kKitGpuStaticSlots=6;
inline constexpr int kKitStaticSlotsNeeded=1; // one combined model per area
inline constexpr int kKitSlotIndex=0; // slot 0 outside the Market
inline constexpr int kKitDrawsPerFrame=1; // one cached draw per frame
inline constexpr std::size_t kKitPerFrameUploadBytes=0; // static, not per frame
// Fixed palette: flat RGB per part. Values are in [0,1].
// Sources: ~/workspace/ramen-time-visual-rehaul/reference/areas.md and
// manifest.md (gathered 2026-11-10). Each colour below is grounded in a
// named pack image; the manifest records the source URL and license.
inline constexpr std::array<float,3> kKitBrickAgeLight{0.64f,0.30f,0.20f}; // red/orange mill brick, kelley-02.jpg, portland-04.jpg
inline constexpr std::array<float,3> kKitBrickAgeDark{0.45f,0.22f,0.17f};
inline constexpr std::array<float,3> kKitBrickPatched{0.55f,0.38f,0.30f};
inline constexpr std::array<float,3> kKitBrickSoot{0.12f,0.11f,0.10f};
inline constexpr std::array<float,3> kKitMortar{0.78f,0.74f,0.68f};
inline constexpr std::array<float,3> kKitGraniteCurb{0.62f,0.62f,0.60f};
inline constexpr std::array<float,3> kKitPinkGranite{0.85f,0.62f,0.58f}; // fountain basin only
inline constexpr std::array<float,3> kKitCivicStone{0.86f,0.84f,0.78f}; // pale City Hall stone / white terra-cotta, common-01.jpg, portland-02.jpg
inline constexpr std::array<float,3> kKitClapboard{0.78f,0.78f,0.76f}; // gray three-decker clapboard, kelley-02.jpg
inline constexpr std::array<float,3> kKitMarketYellow{0.95f,0.78f,0.15f}; // Market awning and trim, market-04.jpg
inline constexpr std::array<float,3> kKitMarketGold{0.90f,0.60f,0.15f}; // 160 GREEN STREET transom, market-04.jpg
inline constexpr std::array<float,3> kKitMarketRedAwning{0.75f,0.15f,0.10f}; // flanking storefront awnings, market-04.jpg
inline constexpr std::array<float,3> kKitAwningBlack{0.12f,0.12f,0.12f}; // Kelley storefront awnings, kelley-02.jpg
inline constexpr std::array<float,3> kKitPaverRed{0.55f,0.22f,0.16f}; // Kelley brick paver crosswalk, kelley-02.jpg
inline constexpr std::array<float,3> kKitTactileYellow{0.90f,0.75f,0.10f}; // yellow tactile strips, kelley-02.jpg
inline constexpr std::array<float,3> kKitDinerCream{0.90f,0.86f,0.78f}; // Miss Worcester Diner body, southbridge-02.jpg
inline constexpr std::array<float,3> kKitDinerBlue{0.15f,0.35f,0.65f}; // diner pillar and awning stripes, southbridge-02.jpg
inline constexpr std::array<float,3> kKitNeonBlue{0.15f,0.35f,0.90f}; // neon tower column, southbridge-03.jpg
inline constexpr std::array<float,3> kKitNeonOrange{1.0f,0.55f,0.15f}; // neon tower panels, southbridge-03.jpg
inline constexpr std::array<float,3> kKitNeonPink{0.95f,0.45f,0.65f}; // pink cursive strip, southbridge-04.jpg
inline constexpr std::array<float,3> kKitSafetyYellow{0.95f,0.80f,0.10f}; // Technocopia safety accents, areas.md section 8
inline constexpr std::array<float,3> kKitSteelSash{0.12f,0.12f,0.13f};
inline constexpr std::array<float,3> kKitSteelBracket{0.20f,0.22f,0.24f};
inline constexpr std::array<float,3> kKitSteelGrate{0.55f,0.58f,0.60f};
inline constexpr std::array<float,3> kKitStainless{0.82f,0.84f,0.86f};
inline constexpr std::array<float,3> kKitGlassStorefront{0.35f,0.45f,0.52f};
inline constexpr std::array<float,3> kKitGlassFogged{0.62f,0.66f,0.66f};
inline constexpr std::array<float,3> kKitGlassUpperSash{0.45f,0.55f,0.62f};
inline constexpr std::array<float,3> kKitGroundPaving{0.50f,0.48f,0.44f};
inline constexpr std::array<float,3> kKitGroundAsphalt{0.28f,0.27f,0.26f};
inline constexpr std::array<float,3> kKitGroundSidewalk{0.72f,0.71f,0.68f};
inline constexpr std::array<float,3> kKitGroundIndoor{0.42f,0.42f,0.40f};
inline constexpr std::array<float,3> kKitSignBlade{0.85f,0.25f,0.15f};
inline constexpr std::array<float,3> kKitSignFascia{0.20f,0.20f,0.22f};
inline constexpr std::array<float,3> kKitSignPlaque{0.55f,0.45f,0.25f};
inline constexpr std::array<float,3> kKitSignNeon{1.0f,0.62f,0.20f};
inline constexpr std::array<float,3> kKitSignBacking{0.15f,0.12f,0.10f};
inline constexpr std::array<float,3> kKitMarketWood{0.45f,0.30f,0.16f};
inline constexpr std::array<float,3> kKitMenuBoard{0.15f,0.13f,0.10f};
inline constexpr std::array<float,3> kKitLanternWarm{1.0f,0.72f,0.30f};
inline constexpr std::array<float,3> kKitIndustryConduit{0.35f,0.38f,0.40f};
inline constexpr std::array<float,3> kKitIndustryTray{0.45f,0.45f,0.46f};
inline constexpr std::array<float,3> kKitIndustryPlate{0.50f,0.50f,0.48f};
inline constexpr std::array<float,3> kKitIndustryVent{0.30f,0.32f,0.33f};
inline constexpr std::array<float,3> kKitLakeStone{0.55f,0.53f,0.48f};
inline constexpr std::array<float,3> kKitLakeTimber{0.42f,0.33f,0.22f};
inline constexpr std::array<float,3> kKitLakeReed{0.30f,0.45f,0.25f};
inline constexpr std::array<float,3> kKitLakeBuoy{0.85f,0.35f,0.15f};
inline constexpr std::array<float,3> kKitLakeWater{0.30f,0.42f,0.44f};
inline constexpr std::array<float,3> kKitHistoryPedestal{0.60f,0.58f,0.54f};
inline constexpr std::array<float,3> kKitHistoryPanel{0.88f,0.86f,0.78f};
inline constexpr std::array<float,3> kKitTreeTrunk{0.35f,0.25f,0.16f};
inline constexpr std::array<float,3> kKitTreeCanopy{0.30f,0.48f,0.25f};
inline constexpr std::array<float,3> kKitTreeSoil{0.25f,0.20f,0.14f};
// Per-family PBR-lite materials. tex is an AtlasTile index, or -1 flat.
// Roughness 0 glossy, 1 matte; metalness 0 dielectric, 1 metal.
struct KitMaterial { int tex; float rough; float metal; };
inline constexpr KitMaterial kMatFlat{-1,0.85f,0.f};
inline constexpr KitMaterial kMatBrick{0,0.95f,0.f};
inline constexpr KitMaterial kMatStone{1,0.9f,0.f};
inline constexpr KitMaterial kMatWood{2,0.85f,0.f};
inline constexpr KitMaterial kMatSteel{3,0.5f,0.8f};
inline constexpr KitMaterial kMatStainless{3,0.35f,0.9f};
inline constexpr KitMaterial kMatGround{4,1.0f,0.f};
inline constexpr KitMaterial kMatWater{5,0.25f,0.f};
inline constexpr KitMaterial kMatFoliage{6,1.0f,0.f};
inline constexpr KitMaterial kMatGlass{7,0.2f,0.05f};
inline constexpr KitMaterial kMatLogo{kLogoTextureSlot,0.85f,0.f}; // Kuru Kuru logo plaque: the logo texture on GL_TEXTURE2, flat dielectric params; the base colour must stay white so the logo shows true colours (the shader multiplies).
// Full builder inventory. The harness asserts no entry names a vehicle.
inline constexpr std::array<const char*,33> kKitBuilders{{
 "buildBrickFacade","buildCivicFacade","buildSidewalkSlab","buildSteelSashWindow",
 "buildSillCoping","buildRecessedDoorway","buildAwning","buildLowWallPlanter",
 "buildDrainGrille","buildSignageBracket","buildTreePlanter","buildLoadingSillHoist",
 "buildStairStoop","buildMarketStool","buildMenuBoard","buildWarmLantern",
 "buildConduitRun","buildCableTray","buildFloorPlate","buildShoreStones",
 "buildLowDock","buildReeds","buildRowingBuoy","buildHistoryPedestal",
 "buildBladeSign","buildFoggedKitchenWindow","buildVent","buildGutter",
 "buildFountainBasin","buildLunchCar","buildClapboardFacade","buildPaverCrosswalk",
 "buildNeonTower"}};
// Deterministic 0..1 hash for stable per-seed variation.
inline float kitHash(unsigned seed,unsigned index) {
 unsigned h=seed*2654435761u+index*40503u;
 h^=h>>13; h*=0x5bd1e995u; h^=h>>15;
 return static_cast<float>(h%1000u)/1000.f;
}
inline std::size_t modelTriangleCount(const Model& m) {
 std::size_t n=0;
 for(const auto& p:m.parts) n+=p.mesh.vertices.size()/3;
 return n;
}
inline std::size_t modelVertexCount(const Model& m) {
 std::size_t n=0;
 for(const auto& p:m.parts) n+=p.mesh.vertices.size();
 return n;
}
inline bool modelMeshesValid(const Model& m) {
 for(const auto& p:m.parts) if(!validMesh(p.mesh)) return false;
 return true;
}
// Place a local-space model in the world: translate, rotate about Y.
inline Model transformModel(const Model& m,float tx,float ty,float tz,float rotY,float scale=1.f) {
 Model out;
 out.parts.reserve(m.parts.size());
 const bool rotated=(rotY!=0.f);
 const float c=rotated?std::cos(rotY):1.f, s=rotated?std::sin(rotY):0.f;
 for(const auto& p:m.parts) {
  Mesh mesh=p.mesh;
  transformMeshInPlace(mesh,tx,ty,tz,c,s,scale,rotated);
  out.parts.push_back(ModelPart{std::move(mesh),p.r,p.g,p.b,p.roughness,p.metalness,p.textureSlot});
 }
 return out;
}
inline Model transformModel(Model&& m,float tx,float ty,float tz,float rotY,float scale=1.f) {
 const bool rotated=(rotY!=0.f);
 const float c=rotated?std::cos(rotY):1.f, s=rotated?std::sin(rotY):0.f;
 for(auto& p:m.parts) {
  transformMeshInPlace(p.mesh,tx,ty,tz,c,s,scale,rotated);
  p.poseTag=0;
 }
 return std::move(m);
}
namespace kitDetail {
// Local add helpers shared by the builders below.
struct Adder {
 Model& m;
 void box(float x,float y,float z,float hx,float hy,float hz,const std::array<float,3>& c,KitMaterial mat=kMatFlat) {
  m.parts.push_back(ModelPart{transformMesh(boxMesh(hx,hy,hz),x,y,z,0),c[0],c[1],c[2],mat.rough,mat.metal,mat.tex});
 }
 void boxShade(float x,float y,float z,float hx,float hy,float hz,const std::array<float,3>& c,float shade,KitMaterial mat=kMatFlat) {
  m.parts.push_back(ModelPart{transformMesh(boxMesh(hx,hy,hz),x,y,z,0),c[0]*shade,c[1]*shade,c[2]*shade,mat.rough,mat.metal,mat.tex});
 }
 void mesh(const Mesh& mesh,float r,float g,float b,KitMaterial mat=kMatFlat) {
  m.parts.push_back(ModelPart{mesh,r,g,b,mat.rough,mat.metal,mat.tex});
 }
 void mesh(Mesh&& mesh,float r,float g,float b,KitMaterial mat=kMatFlat) {
  m.parts.push_back(ModelPart{std::move(mesh),r,g,b,mat.rough,mat.metal,mat.tex});
 }
};
} // namespace kitDetail
enum class BrickVariant { AgeLight, AgeDark, Patched, Soot };
// One facade implementation behind the brick and civic wrappers: panel,
// parapet, set-back top, corner returns, and a window bay rhythm (frame,
// glass, sill per window). The Patched variant adds one patch box at a
// seed-chosen bay; the Soot variant adds a soot streak under one sill.
inline Model buildFacadeImpl(float width,int stories,unsigned seed,const std::array<float,3>& face,const std::array<float,3>& trim,BrickVariant variant,KitMaterial faceMat) {
 Model m;
 kitDetail::Adder add{m};
 const float jitter=0.94f+0.12f*kitHash(seed,0);
 const float storyH=1.1f;
 const float h=static_cast<float>(stories)*storyH;
 add.boxShade(0,h/2,0,width/2,h/2,0.15f,face,jitter,faceMat); // main panel
 add.box(0,h+0.15f,0,width/2,0.15f,0.18f,trim,kMatStone); // parapet
 add.box(0,h-0.3f,0.1f,width/2-0.3f,0.3f,0.1f,face,faceMat); // set-back top
 add.box(-width/2+0.1f,h/2,0,0.1f,h/2,0.25f,trim,kMatStone); // corner returns
 add.box(width/2-0.1f,h/2,0,0.1f,h/2,0.25f,trim,kMatStone);
 const int bays=std::max(1,static_cast<int>(width/1.2f));
 for(int s=0;s<stories;s++) for(int b=0;b<bays;b++) {
  const float x=-width/2+(static_cast<float>(b)+0.5f)*width/static_cast<float>(bays);
  const float y=(static_cast<float>(s)+0.5f)*storyH;
  // Ground-floor centre bay is the door (Boss playtest 2026-12-08:
  // "It is not clear there is a door here"). Every facade used to
  // draw windows on the ground floor too, so the entrance read as
  // just another window. The door is tall, reaches the ground, is
  // wood rather than glass, and carries a push bar: shape, height,
  // and material, never colour alone. Same three boxes as the
  // window it replaces, so scene triangle budgets are unchanged.
  if(s==0 && b==bays/2) {
   add.box(x,0.85f,0.16f,0.42f,0.85f,0.03f,trim,kMatStone); // door frame, ground to lintel
   add.box(x,0.8f,0.18f,0.32f,0.8f,0.03f,kKitMarketWood,kMatWood); // door slab
   add.box(x,1.0f,0.23f,0.24f,0.035f,0.03f,kKitSteelSash,kMatSteel); // push bar
   continue;
  }
  add.box(x,y,0.16f,0.35f,0.45f,0.02f,trim,kMatSteel); // frame
  add.box(x,y,0.17f,0.28f,0.38f,0.02f,kKitGlassStorefront,kMatGlass); // glass
  add.box(x,y-0.48f,0.17f,0.4f,0.05f,0.06f,kKitGraniteCurb,kMatStone); // sill
 }
 if(variant==BrickVariant::Patched) {
  const int b=static_cast<int>(seed%static_cast<unsigned>(bays));
  const int s=static_cast<int>((seed/7)%static_cast<unsigned>(stories));
  const float x=-width/2+(static_cast<float>(b)+0.5f)*width/static_cast<float>(bays);
  const float y=(static_cast<float>(s)+0.5f)*storyH;
  add.box(x+0.45f,y+0.2f,0.16f,0.25f,0.2f,0.02f,kKitBrickPatched,kMatBrick); // patch
 }
 if(variant==BrickVariant::Soot) {
  const int b=static_cast<int>(seed%static_cast<unsigned>(bays));
  const float x=-width/2+(static_cast<float>(b)+0.5f)*width/static_cast<float>(bays);
  add.box(x,storyH-0.55f,0.16f,0.45f,0.12f,0.02f,kKitBrickSoot); // soot under a sill
 }
 return m;
}
inline Model buildBrickFacade(float width,int stories,BrickVariant variant,unsigned seed) {
 const auto& face=variant==BrickVariant::AgeDark?kKitBrickAgeDark:kKitBrickAgeLight;
 return buildFacadeImpl(width,stories,seed,face,kKitMortar,variant,kMatBrick);
}
inline Model buildCivicFacade(float width,int stories,unsigned seed) {
 return buildFacadeImpl(width,stories,seed,kKitCivicStone,kKitGraniteCurb,BrickVariant::AgeLight,kMatStone);
}
// Gray clapboard three-decker (Kelley Square, kelley-02.jpg): same facade
// rhythm as brick, wood siding face, stone trim.
inline Model buildClapboardFacade(float width,int stories,unsigned seed) {
 return buildFacadeImpl(width,stories,seed,kKitClapboard,kKitGraniteCurb,BrickVariant::AgeLight,kMatWood);
}
// Red brick paver crosswalk with yellow tactile strips at both ends
// (Kelley Square, kelley-02.jpg). Flat ground dressing, 0.05 tall at most,
// like the floor plates already placed inside walk bounds.
inline Model buildPaverCrosswalk(float length) {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.02f,0,length/2,0.02f,0.5f,kKitPaverRed,kMatGround); // paver field
 add.box(-length/2+0.15f,0.045f,0,0.15f,0.005f,0.5f,kKitTactileYellow,kMatGround); // tactile strips
 add.box(length/2-0.15f,0.045f,0,0.15f,0.005f,0.5f,kKitTactileYellow,kMatGround);
 return m;
}
// Neon tower (Southbridge, southbridge-03.jpg and southbridge-04.jpg):
// blue column, orange and red panels, pink strip, yellow flame finial.
// Coloured panels only: the kit renders no lettering, so no trademarked
// wording is copied. The single highest-recognition element in the pack.
inline Model buildNeonTower() {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.15f,0,0.45f,0.15f,0.35f,kKitSteelBracket,kMatSteel); // base
 add.box(0,1.9f,0,0.35f,1.9f,0.25f,kKitNeonBlue,kMatSteel); // blue column
 add.box(0,2.6f,0.26f,0.3f,0.5f,0.02f,kKitNeonOrange); // upper panel
 add.box(0,1.6f,0.26f,0.3f,0.4f,0.02f,kKitSignBlade); // mid panel, red
 add.box(0,0.9f,0.26f,0.3f,0.15f,0.02f,kKitNeonPink); // pink strip
 add.mesh(transformMesh(coneMesh(0.15f,0.5f,8),0,4.05f,0,0),kKitSignNeon[0],kKitSignNeon[1],kKitSignNeon[2]); // flame finial
 return m;
}
// Concrete sidewalk slab with a granite curb. Length runs along x.
inline Model buildSidewalkSlab(float length) {
 Model m; kitDetail::Adder add{m};
 add.box(0,0,0,length/2,0.05f,0.6f,kKitGroundSidewalk,kMatGround); // slab
 add.box(0,0.08f,-0.55f,length/2,0.08f,0.06f,kKitGraniteCurb,kMatStone); // curb, 0.16 high
 add.box(-length/4,0.051f,0,length/8,0.002f,0.6f,kKitGroundAsphalt); // seams
 add.box(length/4,0.051f,0,length/8,0.002f,0.6f,kKitGroundAsphalt);
 return m;
}
// Steel sash window: frame, mullions, glass, sill with flashing.
inline Model buildSteelSashWindow(float w=0.7f,float h=0.9f) {
 Model m; kitDetail::Adder add{m};
 add.box(0,h/2,0,w/2,h/2,0.03f,kKitSteelSash,kMatSteel); // frame
 add.box(0,h/2,0.02f,0.03f,h/2,0.02f,kKitSteelSash,kMatSteel); // mullions
 add.box(0,h/2,0.02f,w/2,0.03f,0.02f,kKitSteelSash,kMatSteel);
 add.box(0,h/2,0.01f,w/2-0.05f,h/2-0.05f,0.01f,kKitGlassUpperSash,kMatGlass); // glass
 add.box(0,0.02f,0.04f,w/2+0.05f,0.03f,0.06f,kKitSteelGrate,kMatSteel); // sill with flashing
 return m;
}
// Sill and coping profile, length along x.
inline Model buildSillCoping(float length) {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.05f,0,length/2,0.05f,0.08f,kKitGraniteCurb,kMatStone); // sill
 add.box(0,0.14f,0,length/2,0.04f,0.1f,kKitCivicStone,kMatStone); // coping
 return m;
}
// Recessed doorway: jambs, door, push bar, sill flashing, side-service
// door, utility riser.
inline Model buildRecessedDoorway() {
 Model m; kitDetail::Adder add{m};
 add.box(-0.55f,0.9f,0,0.1f,0.9f,0.12f,kKitCivicStone,kMatStone); // jambs
 add.box(0.55f,0.9f,0,0.1f,0.9f,0.12f,kKitCivicStone,kMatStone);
 add.box(0,0.9f,-0.05f,0.45f,0.9f,0.05f,kKitMarketWood,kMatWood); // door, recessed
 add.box(0,0.95f,0.02f,0.3f,0.04f,0.03f,kKitSteelSash,kMatSteel); // push bar
 add.box(0,0.03f,0.05f,0.6f,0.03f,0.08f,kKitSteelGrate,kMatSteel); // sill flashing
 add.box(1.1f,0.7f,0,0.25f,0.7f,0.06f,kKitSteelBracket,kMatSteel); // side-service door
 add.box(1.5f,0.6f,0,0.08f,0.6f,0.08f,kKitIndustryConduit); // utility riser
 return m;
}
// Projecting awning with brackets. Width runs along x. The canopy colour
// defaults to Market yellow (market-04.jpg); Kelley passes black,
// Southbridge passes red for the flanking storefronts.
inline Model buildAwning(float width,const std::array<float,3>& canopy=kKitMarketYellow) {
 Model m; kitDetail::Adder add{m};
 add.box(0,0,0.25f,width/2,0.05f,0.5f,canopy); // canopy
 add.box(-width/2+0.15f,-0.15f,0.1f,0.05f,0.15f,0.05f,kKitSteelBracket,kMatSteel); // brackets
 add.box(width/2-0.15f,-0.15f,0.1f,0.05f,0.15f,0.05f,kKitSteelBracket,kMatSteel);
 return m;
}
// Low wall and planter. Length runs along x.
inline Model buildLowWallPlanter(float length) {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.25f,0,length/2,0.25f,0.3f,kKitBrickAgeLight,kMatBrick); // wall
 add.box(0,0.5f,0,length/2-0.1f,0.05f,0.25f,kKitTreeSoil); // soil
 add.mesh(transformMesh(sphereMesh(0.25f,4,6),-length/4,0.75f,0,0),kKitTreeCanopy[0],kKitTreeCanopy[1],kKitTreeCanopy[2],kMatFoliage);
 add.mesh(transformMesh(sphereMesh(0.25f,4,6),length/4,0.75f,0,0),kKitTreeCanopy[0],kKitTreeCanopy[1],kKitTreeCanopy[2],kMatFoliage);
 return m;
}
// Drain and grille, flat on the ground.
inline Model buildDrainGrille() {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.01f,0,0.4f,0.02f,0.3f,kKitGroundAsphalt); // drain
 add.box(-0.2f,0.03f,0,0.06f,0.01f,0.3f,kKitSteelGrate,kMatSteel); // grate bars
 add.box(0,0.03f,0,0.06f,0.01f,0.3f,kKitSteelGrate,kMatSteel);
 add.box(0.2f,0.03f,0,0.06f,0.01f,0.3f,kKitSteelGrate,kMatSteel);
 return m;
}
// Signage bracket (structural) with a hung sign.
inline Model buildSignageBracket() {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.9f,-0.1f,0.05f,0.05f,0.5f,kKitSteelBracket,kMatSteel); // arm
 add.box(0,0.7f,0.25f,0.02f,0.2f,0.02f,kKitSteelBracket,kMatSteel); // chains
 add.box(0,0.7f,-0.25f,0.02f,0.2f,0.02f,kKitSteelBracket,kMatSteel);
 add.box(0,0.45f,0,0.4f,0.25f,0.04f,kKitSignFascia); // hung sign
 return m;
}
// Tree and planter: trunk cylinder, two canopy spheres, soil patch.
inline Model buildTreePlanter() {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.2f,0,0.5f,0.2f,0.5f,kKitGraniteCurb,kMatStone); // planter
 add.box(0,0.4f,0,0.45f,0.02f,0.45f,kKitTreeSoil); // soil
 add.mesh(transformMesh(cylinderMesh(0.09f,1.2f,8),0,1.0f,0,0),kKitTreeTrunk[0],kKitTreeTrunk[1],kKitTreeTrunk[2],kMatWood);
 add.mesh(transformMesh(sphereMesh(0.55f,6,8),0,2.0f,0,0),kKitTreeCanopy[0],kKitTreeCanopy[1],kKitTreeCanopy[2],kMatFoliage);
 add.mesh(transformMesh(sphereMesh(0.4f,6,8),0.35f,1.7f,0,0),kKitTreeCanopy[0],kKitTreeCanopy[1],kKitTreeCanopy[2],kMatFoliage);
 return m;
}
// Loading sill and hoist bracket (Canal only).
inline Model buildLoadingSillHoist() {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.9f,0,0.6f,0.08f,0.4f,kKitIndustryPlate,kMatSteel); // sill
 add.box(0,1.3f,0,0.08f,0.4f,0.08f,kKitSteelBracket,kMatSteel); // hoist bracket
 add.mesh(transformMesh(cylinderMesh(0.05f,0.3f,6),0,0.85f,0.25f,0),kKitSteelSash[0],kKitSteelSash[1],kKitSteelSash[2],kMatSteel); // hook
 add.box(0,1.0f,0.25f,0.02f,0.2f,0.02f,kKitIndustryConduit); // rope
 return m;
}
// Stair and stoop (Technocopia lobby, Miss Ramen entry): three steps.
inline Model buildStairStoop() {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.075f,0.3f,0.7f,0.075f,0.2f,kKitGroundSidewalk,kMatGround); // steps
 add.box(0,0.225f,0.1f,0.7f,0.075f,0.2f,kKitGroundSidewalk,kMatGround);
 add.box(0,0.375f,-0.1f,0.7f,0.075f,0.2f,kKitGroundSidewalk,kMatGround);
 add.box(0,0.45f,-0.35f,0.7f,0.05f,0.25f,kKitGroundSidewalk,kMatGround); // stoop slab
 add.box(-0.65f,0.5f,0,0.05f,0.5f,0.05f,kKitSteelBracket,kMatSteel); // rails
 add.box(0.65f,0.5f,0,0.05f,0.5f,0.05f,kKitSteelBracket,kMatSteel);
 return m;
}
// Market stool: seat plus four legs.
inline Model buildMarketStool() {
 Model m; kitDetail::Adder add{m};
 add.mesh(transformMesh(cylinderMesh(0.22f,0.06f,6),0,0.45f,0,0),kKitMarketWood[0],kKitMarketWood[1],kKitMarketWood[2],kMatWood); // seat
 for(float sx:{-1.f,1.f}) for(float sz:{-1.f,1.f})
  add.mesh(transformMesh(cylinderMesh(0.03f,0.45f,6),sx*0.16f,0.225f,sz*0.16f,0),kKitSteelBracket[0],kKitSteelBracket[1],kKitSteelBracket[2],kMatSteel);
 return m;
}
// Menu board with three chalk lines.
inline Model buildMenuBoard() {
 Model m; kitDetail::Adder add{m};
 add.box(0,1.2f,0,0.5f,0.4f,0.03f,kKitMenuBoard); // board
 add.box(0,1.35f,0.04f,0.4f,0.03f,0.01f,kKitHistoryPanel);
 add.box(0,1.2f,0.04f,0.35f,0.03f,0.01f,kKitHistoryPanel);
 add.box(0,1.05f,0.04f,0.3f,0.03f,0.01f,kKitHistoryPanel);
 return m;
}
// Warm lantern: housing, bright core, suspension line.
inline Model buildWarmLantern() {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.7f,0,0.16f,0.2f,0.16f,kKitSignBacking); // housing
 add.box(0,0.7f,0,0.11f,0.14f,0.11f,kKitLanternWarm); // warm core
 add.box(0,0.95f,0,0.01f,0.1f,0.01f,kKitSteelBracket,kMatSteel); // suspension line
 return m;
}
// Vertical conduit run with clips (industry riser).
inline Model buildConduitRun() {
 Model m; kitDetail::Adder add{m};
 add.mesh(transformMesh(cylinderMesh(0.06f,2.0f,8),0,1.0f,0,0),kKitIndustryConduit[0],kKitIndustryConduit[1],kKitIndustryConduit[2],kMatSteel);
 add.box(0,0.5f,0.08f,0.1f,0.04f,0.03f,kKitSteelBracket,kMatSteel); // clips
 add.box(0,1.5f,0.08f,0.1f,0.04f,0.03f,kKitSteelBracket,kMatSteel);
 return m;
}
// Cable tray, length along x.
inline Model buildCableTray(float length) {
 Model m; kitDetail::Adder add{m};
 add.box(0,0,0,length/2,0.03f,0.15f,kKitIndustryTray,kMatSteel); // tray
 add.box(0,0.03f,0.14f,length/2,0.03f,0.02f,kKitIndustryTray,kMatSteel);
 add.box(0,0.03f,-0.14f,length/2,0.03f,0.02f,kKitIndustryTray,kMatSteel);
 return m;
}
// Floor plate with four bolts.
inline Model buildFloorPlate() {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.02f,0,0.5f,0.02f,0.5f,kKitIndustryPlate,kMatSteel); // plate
 for(float sx:{-1.f,1.f}) for(float sz:{-1.f,1.f})
  add.box(sx*0.4f,0.045f,sz*0.4f,0.03f,0.01f,0.03f,kKitSteelSash,kMatSteel);
 return m;
}
// Shore stones (lake): five low spheres, offsets from the seed.
inline Model buildShoreStones(unsigned seed) {
 Model m; kitDetail::Adder add{m};
 for(int i=0;i<5;i++) {
  const float x=(kitHash(seed,static_cast<unsigned>(i))-0.5f)*2.4f;
  const float z=(kitHash(seed,static_cast<unsigned>(i)+10u)-0.5f)*1.2f;
  const float r=0.18f+0.14f*kitHash(seed,static_cast<unsigned>(i)+20u);
  add.mesh(transformMesh(sphereMesh(r,4,6),x,r*0.6f,z,0),kKitLakeStone[0],kKitLakeStone[1],kKitLakeStone[2],kMatStone);
 }
 return m;
}
// Low dock: four planks on two supports.
inline Model buildLowDock() {
 Model m; kitDetail::Adder add{m};
 for(int i=0;i<4;i++) add.box(0,0.15f,-0.6f+0.4f*static_cast<float>(i),0.8f,0.03f,0.18f,kKitLakeTimber,kMatWood); // planks
 add.box(-0.6f,0.07f,0,0.08f,0.07f,0.9f,kKitLakeTimber,kMatWood); // supports
 add.box(0.6f,0.07f,0,0.08f,0.07f,0.9f,kKitLakeTimber,kMatWood);
 return m;
}
// Sparse reeds: five thin cylinders.
inline Model buildReeds() {
 Model m; kitDetail::Adder add{m};
 for(int i=0;i<5;i++) {
  const float x=-0.8f+0.4f*static_cast<float>(i);
  const float h=0.6f+0.2f*static_cast<float>(i%2);
  add.mesh(transformMesh(cylinderMesh(0.03f,h,6),x,h/2,0.1f*static_cast<float>(i%2),0),kKitLakeReed[0],kKitLakeReed[1],kKitLakeReed[2],kMatFoliage);
 }
 return m;
}
// Rowing buoy: small sphere with a top marker.
inline Model buildRowingBuoy() {
 Model m; kitDetail::Adder add{m};
 add.mesh(transformMesh(sphereMesh(0.18f,4,6),0,0.12f,0,0),kKitLakeBuoy[0],kKitLakeBuoy[1],kKitLakeBuoy[2]);
 add.box(0,0.32f,0,0.05f,0.05f,0.05f,kKitSignBlade);
 return m;
}
// Informational pedestal with a tilted-look panel. The panel is a thin
// box, not a true tilt: the kit has no X rotation, so the tilt is faked
// by offsetting the panel toward the viewer. Content stays in examine
// text, never in rendered lettering.
inline Model buildHistoryPedestal() {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.55f,0,0.25f,0.55f,0.2f,kKitHistoryPedestal,kMatStone); // pedestal
 add.box(0,1.2f,0.08f,0.35f,0.25f,0.02f,kKitHistoryPanel); // panel
 return m;
}
// Projecting blade sign: backing, warm neon-look trim, bracket.
inline Model buildBladeSign() {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.9f,0,0.05f,0.35f,0.25f,kKitSignBacking); // backing
 add.box(0,0.9f,0.26f,0.06f,0.3f,0.02f,kKitSignNeon); // neon-look trim, never a light
 add.box(0,1.25f,-0.1f,0.04f,0.04f,0.3f,kKitSteelBracket,kMatSteel); // bracket
 return m;
}
// Fogged kitchen window: frame, fogged glass, sill.
inline Model buildFoggedKitchenWindow() {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.45f,0,0.35f,0.45f,0.03f,kKitSteelSash,kMatSteel); // frame
 add.box(0,0.45f,0.01f,0.28f,0.38f,0.01f,kKitGlassFogged,kMatGlass); // fogged glass
 add.box(0,0.02f,0.04f,0.4f,0.03f,0.06f,kKitSteelGrate,kMatSteel); // sill
 return m;
}
// Vent: housing plus three slats.
inline Model buildVent() {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.3f,0,0.3f,0.3f,0.05f,kKitIndustryVent,kMatSteel); // housing
 for(int i=0;i<3;i++) add.box(0,0.15f+0.15f*static_cast<float>(i),0.06f,0.25f,0.03f,0.02f,kKitSteelGrate,kMatSteel); // slats
 return m;
}
// Gutter, length along x.
inline Model buildGutter(float length) {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.03f,0,length/2,0.03f,0.08f,kKitSteelGrate,kMatSteel);
 return m;
}
// Burnside Fountain basin: pink granite rim, the only pink granite in the
// kit. The boy-on-turtle is abstract: a small sphere and a low box.
inline Model buildFountainBasin() {
 Model m; kitDetail::Adder add{m};
 add.mesh(transformMesh(cylinderMesh(1.2f,0.3f,12),0,0.15f,0,0),kKitLakeWater[0],kKitLakeWater[1],kKitLakeWater[2],kMatWater); // basin water
 for(float a:{0.f,1.5708f,3.14159f,4.71239f}) {
  const float x=std::cos(a)*1.2f, z=std::sin(a)*1.2f;
  add.box(x,0.2f,z,0.3f,0.2f,0.3f,kKitPinkGranite,kMatStone); // pink granite rim
 }
 add.mesh(transformMesh(sphereMesh(0.18f,4,6),0,0.55f,0,0),kKitCivicStone[0],kKitCivicStone[1],kKitCivicStone[2],kMatStone); // boy, abstract
 add.box(0,0.35f,0,0.3f,0.1f,0.4f,kKitGraniteCurb,kMatStone); // turtle, abstract
 return m;
}
// Compact cream lunch car (Southbridge, southbridge-02.jpg): cream body,
// blue pillar, striped blue-and-white awning, strip windows, entry steps.
// Rounded roof corners are approximated by a narrower roof box.
inline Model buildLunchCar() {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.8f,0,1.5f,0.8f,0.6f,kKitDinerCream); // cream body, painted not bare metal
 add.box(0,1.65f,0,1.4f,0.08f,0.55f,kKitSteelBracket,kMatSteel); // roof
 for(int i=0;i<3;i++) add.box(-0.9f+0.9f*static_cast<float>(i),1.1f,0.62f,0.35f,0.3f,0.02f,kKitGlassStorefront,kMatGlass); // strip windows
 add.box(0,0.1f,0.7f,0.5f,0.1f,0.2f,kKitIndustryPlate,kMatSteel); // entry steps
 add.box(0,0.02f,0.7f,0.5f,0.02f,0.2f,kKitGroundSidewalk,kMatGround);
 add.box(-1.2f,0.8f,0.62f,0.08f,0.8f,0.04f,kKitDinerBlue,kMatSteel); // blue pillar
 for(int i=0;i<4;i++) add.box(-0.45f+0.3f*static_cast<float>(i),1.55f,0.65f,0.15f,0.03f,0.25f,i%2==0?kKitDinerBlue:kKitHistoryPanel,kMatGround); // striped awning
 return m;
}
// Convergence disc (Common, gated, hidden until unlocked): a stone and
// bronze ritual disc with seven recessed bowl seats.
inline Model buildConvergenceDisc() {
 Model m; kitDetail::Adder add{m};
 add.mesh(transformMesh(cylinderMesh(1.5f,0.12f,12),0,0.06f,0,0),kKitHistoryPedestal[0],kKitHistoryPedestal[1],kKitHistoryPedestal[2],kMatStone); // disc
 for(int i=0;i<7;i++) {
  const float a=static_cast<float>(i)*0.8976f;
  add.mesh(transformMesh(cylinderMesh(0.22f,0.06f,6),std::cos(a)*1.0f,0.14f,std::sin(a)*1.0f,0),kKitSignPlaque[0],kKitSignPlaque[1],kKitSignPlaque[2]); // bowl seats
 }
 for(float a:{0.f,1.5708f,3.14159f,4.71239f})
  add.box(std::cos(a)*1.5f,0.06f,std::sin(a)*1.5f,0.2f,0.06f,0.2f,kKitSignPlaque); // rim markers
 return m;
}
// Per-area kit budgets from 03-scene-contract.md (triangles, static cached).
inline constexpr std::array<std::size_t,10> kKitAreaBudgets{{3300,3900,3800,4100,3000,2100,3000,3000,2000,2300}};
inline constexpr std::size_t kKitTotalBudget=25000;
inline constexpr std::size_t kKitConvergenceDiscBudget=400;
// One combined static model per area, built only from kit builders.
// Placements are reference layouts outside the walk bounds (facades at
// z about +/-10.28); Sprint B/C places them against the trigger audit.
inline Model buildAreaKitModel(AreaId area) {
 Model m;
 auto place=[&](const Model& part,float x,float y,float z,float rotY=0.f) {
  for(const auto& p:transformModel(part,x,y,z,rotY).parts) m.parts.push_back(p);
 };
 auto boxAt=[&](float x,float y,float z,float hx,float hy,float hz,const std::array<float,3>& c,KitMaterial mat=kMatFlat) {
  m.parts.push_back(ModelPart{transformMesh(boxMesh(hx,hy,hz),x,y,z,0),c[0],c[1],c[2],mat.rough,mat.metal,mat.tex});
 };
 switch(area) {
 case AreaId::Market:
  place(buildBrickFacade(6,3,BrickVariant::AgeLight,11),0,0,-10.28f);
  place(buildBrickFacade(6,3,BrickVariant::AgeDark,23),0,0,10.28f,3.14159f);
  place(buildAwning(3),-3,1.6f,-10.03f); // yellow Market awning, market-04.jpg
  place(buildAwning(2.5f,kKitMarketRedAwning),3,1.6f,-10.03f); // red flanking awning
  place(buildSignageBracket(),3,2.2f,-10.08f);
  place(buildBladeSign(),-5,2.0f,-10.08f);
  place(buildMarketStool(),-1.5f,0,-3.2f);
  place(buildMarketStool(),0,0,-3.2f);
  place(buildMarketStool(),1.5f,0,-3.2f);
  place(buildMenuBoard(),2.5f,1.2f,-9.98f);
  place(buildWarmLantern(),-4,2.8f,-9.98f);
  place(buildWarmLantern(),4,2.8f,-9.98f);
  place(buildSidewalkSlab(14),0,0,-9.68f);
  break;
 case AreaId::Canal:
  place(buildBrickFacade(6,3,BrickVariant::AgeDark,31),-3.5f,0,-10.28f);
  place(buildBrickFacade(6,3,BrickVariant::Soot,47),3.5f,0,-10.28f);
  place(buildBrickFacade(4,2,BrickVariant::Patched,59),0,0,10.28f,3.14159f);
  place(buildLoadingSillHoist(),5.5f,0,-9.98f);
  place(buildConduitRun(),-5.5f,0,-10.08f);
  place(buildDrainGrille(),0,0,-9.48f);
  place(buildHistoryPedestal(),-2,0,-3.5f);
  place(buildVent(),2,1.5f,-10.08f);
  boxAt(-4,0.3f,-10.08f,0.15f,0.2f,0.05f,kKitSteelBracket,kMatSteel); // meter
  boxAt(-1,0.4f,-10.08f,0.2f,0.25f,0.03f,kKitSignPlaque); // plaque
  place(buildGutter(4),1,0.05f,-10.08f);
  boxAt(4.5f,0.5f,-10.08f,0.3f,0.25f,0.03f,kKitBrickPatched,kMatBrick); // patched brick
  break;
 case AreaId::KelleySquare:
  place(buildBrickFacade(4,2,BrickVariant::AgeLight,71),-4,0,-10.28f);
  place(buildBrickFacade(4,2,BrickVariant::Patched,83),4,0,10.28f,3.14159f);
  place(buildClapboardFacade(4,3,97),0,0,-10.28f); // gray clapboard three-decker, kelley-02.jpg
  boxAt(-0.9f,3.4f,-10.08f,0.5f,0.05f,0.3f,kKitMarketWood,kMatWood); // stacked porches
  boxAt(0.9f,3.4f,-10.08f,0.5f,0.05f,0.3f,kKitMarketWood,kMatWood);
  boxAt(0,2.3f,-10.08f,0.5f,0.05f,0.3f,kKitMarketWood,kMatWood);
  place(buildAwning(2.5f,kKitAwningBlack),-4,1.6f,-10.03f); // black storefront awning, kelley-02.jpg
  place(buildPaverCrosswalk(3),-2.5f,0,0); // red brick paver crosswalks, kelley-02.jpg
  place(buildPaverCrosswalk(3),2.5f,0,0);
  place(buildTreePlanter(),5.5f,0,-3.0f);
  place(buildLowWallPlanter(3),-5.5f,0,3.0f);
  place(buildSidewalkSlab(10),0,0,9.68f);
  break;
 case AreaId::WorcesterCommon:
  place(buildCivicFacade(8,3,101),0,0,-10.28f); // City Hall silhouette
  place(buildFountainBasin(),-2,0,0);
  place(buildHistoryPedestal(),2,0,-2);
  place(buildHistoryPedestal(),-4,0,2);
  place(buildTreePlanter(),5.5f,0,-3.0f);
  place(buildTreePlanter(),-5.5f,0,3.0f);
  place(buildSidewalkSlab(10),0,0,-9.68f);
  place(buildSidewalkSlab(10),0,0,9.68f);
  break;
 case AreaId::PortlandStreet:
  place(buildBrickFacade(6,4,BrickVariant::AgeDark,113),-3,0,-10.28f); // Printers modules
  place(buildBrickFacade(6,4,BrickVariant::AgeDark,127),3,0,-10.28f);
  place(buildCivicFacade(6,2,131),0,0,10.28f,3.14159f); // Union Station vista
  place(buildHistoryPedestal(),-5,0,2); // ledger office dressing
  place(buildSillCoping(3),-5,0,3.0f);
  place(buildDrainGrille(),5,0,3.0f);
  break;
 case AreaId::TechnocopiaLobby:
  place(buildRecessedDoorway(),0,0,-10.28f);
  place(buildStairStoop(),-3,0,-9.48f);
  place(buildFloorPlate(),2,0,-3.5f);
  place(buildCableTray(4),0,2.5f,-10.08f);
  place(buildConduitRun(),5,0,-10.08f);
  place(buildVent(),-5,0.5f,-10.08f);
  place(buildHistoryPedestal(),4,0,3.0f); // wall directory
  boxAt(-4,0.3f,3.0f,0.4f,0.3f,0.3f,kKitSafetyYellow); // closed delivery tote, safety yellow
  place(buildMarketStool(),3,0,2.0f); // rolling stool
  break;
 case AreaId::TechnocopiaResearch:
  for(int i=0;i<5;i++) { // five research stations
   const float x=-5.f+2.5f*static_cast<float>(i);
   boxAt(x,0.5f,-3.0f,0.9f,0.05f,0.4f,kKitStainless,kMatStainless); // bench
   boxAt(x,1.2f,-3.3f,0.9f,0.03f,0.2f,kKitIndustryTray,kMatSteel); // shelf
   boxAt(x,0.6f,-3.0f,0.2f,0.1f,0.15f,kKitIndustryPlate,kMatSteel); // tray
   boxAt(x,0.9f,-3.0f,0.05f,0.3f,0.05f,kKitSteelBracket,kMatSteel); // lamp post
   boxAt(x,1.5f,-3.3f,0.7f,0.4f,0.03f,kKitGroundPaving); // pegboard
  }
  place(buildCableTray(8),0,2.8f,0);
  place(buildFloorPlate(),-3,0,2.0f);
  place(buildFloorPlate(),3,0,2.0f);
  place(buildConduitRun(),-6,0,-3.5f);
  break;
 case AreaId::SouthbridgeStreet:
  place(buildBrickFacade(4,2,BrickVariant::AgeLight,139),-5,0,-10.28f); // Miss Ramen
  place(buildBrickFacade(6,2,BrickVariant::Patched,149),0,0,-10.28f); // Totality wall
  boxAt(0,1.8f,-10.08f,1.2f,0.8f,0.03f,kKitSignBlade); // original placeholder mural
  place(buildBrickFacade(4,2,BrickVariant::AgeDark,157),5,0,10.28f,3.14159f); // Betty's
  place(buildLunchCar(),-2,0,3.0f);
  place(buildNeonTower(),6.5f,0,-10.08f); // neon tower, southbridge-03.jpg and southbridge-04.jpg
  place(buildBladeSign(),4,2.0f,-10.08f);
  place(buildAwning(3,kKitMarketRedAwning),-5,1.6f,-10.03f);
  place(buildDrainGrille(),2,0,3.5f);
  boxAt(-1,0.3f,3.5f,0.08f,0.3f,0.08f,kKitSteelBracket,kMatSteel); // bollards
  boxAt(0,0.3f,3.5f,0.08f,0.3f,0.08f,kKitSteelBracket,kMatSteel);
  boxAt(1,0.3f,3.5f,0.08f,0.3f,0.08f,kKitSteelBracket,kMatSteel);
  break;
 case AreaId::NorwichStreet:
  place(buildBrickFacade(4,3,BrickVariant::AgeLight,163),-3,0,-10.28f);
  place(buildBrickFacade(4,3,BrickVariant::AgeDark,173),3,0,10.28f,3.14159f);
  place(buildSillCoping(2),-5,0,-3.0f); // alley module
  place(buildDrainGrille(),-5,0,-2.0f);
  place(buildHistoryPedestal(),0,0,-3.0f); // AAS placard
  boxAt(5,0.8f,3.0f,0.3f,0.5f,0.05f,kKitHistoryPanel); // film stand
  boxAt(5,0.2f,3.0f,0.05f,0.2f,0.05f,kKitSteelBracket,kMatSteel);
  break;
 case AreaId::QuinsigamondLake:
  boxAt(0,0.02f,6.98f,7.0f,0.02f,2.0f,kKitLakeWater,kMatWater); // water plane
  place(buildShoreStones(181),-4,0,7.98f);
  place(buildLowDock(),4,0,7.48f);
  place(buildReeds(),-2,0,8.28f);
  place(buildRowingBuoy(),6,0,6.98f);
  place(buildFloorPlate(),5,0,7.98f); // brine platform dressing
  break;
 // Wave 2 uses districtLook marks and has no material-kit model.
 case AreaId::ShrewsburyStreet:
 case AreaId::ElmPark:
 case AreaId::Count:
  break;
 }
 // Lake brine dressing needs two jars and a gauge; they are boxes and a
 // cylinder placed directly, after the switch, to keep the case tidy.
 if(area==AreaId::QuinsigamondLake) {
  m.parts.push_back(ModelPart{transformMesh(cylinderMesh(0.08f,0.3f,6),5.4f,0.35f,7.98f,0),kKitStainless[0],kKitStainless[1],kKitStainless[2],kMatStainless.rough,kMatStainless.metal,kMatStainless.tex}); // gauge
  boxAt(4.6f,0.25f,7.98f,0.08f,0.15f,0.08f,kKitGlassStorefront,kMatGlass); // sampling jars
  boxAt(4.8f,0.25f,7.98f,0.08f,0.15f,0.08f,kKitGlassStorefront,kMatGlass);
 }
 return m;
}
// The heaviest single kit composition: one of every primitive and family
// prop, for the scratch-capacity check. The clapboard facade is a facade
// variant (same implementation as the brick facade) and is checked
// separately, with the fountain, lunch car, and Convergence disc.
inline Model buildFullKitDemo() {
 Model m;
 auto addModel=[&](const Model& part) {
  for(const auto& p:part.parts) m.parts.push_back(p);
 };
 addModel(buildBrickFacade(4,2,BrickVariant::Patched,7));
 addModel(buildCivicFacade(4,2,13));
 addModel(buildSidewalkSlab(6));
 addModel(buildSteelSashWindow());
 addModel(buildSillCoping(3));
 addModel(buildRecessedDoorway());
 addModel(buildAwning(3));
 addModel(buildLowWallPlanter(3));
 addModel(buildDrainGrille());
 addModel(buildSignageBracket());
 addModel(buildTreePlanter());
 addModel(buildLoadingSillHoist());
 addModel(buildStairStoop());
 addModel(buildMarketStool());
 addModel(buildMenuBoard());
 addModel(buildWarmLantern());
 addModel(buildConduitRun());
 addModel(buildCableTray(3));
 addModel(buildFloorPlate());
 addModel(buildShoreStones(19));
 addModel(buildLowDock());
 addModel(buildReeds());
 addModel(buildRowingBuoy());
 addModel(buildHistoryPedestal());
 addModel(buildBladeSign());
 addModel(buildFoggedKitchenWindow());
 addModel(buildVent());
 addModel(buildGutter(3));
 addModel(buildPaverCrosswalk(3));
 addModel(buildNeonTower());
 return m;
}
} // namespace ramen
