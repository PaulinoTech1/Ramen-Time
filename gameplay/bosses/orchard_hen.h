// The Orchard Hen (Green Hill Park, regional chicken 8, Fourteen Seals
// M6). A kodama's gardener: she keeps the records, tends the scallions,
// and does not forgive a harvest taken without asking. She is not a
// monster to be slain for a tree; she is a guardian, and the fight is
// about the scallions already taken, not about destroying trees. The
// felling curse is her grievance, not a kill objective. She answers
// before you speak (the kodama's echo), and she keeps the ledger.
// Combat identity: growth and harvest. The player reads the ground and
// stands where nothing is growing, not where the Hen says to stand.
//   ROOT CLAIM: the Hen claims the ground. Three root zones (circles,
//     radius 1.5) rise on the target's line: the target, 3 left, 3
//     right. At execute tick 45 the roots rise (15 damage, once). The
//     zones touch on the line (centers 3 apart, radius 1.5), so there is
//     no gap on the line; the counterplay is to step off the line. The
//     roots are a shape, not a color.
//   HARVEST CYCLE: the Hen marks a harvest zone (a circle) at the
//     target's position. The zone ripens during the execute, growing
//     from radius 1 to radius 2.5. At execute tick 45 the harvest
//     discharges (18 damage, once). Counterplay: step out as it grows;
//     the growth is the tell. The zone is a shape, not a color.
//   SEED EXCHANGE: the Hen sows three seeds (small circles, radius 1)
//     at LCG-chosen positions in the arena. At execute tick 45 the seeds
//     sprout (12 damage, once). Counterplay: avoid the three small
//     zones. The seeds are a shape, not a color.
// The boss is a deterministic timer state machine on the Golden Chicken
// pattern (Approach / Telegraph / Execute / Recovery / Defeated), with a
// fixed LCG seed so host tests can replay exact encounters. Timings come
// from the registry (gameplay/boss_registry.h): root_claim 60/90/45,
// harvest_cycle 75/90/45, seed_exchange 45/90/45. It exposes the same
// interface the Arena expects, so it runs inside
// gameplay/boss_encounter.h like the Blizzard Broody.
// Folklore: kodama are tree spirits of Japanese belief, recorded as tree
// gods as early as the 8th-century Kojiki; cutting down their tree was
// said to bring a curse, and sacred trees are still marked with rope
// today. Ramen Time's Orchard Hen is their gardener: she keeps the
// records, tends the scallions, and does not forgive a harvest taken
// without asking. The small white rattling kodama are not folklore; they
// are Hayao Miyazaki's 1997 design for Princess Mononoke, and they do
// not appear here. See
// ~/workspace/ramen-time-research/fourteen-seals-folklore.md (not in the
// repo).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "golden_chicken.h" // BossState, CombatantView
namespace ramen {
enum class OrchardAttack { RootClaim, HarvestCycle, SeedExchange };
struct OrchardHen {
 BossState state{BossState::Approach};
 OrchardAttack attack{OrchardAttack::RootClaim};
 float x{}, z{-2}, directionX{}, directionZ{1}, height{};
 int timer{60}, elapsed{}, target{};
 unsigned hitMask{};
 bool impact{};
 std::uint32_t seed{0x4f524348u}; // "ORCH"
 // Root Claim: three root zones (centers, radius 1.5) on the target's line.
 float rootX[3]{}, rootZ[3]{};
 // Harvest Cycle: a harvest zone (center, radius growing 1 -> 2.5).
 float harvestX{}, harvestZ{}, harvestRadius{1.f};
 // Seed Exchange: three seed zones (centers, radius 1) at LCG positions.
 float seedX[3]{}, seedZ[3]{};
 // Suction/vent hooks required by the encounter template; this boss has
 // neither mechanic, so both report inactive.
 float suctionX{}, suctionZ{};
 long attacksInitiated{}, attacksHit{}, damageDealt{};
 std::uint32_t random() { seed=seed*1664525u+1013904223u; return seed; }
 static float distance2(float x,float z,float bx,float bz) { float dx=x-bx,dz=z-bz; return dx*dx+dz*dz; }
 static constexpr float kMinX{-6.f}, kMaxX{6.f}, kMinZ{-4.f}, kMaxZ{4.5f};
 static constexpr float kRootRadius{1.5f}, kHarvestRadiusMax{2.5f}, kSeedRadius{1.f};
 static int telegraphTicks(OrchardAttack a) {
  switch(a) {
   case OrchardAttack::RootClaim: return 60;
   case OrchardAttack::HarvestCycle: return 75;
   case OrchardAttack::SeedExchange: return 45;
  }
  return 60;
 }
 static int executeTicks(OrchardAttack a) {
  switch(a) {
   case OrchardAttack::RootClaim: return 90;
   case OrchardAttack::HarvestCycle: return 90;
   case OrchardAttack::SeedExchange: return 90;
  }
  return 90;
 }
 static int recoveryTicks(OrchardAttack a) {
  switch(a) {
   case OrchardAttack::RootClaim: return 45;
   case OrchardAttack::HarvestCycle: return 45;
   case OrchardAttack::SeedExchange: return 45;
  }
  return 45;
 }
 bool ventPanelAt(float,float) { return false; }
 bool suctionActive() const { return false; }
 // Egg hooks (PIG-01): this boss takes no egg modifiers and
 // ignores egg hits; only the Chashu Emperor uses them.
 int eggDamageTaken(int d,bool) const { return d; }
 void onEggHit(bool) {}
 // Palate Trial (PIG-03): only the Truffle Tyrant presents trial plates.
 bool tryPlateHit(float,float,float) { return false; }
 void defeat() { state=BossState::Defeated; impact=false; }
 bool stuns() const { return false; }
 bool poisons() const { return false; }
 bool grabs() const { return false; }
 bool inRootZone(float px,float pz) const {
  for(int i=0;i<3;i++) if(distance2(px,pz,rootX[i],rootZ[i])<=kRootRadius*kRootRadius) return true;
  return false;
 }
 bool inHarvestZone(float px,float pz) const {
  return distance2(px,pz,harvestX,harvestZ)<=harvestRadius*harvestRadius;
 }
 bool inSeedZone(float px,float pz) const {
  for(int i=0;i<3;i++) if(distance2(px,pz,seedX[i],seedZ[i])<=kSeedRadius*kSeedRadius) return true;
  return false;
 }
 bool danger(float px,float pz) const {
  if(state!=BossState::Execute || !impact) return false;
  if(attack==OrchardAttack::RootClaim) return inRootZone(px,pz);
  if(attack==OrchardAttack::HarvestCycle) return inHarvestZone(px,pz);
  if(attack==OrchardAttack::SeedExchange) return inSeedZone(px,pz);
  return false;
 }
 // Phase 2b: the renderer draws exactly these zones, so the picture is the
 // damage. The harvest circle reads the CURRENT growing radius.
 VisibleZones visibleZones() const {
  VisibleZones out;
  if(state!=BossState::Telegraph && state!=BossState::Execute) return out;
  if(attack==OrchardAttack::RootClaim) for(int i=0;i<3;i++) out.add({ZoneKind::Circle,false,rootX[i],rootZ[i],kRootRadius});
  else if(attack==OrchardAttack::HarvestCycle) out.add({ZoneKind::Circle,false,harvestX,harvestZ,harvestRadius});
  else if(attack==OrchardAttack::SeedExchange) for(int i=0;i<3;i++) out.add({ZoneKind::Circle,false,seedX[i],seedZ[i],kSeedRadius});
  return out;
 }
 int damage() const {
  switch(attack) {
   case OrchardAttack::RootClaim: return 15;
   case OrchardAttack::HarvestCycle: return 18;
   case OrchardAttack::SeedExchange: return 12;
  }
  return 0;
 }
 void syncPhaseToHealth(int,int) {}
 void step(const std::array<CombatantView,12>& players);
};
inline OrchardAttack orchardSelectAttack(OrchardHen& w,const std::array<CombatantView,12>& players,int tgt,OrchardAttack last) {
 // Weighted, contextual selection; never the immediately previous attack.
 struct Choice { OrchardAttack attack; int weight; };
 Choice pool[3]; int n=0;
 auto add=[&](OrchardAttack a,int weight) { if(weight>0) pool[n++]={a,weight}; };
 float td=std::sqrt(OrchardHen::distance2(w.x,w.z,players[static_cast<std::size_t>(tgt)].x,players[static_cast<std::size_t>(tgt)].z));
 bool far=td>6.f;
 add(OrchardAttack::RootClaim,4);
 add(OrchardAttack::HarvestCycle,far?4:3);
 add(OrchardAttack::SeedExchange,far?4:3);
 int total=0; for(int i=0;i<n;i++) total+=pool[i].weight;
 if(total<=0) return OrchardAttack::RootClaim;
 unsigned roll=w.random()%static_cast<unsigned>(total);
 OrchardAttack chosen=pool[0].attack;
 for(int i=0;i<n;i++) { if(roll<static_cast<unsigned>(pool[i].weight)) { chosen=pool[i].attack; break; } roll-=static_cast<unsigned>(pool[i].weight); }
 if(chosen==last && n>1) {
  for(int i=0;i<n;i++) if(pool[i].attack==chosen) { chosen=pool[(i+1)%n].attack; break; }
 }
 return chosen;
}
inline void OrchardHen::step(const std::array<CombatantView,12>& players) {
 impact=false;
 // Boss depth 6: corrupt state fails closed. A timer at INT_MIN
 // overflowed on decrement and a huge timer pinned the boss in
 // Approach effectively forever; a corrupt attack executed as
 // the third attack; a NaN body never recovered (clamp passes NaN).
 timer=std::clamp(timer,0,100000); elapsed=std::clamp(elapsed,0,100000); target=std::clamp(target,0,11);
 if(static_cast<int>(attack)<0 || static_cast<int>(attack)>2) attack=OrchardAttack::RootClaim;
 if(!std::isfinite(x)) x=0; if(!std::isfinite(z)) z=-2; if(!std::isfinite(height)) height=0;
 if(!std::isfinite(directionX)) directionX=0; if(!std::isfinite(directionZ)) directionZ=1;
 x=std::clamp(x,kMinX,kMaxX); z=std::clamp(z,kMinZ,kMaxZ); height=std::clamp(height,0.f,10.f);
 if(state==BossState::Defeated) return;
 std::array<int,12> alive{}; int count=0;
 for(int i=0;i<12;i++) if(players[static_cast<std::size_t>(i)].active) alive[static_cast<std::size_t>(count++)]=i;
 if(count==0) return;
 if(state==BossState::Approach) {
  int nearest=alive[0];
  for(int i=1;i<count;i++) if(distance2(x,z,players[static_cast<std::size_t>(alive[static_cast<std::size_t>(i)])].x,players[static_cast<std::size_t>(alive[static_cast<std::size_t>(i)])].z)<distance2(x,z,players[static_cast<std::size_t>(nearest)].x,players[static_cast<std::size_t>(nearest)].z)) nearest=alive[static_cast<std::size_t>(i)];
  float dx=players[static_cast<std::size_t>(nearest)].x-x,dz=players[static_cast<std::size_t>(nearest)].z-z,d=std::sqrt(dx*dx+dz*dz);
  if(d>2.5f) { x=std::clamp(x+dx/d*.03f,kMinX,kMaxX); z=std::clamp(z+dz/d*.03f,kMinZ,kMaxZ); }
  if(--timer<=0) {
   int tgt=nearest;
   float best=1e9f;
   for(int k=0;k<count;k++) { int i=alive[static_cast<std::size_t>(k)]; float dd=distance2(x,z,players[static_cast<std::size_t>(i)].x,players[static_cast<std::size_t>(i)].z); if(dd<best) { best=dd; tgt=i; } }
   target=tgt;
   OrchardAttack last=attack;
   attack=orchardSelectAttack(*this,players,tgt,last);
   state=BossState::Telegraph; elapsed=0; hitMask=0; timer=telegraphTicks(attack);
   ++attacksInitiated;
   float pdx=players[static_cast<std::size_t>(tgt)].x-x,pdz=players[static_cast<std::size_t>(tgt)].z-z,pd=std::sqrt(pdx*pdx+pdz*pdz);
   directionX=pd>.001f?pdx/pd:0; directionZ=pd>.001f?pdz/pd:1;
   if(attack==OrchardAttack::RootClaim) {
    // Three root zones on the target's line: the target, 3 left, 3 right.
    const float tx=players[static_cast<std::size_t>(tgt)].x, tz=players[static_cast<std::size_t>(tgt)].z;
    rootX[0]=std::clamp(tx-directionZ*3.f,kMinX,kMaxX); rootZ[0]=std::clamp(tz+directionX*3.f,kMinZ,kMaxZ);
    rootX[1]=tx; rootZ[1]=tz;
    rootX[2]=std::clamp(tx+directionZ*3.f,kMinX,kMaxX); rootZ[2]=std::clamp(tz-directionX*3.f,kMinZ,kMaxZ);
   } else if(attack==OrchardAttack::HarvestCycle) {
    // A harvest zone at the target's position, ripening from radius 1.
    harvestX=players[static_cast<std::size_t>(tgt)].x; harvestZ=players[static_cast<std::size_t>(tgt)].z;
    harvestRadius=1.f;
   } else { // SeedExchange
    // Phase 3: seeds anchor on the target (one on them, two scattered
    // nearby) instead of uniformly random arena points (0 hits ever:
    // three r=1.0 circles almost never cover a player).
    const float tx=players[static_cast<std::size_t>(tgt)].x, tz=players[static_cast<std::size_t>(tgt)].z;
    seedX[0]=tx; seedZ[0]=tz;
    for(int i=1;i<3;i++) {
     seedX[i]=std::clamp(tx+static_cast<float>(random()%501u)/100.f-2.5f,kMinX,kMaxX);
     seedZ[i]=std::clamp(tz+static_cast<float>(random()%501u)/100.f-2.5f,kMinZ,kMaxZ);
    }
   }
  }
 } else if(state==BossState::Telegraph) {
  if(--timer<=0) {
   state=BossState::Execute; elapsed=0; timer=executeTicks(attack);
  }
 } else if(state==BossState::Execute) {
  ++elapsed;
  if(attack==OrchardAttack::HarvestCycle) {
   // The harvest zone ripens, growing from radius 1 to 2.5 over the
   // 90-tick execution.
   harvestRadius=1.f+1.5f*static_cast<float>(elapsed)/90.f;
  }
  // All three attacks discharge at execute tick 45 (one application).
  if(elapsed==45) { impact=true; hitMask=0; }
  else impact=false;
  if(elapsed>=46) impact=false;
  if(--timer<=0) { state=BossState::Recovery; timer=recoveryTicks(attack); impact=false; }
 } else { // Recovery
  if(--timer<=0) { state=BossState::Approach; timer=60; }
 }
}
} // namespace ramen
