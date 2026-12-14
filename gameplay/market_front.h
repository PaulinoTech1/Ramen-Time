#pragma once
#include "opening.h"
namespace ramen {
// The Market front after a Golden Chicken loss (Boss play-test 2026-12-13:
// "the front of the Worcester Public Market is beautiful and should be a part
// of the game; it should be where you are placed after losing to the chicken,
// with Chef Geno telling you the established dialogue").
//
// The opening's exterior (160 Green Street, the lit center doorway) was only
// seen once, on a new game. A defeat now places the party there: Chef Geno
// stands beside the doors and his lesson plays over the facade, then the
// party walks in through the lit doorway, which hands off to the Market hall
// exactly as the old direct placement did.
//
// The walk reuses the opening's exterior stage verbatim (MarketOpening in
// OutsideMarket with the arrival story already read): same bounds, same
// doorway, same walk cycles, same crew formation. Crossing the doorway flips
// that stage to InsideMarket; this scene reads the flip as "entered" and
// ends. Transient: no save record. A reload mid-scene resumes in the hall,
// which is where the party was placed before this scene existed.
inline constexpr float kMarketFrontGenoX=2.25f,kMarketFrontGenoZ=-2.75f; // beside the doorway, in front of the facade
// Green Street's side exits (Boss play-test 2026-12-13: "the rest of the game should be accessible
// from this area"): walking off the west or east end of the front takes the street the Market's own
// side gates take, west to Portland Street and east to the Canal District, with the same boss locks.
inline constexpr float kMarketFrontExitX=6.3f,kMarketFrontArchZ=1.f;
struct MarketFront {
 bool active{};
 bool counterEnteredFromFront{};
 MarketOpening walk{};
 bool genoOutside{}; // Geno waits by the doors only for the defeat lesson; later visits find him inside
 void begin() {
  active=true;
  counterEnteredFromFront=false;
  genoOutside=true;
  walk=MarketOpening{};
  walk.stage=OpeningStage::OutsideMarket;
  walk.arrivalPage=kArrivalPages; // the arrival story belongs to the new game only
  walk.requireRelease();
 }
 // Stepping out through the hall's Green Street doors: the party stands just outside the lit
 // doorway, facing the street, with the door cooldown so nobody walks straight back in.
 void beginAtDoor() {
  begin();
  genoOutside=false;
  for(unsigned j=0;j<12;j++) walk.walkers[j]={-.9f+.6f*float(j%4),-2.3f+1.2f*float(j/4)};
  walk.doorCooldown=30;
 }
 // A return along Green Street arrives at the same end the party left.
 void beginFromStreet(int side) {
  begin();
  genoOutside=false;
  for(unsigned i=0;i<12;i++) {
   walk.walkers[i]={side*(kMarketFrontExitX-1.1f-.6f*float(i/4)),
                    kMarketFrontArchZ-.9f+.6f*float(i%4)};
  }
 }
 void end() { active=false; }
 // The side a present human is walking out of this tick (-1 west, 1 east), or 0; the slot in player.
 int exitSide(const std::array<Input,12>& in,unsigned presence,unsigned& player) const {
  if(!active) return 0;
  for(unsigned i=0;i<12;i++) {
   if((presence&(1u<<i))==0 || !in[i].connected || in[i].cancel) continue;
   const float x=walk.walkers[i].x,push=Arena::safe(in[i].x);
   if(x<=-kMarketFrontExitX && push<-.25f) { player=i; return -1; }
   if(x>=kMarketFrontExitX && push>.25f) { player=i; return 1; }
  }
  return 0;
 }
 // Advances one tick of walking. Returns true on the tick the party walks
 // through the doorway; the scene is then over.
 bool step(const std::array<Input,12>& in,unsigned presence) {
  if(!active) return false;
  // Confirm can also open the lit door, only from its approach.
  if(walk.doorCooldown==0) for(unsigned i=0;i<12;i++) {
   const auto& p=walk.walkers[i];
   if((presence&(1u<<i)) && in[i].connected && !in[i].cancel && in[i].interact && !walk.confirmHeld[i]
      && std::abs(p.x)<1.2f && p.z<=-2.f) {
    end();
    return true;
   }
  }
  walk.stepWalking(in,presence);
  if(walk.stage==OpeningStage::OutsideMarket) return false;
  active=false;
  return true;
 }
};
inline constexpr char kMarketFrontHeading[]="WORCESTER PUBLIC MARKET | 160 Green Street";
inline constexpr char kMarketFrontWalkLine[]="Chef Geno waits by the doors. Walk through the lit center doorway, or press {Confirm} beside it, to return to Kuru Kuru Ramen.";
inline constexpr char kMarketFrontReturnLine[]="Green Street, out front of the Market. Walk through the lit center doorway, or press {Confirm} beside it, to go back inside Kuru Kuru Ramen.";
}
