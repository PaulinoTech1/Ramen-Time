#include "gameplay/historical_landmarks.h"
#include <cstdlib>
#include <iostream>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"historical landmarks assertion failed: "<<message<<"\n"; std::exit(1); } }
}
int main() {
 using namespace ramen;
 require(validHistoricalRegistry(),"the historical fact registry is valid");
 require(kHistoricalLandmarkCount==16,"sixteen historical landmarks are registered (Miss Ramen, Hurricane Betty's, eight M7 eggs, Worcester Common, Union Station, Mechanics Hall, Bancroft Tower, Green Hill Park, American Antiquarian Society)");
 const auto* diner=historicalLandmarkById("miss_worcester_diner");
 require(diner!=nullptr,"Miss Ramen is in the registry");
 require(std::string(diner->realName)=="Miss Worcester Diner" && std::string(diner->fictionalName)=="Miss Ramen","the diner keeps its real name in the fact record and Miss Ramen in the game");
 require(std::string(diner->realLocation).find("302 Southbridge Street")!=std::string::npos,"the diner is at 302 Southbridge Street");
 require(std::string(diner->fact).find("1948")!=std::string::npos && std::string(diner->fact).find("Worcester Lunch Car Company")!=std::string::npos,"the diner fact names 1948 and the Worcester Lunch Car Company");
 require(diner->verification==HistoricalVerification::SourceVerified,"the diner history is source-verified");
 const auto* bettys=historicalLandmarkById("hurricane_bettys");
 require(bettys!=nullptr,"Hurricane Betty's is in the registry");
 require(std::string(bettys->realName)=="Hurricane Betty's" && std::string(bettys->fictionalName)=="Hurricane Betty's","Hurricane Betty's retains its real-world name in the game");
 require(std::string(bettys->realLocation).find("350 Southbridge Street")!=std::string::npos,"Hurricane Betty's is at 350 Southbridge Street");
 require(std::string(kHurricaneBettysSlogan)=="SAVING THE WORLD ONE BOWL AT A TIME","the new slogan is exact");
 require(bettys->verification!=HistoricalVerification::SourceVerified,"no current operating status is asserted for Hurricane Betty's");
 require(landmarkExemptFromRamenRule("hurricane_bettys"),"Hurricane Betty's is the sole non-ramen commercial establishment");
 require(!landmarkExemptFromRamenRule("miss_worcester_diner"),"Miss Ramen is not exempt: it serves ramen");
 require(!landmarkExemptFromRamenRule("unknown") && !landmarkExemptFromRamenRule(nullptr),"nothing else is exempt from the ramen rule");
 require(historicalLandmarkById("unknown")==nullptr && historicalLandmarkById(nullptr)==nullptr,"unknown landmark ids resolve to nothing");
 // Historical Easter eggs (M7): eight more entries, all source-verified,
 // each carrying one dated fact. The Elm Park entry under-claims on
 // purpose: "one of the first", not "the first" (Hartford's Bushnell
 // Park bought its land earlier the same year).
 struct EggFact { const char* id; const char* needle; };
 const EggFact eggFacts[8]={{"smiley_face","1963"},{"howland_valentines","1849"},{"womens_rights_1850","October 23-24, 1850"},{"burnside_fountain","1912"},{"salisbury_mansion","1772"},{"blackstone_canal","49 granite locks"},{"triple_deckers","6,000"},{"elm_park","one of the first"}};
 for(const auto& ef:eggFacts) {
  const auto* egg=historicalLandmarkById(ef.id);
  require(egg!=nullptr,"every M7 egg is in the registry");
  require(egg->verification==HistoricalVerification::SourceVerified,"every M7 egg fact is source-verified");
  require(std::string(egg->fact).find(ef.needle)!=std::string::npos,"every M7 egg fact carries its dated detail");
  require(!landmarkExemptFromRamenRule(ef.id),"no egg is exempt from the ramen rule");
 }
 // Worcester Common itself (M9): one entry for the green, source-verified,
 // carrying every dated fact the examine sequence paraphrases.
 const auto* common=historicalLandmarkById("worcester_common");
 require(common!=nullptr,"Worcester Common is in the registry");
 require(common->verification==HistoricalVerification::SourceVerified,"the Common facts are source-verified");
 require(std::string(common->fact).find("1669")!=std::string::npos && std::string(common->fact).find("July 14, 1776")!=std::string::npos && std::string(common->fact).find("Isaiah Thomas")!=std::string::npos,"the Common fact carries 1669 and the July 14, 1776 reading");
 require(std::string(common->fact).find("1896")!=std::string::npos && std::string(common->fact).find("November 30, 2012")!=std::string::npos,"the Common fact carries City Hall 1896 and the Oval's first skate");
 require(!landmarkExemptFromRamenRule("worcester_common"),"the Common is not exempt from the ramen rule");
 for(const auto& l:kHistoricalLandmarks) {
  require(std::string(l.fact).find("currently operating")==std::string::npos && std::string(l.fact).find("open now")==std::string::npos,"no fact asserts a current operating status");
  require(l.fictionalChangeCount>0,"every landmark records what the game changed");
 }
 std::cout<<"historical landmarks checks="<<checks<<" PASS\n";
}
