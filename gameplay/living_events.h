#pragma once
#include "world.h"
#include <string>
namespace ramen {
// AAA Wave 2 Slice 8: Deterministic Living Worcester micro-events across
// Portland Street, Shrewsbury Street, Elm Park, Worcester Common, and Quinsigamond Lake.
// Weather/time refinement (2026-12-09): every event is hour-appropriate.
// The banner must match the sky: no regatta sprint, dog walkers, busker,
// or noodle delivery in the deep night; each area has a night scene of
// its own instead. Daytime anchors are unchanged.
//
// District ambient pass 2 (2026-12-09): every district speaks on
// arrival. The five Wave 2 districts keep their authored lines; the
// other seven (Market hall, Canal, Kelley Square, Southbridge,
// Norwich, both Technocopia interiors) gain hour-banded lines, and
// every outdoor district answers rain with a rain line instead of
// describing dry weather. Interiors stay dry (the atmosphere.h
// contract: Market hall and Technocopia never show weather), so rain
// changes nothing indoors. Deterministic in (area, minute, raining);
// no save state, no mechanics.
struct LivingEventInfo {
 bool active{false};
 const char* title{""};
 const char* description{""};
 float r{0.96f}, g{0.78f}, b{0.28f};
};

inline LivingEventInfo evaluateLivingEvent(AreaId area, int minuteOfDay, bool raining) {
 const int wrapped = ((minuteOfDay % 1440) + 1440) % 1440;
 const int hour = wrapped / 60;
 const bool night = hour >= 22 || hour < 6;
 if (raining) {
  switch (area) {
   case AreaId::Canal:
    return {true, "Canal Rain Rings", "Rain stipples the canal while lock-keepers chalk the waterline under an awning.", 0.40f, 0.62f, 0.88f};
   case AreaId::KelleySquare:
    return {true, "Kelley Square Umbrellas", "Umbrellas bloom around the peanut islands as traffic hisses through the rain.", 0.55f, 0.66f, 0.92f};
   case AreaId::WorcesterCommon:
    return {true, "Common Puddle Mirrors", "Rain turns the Common paths to mirrors; Turtle Boy wears a borrowed umbrella.", 0.50f, 0.68f, 0.90f};
   case AreaId::PortlandStreet:
    return {true, "Portland Awning Queue", "Commuters crowd the station awning, trading rain for steam off their cups.", 0.45f, 0.66f, 0.90f};
   case AreaId::SouthbridgeStreet:
    return {true, "Southbridge Neon Rain", "Rain smears the diner neon down Southbridge Street, pink over the puddles.", 0.72f, 0.52f, 0.88f};
   case AreaId::NorwichStreet:
    return {true, "Norwich Gutter Broth", "Rain runs the Norwich gutters clear while shopkeepers sweep their thresholds.", 0.48f, 0.64f, 0.86f};
   case AreaId::QuinsigamondLake:
    return {true, "Lake Rain Curtain", "Rain curtains the regatta course; the shells stay racked and the lake keeps its own time.", 0.42f, 0.60f, 0.88f};
   case AreaId::ShrewsburyStreet:
    return {true, "Restaurant Row Rain Steam", "Rain hisses on the patio heaters while lanterns double in the wet pavement.", 0.80f, 0.58f, 0.42f};
   case AreaId::ElmPark:
    return {true, "Elm Park Rain Ducks", "The ducks approve of the rain. Everyone else hurries the gravel paths under umbrellas.", 0.46f, 0.70f, 0.62f};
   default:
    break; // interiors: dry lines below, rain or not
  }
 }
 switch (area) {
  case AreaId::Market:
   if (hour >= 7 && hour < 11) {
    return {true, "Market Hall Morning Rush", "The hall fills early: noodle pulls, ticket bells, and the first broth of the day.", 0.96f, 0.72f, 0.34f};
   }
   if (night) {
    return {true, "Market Hall Night Simmer", "The hall simmers low after dark, one counter light left burning for late bowls.", 0.88f, 0.62f, 0.40f};
   }
   return {true, "Market Hall Counter Hum", "Steam, chatter, and ticket bells roll down the long counter of the hall.", 0.94f, 0.76f, 0.38f};
  case AreaId::Canal:
   if (hour >= 6 && hour < 10) {
    return {true, "Canal Lock Morning", "Lock-keepers chalk the waterline while the first barges queue for the gates.", 0.44f, 0.76f, 0.82f};
   }
   if (night) {
    return {true, "Canal Night Water", "The canal goes black and quiet, lanterns doubled in still water.", 0.36f, 0.52f, 0.78f};
   }
   return {true, "Canal Towpath Traffic", "Cyclists and crate-runners share the towpath under the old mill bridges.", 0.48f, 0.80f, 0.74f};
  case AreaId::KelleySquare:
   if (hour >= 7 && hour < 10) {
    return {true, "Kelley Square Morning Merge", "Kelley Square performs its daily miracle: everyone merges, nobody stops.", 0.92f, 0.66f, 0.30f};
   }
   if (night) {
    return {true, "Kelley Square Night Loop", "Headlights loop the square slowly, the peanut islands lit like small stages.", 0.70f, 0.58f, 0.86f};
   }
   return {true, "Kelley Square Peanut Islands", "Pedestrians island-hop the square while a crossing guard conducts the traffic.", 0.90f, 0.72f, 0.36f};
  case AreaId::PortlandStreet:
   if (hour >= 7 && hour < 11) {
    return {true, "Commuter Rail Rush", "Union Station bells chime as commuters queue for hot shoyu cups.", 0.36f, 0.78f, 0.96f};
   }
   if (hour >= 11 && hour < 22) {
    return {true, "MBTA Track Busker", "A saxophonist echoes under the Union Station arches.", 0.88f, 0.72f, 0.34f};
   }
   return {true, "Union Station at Rest", "The last trains are in. Steam from a lone ramen cart fogs the quiet arches.", 0.42f, 0.52f, 0.78f};
  case AreaId::TechnocopiaLobby:
   if (night) {
    return {true, "Technocopia Lobby Night Shift", "The lobby runs on night-shift quiet: one printer, one kettle, endless project boards.", 0.62f, 0.78f, 0.92f};
   }
   return {true, "Technocopia Lobby Build Day", "Half-built robots and ramen steam share the lobby workbenches.", 0.58f, 0.84f, 0.88f};
  case AreaId::TechnocopiaResearch:
   if (night) {
    return {true, "Research Floor Night Logs", "Monitors glow on the research floor while the building ticks as it cools.", 0.52f, 0.70f, 0.94f};
   }
   return {true, "Research Floor Whiteboards", "Whiteboards argue in three colours while someone microwaves last night's noodles.", 0.64f, 0.86f, 0.90f};
  case AreaId::SouthbridgeStreet:
   if (hour >= 17 || hour < 6) {
    return {true, "Southbridge Neon Hour", "The diner neon takes over Southbridge Street and the lunch car fills again.", 0.94f, 0.54f, 0.66f};
   }
   return {true, "Southbridge Lunch Car Queue", "A queue forms at the lunch car before the doors even open.", 0.92f, 0.70f, 0.44f};
  case AreaId::NorwichStreet:
   if (hour >= 8 && hour < 12) {
    return {true, "Norwich Morning Deliveries", "Flour sacks and scallion crates stack up outside the Norwich Street shops.", 0.86f, 0.78f, 0.42f};
   }
   if (night) {
    return {true, "Norwich Street Night Windows", "Shop windows glow down Norwich Street, each one a small warm stage.", 0.78f, 0.64f, 0.52f};
   }
   return {true, "Norwich Street Errands", "Everyone on Norwich Street is carrying something delicious somewhere.", 0.88f, 0.80f, 0.46f};
  case AreaId::ShrewsburyStreet:
   if (hour >= 17 || hour < 6) {
    return {true, "Restaurant Row Lantern Walk", "Paper lanterns glow up and down Shrewsbury Street's patios.", 0.98f, 0.62f, 0.24f};
   }
   return {true, "Garlic & Tare Delivery", "Fresh crates of noodles and tare roll into Restaurant Row.", 0.94f, 0.80f, 0.32f};
  case AreaId::ElmPark:
   if (night) {
    return {true, "Elm Park Night Pond", "The pond holds the moon and the elms hold their breath.", 0.38f, 0.62f, 0.66f};
   }
   return {true, "Elm Park Bridge Breeze", "Ducks glide past the red footbridge while neighbors walk their dogs.", 0.42f, 0.88f, 0.56f};
  case AreaId::WorcesterCommon:
   if (night) {
    return {true, "Common Night Bells", "City Hall chimes mark the hour over an empty, lamplit Common.", 0.66f, 0.70f, 0.88f};
   }
   return {true, "Burnside Fountain Bell", "City Hall chimes drift across the Common plaza.", 0.92f, 0.86f, 0.46f};
  case AreaId::QuinsigamondLake:
   if (night) {
    return {true, "Lake Night Water", "The regatta course sleeps; only the boathouse light moves on the water.", 0.34f, 0.54f, 0.82f};
   }
   return {true, "Regatta Crew Sprint", "Rowing shells slice across Lake Quinsigamond toward the boathouse.", 0.32f, 0.82f, 0.94f};
  default:
   return {};
 }
}
// Dry form: existing callers and pins unchanged.
inline LivingEventInfo evaluateLivingEvent(AreaId area, int minuteOfDay) {
 return evaluateLivingEvent(area, minuteOfDay, false);
}
} // namespace ramen
