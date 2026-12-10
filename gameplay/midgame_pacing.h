// Midgame pacing (autonomous run 2026-12-09): seals 4 through 10,
// where campaigns sag. Two pure text derivations, no state:
//
// 1. The halfway milestone. campaign.h has derived halfSeals (seven
//    of fourteen) since the seals campaign landed, but no surface
//    ever showed it: the victory banner and the objective line read
//    identically at seals 4 and 10, one template with a counter.
//    sealMilestoneClause names the milestone at exactly seven seals
//    so the midgame has a marked midpoint.
//
// 2. Long-leg route naming. The remote objective named only the
//    first gate, so the campaign's longest leg (Elm Park to
//    Quinsigamond Lake into seal 9, four districts) read the same as
//    a one-hop step and revealed itself one gate at a time.
//    longRouteClause names the route length at three or more
//    districts, the visited districts it passes through, and an
//    eat/rest stop on the way when one exists (Miss Ramen on
//    Southbridge Street, the Market counter), turning a dead stretch
//    into a journey with stops. Unvisited intermediate districts
//    are never named (C2/B11): the length still shows, the names do
//    not, and no stop is advertised in a district the party has not
//    reached.
#pragma once
#include <string>
#include <vector>
#include "world_map.h"
namespace ramen {
// Small number words for pacing prose; digits beyond the table.
inline std::string pacingNumberWord(int n) {
 switch(n) {
  case 1: return "one";
  case 2: return "two";
  case 3: return "three";
  case 4: return "four";
  case 5: return "five";
  case 6: return "six";
  case 7: return "seven";
  default: return std::to_string(n);
 }
}
inline std::string pacingNumberWordCapital(int n) {
 std::string w=pacingNumberWord(n);
 if(!w.empty() && w[0]>='a' && w[0]<='z') w[0]=static_cast<char>(w[0]-'a'+'A');
 return w;
}
// The halfway clause appended after a seal count, or "" off the
// milestone. Leading space included: callers append after a period.
inline void appendSealMilestoneClause(std::string& out,int seals) {
 if(seals!=kSealCount/2) return;
 out+=" Halfway there: ";
 out+=pacingNumberWord(kSealCount-seals);
 out+=" seals remain.";
}
inline std::string sealMilestoneClause(int seals) {
 std::string out;
 appendSealMilestoneClause(out,seals);
 return out;
}
// The long-leg clause appended after the first-gate direction, or ""
// for a leg under three districts. `path` is the guidance route
// (objectiveRoute), origin first, destination last; `visited` is the
// visited-area mask. Leading space included.
inline std::string longRouteClause(const std::vector<AreaId>& path,unsigned visited) {
 if(path.size()<4) return ""; // fewer than three hops
 const int hops=static_cast<int>(path.size())-1;
 std::string out=" "+pacingNumberWordCapital(hops)+" districts away";
 bool allVisited=true;
 for(std::size_t i=1;i+1<path.size();i++)
  if((visited&(1u<<static_cast<unsigned>(path[i])))==0) allVisited=false;
 if(allVisited) {
  out+=", through ";
  for(std::size_t i=1;i+1<path.size();i++) {
   if(i>1) out+=(i+2==path.size()?", and ":", ");
   out+=areaShortName(path[i]);
  }
 }
 out+=".";
 // One eat/rest stop on the way, the first visited intermediate
 // district that has one. The destination is never the stop: the
 // clause is about the journey, not the arrival.
 for(std::size_t i=1;i+1<path.size();i++) {
  if((visited&(1u<<static_cast<unsigned>(path[i])))==0) continue;
  if(path[i]==AreaId::SouthbridgeStreet) {
   out+=" Miss Ramen on Southbridge Street is on the way: eat and rest there before the next seal.";
   break;
  }
  if(path[i]==AreaId::Market) {
   out+=" The Market counter is on the way: rest, eat, and spend tickets there before the next seal.";
   break;
  }
 }
 return out;
}
} // namespace ramen
