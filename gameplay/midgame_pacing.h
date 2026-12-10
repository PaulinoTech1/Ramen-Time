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
//    Southbridge Street, the Market counter, the always-open Elm
//    Park kiosk), turning a dead stretch into a journey with
//    stops. A two-hop leg names only the stop (midgame depth 3:
//    seal 5 via the Market, seal 7 via Elm Park). Unvisited
//    intermediate districts are never named (C2/B11): the length
//    still shows, the names do not, and no stop is advertised in a
//    district the party has not reached.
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
// One eat/rest stop sentence for the first visited intermediate
// district that has one, or "". The destination is never the stop:
// the clause is about the journey, not the arrival. Elm Park's
// kiosk is always open (ramen_shops.h), so it is a stop on any leg
// through the park, like Miss Ramen and the Market counter.
inline std::string routeStopClause(const std::vector<AreaId>& path,unsigned visited) {
 for(std::size_t i=1;i+1<path.size();i++) {
  // Midgame depth 5: a corrupt path entry shifts the visited mask
  // out of range; it is unvisited and claims no stop.
  const int ordinal=static_cast<int>(path[i]);
  if(ordinal<0 || ordinal>=static_cast<int>(AreaId::Count)) continue;
  if((visited&(1u<<static_cast<unsigned>(path[i])))==0) continue;
  if(path[i]==AreaId::SouthbridgeStreet)
   return " Miss Ramen on Southbridge Street is on the way: eat and rest there before the next seal.";
  if(path[i]==AreaId::Market)
   return " The Market counter is on the way: rest, eat, and spend tickets there before the next seal.";
  if(path[i]==AreaId::ElmPark)
   return " The Highland Footbridge Ramen Kiosk in Elm Park is on the way: eat and recover there before the next seal.";
 }
 return "";
}
// The long-leg clause appended after the first-gate direction, or ""
// for a leg under two districts. A two-hop leg stays terse about
// length but still names a stop district it passes through (seal 5
// via the Market, seal 7 via Elm Park): the stop was invisible
// until the party stumbled into it. `path` is the guidance route
// (objectiveRoute), origin first, destination last; `visited` is
// the visited-area mask. Leading space included.
inline std::string longRouteClause(const std::vector<AreaId>& path,unsigned visited) {
 // Midgame depth 4: the Technocopia interiors are rooms inside one
 // building on Portland Street, not districts on the journey. A leg
 // starting on the research floor counted the lobby and Portland as
 // two of "four districts away" and named the lobby as a district
 // passed through, while the direction clause already said "Exit to
 // Portland Street". Count and name street districts only. The
 // interiors are skipped in place, not copied out, so the guide line
 // keeps its allocation ceiling (perf depth 3). The stop clause reads
 // the full path: the interiors are a dead end off Portland Street,
 // so they only ever sit at a leg's ends, and they hold no stop.
 const auto interior=[](AreaId a) { return a==AreaId::TechnocopiaLobby || a==AreaId::TechnocopiaResearch; };
 std::size_t first=path.size(),last=path.size(),streetCount=0;
 for(std::size_t i=0;i<path.size();i++) {
  if(interior(path[i])) continue;
  if(first==path.size()) first=i;
  last=i; ++streetCount;
 }
 if(streetCount<3) return ""; // fewer than two street hops
 if(streetCount==3) return routeStopClause(path,visited);
 const int hops=static_cast<int>(streetCount)-1;
 std::string out=" "+pacingNumberWordCapital(hops)+" districts away";
 bool allVisited=true;
 for(std::size_t i=first+1;i<last;i++) {
  if(interior(path[i])) continue;
  // Midgame depth 5: a corrupt intermediate is unvisited and
  // unnamed (the shift and areaShortName read out of range).
  const int ordinal=static_cast<int>(path[i]);
  if(ordinal<0 || ordinal>=static_cast<int>(AreaId::Count) ||
     (visited&(1u<<static_cast<unsigned>(path[i])))==0) allVisited=false;
 }
 if(allVisited) {
  out+=", through ";
  const std::size_t named=streetCount-2;
  std::size_t k=0;
  for(std::size_t i=first+1;i<last;i++) {
   if(interior(path[i])) continue;
   if(k>0) out+=(k+1==named?(named==2?" and ":", and "):", ");
   out+=areaShortName(path[i]);
   ++k;
  }
 }
 out+=".";
 out+=routeStopClause(path,visited);
 return out;
}
} // namespace ramen
