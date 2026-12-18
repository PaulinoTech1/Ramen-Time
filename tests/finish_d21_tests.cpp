// D21 (HW-1b, 2026-12-17): the first New game after install arrived
// "inside the Market hall" and nobody could move, even after Continue.
//
// The stuck save (shots/hwtest-fresh-stuck.tar) holds RTWORLD with
// exploring=1 in the Market, beside RTOPEN stage OutsideMarket with the
// arrival story read. The renderer picks drawDistrict whenever
// world.exploring is set; Session::step keeps stepping the opening
// while !opening.fightReady(). So the hall is drawn, the stick moves
// the hidden opening walkers, and the drawn party never moves.
//
// How the pair arose (logcat): during the arrival, Developer options
// (portrait) opened over the landscape-locked GameActivity, which has
// no configChanges, so it was re-created with a saved instance state.
// GameActivity.onCreate then has fresh=false and sets
// continuePlacementPending, and applyCheckpointPlacement runs
// world.enter() while the opening is still outside. The D19 revision
// bump autosaved that state right away. The same placement runs on any
// Continue of a slot saved before the party takes the doorway.
//
// Fix: applyCheckpointPlacement places nothing before the opening fight
// (the opening resumes from RTOPEN), and clears exploring from a save
// this bug already wrote, with an autosave of the repair.
#include "gameplay/session.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace ramen;
using Inputs=std::array<Input,12>;
static int checks;
static void check(bool ok,const char* what){ ++checks; if(!ok){ std::fprintf(stderr,"finish_d21 check %d failed: %s\n",checks,what); std::exit(1);} }
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
// A new game at the Market front, the arrival story already read.
static std::unique_ptr<Session> arrivalRead() {
 auto s=std::make_unique<Session>();
 s->fortune.page=3;
 s->opening=MarketOpening::newGame();
 s->opening.arrivalPage=kArrivalPages;
 return s;
}
int main() {
 // 1. The Continue placement on a slot saved during the walk-in.
 {
  auto s=arrivalRead();
  check(!s->world.exploring && s->opening.stage==OpeningStage::OutsideMarket,"setup: walking in from Green Street, not exploring");
  s->applyCheckpointPlacement(1u);
  check(!(s->world.exploring && !s->opening.fightReady()),"Continue during the walk-in must not start exploring under the opening");
 }
 // 2. Whatever the placement does, the stick must move the party that is drawn.
 {
  auto s=arrivalRead();
  s->applyCheckpointPlacement(1u);
  const float ox=s->opening.walkers[0].x,oz=s->opening.walkers[0].z;
  const float wx=s->world.walkers[0].x,wz=s->world.walkers[0].z;
  for(int t=0;t<60;t++) { Inputs in=idle(); in[0].z=-1.f; s->step(in,1u); }
  const bool openingMoved=s->opening.walkers[0].x!=ox || s->opening.walkers[0].z!=oz;
  const bool worldMoved=s->world.walkers[0].x!=wx || s->world.walkers[0].z!=wz;
  // The renderer draws the district when world.exploring, else the opening.
  const bool drawnMoved=s->world.exploring?worldMoved:openingMoved;
  check(drawnMoved,"holding the stick moves the party the renderer draws");
 }
 // 3. The stuck save as written on the Pixel: exploring in the Market under the walk-in.
 {
  auto s=arrivalRead();
  s->world.enter(1u);
  const int before=s->progress.revision;
  s->applyCheckpointPlacement(1u);
  check(!s->world.exploring,"Continue repairs a save that is exploring under the walk-in");
  check(s->opening.stage==OpeningStage::OutsideMarket && !s->opening.arrivalActive(),"the walk-in resumes where it was, without replaying the arrival story");
  check(s->progress.revision!=before,"the repair is autosaved");
  const float oz=s->opening.walkers[0].z;
  for(int t=0;t<60;t++) { Inputs in=idle(); in[0].z=-1.f; s->step(in,1u); }
  check(s->opening.walkers[0].z<oz && !s->world.exploring,"after the repair the stick walks the drawn opening party");
 }
 // 4. The counter dialogue is resumed too, not placed.
 {
  auto s=std::make_unique<Session>();
  s->fortune.page=3;
  s->opening.stage=OpeningStage::Dialogue;
  const int before=s->progress.revision;
  s->applyCheckpointPlacement(1u);
  check(!s->world.exploring && s->opening.stage==OpeningStage::Dialogue && s->progress.revision==before,"Continue at the counter leaves the opening alone and writes nothing");
 }
 // 5. After the opening fight, Continue still places the party at the checkpoint and explores.
 {
  auto s=std::make_unique<Session>();
  s->fortune.page=3;
  s->opening=MarketOpening::afterOrder();
  s->progress.openingVictory=true; s->progress.result=RunResult::Victory; s->progress.victories=1;
  const int before=s->progress.revision;
  s->applyCheckpointPlacement(1u);
  check(s->world.exploring && s->world.area==AreaId::Market && s->progress.revision!=before,"a post-opening Continue still explores from the Market checkpoint");
 }
 std::printf("finish_d21: %d checks passed\n",checks);
 return 0;
}
