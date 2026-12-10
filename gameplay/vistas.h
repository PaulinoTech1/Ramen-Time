// Distant vista markers (visual re-haul, Sprint B/C, stream 16).
// Background silhouettes only, seen at a believable distance, never full
// facades across a street and never relocated into the wrong block.
// Each vista renders only from the area the scene contract places it in:
// Bancroft Tower and Mechanics Hall reliefs on the Common, the AAS panel
// on Norwich Street at its true
// 185 Salisbury Street label, Elm Park and Green Hill Park as distant
// green masses. Union Station is NOT in this registry: the Portland scene
// (portland_scene.h) owns the single canonical Union Station vista
// (e01 dedupe, 2026-11-10). No cars. Graphics only: no save-format change, no
// gameplay change, no moved trigger or examine, no walkable geometry,
// no trigger. Every vista is flagged background-only.
//
// Provenance (reference/manifest.md and reference/areas.md, 2026-11-10):
// Bancroft Tower: bancroft-01.jpg, CC BY-SA 3.0,
//   https://commons.wikimedia.org/wiki/File:Bancroft_Tower,_October_13_2013.jpg
// Mechanics Hall: mechanics-03.jpg, CC BY-SA 4.0,
//   https://commons.wikimedia.org/wiki/File:Great_Hall_of_Mechanics_Hall,_Worcester_Massachusetts.jpg
//   (interior photo, vista reference only; the silhouette is the 1857 hall)
// Elm Park: elmpark-01.jpg, CC BY-SA 3.0,
//   https://commons.wikimedia.org/wiki/File:Elm_Park,_Wooden_Bridge,_Worcester,_MA.JPG
// Green Hill Park: aerial-greenhill.jpg, public domain (USGS),
//   https://basemap.nationalmap.gov/arcgis/rest/services/USGSImageryOnly/MapServer/export?bbox=-71.792%2C42.275 to -71.768%2C42.290&bboxSR=4326&size=1600,1600&imageSR=4326&format=jpg&f=image
//   plus greenhill-04.jpg pond palette (web photo, no CC license, private
//   build only per Boss direction; re-source before any distribution)
// American Antiquarian Society: aas-01.jpg, CC BY-SA 4.0,
//   https://commons.wikimedia.org/wiki/File:American_Antiquarian_Society.jpg
//
// Fact grounding (02-fact-register.md, gameplay/historical_landmarks.h):
// Bancroft Tower stands in Salisbury Park, not on the Common: 56 feet,
// built 1900, about $15,000, listed March 5, 1980. Mechanics Hall stands
// at 321 Main Street, not on the Common: dedicated 1857, Hook Organ 1864,
// 52 stops, 3,504 pipes. Elm Park: original 27 acres deeded March 17 and 20, 1854, one
// of the first public park purchases, not the first. Green Hill Park:
// 301 Green Hill Parkway, Worcester's largest park, almost 500 acres
// (no single acreage number is asserted: sources give 470, 480, 482.4).
// American Antiquarian Society: 185 Salisbury Street, founded October 24,
// 1812, Antiquarian Hall begun October 1909, completed late 1910.
#pragma once
#include <array>
#include <cstring>
#include "material_kit.h"
#include "mesh.h"
#include "world.h"
namespace ramen {
inline constexpr std::size_t kVistaTriangleBudget=400;
inline constexpr int kVistaCount=5;
enum class VistaId { BancroftTower, MechanicsHall, ElmPark, GreenHillPark, AntiquarianSociety, Count };
struct Vista {
 const char* id;
 const char* realName;
 const char* realLocation;
 const char* label;
 const char* provenance;
 AreaId area;
 float backdropX;
 float backdropZ;
 float examineX;
 float examineZ;
 float scale;
 bool distant;
 bool backgroundOnly;
 bool walkable;
 bool trigger;
};
inline constexpr std::array<Vista,5> kVistas{{
 {"bancroft_tower","Bancroft Tower","Salisbury Park, Worcester, Massachusetts",
  "Bancroft Tower, Salisbury Park. 56-foot stone tower built 1900. Miniature relief, not the tower itself.",
  "bancroft-01.jpg, CC BY-SA 3.0, https://commons.wikimedia.org/wiki/File:Bancroft_Tower,_October_13_2013.jpg",
  AreaId::WorcesterCommon,-4.f,0.f,-4.f,0.f,0.55f,false,true,false,false},
 {"mechanics_hall","Mechanics Hall","321 Main Street, Worcester, Massachusetts",
  "Mechanics Hall, 321 Main Street. 1857 hall, Hook Organ inside. Small elevation, not the hall itself.",
  "mechanics-03.jpg, CC BY-SA 4.0, https://commons.wikimedia.org/wiki/File:Great_Hall_of_Mechanics_Hall,_Worcester_Massachusetts.jpg",
  AreaId::WorcesterCommon,2.f,-2.f,2.f,-2.f,0.6f,false,true,false,false},
 {"elm_park","Elm Park","Elm Park, Worcester, Massachusetts",
  "Elm Park. One of the first public park purchases in the United States, 1854. Distant green mass, no new area.",
  "elmpark-01.jpg, CC BY-SA 3.0, https://commons.wikimedia.org/wiki/File:Elm_Park,_Wooden_Bridge,_Worcester,_MA.JPG",
  // District visual depth 3: Elm Park is now the Common's north
  // neighbour district (Highland Street gate); the vista predated
  // it and sat south on the Kelley side. Backdrop and examine sit
  // north, on the approach to the district itself.
  AreaId::WorcesterCommon,-2.f,-11.08f,-2.f,-2.f,1.f,true,true,false,false},
 {"green_hill_park","Green Hill Park","301 Green Hill Parkway, Worcester, Massachusetts",
  "Green Hill Park, 301 Green Hill Parkway. Worcester's largest park, almost 500 acres. Distant green mass with a park-guide stand at (2,0); no live park shell.",
  "aerial-greenhill.jpg, public domain (USGS), https://basemap.nationalmap.gov/arcgis/rest/services/USGSImageryOnly/MapServer/export",
  AreaId::Market,2.f,-11.08f,2.f,0.f,1.f,true,true,false,false},
 {"antiquarian_society","American Antiquarian Society","185 Salisbury Street, Worcester, Massachusetts",
  "American Antiquarian Society, 185 Salisbury Street. Founded 1812, Antiquarian Hall completed late 1910. Panel only; the building stands at 185 Salisbury Street, not on Norwich Street.",
  "aas-01.jpg, CC BY-SA 4.0, https://commons.wikimedia.org/wiki/File:American_Antiquarian_Society.jpg",
  AreaId::NorwichStreet,0.f,-2.f,0.f,-2.f,0.6f,false,true,false,false}
}};
// Squat rough-stone tower relief: base, shaft, top slab, four corner
// crenellations, dark doorway, granite trim. 108 triangles.
inline Model buildBancroftTowerVista() {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.15f,0,0.45f,0.15f,0.45f,kKitHistoryPedestal,kMatStone);
 add.box(0,0.9f,0,0.3f,0.6f,0.3f,kKitBrickPatched,kMatBrick);
 add.box(0,1.55f,0,0.38f,0.08f,0.38f,kKitGraniteCurb,kMatStone);
 for(float sx:{-1.f,1.f}) for(float sz:{-1.f,1.f})
  add.box(sx*0.28f,1.72f,sz*0.28f,0.08f,0.08f,0.08f,kKitGraniteCurb,kMatStone);
 add.box(0,0.45f,0.31f,0.12f,0.3f,0.02f,kKitBrickSoot);
 add.box(0,1.28f,0,0.34f,0.05f,0.34f,kKitGraniteCurb,kMatStone);
 return m;
}
// Tall 1857 brick hall elevation: main mass, roof, pediment, three arched
// look windows, door, cornice. 96 triangles.
inline Model buildMechanicsHallVista() {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.8f,0,0.9f,0.8f,0.25f,kKitBrickAgeLight,kMatBrick);
 add.box(0,1.65f,0,0.95f,0.08f,0.3f,kKitCivicStone,kMatStone);
 add.box(0,1.78f,0,0.5f,0.08f,0.28f,kKitCivicStone,kMatStone);
 for(float x:{-0.55f,0.f,0.55f})
  add.box(x,0.9f,0.26f,0.18f,0.35f,0.02f,kKitGlassStorefront,kMatGlass);
 add.box(0,0.4f,0.26f,0.2f,0.4f,0.02f,kKitMarketWood,kMatWood);
 add.box(0,1.55f,0,0.95f,0.05f,0.28f,kKitGraniteCurb,kMatStone);
 return m;
}
// Distant green mass: pond, timber bridge with rails, three trunks with
// canopies. 264 triangles.
inline Model buildElmParkVista() {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.03f,0,0.9f,0.03f,0.5f,kKitLakeWater,kMatWater);
 add.box(0,0.25f,0,0.7f,0.06f,0.25f,kKitLakeTimber,kMatWood);
 add.box(0,0.4f,-0.12f,0.7f,0.06f,0.03f,kKitLakeTimber,kMatWood);
 add.box(0,0.4f,0.12f,0.7f,0.06f,0.03f,kKitLakeTimber,kMatWood);
 for(float x:{-0.7f,0.f,0.7f}) {
  add.mesh(transformMesh(cylinderMesh(0.09f,0.9f,6),x,0.45f,-0.3f,0),kKitTreeTrunk[0],kKitTreeTrunk[1],kKitTreeTrunk[2],kMatWood);
  add.mesh(transformMesh(sphereMesh(0.45f,4,6),x,1.25f,-0.3f,0),kKitTreeCanopy[0],kKitTreeCanopy[1],kKitTreeCanopy[2],kMatFoliage);
 }
 return m;
}
// Distant green mass: hill mound, pond, two trees, park-guide stand with
// panel at the front edge. 276 triangles.
inline Model buildGreenHillParkVista() {
 Model m; kitDetail::Adder add{m};
 add.mesh(transformMesh(sphereMesh(0.9f,6,8),0,0.9f,-0.4f,0),kKitTreeCanopy[0],kKitTreeCanopy[1],kKitTreeCanopy[2],kMatFoliage);
 add.box(0,0.03f,0.5f,0.7f,0.03f,0.4f,kKitLakeWater,kMatWater);
 for(float x:{-0.7f,0.7f}) {
  add.mesh(transformMesh(cylinderMesh(0.08f,0.7f,6),x,0.35f,0.1f,0),kKitTreeTrunk[0],kKitTreeTrunk[1],kKitTreeTrunk[2],kMatWood);
  add.mesh(transformMesh(sphereMesh(0.35f,4,6),x,0.95f,0.1f,0),kKitTreeCanopy[0],kKitTreeCanopy[1],kKitTreeCanopy[2],kMatFoliage);
 }
 add.box(0.9f,0.55f,0.5f,0.2f,0.55f,0.15f,kKitHistoryPedestal,kMatStone);
 add.box(0.9f,1.15f,0.55f,0.3f,0.2f,0.02f,kKitHistoryPanel);
 return m;
}
// Georgian Revival brick panel: main mass, white trim top and bottom,
// four windows, door, entry steps, chimney. 120 triangles.
inline Model buildAntiquarianSocietyVista() {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.9f,0,0.9f,0.9f,0.25f,kKitBrickAgeLight,kMatBrick);
 add.box(0,1.82f,0,0.95f,0.06f,0.3f,kKitCivicStone,kMatStone);
 add.box(0,0.06f,0,0.95f,0.06f,0.3f,kKitCivicStone,kMatStone);
 for(float x:{-0.6f,-0.2f,0.2f,0.6f})
  add.box(x,1.0f,0.26f,0.13f,0.3f,0.02f,kKitGlassStorefront,kMatGlass);
 add.box(0,0.45f,0.26f,0.18f,0.45f,0.02f,kKitMarketWood,kMatWood);
 add.box(0,0.05f,0.35f,0.3f,0.05f,0.15f,kKitGraniteCurb,kMatStone);
 add.box(0.6f,1.95f,0,0.12f,0.15f,0.12f,kKitBrickAgeDark,kMatBrick);
 return m;
}
inline Model vistaModel(VistaId id) {
 switch(id) {
 case VistaId::BancroftTower: return buildBancroftTowerVista();
 case VistaId::MechanicsHall: return buildMechanicsHallVista();
 case VistaId::ElmPark: return buildElmParkVista();
 case VistaId::GreenHillPark: return buildGreenHillParkVista();
 case VistaId::AntiquarianSociety: return buildAntiquarianSocietyVista();
 case VistaId::Count: break;
 }
 return Model{};
}
inline const Vista* vistaById(VistaId id) {
 const auto i=static_cast<std::size_t>(id);
 if(i>=kVistas.size()) return nullptr;
 return &kVistas[i];
}
inline bool vistaVisibleInArea(VistaId id,AreaId area) {
 const auto* v=vistaById(id);
 return v!=nullptr && v->area==area;
}
// Placed model: local vista scaled and translated to its backdrop spot.
// Reliefs sit at their examine spot; distant masses sit outside the walk
// bounds (backdrop z about +/-5.6, facades at about +/-4.8).
inline Model vistaPlacedModel(VistaId id) {
 const auto* v=vistaById(id);
 if(v==nullptr) return Model{};
 return transformModel(vistaModel(id),v->backdropX,0.f,v->backdropZ,0.f,v->scale);
}
// One combined background-only model per area, for the draw path. Areas
// with no vista return an empty model.
inline Model buildAreaVistaModel(AreaId area) {
 Model out;
 for(int i=0;i<kVistaCount;i++) {
  const auto id=static_cast<VistaId>(i);
  if(!vistaVisibleInArea(id,area)) continue;
  for(const auto& p:vistaPlacedModel(id).parts) out.parts.push_back(p);
 }
 return out;
}
inline bool validVistas() {
 for(int i=0;i<kVistaCount;i++) {
  const auto& v=kVistas[static_cast<std::size_t>(i)];
  if(v.id==nullptr || !*v.id || v.realName==nullptr || !*v.realName ||
     v.realLocation==nullptr || !*v.realLocation || v.label==nullptr || !*v.label ||
     v.provenance==nullptr || !*v.provenance) return false;
  // District visual depth 4: the area bound predated Wave 2 (ten
  // areas then, twelve now), so a vista authored in Shrewsbury
  // Street or Elm Park would have read invalid. Backdrop and
  // examine spots must be finite.
  if(static_cast<int>(v.area)<0 || static_cast<int>(v.area)>=static_cast<int>(AreaId::Count)) return false;
  if(!std::isfinite(v.backdropX+v.backdropZ+v.examineX+v.examineZ)) return false;
  if(!(v.scale>0.f && v.scale<=1.f)) return false;
  if(!v.backgroundOnly || v.walkable || v.trigger) return false;
  if(std::strstr(v.label,"car")!=nullptr) return false;
  for(int j=i+1;j<kVistaCount;j++) if(std::strcmp(v.id,kVistas[static_cast<std::size_t>(j)].id)==0) return false;
  const auto m=vistaModel(static_cast<VistaId>(i));
  if(!modelMeshesValid(m)) return false;
  if(modelTriangleCount(m)==0 || modelTriangleCount(m)>kVistaTriangleBudget) return false;
  const auto placed=vistaPlacedModel(static_cast<VistaId>(i));
  const auto b=modelBounds(placed);
  if(b.minY<-0.001f) return false;
  if(v.distant) {
   if(!(std::fabs(v.backdropX)>7.f || std::fabs(v.backdropZ)>9.28f)) return false;
  } else {
   const float w=b.maxX-b.minX;
   if(!(w>0.f && w<=1.2f)) return false;
  }
 }
 const auto* aas=vistaById(VistaId::AntiquarianSociety);
 if(aas==nullptr || std::strstr(aas->label,"185 Salisbury Street")==nullptr) return false;
 if(aas->area!=AreaId::NorwichStreet) return false;
 const auto* gh=vistaById(VistaId::GreenHillPark);
 if(gh==nullptr || gh->area!=AreaId::Market) return false;
 if(std::strstr(gh->label,"almost 500 acres")==nullptr) return false;
 if(std::strstr(gh->label,"470")!=nullptr || std::strstr(gh->label,"480")!=nullptr || std::strstr(gh->label,"482")!=nullptr) return false;
 const auto* banc=vistaById(VistaId::BancroftTower);
 if(banc==nullptr || banc->area!=AreaId::WorcesterCommon || std::strstr(banc->realLocation,"Salisbury Park")==nullptr) return false;
 const auto* mech=vistaById(VistaId::MechanicsHall);
 if(mech==nullptr || mech->area!=AreaId::WorcesterCommon || std::strstr(mech->realLocation,"321 Main Street")==nullptr) return false;
 const auto* elm=vistaById(VistaId::ElmPark);
 if(elm==nullptr || elm->area!=AreaId::WorcesterCommon || std::strstr(elm->label,"One of the first")==nullptr) return false;
 if(std::strstr(elm->label,"the first public")==nullptr) return false;
 return true;
}
} // namespace ramen
