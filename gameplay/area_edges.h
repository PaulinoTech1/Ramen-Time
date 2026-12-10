// Area-edge representation and water imposition (audit remainder,
// 2026-12-09). Included from inside namespace ramen in world.h,
// after kAreas: needs AreaId, kAreas, kWalkBoundX/Z, kGateMouthHalf.
//
// Edges: the walk bounds (x +/-7, z +/-9.28) used to be invisible
// stops with floor drawn beyond them. Every outdoor district now
// carries an in-world edge along each bound: storefronts on the
// shopping streets, a canal rail on the Canal, hedges on the Common
// and in Elm Park, fencing at Kelley/Norwich, a shore rail where
// the Lake meets its water. The only gaps are the gate mouths
// (|offset| < kGateMouthHalf at an existing gate), so a passage
// still reads as a passage and every other stop reads as the thing
// that stops you. Shape, height, and repetition carry the read,
// never colour alone. Technocopia interiors are skipped: their
// scene shells already wall the room. Data only; native draws the
// segments and posts, tests pin coverage, gaps, and box budget.
enum class AreaEdgeKind : int { Storefront=0, CanalRail, Hedge, Fence, ShoreRail };
struct AreaEdgeSegment { float x,z,hx,hz; AreaEdgeKind kind; };
inline constexpr int kAreaEdgeSegmentMax=12;
struct AreaEdgeSegments { std::array<AreaEdgeSegment,kAreaEdgeSegmentMax> segments{}; int count{}; };
inline AreaEdgeKind areaEdgeKind(AreaId area) {
 switch(area) {
  case AreaId::Market: case AreaId::PortlandStreet:
  case AreaId::SouthbridgeStreet: case AreaId::ShrewsburyStreet:
   return AreaEdgeKind::Storefront;
  case AreaId::Canal: return AreaEdgeKind::CanalRail;
  case AreaId::WorcesterCommon: case AreaId::ElmPark: return AreaEdgeKind::Hedge;
  case AreaId::QuinsigamondLake: return AreaEdgeKind::ShoreRail;
  default: return AreaEdgeKind::Fence; // Kelley Square, Norwich Street
 }
}
inline bool areaHasEdgeRepresentation(AreaId area) {
 // District visual depth 4: a corrupt area id indexed kAreas out of
 // bounds in areaEdgeSegments (segfault on base). Only the twelve
 // real districts carry edges; interiors keep their scene shells.
 const int id=static_cast<int>(area);
 return id>=0 && id<static_cast<int>(AreaId::Count) &&
        area!=AreaId::TechnocopiaLobby && area!=AreaId::TechnocopiaResearch;
}
// Edge palette (district visual depth 4): the colours native draws
// each kind with, derived here so they are pinned host-side. The
// hedge top sat within 0.04-0.05 luminance-plus-blue of the Common
// and Elm Park lawns it borders, and the fence within 0.03 of the
// Kelley Square ground: the edge read as lawn and pavement, not as
// the thing that stops you. Hedge body deepens and its top lightens
// past both lawns; the fence darkens past Kelley and Norwich.
// Storefront edges draw in the district facade colours (native), so
// their palette entry is unused zeroes.
struct AreaEdgePalette { float bodyR,bodyG,bodyB,topR,topG,topB; };
inline AreaEdgePalette areaEdgePalette(AreaEdgeKind kind) {
 switch(kind) {
  case AreaEdgeKind::Hedge: return {0.10f,0.26f,0.14f, 0.34f,0.56f,0.28f};
  case AreaEdgeKind::Fence: return {0.26f,0.20f,0.16f, 0.26f,0.20f,0.16f};
  case AreaEdgeKind::CanalRail:
  case AreaEdgeKind::ShoreRail: return {0.48f,0.54f,0.60f, 0.48f,0.54f,0.60f};
  case AreaEdgeKind::Storefront: break;
 }
 return {};
}
inline constexpr std::array<float,3> kPondRimColor{0.52f,0.50f,0.46f};
// Segments along the four bounds. Each bound is one run, split into
// two runs around the gate mouth when that side has a gate. Segment
// centres sit 0.18 outside the bound so the inner face is the bound
// itself: the representation never eats walkable floor.
inline AreaEdgeSegments areaEdgeSegments(AreaId area) {
 AreaEdgeSegments out{};
 if(!areaHasEdgeRepresentation(area)) return out;
 const auto& def=kAreas[static_cast<std::size_t>(area)];
 const AreaEdgeKind kind=areaEdgeKind(area);
 auto add=[&](float x,float z,float hx,float hz) {
  if(out.count<kAreaEdgeSegmentMax) out.segments[static_cast<std::size_t>(out.count++)]={x,z,hx,hz,kind};
 };
 const float t=0.18f; // half thickness; inner face on the bound
 // West/east bounds run along z; a gate there gaps |z| < mouth.
 auto sideX=[&](float boundX,bool gate) {
  const float cx=boundX+(boundX<0?-t:t);
  if(!gate) { add(cx,0.f,t,kWalkBoundZ); return; }
  const float run=(kWalkBoundZ-kGateMouthHalf)/2.f;
  add(cx,-(kGateMouthHalf+run),t,run);
  add(cx, (kGateMouthHalf+run),t,run);
 };
 // South/north bounds run along x; a gate there gaps |x| < mouth.
 auto sideZ=[&](float boundZ,bool gate) {
  const float cz=boundZ+(boundZ<0?-t:t);
  if(!gate) { add(0.f,cz,kWalkBoundX,t); return; }
  const float run=(kWalkBoundX-kGateMouthHalf)/2.f;
  add(-(kGateMouthHalf+run),cz,run,t);
  add( (kGateMouthHalf+run),cz,run,t);
 };
 sideX(-kWalkBoundX,def.west!=AreaId::Count);
 sideX( kWalkBoundX,def.east!=AreaId::Count);
 sideZ( kWalkBoundZ,def.south!=AreaId::Count);
 sideZ(-kWalkBoundZ,def.north!=AreaId::Count);
 return out;
}
// Native draw budget: one box per segment plus posts along rail and
// fence kinds (a post every ~2.9 units, ends included). Pinned by
// test so the edge pass stays inside the scene budget.
inline int areaEdgePostCount(const AreaEdgeSegment& s) {
 if(s.kind==AreaEdgeKind::Hedge || s.kind==AreaEdgeKind::Storefront) return 0;
 // District visual depth 4: a corrupt segment (NaN or huge extents)
 // cast NaN/inf to int, undefined behaviour. Non-finite reads as no
 // length; the count saturates far past any authored segment.
 const float hx=std::isfinite(s.hx)?std::abs(s.hx):0.f;
 const float hz=std::isfinite(s.hz)?std::abs(s.hz):0.f;
 const float length=std::min(2.f*std::max(hx,hz),290.f);
 return static_cast<int>(length/2.9f)+1;
}
inline int areaEdgeBoxCount(AreaId area) {
 const auto segs=areaEdgeSegments(area);
 int boxes=0;
 for(int i=0;i<segs.count;i++) {
  const auto& s=segs.segments[static_cast<std::size_t>(i)];
  boxes+=2; // storefront body+cap, hedge body+top, or top+mid rail
  boxes+=areaEdgePostCount(s);
 }
 return boxes;
}

// Water rule (stated for the PR): deep water blocks, shallows and
// bridges cross. Elm Park's twin ponds are deep: walkers may not
// enter them; the red footbridge between them and the paths around
// them stay crossable. Quinsigamond Lake's walk rectangle is the
// broth-testing shallows by design (lake scene contract: deep
// water starts south of the walk bounds at the shore rail), so the
// shallows stay crossable and no lake rect blocks. Resolution is
// movement-blocking and axis-separated like the arena shop props:
// a walker who starts inside a pond (arrival formation, separation
// push) may walk out and is never shoved.
struct WaterRect { AreaId area; float x,z,hx,hz; const char* what; };
inline constexpr std::array<WaterRect,2> kDeepWaterRects{{
 {AreaId::ElmPark,-3.2f,1.8f,1.9f,1.4f,"west Elm Park pond (deep)"},
 {AreaId::ElmPark, 3.2f,1.8f,1.9f,1.4f,"east Elm Park pond (deep)"},
}};
// The footbridge deck between the ponds: crossable even where its
// footprint overlaps a pond rect edge.
inline constexpr WaterRect kFootbridgeRect{AreaId::ElmPark,0.f,1.8f,1.5f,0.55f,"Elm Park footbridge"};
inline bool insideWaterRect(const WaterRect& r,float x,float z,float radius) {
 return std::abs(x-r.x)<r.hx+radius && std::abs(z-r.z)<r.hz+radius;
}
inline bool resolveDeepWater(AreaId area,float prevX,float prevZ,float& x,float& z,float radius=0.32f) {
 // District visual depth 4: a non-finite walker position passed
 // every rect test (NaN comparisons are false) and stayed NaN for
 // the session. Repair to the previous position, or the origin
 // when that is corrupt too; a corrupt radius reads as the default.
 if(!std::isfinite(radius) || radius<0.f) radius=0.32f;
 if(!std::isfinite(x)) x=std::isfinite(prevX)?prevX:0.f;
 if(!std::isfinite(z)) z=std::isfinite(prevZ)?prevZ:0.f;
 if(!std::isfinite(prevX)) prevX=x;
 if(!std::isfinite(prevZ)) prevZ=z;
 bool blocked=false;
 for(const auto& r:kDeepWaterRects) {
  if(r.area!=area) continue;
  if(insideWaterRect(r,prevX,prevZ,radius)) continue; // started in: free to leave
  auto enterable=[&](float px,float pz) {
   return !insideWaterRect(r,px,pz,radius) ||
          (r.area==kFootbridgeRect.area && insideWaterRect(kFootbridgeRect,px,pz,0.f));
  };
  if(!enterable(x,prevZ)) { x=prevX; blocked=true; }
  if(!enterable(x,z)) { z=prevZ; blocked=true; }
 }
 return blocked;
}
// Pond rim stones: the ponds read as edged water, not a flat mark.
// Perimeter segments around both ponds, gap where the footbridge
// lands. Native draws these; the count is pinned by test.
inline constexpr int kPondRimSegmentMax=12;
struct PondRimSegments { std::array<AreaEdgeSegment,kPondRimSegmentMax> segments{}; int count{}; };
inline PondRimSegments pondRimSegments() {
 PondRimSegments out{};
 auto add=[&](float x,float z,float hx,float hz) {
  if(out.count<kPondRimSegmentMax)
   out.segments[static_cast<std::size_t>(out.count++)]={x,z,hx,hz,AreaEdgeKind::ShoreRail};
 };
 for(const auto& r:kDeepWaterRects) {
  add(r.x,r.z-r.hz-0.12f,r.hx+0.12f,0.12f); // north rim
  add(r.x,r.z+r.hz+0.12f,r.hx+0.12f,0.12f); // south rim
  add(r.x+(r.x<0?-1.f:1.f)*(r.hx+0.12f),r.z,0.12f,r.hz); // outer rim
  // Inner rim split around the footbridge landing (|z-1.8| < 0.55).
  const float ix=r.x+(r.x<0?1.f:-1.f)*(r.hx+0.12f);
  const float run=(r.hz-0.55f)/2.f;
  add(ix,r.z-(0.55f+run),0.12f,run);
  add(ix,r.z+(0.55f+run),0.12f,run);
 }
 return out;
}
