// Public art registry tests (The Art of Worcester M1/M2).
#include "../gameplay/public_art.h"
#include <iostream>
#include <string>
using namespace ramen;
static int checks=0;
static void require(bool ok, const char* msg) { checks++; if(!ok) { std::cerr<<"public-art assertion failed: "<<msg<<"\n"; std::exit(1); } }
int main() {
 require(validArtRegistry(),"registry is internally consistent");
 require(kPublicArtworkCount==2,"two artworks are registered in M2");
 const auto* t=artworkById("totality_coney");
 require(t!=nullptr,"Totality is registered");
 require(std::string(t->title)=="Totality" && t->artistCount==2 && std::string(t->artists[0])=="Kai Griffiths" && std::string(t->artists[1])=="Ryan Gardell","Totality attribution is Kai Griffiths and Ryan Gardell");
 require(t->year==2017,"Totality reference year is 2017");
 require(std::string(t->realLocation).find("158 Southbridge Street")!=std::string::npos,"Totality real location is 158 Southbridge Street");
 require(t->gameArea==AreaId::SouthbridgeStreet,"Totality is placed on Southbridge Street");
 require(t->assetStatus==ArtAssetStatus::LicensePending,"Totality is LICENSE_PENDING, not a claimed reproduction");
 require(t->interaction==ArtInteraction::Inspect,"Totality interaction is inspect");
 require(std::string(t->hostBuilding).find("George's Coney Ramen")!=std::string::npos,"in-game host uses the established George's Coney Ramen name");
 bool coneyInShops=false; for(const auto& s : kWorldShops) if(std::string(s)=="George's Coney Ramen") coneyInShops=true;
 require(coneyInShops,"George's Coney Ramen is already the established world shop name (Part IV.5 naming check)");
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
 PublicArtwork dup[2]={kPublicArtworks[0], kPublicArtworks[0]};
 require(!validArtRegistryTable(dup,2),"duplicate artwork ids are rejected");
 std::cout<<"public-art checks="<<checks<<" PASS; registry holds Totality (LICENSE_PENDING, Southbridge Street) and Mooncake (LICENSE_PENDING, unplaced until M5); no reproduction claimed\n";
 return 0;
}
