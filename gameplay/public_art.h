// Public art registry (The Art of Worcester, Part XXVI and XXXI).
// A verified real-world reference is NOT permission to reproduce it.
// Every entry carries an asset status; nothing here claims a license.
// Placeholder art only until an entry reaches AuthorizedReproduction.
#pragma once
#include <array>
#include <cstring>
#include "world.h"
namespace ramen {
enum class ArtAssetStatus { ReferenceVerified, LicensePending, AuthorizedReproduction, OriginalInspiredAsset, RetiredOrRelocated };
enum class ArtCategory { Mural, Sculpture, OpticalArt, HistoricalArt, WooBox, CommunityArt };
enum class ArtInteraction { None, Inspect, OpticalViewer, SmallDiscovery };
struct PublicArtwork {
 const char* id;
 const char* title;
 const char* artists[3];
 int artistCount;
 int year;
 const char* realLocation;
 const char* hostBuilding;
 AreaId gameArea; // AreaId::Count means not yet placed in the world (its geography arrives later).
 ArtCategory category;
 ArtAssetStatus assetStatus;
 ArtInteraction interaction;
 const char* note; // verification and rights note; never a reproduction claim.
};
inline constexpr PublicArtwork kPublicArtworks[] = {
 {"totality_coney", "Totality", {"Kai Griffiths", "Ryan Gardell", nullptr}, 2, 2017,
  "158 Southbridge Street, Worcester, Massachusetts",
  "George's Coney Island (in-game: George's Coney Ramen)",
  AreaId::SouthbridgeStreet, ArtCategory::Mural, ArtAssetStatus::LicensePending, ArtInteraction::Inspect,
  "Geometric faces and surreal detail on the exterior side wall. Location and the Artifakt Studios credit are corroborated by a 2026 street photo of the wall; title, artists and 2017 date are per the directive's Artifakt Studios reference. No reproduction permission; placeholder art only until licensed."},
 {"mooncake", "Mooncake", {"Insane51", nullptr, nullptr}, 1, 2018,
  "Federal Street side of the Hanover Theatre, 2 Southbridge Street, Worcester, Massachusetts",
  "Hanover Theatre",
  AreaId::Count, ArtCategory::OpticalArt, ArtAssetStatus::LicensePending, ArtInteraction::OpticalViewer,
  "Red/blue anaglyph: the blue lens shows the embracing couple, the red lens shows the skeletons. Large viewing glasses by Michael D'Angelo (ninjamotofab), installed April 2021. Year disputed in sources: 2018 per contemporary festival reporting, 2019 per the artist's page as cited by Street Art Utopia. Hanover Theatre geography arrives in M5; not yet placed."},
};
inline constexpr int kPublicArtworkCount = 2;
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
inline bool validArtRegistryTable(const PublicArtwork* table, int count) {
 if(table==nullptr || count<1) return false;
 for(int i=0;i<count;i++) {
  const auto& a=table[i];
  if(a.id==nullptr || a.id[0]=='\0' || a.title==nullptr || a.title[0]=='\0') return false;
  if(a.artistCount<1 || a.artistCount>3) return false;
  for(int j=0;j<a.artistCount;j++) if(a.artists[j]==nullptr || a.artists[j][0]=='\0') return false;
  if(a.year<1900 || a.year>2026) return false;
  if(a.realLocation==nullptr || a.realLocation[0]=='\0') return false;
  if(a.hostBuilding==nullptr || a.hostBuilding[0]=='\0') return false;
  if(a.note==nullptr || a.note[0]=='\0') return false;
  if(a.gameArea!=AreaId::Count && static_cast<int>(a.gameArea)>=static_cast<int>(AreaId::Count)) return false;
  if(a.interaction==ArtInteraction::OpticalViewer && a.category!=ArtCategory::OpticalArt) return false;
  for(int j=i+1;j<count;j++) if(std::strcmp(a.id, table[j].id)==0) return false;
 }
 return true;
}
inline bool validArtRegistry() { return validArtRegistryTable(kPublicArtworks, kPublicArtworkCount); }
} // namespace ramen
