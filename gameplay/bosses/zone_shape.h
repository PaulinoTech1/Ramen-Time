#pragma once
#include <array>
namespace ramen {
// Phase 2b: the renderer draws danger zones from the simulation's own
// fields, so the picture can never drift from the damage. Each boss exposes
// visibleZones(); the renderer draws exactly what it returns, and the
// arena-zone contract tests pin danger() inside the drawn zones.
//
// Overstating the danger is FAIR (the player avoids more ground than
// needed); understating it is UNFAIR (damage lands outside any warning).
// Helpers must overstate, never understate. A zone with safe=true is the
// complement: standing inside it AVOIDS the attack (Chimney flue, Rail
// corridors, Tonkotsu weak sector). Safe zones are drawn with a distinct
// SHAPE (square outline + cross, dashed bars, dashed wedge + cross),
// never hue alone; the danger wedge (Golden wing sweep) stays solid.
enum class ZoneKind { Circle, BarX, BarZ, Segment, Cone, Wedge };
struct ZoneShape {
 ZoneKind kind{ZoneKind::Circle};
 bool safe{}; // true: standing here avoids the attack
 float x{}, z{}; // Circle center; BarX line x / BarZ line z; segment start; cone/wedge apex
 float radius{}; // Circle radius; bar/segment half-width; cone range; wedge radius
 float x2{}, z2{}; // Segment end; cone/wedge unit direction
 float param{}; // Cone: cos^2 of the half-angle. Wedge: cos of the half-angle.
};
struct VisibleZones {
 std::array<ZoneShape, 12> shapes{};
 int count{};
 void add(ZoneShape s) { if(count<12) shapes[static_cast<std::size_t>(count++)]=s; }
};
} // namespace ramen
