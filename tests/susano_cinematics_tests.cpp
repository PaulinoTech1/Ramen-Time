// Susano cinematics (Cinematic M18, DATA ONLY): the registry gains the
// Susano entrance, the four stage-transition beats, and the defeat beat
// now that the Susano fight exists (M13). All six are data: no Session
// code triggers them yet. The entrance carries the pre-wiring id
// "susano_entrance" so regionalIntroDef keeps returning null and the
// fight still starts directly; the wiring milestone renames it to
// "susano_chicken_intro". The defeat beat is tied to the canon victory
// line, which lives in Session::recordSusanoVictory, not in the def.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/susano_choice.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static Inputs press(unsigned player=0) { auto in=idle(); in[player].interact=true; return in; }
static int indexOf(const char* id) {
 for(int i=0;i<static_cast<int>(kCinematicDefs.size());i++) if(std::string(kCinematicDefs[static_cast<std::size_t>(i)].id)==id) return i;
 return -1;
}
// Drive a session into exploration in the given area.
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight; // reach fightReady without playing the opening
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory; // encounter ended, counter allowed
 s.world.enter(presence);
 s.world.area=area;
}
// Defeat every regional chicken (all fourteen seals). A defeated record
// needs encountered + bestPhase>=1 to stay valid.
static void grantSeals(Session& s,int count=14) {
 int n=0;
 for(const auto& def:kBossDefs) {
  if(std::string(def.tier)!="regional" || n>=count) continue;
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(def.id)];
  r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
  ++n;
 }
}
static void grantGolden(Session& s) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
 r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=3; r.victoryCount=1;
}
// Open the secret gate: fourteen seals, the final Golden Chicken beaten,
// the Domain unlocked and used on the final Golden, the charge spent.
static void openGate(Session& s) {
 grantSeals(s); grantGolden(s);
 s.domain.domainUnlocked=true; s.domain.domainActivatedOnFinalGolden=true; s.domain.domainLastSpentDay=1;
}
// Stand player 1 at the convergence circle (5,-2) on Worcester Common.
static void atCircle(Session& s) {
 s.world.walkers[0].x=5.f; s.world.walkers[0].z=-2.f;
}
struct Want { const char* id; const char* trigger; const char* timeline; int prompts; bool lethal; const char* success; const char* failure; const char* completion; };
int main() {
 // --- The registry: six Susano defs, two Susano timelines ---
 {
  require(validCinematicRegistry(),"the cinematic registry validates with the Susano defs");
  require(kCinematicDefs.size()==27,"the registry holds twenty-seven cinematics (twenty-one plus the six Susano beats)");
  require(kCameraTimelines.size()==6,"the registry holds six camera timelines");
 }
 // --- Every Susano def: boss, trigger, timeline, prompts, lethality, events ---
 {
  static const Want kWant[6]={
   {"susano_entrance","regional_entrance","susano_reveal",1,false,"susano_entrance_escape","susano_entrance_strike","begin_susano_chicken_combat"},
   {"susano_oath_to_court","phase_1_to_2","susano_reveal",2,true,"susano_oath_escape","susano_oath_strike","begin_armored_court_combat"},
   {"susano_court_to_examiner","phase_2_to_3","susano_reveal",2,true,"susano_court_escape","susano_court_strike","begin_examiner_combat"},
   {"susano_examiner_to_city","phase_3_to_4","susano_reveal",2,true,"susano_examiner_escape","susano_examiner_strike","begin_city_combat"},
   {"susano_city_to_fifth","phase_4_to_5","susano_reveal",3,true,"susano_city_escape","susano_city_strike","begin_unbroken_fifth_combat"},
   {"susano_fifth_bowl","defeat","susano_fifth_bowl",1,false,"susano_fifth_bowl_accepted","susano_fifth_bowl_refused","begin_fifth_bowl"},
  };
  for(int w=0;w<6;w++) {
   const auto& want=kWant[static_cast<std::size_t>(w)];
   const auto* d=cinematicDefById(want.id);
   require(d!=nullptr,"the Susano def exists");
   require(std::string(d->bossId)=="susano_chicken","every Susano def names the Susano Chicken");
   require(std::string(d->trigger)==want.trigger,"the Susano def carries its trigger");
   require(cameraTimelineById(kCameraTimelines.data(),static_cast<int>(kCameraTimelines.size()),d->cameraTimeline)!=nullptr,"the Susano def references a real camera timeline");
   require(std::string(d->cameraTimeline)==want.timeline,"the Susano def uses its timeline");
   require(d->promptCount==want.prompts,"the Susano def carries its prompt count");
   require(d->lethalOnFailure==want.lethal,"the Susano def carries its lethality");
   require(std::string(d->successEvent)==want.success && std::string(d->failureEvent)==want.failure && std::string(d->completionEvent)==want.completion,"the Susano def carries its events");
   for(int p=0;p<d->promptCount;p++) {
    const auto& pr=d->prompts[static_cast<std::size_t>(p)];
    require(pr.windowTicks>=kQteMinWindowTicks && pr.windowTicks<=kQteMaxWindowTicks,"every Susano prompt window is in the legal 39..156 tick band");
   }
  }
 }
 // --- Prompt shapes: the entrance is one group Dodge; the transitions mirror the Golden phase pattern ---
 {
  const auto* in=cinematicDefById("susano_entrance");
  require(in->prompts[0].action==QteAction::Dodge && in->prompts[0].targetPlayer==-1 && in->prompts[0].windowTicks==78,"the Susano entrance is one group Dodge, 78 ticks, never lethal (+30%)");
  const auto* t12=cinematicDefById("susano_oath_to_court");
  require(t12->prompts[0].action==QteAction::Dodge && t12->prompts[0].windowTicks==94 && t12->prompts[1].action==QteAction::Confirm && t12->prompts[1].windowTicks==74,"stage 1 -> 2 is Dodge 94 then Confirm 74 (the Phoenix shape; +30%)");
  const auto* t23=cinematicDefById("susano_court_to_examiner");
  require(t23->prompts[0].action==QteAction::Dodge && t23->prompts[0].windowTicks==78 && t23->prompts[0].runtimeTarget,"stage 2 -> 3 targets the grabbed player at runtime (the Poltriumph shape; +30%)");
  require(t23->prompts[1].rescueOnly && t23->prompts[1].action==QteAction::Confirm && t23->prompts[1].windowTicks==59,"stage 2 -> 3 has a 59-tick rescue Confirm for a second player (+30%)");
  const auto* t34=cinematicDefById("susano_examiner_to_city");
  require(t34->prompts[0].action==QteAction::Dodge && t34->prompts[0].windowTicks==86 && t34->prompts[1].action==QteAction::Confirm && t34->prompts[1].windowTicks==66,"stage 3 -> 4 is Dodge 86 then Confirm 66 (+30%)");
  const auto* t45=cinematicDefById("susano_city_to_fifth");
  require(t45->prompts[0].action==QteAction::Dodge && t45->prompts[0].windowTicks==78 && t45->prompts[1].action==QteAction::Confirm && t45->prompts[1].windowTicks==70 && t45->prompts[2].action==QteAction::Dodge && t45->prompts[2].windowTicks==62,"stage 4 -> 5 is three prompts, the tightest windows of the fight (+30%)");
  const auto* fin=cinematicDefById("susano_fifth_bowl");
  require(fin->prompts[0].action==QteAction::Confirm && fin->prompts[0].targetPlayer==-1 && fin->prompts[0].windowTicks==78,"the defeat beat is one group Confirm, 78 ticks, never lethal (+30%)");
 }
 // --- Ordering: campaign order, appended after the Golden rematch intro, defeat beat last ---
 {
  require(indexOf("golden_chicken_intro")==20,"the Golden rematch intro is the last pre-Susano def");
  require(indexOf("susano_entrance")==21,"the Susano entrance opens the Susano block");
  require(indexOf("susano_oath_to_court")==22,"stage 1 -> 2 follows the entrance");
  require(indexOf("susano_court_to_examiner")==23,"stage 2 -> 3 follows stage 1 -> 2");
  require(indexOf("susano_examiner_to_city")==24,"stage 3 -> 4 follows stage 2 -> 3");
  require(indexOf("susano_city_to_fifth")==25,"stage 4 -> 5 follows stage 3 -> 4");
  require(indexOf("susano_fifth_bowl")==26,"the defeat beat closes the registry");
  require(indexOf("susano_chicken_intro")==-1,"no def carries the wired intro id yet (the wiring milestone renames susano_entrance)");
 }
 // --- Unwired state: the Session hook does not pick the entrance up yet ---
 {
  require(regionalIntroDef(BossId::SusanoChicken)==nullptr,"regionalIntroDef still returns null for Susano (M18 is data only)");
  require(cinematicDefById("susano_entrance")!=nullptr,"the entrance def exists in the registry even though it is unwired");
 }
 // --- Susano camera timelines ---
 {
  const auto* reveal=cameraTimelineById(kCameraTimelines.data(),static_cast<int>(kCameraTimelines.size()),"susano_reveal");
  require(reveal!=nullptr && reveal->keyCount==4,"the Susano reveal timeline has four keyframes");
  require(cameraTimelineTotalTicks(*reveal)==240,"the Susano reveal timeline totals 240 ticks (4 s)");
  const auto* bowl=cameraTimelineById(kCameraTimelines.data(),static_cast<int>(kCameraTimelines.size()),"susano_fifth_bowl");
  require(bowl!=nullptr && bowl->keyCount==3,"the Fifth Bowl timeline has three keyframes");
  require(cameraTimelineTotalTicks(*bowl)==240,"the Fifth Bowl timeline totals 240 ticks (4 s)");
 }
 // --- HUD display titles: TITLE / ACTION / SECONDS, one per Susano beat ---
 {
  static const char* kIds[6]={"susano_entrance","susano_oath_to_court","susano_court_to_examiner","susano_examiner_to_city","susano_city_to_fifth","susano_fifth_bowl"};
  static const char* kTitles[6]={"THE SUSANO CHICKEN AWAKENS","THE ARMORED COURT RISES","THE EXAMINER CITES THE PARTY","THE CITY INSIDE THE ARMOR FOLDS","THE UNBROKEN FIFTH","THE FIFTH BOWL"};
  for(int i=0;i<6;i++) {
   const auto* d=cinematicDefById(kIds[static_cast<std::size_t>(i)]);
   QtePrompt prompts[5]{}; // the runtime-targeted beat needs its target named before begin(), as the Session does for Poltriumph
   for(int p=0;p<d->promptCount;p++) prompts[static_cast<std::size_t>(p)]=d->prompts[static_cast<std::size_t>(p)];
   if(prompts[0].runtimeTarget) prompts[0].targetPlayer=0;
   QteSequence q; require(q.begin(prompts,d->promptCount,true),"the Susano sequence begins (prelude skipped)");
   const std::string shown=cinematicDisplay(q,*d);
   require(shown.rfind(kTitles[static_cast<std::size_t>(i)],0)==0,"the Susano beat shows its own title, never the Golden Chicken default");
  }
  const auto* fin=cinematicDefById("susano_fifth_bowl");
  QteSequence q; require(q.begin(fin->prompts,fin->promptCount,true),"the defeat beat begins (prelude skipped)");
  require(cinematicDisplay(q,*fin)=="THE FIFTH BOWL\nPRESS CONFIRM!\n1.3","the defeat beat shows THE FIFTH BOWL, PRESS CONFIRM!, 1.3 s (+30%)");
 }
 // --- The defeat beat matches the canon victory line (Session::recordSusanoVictory) ---
 {
  Session s;
  require(!s.quests.hasAchievement(kAchievementFifthBowl),"the achievement is not held before the victory");
  s.recordSusanoVictory(1);
  // The canon two lines lead the banner verbatim; the post-boss XP and
  // level-up feedback (e505b34) may follow on their own lines.
  require(s.ambientText.rfind("THE FIFTH BOWL\nYOU HAVE DEFEATED THE CHICKEN THAT WAS NOT SUPPOSED TO LOSE.",0)==0,"the victory banner carries the ending line verbatim");
  require(s.ambientText.size()==std::string("THE FIFTH BOWL\nYOU HAVE DEFEATED THE CHICKEN THAT WAS NOT SUPPOSED TO LOSE.").size() || s.ambientText[std::string("THE FIFTH BOWL\nYOU HAVE DEFEATED THE CHICKEN THAT WAS NOT SUPPOSED TO LOSE.").size()]=='\n',"anything after the ending line starts on a new line");
  require(s.ambientTextTicks==240,"the ending line shows for 240 ticks");
  require(s.quests.hasAchievement(kAchievementFifthBowl),"victory unlocks THE FIFTH BOWL");
  const auto* fin=cinematicDefById("susano_fifth_bowl");
  require(std::string(fin->completionEvent)=="begin_fifth_bowl","the defeat beat completes into the Fifth Bowl");
 }
 // --- Session flow is unchanged: the Susano fight still starts directly, no cinematic ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon); openGate(s); atCircle(s);
  require(susanoGateOpen(s.bossProgress,s.domain),"the constructed campaign state opens the secret gate");
  s.step(idle(),15); // clear the post-enter hold
  s.step(press(0),15);
  require(s.susanoChoice.active,"the first press at the open gate offers the choice");
  s.step(idle(),15); // release the press
  // Confirm on "more" reads the offer through to its accept line.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(press(0),15); s.step(idle(),15); require(!s.regional.has_value(),"reading the offer starts no fight"); }
  s.step(press(0),15);
  require(s.regional.has_value() && s.regional->id()==BossId::SusanoChicken,"the second press starts the Susano Chicken fight");
  s.step(idle(),15);
  require(s.cinematicDef==nullptr,"no cinematic starts when the Susano fight starts (M18 is data only)");
  require(s.regional->arena().ticks>0,"the encounter steps on the first tick: the fight is not frozen by a cinematic");
 }
 std::cout<<"susano-cinematics: ALL GREEN ("<<checks<<" checks)\n";
 return 0;
}
