#pragma once
// Errand notes (playability fix, 2026-12-17).
//
// Four story quests send the party across the city after the counter
// brief: The Last Noodle (four noodle makers), The Stolen Broth (three
// leads), The Recipe of Someone Who Is Gone (four places on a napkin)
// and The Ramen That Never Arrived (a courier's trail). The brief named
// every stop once, in a modal, and nothing repeated it: away from the
// counter the player had to remember which makers keep which hours, or
// walk back to reread the brief.
//
// storyErrandLines repeats what the brief (or the last stop) already
// told the player, nothing more: how many are done and the stops still
// open, in the brief's own words. The courier's trail is found in
// order, so it names only the next stop, as the last one did. The
// owner's leads are quoted, since one of them has its own semicolon.
// It reads
// each quest's own marks accessors; no new state.
#include <string>
#include "noodle_samples.h"
#include "recipe_trail.h"
#include "stolen_broth_case.h"
#include "unclaimed_bowl.h"
namespace ramen {
inline void appendErrandLine(std::string& out,const std::string& line) {
 if(!out.empty()) out+='\n';
 out+=line;
}
inline std::string storyErrandLines(const QuestLog& log) {
 std::string out;
 if(noodleQuestLive(log)) {
  const int held=noodleSamplesHeld(log);
  std::string line=std::string("The Last Noodle: ")+std::to_string(held)+" of "+std::to_string(kNoodleSampleCount)+" samples.";
  if(held>=kNoodleSampleCount) line+=" Take them back to the counter.";
  else {
   line+=" Still to get: ";
   bool first=true;
   for(int k=0;k<kNoodleSampleCount;k++) {
    if(noodleSampleHeld(log,k)) continue;
    if(!first) line+="; ";
    line+=kNoodleSamples[static_cast<std::size_t>(k)].where; first=false;
   }
   line+='.';
  }
  appendErrandLine(out,line);
 }
 if(brothCaseLive(log)) {
  const int held=brothEvidenceCountHeld(log);
  std::string line=std::string("The Stolen Broth: ")+std::to_string(held)+" of "+std::to_string(kBrothEvidenceCount)+" leads followed.";
  if(held>=kBrothEvidenceCount) line+=" Bring what you found to the counter.";
  else {
   line+=" On the receipt: ";
   bool first=true;
   for(int e=0;e<kBrothEvidenceCount;e++) {
    if(brothEvidenceHeld(log,e)) continue;
    if(!first) line+=", ";
    line+='"'; line+=kBrothEvidence[static_cast<std::size_t>(e)].lead; line+='"'; first=false;
   }
   line+='.';
  }
  appendErrandLine(out,line);
 }
 if(recipeQuestLive(log)) {
  const int found=recipeTracesFound(log);
  std::string line=std::string("The Recipe of Someone Who Is Gone: ")+std::to_string(found)+" of "+std::to_string(kRecipeTraceCount)+" places found.";
  if(found>=kRecipeTraceCount) line+=" Go back to the counter.";
  else {
   line+=" On the napkin: ";
   bool first=true;
   for(int t=0;t<kRecipeTraceCount;t++) {
    if(recipeTraceFound(log,t)) continue;
    if(!first) line+="; ";
    line+=kRecipeTraces[static_cast<std::size_t>(t)].memory; first=false;
   }
   line+='.';
  }
  appendErrandLine(out,line);
 }
 if(bowlQuestLive(log)) {
  const int found=bowlSightingsFound(log);
  std::string line=std::string("The Ramen That Never Arrived: ")+std::to_string(found)+" of "+std::to_string(kBowlSightingCount)+" stops.";
  if(found>=kBowlSightingCount) line+=" The trail is done. Go back to the counter.";
  else { line+=" Next: "; line+=kBowlSightings[static_cast<std::size_t>(found)].lead; line+='.'; }
  appendErrandLine(out,line);
 }
 return out;
}
}
