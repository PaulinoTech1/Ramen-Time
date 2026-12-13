// Susano M4: the Kettle Warden is reachable from the Canal District.
// The pressure house triggers the fight from exploration; victory records
// defeat + restaurant liberation + the Pressure Seal in BossProgress (RTBOSS
// roundtrips it); a party wipe ends the fight with no progress lost.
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
static const BossRecord& kettle(const Session& s) { return s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)]; }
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
int main() {
 // --- The pressure house is in the Canal District ---
 {
  Session s; exploreIn(s,AreaId::Canal);
  require(s.world.area==AreaId::Canal,"exploration starts in the Canal");
  s.world.walkers[0].x=5.f; s.world.walkers[0].z=-2.f;
  require(s.world.nearPressureHouse(0),"the pressure house is at (5,-2) in the Canal");
  s.world.walkers[0].x=0; s.world.walkers[0].z=0;
  require(!s.world.nearPressureHouse(0),"the market square is not the pressure house");
  s.world.area=AreaId::Market;
  s.world.walkers[0].x=5.f; s.world.walkers[0].z=-2.f;
  require(!s.world.nearPressureHouse(0),"the pressure house trigger is Canal-only");
 }
 // --- worldText names the challenge until liberation, then the quiet house ---
 {
  DistrictWorld w; w.enter(15); w.area=AreaId::Canal;
  const unsigned kettleTitan=(1u<<static_cast<unsigned>(BossId::KettleWarden))|(1u<<static_cast<unsigned>(BossId::TonkotsuTitan)); // C2: the Canal bosses are discovered, so their challenge lines show
  const auto before=worldText(w,15,false,false,false,false,false,false,false,false,false,false,false,false,false,0,false,false,false,false,false,false,false,false,false,false,false,false,false,kettleTitan);
  require(before.find("BURIED canal")!=std::string::npos,"the Canal keeps its buried-canal line");
  require(before.find("Kettle Warden")!=std::string::npos,"the Canal names the Kettle Warden challenge");
  require(before.find("press Confirm to step inside, walk to the counter, and order")!=std::string::npos,"the Canal tells the player how to challenge it");
  const auto after=worldText(w,15,true,false,false,false,false,false,false,false,false,false,false,false,false,0,false,false,false,false,false,false,false,false,false,false,false,false,false,kettleTitan);
  require(after.find("liberated")!=std::string::npos,"a liberated Canal says so");
  // Liberating the Kettle Warden removes only its challenge. The Canal
  // also holds the Tonkotsu Titan (Susano M6, a separate unliberated
  // challenge), so the area still offers a challenge until that is beaten.
  require(after.find("Kettle Warden enforces the three-ajitama rule here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.")==std::string::npos,"a liberated Canal offers no Kettle Warden challenge");
  require(after.find("Tonkotsu Titan stirs the underground laboratory here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.")!=std::string::npos,"the Tonkotsu Titan challenge remains until it is liberated");
  const auto both=worldText(w,15,true,false,false,true);
  require(both.find("press Confirm to step inside, walk to the counter, and order")==std::string::npos,"a fully liberated Canal offers no challenge");
 }
 // --- Interact at the pressure house starts the fight (solo) ---
 {
  Session s; exploreIn(s,AreaId::Canal,1);
  auto in=idle();
  s.step(in,1); // clear the post-enter hold
  s.world.walkers[0].x=5.f; s.world.walkers[0].z=-2.f;
  auto press=idle(); press[0].interact=true;
  s.step(press,1); // step inside the shop
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
  s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // counter menu, order (playtest 2026-12-08)
  require(s.regionalActive(),"interact at the pressure house starts the Kettle Warden fight");
  require(s.regional->bossHealth()==400,"solo Kettle Warden has 400 HP");
  require(kettle(s).discovered && kettle(s).encountered,"the Warden is discovered and encountered on fight start");
  require(!kettle(s).defeated,"the Warden is not defeated on fight start");
  require(s.ambientText.find("Kettle Warden")!=std::string::npos,"the fight start announces the Warden");
  require(s.world.area==AreaId::Canal,"the fight stays in the Canal");
 }
 // --- Interact elsewhere in the Canal does not start it ---
 {
  Session s; exploreIn(s,AreaId::Canal,1);
  auto in=idle();
  s.step(in,1);
  s.world.walkers[0].x=0; s.world.walkers[0].z=0;
  auto press=idle(); press[0].interact=true;
  s.step(press,1); // step inside the shop
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
  s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // counter menu, order (playtest 2026-12-08)
  require(!s.regionalActive(),"interact away from the pressure house starts no fight");
 }
 // --- Landing the killing egg records victory, liberation, and the seal ---
 {
  Session s; exploreIn(s,AreaId::Canal,1);
  auto in=idle(); s.step(in,1);
  s.world.walkers[0].x=5.f; s.world.walkers[0].z=-2.f;
  auto press=idle(); press[0].interact=true; s.step(press,1); // step inside the shop
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
  s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // counter menu, order
  require(s.regionalActive(),"the fight starts");
  resolveIntro(s,1); // the entrance cinematic runs before combat: the killing egg must wait for it
  // Pin the boss in front of player 0 and weaken it to one egg.
  s.regional->setBossHealth(5);
  auto& p0=s.regional->arena().players[0];
  p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  s.regional->setBossPos(0,-2);
  auto fire=idle(); fire[0].fire=true;
  s.step(fire,1);
  for(int i=0;i<60 && s.regionalActive();i++) s.step(idle(),1); // the egg needs ~15 ticks to arrive
  require(!s.regionalActive(),"the fight ends on victory");
  require(kettle(s).defeated && kettle(s).restaurantLiberated && kettle(s).rewardClaimed,"victory records defeat, liberation, and the reward claim");
  require(kettle(s).victoryCount==1 && kettle(s).bestPhase==1,"victory counts once at phase 1");
  require(sealCount(s.bossProgress)==1,"one seal: the Pressure Seal");
  require(s.levels[0].level==2,"the victory grants 100 XP: level 1 becomes level 2");
  // RTBOSS roundtrips the victory.
  BossProgress reloaded;
  require(loadBossProgress(saveBossProgress(s.bossProgress),reloaded),"RTBOSS saves after the victory");
  require(reloaded.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated && reloaded.bosses[static_cast<std::size_t>(BossId::KettleWarden)].restaurantLiberated,"RTBOSS restores defeat and liberation");
  require(sealCount(reloaded)==1,"the reloaded progress still counts one seal");
  require(validBossProgress(reloaded),"the reloaded progress is valid");
 }
 // --- A defeated Warden cannot be challenged again ---
 {
  Session s; exploreIn(s,AreaId::Canal,1);
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)];
  r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
  auto in=idle(); s.step(in,1);
  s.world.walkers[0].x=5.f; s.world.walkers[0].z=-2.f;
  auto press=idle(); press[0].interact=true; s.step(press,1); // step inside the shop
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
  s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // counter menu, order
  require(!s.regionalActive(),"a defeated Warden cannot be challenged again");
 }
 // --- A party wipe ends the fight with no progress lost ---
 {
  Session s; exploreIn(s,AreaId::Canal);
  auto in=idle(); s.step(in,15);
  s.world.walkers[0].x=5.f; s.world.walkers[0].z=-2.f;
  auto press=idle(); press[0].interact=true; s.step(press,15); // step inside the shop
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,15);}
  s.step(idle(),15); s.step(press,15); s.step(idle(),15); s.step(press,15); // counter menu, order
  require(s.regionalActive(),"the fight starts");
  resolveIntro(s,15); // the entrance cinematic runs before combat
  for(unsigned i=0;i<4;i++) s.regional->arena().players[i].health=0;
  s.step(idle(),15);
  require(!s.regionalActive(),"the fight ends on a party wipe");
  require(!kettle(s).defeated && kettle(s).victoryCount==0,"a wipe records no defeat and no victory");
  require(!kettle(s).defeated && kettle(s).victoryCount==0,"a wipe records no defeat and no victory");
  require(kettle(s).encountered,"the wipe still counts as an encounter");
  // The Warden can be challenged again after a wipe, on the same
  // two-press retry the opening fight offers (Batch P2, A8): the
  // first press arms the retry, the second rebuilds the fight.
  s.step(idle(),15); // clear the post-fight hold
  auto arm=idle(); arm[0].interact=true; s.step(arm,15);
  require(!s.regionalActive() && s.regionalWipeRetryArmed,"the first press after a wipe arms the retry");
  s.step(idle(),15);
  auto again=idle(); again[0].interact=true; s.step(again,15);
  require(s.regionalActive(),"the Warden can be challenged again after a wipe");
 }
 std::cout<<"kettle-world tests: "<<checks<<" checks passed\n";
 return 0;
}
