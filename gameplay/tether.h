#pragma once
#include <array>
#include <cmath>
namespace ramen {
// PLAYER TETHER. While exploring, the present players stay within a
// limited radius of the group so nobody can run off alone and cross a
// gate while the party is far behind. The rule is a block/clamp, never
// a teleport: a player past the radius is pulled back onto the radius
// circle around the group anchor, and a player on the circle can still
// move toward the anchor or along the circle; only outward movement is
// blocked.
//
// Anchor: the centroid (mean x, mean z) of the players in the anchor
// mask the caller passes. DistrictWorld passes its participation
// mask (players who have given input in the current area, plus the
// mover): a present-but-never-driven slot does not anchor, because
// idle slots anchoring at the arrival formation stalled the driven
// player short of the cross-street gate discs and made the first
// quest unreachable (traversability fix 2026-12-05). A participant
// who stops giving input decays out of the anchor set after 10 s
// and a disconnected participant leaves it at once, so a
// drive-once-then-idle slot cannot re-create the stall; travel
// re-places the whole party, so nobody is left behind in place.
// Idle players are never moved by the tether (only the player who
// just moved is clamped).
//
// Radius: kPlayerTetherRadius = 8.0 world units is the base value, used
// for parties of 4 or fewer. The walkable area is x in [-7,7], z in
// [-9.28,9.28] (14 by 18.56 units), so 8.0 is about 57% of the area
// width: the party can spread across most of an area and still reach
// a gate together. The tether still clamps a lone player (a lone
// player in a party of four stalls at x = 5.67 when the rest of the
// party stands at (-5,0), short of the far wall), but at this radius
// it no longer keeps a lone player out of a gate trigger disc: the
// stall point sits INSIDE the east gate disc, whose edge is x = 4.55
// (gate at x = 6, trigger radius 1.45), so a lone player who reaches
// the disc stands inside it. The crossing guard no longer lives in
// the clamp position: DistrictWorld::travel() refuses a player the
// tether is holding at the radius circle (tetherHeld, recorded by
// step() from the participation anchor), so reaching the disc is not
// crossing alone. Boss decisions 2026-12-07: update the tests to 8.0
// rather than revert the radius, then fix the guard to work at 8.0;
// the guard is pinned in the tether suite.
//
// Parties of 5-12 use tetherRadiusForCount: 10*(n-1)/n, which holds
// the lone-runner stall point at x = 5.0 for the canonical
// group-at-(-5) arrangement at every party size above four (8.0 at
// n=5, 8.33 at n=6, 8.75 at n=8, 9.17 at n=12), so the stall does
// not tighten as the party grows. A fixed 8.0 would tighten it to
// 3.73 at 12. The radius depends only on the present count, so joins
// and disconnects move it smoothly (8.0 at 4, 8.0 at 5, 9.17 at 12);
// the clamp is mover-only and continuous, so a count change never
// snaps a position. For a pair the lone runner still stalls at the
// wall: the widest a two-player spread can reach is 7.0, inside the
// 8.0 radius. Derivation and sim evidence: docs/seamless-merge.md,
// decision M-TETHER (amended 2026-12-07 for the 8.0 radius).
//
// Scope: exploration only. DistrictWorld::step() returns early while
// !exploring (counter, opening walk), so the tether never runs there.
// Boss fights use the Arena, whose players are a different struct
// stepped by Arena::step(), never by DistrictWorld::step(), so the
// tether cannot touch a fight. No tether state is serialized: the
// clamp is a pure function of the walkers and the presence mask, so
// save/load formats are unchanged.
inline constexpr float kPlayerTetherRadius=8.0f;
// Effective tether radius for a party of presentCount present players:
// the 8.0 base for 4 or fewer, then 10*(n-1)/n so larger co-op parties
// can spread across open districts comfortably without hitting invisible walls.
inline float tetherRadiusForCount(unsigned presentCount) {
 if(presentCount<=4) return kPlayerTetherRadius;
 return 10.0f*static_cast<float>(presentCount-1)/static_cast<float>(presentCount);
}
// Centroid of the present players. Returns false (and leaves cx/cz
// untouched) when no presence bit is set.
template <typename Walker,std::size_t N>
inline bool tetherCentroid(const std::array<Walker,N>& walkers,unsigned presence,float& cx,float& cz) {
 float sx=0.f,sz=0.f; unsigned n=0;
 for(unsigned i=0;i<N;i++) if((presence&(1u<<i))!=0) { sx+=walkers[i].x; sz+=walkers[i].z; ++n; }
 if(n==0) return false;
 cx=sx/static_cast<float>(n); cz=sz/static_cast<float>(n); return true;
}
// Distance of one present player from the group centroid, or -1 when the
// player is absent or no presence bit is set.
template <typename Walker,std::size_t N>
inline float tetherDistance(const std::array<Walker,N>& walkers,unsigned presence,unsigned player) {
 if(player>=N || (presence&(1u<<player))==0) return -1.f;
 float cx=0.f,cz=0.f;
 if(!tetherCentroid(walkers,presence,cx,cz)) return -1.f;
 const float dx=walkers[player].x-cx,dz=walkers[player].z-cz;
 return std::sqrt(dx*dx+dz*dz);
}
// Clamp one present player back onto the tether circle around the
// centroid when they are past the radius. Returns true when the
// position changed. The clamped point lies on the segment between the
// centroid and the player's position (radius over distance < 1), and
// both endpoints are inside the walk bounds, so the clamp can never
// push a walker out of bounds. No-op for absent players, for a lone
// present player (the centroid is their own position), and for players
// already inside the radius.
template <typename Walker,std::size_t N>
inline bool clampToTether(std::array<Walker,N>& walkers,unsigned presence,unsigned player) {
 if(player>=N || (presence&(1u<<player))==0) return false;
 float cx=0.f,cz=0.f;
 if(!tetherCentroid(walkers,presence,cx,cz)) return false;
 unsigned n=0;
 for(unsigned i=0;i<N;i++) if((presence&(1u<<i))!=0) ++n;
 const float radius=tetherRadiusForCount(n);
 auto& p=walkers[player];
 const float dx=p.x-cx,dz=p.z-cz,d2=dx*dx+dz*dz;
 if(!(d2>radius*radius) || !std::isfinite(d2)) return false;
 const float d=std::sqrt(d2);
 if(!(d>0.f) || !std::isfinite(d)) return false;
 p.x=cx+dx/d*radius; p.z=cz+dz/d*radius; return true;
}
}
