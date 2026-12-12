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
// Walkable deck: the land gap between the ponds at body radius
// (|x| < 1.3 - 0.32). The drawn deck (districtLook) is wider; the old
// 1.5 half-width left a dead-end stub past each shore, water on three
// sides, that pinned a player holding the stick across the pond and,
// counted as "in the water", let them step off onto the deep pond
// (human traversal sweep 2026-12-11).
inline constexpr WaterRect kFootbridgeRect{AreaId::ElmPark,0.f,1.8f,0.98f,0.55f,"Elm Park footbridge"};
inline bool insideWaterRect(const WaterRect& r,float x,float z,float radius) {
 return std::abs(x-r.x)<r.hx+radius && std::abs(z-r.z)<r.hz+radius;
}
inline bool resolveDeepWater(AreaId area,float prevX,float prevZ,float& x,float& z,float radius=0.32f,signed char* shoreSlide=nullptr,float stickX=0.f,float stickZ=0.f) {
 // District visual depth 4: a non-finite walker position passed
 // every rect test (NaN comparisons are false) and stayed NaN for
 // the session. Repair to the previous position, or the origin
 // when that is corrupt too; a corrupt radius reads as the default.
 if(!std::isfinite(radius) || radius<0.f) radius=0.32f;
 if(!std::isfinite(x)) x=std::isfinite(prevX)?prevX:0.f;
 if(!std::isfinite(z)) z=std::isfinite(prevZ)?prevZ:0.f;
 if(!std::isfinite(prevX)) prevX=x;
 if(!std::isfinite(prevZ)) prevZ=z;
 const float wantX=x-prevX,wantZ=z-prevZ;
 auto enterableRect=[&](const WaterRect& r,float px,float pz) {
  return !insideWaterRect(r,px,pz,radius) ||
         (r.area==kFootbridgeRect.area && insideWaterRect(kFootbridgeRect,px,pz,0.f));
 };
 // Started in the water: free to leave (arrival formation, separation
 // push). Standing on the footbridge deck is not in the water: the deck
 // (|x| < 1.5) overlaps both pond rects, and counting it as "started
 // in" let a walker step off the deck's end straight onto the deep
 // pond and then roam it (human traversal sweep 2026-12-11: 1711 of
 // 60000 random ticks ended in the water before this fix).
 auto startedIn=[&](const WaterRect& r) {
  return insideWaterRect(r,prevX,prevZ,radius) &&
         !(r.area==kFootbridgeRect.area && insideWaterRect(kFootbridgeRect,prevX,prevZ,0.f));
 };
 bool blocked=false;
 const WaterRect* hit=nullptr;
 for(const auto& r:kDeepWaterRects) {
  if(r.area!=area) continue;
  if(startedIn(r)) continue; // started in the water: free to leave
  if(!enterableRect(r,x,prevZ)) { x=prevX; blocked=true; hit=&r; }
  if(!enterableRect(r,x,z)) { z=prevZ; blocked=true; hit=&r; }
 }
 // Shore slide (human traversal sweep 2026-12-11): the pond face is a
 // straight wall with no slide, so a player holding the stick at
 // anything across a pond (the Elm Park WooBox from the east arrival,
 // the east gate from the centre) stopped dead on the shore and crept
 // to a standstill where the stick pointed straight into the water.
 // Props already nudge a head-on push round their edge; the shore now
 // does the same. While the stick points mostly into the shore (its
 // along-shore share under 30%), the walker is carried along the
 // shore toward the side the stick leans, or the nearer end of the
 // pond when it points straight in. A stick held at a target across
 // the pond leans back toward the point opposite it as the walker
 // slides, and scooter momentum drifts with that lean, so the side
 // is kept in shoreSlide (DistrictWorld, transient) for as long as
 // the shore blocks: the way a person commits to going round one
 // side. A stick that steers along the shore (30% or more) is the
 // player choosing, and the side follows it. The nudge is dropped if
 // it would enter water, so the bridge and the ponds keep exactly the
 // rules above. Only a stick-driven move passes shoreSlide (with the
 // stick); separation push-outs and direct callers resolve without
 // the slide, exactly as before.
 const float want=std::sqrt(wantX*wantX+wantZ*wantZ);
 if(shoreSlide!=nullptr) {
  if(!blocked || hit==nullptr || want<=1e-6f) { *shoreSlide=0; return blocked; }
  // Facing a north/south shore when the resolved position lies within
  // the pond's x-span; otherwise an east/west shore. The resolved x,
  // not the previous one: at a corner the stick's lean carries x back
  // into the span while z is refused, and the face is the north/south
  // one the walker is now pressing.
  const bool alongX=std::abs(x-hit->x)<hit->hx+radius;
  // The stick, when given; a coasting scooter (no stick) leans by its
  // own displacement.
  const float sMag=std::sqrt(stickX*stickX+stickZ*stickZ);
  const float leanX=sMag>1e-3f?stickX:wantX,leanZ=sMag>1e-3f?stickZ:wantZ;
  const float leanMag=sMag>1e-3f?sMag:want;
  const float tang=alongX?leanX:leanZ;
  if(std::abs(tang)>=0.3f*leanMag) { *shoreSlide=tang>0.f?1:-1; return blocked; }
  const float fromCentre=alongX?prevX-hit->x:prevZ-hit->z;
  float side=std::abs(tang)>0.05f*leanMag?(tang>0.f?1.f:-1.f):(fromCentre<0.f?-1.f:1.f);
  if(*shoreSlide!=0) side=*shoreSlide>0?1.f:-1.f;
  // Carry at least step along the side; momentum already going that
  // way faster is kept, drift the other way is overruled.
  const float step=std::min(0.03f,0.5f*want);
  const float got=alongX?x-prevX:z-prevZ;
  const float along=side*got>=step?got:side*step;
  const float sx=alongX?prevX+along:x,sz=alongX?z:prevZ+along;
  bool ok=true;
  for(const auto& r:kDeepWaterRects) {
   if(r.area!=area || startedIn(r)) continue;
   if(!enterableRect(r,sx,sz)) { ok=false; break; }
  }
  if(ok) { x=sx; z=sz; *shoreSlide=side>0.f?1:-1; }
  else *shoreSlide=0; // the shore turns into water this way: choose afresh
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
