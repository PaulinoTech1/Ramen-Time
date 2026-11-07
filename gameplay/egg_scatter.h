#pragma once
#include <algorithm>
#include <cmath>
namespace ramen {
inline constexpr int kDecorativeEggs=240;
struct DecorativeEgg { float x,y,z; };
inline DecorativeEgg scatterEgg(int index,float progress) {
 const unsigned i=static_cast<unsigned>(std::clamp(index,0,kDecorativeEggs-1));
 const float p=std::isfinite(progress)?std::clamp(progress,0.f,1.f):0.f;
 const float x=(static_cast<float>((i*73u+19u)%125u)-62.f)*.1f;
 const float z=-3.f+static_cast<float>((i*47u+11u)%76u)*.1f;
 return {x*p,.18f+2.f*(1.f-p)+3.f*p*(1.f-p),-2.f+(z+2.f)*p};
}
}
