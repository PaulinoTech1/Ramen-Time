#pragma once
#include <algorithm>
#include <cstdint>
namespace ramen {
struct ChickenFarewell { float white{},rise{},offset{}; bool scream{},gone{}; };
inline ChickenFarewell chickenFarewell(std::uint64_t ticks) {
 const float t=static_cast<float>(std::min<std::uint64_t>(ticks,600));
 return {std::clamp((t-45.f)/75.f,0.f,1.f),std::clamp((t-150.f)/60.f,0.f,1.f),std::max(0.f,t-210.f)*.03f,t>=120.f && t<150.f,t>=600.f};
}
}
