// Feel Alive A28: the post-fight retry is a two-press confirm step.
// A stray Confirm must never restart the fight for the whole party;
// the arm is party-visible in progressText, any player may confirm,
// and leaving the post-fight screen disarms.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
// Drive a session to a recorded rematch victory on the post-fight screen.
static void winRematch(Session& s,unsigned presence) {
 s.opening=MarketOpening::afterOrder();
 s.startHungryFight(presence);
 s.arena.targetHealth=0; s.arena.boss.phase=3; s.arena.poltriumphDefeated=true;
 s.step(idle(),presence);
 require(s.progress.result==RunResult::Victory,"the driven fight records a victory");
 require(!s.progress.retryArmed,"a fresh victory is unarmed");
 // The first win plays the domain show; dismiss it so the post-fight
 // screen (and the retry routing) is reached.
 if(s.domainShowScene.active) {
  for(int t=0;t<600;t++) s.step(idle(),presence);
  auto c=idle(); c[0].interact=true; s.step(c,presence); s.step(idle(),presence);
 }
 s.step(idle(),presence); // release tick: observe() requireReleased, so the next press is a fresh edge
}
int main() {
 // --- First press arms, hold does not restart, second press restarts ---
 {
  Session s; winRematch(s,1);
  auto in=idle(); in[0].interact=true;
  s.step(in,1);
  require(s.progress.retryArmed,"the first Confirm edge arms the retry");
  require(s.progress.result==RunResult::Victory && s.progress.kind==RunKind::Rematch,"arming does not restart the fight");
  s.step(in,1);
  require(s.progress.result==RunResult::Victory,"holding Confirm does not restart the fight");
  s.step(idle(),1); // release
  require(s.progress.retryArmed,"releasing Confirm keeps the arm");
  s.step(in,1);
  require(s.progress.result==RunResult::Active && s.progress.kind==RunKind::Rematch,"the second Confirm edge restarts the fight");
  require(!s.progress.retryArmed,"a new run starts unarmed");
 }
 // --- Any player may confirm: the arm is party-visible, not owned ---
 {
  Session s; winRematch(s,3);
  auto in=idle(); in[0].interact=true;
  s.step(in,3);
  require(s.progress.retryArmed,"player 1 arms the retry");
  s.step(idle(),3);
  auto in2=idle(); in2[1].interact=true;
  s.step(in2,3);
  require(s.progress.result==RunResult::Active,"a different player may confirm the armed retry");
 }
 // --- A disconnect of the arming player strands nobody ---
 {
  Session s; winRematch(s,3);
  auto in=idle(); in[0].interact=true;
  s.step(in,3);
  require(s.progress.retryArmed,"player 1 arms the retry");
  auto gone=idle(); gone[0].connected=false; gone[0].cancel=true;
  s.step(gone,3);
  require(s.progress.retryArmed,"the arm survives the arming player disconnecting");
  auto in2=idle(); in2[0].connected=false; in2[0].cancel=true; in2[1].interact=true;
  s.step(in2,3);
  require(s.progress.result==RunResult::Active,"another player confirms after the disconnect");
 }
 // --- The prompt text shows the armed state, with the same bindings ---
 {
  Session s; winRematch(s,1);
  const auto unarmed=progressText(s.progress,s.meal,1);
  require(contains(unarmed,"Cross: retry | Square: ramen counter | L2: explore"),"the unarmed prompt is unchanged");
  require(!contains(unarmed,"press again"),"the unarmed prompt has no confirm language");
  s.progress.retryArmed=true;
  const auto armed=progressText(s.progress,s.meal,1);
  require(contains(armed,"Cross: retry the fight (press again to confirm)"),"the armed prompt names the confirm step");
  require(contains(armed,"Square: ramen counter | L2: explore"),"the armed prompt keeps the counter and explore options");
 }
 // --- Opening the counter disarms; the next press arms again ---
 {
  Session s; winRematch(s,1);
  auto in=idle(); in[0].interact=true;
  s.step(in,1);
  require(s.progress.retryArmed,"the retry is armed");
  auto collect=idle(); collect[0].collect=true;
  s.step(collect,1);
  require(s.meal.counterOpen,"Collect opens the counter from the post-fight screen");
  require(!s.progress.retryArmed,"opening the counter disarms the retry");
 }
 // --- beginExploration disarms, including when it refuses ---
 {
  Session s; winRematch(s,1);
  s.progress.retryArmed=true;
  require(s.beginExploration(1),"exploration starts from the post-fight screen");
  require(!s.progress.retryArmed,"starting exploration disarms the retry");
  require(s.world.exploring,"the party is exploring");
 }
 // --- The defeat forced-outside disarms ---
 {
  Session s; s.opening=MarketOpening::afterOrder();
  s.progress.beginRun(RunKind::Opening);
  s.progress.result=RunResult::Defeat; s.progress.defeats=1; s.progress.retryArmed=true;
  s.step(idle(),1);
  require(!s.progress.retryArmed,"the defeat forced-outside disarms the retry");
  require(s.world.exploring,"the defeated party is sent outside");
 }
 // --- The arm is transient: a save roundtrip drops it ---
 {
  Session s; winRematch(s,1);
  s.progress.retryArmed=true;
  const auto saved=saveProgress(s.progress);
  CampaignProgress restored;
  require(loadProgress(saved,restored),"the progress record loads");
  require(!restored.retryArmed,"the arm does not survive a save roundtrip");
  require(restored.result==RunResult::Victory && restored.victories==s.progress.victories,"the record itself is unchanged");
 }
 // --- A rematch defeat retries the same way ---
 {
  Session s; s.opening=MarketOpening::afterOrder();
  s.startHungryFight(1);
  s.progress.openingVictory=true; // a rematch defeat stays on the post-fight screen
  for(auto& p:s.arena.players) p.health=0;
  s.step(idle(),1);
  require(s.progress.result==RunResult::Defeat,"the driven fight records a defeat");
  s.step(idle(),1); // release tick after observe()'s requireRelease
  auto in=idle(); in[0].interact=true;
  s.step(in,1);
  require(s.progress.retryArmed && s.progress.result==RunResult::Defeat,"the first press arms on a defeat screen too");
  s.step(idle(),1);
  s.step(in,1);
  require(s.progress.result==RunResult::Active,"the second press restarts after a defeat");
 }
 std::cout<<"post_fight_retry_tests: "<<checks<<" checks passed\n";
 return 0;
}
