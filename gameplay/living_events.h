#pragma once
#include "world.h"
#include <string>
namespace ramen {
// AAA Wave 2 Slice 8: Deterministic Living Worcester micro-events across
// Portland Street, Shrewsbury Street, Elm Park, Worcester Common, and Quinsigamond Lake.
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
   return {true, "MBTA Track Busker", "A saxophonist echoes under the Union Station arches.", 0.88f, 0.72f, 0.34f};
  case AreaId::ShrewsburyStreet:
   if (hour >= 17 || hour < 6) {
    return {true, "Restaurant Row Lantern Walk", "Paper lanterns glow up and down Shrewsbury Street's patios.", 0.98f, 0.62f, 0.24f};
   }
   return {true, "Garlic & Tare Delivery", "Fresh crates of noodles and tare roll into Restaurant Row.", 0.94f, 0.80f, 0.32f};
  case AreaId::ElmPark:
   return {true, "Elm Park Bridge Breeze", "Ducks glide past the red footbridge while neighbors walk their dogs.", 0.42f, 0.88f, 0.56f};
  case AreaId::WorcesterCommon:
   return {true, "Burnside Fountain Bell", "City Hall chimes drift across the Common plaza.", 0.92f, 0.86f, 0.46f};
  case AreaId::QuinsigamondLake:
   return {true, "Regatta Crew Sprint", "Rowing shells slice across Lake Quinsigamond toward the boathouse.", 0.32f, 0.82f, 0.94f};
  default:
   return {};
 }
}
} // namespace ramen
