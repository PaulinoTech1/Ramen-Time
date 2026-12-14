// Public art registry tests (The Art of Worcester M1/M2).
#include "../gameplay/public_art.h"
#include <iostream>
#include <string>
using namespace ramen;
static int checks=0;
static void require(bool ok, const char* msg) { checks++; if(!ok) { std::cerr<<"public-art assertion failed: "<<msg<<"\n"; std::exit(1); } }
int main() {
 require(validArtRegistry(),"registry is internally consistent");
 require(kPublicArtworkCount==19,"nineteen artworks are registered after the Walls expansion");
 const auto* t=artworkById("totality_coney");
 require(t!=nullptr,"Totality is registered");
 require(std::string(t->title)=="Totality" && t->artistCount==2 && std::string(t->artists[0])=="Kai Griffiths" && std::string(t->artists[1])=="Ryan Gardell","Totality attribution is Kai Griffiths and Ryan Gardell");
 require(t->year==2017,"Totality reference year is 2017");
 require(std::string(t->realLocation).find("158 Southbridge Street")!=std::string::npos,"Totality real location is 158 Southbridge Street");
 require(t->gameArea==AreaId::SouthbridgeStreet,"Totality is placed on Southbridge Street");
 require(t->assetStatus==ArtAssetStatus::LicensePending,"Totality is LICENSE_PENDING, not a claimed reproduction");
 require(t->interaction==ArtInteraction::Inspect,"Totality interaction is inspect");
 require(std::string(t->hostBuilding).find("George's Coney Counter")!=std::string::npos,"in-game host uses the established George's Coney Counter name");
 // Living Worcester PR1: George's Coney Counter remains the Totality
 // wall's host-building name (asserted above); it is no longer
 // presented as a nearby shop by the removed kWorldShops cycle.
 require(std::string(t->hostBuilding).find("Coney")!=std::string::npos,"Totality host building keeps its established name");
 require(std::string(artAssetStatusName(t->assetStatus))=="LICENSE_PENDING","status name is LICENSE_PENDING");
 const auto* m=artworkById("mooncake");
 require(m!=nullptr,"Mooncake is registered");
 require(std::string(m->title)=="Mooncake" && m->artistCount==1 && std::string(m->artists[0])=="Insane51","Mooncake artist is Insane51");
 require(m->year==2018,"Mooncake reference year is 2018 per contemporary festival reporting (2019 dispute noted in the registry)");
 require(std::string(m->realLocation).find("Federal Street")!=std::string::npos,"Mooncake real location is the Federal Street side of the Hanover Theatre");
 require(m->gameArea==AreaId::Count,"Mooncake is not yet placed; Hanover Theatre geography arrives in M5");
 require(m->category==ArtCategory::OpticalArt && m->interaction==ArtInteraction::OpticalViewer,"Mooncake is optical art with the viewer interaction");
 require(m->assetStatus==ArtAssetStatus::LicensePending,"Mooncake is LICENSE_PENDING, not a claimed reproduction");
 require(artworkById("no_such_art")==nullptr,"unknown artwork id returns null");
 require(artworksInArea(AreaId::SouthbridgeStreet)==1,"Southbridge Street holds one registered artwork");
 require(artworksInArea(AreaId::Market)==0,"Market holds no registered artwork yet");
 // Walls of Worcester expansion: the Federal Plaza Garage pair, the Wall of
 // Women and its replaced predecessor, and the rest of the roster.
 const auto* marka=artworkById("marka27_family_portrait");
 require(marka!=nullptr,"Marka27 family portrait is registered");
 require(marka->artistCount==1 && std::string(marka->artists[0])=="Victor \"Marka27\" Quinonez" && marka->year==2016,"Marka27 attribution is Victor Quinonez, 2016");
 require(std::string(marka->realLocation).find("570 Main St")!=std::string::npos,"Marka27 location is the Federal Plaza Garage, 570 Main St");
 require(marka->gameArea==AreaId::Count && marka->historicalStatus==ArtHistoricalStatus::CurrentlyVerified,"Marka27 is verified but unplaced until the downtown geography exists");
 const auto* angel=artworkById("christina_angelina");
 require(angel!=nullptr && angel->year==2016 && std::string(angel->realLocation).find("570 Main St")!=std::string::npos,"Christina Angelina is at the same garage, 2016 festival year");
 const auto* wow=artworkById("wall_of_women");
 require(wow!=nullptr,"Wall of Women is registered");
 require(wow->artistCount==2 && std::string(wow->artists[0])=="Sharinna Travieso" && std::string(wow->artists[1])=="Jennessa Burks" && wow->year==2026,"Wall of Women artists are Travieso and Burks, unveiled 2026");
 require(std::string(wow->realLocation).find("McGrath")!=std::string::npos && wow->interaction==ArtInteraction::Historical,"Wall of Women is on McGrath Boulevard with the historical interaction");
 const auto* mmc=artworkById("mother_maiden_crone");
 require(mmc!=nullptr && mmc->historicalStatus==ArtHistoricalStatus::Replaced && mmc->assetStatus==ArtAssetStatus::RetiredOrRelocated && mmc->interaction==ArtInteraction::None,"Mother Maiden Crone is REPLACED and retired, never rendered beside its replacement");
 require(std::string(artHistoricalStatusName(ArtHistoricalStatus::Replaced))=="REPLACED","historical status name is REPLACED");
 require(artworksInArea(AreaId::Count)==18,"eighteen of nineteen artworks are unplaced; only Totality has a game area");
 const auto* sansing=artworkById("max_sansing");
 require(sansing!=nullptr && sansing->interaction==ArtInteraction::Historical && std::string(sansing->title).find("Major Taylor")!=std::string::npos,"Max Sansing entry is the Major Taylor tribute with the historical interaction");
 const auto* austin=artworkById("austin_tx");
 require(austin!=nullptr && austin->artistCount==0 && austin->year==0 && austin->historicalStatus==ArtHistoricalStatus::LocationUncertain,"Austin TX records an unverified artist and year, never an invented credit");
 const auto* block=artworkById("block_player");
 require(block!=nullptr && block->artistCount==0 && block->historicalStatus==ArtHistoricalStatus::LocationUncertain,"The Block Player records an unverified artist, never an invented credit");
 const auto* blair=artworkById("morgan_blair");
 require(blair!=nullptr && blair->year==0 && blair->historicalStatus==ArtHistoricalStatus::NeedsReverification,"unknown years stay 0, never invented");
 PublicArtwork dup[2]={kPublicArtworks[0], kPublicArtworks[0]};
 require(!validArtRegistryTable(dup,2),"duplicate artwork ids are rejected");
 std::cout<<"public-art checks="<<checks<<" PASS; registry holds 19 artworks (Totality placed on Southbridge Street, Mooncake unplaced until M5, 17 Walls entries); no reproduction claimed, no invented years or artists\n";
 return 0;
}
