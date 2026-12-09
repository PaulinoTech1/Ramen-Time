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
struct LivingEventInfo {
 bool active{false};
 const char* title{""};
 const char* description{""};
 float r{0.96f}, g{0.78f}, b{0.28f};
};

inline LivingEventInfo evaluateLivingEvent(AreaId area, int minuteOfDay) {
 const int hour = (minuteOfDay / 60) % 24;
 switch (area) {
  case AreaId::PortlandStreet:
   if (hour >= 7 && hour < 11) {
    return {true, "Commuter Rail Rush", "Union Station bells chime as commuters queue for hot shoyu cups.", 0.36f, 0.78f, 0.96f};
   }
   if (hour >= 11 && hour < 22) {
    return {true, "MBTA Track Busker", "A saxophonist echoes under the Union Station arches.", 0.88f, 0.72f, 0.34f};
   }
   return {true, "Union Station at Rest", "The last trains are in. Steam from a lone ramen cart fogs the quiet arches.", 0.42f, 0.52f, 0.78f};
  case AreaId::ShrewsburyStreet:
   if (hour >= 17 || hour < 6) {
    return {true, "Restaurant Row Lantern Walk", "Paper lanterns glow up and down Shrewsbury Street's patios.", 0.98f, 0.62f, 0.24f};
   }
   return {true, "Garlic & Tare Delivery", "Fresh crates of noodles and tare roll into Restaurant Row.", 0.94f, 0.80f, 0.32f};
  case AreaId::ElmPark:
   if (hour >= 6 && hour < 20) {
    return {true, "Elm Park Bridge Breeze", "Ducks glide past the red footbridge while neighbors walk their dogs.", 0.42f, 0.88f, 0.56f};
   }
   return {true, "Elm Park Night Pond", "The ducks sleep along the bank. A heron stands still under the footbridge.", 0.36f, 0.58f, 0.72f};
  case AreaId::WorcesterCommon:
   if (hour >= 7 && hour < 22) {
    return {true, "Burnside Fountain Bell", "City Hall chimes drift across the Common plaza.", 0.92f, 0.86f, 0.46f};
   }
   return {true, "The Common at Night", "The fountain runs quiet under the lamps. Turtle Boy keeps the plaza.", 0.48f, 0.56f, 0.84f};
  case AreaId::QuinsigamondLake:
   if (hour >= 6 && hour < 20) {
    return {true, "Regatta Crew Sprint", "Rowing shells slice across Lake Quinsigamond toward the boathouse.", 0.32f, 0.82f, 0.94f};
   }
   return {true, "Still Water on the Lake", "The shells are racked for the night. Lantern light doubles on the water.", 0.30f, 0.48f, 0.78f};
  default:
   return {};
 }
}
} // namespace ramen
