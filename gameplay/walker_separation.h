#pragma once
#include <array>
#include <cmath>
namespace ramen {
// WALKER SEPARATION. While exploring, present players who walk onto
// the same spot stack into one body (0.1.53 hardware observation:
// walkers stack with no separation outside fights). This is the
// light fix Boss approved 2026-11-28: a bounded, deterministic soft
// push-apart so bodies do not fully overlap. It is not collision:
// players still pass through each other, gates, and props exactly as
// before; overlapping players drift apart at most
// kWalkerSeparationMaxStep per tick (half the 0.04 walk step), so
// walking into a teammate feels like a nudge, never a wall.
//
// Distance: kWalkerSeparationDistance = 0.36 world units. The gate
// spawn grids place adjacent columns 0.4 apart (DistrictWorld
// travel spawns) and the enter grid 1.2 apart; both are authored
// non-overlapping arrangements, so the separation distance stays
// below the tightest authored spacing and a spawn is never pushed.
//
// Only moving bodies are displaced. A walker whose position did
// not change during this tick's movement is an obstacle: it is
// never pushed, matching the tether's rule that idle players are
// never moved (gameplay/tether.h). A walking player who reaches a
// stacked teammate is nudged around them; two walking players
// split the push; two idle stacked players stay stacked until one
// of them moves, and then the mover separates. The hardware case
// (walkers stacking while walking) is all movers, so it separates
// in full.
//
// Determinism: one pass over present pairs in ascending slot order
// (i<j), displacements accumulated Jacobi-style from the positions
// at pass start and applied once, so the result depends only on
// the walker positions, the presence mask, and the mover mask,
// never on pair visitation side effects. Coincident walkers
// (distance ~0, no push direction from geometry) separate along
// an integer-derived direction of the slot pair, so a full stack
// of movers still spreads and the spread is the same on every
// run. No separation state is serialized: the push is a pure
// function of walkers + presence + movers, so save/load formats
// are unchanged.
//
// Scope: exploration only, by construction. DistrictWorld::step()
// returns early while !exploring (counter, opening walk) and
// Session routes every menu/modal frame (counter, chats, Miss
// Ramen ordering, winter, festival, builder, cooking) away from
// world.step() entirely, so menus never separate. Boss fights use
// the Arena, whose players are a different struct stepped by
// Arena::step(), so fight arenas never separate either.
inline constexpr float kWalkerSeparationDistance=0.36f;
inline constexpr float kWalkerSeparationMaxStep=0.02f; // per tick, half the 0.04 walk step (scooter.h)
// Push moving present walkers apart where they overlap another
// present walker. movers has one bit per walker whose position
// changed during this tick's movement. Returns true when any
// position changed. Absent slots neither push nor are pushed;
// present non-movers are obstacles and are never displaced.
template <typename Walker,std::size_t N>
inline bool separateWalkers(std::array<Walker,N>& walkers,unsigned presence,unsigned movers) {
 constexpr float kDist2=kWalkerSeparationDistance*kWalkerSeparationDistance;
 std::array<float,N> pushX{},pushZ{};
 bool any=false;
 for(unsigned i=0;i<N;i++) {
  if((presence&(1u<<i))==0) continue;
  for(unsigned j=i+1;j<N;j++) {
   if((presence&(1u<<j))==0) continue;
   const float dx=walkers[j].x-walkers[i].x,dz=walkers[j].z-walkers[i].z;
   const float dist2=dx*dx+dz*dz;
   if(dist2>=kDist2) continue;
   const bool iMoves=(movers&(1u<<i))!=0,jMoves=(movers&(1u<<j))!=0;
   if(!iMoves && !jMoves) continue; // two idle bodies: neither is displaced
   float ux=0.f,uz=0.f,step=0.f;
   if(dist2>1e-8f) {
    const float dist=std::sqrt(dist2);
    ux=dx/dist; uz=dz/dist;
    step=(kWalkerSeparationDistance-dist)*0.25f; // each moving side closes a quarter of the overlap: soft, never overshoots an isolated pair
   } else {
    // Coincident: geometry gives no direction, so derive one from
    // the slot pair alone (never zero: j>i makes the x term >= 1).
    const float gx=static_cast<float>(j-i),gz=static_cast<float>(static_cast<int>((i*3u+j)%5u)-2);
    const float len=std::sqrt(gx*gx+gz*gz);
    ux=gx/len; uz=gz/len;
    step=kWalkerSeparationDistance*0.25f;
   }
   // A lone mover against an idle obstacle takes the whole pair
   // step (double its quarter share), so the pair still closes
   // half the overlap per tick; the idle body does not move.
   const float iStep=iMoves?(jMoves?step:step*2.f):0.f,jStep=jMoves?(iMoves?step:step*2.f):0.f;
   pushX[i]-=ux*iStep; pushZ[i]-=uz*iStep;
   pushX[j]+=ux*jStep; pushZ[j]+=uz*jStep;
   any=true;
  }
 }
 if(!any) return false;
 for(unsigned i=0;i<N;i++) {
  if((presence&(1u<<i))==0 || (movers&(1u<<i))==0) continue;
  float px=pushX[i],pz=pushZ[i];
  const float len=std::sqrt(px*px+pz*pz);
  if(len>kWalkerSeparationMaxStep) { px*=kWalkerSeparationMaxStep/len; pz*=kWalkerSeparationMaxStep/len; }
  if(px==0.f && pz==0.f) continue;
  walkers[i].x+=px; walkers[i].z+=pz;
 }
 return true;
}
}
