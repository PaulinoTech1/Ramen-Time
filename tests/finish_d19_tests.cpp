// D19 (HW-1, 2026-12-17): the quest line lost the Rail Conductor after
// a second restore. L4 (Home mid fight, `am kill`, relaunch) came back
// naming "The Rail Conductor holds a seal at Union Station"; L6 (a
// force-stop while exploring, then Continue) read "A seal holder waits
// at Union Station" again. Seals and area were kept.
//
// The quest line names a seal holder once BossRecord.discovered is set
// (targetBossDiscovered), and the fight start sets it. RTBOSS carries
// it, and the Session save/restore round trip keeps it (section 1).
// The app has two stores, though:
//  - the slot (SharedPreferences): persistFight writes it on onPause
//    and when the progress revision moves (the autosave), and refuses
//    while canSaveNow() is false, so a fight never reaches it;
//  - the instance-state Bundle (onSaveInstanceState): written with no
//    save rule, restored after a background kill, dropped by a
//    force-stop.
// L4 restored from the Bundle (logcat: the process restarted "for
// next-top-activity GameActivity"), so it carried the mid-fight
// discovery. The Java restore takes the autosave watermark from the
// restored revision, and nothing in the 48 s of standing at the
// checkpoint moved the revision, so the slot kept its pre-fight RTBOSS.
// The force-stop then dropped the Bundle and Continue read the slot.
//
// Fix: the Continue placement moves the party to the checkpoint shop,
// so it bumps the autosave revision like every other district change
// (autosave_trigger_tests). The first frame after Continue then writes
// the restored state to the slot. No new save record, no codec change.
#include "gameplay/session.h"
#include "gameplay/qa_lab.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
using namespace ramen;
using Inputs=std::array<Input,12>;
static int checks;
static void check(bool ok,const char* what){ ++checks; if(!ok){ std::fprintf(stderr,"finish_d19 check %d failed: %s\n",checks,what); std::exit(1);} }
static bool has(const std::string& s,const char* needle) { return s.find(needle)!=std::string::npos; }
static bool namesConductor(const Session& s) { const std::string line=s.explorationGoal(); return has(line,"Rail Conductor holds a seal at"); }
static bool genericHolder(const Session& s) { const std::string line=s.explorationGoal(); return has(line,"A seal holder waits at") && !has(line,"Rail Conductor"); }
static void defeatSeal(Session& s,BossId id) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(id)];
 r.discovered=r.encountered=r.defeated=r.restaurantLiberated=r.rewardClaimed=true;
 r.bestPhase=1; r.victoryCount=1;
}
// Seals 3/14 after the opening victory, exploring: the next seal is
// the Rail Conductor at Union Station, still undiscovered.
static std::unique_ptr<Session> sealsThree() {
 auto s=std::make_unique<Session>();
 s->fortune.page=3;
 s->opening=MarketOpening::afterOrder();
 s->progress.openingVictory=true; s->progress.result=RunResult::Victory; s->progress.victories=1;
 defeatSeal(*s,BossId::KettleWarden); defeatSeal(*s,BossId::CensusHen); defeatSeal(*s,BossId::Glassbeak);
 s->world.enter(1u);
 // A seal's district was visited to win it (RTWORLD requires the
 // current area visited, and Continue places the party there).
 for(BossId id:{BossId::KettleWarden,BossId::CensusHen,BossId::Glassbeak}) { const auto a=static_cast<std::size_t>(bossMapArea(id)); s->world.visited|=1u<<a; if(s->world.visits[a]==0) s->world.visits[a]=1; }
 s->applyCheckpointPlacement(1u);
 return s;
}
// A store image: every record the app writes, round-tripped through
// its codec into a fresh Session (qa_lab), then RTBOSS once more
// through the Session as GameActivity does, so the gate guards refresh.
static std::unique_ptr<Session> image(const Session& src) {
 auto dst=std::make_unique<Session>();
 std::string detail; int passed=0,failed=0;
 qaCodecRoundTripSession(src,*dst,detail,passed,failed);
 if(!(has(detail,"world:ok;") && has(detail,"progress:ok;") && has(detail,"quests:ok;") && has(detail,"bossProgress:ok;"))) std::fprintf(stderr,"finish_d19 round trip: %s\n",detail.c_str());
 check(has(detail,"world:ok;") && has(detail,"progress:ok;") && has(detail,"quests:ok;") && has(detail,"bossProgress:ok;"),"the world, progress, quest and boss records round-trip");
 check(dst->restoreBossProgress(saveBossProgress(src.bossProgress)),"the boss record restores");
 check(saveBossProgress(dst->bossProgress)==saveBossProgress(src.bossProgress),"RTBOSS round-trips byte for byte");
 return dst;
}
// Continue from a store: restore, take the autosave watermark from the
// restored revision (GameActivity reads progressStatus right after the
// progress record), then place the party and clear the active pick.
struct Resumed { std::unique_ptr<Session> s; int watermark; };
static Resumed continueFrom(const Session& store) {
 Resumed r{image(store),0};
 r.watermark=r.s->progress.revision;
 r.s->applyCheckpointPlacement(1u);
 r.s->clearActiveQuest();
 return r;
}
// The app's frame autosave: AutosaveRetryPolicy.due (revision moved)
// and persistFight's save rule (canSaveNow).
static void autosaveFrame(const Resumed& live,std::unique_ptr<Session>& slot) {
 if(live.s->progress.revision!=live.watermark && live.s->canSaveNow()) slot=image(*live.s);
}
int main(){
 // 1. The plain path: meet the Rail Conductor, back out (a wipe),
 //    save, Continue, save, Continue. The Session round trip keeps
 //    the discovery on its own.
 {
  auto s=sealsThree();
  check(s->objectiveState().phase==Session::ObjectivePhase::NextSeal && s->objectiveState().seal==BossId::RailConductor,"seals 3/14: the next seal is the Rail Conductor");
  check(genericHolder(*s),"before the meeting the line keeps the holder generic");
  check(s->startRegionalFight(BossId::RailConductor,1u),"the Rail Conductor fight starts");
  check(s->bossProgress.bosses[static_cast<std::size_t>(BossId::RailConductor)].discovered,"meeting the Rail Conductor marks it discovered");
  // The wipe goes through the real tail (fight_end_travel_tests):
  // skip the entrance cinematic, hold the party at 0 HP, step.
  s->regionalCinematicDoneThisFight=true;
  Inputs idle{}; for(auto& i:idle) i.connected=true;
  for(int t=0;t<5 && s->regional.has_value();t++) { s->regional->arena().players[0].health=0; s->step(idle,1u); }
  check(!s->regional.has_value() && s->world.exploring,"the wipe backs the party out to exploration");
  check(namesConductor(*s),"after backing out the line names the Rail Conductor");
  auto slot=image(*s);
  auto first=continueFrom(*slot);
  check(namesConductor(*first.s),"first Continue: the line names the Rail Conductor");
  slot=image(*first.s);
  auto second=continueFrom(*slot);
  check(namesConductor(*second.s),"second Continue: the line still names the Rail Conductor");
 }
 // 2. The HW-1 path: L4 Home mid fight then `am kill`, L6 force-stop.
 {
  auto s=sealsThree();
  auto slot=image(*s); // the last checkpoint save before the fight
  check(s->startRegionalFight(BossId::RailConductor,1u),"the Rail Conductor fight starts");
  check(!s->canSaveNow(),"mid fight the slot save is refused (the checkpoint stands)");
  auto bundle=image(*s); // onSaveInstanceState keeps no save rule
  check(genericHolder(*continueFrom(*slot).s),"the slot still holds the pre-fight checkpoint");
  // L4: the background kill restores from the Bundle; Continue places
  // the party at the checkpoint shop.
  auto l4=continueFrom(*bundle);
  bundle.reset();
  check(!l4.s->regional.has_value() && l4.s->canSaveNow(),"Continue resumes exploring, where saving is allowed");
  check(namesConductor(*l4.s),"L4: the line names the Rail Conductor");
  const int l4Revision=l4.s->progress.revision;
  autosaveFrame(l4,slot);
  // L6: the force-stop drops the Bundle and skips onPause; Continue
  // reads the slot.
  auto l6=continueFrom(*slot);
  check(namesConductor(*l6.s),"L6: after the force-stop the line still names the Rail Conductor");
  check(sealCount(l6.s->bossProgress)==3,"L6: seals 3/14 kept");
  check(l4Revision!=l4.watermark,"the cause: Continue placement moves the autosave revision");
 }
 std::printf("finish_d19: %d checks passed\n",checks); return 0; }
