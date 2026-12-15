// Shop interior visit (playtest fix batch, 2026-12-12): the walkable
// inside of a ramen shop. Boss complaint, verbatim: "the bosses are
// still just entry points into the boss fight instead of going to a
// ramen shop ordering ramen" and "Ms. Ramen doesn't feel like a ramen
// shop. You should be able to enter inside".
//
// One transient visit state serves both entries: a boss shop (first
// Confirm at the street trigger steps inside; walking to the counter
// and ordering the signature bowl from the menu cursor starts the
// fight; walking out the south door leaves without fighting) and
// Miss Ramen (Confirm at the diner after the exterior sequence steps
// inside; June stands behind the counter; the 3-bowl menu and the
// optional tour live at the counter; walking out leaves).
//
// The room is the boss arena's own shop geometry (bossShopInterior:
// counter, menu board, noren, stools, steam pots, shelf, lanterns,
// tables, ticket machine, shopkeeper behind the counter), so the
// shop the player walks through before ordering is the shop the
// fight happens in. Interior coordinates are arena coordinates:
// x in [-6.8,6.8], z in [-4.2,5.0], counter along the north wall
// (z=-4.6), door on the south wall (z=5). Street walker positions
// are never touched while inside, so leaving restores the street
// exactly and a save made mid-visit loads on the street: the visit
// is transient, never serialized, no save-format change. The
// profile bench never enters a shop, so HOST_BENCH_CHECKSUM cannot
// move. Companions walk in formation behind the lead human and
// never confirm, order, or leave on their own (PR #27 guard).
#pragma once
#include "boss_shops.h"
#include "walk_cycle.h"
#include "scooter.h" // kWalkSpeedPerTick: interior walking is street walking
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
namespace ramen {
enum class ShopVisitKind : int { None=0, MissRamen, BossShop };
inline constexpr float kShopVisitHalfWidth=6.8f;
inline constexpr float kShopVisitZMin=-4.2f; // kitchen barrier line behind the counter ends
inline constexpr float kShopVisitZMax=5.0f;  // south wall; the door zone exits before this
inline constexpr float kShopVisitDoorZ=4.72f; // walking south past this leaves the shop
inline constexpr float kShopVisitRadius=0.30f;
inline constexpr float kShopVisitCounterZ=-3.0f; // at the counter: z at or north of this...
inline constexpr float kShopVisitCounterHalfX=3.6f; // ...and within the counter's span
struct ShopInteriorVisit {
 bool active{};
 ShopVisitKind kind{ShopVisitKind::None};
 BossId boss{BossId::Count}; // BossShop only; Count for Miss Ramen
 bool discovered{}; // BossShop C2 gate, latched at entry (default a)
 int enteredBy{-1};
 int ticks{};
 int lookStep{}; // optional inspection cycle (Miss Ramen tour content), transient
 bool menuOpen{};
 int menuCursor{};
 int menuCount{};
 int menuPlayer{-1}; // who opened the menu; any human may still confirm
 std::array<WalkCycle,12> walkCycles{};
 std::array<float,12> x{},z{}; // interior positions, arena coordinates
 std::array<bool,12> confirmHeld{},navHeld{},dodgeHeld{};
 unsigned seenMask{}; // slots seen since entry (joiner release rule)
 std::string note; // last counter result line, shown under the prompt
 bool isBoss() const { return active && kind==ShopVisitKind::BossShop; }
 bool isMiss() const { return active && kind==ShopVisitKind::MissRamen; }
 // Party spawn just inside the south door, in formation rows facing
 // the counter. Present slots (humans plus companions) only; absent
 // slots park at the door so a mid-visit joiner starts inside too.
 void begin(ShopVisitKind k,BossId b,bool disc,int by,unsigned presentMask,int menuItems) {
  active=true; kind=k; boss=b; discovered=disc; enteredBy=by;
  ticks=0; lookStep=0; menuOpen=false; menuCursor=0; menuCount=std::max(1,menuItems);
  menuPlayer=-1; seenMask=0; note.clear();
  walkCycles={};
  confirmHeld.fill(true); navHeld.fill(true); dodgeHeld.fill(true); // entry press must release first
  int ord=0;
  for(unsigned i=0;i<12;i++) {
   if((presentMask&(1u<<i))==0) { x[i]=0.f; z[i]=4.2f; continue; }
   x[i]=-1.5f+1.0f*static_cast<float>(ord%4);
   z[i]=4.0f-0.9f*static_cast<float>(ord/4);
   ++ord;
  }
  // Spawn clear: no party member starts embedded in shop furniture
  // (differential props overlap some formation pads by layout).
  for(unsigned i=0;i<12;i++) if((presentMask&(1u<<i))!=0) clearSpawn(x[i],z[i]);
 }
 void end() { active=false; kind=ShopVisitKind::None; boss=BossId::Count; menuOpen=false; menuPlayer=-1; note.clear(); }
 bool nearCounter(unsigned i) const {
  return i<12 && std::abs(x[i])<=kShopVisitCounterHalfX && z[i]<=kShopVisitCounterZ;
 }
 bool atDoor(unsigned i) const { return i<12 && z[i]>=kShopVisitDoorZ; }
 // Colliders for this room: the boss shop's own prop colliders
 // (counter, tables, ticket machine, solid differential props) for
 // a boss visit; the same furniture minus the differential layout
 // for Miss Ramen, whose room carries no fight differential. A
 // kitchen barrier closes the strip behind the counter ends so the
 // shopkeeper's space stays the shopkeeper's.
 BossShopColliders colliders() const {
  BossShopColliders out{};
  auto add=[&](float cx,float cz,float hx,float hz,const char* what) {
   if(out.count<kBossShopColliderMax) out.props[static_cast<std::size_t>(out.count++)]={cx,cz,hx,hz,what,false};
  };
  if(kind==ShopVisitKind::BossShop && bossDef(boss)!=nullptr) {
   out=bossShopColliders(boss);
  } else {
   for(const auto& b:bossShopInterior(BossId::GoldenChicken)) {
    if(b.kind==ShopInteriorKind::Counter) add(b.x,b.z,b.hx,b.hz,"shop counter");
    else if(b.kind==ShopInteriorKind::Table) add(b.x,b.z,b.hx,b.hz,"shop table");
    else if(b.kind==ShopInteriorKind::TicketMachine) add(b.x,b.z,b.hx,b.hz,"ticket machine");
   }
  }
  add(0.f,-4.55f,kShopVisitHalfWidth,0.18f,"kitchen barrier");
  return out;
 }
 void clearSpawn(float& px,float& pz) const {
  const auto cols=colliders();
  for(int pass=0;pass<4;pass++) {
   bool moved=false;
   for(int i=0;i<cols.count;i++) {
    const auto& c=cols.props[static_cast<std::size_t>(i)];
    if(!insideShopProp(c,px,pz,kShopVisitRadius)) continue;
    // Nearest face exit that stays in bounds and clear of every
    // prop (the clearBossShopSpawn rule). Least-penetration alone
    // pushed south-row spawns into the 4.4 clamp and left them
    // embedded when RT-9 props (Census Hen booths, Titan vessels)
    // reached the door formation.
    const float cand[4][2]={
     {c.x-(c.hx+kShopVisitRadius+0.001f),pz},{c.x+(c.hx+kShopVisitRadius+0.001f),pz},
     {px,c.z-(c.hz+kShopVisitRadius+0.001f)},{px,c.z+(c.hz+kShopVisitRadius+0.001f)}};
    int best=-1; float bestDist=0.f;
    for(int k=0;k<4;k++) {
     const float cx=cand[k][0],cz=cand[k][1];
     if(cx<-kShopVisitHalfWidth || cx>kShopVisitHalfWidth || cz<kShopVisitZMin || cz>4.4f) continue;
     bool clear=true;
     for(int j=0;j<cols.count;j++)
      if(insideShopProp(cols.props[static_cast<std::size_t>(j)],cx,cz,kShopVisitRadius)) { clear=false; break; }
     if(!clear) continue;
     const float dist=std::abs(cx-px)+std::abs(cz-pz);
     if(best<0 || dist<bestDist-1e-6f || (dist<=bestDist+1e-6f && k>=2 && best<2)) {
      best=k; bestDist=dist;
     }
    }
    if(best>=0) { px=cand[best][0]; pz=cand[best][1]; }
    else {
     const float penX=(c.hx+kShopVisitRadius)-std::abs(px-c.x);
     const float penZ=(c.hz+kShopVisitRadius)-std::abs(pz-c.z);
     if(penX<penZ) px=c.x+(px<c.x?-1.f:1.f)*(c.hx+kShopVisitRadius+0.001f);
     else pz=c.z+(pz<c.z?-1.f:1.f)*(c.hz+kShopVisitRadius+0.001f);
    }
    moved=true;
   }
   px=std::clamp(px,-kShopVisitHalfWidth,kShopVisitHalfWidth);
   pz=std::clamp(pz,kShopVisitZMin,4.4f);
   if(!moved) break;
  }
 }
 // Push a mover out of solid furniture, least-penetration axis, so
 // pressing diagonally slides along the counter instead of wedging.
 // A mover who started inside a footprint may walk out freely.
 bool resolveCollision(float prevX,float prevZ,float& px,float& pz,unsigned slot) const {
  const auto cols=colliders();
  const float moveX=px-prevX,moveZ=pz-prevZ;
  const float mv=std::sqrt(moveX*moveX+moveZ*moveZ);
  bool pushed=false;
  for(int pass=0;pass<3;pass++) {
   bool moved=false;
   for(int i=0;i<cols.count;i++) {
    const auto& c=cols.props[static_cast<std::size_t>(i)];
    if(insideShopProp(c,prevX,prevZ,kShopVisitRadius)) continue;
    if(!insideShopProp(c,px,pz,kShopVisitRadius)) continue;
    const float penX=(c.hx+kShopVisitRadius)-std::abs(px-c.x);
    const float penZ=(c.hz+kShopVisitRadius)-std::abs(pz-c.z);
    float nx=0.f,nz=0.f;
    if(penX<penZ) { nx=px<c.x?-1.f:1.f; px=c.x+nx*(c.hx+kShopVisitRadius+0.001f); }
    else { nz=pz<c.z?-1.f:1.f; pz=c.z+nz*(c.hz+kShopVisitRadius+0.001f); }
    pushed=moved=true;
    // Slide assist (the resolveBossShopCollision rule): a head-on
    // press has no tangential component and would wedge forever
    // (a companion trailing straight into a valve pillar); nudge
    // along the prop edge toward the nearer end, when the nudge
    // destination is itself clear. Nearer-end, not lean: a
    // companion steering at a target behind the prop centre flips
    // its lean sign across the centre line and would oscillate.
    // The counter and kitchen barrier (half-extent over 2.5)
    // never slide.
    if(mv>1e-6f && std::max(c.hx,c.hz)<=2.5f) {
     const float tx=-nz,tz=nx;
     const float into=-(moveX*nx+moveZ*nz);
     const float tang=moveX*tx+moveZ*tz;
     if(into>0.f && std::abs(tang)<0.3f*mv) {
      const float side=nx!=0.f?(pz<c.z?-1.f:1.f)*nx
        :(px==c.x?((slot%2==0)?1.f:-1.f):-(px<c.x?-1.f:1.f)*nz);
      const float candX=px+0.05f*side*tx,candZ=pz+0.05f*side*tz;
      bool clear=true;
      for(int j=0;j<cols.count;j++) {
       const auto& o=cols.props[static_cast<std::size_t>(j)];
       if(insideShopProp(o,prevX,prevZ,kShopVisitRadius)) continue;
       if(insideShopProp(o,candX,candZ,kShopVisitRadius)) { clear=false; break; }
      }
      if(clear) { px=candX; pz=candZ; }
     }
    }
   }
   if(!moved) break;
  }
  px=std::clamp(px,-kShopVisitHalfWidth,kShopVisitHalfWidth);
  pz=std::clamp(pz,kShopVisitZMin,kShopVisitZMax);
  return pushed;
 }
};
// The room's drawn boxes. Boss visits draw that boss's shop (trim
// colour is the only per-boss difference in the shared geometry);
// Miss Ramen draws the same geometry with the diner's blue on the
// noren instead of a boss trim. The shopkeeper box is drawn as a
// figure by native (June at Miss Ramen, the chef at a boss shop; a
// generic unnamed figure while the boss is undiscovered, C2).
inline std::array<ShopInteriorBox,kBossShopInteriorCount> shopVisitInteriorBoxes(const ShopInteriorVisit& v) {
 if(v.kind==ShopVisitKind::BossShop && bossDef(v.boss)!=nullptr) {
  auto boxes=bossShopInterior(v.boss);
  // Living Worcester PR3: The Harding Kettle reads as an industrial
  // noodle house inside the shared geometry. Only non-colliding
  // dressing moves (counter/tables/ticket machine footprints and
  // the fight colliders are untouched): oversized stock vessels
  // behind the counter, a low pipe shelf, gauge panels where the
  // lanterns hang, steel-slat noren, heavy stools. Marco, the
  // counter, the menu board, seating, kitchen, and south exit
  // stay readable in their shared places.
  if(v.boss==BossId::KettleWarden) {
   for(auto& b:boxes) switch(b.kind) {
    case ShopInteriorKind::SteamPot:
     b.x*=1.9f; b.y=1.0f; b.z=-5.25f; b.hx=0.62f; b.hy=0.55f; b.hz=0.5f; break;
    case ShopInteriorKind::Shelf:
     b.y=2.05f; b.hy=0.09f; b.hz=0.3f; b.r=0.34f; b.g=0.36f; b.b=0.38f; break;
    case ShopInteriorKind::Lantern:
     b.y=1.85f; b.hx=0.3f; b.hy=0.3f; b.hz=0.08f; b.r=0.82f; b.g=0.80f; b.b=0.72f; break;
    case ShopInteriorKind::Noren:
     b.hx=0.42f; b.hy=0.85f; b.r=0.36f; b.g=0.38f; b.b=0.40f; break;
    case ShopInteriorKind::Stool:
     b.hx=0.34f; b.hz=0.34f; b.r=0.30f; b.g=0.28f; b.b=0.26f; break;
    default: break;
   }
  }
  // Living Worcester Phase D1 interior identity (Portland Street
  // and Worcester Common venues): non-colliding dressing varies by
  // venue family inside the shared geometry, so the room reads as
  // its establishment before any text. Counter, tables, ticket
  // machine footprints and fight colliders are untouched; chef,
  // menu, seating, kitchen, and south exit stay readable.
  switch(v.boss) {
   case BossId::CensusHen: // Ledger & Ladle: ticket-machine office, narrow noren, ledger shelf
    for(auto& b:boxes) switch(b.kind) {
     case ShopInteriorKind::Noren: b.hx=0.40f; b.r=0.30f; b.g=0.32f; b.b=0.38f; break;
     case ShopInteriorKind::Shelf: b.y=1.85f; b.hz=0.30f; break;
     case ShopInteriorKind::Lantern: b.hx=0.16f; b.hy=0.16f; b.hz=0.16f; b.r=0.92f; b.g=0.88f; b.b=0.76f; break;
     case ShopInteriorKind::Stool: b.hx=0.24f; b.hz=0.24f; break;
     default: break;
    }
   break;
   case BossId::Glassbeak: // The Conservatory: tall glass noren, seedling shelf, globe lanterns
    for(auto& b:boxes) switch(b.kind) {
     case ShopInteriorKind::Noren: b.hy=0.95f; b.r=0.62f; b.g=0.78f; b.b=0.72f; break;
     case ShopInteriorKind::Shelf: b.y=1.25f; b.hz=0.34f; b.r=0.36f; b.g=0.48f; b.b=0.32f; break;
     case ShopInteriorKind::SteamPot: b.hx=0.34f; b.hy=0.24f; b.hz=0.34f; break;
     case ShopInteriorKind::Lantern: b.hx=0.20f; b.hy=0.20f; b.hz=0.20f; b.r=0.94f; b.g=0.92f; b.b=0.80f; break;
     default: break;
    }
   break;
   case BossId::RailConductor: // Track Two: bolted stools, departure-board shelf, iron noren
    for(auto& b:boxes) switch(b.kind) {
     case ShopInteriorKind::Noren: b.hx=0.50f; b.r=0.28f; b.g=0.30f; b.b=0.36f; break;
     case ShopInteriorKind::Shelf: b.y=2.00f; b.hy=0.12f; b.r=0.20f; b.g=0.21f; b.b=0.24f; break;
     case ShopInteriorKind::Stool: b.y=0.36f; b.hy=0.36f; b.r=0.32f; b.g=0.34f; b.b=0.38f; break;
     case ShopInteriorKind::Lantern: b.hx=0.18f; b.hy=0.24f; b.hz=0.18f; break;
     default: break;
    }
   break;
   case BossId::ChalkComb: // The Proof Kitchen: chalkboard shelf, narrow stools, paper lanterns
    for(auto& b:boxes) switch(b.kind) {
     case ShopInteriorKind::Shelf: b.y=1.95f; b.hy=0.42f; b.r=0.22f; b.g=0.26f; b.b=0.24f; break;
     case ShopInteriorKind::Noren: b.hx=0.44f; b.r=0.88f; b.g=0.86f; b.b=0.78f; break;
     case ShopInteriorKind::Stool: b.hx=0.22f; b.hz=0.22f; break;
     case ShopInteriorKind::SteamPot: b.hx=0.36f; b.hz=0.36f; break;
     default: break;
    }
   break;
   case BossId::Bellringer: // The Bell Chamber: felt stools, rope shelf, small bell lanterns
    for(auto& b:boxes) switch(b.kind) {
     case ShopInteriorKind::Stool: b.hx=0.30f; b.hz=0.30f; b.r=0.44f; b.g=0.40f; b.b=0.36f; break;
     case ShopInteriorKind::Shelf: b.y=1.70f; b.hz=0.20f; break;
     case ShopInteriorKind::Lantern: b.hx=0.15f; b.hy=0.20f; b.hz=0.15f; b.r=0.78f; b.g=0.66f; b.b=0.40f; break;
     case ShopInteriorKind::Noren: b.hy=0.80f; b.r=0.52f; b.g=0.48f; b.b=0.42f; break;
     default: break;
    }
   break;
   case BossId::TruffleTyrant: // The Gilded Ladle: formal spacing, cloche shelf, globe lanterns
    for(auto& b:boxes) switch(b.kind) {
     case ShopInteriorKind::Shelf: b.y=1.80f; b.hz=0.26f; b.r=0.30f; b.g=0.26f; b.b=0.22f; break;
     case ShopInteriorKind::Noren: b.hx=0.60f; b.r=0.36f; b.g=0.30f; b.b=0.26f; break;
     case ShopInteriorKind::Stool: b.hx=0.32f; b.hz=0.32f; b.r=0.40f; b.g=0.32f; b.b=0.26f; break;
     case ShopInteriorKind::Lantern: b.hx=0.19f; b.hy=0.19f; b.hz=0.19f; b.r=0.96f; b.g=0.90f; b.b=0.74f; break;
     case ShopInteriorKind::SteamPot: b.hx=0.30f; b.hy=0.20f; b.hz=0.30f; break;
     default: break;
    }
   break;
   case BossId::LanternFowl: // The Lantern House: signed lanterns at the counter, warm noren
    for(auto& b:boxes) switch(b.kind) {
     case ShopInteriorKind::Lantern: b.y=1.95f; b.hx=0.26f; b.hy=0.34f; b.hz=0.26f; b.r=0.98f; b.g=0.82f; b.b=0.46f; break;
     case ShopInteriorKind::Noren: b.r=0.72f; b.g=0.52f; b.b=0.30f; break;
     case ShopInteriorKind::Shelf: b.y=1.45f; break;
     default: break;
    }
   break;
   // Living Worcester Phase D2 interior identity (citywide
   // remainder): same non-colliding dressing rule as D1.
   case BossId::TonkotsuTitan: // Vessel Nine: tank pots, clipboard shelf, clinical noren
    for(auto& b:boxes) switch(b.kind) {
     case ShopInteriorKind::SteamPot: b.x*=1.7f; b.y=0.95f; b.hx=0.55f; b.hy=0.50f; b.hz=0.55f; b.r=0.56f; b.g=0.60f; b.b=0.62f; break;
     case ShopInteriorKind::Shelf: b.y=1.90f; b.hz=0.24f; b.r=0.72f; b.g=0.70f; b.b=0.64f; break;
     case ShopInteriorKind::Noren: b.hx=0.42f; b.r=0.66f; b.g=0.72f; b.b=0.74f; break;
     case ShopInteriorKind::Lantern: b.hx=0.16f; b.hy=0.16f; b.hz=0.16f; b.r=0.92f; b.g=0.94f; b.b=0.90f; break;
     default: break;
    }
   break;
   case BossId::ChashuEmperor: // The Peanut: braising pots, imperial shelf, heavy stools
    for(auto& b:boxes) switch(b.kind) {
     case ShopInteriorKind::SteamPot: b.hx=0.50f; b.hy=0.40f; b.hz=0.50f; b.r=0.34f; b.g=0.28f; b.b=0.24f; break;
     case ShopInteriorKind::Shelf: b.y=1.75f; b.hz=0.30f; break;
     case ShopInteriorKind::Stool: b.hx=0.34f; b.hz=0.34f; break;
     case ShopInteriorKind::Noren: b.r=0.58f; b.g=0.34f; b.b=0.22f; break;
     default: break;
    }
   break;
   case BossId::ArchivistChick: // The Reading Room: stack shelf, catalogue noren, lamp globes
    for(auto& b:boxes) switch(b.kind) {
     case ShopInteriorKind::Shelf: b.y=1.95f; b.hy=0.55f; b.hz=0.36f; b.r=0.40f; b.g=0.32f; b.b=0.24f; break;
     case ShopInteriorKind::Noren: b.hx=0.46f; b.r=0.48f; b.g=0.44f; b.b=0.38f; break;
     case ShopInteriorKind::Lantern: b.hx=0.17f; b.hy=0.17f; b.hz=0.17f; b.r=0.94f; b.g=0.86f; b.b=0.66f; break;
     case ShopInteriorKind::Stool: b.hx=0.26f; b.hz=0.26f; break;
     default: break;
    }
   break;
   case BossId::LatticeBantam: // Dead City stand: bench pots, pegboard shelf, steel noren
    for(auto& b:boxes) switch(b.kind) {
     case ShopInteriorKind::SteamPot: b.hx=0.46f; b.hy=0.34f; b.hz=0.46f; b.r=0.44f; b.g=0.46f; b.b=0.48f; break;
     case ShopInteriorKind::Shelf: b.y=1.85f; b.hy=0.36f; b.r=0.46f; b.g=0.40f; b.b=0.32f; break;
     case ShopInteriorKind::Noren: b.hx=0.44f; b.r=0.38f; b.g=0.40f; b.b=0.42f; break;
     case ShopInteriorKind::Stool: b.hx=0.30f; b.hz=0.30f; b.r=0.36f; b.g=0.34f; b.b=0.32f; break;
     default: break;
    }
   break;
   case BossId::ChimneyRooster: // Vernon Hill Wok-Hei: flue pots, soot shelf, warm stools
    for(auto& b:boxes) switch(b.kind) {
     case ShopInteriorKind::SteamPot: b.y=0.92f; b.hx=0.48f; b.hy=0.38f; b.hz=0.48f; b.r=0.30f; b.g=0.26f; b.b=0.24f; break;
     case ShopInteriorKind::Shelf: b.y=2.00f; b.r=0.34f; b.g=0.28f; b.b=0.24f; break;
     case ShopInteriorKind::Noren: b.r=0.52f; b.g=0.36f; b.b=0.26f; break;
     case ShopInteriorKind::Lantern: b.r=0.98f; b.g=0.76f; b.b=0.42f; break;
     default: break;
    }
   break;
   case BossId::BrineMatriarch: // Regatta Point: dock pots, pennant shelf, salt stools
    for(auto& b:boxes) switch(b.kind) {
     case ShopInteriorKind::SteamPot: b.hx=0.44f; b.hz=0.44f; b.r=0.58f; b.g=0.62f; b.b=0.64f; break;
     case ShopInteriorKind::Shelf: b.y=1.70f; b.hz=0.28f; b.r=0.44f; b.g=0.50f; b.b=0.54f; break;
     case ShopInteriorKind::Noren: b.r=0.40f; b.g=0.56f; b.b=0.62f; break;
     case ShopInteriorKind::Stool: b.hx=0.28f; b.hz=0.28f; b.r=0.52f; b.g=0.44f; b.b=0.34f; break;
     default: break;
    }
   break;
   case BossId::OrchardHen: // The Orchard Shed: crate shelf, orchard-sign noren, light stools
    for(auto& b:boxes) switch(b.kind) {
     case ShopInteriorKind::Shelf: b.y=1.40f; b.hz=0.38f; b.r=0.56f; b.g=0.44f; b.b=0.30f; break;
     case ShopInteriorKind::Noren: b.hx=0.52f; b.r=0.62f; b.g=0.54f; b.b=0.38f; break;
     case ShopInteriorKind::SteamPot: b.hx=0.36f; b.hz=0.36f; break;
     case ShopInteriorKind::Stool: b.hx=0.24f; b.hz=0.24f; break;
     default: break;
    }
   break;
   case BossId::BlizzardBroody: // The Footbridge: frost noren, mitten shelf, radiator lanterns
    for(auto& b:boxes) switch(b.kind) {
     case ShopInteriorKind::Noren: b.hy=0.88f; b.r=0.74f; b.g=0.82f; b.b=0.86f; break;
     case ShopInteriorKind::Shelf: b.y=1.60f; b.hz=0.30f; break;
     case ShopInteriorKind::Lantern: b.r=0.98f; b.g=0.84f; b.b=0.52f; break;
     case ShopInteriorKind::Stool: b.hx=0.28f; b.hz=0.28f; break;
     default: break;
    }
   break;
   case BossId::BrothBroker: // Shrewsbury Exchange: ticker shelf, exchange noren, pit stools
    for(auto& b:boxes) switch(b.kind) {
     case ShopInteriorKind::Shelf: b.y=2.02f; b.hy=0.14f; b.r=0.24f; b.g=0.24f; b.b=0.22f; break;
     case ShopInteriorKind::Noren: b.hx=0.48f; b.r=0.44f; b.g=0.38f; b.b=0.28f; break;
     case ShopInteriorKind::Stool: b.hx=0.26f; b.hz=0.26f; break;
     case ShopInteriorKind::SteamPot: b.hx=0.40f; b.hz=0.40f; break;
     default: break;
    }
   break;
   default: break;
  }
  // Living Worcester remaining-items: distinct readable
  // arrangement, not only dressing. Non-colliding furniture moves
  // to a per-venue layout (stool spacing and row depth, lantern
  // span and height, noren spread, menu and shelf offset), so the
  // room layout itself differs by establishment while the counter,
  // tables, ticket machine, and shopkeeper footprints (the
  // colliders and the fight geometry) stay exactly shared. Stools
  // stay in front of the counter, the south exit lane stays clear,
  // and identity reads by shape and position, never colour alone.
  struct Arrangement { float stoolSpread,stoolZ,lanternX,lanternY,norenSpread,menuX,shelfX; };
  static constexpr std::array<Arrangement,kBossCount> kArrangements{{
   {2.60f,-3.55f,3.90f,2.00f,2.40f,0.00f,0.00f}, // Kettle: heavy row close to the kettle counter
   {2.00f,-3.85f,3.20f,2.20f,1.80f,-0.60f,0.40f}, // Ledger: audited queue row
   {2.80f,-3.65f,4.10f,2.30f,2.60f,0.00f,-0.30f}, // Conservatory: wide garden row, high globes
   {1.90f,-3.70f,3.40f,2.15f,2.00f,0.50f,0.00f}, // Track Two: bolted commuter row
   {2.70f,-3.80f,3.80f,1.95f,2.30f,-0.40f,0.30f}, // Regatta: dock-rail row
   {2.20f,-3.90f,3.30f,2.25f,1.90f,0.00f,-0.50f}, // Proof Kitchen: seminar row
   {2.50f,-3.60f,3.60f,2.05f,2.10f,0.60f,0.20f}, // Dead City: bench row
   {2.30f,-3.75f,3.50f,2.10f,2.20f,-0.50f,-0.20f}, // Footbridge: kiosk row
   {2.90f,-3.85f,4.00f,1.90f,2.50f,0.30f,0.50f}, // Orchard Shed: awning row
   {2.40f,-3.50f,3.70f,2.00f,2.00f,0.00f,-0.40f}, // Vernon Hill: warm counter row
   {2.10f,-3.95f,3.10f,2.35f,1.70f,-0.30f,0.00f}, // Bell Chamber: quiet row, high bells
   {2.00f,-3.80f,3.25f,2.20f,1.85f,0.40f,-0.60f}, // Reading Room: catalogue row
   {2.65f,-3.65f,3.85f,2.12f,2.35f,-0.60f,0.60f}, // Exchange: trading-pit row
   {2.45f,-3.70f,3.55f,1.92f,2.15f,0.20f,-0.30f}, // Lantern House: low signed lanterns
   {2.40f,-3.70f,3.60f,2.10f,2.20f,0.00f,0.00f}, // Kuru Kuru: the shared home row, unchanged
   {2.75f,-3.60f,3.95f,2.02f,2.45f,0.50f,0.40f}, // Peanut: braising row
   {2.15f,-3.90f,3.35f,2.28f,1.95f,-0.50f,-0.50f}, // Vessel Nine: clinical row
   {2.85f,-3.95f,4.15f,2.32f,2.55f,0.00f,0.30f}, // Gilded Ladle: formal spaced row
   {1.80f,-3.70f,3.00f,2.40f,1.60f,0.00f,0.00f}, // Fifth Bowl: spare row, five rings carry it
  }};
  const Arrangement& a=kArrangements[static_cast<std::size_t>(v.boss)];
  int stool=0,noren=0;
  for(auto& b:boxes) switch(b.kind) {
   case ShopInteriorKind::Stool: {
    const float t=static_cast<float>(stool++)/3.f; // 0..1 across the row
    b.x=-a.stoolSpread+2.f*a.stoolSpread*t; b.z=a.stoolZ; break; }
   case ShopInteriorKind::Lantern:
    b.x=(b.x<0.f?-a.lanternX:a.lanternX); b.y=a.lanternY; break;
   case ShopInteriorKind::Noren: {
    const int n=noren++; b.x=(n==0?-a.norenSpread:(n==1?0.f:a.norenSpread)); break; }
   case ShopInteriorKind::MenuBoard: b.x=a.menuX; break;
   case ShopInteriorKind::Shelf: b.x=a.shelfX; break;
   default: break; // counter, tables, ticket machine, shopkeeper, steam pots: shared footprints
  }
  return boxes;
 }
 auto boxes=bossShopInterior(BossId::GoldenChicken);
 // Living Worcester PR4: Miss Ramen reads as a lunch car, not a
 // boss arena, inside the shared geometry. Colliding footprints
 // (counter, tables, ticket machine) keep their x/z so colliders
 // match the drawing; tables become booth benches by shape,
 // stools narrow, steam pots shrink to a compact kitchen, the
 // shelf drops to a pass, lanterns become period globes, noren
 // takes the diner blue. June, menu, seating, kitchen, and the
 // south exit stay readable; spawn and exit lanes are untouched.
 for(auto& b:boxes) switch(b.kind) {
  case ShopInteriorKind::Noren: b.r=0.16f; b.g=0.32f; b.b=0.62f; b.hx=0.55f; break;
  case ShopInteriorKind::Table: b.y=0.55f; b.hy=0.55f; b.r=0.16f; b.g=0.35f; b.b=0.55f; break;
  case ShopInteriorKind::Stool: b.hx=0.22f; b.hz=0.22f; b.r=0.68f; b.g=0.20f; b.b=0.14f; break;
  case ShopInteriorKind::SteamPot: b.hx=0.3f; b.hy=0.22f; b.hz=0.3f; break;
  case ShopInteriorKind::Shelf: b.y=1.35f; b.hz=0.18f; break;
  case ShopInteriorKind::Lantern: b.hx=0.18f; b.hy=0.18f; b.hz=0.18f; b.r=0.95f; b.g=0.90f; b.b=0.78f; break;
  default: break;
 }
 // Lunch-car arrangement: a narrow stool row close to the counter,
 // low period globes, tight noren. Colliding footprints unchanged.
 { int stool=0,noren=0;
   for(auto& b:boxes) switch(b.kind) {
    case ShopInteriorKind::Stool: {
     const float t=static_cast<float>(stool++)/3.f;
     b.x=-2.0f+4.0f*t; b.z=-3.55f; break; }
    case ShopInteriorKind::Lantern: b.x=(b.x<0.f?-3.0f:3.0f); b.y=1.95f; break;
    case ShopInteriorKind::Noren: {
     const int n=noren++; b.x=(n==0?-1.8f:(n==1?0.f:1.8f)); break; }
    case ShopInteriorKind::MenuBoard: b.x=-0.4f; break;
    default: break;
   } }
 return boxes;
}
} // namespace ramen
