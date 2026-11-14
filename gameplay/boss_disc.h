#pragma once
#include <array>
namespace ramen {
// Feel Alive A20: boss-spot floor discs must differ by shape, never hue
// alone (the owner has red-green color-vision limitations). A
// challengeable spot is one filled plate, exactly as before. A beaten
// spot is a hollow frame of four bars with the same 1.2x1.2 outer
// footprint and a hollow 0.8x0.8 centre, so the distinction survives
// without color. The draw site keeps the red/green colors as redundant
// coding. Allocation-free: the draw loop runs once per spot per frame.
struct BossDiscBox { float dx{},dz{},hx{},hz{}; }; // offset from the spot centre, half extents
struct BossDiscBoxes { std::array<BossDiscBox,4> boxes{}; int count{}; };
inline BossDiscBoxes bossDiscBoxes(bool beaten) {
 if(!beaten) return {{{{0.f,0.f,.6f,.6f}}},1};
 // Hollow frame: the top/bottom bars span the full width; the side
 // bars fill the gap between them. No bar covers the centre.
 return {{{{0.f,-.5f,.6f,.1f},{0.f,.5f,.6f,.1f},{-.5f,0.f,.1f,.4f},{.5f,0.f,.1f,.4f}}},4};
}
}
