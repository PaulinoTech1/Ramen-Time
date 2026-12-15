// The Blizzard Broody (Elm Park, regional chicken 7, Fourteen Seals
// M5): the boss state machine (Snowpack, Whiteout Pursuit, Ice Shear),
// the warm-zone counterplay, the RegionalBossEncounter wrapper, the Elm
// Park snowfield trigger on Worcester Common's north side, the regional
// revive, and the winter seal.
#include <iostream>
#include <string>
#include "../gameplay/boss_encounter.h"
#include "../gameplay/bosses/blizzard_broody.h"
#include "../gameplay/boss_progress.h"
#include "../gameplay/boss_registry.h"
#include "../gameplay/cinematic.h"
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static std::array<CombatantView,12> viewsAt(float x,float z) {
 std::array<CombatantView,12> v{};
 v[0]={x,z,true,false,100};
 return v;
}
// Drive a BlizzardBroody to a chosen attack's Execute phase with the
// telegraph already set up for a target at (0, 3.5).
static void forceTelegraph(BlizzardBroody& w,BlizzardAttack a) {
 w.state=BossState::Telegraph; w.attack=a; w.timer=1; w.target=0; w.elapsed=0; w.hitMask=0;
 w.directionX=0; w.directionZ=1; w.whiteoutDissipated=false;
 if(a==BlizzardAttack::Snowpack) {
  w.packX=0; w.packZ=3.5f;
 } else if(a==BlizzardAttack::WhiteoutPursuit) {
  w.whiteX=0; w.whiteZ=-2;
 } else {
  w.shearX=0; w.shearZ=3.5f;
 }
}
static void forceExecute(BlizzardBroody& w,BlizzardAttack a,int elapsed) {
 forceTelegraph(w,a);
 w.state=BossState::Execute; w.elapsed=elapsed; w.timer=10; w.impact=false;
 if(a==BlizzardAttack::WhiteoutPursuit) { w.whiteX=0; w.whiteZ=3.5f; }
}
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static void resolveIntro(Session& s,unsigned presence) {
 int qt=0; for(;qt<1500 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.step(idle(),presence);
 require(s.cinematic.state==QteState::AwaitingInput,"the intro prompt opens");
 auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,presence);
 qt=0; for(;qt<1000 && s.cinematicDef!=nullptr;qt++) s.step(idle(),presence);
 require(s.cinematicDef==nullptr,"the intro finishes");
}
int main() {
 // --- Registry: the boss's timings and damage match the attack defs ---
 {
  const AttackDef* pack=attackDef("snowpack");
  const AttackDef* white=attackDef("whiteout_pursuit");
  const AttackDef* shear=attackDef("ice_shear");
  require(pack && white && shear,"the three Blizzard Broody attacks exist in the registry");
  require(BlizzardBroody::telegraphTicks(BlizzardAttack::Snowpack)==pack->telegraphTicks && BlizzardBroody::executeTicks(BlizzardAttack::Snowpack)==pack->executionTicks && BlizzardBroody::recoveryTicks(BlizzardAttack::Snowpack)==pack->recoveryTicks,"Snowpack timings match the registry (60/120/45)");
  require(BlizzardBroody::telegraphTicks(BlizzardAttack::WhiteoutPursuit)==white->telegraphTicks && BlizzardBroody::executeTicks(BlizzardAttack::WhiteoutPursuit)==white->executionTicks && BlizzardBroody::recoveryTicks(BlizzardAttack::WhiteoutPursuit)==white->recoveryTicks,"Whiteout Pursuit timings match the registry (45/90/45)");
  require(BlizzardBroody::telegraphTicks(BlizzardAttack::IceShear)==shear->telegraphTicks && BlizzardBroody::executeTicks(BlizzardAttack::IceShear)==shear->executionTicks && BlizzardBroody::recoveryTicks(BlizzardAttack::IceShear)==shear->recoveryTicks,"Ice Shear timings match the registry (60/90/45)");
  BlizzardBroody w; w.attack=BlizzardAttack::Snowpack; require(w.damage()==pack->baseDamage && pack->baseDamage==10,"Snowpack deals 10");
  w.attack=BlizzardAttack::WhiteoutPursuit; require(w.damage()==white->baseDamage && white->baseDamage==15,"Whiteout Pursuit deals 15");
  w.attack=BlizzardAttack::IceShear; require(w.damage()==shear->baseDamage && shear->baseDamage==20,"Ice Shear deals 20");
  const BossDef* def=bossDefByIdStr("blizzard_broody");
  require(def && std::string(def->seal)=="winter_seal" && std::string(def->district)=="Elm Park" && def->attackCount==3,"the registry row names the winter seal, Elm Park, and three attacks");
  require(validBossRegistry(),"the boss registry validates with the Blizzard Broody");
 }
 // --- State machine: Approach -> Telegraph -> Execute -> Recovery -> Approach ---
 {
  BlizzardBroody w;
  require(w.state==BossState::Approach && w.x==0 && w.z==-2,"the Broody starts in Approach at (0,-2)");
  for(int i=0;i<60;i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Telegraph,"Approach ends in Telegraph after 60 ticks");
  require(w.timer==BlizzardBroody::telegraphTicks(w.attack),"telegraph timer matches the chosen attack");
  for(int i=0;i<BlizzardBroody::telegraphTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Execute,"telegraph ends in Execute");
  for(int i=0;i<BlizzardBroody::executeTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Recovery,"execute ends in Recovery");
  for(int i=0;i<BlizzardBroody::recoveryTicks(w.attack);i++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Approach,"recovery ends in Approach");
  // Attack selection never repeats the previous attack.
  BlizzardBroody v; auto views=viewsAt(0,3.5f); BlizzardAttack last=BlizzardAttack::Snowpack;
  for(int k=0;k<12;k++) {
   BlizzardAttack next=blizzardSelectAttack(v,views,0,last);
   require(next!=last,"attack selection never repeats the previous attack");
   last=next;
  }
 }
 // --- Snowpack: the deep snow discharges at execute tick 60; outside it is safe ---
 {
  BlizzardBroodyEncounter e{BossId::BlizzardBroody,650,350,1};
  auto& w=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w,BlizzardAttack::Snowpack,59);
  p0.x=0; p0.z=3.5f; // in the snowpack
  e.step(idle());
  require(w.impact && p0.health==90,"a player in the snowpack takes 10 when it discharges");
  BlizzardBroodyEncounter e2{BossId::BlizzardBroody,650,350,1};
  auto& w2=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w2,BlizzardAttack::Snowpack,59);
  q0.x=0; q0.z=0; // out of the snowpack
  e2.step(idle());
  require(q0.health==100,"a player out of the snowpack takes nothing");
  require(w2.damage()==10,"Snowpack deals 10");
 }
 // --- Whiteout Pursuit: the whiteout chases the target; a warm zone melts it ---
 {
  BlizzardBroody w;
  forceTelegraph(w,BlizzardAttack::WhiteoutPursuit);
  require(w.whiteX==0 && w.whiteZ==-2,"the whiteout starts at the Broody");
  w.step(viewsAt(0,3.5f)); // telegraph timer 1 -> Execute
  require(w.state==BossState::Execute,"the telegraph ends in Execute");
  // The whiteout moves toward the target (0,3.5) at 0.05/tick.
  float before=w.whiteZ;
  w.step(viewsAt(0,3.5f));
  require(w.whiteZ>before,"the whiteout moves toward the target during the execute");
  // A target in a warm zone melts the whiteout: no damage, the pursuit ends.
  BlizzardBroodyEncounter e{BossId::BlizzardBroody,650,350,1};
  auto& w2=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w2,BlizzardAttack::WhiteoutPursuit,10);
  p0.x=-4; p0.z=2; // in the warm zone at (-4,2)
  require(w2.inWarmZone(p0.x,p0.z),"(-4,2) is a warm zone");
  e.step(idle());
  require(w2.whiteoutDissipated && w2.state==BossState::Recovery,"a target in a warm zone melts the whiteout and the pursuit ends");
  require(p0.health==100,"a target in a warm zone takes nothing from the whiteout");
  // A target outside a warm zone takes 15 when the whiteout discharges at tick 45.
  BlizzardBroodyEncounter e2{BossId::BlizzardBroody,650,350,1};
  auto& w3=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w3,BlizzardAttack::WhiteoutPursuit,44);
  q0.x=0; q0.z=3.5f; // in the whiteout, outside any warm zone
  e2.step(idle());
  require(w3.impact && q0.health==85,"a player in the whiteout takes 15 when it discharges");
  require(w3.damage()==15,"Whiteout Pursuit deals 15");
  // The second warm zone works too.
  BlizzardBroody w4;
  require(w4.inWarmZone(4,-2)," (4,-2) is a warm zone");
  require(!w4.inWarmZone(0,0),"the Common's center is not a warm zone");
 }
 // --- Ice Shear: the shear line discharges at tick 45; off the line is safe ---
 {
  BlizzardBroody w;
  forceTelegraph(w,BlizzardAttack::IceShear);
  require(!w.onShearLine(3,3.5f),"a point off the shear line is safe (the line runs north-south through the target)");
  require(w.onShearLine(0,0),"a point on the shear line is dangerous");
  BlizzardBroodyEncounter e{BossId::BlizzardBroody,650,350,1};
  auto& w2=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w2,BlizzardAttack::IceShear,44);
  p0.x=0; p0.z=0; // on the shear line (the line runs north-south through (0,3.5))
  e.step(idle());
  require(w2.impact && p0.health==80,"a player on the shear line takes 20 when it discharges");
  BlizzardBroodyEncounter e2{BossId::BlizzardBroody,650,350,1};
  auto& w3=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w3,BlizzardAttack::IceShear,44);
  q0.x=3; q0.z=3.5f; // off the shear line
  e2.step(idle());
  require(q0.health==100,"a player off the shear line takes nothing");
  require(w3.damage()==20,"Ice Shear deals 20");
 }
 // --- Encounter: HP scales with the party; eggs damage the boss; defeat ends the fight ---
 {
  BlizzardBroodyEncounter solo{BossId::BlizzardBroody,650,350,1};
  require(solo.bossMaxHealth==650,"solo Blizzard Broody has 650 HP");
  BlizzardBroodyEncounter quad{BossId::BlizzardBroody,650,350,15};
  require(quad.bossMaxHealth==1175,"four-player Blizzard Broody has 1175 HP");
  require(!quad.boss.stuns() && !quad.boss.poisons() && !quad.boss.grabs(),"the Broody neither stuns, poisons, nor grabs");
  require(!quad.boss.ventPanelAt(0,0) && !quad.boss.suctionActive(),"the Broody has no vent or suction mechanic");
  BlizzardBroodyEncounter e{BossId::BlizzardBroody,650,350,1};
  e.bossHealth=5; e.boss.x=0; e.boss.z=-2;
  auto& p0=e.arena.players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto fire=idle(); fire[0].fire=true; e.step(fire);
  for(int i=0;i<60 && !e.defeated;i++) e.step(idle());
  require(e.defeated && e.boss.state==BossState::Defeated,"the killing egg defeats the Broody");
 }
 // --- World trigger: the Elm Park snowfield in AreaId::ElmPark starts the fight (D-5) ---
 {
  Session s; exploreIn(s,AreaId::ElmPark,1);
  s.step(idle(),1); // clear the post-enter hold
  s.world.walkers[0].x=0; s.world.walkers[0].z=-3.5f;
  auto press=idle(); press[0].interact=true;
  s.step(press,1);
  require(!s.regionalActive() && s.shopVisit.active && s.shopVisit.boss==BossId::BlizzardBroody,"the first Square at the Elm Park snowfield steps inside the shop");
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);} s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // walk to the counter, menu, order
  require(s.regionalActive() && s.regional->id()==BossId::BlizzardBroody,"Square at the Elm Park snowfield starts the Blizzard Broody fight");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::BlizzardBroody)].discovered,"the fight marks the Broody discovered");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::BlizzardBroody)].encountered,"the fight marks the Broody encountered");
  require(bossMapArea(BossId::BlizzardBroody)==AreaId::ElmPark,"the Broody maps to Elm Park");
  // C2: the guide carries the discovery mask from bossProgress (the
  // fight above marked this boss discovered), so the challenge line
  // shows through the real derivation, not a bare worldText call.
  const std::string text=s.explorationGuideText(1);
  require(text.find("Blizzard Broody brings the whiteout")!=std::string::npos,"Elm Park names the Elm Park snowfield challenge");
  require(validCinematicRegistry(),"the cinematic registry validates with the blizzard_broody_intro");
  require(cinematicDefById("blizzard_broody_intro")!=nullptr,"the blizzard_broody_intro cinematic exists");
  // The 1850 convention marker (-2,-2) still reads: it sits 2.5 from
  // the snowfield trigger, outside the trigger radius.
  Session s2; exploreIn(s2,AreaId::WorcesterCommon,1);
  s2.step(idle(),1);
  s2.world.walkers[0].x=-2; s2.world.walkers[0].z=-2;
  auto press2=idle(); press2[0].interact=true;
  s2.step(press2,1);
  require(!s2.regionalActive(),"Square at the 1850 convention marker does not start the Broody fight");
 }
 // --- Victory: defeat + liberation + the winter seal; the seal count grows ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon,1);
  require(s.startRegionalFight(BossId::BlizzardBroody,1),"the Blizzard Broody fight starts");
  resolveIntro(s,1);
  s.regional->setBossHealth(1);
  auto& p0=s.regional->arena().players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto fire=idle(); fire[0].fire=true; s.step(fire,1);
  for(int i=0;i<300 && s.regionalActive();i++) s.step(idle(),1);
  require(!s.regionalActive(),"victory ends the fight");
  const auto& rec=s.bossProgress.bosses[static_cast<std::size_t>(BossId::BlizzardBroody)];
  require(rec.defeated && rec.restaurantLiberated && rec.rewardClaimed,"victory records defeat, liberation, and the reward");
  require(sealCount(s.bossProgress)==1,"one seal after the first regional victory");
  const std::string saved=saveBossProgress(s.bossProgress);
  BossProgress loaded{}; require(loadBossProgress(saved,loaded),"RTBOSS round-trips the Broody victory");
  require(loaded.bosses[static_cast<std::size_t>(BossId::BlizzardBroody)].defeated,"the loaded record keeps the Broody defeated");
  require(sealCount(loaded)==1,"the loaded record keeps one seal");
  // A beaten Broody cannot be challenged again.
  Session s2; exploreIn(s2,AreaId::ElmPark,1);
  s2.bossProgress=s.bossProgress;
  s2.step(idle(),1);
  s2.world.walkers[0].x=0; s2.world.walkers[0].z=-3.5f;
  auto press=idle(); press[0].interact=true;
  s2.step(press,1);
  require(!s2.regionalActive(),"a beaten Broody cannot be challenged again");
 }
 std::cout<<"blizzard_broody checks="<<checks<<" PASS; yuki-onna (cold, quiet, merciful), the Elm Park snowfield trigger on Worcester Common's north side, the winter seal; no device tests\n";
 return 0;
}
