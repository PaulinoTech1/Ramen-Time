// Public art registry (The Art of Worcester, Part XXVI and XXXI; The Walls of
// Worcester, Part IX). A verified real-world reference is NOT permission to
// reproduce it. Every entry carries an asset status; nothing here claims a
// license. Placeholder art only until an entry reaches AuthorizedReproduction.
// Honesty rules: year 0 means the year is unverified (never invent one);
// artistCount 0 means the artist is unverified (never invent a name).
#pragma once
#include <array>
#include <cstring>
#include "world.h"
namespace ramen {
enum class ArtAssetStatus { ReferenceVerified, LicensePending, AuthorizedReproduction, OriginalInspiredAsset, RetiredOrRelocated };
enum class ArtHistoricalStatus { CurrentlyVerified, HistoricallyDocumented, Replaced, Removed, LocationUncertain, NeedsReverification };
enum class ArtCategory { Mural, Sculpture, OpticalArt, HistoricalArt, WooBox, CommunityArt };
enum class ArtInteraction { None, Inspect, OpticalViewer, SmallDiscovery, Historical };
struct PublicArtwork {
 const char* id;
 const char* title;
 const char* artists[3];
 int artistCount;
 int year; // 0 = unverified/unknown
 const char* realLocation;
 const char* hostBuilding;
 AreaId gameArea; // AreaId::Count means not yet placed in the world (its geography arrives later).
 ArtCategory category;
 ArtAssetStatus assetStatus;
 ArtInteraction interaction;
 ArtHistoricalStatus historicalStatus;
 const char* note; // verification and rights note; never a reproduction claim.
};
inline constexpr PublicArtwork kPublicArtworks[] = {
 {"totality_coney", "Totality", {"Kai Griffiths", "Ryan Gardell", nullptr}, 2, 2017,
  "158 Southbridge Street, Worcester, Massachusetts",
  "George's Coney Island (in-game: George's Coney Counter)",
  AreaId::SouthbridgeStreet, ArtCategory::Mural, ArtAssetStatus::LicensePending, ArtInteraction::Inspect, ArtHistoricalStatus::CurrentlyVerified,
  "Geometric faces and surreal detail on the exterior side wall. Location and the Artifakt Studios credit are corroborated by a 2026 street photo of the wall; title, artists and 2017 date are per the directive's Artifakt Studios reference. No reproduction permission; placeholder art only until licensed."},
 {"mooncake", "Mooncake", {"Insane51", nullptr, nullptr}, 1, 2018,
  "Federal Street side of the Hanover Theatre, 2 Southbridge Street, Worcester, Massachusetts",
  "Hanover Theatre",
  AreaId::Count, ArtCategory::OpticalArt, ArtAssetStatus::LicensePending, ArtInteraction::OpticalViewer, ArtHistoricalStatus::CurrentlyVerified,
  "Red/blue anaglyph: the blue lens shows the embracing couple, the red lens shows the skeletons. Large viewing glasses by Michael D'Angelo (ninjamotofab), installed April 2021. Year disputed in sources: 2018 per contemporary festival reporting, 2019 per the artist's page as cited by Street Art Utopia. Hanover Theatre geography arrives in M5; not yet placed."},
 {"marka27_family_portrait", "Marka27 Family Portrait", {"Victor \"Marka27\" Quinonez", nullptr, nullptr}, 1, 2016,
  "Federal Plaza Garage, 570 Main Street, Worcester, Massachusetts",
  "Federal Plaza Garage",
  AreaId::Count, ArtCategory::Mural, ArtAssetStatus::LicensePending, ArtInteraction::Inspect, ArtHistoricalStatus::CurrentlyVerified,
  "Three vertically arranged women: the artist's wife and two daughters, who did not know they were the models until the project was complete. Tall, narrow, triangular composition. Still present Sept 2026 (Downtown Worcester BID). No reproduction permission; placeholder art only."},
 {"christina_angelina", "Christina Angelina Mural", {"Christina Angelina", nullptr, nullptr}, 1, 2016,
  "Federal Plaza Garage, 570 Main Street, Worcester, Massachusetts",
  "Federal Plaza Garage",
  AreaId::Count, ArtCategory::Mural, ArtAssetStatus::LicensePending, ArtInteraction::Inspect, ArtHistoricalStatus::CurrentlyVerified,
  "Massive portrait depicting strength and vulnerability, on the opposing side of the garage from the Marka27 mural (Angelina left, Marka27 right per MassDayTripping). Year per the 2016 POW! WOW! festival; the BID tour does not date it separately. No reproduction permission."},
 {"wall_of_women", "Worcester Wall of Women", {"Sharinna Travieso", "Jennessa Burks", nullptr}, 2, 2026,
  "YWCA Central Massachusetts, Francis J. McGrath Boulevard near Franklin Street, Worcester, Massachusetts",
  "YWCA Central Massachusetts",
  AreaId::Count, ArtCategory::Mural, ArtAssetStatus::LicensePending, ArtInteraction::Historical, ArtHistoricalStatus::CurrentlyVerified,
  "120 feet, 40 women from Worcester's past and present; unveiled Oct 24, 2026; large painted QR code at the Franklin Street end linking to each woman's history. Replaced Mother Maiden Crone on the same wall. Individual biographies come only from the official YWCA project record; do not invent them. No reproduction permission."},
 {"mother_maiden_crone", "Mother Maiden Crone", {"Sharinna Travieso", "Jennessa Burks", nullptr}, 2, 2016,
  "YWCA Central Massachusetts, Francis J. McGrath Boulevard near Franklin Street, Worcester, Massachusetts",
  "YWCA Central Massachusetts",
  AreaId::Count, ArtCategory::Mural, ArtAssetStatus::RetiredOrRelocated, ArtInteraction::None, ArtHistoricalStatus::Replaced,
  "Travieso's first public artwork; occupied the YWCA wall about 10 years until painted over for the Wall of Women in Oct 2026. Year estimated from the 10-year span, not a dated source. Never render on the same wall as the Wall of Women."},
 {"morgan_blair", "Morgan Blair Mural", {"Morgan Blair", nullptr, nullptr}, 1, 0,
  "Mechanics Hall, 321 Main Street, Worcester, Massachusetts",
  "Mechanics Hall",
  AreaId::Count, ArtCategory::Mural, ArtAssetStatus::LicensePending, ArtInteraction::Inspect, ArtHistoricalStatus::NeedsReverification,
  "Abstract forms and architectural references complementing the hall. Year unverified; do not invent one."},
 {"og_slick", "Slick", {"OG Slick", nullptr, nullptr}, 1, 0,
  "Palladium, 261 Main Street, Worcester, Massachusetts",
  "The Palladium",
  AreaId::Count, ArtCategory::Mural, ArtAssetStatus::LicensePending, ArtInteraction::Inspect, ArtHistoricalStatus::NeedsReverification,
  "Smiley-face imagery; Worcester's smiley-face heritage. Year unverified."},
 {"arlin_graff_bird6", "Bird #6", {"Arlin Graff", nullptr, nullptr}, 1, 0,
  "Palladium, 261 Main Street, Worcester, Massachusetts",
  "The Palladium",
  AreaId::Count, ArtCategory::Mural, ArtAssetStatus::LicensePending, ArtInteraction::Inspect, ArtHistoricalStatus::NeedsReverification,
  "Large hummingbird mural. Year unverified."},
 {"askew_one", "Askew One Mural", {"Askew One", nullptr, nullptr}, 1, 0,
  "YWCA, 1 Salem Street, Worcester, Massachusetts",
  "YWCA Central Massachusetts",
  AreaId::Count, ArtCategory::Mural, ArtAssetStatus::LicensePending, ArtInteraction::Inspect, ArtHistoricalStatus::HistoricallyDocumented,
  "Historically documented YWCA mural. The 2016 YWCA works may have been painted over (WPI 2018 notes 2016 murals including the YWCA were painted over); current state needs reverification. Do not assume it shares a wall with the Wall of Women."},
 {"sydney_james", "Sydney James Mural", {"Sydney James", nullptr, nullptr}, 1, 0,
  "YWCA area, Worcester, Massachusetts",
  "YWCA Central Massachusetts",
  AreaId::Count, ArtCategory::Mural, ArtAssetStatus::LicensePending, ArtInteraction::Inspect, ArtHistoricalStatus::HistoricallyDocumented,
  "Historically documented YWCA-area mural. Exact placement needs verification; same painted-over caution as Askew One."},
 {"greg_mike", "Greg Mike Mural", {"Greg Mike", nullptr, nullptr}, 1, 0,
  "3 Salem Street, Worcester, Massachusetts (Salem Street, near the public library)",
  "Worcester Public Library area",
  AreaId::Count, ArtCategory::Mural, ArtAssetStatus::LicensePending, ArtInteraction::Inspect, ArtHistoricalStatus::NeedsReverification,
  "Expressive cartoon and wildlife imagery. Year unverified."},
 {"wrdsmth", "WRDSMTH Mural", {"WRDSMTH", nullptr, nullptr}, 1, 0,
  "Worcester Public Library area, 3 Salem Street, Worcester, Massachusetts",
  "Worcester Public Library",
  AreaId::Count, ArtCategory::Mural, ArtAssetStatus::LicensePending, ArtInteraction::Inspect, ArtHistoricalStatus::NeedsReverification,
  "Typewriter-themed mural connecting to Worcester's literary and inventive history. Year unverified."},
 {"tavar_zawacki", "Tavar Zawacki Mural", {"Tavar Zawacki", nullptr, nullptr}, 1, 0,
  "DCU Center, 50 Foster Street, Worcester, Massachusetts",
  "DCU Center",
  AreaId::Count, ArtCategory::Mural, ArtAssetStatus::LicensePending, ArtInteraction::Inspect, ArtHistoricalStatus::NeedsReverification,
  "Large-scale romantic message (per the Downtown Worcester mural guide). Year unverified."},
 {"ben_johnston", "Ben Johnston Mural", {"Ben Johnston", nullptr, nullptr}, 1, 0,
  "832 Main Street, Worcester, Massachusetts",
  "832 Main Street (Main South)",
  AreaId::Count, ArtCategory::Mural, ArtAssetStatus::LicensePending, ArtInteraction::Inspect, ArtHistoricalStatus::NeedsReverification,
  "Main South artwork. Year unverified."},
 {"tombob", "TomBob Mural", {"TomBob", nullptr, nullptr}, 1, 0,
  "Jacob Hiatt School, 772 Main Street, Worcester, Massachusetts",
  "Jacob Hiatt School",
  AreaId::Count, ArtCategory::Mural, ArtAssetStatus::LicensePending, ArtInteraction::Inspect, ArtHistoricalStatus::NeedsReverification,
  "Public-facing school art; visible from pedestrian routes only, no school interior. Year unverified."},
 {"max_sansing", "Major Taylor Tribute", {"Max Sansing", nullptr, nullptr}, 1, 0,
  "Chandler Elementary School, 114 Chandler Street, Worcester, Massachusetts",
  "Chandler Elementary School",
  AreaId::Count, ArtCategory::Mural, ArtAssetStatus::LicensePending, ArtInteraction::Historical, ArtHistoricalStatus::NeedsReverification,
  "Celebrates Major Taylor, pioneering Black professional cyclist associated with Worcester. Treat respectfully; optional historical information only; no fictional dialogue for Major Taylor. Year unverified."},
 {"austin_tx", "Austin, TX", {nullptr, nullptr, nullptr}, 0, 0,
  "Salem and Franklin Streets area, Worcester, Massachusetts",
  "Salem/Franklin Streets",
  AreaId::Count, ArtCategory::Mural, ArtAssetStatus::LicensePending, ArtInteraction::Inspect, ArtHistoricalStatus::LocationUncertain,
  "Vintage-style mural. Artist attribution unverified: the reference article's image filename suggests Jason Eatherly, which is NOT confirmation; do not record it as fact. Exact wall and current presence unverified."},
 {"block_player", "The Block Player", {nullptr, nullptr, nullptr}, 0, 0,
  "Main and Chatham Streets, Worcester, Massachusetts",
  "Main/Chatham Streets",
  AreaId::Count, ArtCategory::Mural, ArtAssetStatus::LicensePending, ArtInteraction::Inspect, ArtHistoricalStatus::LocationUncertain,
  "Street-corner artwork, separate from the POW! WOW! festival per the guide. Artist, precise placement and current status all unverified; do not attribute it to POW! WOW! without evidence."},
};
inline constexpr int kPublicArtworkCount = 19;
inline const PublicArtwork* artworkById(const char* id) {
 if(id==nullptr) return nullptr;
 for(const auto& a : kPublicArtworks) if(std::strcmp(a.id, id)==0) return &a;
 return nullptr;
}
inline int artworksInArea(AreaId area) {
 int n=0; for(const auto& a : kPublicArtworks) if(a.gameArea==area) n++;
 return n;
}
inline const char* artAssetStatusName(ArtAssetStatus s) {
 switch(s) {
  case ArtAssetStatus::ReferenceVerified: return "REFERENCE_VERIFIED";
  case ArtAssetStatus::LicensePending: return "LICENSE_PENDING";
  case ArtAssetStatus::AuthorizedReproduction: return "AUTHORIZED_REPRODUCTION";
  case ArtAssetStatus::OriginalInspiredAsset: return "ORIGINAL_INSPIRED_ASSET";
  case ArtAssetStatus::RetiredOrRelocated: return "RETIRED_OR_RELOCATED";
 }
 return "";
}
inline const char* artHistoricalStatusName(ArtHistoricalStatus s) {
 switch(s) {
  case ArtHistoricalStatus::CurrentlyVerified: return "CURRENTLY_VERIFIED";
  case ArtHistoricalStatus::HistoricallyDocumented: return "HISTORICALLY_DOCUMENTED";
  case ArtHistoricalStatus::Replaced: return "REPLACED";
  case ArtHistoricalStatus::Removed: return "REMOVED";
  case ArtHistoricalStatus::LocationUncertain: return "LOCATION_UNCERTAIN";
  case ArtHistoricalStatus::NeedsReverification: return "NEEDS_REVERIFICATION";
 }
 return "";
}
inline bool validArtRegistryTable(const PublicArtwork* table, int count) {
 if(table==nullptr || count<1) return false;
 for(int i=0;i<count;i++) {
  const auto& a=table[i];
  if(a.id==nullptr || a.id[0]=='\0' || a.title==nullptr || a.title[0]=='\0') return false;
  if(a.artistCount<0 || a.artistCount>3) return false;
  for(int j=0;j<a.artistCount;j++) if(a.artists[j]==nullptr || a.artists[j][0]=='\0') return false;
  if(a.year!=0 && (a.year<1900 || a.year>2026)) return false;
  if(a.realLocation==nullptr || a.realLocation[0]=='\0') return false;
  if(a.hostBuilding==nullptr || a.hostBuilding[0]=='\0') return false;
  if(a.note==nullptr || a.note[0]=='\0') return false;
  if(a.gameArea!=AreaId::Count && static_cast<int>(a.gameArea)>=static_cast<int>(AreaId::Count)) return false;
  if(a.interaction==ArtInteraction::OpticalViewer && a.category!=ArtCategory::OpticalArt) return false;
  if(a.historicalStatus==ArtHistoricalStatus::Replaced && a.assetStatus!=ArtAssetStatus::RetiredOrRelocated) return false;
  for(int j=i+1;j<count;j++) if(std::strcmp(a.id, table[j].id)==0) return false;
 }
 return true;
}
inline bool validArtRegistry() { return validArtRegistryTable(kPublicArtworks, kPublicArtworkCount); }
} // namespace ramen
