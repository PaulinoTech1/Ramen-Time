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
 require(kHistoricalLandmarkCount==2,"two historical landmarks are registered (Miss Ramen, Hurricane Betty's)");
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
 for(const auto& l:kHistoricalLandmarks) {
  require(std::string(l.fact).find("currently operating")==std::string::npos && std::string(l.fact).find("open now")==std::string::npos,"no fact asserts a current operating status");
  require(l.fictionalChangeCount>0,"every landmark records what the game changed");
 }
 std::cout<<"historical landmarks checks="<<checks<<" PASS\n";
}
