// Susano M6: the three pig bosses are reachable from the world. The
// pork house (Kelley Square), the broth lab (Canal), and the truffle
// house (Worcester Common) trigger their fights from exploration;
// victory records defeat + liberation + the reward claim in BossProgress
// (RTBOSS roundtrips it) and grants XP, but no seal: pigs are optional.
// A party wipe ends the fight with no progress lost.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static const BossRecord& chashu(const Session& s) { return s.bossProgress.bosses[static_cast<std::size_t>(BossId::ChashuEmperor)]; }
static const BossRecord& titan(const Session& s) { return s.bossProgress.bosses[static_cast<std::size_t>(BossId::TonkotsuTitan)]; }
static const BossRecord& truffle(const Session& s) { return s.bossProgress.bosses[static_cast<std::size_t>(BossId::TruffleTyrant)]; }
// Start a regional fight by interacting at the spot; the caller positions
// the walker first. Returns true when the fight started.
static bool interactAt(Session& s,float x,float z,unsigned presence) {
 auto in=idle(); s.step(in,presence); // clear the post-enter hold
 s.world.walkers[0].x=x; s.world.walkers[0].z=z;
 auto press=idle(); press[0].interact=true;
 s.step(press,presence); // step inside the shop
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,presence);}
  s.step(idle(),presence); s.step(press,presence); s.step(idle(),presence); s.step(press,presence); // counter menu, order
 return s.regionalActive();
}
// Weaken the active boss to one egg and pin it in front of player 0.
// Resolve the regional entrance cinematic the way a player would: wait
// for the prompt, dodge, wait for the QTE to finish. The encounter is
// frozen until the intro resolves.
static void resolveIntro(Session& s,unsigned presence) {
 int qt=0; for(;qt<500 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.step(idle(),presence);
 require(s.cinematic.state==QteState::AwaitingInput,"the intro prompt opens");
 auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,presence);
 qt=0; for(;qt<1000 && s.cinematicDef!=nullptr;qt++) s.step(idle(),presence);
 require(s.cinematicDef==nullptr,"the intro finishes");
}
static void weakenAndPin(Session& s) {
 resolveIntro(s,1); // the entrance cinematic runs before combat: the killing egg must wait for it
 s.regional->setBossHealth(5);
 auto& p0=s.regional->arena().players[0];
 p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
 s.regional->setBossPos(0,-2);
}
// Fire the killing egg and step until the fight ends (or 60 ticks pass).
static void killWithEgg(Session& s,unsigned presence) {
 auto fire=idle(); fire[0].fire=true;
 s.step(fire,presence);
 for(int i=0;i<60 && s.regionalActive();i++) s.step(idle(),presence);
}
int main() {
 // --- The three pig spots: pork house, broth lab, truffle house ---
 {
  Session s; exploreIn(s,AreaId::KelleySquare);
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f;
  require(s.world.nearPorkHouse(0),"the pork house is at (-5,-2) in Kelley Square");
  s.world.walkers[0].x=0; s.world.walkers[0].z=0;
  require(!s.world.nearPorkHouse(0),"the square center is not the pork house");
  s.world.area=AreaId::Market;
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f;
  require(!s.world.nearPorkHouse(0),"the pork house trigger is Kelley-only");
  s.world.area=AreaId::Canal;
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f;
  require(s.world.nearBrothLab(0),"the broth lab is at (-5,-2) in the Canal");
  s.world.walkers[0].x=5.f; s.world.walkers[0].z=-2.f;
  require(!s.world.nearBrothLab(0),"the pressure house is not the broth lab");
  require(s.world.nearPressureHouse(0),"the pressure house is still at (5,-2) in the Canal");
  s.world.area=AreaId::Market;
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f;
  require(!s.world.nearBrothLab(0),"the broth lab trigger is Canal-only");
  s.world.area=AreaId::WorcesterCommon;
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=2.f;
  require(s.world.nearTruffleHouse(0),"the truffle house is at (-5,2) on Worcester Common");
  s.world.walkers[0].x=0; s.world.walkers[0].z=0;
  require(!s.world.nearTruffleHouse(0),"the Turtle Boy statue is not the truffle house");
  s.world.walkers[0].x=5.f; s.world.walkers[0].z=2.f;
  require(!s.world.nearTruffleHouse(0),"the glass garden is not the truffle house");
  require(s.world.nearGlassGarden(0),"the glass garden is still at (5,2) on the Common");
  s.world.area=AreaId::Market;
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=2.f;
  require(!s.world.nearTruffleHouse(0),"the truffle house trigger is Common-only");
 }
 // --- worldText names all three pig challenges until liberation, then the quiet spots ---
 {
  DistrictWorld w; w.enter(15); w.area=AreaId::KelleySquare;
  const unsigned kelley=(1u<<static_cast<unsigned>(BossId::ChashuEmperor))|(1u<<static_cast<unsigned>(BossId::ArchivistChick)); // C2: discovered, so the challenge lines show
  const auto kBefore=worldText(w,15,false,false,false,false,false,false,false,false,false,false,false,false,false,0,false,false,false,false,false,false,false,false,false,false,false,false,false,kelley);
  require(kBefore.find("Chashu Emperor")!=std::string::npos,"Kelley Square names the Chashu Emperor challenge");
  require(kBefore.find("press Confirm to step inside, walk to the counter, and order")!=std::string::npos,"Kelley Square tells the player how to challenge it");
 const auto kAfter=worldText(w,15,false,false,false,false,false,true,false,false,false,false,false,false,false,false,false,false,false,false,false,false,false,false,false,false,true);
  require(kAfter.find("liberated")!=std::string::npos,"a liberated Kelley Square says so");
  require(kAfter.find("press Confirm to step inside, walk to the counter, and order")==std::string::npos,"a liberated Kelley Square offers no challenge");
  w.area=AreaId::Canal;
  const unsigned canal=(1u<<static_cast<unsigned>(BossId::KettleWarden))|(1u<<static_cast<unsigned>(BossId::TonkotsuTitan)); // C2: discovered, so the challenge lines show
  const auto cBefore=worldText(w,15,false,false,false,false,false,false,false,false,false,false,false,false,false,0,false,false,false,false,false,false,false,false,false,false,false,false,false,canal);
  require(cBefore.find("Tonkotsu Titan")!=std::string::npos,"the Canal names the Tonkotsu Titan challenge");
  require(cBefore.find("Kettle Warden")!=std::string::npos,"the Canal still names the Kettle Warden challenge");
  const auto cAfter=worldText(w,15,false,false,false,true,false,false,false,false,false,false,false,false,false,0,false,false,false,false,false,false,false,false,false,false,false,false,false,canal);
  require(cAfter.find("Tonkotsu Titan")!=std::string::npos,"a liberated broth lab still names the Titan spot");
  require(cAfter.find("Broth lab (west): quiet now")!=std::string::npos,"a liberated broth lab says so");
  require(cAfter.find("Pressure house (east): the Kettle Warden")!=std::string::npos,"liberating the lab leaves the Warden challenge standing");
  w.area=AreaId::WorcesterCommon;
  const unsigned common=(1u<<static_cast<unsigned>(BossId::Glassbeak))|(1u<<static_cast<unsigned>(BossId::TruffleTyrant))|(1u<<static_cast<unsigned>(BossId::ChalkComb))|(1u<<static_cast<unsigned>(BossId::BlizzardBroody))|(1u<<static_cast<unsigned>(BossId::Bellringer)); // C2: discovered, so the challenge lines show
  const auto wBefore=worldText(w,15,false,false,false,false,false,false,false,false,false,false,false,false,false,0,false,false,false,false,false,false,false,false,false,false,false,false,false,common);
  require(wBefore.find("Truffle Tyrant")!=std::string::npos,"the Common names the Truffle Tyrant challenge");
  require(wBefore.find("Glassbeak")!=std::string::npos,"the Common still names the Glassbeak challenge");
  const auto wAfter=worldText(w,15,false,false,false,false,true,false,false,false,false,false,false,false,false,0,false,false,false,false,false,false,false,false,false,false,false,false,false,common);
  require(wAfter.find("Truffle house (west): quiet now")!=std::string::npos,"a liberated truffle house says so");
  require(wAfter.find("Glass garden (east): Glassbeak")!=std::string::npos,"liberating the truffle house leaves the Glassbeak challenge standing");
 }
 // --- Interact at the pork house starts the Chashu Emperor fight (solo) ---
 {
  Session s; exploreIn(s,AreaId::KelleySquare,1);
  require(interactAt(s,-5.f,-2.f,1),"interact at the pork house starts the Chashu Emperor fight");
  require(s.regional->bossHealth()==550,"solo Chashu Emperor has 550 HP");
  require(s.regional->id()==BossId::ChashuEmperor,"the active fight is the Chashu Emperor");
  require(chashu(s).discovered && chashu(s).encountered,"the Emperor is discovered and encountered on fight start");
  require(!chashu(s).defeated,"the Emperor is not defeated on fight start");
  require(s.ambientText.find("Chashu Emperor")!=std::string::npos,"the fight start announces the Emperor");
  require(s.world.area==AreaId::KelleySquare,"the fight stays in Kelley Square");
 }
 // --- Interact at the broth lab starts the Tonkotsu Titan fight (solo) ---
 {
  Session s; exploreIn(s,AreaId::Canal,1);
  require(interactAt(s,-5.f,-2.f,1),"interact at the broth lab starts the Tonkotsu Titan fight");
  require(s.regional->bossHealth()==600,"solo Tonkotsu Titan has 600 HP");
  require(s.regional->id()==BossId::TonkotsuTitan,"the active fight is the Tonkotsu Titan");
  require(titan(s).discovered && titan(s).encountered,"the Titan is discovered and encountered on fight start");
  require(!titan(s).defeated,"the Titan is not defeated on fight start");
  require(s.ambientText.find("Tonkotsu Titan")!=std::string::npos,"the fight start announces the Titan");
  require(s.world.area==AreaId::Canal,"the fight stays in the Canal");
 }
 // --- Interact at the truffle house starts the Truffle Tyrant fight (solo) ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon,1);
  require(interactAt(s,-5.f,2.f,1),"interact at the truffle house starts the Truffle Tyrant fight");
  require(s.regional->bossHealth()==650,"solo Truffle Tyrant has 650 HP");
  require(s.regional->id()==BossId::TruffleTyrant,"the active fight is the Truffle Tyrant");
  require(truffle(s).discovered && truffle(s).encountered,"the Tyrant is discovered and encountered on fight start");
  require(!truffle(s).defeated,"the Tyrant is not defeated on fight start");
  require(s.ambientText.find("Truffle Tyrant")!=std::string::npos,"the fight start announces the Tyrant");
  require(s.world.area==AreaId::WorcesterCommon,"the fight stays on the Common");
 }
 // --- Interact elsewhere starts no pig fight ---
 {
  Session s; exploreIn(s,AreaId::KelleySquare,1);
  require(!interactAt(s,0,0,1),"interact at the square center starts no fight");
  Session t; exploreIn(t,AreaId::Canal,1);
  require(!interactAt(t,0,0,1),"interact at the Canal center starts no fight");
  Session u; exploreIn(u,AreaId::WorcesterCommon,1);
  require(!interactAt(u,0,0,1),"interact at the Turtle Boy statue starts no pig fight");
 }
 // --- Landing the killing egg on the Emperor records victory, liberation, the reward, no seal ---
 {
  Session s; exploreIn(s,AreaId::KelleySquare,1);
  require(interactAt(s,-5.f,-2.f,1),"the fight starts");
  weakenAndPin(s);
  killWithEgg(s,1);
  require(!s.regionalActive(),"the fight ends on victory");
  require(chashu(s).defeated && chashu(s).restaurantLiberated && chashu(s).rewardClaimed,"victory records defeat, liberation, and the reward claim");
  require(chashu(s).victoryCount==1 && chashu(s).bestPhase==1,"victory counts once at phase 1");
  require(sealCount(s.bossProgress)==0,"no seal: the Emperor is an optional pig");
  require(s.levels[0].level==2,"the victory grants 100 XP: level 1 becomes level 2");
  BossProgress reloaded;
  require(loadBossProgress(saveBossProgress(s.bossProgress),reloaded),"RTBOSS saves after the victory");
  require(reloaded.bosses[static_cast<std::size_t>(BossId::ChashuEmperor)].defeated && reloaded.bosses[static_cast<std::size_t>(BossId::ChashuEmperor)].rewardClaimed,"RTBOSS restores defeat and the reward claim");
  require(sealCount(reloaded)==0,"the reloaded progress still counts no seals");
  require(validBossProgress(reloaded),"the reloaded progress is valid");
 }
 // --- All three pigs defeated in one session: three rewards, still no seals ---
 {
  Session s; exploreIn(s,AreaId::KelleySquare,1);
  require(interactAt(s,-5.f,-2.f,1),"the Emperor fight starts");
  weakenAndPin(s);
  killWithEgg(s,1);
  require(chashu(s).defeated,"the Emperor is defeated");
  s.world.area=AreaId::Canal;
  require(interactAt(s,-5.f,-2.f,1),"the Titan fight starts");
  weakenAndPin(s);
  killWithEgg(s,1);
  require(titan(s).defeated,"the Titan is defeated");
  s.world.area=AreaId::WorcesterCommon;
  require(interactAt(s,-5.f,2.f,1),"the Tyrant fight starts");
  weakenAndPin(s);
  killWithEgg(s,1);
  require(truffle(s).defeated,"the Tyrant is defeated");
  require(sealCount(s.bossProgress)==0,"three pig defeats still yield no seals");
  require(chashu(s).rewardClaimed && titan(s).rewardClaimed && truffle(s).rewardClaimed,"all three pig rewards are claimed");
 }
 // --- A defeated pig cannot be challenged again ---
 {
  Session s; exploreIn(s,AreaId::KelleySquare,1);
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::ChashuEmperor)];
  r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
  require(!interactAt(s,-5.f,-2.f,1),"a defeated Emperor cannot be challenged again");
  Session t; exploreIn(t,AreaId::Canal,1);
  auto& g=t.bossProgress.bosses[static_cast<std::size_t>(BossId::TonkotsuTitan)];
  g.discovered=true; g.encountered=true; g.defeated=true; g.restaurantLiberated=true; g.rewardClaimed=true; g.bestPhase=1; g.victoryCount=1;
  require(!interactAt(t,-5.f,-2.f,1),"a defeated Titan cannot be challenged again");
  Session u; exploreIn(u,AreaId::WorcesterCommon,1);
  auto& h=u.bossProgress.bosses[static_cast<std::size_t>(BossId::TruffleTyrant)];
  h.discovered=true; h.encountered=true; h.defeated=true; h.restaurantLiberated=true; h.rewardClaimed=true; h.bestPhase=1; h.victoryCount=1;
  require(!interactAt(u,-5.f,2.f,1),"a defeated Tyrant cannot be challenged again");
 }
 // --- A party wipe ends the fight with no progress lost ---
 {
  Session s; exploreIn(s,AreaId::KelleySquare);
  require(interactAt(s,-5.f,-2.f,15),"the fight starts");
  resolveIntro(s,15); // the entrance cinematic runs before combat
  for(unsigned i=0;i<4;i++) s.regional->arena().players[i].health=0;
  s.step(idle(),15);
  require(!s.regionalActive(),"the fight ends on a party wipe");
  require(!chashu(s).defeated && chashu(s).victoryCount==0,"a wipe records no defeat and no victory");
  require(chashu(s).encountered,"the wipe still counts as an encounter");
  // Batch P2, A8: the wipe return offers the two-press retry, so the
  // first press arms and the second rebuilds the fight.
  { auto in=idle(); s.step(in,15); s.world.walkers[0]={-5.f,-2.f}; auto press=idle(); press[0].interact=true; s.step(press,15); }
  require(!s.regionalActive(),"the first press after a wipe arms the retry");
  require(s.regionalWipeRetryArmed,"the retry is armed");
  { auto press=idle(); press[0].interact=true; s.step(idle(),15); s.step(press,15); }
  require(s.regionalActive(),"the Emperor can be challenged again after a wipe");
 }
 std::cout<<"pigs-world tests: "<<checks<<" checks passed\n";
 return 0;
}
