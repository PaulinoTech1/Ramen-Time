// HISTORICAL MAP (Historical Worcester M15). The historical layer of
// the world map: every examinable historical site in the game, one entry
// per site, grouped by district. A site appears on the map only once its
// examine sequence is complete (landmarks, Totality wall) or its plaque
// has been read for the first time (Easter eggs); until then the map
// shows only how many undiscovered sites remain in a visited district,
// never a name or a location, so the map never leaks what the player
// has not found. Unvisited districts show nothing at all. The map is a
// view: it is derived from the landmark sequences and the field guide,
// never a separate data source, and no reward, achievement, or quest
// hangs off it. Discovery persists (RTHISTMAP 1) as an 18-bit mask; the
// mask is also re-derived every exploration frame by Session, so a save
// made before this record existed heals itself on load. Every one-liner
// below paraphrases its registry entry; the registry holds the verified
// wording and the source. Nothing here asserts a current operating
// status, and nothing invents a quotation or a date.
#pragma once
#include <array>
#include <cstring>
#include <sstream>
#include <string>
#include "world.h"
#include "historical_landmarks.h"
#include "historical_easter_eggs.h"
#include "public_art.h"
namespace ramen {
enum class HistoricalMapSiteKind { Plaque, Landmark, Artwork };
struct HistoricalMapSite {
 const char* siteId;
 const char* registryId;
 HistoricalMapSiteKind kind;
 AreaId area;
 float x,z;
 const char* label;
 const char* oneLiner;
};
// The eighteen mappable sites, in world-map district order (west to
// east). Plaque positions match kHistoricalEasterEggs; landmark and
// artwork positions match the k*X/k*Z constants in world.h.
inline constexpr std::array<HistoricalMapSite,18> kHistoricalMapSites{{
 {"antiquarian","antiquarian_society",HistoricalMapSiteKind::Landmark,AreaId::NorwichStreet,0.f,-2.f,"American Antiquarian Society","Founded October 24, 1812, by Isaiah Thomas; the first national historical society in America."},
 {"convention1850","womens_rights_1850",HistoricalMapSiteKind::Plaque,AreaId::WorcesterCommon,-2.f,-2.f,"1850 convention marker","First National Women's Rights Convention, Brinley Hall, October 23-24, 1850."},
 {"turtle_plaque","burnside_fountain",HistoricalMapSiteKind::Plaque,AreaId::WorcesterCommon,2.f,1.f,"Burnside Fountain plaque","Burnside Fountain installed 1912; the basin is by Henry Bacon, architect of the Lincoln Memorial."},
 {"elm_park","elm_park",HistoricalMapSiteKind::Plaque,AreaId::WorcesterCommon,-2.f,2.f,"Elm Park marker","Elm Park's first 27 acres deeded to the city in March 1854, one of the first public park purchases in America."},
 {"worcester_common","worcester_common",HistoricalMapSiteKind::Landmark,AreaId::WorcesterCommon,-5.f,-2.f,"Worcester Common","Common established 1669; the Declaration was first read in New England here, July 14, 1776."},
 {"mechanics_hall","mechanics_hall",HistoricalMapSiteKind::Landmark,AreaId::WorcesterCommon,2.f,-2.f,"Mechanics Hall","Mechanics Hall dedicated March 19, 1857; the Hook Organ of 1864 has 52 stops and 3,504 pipes."},
 {"bancroft_tower","bancroft_tower",HistoricalMapSiteKind::Landmark,AreaId::WorcesterCommon,-4.f,0.f,"Bancroft Tower","Bancroft Tower built 1900 to honor George Bancroft; 56 feet; listed March 5, 1980."},
 {"salisbury","salisbury_mansion",HistoricalMapSiteKind::Plaque,AreaId::PortlandStreet,2.f,-2.f,"Salisbury Mansion marker","Salisbury Mansion built 1772; moved to 40 Highland Street in 1929."},
 {"union_station","union_station",HistoricalMapSiteKind::Landmark,AreaId::PortlandStreet,5.f,-2.f,"Union Station","Union Station opened June 4, 1911; restored for $32 million, reopened July 2000."},
 {"smiley","smiley_face",HistoricalMapSiteKind::Plaque,AreaId::Market,0.f,2.f,"Smiley face plaque","Harvey Ball drew the smiley face in 1963; ten minutes of drawing, $45, no trademark."},
 {"valentines","howland_valentines",HistoricalMapSiteKind::Plaque,AreaId::Market,3.f,2.f,"Valentine card plaque","Esther Howland began making valentines in 1847; Mother of the American Valentine."},
 {"green_hill_park","green_hill_park",HistoricalMapSiteKind::Landmark,AreaId::Market,2.f,0.f,"Green Hill Park","Green Hill Park, almost 500 acres; the Green estate became a park December 27, 1905."},
 {"canal_marker","blackstone_canal",HistoricalMapSiteKind::Plaque,AreaId::Canal,0.f,-2.f,"Blackstone Canal marker","Blackstone Canal: 45 miles, 49 locks; last toll 1848."},
 {"blackstone_canal","blackstone_canal",HistoricalMapSiteKind::Landmark,AreaId::Canal,-5.f,2.f,"Blackstone Canal trace","Canal opened October 7, 1828, cost $750,000; a portion still flows beneath Harding Street."},
 {"triple_deckers","triple_deckers",HistoricalMapSiteKind::Plaque,AreaId::KelleySquare,2.f,2.f,"Three-decker row","Worcester is the likely origin of the three-decker; over 6,000 built."},
 {"miss_ramen","miss_worcester_diner",HistoricalMapSiteKind::Landmark,AreaId::SouthbridgeStreet,-5.f,-2.f,"Miss Ramen","Miss Worcester Diner: built 1948 by the Worcester Lunch Car Company as diner #812; listed 2003."},
 {"totality","totality_coney",HistoricalMapSiteKind::Artwork,AreaId::SouthbridgeStreet,0.f,-2.f,"Totality wall","Totality mural by Kai Griffiths and Ryan Gardell, 2017, 158 Southbridge Street."},
 {"bettys","hurricane_bettys",HistoricalMapSiteKind::Landmark,AreaId::SouthbridgeStreet,5.f,-2.f,"Hurricane Betty's","Hurricane Betty's, 350 Southbridge Street; the game's sole non-ramen storefront, fictionalized."}
}};
inline constexpr int kHistoricalMapSiteCount=18;
inline const HistoricalMapSite* historicalMapSiteById(const char* siteId) {
 if(siteId==nullptr) return nullptr;
 for(const auto& s:kHistoricalMapSites) if(std::strcmp(s.siteId,siteId)==0) return &s;
 return nullptr;
}
inline int historicalMapSiteIndex(const char* siteId) {
 if(siteId==nullptr) return -1;
 for(int i=0;i<kHistoricalMapSiteCount;i++) if(std::strcmp(kHistoricalMapSites[static_cast<std::size_t>(i)].siteId,siteId)==0) return i;
 return -1;
}
// Short district names for the map listing (the kAreas names carry the
// full street description; the map uses the short form).
inline const char* historicalMapDistrictName(AreaId area) {
 switch(area) {
  case AreaId::NorwichStreet: return "Norwich Street";
  case AreaId::WorcesterCommon: return "Worcester Common";
  case AreaId::PortlandStreet: return "Portland Street";
  case AreaId::Market: return "Market";
  case AreaId::Canal: return "Canal District";
  case AreaId::KelleySquare: return "Kelley Square";
  case AreaId::SouthbridgeStreet: return "Southbridge Street";
  default: return "Technocopia";
 }
}
struct HistoricalMap {
 // Persistent discovery: one bit per site, in kHistoricalMapSites order.
 std::array<bool,18> found{};
 int discoveredCount() const { int n=0; for(bool d:found) if(d) ++n; return n; }
 unsigned discoveredMask() const { unsigned m=0; for(int i=0;i<18;i++) if(found[static_cast<std::size_t>(i)]) m|=1u<<static_cast<unsigned>(i); return m; }
 bool allDiscovered() const { return discoveredCount()==kHistoricalMapSiteCount; }
 bool discovered(int site) const { return site>=0 && site<kHistoricalMapSiteCount && found[static_cast<std::size_t>(site)]; }
 bool discovered(const char* siteId) const { const int i=historicalMapSiteIndex(siteId); return i>=0 && discovered(i); }
 bool discover(int site) {
  if(site<0 || site>=kHistoricalMapSiteCount) return false;
  const bool was=found[static_cast<std::size_t>(site)];
  found[static_cast<std::size_t>(site)]=true;
  return !was;
 }
 bool discover(const char* siteId) { const int i=historicalMapSiteIndex(siteId); return i>=0 && discover(i); }
 int discoveredInArea(AreaId area) const { int n=0; for(int i=0;i<18;i++) if(kHistoricalMapSites[static_cast<std::size_t>(i)].area==area && found[static_cast<std::size_t>(i)]) ++n; return n; }
 int undiscoveredInArea(AreaId area) const { int n=0; for(const auto& s:kHistoricalMapSites) if(s.area==area) ++n; return n-discoveredInArea(area); }
};
// The map listing: visited districts only, discovered sites named with
// their one-line fact, undiscovered sites counted but never named or
// located. An unvisited district shows nothing at all.
inline std::string historicalMapText(const HistoricalMap& map,const DistrictWorld& world) {
 std::string out=std::string("HISTORICAL MAP — ") + std::to_string(map.discoveredCount()) + " / " + std::to_string(kHistoricalMapSiteCount) + " discovered\n";
 static constexpr AreaId order[9]={AreaId::NorwichStreet,AreaId::WorcesterCommon,AreaId::PortlandStreet,AreaId::Market,AreaId::Canal,AreaId::KelleySquare,AreaId::SouthbridgeStreet,AreaId::TechnocopiaLobby,AreaId::TechnocopiaResearch};
 for(const auto id:order) {
  const bool visited=(world.visited&(1u<<static_cast<unsigned>(id)))!=0;
  if(!visited) continue;
  const int total=map.discoveredInArea(id)+map.undiscoveredInArea(id);
  if(total==0) continue;
  out+=std::string("  ") + historicalMapDistrictName(id) + ":\n";
  for(int i=0;i<kHistoricalMapSiteCount;i++) {
   const auto& s=kHistoricalMapSites[static_cast<std::size_t>(i)];
   if(s.area!=id || !map.discovered(i)) continue;
   out+=std::string("    ") + s.label + " — " + s.oneLiner + "\n";
  }
  const int left=map.undiscoveredInArea(id);
  if(left==1) out+="    1 undiscovered site here.\n";
  else if(left>1) out+=std::string("    ") + std::to_string(left) + " undiscovered sites here.\n";
 }
 if(map.allDiscovered()) out+="  Every historical site in Worcester is on the map.\n";
 return out;
}
inline bool validHistoricalMap(const HistoricalMap& m) {
 (void)m;
 return true;
}
// Registry cross-check: every site id is unique, every registry id
// resolves in its registry, and every position matches the authoritative
// source (the egg defs for plaques, the world.h constants for landmarks
// and the wall). The canal marker and the canal trace share one registry
// entry on purpose: one fact, two sites.
inline bool validHistoricalMapSites() {
 for(int i=0;i<kHistoricalMapSiteCount;i++) {
  const auto& s=kHistoricalMapSites[static_cast<std::size_t>(i)];
  if(s.siteId==nullptr || !*s.siteId || s.registryId==nullptr || !*s.registryId || s.label==nullptr || !*s.label || s.oneLiner==nullptr || !*s.oneLiner) return false;
  // Sites sit in the seven outdoor districts only; the Technocopia
  // interiors hold no historical site.
  if(s.area!=AreaId::Market && s.area!=AreaId::Canal && s.area!=AreaId::KelleySquare && s.area!=AreaId::WorcesterCommon && s.area!=AreaId::PortlandStreet && s.area!=AreaId::SouthbridgeStreet && s.area!=AreaId::NorwichStreet) return false;
  for(int j=i+1;j<kHistoricalMapSiteCount;j++) if(std::strcmp(s.siteId,kHistoricalMapSites[static_cast<std::size_t>(j)].siteId)==0) return false;
  if(s.kind==HistoricalMapSiteKind::Artwork) { if(artworkById(s.registryId)==nullptr) return false; }
  else if(historicalLandmarkById(s.registryId)==nullptr) return false;
  // No one-liner may assert a current operating status.
  if(std::strstr(s.oneLiner,"currently operating")!=nullptr || std::strstr(s.oneLiner,"open now")!=nullptr) return false;
  float ex=0.f,ez=0.f;
  if(s.kind==HistoricalMapSiteKind::Plaque) {
   const auto* e=easterEggDefById(s.siteId);
   if(e==nullptr) return false;
   ex=e->x; ez=e->z;
  } else if(std::strcmp(s.siteId,"miss_ramen")==0) { ex=kMissRamenX; ez=kMissRamenZ; }
  else if(std::strcmp(s.siteId,"bettys")==0) { ex=kHurricaneBettysX; ez=kHurricaneBettysZ; }
  else if(std::strcmp(s.siteId,"totality")==0) { ex=kTotalityWallX; ez=kTotalityWallZ; }
  else if(std::strcmp(s.siteId,"worcester_common")==0) { ex=kWorcesterCommonX; ez=kWorcesterCommonZ; }
  else if(std::strcmp(s.siteId,"union_station")==0) { ex=kUnionStationX; ez=kUnionStationZ; }
  else if(std::strcmp(s.siteId,"mechanics_hall")==0) { ex=kMechanicsHallX; ez=kMechanicsHallZ; }
  else if(std::strcmp(s.siteId,"blackstone_canal")==0) { ex=kBlackstoneCanalX; ez=kBlackstoneCanalZ; }
  else if(std::strcmp(s.siteId,"bancroft_tower")==0) { ex=kBancroftTowerX; ez=kBancroftTowerZ; }
  else if(std::strcmp(s.siteId,"green_hill_park")==0) { ex=kGreenHillParkX; ez=kGreenHillParkZ; }
  else if(std::strcmp(s.siteId,"antiquarian")==0) { ex=kAntiquarianX; ez=kAntiquarianZ; }
  else return false;
  if(s.x!=ex || s.z!=ez) return false;
 }
 return true;
}
inline std::string saveHistoricalMap(const HistoricalMap& m) {
 const auto payload=std::to_string(m.discoveredMask());
 return "RTHISTMAP 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadHistoricalMap(const std::string& text,HistoricalMap& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTHISTMAP" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 HistoricalMap m; int mask{-1};
 if(!(s>>mask)) return false;
 if(mask<0 || mask>=(1<<kHistoricalMapSiteCount)) return false;
 for(int i=0;i<kHistoricalMapSiteCount;i++) m.found[static_cast<std::size_t>(i)]=(mask&(1<<i))!=0;
 s>>std::ws; if(!s.eof() || !validHistoricalMap(m)) return false;
 destination=m; return true;
}
} // namespace ramen
