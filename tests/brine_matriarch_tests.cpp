// The Brine Matriarch (Quinsigamond Lake, regional chicken 5): the boss
// state machine (Salinity Front, Undertow Spoon, Floating Islands), the
// RegionalBossEncounter wrapper, the Quinsigamond Lake shallows trigger,
// and the lake area itself (the east end of the outdoor chain, RTWORLD 6).
#include <iostream>
#include <string>
#include "../gameplay/boss_encounter.h"
#include "../gameplay/bosses/brine_matriarch.h"
#include "../gameplay/boss_progress.h"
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
// Drive a BrineMatriarch to a chosen attack's Execute phase with the
// telegraph already set up for a target at (0, 3.5).
static void forceTelegraph(BrineMatriarch& w,BrineAttack a) {
 w.state=BossState::Telegraph; w.attack=a; w.timer=1; w.target=0; w.elapsed=0; w.hitMask=0;
 w.directionX=0; w.directionZ=1;
 if(a==BrineAttack::SalinityFront) {
  w.sweepX=-6.f;
 } else if(a==BrineAttack::UndertowSpoon) {
  w.poolX=0; w.poolZ=3.5f; w.suctionX=0; w.suctionZ=3.5f; w.scoopArmed=false;
 } else {
  w.islandX[0]=-2.5f; w.islandX[1]=0; w.islandX[2]=2.5f;
  w.islandZ[0]=3.5f; w.islandZ[1]=3.5f; w.islandZ[2]=3.5f;
 }
}
static void forceExecute(BrineMatriarch& w,BrineAttack a,int elapsed) {
 forceTelegraph(w,a);
 w.state=BossState::Execute; w.elapsed=elapsed; w.timer=10; w.impact=false;
 if(a==BrineAttack::SalinityFront) w.sweepX=-6.f+12.f*static_cast<float>(elapsed)/120.f;
 if(a==BrineAttack::UndertowSpoon) w.scoopArmed=false;
 if(a==BrineAttack::FloatingIslands) w.impact=true;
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
 // --- Registry: the Matriarch, her seal, and her three attacks ---
 {
  const auto* def=bossDef(BossId::BrineMatriarch);
  require(def!=nullptr && std::string(def->idStr)=="brine_matriarch","the registry holds the Brine Matriarch");
  require(std::string(def->displayName)=="The Brine Matriarch" && std::string(def->district)=="Quinsigamond Lake" && std::string(def->seal)=="brine_seal" && def->attackCount==3,"the Matriarch holds the brine seal at Quinsigamond Lake");
  const auto* front=attackDef("salinity_front");
  const auto* spoon=attackDef("undertow_spoon");
  const auto* islands=attackDef("floating_islands");
  require(front!=nullptr && front->telegraphTicks==60 && front->executionTicks==120 && front->recoveryTicks==45 && front->baseDamage==12,"salinity_front is 60/120/45 for 12");
  require(spoon!=nullptr && spoon->telegraphTicks==45 && spoon->executionTicks==90 && spoon->recoveryTicks==45 && spoon->baseDamage==18,"undertow_spoon is 45/90/45 for 18");
  require(islands!=nullptr && islands->telegraphTicks==60 && islands->executionTicks==90 && islands->recoveryTicks==45 && islands->baseDamage==0,"floating_islands is 60/90/45 for 0");
  require(BrineMatriarch::telegraphTicks(BrineAttack::SalinityFront)==front->telegraphTicks && BrineMatriarch::executeTicks(BrineAttack::SalinityFront)==front->executionTicks && BrineMatriarch::recoveryTicks(BrineAttack::SalinityFront)==front->recoveryTicks,"the header's Salinity Front timings match the registry");
  require(BrineMatriarch::telegraphTicks(BrineAttack::UndertowSpoon)==spoon->telegraphTicks && BrineMatriarch::executeTicks(BrineAttack::UndertowSpoon)==spoon->executionTicks && BrineMatriarch::recoveryTicks(BrineAttack::UndertowSpoon)==spoon->recoveryTicks,"the header's Undertow Spoon timings match the registry");
  require(BrineMatriarch::telegraphTicks(BrineAttack::FloatingIslands)==islands->telegraphTicks && BrineMatriarch::executeTicks(BrineAttack::FloatingIslands)==islands->executionTicks && BrineMatriarch::recoveryTicks(BrineAttack::FloatingIslands)==islands->recoveryTicks,"the header's Floating Islands timings match the registry");
  require(validBossRegistry(),"the boss registry validates with the Matriarch");
 }
 // --- Boss state machine: Approach walks, then Telegraph/Execute/Recovery ---
 {
  BrineMatriarch w;
  require(w.state==BossState::Approach && w.x==0 && w.z==-2,"the Matriarch starts in Approach at (0,-2)");
  auto v=viewsAt(0,3.5f);
  for(int i=0;i<60;i++) w.step(v);
  require(w.state==BossState::Telegraph,"Approach ends in Telegraph after 60 ticks");
  require(w.timer==BrineMatriarch::telegraphTicks(w.attack),"telegraph timer matches the chosen attack");
  const BrineAttack first=w.attack;
  for(int i=0;i<BrineMatriarch::telegraphTicks(first);i++) w.step(v);
  require(w.state==BossState::Execute,"telegraph ends in Execute");
  for(int i=0;i<BrineMatriarch::executeTicks(first);i++) w.step(v);
  require(w.state==BossState::Recovery,"execute ends in Recovery");
  for(int i=0;i<BrineMatriarch::recoveryTicks(first);i++) w.step(v);
  require(w.state==BossState::Approach,"recovery ends in Approach");
  // Attack selection never repeats the immediately previous attack.
  BrineAttack last=first;
  for(int k=0;k<12;k++) {
   BrineAttack next=brineSelectAttack(w,v,0,last);
   require(next!=last,"attack selection never repeats the previous attack");
   last=next;
  }
 }
 // --- Salinity Front: the line sweeps in x; the front hits, the gap is safe ---
 {
  BrineMatriarch w;
  forceTelegraph(w,BrineAttack::SalinityFront);
  w.step(viewsAt(0,3.5f)); // telegraph -> Execute, sweep starts at -6
  require(w.state==BossState::Execute && w.sweepX==-6.f,"the front starts at x=-6 on execute entry");
  for(int i=0;i<60;i++) w.step(viewsAt(0,3.5f));
  require(w.elapsed==60 && w.sweepX==0,"the front reaches x=0 at execute tick 60");
  BrineMatriarchEncounter e{BossId::BrineMatriarch,600,350,1};
  auto& w2=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w2,BrineAttack::SalinityFront,59);
  p0.x=0; p0.z=3.5f; // on the front's path at tick 60
  e.step(idle());
  require(w2.impact && p0.health==88,"a player on the front takes 12 when it passes");
  e.step(idle()); // the front has passed (x=0.1); the hit mask gives one hit per sweep
  require(p0.health==88,"the front hits at most once per sweep");
  BrineMatriarchEncounter e2{BossId::BrineMatriarch,600,350,1};
  auto& w3=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w3,BrineAttack::SalinityFront,59);
  q0.x=5; q0.z=3.5f; // ahead of the front at tick 60
  e2.step(idle());
  require(q0.health==100,"a player ahead of the front takes nothing");
  require(w3.damage()==12,"Salinity Front deals 12");
 }
 // --- Undertow Spoon: the whirlpool is marked, drags eggs, and scoops at tick 45 ---
 {
  BrineMatriarch w;
  forceTelegraph(w,BrineAttack::UndertowSpoon);
  require(w.poolX==0 && w.poolZ==3.5f,"the whirlpool is marked at the target");
  w.step(viewsAt(0,3.5f)); // telegraph -> Execute
  require(w.suctionActive(),"the undertow is active during the Undertow Spoon Execute");
  require(w.suctionX==0 && w.suctionZ==3.5f,"the suction point is the whirlpool's center");
  BrineMatriarchEncounter e{BossId::BrineMatriarch,600,350,1};
  auto& w2=e.boss;
  forceExecute(w2,BrineAttack::UndertowSpoon,0);
  auto& egg=e.arena.eggs[0];
  egg.active=true; egg.x=2; egg.z=3.5f; egg.vx=0; egg.vz=0; egg.age=0; egg.owner=0;
  e.step(idle());
  require(egg.vx<0,"the undertow drags a loose egg toward the whirlpool");
  BrineMatriarchEncounter e2{BossId::BrineMatriarch,600,350,1};
  auto& w3=e2.boss; auto& p0=e2.arena.players[0];
  forceExecute(w3,BrineAttack::UndertowSpoon,44);
  p0.x=0; p0.z=3.5f; // at the whirlpool's center
  e2.step(idle());
  require(w3.impact && p0.health==82,"a player in the whirlpool takes 18 when the spoon scoops");
  BrineMatriarchEncounter e3{BossId::BrineMatriarch,600,350,1};
  auto& w4=e3.boss; auto& q0=e3.arena.players[0];
  forceExecute(w4,BrineAttack::UndertowSpoon,44);
  q0.x=4; q0.z=3.5f; // outside the scoop radius
  e3.step(idle());
  require(q0.health==100,"a player outside the whirlpool takes nothing");
  require(w4.damage()==18,"Undertow Spoon deals 18");
  int t=0; for(;t<200 && w.state!=BossState::Recovery;t++) w.step(viewsAt(0,3.5f));
  require(w.state==BossState::Recovery && !w.suctionActive(),"the undertow ends with the execution");
 }
 // --- Floating Islands: islands drift, standing on one stuns for 0 damage ---
 {
  BrineMatriarch w;
  forceTelegraph(w,BrineAttack::FloatingIslands);
  require(w.islandX[0]==-2.5f && w.islandX[1]==0 && w.islandX[2]==2.5f && w.islandZ[0]==3.5f,"the islands appear on the target's line");
  w.step(viewsAt(0,3.5f)); // telegraph -> Execute
  w.step(viewsAt(0,3.5f)); // first Execute tick: the islands drift
  require(w.islandX[1]>0,"the islands drift during the execution");
  require(w.stuns() && !w.poisons() && !w.grabs(),"Floating Islands stuns, never poisons or grabs");
  BrineMatriarchEncounter e{BossId::BrineMatriarch,600,350,1};
  auto& w2=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w2,BrineAttack::FloatingIslands,0);
  p0.x=0; p0.z=3.5f; // on the center island
  e.step(idle());
  require(p0.health==100 && p0.stunTicks>0,"a player on an island is stunned for 0 damage");
  BrineMatriarchEncounter e2{BossId::BrineMatriarch,600,350,1};
  auto& w3=e2.boss; auto& q0=e2.arena.players[0];
  forceExecute(w3,BrineAttack::FloatingIslands,0);
  q0.x=5; q0.z=3.5f; // off the islands
  e2.step(idle());
  require(q0.stunTicks==0,"a player off the islands is not stunned");
  require(w3.damage()==0,"Floating Islands deals 0");
 }
 // --- Encounter: HP scales with the party; eggs damage the boss; defeat ends the fight ---
 {
  BrineMatriarchEncounter solo{BossId::BrineMatriarch,600,350,1};
  require(solo.bossMaxHealth==600,"solo Brine Matriarch has 600 HP");
  RailConductorEncounter ladder{BossId::RailConductor,550,350,1};
  require(ladder.bossMaxHealth==550,"the HP ladder continues: 550 before the Matriarch's 600");
  BrineMatriarchEncounter quad{BossId::BrineMatriarch,600,350,15};
  require(quad.bossMaxHealth==1650,"four-player Brine Matriarch has 1650 HP");
  require(!quad.boss.poisons() && !quad.boss.grabs(),"the Matriarch never poisons or grabs");
  require(!quad.boss.ventPanelAt(0,0),"the Matriarch has no vent mechanic");
  BrineMatriarchEncounter e{BossId::BrineMatriarch,600,350,1};
  e.bossHealth=5; e.boss.x=0; e.boss.z=-2;
  auto& p0=e.arena.players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto fire=idle(); fire[0].fire=true; e.step(fire);
  for(int i=0;i<60 && !e.defeated;i++) e.step(idle());
  require(e.defeated && e.boss.state==BossState::Defeated,"the killing egg defeats the Matriarch");
 }
 // --- The lake: Southbridge Street's east gate leads to Quinsigamond Lake ---
 {
  require(kWorldAreas==12 && kAreas.size()==12,"twelve named areas: the lake joins the expanded chain");
  require(kAreas[static_cast<std::size_t>(AreaId::SouthbridgeStreet)].east==AreaId::QuinsigamondLake,"Southbridge Street's east gate goes to the lake");
  require(kAreas[static_cast<std::size_t>(AreaId::QuinsigamondLake)].west==AreaId::SouthbridgeStreet && kAreas[static_cast<std::size_t>(AreaId::QuinsigamondLake)].east==AreaId::ShrewsburyStreet,"the lake connects Southbridge Street and Shrewsbury Street");
  require(validWorldDefinitions(),"the area definitions are valid and bidirectional");
  DistrictWorld w; w.enter(15);
  w.area=AreaId::SouthbridgeStreet; w.visited|=(1u<<7); w.visits[7]=1;
  w.walkers[0]={6.5f,0.f}; w.gateCooldown=0;
  w.step(idle(),15); // clear the post-enter hold
  auto cross=idle(); cross[0].interact=true; w.step(cross,15);
  require(w.area==AreaId::QuinsigamondLake && w.visits[9]==1 && (w.visited&512u)!=0,"Southbridge east gate leads to Quinsigamond Lake with a persistent visit");
  const unsigned lake=(1u<<static_cast<unsigned>(BossId::BrineMatriarch))|(1u<<static_cast<unsigned>(BossId::OrchardHen)); // C2: the lake bosses are discovered, so their challenge lines show
  const auto lakeText=worldText(w,15,false,false,false,false,false,false,false,false,false,false,false,false,false,0,false,false,false,false,false,false,false,false,false,false,false,false,false,lake);
  require(lakeText.find("Quinsigamond Lake")!=std::string::npos && lakeText.find("four miles")!=std::string::npos && lakeText.find("1857")!=std::string::npos,"lake text names the lake, the four miles, and the 1857 rowing");
  require(lakeText.find("Brine Matriarch tests every bowl's salinity")!=std::string::npos,"lake text names the shallows challenge");
  w.walkers[0]={kLakeShallowsX,kLakeShallowsZ}; require(w.nearLakeShallows(0),"the relocated interaction point is the shallows");
  w.walkers[0]={0.f,0.f}; require(!w.nearLakeShallows(0),"the lake center is not the shallows");
  w.walkers[0]={-6.5f,0.f}; require(!w.nearLakeShallows(0),"the west gate is not the shallows");
  const auto saved=saveWorld(w); DistrictWorld restored;
  require(saved.rfind("RTWORLD 8 ",0)==0,"the world record is version 8");
  require(loadWorld(saved,restored) && saveWorld(restored)==saved && restored.area==AreaId::QuinsigamondLake && restored.visits[9]==1,"RTWORLD 8 round-trips the lake visit");
 }
 // --- World trigger: the shallows on Quinsigamond Lake start the fight ---
 {
  Session s; exploreIn(s,AreaId::QuinsigamondLake,1);
  s.step(idle(),1); // clear the post-enter hold
  s.world.walkers[0].x=kLakeShallowsX; s.world.walkers[0].z=kLakeShallowsZ;
  auto press=idle(); press[0].interact=true;
  s.step(press,1);
  require(!s.regionalActive() && s.shopVisit.active && s.shopVisit.boss==BossId::BrineMatriarch,"the first Square at the shallows steps inside the shop");
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);} s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // walk to the counter, menu, order
  require(s.regionalActive() && s.regional->id()==BossId::BrineMatriarch,"Square at the shallows starts the Brine Matriarch fight");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::BrineMatriarch)].discovered,"the fight marks the Matriarch discovered");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::BrineMatriarch)].encountered,"the fight marks the Matriarch encountered");
  require(bossMapArea(BossId::BrineMatriarch)==AreaId::QuinsigamondLake,"the Matriarch maps to Quinsigamond Lake");
  // C2: the guide carries the discovery mask from bossProgress (the
  // fight above marked this boss discovered), so the challenge line
  // shows through the real derivation, not a bare worldText call.
  const std::string text=s.explorationGuideText(1);
  require(text.find("Brine Matriarch tests every bowl's salinity")!=std::string::npos,"lake text names the shallows challenge");
  const std::string quiet=worldText(s.world,1,false,false,false,false,false,false,false,false,false,false,false,false,false,0,false,false,false,true);
  require(quiet.find("open as Regatta Point Brine Shack")!=std::string::npos && quiet.find("Press Confirm to order")!=std::string::npos,"a beaten Matriarch opens the Regatta Point shop");
 }
 // --- Victory: defeat + liberation + the brine seal; the seal count grows ---
 {
  Session s; exploreIn(s,AreaId::QuinsigamondLake,1);
  require(s.startRegionalFight(BossId::BrineMatriarch,1),"the Brine fight starts");
  resolveIntro(s,1);
  s.regional->setBossHealth(5);
  auto& p0=s.regional->arena().players[0];
  p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  s.regional->setBossPos(0,-2);
  auto fire=idle(); fire[0].fire=true; s.step(fire,1);
  for(int i=0;i<60 && s.regionalActive();i++) s.step(idle(),1);
  require(!s.regionalActive(),"victory ends the fight");
  const auto& rec=s.bossProgress.bosses[static_cast<std::size_t>(BossId::BrineMatriarch)];
  require(rec.defeated && rec.restaurantLiberated && rec.rewardClaimed,"victory records defeat, liberation, and the reward");
  require(sealCount(s.bossProgress)==1,"one seal after the first regional victory");
  const std::string saved=saveBossProgress(s.bossProgress);
  BossProgress loaded{}; require(loadBossProgress(saved,loaded),"RTBOSS round-trips the Matriarch victory");
  require(loaded.bosses[static_cast<std::size_t>(BossId::BrineMatriarch)].defeated,"the loaded record keeps the Matriarch defeated");
  require(sealCount(loaded)==1,"the loaded record keeps one seal");
  // A defeated boss cannot be challenged again.
  Session s2; exploreIn(s2,AreaId::QuinsigamondLake,1);
  s2.bossProgress=s.bossProgress;
  s2.step(idle(),1);
  s2.world.walkers[0].x=kLakeShallowsX; s2.world.walkers[0].z=kLakeShallowsZ;
  auto press=idle(); press[0].interact=true;
  s2.step(press,1);
  require(!s2.regionalActive(),"a beaten Matriarch cannot be challenged again");
 }
 // --- Cinematic: the Matriarch has its own intro, non-lethal like the others ---
 {
  const auto* def=regionalIntroDef(BossId::BrineMatriarch);
  require(def!=nullptr && std::string(def->id)=="brine_matriarch_intro","the Matriarch has an intro def");
  require(std::string(def->trigger)=="regional_entrance" && !def->lethalOnFailure,"the intro is a non-lethal regional entrance");
  require(validCinematicRegistry(),"the cinematic registry validates with the Matriarch intro");
  QteSequence q; q.begin(def->prompts,def->promptCount,false);
  for(int i=0;i<500 && q.state!=QteState::AwaitingInput;i++) q.step(idle(),1);
  require(q.state==QteState::AwaitingInput,"the intro prompt opens");
  const std::string disp=cinematicDisplay(q,*def);
  require(disp.find("THE BRINE MATRIARCH TESTS THE BROTH")!=std::string::npos,"the intro display names the Matriarch");
 }
 std::cout<<"brine-matriarch: ALL GREEN ("<<checks<<" checks)\n";
 return 0;
}
