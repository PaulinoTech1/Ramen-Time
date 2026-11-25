// Broth Walkers (Boss directive 2026-11-07): the rare Dead City
// filming-location encounter. Tests cover the directive's Section 15
// list: eligibility, filming-location assignment, rarity, daily cap,
// cooldown, determinism, pedestrian movement, no hostility, no combat,
// dialogue variation, interaction, offscreen resolution, return to
// normal, four-player consistency, pause/save behavior, no repeated
// rewards, cleanup, and Session integration (the player can encounter it
// during exploration; dialogue strings alone do not count).
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include "gameplay/session.h"
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"broth walkers assertion failed: "<<message<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
Inputs idle() { Inputs in{}; for(auto& p:in) p.connected=true; return in; }
// Find a day whose deterministic roll spawns in the given district.
int spawningDay(AreaId area,int visits,int fromDay=1) {
 for(int d=fromDay;d<fromDay+1000;d++) if(BrothWalkers::spawnRoll(d,area,visits)<BrothWalkers::kSpawnChance) return d;
 return -1;
}
std::array<WorldWalker,12> walkersAt(float x,float z) {
 std::array<WorldWalker,12> w{};
 for(auto& p:w) { p.x=x; p.z=z; }
 return w;
}
void forceSpawn(BrothWalkers& b,AreaId area,int visits=1) {
 const int day=spawningDay(area,visits);
 require(day>0,"a spawning day exists within 1000 days");
 require(b.maybeSpawn(area,day,visits,false),"forced spawn succeeds");
 require(b.stage==BrothWalkerStage::Shuffling && b.district==area,"spawn lands in Shuffling in the right district");
}
void stepN(BrothWalkers& b,int n,const std::array<WorldWalker,12>& w=walkersAt(0,0),unsigned presence=15) {
 for(int i=0;i<n;i++) { b.step(w,presence); b.stepInteraction(); }
}
}
int main() {
 { // Nine-area builds used 9 as their no-area sentinel.
  const std::string payload="0 9 0 0 0 0 0 0.000000 0.000000 0.010000 1 1 0 0 9 -1";
  BrothWalkers old;
  require(loadBrothWalkers("RTBROTH 1 "+std::to_string(mealHash(payload))+"\n"+payload,old),"legacy nine-area inactive record migrates");
  require(old.district==AreaId::Count && old.lastRollArea==AreaId::Count,"legacy no-area values remain no-area, never the lake");
 }
 // --- Dialogue: six variations, all broth, none brains ---
 {
  require(std::string(brothWalkerLine(0))=="Brooooooth...","the signature line is exact");
  bool seen[6]{};
  for(int i=0;i<6;i++) {
   const std::string line=brothWalkerLine(i);
   require(!line.empty(),"every dialogue id has a line");
   // Collapse runs of repeated letters ("Brooooooth" -> "broth") so the
   // drawn-out delivery still reads as the word broth.
   std::string collapsed;
   for(char c:line) { const char l=static_cast<char>(std::tolower(static_cast<unsigned char>(c))); if(collapsed.empty() || collapsed.back()!=l) collapsed+=l; }
   require(collapsed.find("broth")!=std::string::npos,"every walker line says broth");
   require(collapsed.find("brain")==std::string::npos,"no walker line asks for brains");
   seen[i]=true;
  }
  for(bool s:seen) require(s,"all six dialogue ids exist");
  require(std::string(brothWalkerLine(99))=="Brrrrrooooooth...","an out-of-range id falls back to a valid line, never garbage");
 }
 // --- Eligibility: only modeled filming-location districts ---
 {
  require(BrothWalkers::eligibleDistrict(AreaId::NorwichStreet),"Norwich Street is eligible: filmed May 2024");
  require(BrothWalkers::eligibleDistrict(AreaId::PortlandStreet),"Portland Street is eligible: filmed 2024 and December 2025");
  for(int i=0;i<static_cast<int>(AreaId::Count);i++) {
   const auto a=static_cast<AreaId>(i);
   if(a==AreaId::NorwichStreet || a==AreaId::PortlandStreet) continue;
   require(!BrothWalkers::eligibleDistrict(a),"no other district is eligible, including Technocopia interiors");
  }
 }
 // --- Determinism and rarity of the spawn roll ---
 {
  require(BrothWalkers::spawnRoll(7,AreaId::NorwichStreet,3)==BrothWalkers::spawnRoll(7,AreaId::NorwichStreet,3),"same day, area, and visits give the same roll");
  for(int d=1;d<=50;d++) { const int r=BrothWalkers::spawnRoll(d,AreaId::NorwichStreet,1); require(r>=0 && r<100,"the roll is always 0-99"); }
  int hits=0;
  for(int d=1;d<=1000;d++) if(BrothWalkers::spawnRoll(d,AreaId::NorwichStreet,d)<BrothWalkers::kSpawnChance) hits++;
  require(hits>=40 && hits<=120,"about 8% of days spawn: rare, not every visit");
 }
 // --- Spawn guards: blocked, wrong district, daily cap, one roll per visit ---
 {
  BrothWalkers b;
  require(!b.maybeSpawn(AreaId::NorwichStreet,1,1,true),"no spawn while a cinematic, boss, or scene is active");
  require(!b.maybeSpawn(AreaId::Market,1,1,false),"no spawn outside a filming-location district");
  require(!b.maybeSpawn(AreaId::TechnocopiaLobby,1,1,false),"never spawn in Technocopia");
  const int day=spawningDay(AreaId::NorwichStreet,1);
  require(b.maybeSpawn(AreaId::NorwichStreet,day,1,false),"the spawn fires on a spawning day");
  require(b.totalEvents==1 && b.lastEventDay==day,"the event day is recorded");
  require(!b.maybeSpawn(AreaId::NorwichStreet,day,2,false),"no second event on the same in-game day");
  BrothWalkers c;
  int dullDay=-1;
  for(int d=1;d<1000;d++) if(BrothWalkers::spawnRoll(d,AreaId::NorwichStreet,1)>=BrothWalkers::kSpawnChance) { dullDay=d; break; }
  require(dullDay>0,"a non-spawning day exists");
  require(!c.maybeSpawn(AreaId::NorwichStreet,dullDay,1,false),"a dull day does not spawn");
  require(c.lastRollArea==AreaId::NorwichStreet && c.lastRollVisit==1,"the roll is recorded even when it fails");
  require(!c.maybeSpawn(AreaId::NorwichStreet,dullDay,1,false),"no re-roll within the same visit");
  const int later=spawningDay(AreaId::PortlandStreet,2);
  require(c.maybeSpawn(AreaId::PortlandStreet,later,2,false),"a new visit re-rolls and can spawn");
  BrothWalkers e; e.lastEventDay=day;
  require(!e.maybeSpawn(AreaId::NorwichStreet,day,1,false),"the daily cap blocks a second event on the same in-game day");
 }
 // --- Interaction: shuffle, ask, feed, return to normal ---
 {
  BrothWalkers b; forceSpawn(b,AreaId::NorwichStreet);
  const float x0=b.walker.x,z0=b.walker.z;
  require(b.walker.hunched && b.walker.armsRaised && b.walker.speed<0.02f,"the walker shuffles hunched, arms raised, slowly");
  require(!b.nearWalker(walkersAt(0,0),0),"a distant player cannot interact");
  auto near=walkersAt(b.walker.x,b.walker.z);
  require(b.nearWalker(near,0),"a player standing with the walker can interact");
  require(b.text(15).find("BROTH WALKER:")!=std::string::npos && b.text(15).find(brothWalkerLine(b.walker.dialogueId))!=std::string::npos,"the shuffling walker says its line");
  require(b.interact(0,15),"Square starts the interaction");
  require(b.stage==BrothWalkerStage::PlayerInteraction,"the interaction stage is entered");
  const auto dialogue=b.text(15);
  require(dialogue.find("You guys okay?")!=std::string::npos,"the player asks if they are okay");
  require(dialogue.find("Need... broth...")!=std::string::npos,"the walker asks for broth, not brains");
  require(dialogue.find("They haven't eaten.")!=std::string::npos,"the employee explains the mundane truth");
  require(!b.interact(1,15),"a second player cannot start a second interaction");
  // The walker shuffles toward the player while asking: slow, bounded.
  {
   BrothWalkers m; forceSpawn(m,AreaId::NorwichStreet);
   auto w=walkersAt(0,0);
   const float d0=std::sqrt((w[0].x-m.walker.x)*(w[0].x-m.walker.x)+(w[0].z-m.walker.z)*(w[0].z-m.walker.z));
   stepN(m,10,w,15);
   const float d1=std::sqrt((w[0].x-m.walker.x)*(w[0].x-m.walker.x)+(w[0].z-m.walker.z)*(w[0].z-m.walker.z));
   require(d1<d0,"the walker shuffles toward the player");
   require(d0-d1<=0.15f,"the shuffle is slow: at most ~0.01 units per tick");
   require(m.walker.x>=-7.f && m.walker.x<=7.f && m.walker.z>=-9.28f && m.walker.z<=9.28f,"the walker stays in the district");
   (void)x0; (void)z0;
  }
  stepN(b,240,near,15);
  require(b.stage==BrothWalkerStage::Fed && b.fedCount==1,"the bowl is shared once and the walker is fed");
  require(!b.walker.hunched && !b.walker.armsRaised && b.walker.speed==0.04f,"posture and speed return to ordinary pedestrian values");
  const auto fed=b.text(15);
  require(fed.find("Oh, thanks.")!=std::string::npos && fed.find("Yeah. I skipped lunch.")!=std::string::npos,"the fed walker thanks the player and names the mundane cause");
  require(!b.interact(0,15),"a fed walker cannot be fed again: no duplicate rewards");
  stepN(b,120,near,15);
  require(b.stage==BrothWalkerStage::NormalPedestrian,"the fed walker becomes an ordinary pedestrian");
  stepN(b,400,near,15);
  require(!b.active() && b.stage==BrothWalkerStage::Inactive,"the encounter cleans up and the walker despawns");
  require(b.totalEvents==1 && b.fedCount==1,"exactly one event, fed exactly once");
 }
 // --- Ignored: offscreen resolution, no punishment ---
 // The player stands in the far corner, out of asking range, for the
 // whole 600 ticks: the walker never gets close enough to switch to
 // BrothRequest, so the ignore timer runs out uninterrupted.
 {
  BrothWalkers b; forceSpawn(b,AreaId::NorwichStreet);
  auto far=walkersAt(7,9.28f);
  stepN(b,600,far,15);
  require(b.stage==BrothWalkerStage::OffscreenResolution && b.resolved,"600 ticks ignored resolves offscreen");
  require(b.fedCount==0,"ignoring the walker grants nothing and punishes nothing");
  stepN(b,301,far,15);
  require(!b.active(),"the offscreen resolution cleans up");
 }
 // --- Leaving the district resolves offscreen, never follows the party ---
 {
  BrothWalkers b; forceSpawn(b,AreaId::NorwichStreet);
  b.leaveDistrict();
  require(b.stage==BrothWalkerStage::OffscreenResolution,"leaving the district resolves offscreen");
  BrothWalkers c; forceSpawn(c,AreaId::NorwichStreet);
  c.leaveDistrict(); c.leaveDistrict();
  require(c.stage==BrothWalkerStage::OffscreenResolution,"leaving twice does not reset the resolution timer");
 }
 // --- Four players share one encounter ---
 {
  BrothWalkers b; forceSpawn(b,AreaId::PortlandStreet);
  auto near=walkersAt(b.walker.x,b.walker.z);
  require(b.interact(1,15),"player 2 can initiate");
  require(b.text(15).find("PLAYER 2")!=std::string::npos,"the dialogue names the initiating player");
  stepN(b,240,near,15);
  require(b.fedCount==1,"one bowl for the whole party, never four");
 }
 // --- Save and restore: RTBROTH 1, exact roundtrip, safe failures ---
 {
  BrothWalkers b; forceSpawn(b,AreaId::NorwichStreet);
  b.interact(0,15);
  const auto saved=saveBrothWalkers(b);
  require(saved.rfind("RTBROTH 2 ",0)==0,"the record is version 2 with stable no-area sentinels");
  BrothWalkers restored;
  require(loadBrothWalkers(saved,restored) && saveBrothWalkers(restored)==saved,"RTBROTH roundtrip is exact");
  require(restored.stage==BrothWalkerStage::PlayerInteraction && restored.activePlayer==0,"an open interaction restores with PLAYER 1 resuming it");
  const auto before=saveBrothWalkers(restored);
  require(!loadBrothWalkers("RTBROTH 1 0\n0",restored),"a corrupt record is rejected");
  require(saveBrothWalkers(restored)==before,"a rejected load preserves state");
  require(!loadBrothWalkers("",restored) && !loadBrothWalkers(std::string(1025,'x'),restored),"empty and oversized records are rejected");
  BrothWalkers d; forceSpawn(d,AreaId::PortlandStreet);
  stepN(d,1000,walkersAt(-7,-9.28f),15);
  require(!d.active(),"a finished event saves as inactive");
  const auto done=saveBrothWalkers(d);
  BrothWalkers back;
  require(loadBrothWalkers(done,back) && !back.active(),"a finished event restores as inactive");
 }
 // --- Session integration: the encounter happens during exploration ---
 {
  Session s;
  s.opening.stage=OpeningStage::Fight;
  s.progress.beginRun(RunKind::Opening);
  s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(15);
  s.meal.beginFight();
  s.progress.result=RunResult::Victory;
  s.world.enter(15);
  s.world.area=AreaId::NorwichStreet;
  const int day=spawningDay(AreaId::NorwichStreet,0);
  require(day>0,"a spawning day exists for a fresh Norwich visit");
  s.clock.day=day;
  auto in=idle();
  s.step(in,15);
  require(s.brothWalkers.active() && s.brothWalkers.district==AreaId::NorwichStreet,"walking into Norwich Street on a spawning day starts the encounter");
  require(s.ambientText.find("BROTH WALKER:")!=std::string::npos,"the spawn announces itself in the ambient text");
  require(!s.regionalActive(),"the encounter never starts a fight");
  require(sealCount(s.bossProgress)==0,"the encounter never touches boss progression");
  // Walk up to the walker and press Square.
  s.world.walkers[0]={s.brothWalkers.walker.x,s.brothWalkers.walker.z};
  s.step(idle(),15);
  in=idle(); in[0].interact=true;
  s.step(in,15);
  require(s.brothWalkers.stage==BrothWalkerStage::PlayerInteraction,"Square near the walker starts the interaction in Session");
  require(s.ambientText.find("They haven't eaten.")!=std::string::npos,"the Session interaction shows the employee's explanation");
  for(int i=0;i<250;i++) s.step(idle(),15);
  require(s.brothWalkers.stage==BrothWalkerStage::Fed || s.brothWalkers.stage==BrothWalkerStage::NormalPedestrian || !s.brothWalkers.active(),"the Session interaction resolves to fed");
  require(s.brothWalkers.fedCount==1,"the Session encounter feeds exactly once");
  // A fresh day in Portland can roll again; the same day cannot.
  Session t;
  t.opening.stage=OpeningStage::Fight;
  t.progress.beginRun(RunKind::Opening);
  t.arena=makeOpeningFight(); t.applyBuilds(); t.arena.setPresence(15);
  t.meal.beginFight();
  t.progress.result=RunResult::Victory;
  t.world.enter(15);
  t.world.area=AreaId::PortlandStreet;
  t.clock.day=day;
  t.step(idle(),15);
  const bool portlandRolls=BrothWalkers::spawnRoll(day,AreaId::PortlandStreet,0)<BrothWalkers::kSpawnChance;
  require(t.brothWalkers.active()==portlandRolls,"Portland rolls its own spawn independently of Norwich on the same day");
  // Save/restore through Session.
  t.beginBrothWalkersRestore();
  require(!t.brothWalkers.active(),"beginBrothWalkersRestore resets the encounter");
  const auto rec=saveBrothWalkers(s.brothWalkers);
  require(t.restoreBrothWalkers(rec),"a Session broth record restores");
  require(saveBrothWalkers(t.brothWalkers)==rec,"the restored Session record roundtrips");
 }
 std::cout<<"broth_walkers_tests: "<<checks<<" checks passed\n";
 return 0;
}
