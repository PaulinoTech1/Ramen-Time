// NPC figures as detailed as the playable character.
//
// The roster NPCs, the Southbridge NPCs, the Market regular, and the
// Kuru Kuru cook were drawn by drawPerson in native.cpp: six flat
// box() calls (body, apron, head box, two eye dots, hair box), no
// limbs, no facing, no identity beyond a tint. The playable character
// (buildPlayerModel in models.h) is an articulated mesh model: tapered
// torso, spherical head, two legs, two arms, apron, face, per-player
// headwear, and a back item. This header brings every NPC to that
// level: the same part layout, the same proportions, a spherical head,
// legs and arms, an apron or scarf or tie where the role calls for
// one, per-NPC headwear, and a back or side item that identifies them
// from behind. Body colours are the existing kResident / kLocal tints
// (native.cpp), so the palette does not change; only the figure does.
//
// NPCs stand at fixed positions, so there is no walk swing. They get
// a tiny idle bob (breathing) driven by ticks, the same driver shape
// as the pedestrian walk bob. Facing is rotY, 0 is south, toward the
// viewer; the couple face each other. NPCs are drawn per frame in
// drawDistrict (not cached), so the bob is safe.
//
// Anime Worcester Stage F: buildNpcModel dispatches to the sculpted
// builder (buildAnimeNpcModel, shared anime vocabulary, Neutral
// face) and falls back to the verbatim legacy builder below when
// validation fails, so an NPC can never render blank. The sculpted
// builder keeps the legacy part order, colours, facing, height
// scaling, and bob exactly; only the geometry and materials move,
// per the style guide (sections 2-4). The NpcLook tables are
// unchanged: positions, triggers, dialogue, and Batch C behaviour
// are untouched by this stage.
#pragma once
#include <array>
#include <cmath>
#include "anime_kit.h"
#include "mesh.h"
#include "southbridge_npcs.h"
#include "worcester_npcs.h"
namespace ramen {
// Headwear, front item, and back or side item. Mirrors the player's
// per-player headwear and back item in models.h.
enum class NpcHeadwear { None, Cap, FlatCap, WideBrim, ChefHat, Hair, Headband, Hood };
enum class NpcFront { None, Apron, Scarf, Tie };
enum class NpcBack { None, Spoon, Ladle, Towel, Notebook, Satchel, Cane };
// One NPC's look. r/g/b is the body (clothing) colour; sr/sg/sb the
// secondary (apron, scarf, or tie) colour; hr/hg/hb the hair colour.
// height scales the whole figure about its feet. headbandR/G/B is a
// red headband worn under the headwear (Geno only); all zero means
// none.
struct NpcLook {
 float r{}, g{}, b{};
 float sr{}, sg{}, sb{};
 float hr{}, hg{}, hb{};
 float height{1.f};
 float facing{0.f};
 NpcHeadwear headwear{NpcHeadwear::None};
 NpcFront front{NpcFront::None};
 NpcBack back{NpcBack::None};
 float headbandR{}, headbandG{}, headbandB{};
 bool goldenAura{}; // Drawn separately from the cached NPC mesh.
};
// Roster looks, in NpcId order. Body colours are the kResident tints
// from native.cpp, so the palette is unchanged.
inline const NpcLook& npcLook(NpcId id) {
 static constexpr std::array<NpcLook,9> kLooks{{
  // Mara (Kind Employee): soft blue, pale apron, brown hair, notepad.
  {0.45f,0.62f,0.78f, 0.92f,0.94f,0.98f, 0.35f,0.22f,0.12f, 1.00f,0.f, NpcHeadwear::Hair,NpcFront::Apron,NpcBack::Notebook},
  // Chef Okafor (Unfriendly Chef): red, white apron, tall chef hat, ladle.
  {0.72f,0.28f,0.18f, 0.95f,0.95f,0.95f, 0.12f,0.10f,0.10f, 1.04f,0.f, NpcHeadwear::ChefHat,NpcFront::Apron,NpcBack::Ladle},
  // Dev (Tired Employee): muted grey-blue, cap, slouched, satchel.
  {0.35f,0.40f,0.45f, 0.55f,0.55f,0.58f, 0.20f,0.18f,0.16f, 0.96f,0.f, NpcHeadwear::Cap,NpcFront::None,NpcBack::Satchel},
  // Mr. Abernathy (Stubborn Regular): brown, grey hair, flat cap, cane.
  {0.55f,0.42f,0.28f, 0.70f,0.70f,0.72f, 0.75f,0.75f,0.75f, 0.94f,0.f, NpcHeadwear::FlatCap,NpcFront::None,NpcBack::Cane},
  // Mr. Vance (Restaurant Owner): dark suit, dark red tie, slicked hair.
  {0.25f,0.22f,0.28f, 0.60f,0.12f,0.12f, 0.15f,0.12f,0.10f, 1.02f,0.f, NpcHeadwear::Hair,NpcFront::Tie,NpcBack::None},
  // Silas (Recipe Broker): gold, wide-brim hat, satchel.
  {0.62f,0.50f,0.20f, 0.80f,0.70f,0.45f, 0.30f,0.20f,0.10f, 1.00f,0.f, NpcHeadwear::WideBrim,NpcFront::None,NpcBack::Satchel},
  // Ana (Established Couple, left): rose, warm scarf, faces Ben.
  {0.70f,0.35f,0.45f, 0.95f,0.80f,0.30f, 0.40f,0.25f,0.15f, 0.98f,1.5707963f, NpcHeadwear::Hair,NpcFront::Scarf,NpcBack::None},
  // Priya (Conditional Friend): green, bright scarf, satchel.
  {0.40f,0.55f,0.40f, 0.95f,0.85f,0.30f, 0.12f,0.10f,0.10f, 1.00f,0.f, NpcHeadwear::Hair,NpcFront::Scarf,NpcBack::Satchel},
  // Chef Geno: gold, white apron, tall chef hat, red headband, spoon.
  {0.85f,0.75f,0.40f, 0.95f,0.95f,0.95f, 0.85f,0.85f,0.85f, 1.06f,0.f, NpcHeadwear::ChefHat,NpcFront::Apron,NpcBack::Spoon, 0.80f,0.15f,0.15f,true},
 }};
 // Corrupt id fails closed to the default look (depth 6).
 static constexpr NpcLook kEmpty{};
 return validNpcId(id) ? kLooks[static_cast<std::size_t>(id)] : kEmpty;
}
// Ben, the second half of the Established Couple. He stands to Ana's
// right and faces her (west). His body colour is a warm tan, not the
// skin tone the old second drawPerson used as a body colour.
inline NpcLook couplePartnerLook() {
 return NpcLook{0.85f,0.65f,0.45f, 0.50f,0.60f,0.65f, 0.18f,0.15f,0.12f, 1.02f,-1.5707963f, NpcHeadwear::FlatCap,NpcFront::None,NpcBack::None};
}
// Southbridge looks, in SouthbridgeNpcId order. Body colours are the
// kLocal tints from native.cpp.
inline const NpcLook& southbridgeNpcLook(SouthbridgeNpcId id) {
 static constexpr std::array<NpcLook,4> kLooks{{
  // June (Miss Ramen cook): warm orange, white apron, chef hat, ladle.
  {0.78f,0.45f,0.32f, 0.95f,0.95f,0.95f, 0.35f,0.22f,0.12f, 1.00f,0.f, NpcHeadwear::ChefHat,NpcFront::Apron,NpcBack::Ladle},
  // Rosa (former Vance's cook): brick, pale apron, hair bun, towel.
  {0.55f,0.32f,0.28f, 0.90f,0.88f,0.80f, 0.20f,0.15f,0.12f, 0.98f,0.f, NpcHeadwear::Hair,NpcFront::Apron,NpcBack::Towel},
  // Tomas (Vance's line cook, on break): sage, cap, apron, satchel.
  {0.40f,0.48f,0.42f, 0.70f,0.72f,0.70f, 0.18f,0.15f,0.12f, 1.00f,0.f, NpcHeadwear::Cap,NpcFront::Apron,NpcBack::Satchel},
  // Eddie (Betty's regular): khaki, grey hair, flat cap.
  {0.62f,0.58f,0.40f, 0.75f,0.70f,0.55f, 0.70f,0.70f,0.70f, 0.98f,0.f, NpcHeadwear::FlatCap,NpcFront::None,NpcBack::None},
 }};
 static constexpr NpcLook kEmpty{};
 return validSouthbridgeNpcId(id) ? kLooks[static_cast<std::size_t>(id)] : kEmpty;
}
// The Market regular at (5, 2): Tess, the bowl runner, in her bubble
// orange (kChatBubbleStyles[3]), pale apron, cap, satchel.
inline NpcLook marketRegularLook() {
 return NpcLook{1.f,0.62f,0.42f, 0.92f,0.94f,0.98f, 0.35f,0.22f,0.12f, 1.00f,0.f, NpcHeadwear::Cap,NpcFront::Apron,NpcBack::Satchel};
}
// The Kuru Kuru cook at (0, -3.3): warm gold (kChatBubbleStyles[0]),
// white apron, tall chef hat, ladle.
inline NpcLook marketCookLook() {
 return NpcLook{1.f,0.82f,0.29f, 0.95f,0.95f,0.95f, 0.80f,0.80f,0.80f, 1.02f,0.f, NpcHeadwear::ChefHat,NpcFront::Apron,NpcBack::Ladle};
}
// The legacy NPC figure, verbatim: the fallback when the sculpted
// builder fails validation. Build one NPC's figure at (x, z),
// following buildPlayerModel in models.h part for part: tapered
// torso, spherical head, two legs, two arms at the sides, apron or
// scarf or tie, face, headwear, and a back or side item. Standing
// pose, no walk swing; the idle bob is a tiny breathing motion so
// the figure is not frozen. The whole figure is scaled by
// look.height about its feet.
inline Model buildLegacyNpcModel(float x,float z,const NpcLook& look,int ticks) {
 Model m;
 const float s=look.height;
 const float bob=0.01f*std::sin(static_cast<float>(ticks)*0.12f);
 const float r=look.r, g=look.g, b=look.b;
 const float sr=look.sr, sg=look.sg, sb=look.sb;
 auto place=[&](const Mesh& mesh,float cr,float cg,float cb,float rough=0.85f,float metal=0.f) {
  m.parts.push_back(ModelPart{transformMesh(mesh,x,0.f,z,look.facing,s),cr,cg,cb,rough,metal,-1});
 };
 auto boxAt=[&](float bx,float by,float bz,float hx,float hy,float hz) {
  return transformMesh(boxMesh(hx,hy,hz),bx,by,bz,0);
 };
 // Torso: tapered silhouette, narrow body plus a wider shoulder bar.
 place(mergeMeshes(boxAt(0,.76f+bob,0,.135f,.22f,.13f),boxAt(0,.99f+bob,0,.165f,.06f,.14f)),r,g,b);
 // Head: a sphere, not a box, skin-toned.
 place(transformMesh(sphereMesh(.23f,6,8),0,1.30f+bob,0,0),.85f,.72f,.56f);
 // Legs: thigh, shin, foot per leg, standing.
 auto leg=[&](float side) {
  Mesh lm=boxAt(side*.09f,.48f,0,.055f,.14f,.065f);
  lm=mergeMeshes(lm,boxAt(side*.09f,.21f,0,.05f,.13f,.06f));
  lm=mergeMeshes(lm,boxAt(side*.09f,.04f,.03f,.055f,.04f,.10f));
  return lm;
 };
 place(leg(-1.f),.1f,.13f,.18f);
 place(leg(1.f),.1f,.13f,.18f);
 // Arms: upper and forearm at the sides.
 auto arm=[&](float side) {
  Mesh am=boxAt(side*.20f,.90f+bob,0,.045f,.13f,.05f);
  am=mergeMeshes(am,boxAt(side*.20f,.66f+bob,.02f,.04f,.12f,.045f));
  return am;
 };
 place(arm(-1.f),r,g,b);
 place(arm(1.f),r,g,b);
 // Front item: apron panel, scarf band, or tie.
 if(look.front==NpcFront::Apron) place(boxAt(0,.78f+bob,.15f,.12f,.17f,.015f),sr,sg,sb);
 else if(look.front==NpcFront::Scarf) place(boxAt(0,1.05f+bob,.14f,.15f,.04f,.14f),sr,sg,sb);
 else if(look.front==NpcFront::Tie) place(boxAt(0,.88f+bob,.15f,.04f,.14f,.015f),sr,sg,sb);
 // Face: two dark eyes on the front of the head.
 place(mergeMeshes(boxAt(-.08f,1.36f+bob,.22f,.02f,.025f,.01f),boxAt(.08f,1.36f+bob,.22f,.02f,.025f,.01f)),.08f,.08f,.08f);
 // Headwear.
 Mesh hat;
 switch(look.headwear) {
  case NpcHeadwear::Cap:
   hat=transformMesh(cylinderMesh(.20f,.08f,12),0,1.50f+bob,0,0);
   hat=mergeMeshes(hat,boxAt(0,1.47f+bob,.22f,.10f,.01f,.07f));
   place(hat,look.hr,look.hg,look.hb);
   break;
  case NpcHeadwear::FlatCap:
   hat=boxAt(0,1.50f+bob,0,.20f,.04f,.20f);
   hat=mergeMeshes(hat,boxAt(0,1.47f+bob,.22f,.08f,.01f,.05f));
   place(hat,look.hr,look.hg,look.hb);
   break;
  case NpcHeadwear::WideBrim:
   hat=boxAt(0,1.50f+bob,0,.21f,.02f,.21f);
   hat=mergeMeshes(hat,boxAt(0,1.58f+bob,0,.12f,.08f,.12f));
   place(hat,look.hr,look.hg,look.hb);
   break;
  case NpcHeadwear::ChefHat:
   hat=transformMesh(cylinderMesh(.20f,.25f,12),0,1.58f+bob,0,0);
   hat=mergeMeshes(hat,transformMesh(cylinderMesh(.22f,.04f,12),0,1.47f+bob,0,0));
   place(hat,.95f,.95f,.95f);
   break;
  case NpcHeadwear::Hair:
   place(transformMesh(sphereMesh(.26f,6,8),0,1.44f+bob,-.08f,0),look.hr,look.hg,look.hb);
   break;
  case NpcHeadwear::Headband:
   place(boxAt(0,1.44f+bob,0,.17f,.03f,.15f),look.hr,look.hg,look.hb);
   break;
  case NpcHeadwear::Hood:
   place(transformMesh(sphereMesh(.26f,6,8),0,1.30f+bob,0,0),r*.7f,g*.7f,b*.7f);
   break;
  case NpcHeadwear::None: break;
 }
 // Red headband worn under the headwear (Geno only).
 if(look.headbandR>0.f || look.headbandG>0.f || look.headbandB>0.f)
  place(boxAt(0,1.44f+bob,.05f,.17f,.03f,.15f),look.headbandR,look.headbandG,look.headbandB);
 // Back or side item, for rear-view identity.
 Mesh back;
 switch(look.back) {
  case NpcBack::Spoon:
   back=transformMesh(cylinderMesh(.02f,.18f,6),0,.85f+bob,-.17f,0);
   back=mergeMeshes(back,transformMesh(sphereMesh(.05f,4,6),0,.97f+bob,-.17f,0));
   place(back,.75f,.76f,.78f,0.35f,0.8f);
   break;
  case NpcBack::Ladle:
   back=transformMesh(cylinderMesh(.025f,.20f,6),0,.84f+bob,-.17f,0);
   back=mergeMeshes(back,transformMesh(sphereMesh(.06f,4,6),0,.97f+bob,-.17f,0));
   place(back,.45f,.30f,.16f);
   break;
  case NpcBack::Towel:
   place(boxAt(0,.88f+bob,-.16f,.08f,.12f,.015f),.95f,.92f,.82f);
   break;
  case NpcBack::Notebook:
   place(boxAt(0,.88f+bob,-.16f,.08f,.12f,.015f),.88f,.86f,.78f);
   break;
  case NpcBack::Satchel:
   place(boxAt(.20f,.70f+bob,0,.09f,.11f,.04f),.40f,.28f,.16f);
   break;
  case NpcBack::Cane:
   back=transformMesh(cylinderMesh(.015f,.90f,6),.30f,.45f,.05f,0);
   back=mergeMeshes(back,boxAt(.30f,.92f+bob,.05f,.06f,.02f,.02f));
   place(back,.45f,.32f,.18f);
   break;
  case NpcBack::None: break;
 }
 return m;
}
// The sculpted NPC figure (Anime Worcester Stage F): the shared
// anime vocabulary at standard proportions, in the legacy part
// order (torso, head, 2 legs, 2 arms, front item, face, headwear,
// red headband, back item), with the legacy colours, facing,
// height scaling, and idle bob. The face is always Neutral: NPCs
// carry no expression state. Materials follow the style guide
// (section 4): fabric for clothing, skin for the head, hair for
// hair, satin for scarf and tie, metal for the spoon.
inline Model buildAnimeNpcModel(float x,float z,const NpcLook& look,int ticks) {
 Model m;
 const float s=look.height;
 const float bob=0.01f*std::sin(static_cast<float>(ticks)*0.12f);
 const float r=look.r, g=look.g, b=look.b;
 const float sr=look.sr, sg=look.sg, sb=look.sb;
 auto place=[&](const Mesh& mesh,float cr,float cg,float cb,float rough=0.85f,float metal=0.f) {
  m.parts.push_back(ModelPart{transformMesh(mesh,x,0.f,z,look.facing,s),cr,cg,cb,rough,metal,-1});
 };
 const float yOff=bob;
 // 0 torso: tapered lathe, body colour, fabric material.
 place(transformMesh(animeTorsoMesh(),0.f,yOff,0.f,0),r,g,b,kAnimeFabricRough);
 // 1 head: shaped lathe + nose hint, skin material.
 place(transformMesh(animeHeadMesh(),0.f,kAnimeHeadY+yOff,kAnimeHeadZ,0),.85f,.72f,.56f,kAnimeSkinRough);
 // 2,3 legs: tapered lathes + shaped shoes. No bob: legs stay
 // grounded, as in the legacy builder.
 place(animeLegMesh(-1.f,0.f,0.f,0.f),.1f,.13f,.18f);
 place(animeLegMesh(1.f,0.f,0.f,0.f),.1f,.13f,.18f);
 // 4,5 arms: tapered lathes + mitten hands, hanging at the sides.
 place(animeArmMesh(-1.f,0.f,yOff,0.f,false,false),r,g,b,kAnimeFabricRough);
 place(animeArmMesh(1.f,0.f,yOff,0.f,false,false),r,g,b,kAnimeFabricRough);
 // Front item: apron panel, scarf, or tie, secondary colour.
 if(look.front==NpcFront::Apron) place(transformMesh(animeNpcApronMesh(),0.f,yOff,0.f,0),sr,sg,sb,kAnimeFabricRough);
 else if(look.front==NpcFront::Scarf) place(transformMesh(animeScarfMesh(),0.f,yOff,0.f,0),sr,sg,sb,0.55f);
 else if(look.front==NpcFront::Tie) place(transformMesh(animeTieMesh(),0.f,yOff,0.f,0),sr,sg,sb,0.55f);
 // Face: eyes, brows, mouth, always Neutral, dark.
 place(transformMesh(animeFaceMesh(FaceExpression::Neutral),0.f,kAnimeHeadY+yOff,kAnimeHeadZ,0),.08f,.08f,.08f);
 // Headwear, head-local, hair colour except the chef hat (white)
 // and the hood (darkened body colour), as in the legacy builder.
 switch(look.headwear) {
  case NpcHeadwear::Cap:
   place(transformMesh(animeCapMesh(),0.f,kAnimeHeadY+yOff,kAnimeHeadZ,0),look.hr,look.hg,look.hb,kAnimeFabricRough);
   break;
  case NpcHeadwear::FlatCap:
   place(transformMesh(animeFlatCapMesh(),0.f,kAnimeHeadY+yOff,kAnimeHeadZ,0),look.hr,look.hg,look.hb,kAnimeFabricRough);
   break;
  case NpcHeadwear::WideBrim:
   place(transformMesh(animeWideBrimMesh(),0.f,kAnimeHeadY+yOff,kAnimeHeadZ,0),look.hr,look.hg,look.hb,kAnimeFabricRough);
   break;
  case NpcHeadwear::ChefHat:
   place(transformMesh(animeChefHatMesh(),0.f,kAnimeHeadY+yOff,kAnimeHeadZ,0),.95f,.95f,.95f,kAnimeFabricRough);
   break;
  case NpcHeadwear::Hair:
   place(transformMesh(animeNpcHairMesh(),0.f,kAnimeHeadY+yOff,kAnimeHeadZ,0),look.hr,look.hg,look.hb,kAnimeHairRough);
   break;
  case NpcHeadwear::Headband:
   place(transformMesh(animeHeadbandMesh(),0.f,kAnimeHeadY+yOff,kAnimeHeadZ,0),look.hr,look.hg,look.hb,kAnimeFabricRough);
   break;
  case NpcHeadwear::Hood:
   place(transformMesh(animeHoodMesh(),0.f,kAnimeHeadY+yOff,kAnimeHeadZ,0),r*.7f,g*.7f,b*.7f,kAnimeFabricRough);
   break;
  case NpcHeadwear::None: break;
 }
 // Red headband worn under the headwear (Geno only).
 if(look.headbandR>0.f || look.headbandG>0.f || look.headbandB>0.f)
  place(transformMesh(animeBandMesh(),0.f,kAnimeHeadY+yOff,kAnimeHeadZ,0),look.headbandR,look.headbandG,look.headbandB);
 // Back or side item, for rear-view identity.
 switch(look.back) {
  case NpcBack::Spoon:
   place(transformMesh(animeSpoonMesh(),0.f,yOff,0.f,0),.75f,.76f,.78f,0.35f,0.8f);
   break;
  case NpcBack::Ladle:
   place(transformMesh(animeLadleMesh(),0.f,yOff,0.f,0),.45f,.30f,.16f);
   break;
  case NpcBack::Towel:
   place(transformMesh(animeTowelMesh(),0.f,yOff,0.f,0),.95f,.92f,.82f);
   break;
  case NpcBack::Notebook:
   place(transformMesh(animeNotebookMesh(),0.f,yOff,0.f,0),.88f,.86f,.78f);
   break;
  case NpcBack::Satchel:
   place(transformMesh(animeSatchelMesh(),0.f,yOff,0.f,0),.40f,.28f,.16f);
   break;
  case NpcBack::Cane:
   place(animeCaneMesh(yOff),.45f,.32f,.18f);
   break;
  case NpcBack::None: break;
 }
 return m;
}
// The sculpted NPC validates before it reaches the renderer: the
// expected part range, every part a valid mesh, finite sane
// bounds. A failed validation falls back to the legacy builder.
inline bool npcFigureValid(const Model& m) {
 if(m.parts.size()<7 || m.parts.size()>11) return false;
 if(!modelPartsValid(m)) return false;
 const auto b=modelBounds(m);
 if(!std::isfinite(b.minX) || !std::isfinite(b.maxX) || !std::isfinite(b.minY) || !std::isfinite(b.maxY) || !std::isfinite(b.minZ) || !std::isfinite(b.maxZ)) return false;
 if(b.maxY-b.minY<1.0f || b.maxY-b.minY>2.1f) return false; // a figure, not a speck or a mountain
 if(b.minY<-0.01f) return false; // never below the floor (Stage G: matches every boss validator)
 if(b.maxX-b.minX<0.2f || b.maxX-b.minX>1.2f) return false;
 if(b.maxZ-b.minZ<0.2f || b.maxZ-b.minZ>1.2f) return false;
 return true;
}
// The NPC dispatcher: the sculpted figure when it validates, the
// verbatim legacy figure otherwise, so an NPC can never render
// blank or crash the frame on a bad mesh.
inline Model buildNpcModel(float x,float z,const NpcLook& look,int ticks) {
 // Corrupt inputs sanitize before either builder (depth 6): a NaN
 // height/colour/position poisoned every vertex, and the legacy
 // fallback inherited the same NaN. Authored looks pass unchanged.
 NpcLook clean=look;
 auto channel=[](float v) { return std::isfinite(v) ? std::clamp(v,0.f,1.f) : 0.f; };
 clean.r=channel(clean.r); clean.g=channel(clean.g); clean.b=channel(clean.b);
 clean.sr=channel(clean.sr); clean.sg=channel(clean.sg); clean.sb=channel(clean.sb);
 clean.hr=channel(clean.hr); clean.hg=channel(clean.hg); clean.hb=channel(clean.hb);
 clean.headbandR=channel(clean.headbandR); clean.headbandG=channel(clean.headbandG); clean.headbandB=channel(clean.headbandB);
 clean.height=std::isfinite(clean.height) ? std::clamp(clean.height,0.5f,1.5f) : 1.f;
 clean.facing=std::isfinite(clean.facing) ? clean.facing : 0.f;
 // A non-finite position keeps the verbatim legacy fallback
 // contract (anime_qa pin); only the look sanitizes.
 if(!std::isfinite(x) || !std::isfinite(z)) {
  Model m=buildAnimeNpcModel(x,z,look,ticks);
  if(npcFigureValid(m)) return m;
  return buildLegacyNpcModel(x,z,look,ticks);
 }
 Model m=buildAnimeNpcModel(x,z,clean,ticks);
 if(npcFigureValid(m)) return m;
 return buildLegacyNpcModel(x,z,clean,ticks);
}
} // namespace ramen
