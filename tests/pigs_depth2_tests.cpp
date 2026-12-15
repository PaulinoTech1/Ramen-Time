// Pigs depth pass 2 (dual PR train 2026-12-10): optional reads
// optional on every surface that names a pig, not only at the shop
// counter. The three pigs guard west gates (Kelley/Canal/Common),
// so the locked-gate approach prompt, the guide direction, the map
// guarded-gate annotation, and the arrival warning all named a pig
// defeat as a mandatory step with no optional clause, although the
// route planner reroutes around them and no seal hangs on any pig.
// The wipe-retry offer likewise read as a standing obligation.
// Surfaces audited: 3 pig gate guards x discovered/undiscovered,
// guide direction (origin guard, alternative-route guard, arrival
// guard), map annotation + arrival warning, gate approach prompt
// (locked, Market-bound, open-gate arrival), wipe retry (offer and
// armed), rematch dialogue. Regional guards keep the mandatory
// wording byte-identical; undiscovered pigs stay unnamed (C2), the
// optional clause names no boss, shop, or bowl, matching the shop
// prompt precedent from pig depth pass 1.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/boss_dialogue.h"
static int checks{};
static void require(bool ok,const char* what){checks++;if(!ok){std::cout<<"FAIL: "<<what<<"\n";std::exit(1);}}
using namespace ramen;
static bool has(const std::string& s,const std::string& sub){return s.find(sub)!=std::string::npos;}
static Session atGate(AreaId area,BossId guard,bool discovered){
 Session s;
 s.world.area=area;
 s.world.visited=(1u<<12)-1;
 s.world.walkers[0].x=-3.5f; s.world.walkers[0].z=0.f; // west-gate approach
 s.bossProgress.bosses[static_cast<std::size_t>(guard)].discovered=discovered;
 return s;
}
int main(){
 const BossId pigs[3]={BossId::ChashuEmperor,BossId::TonkotsuTitan,BossId::TruffleTyrant};
 const AreaId homes[3]={AreaId::KelleySquare,AreaId::Canal,AreaId::WorcesterCommon};
 // 1. Locked-gate approach prompt: pig guard reads optional,
 //    discovered or not; undiscovered stays unnamed. RT-13 grid: only
 //    the Chashu Emperor and Tonkotsu Titan still guard a gate; the
 //    Common has no west gate, so the Truffle Tyrant guards none (its
 //    guard role is Boss's call; pinned below as it stands).
 for(int p=0;p<2;p++){
  for(bool disc:{false,true}){
   Session s=atGate(homes[p],pigs[p],disc);
   const std::string line=s.gatePromptLines(1);
   require(has(line,"[LOCKED GATE]"),"pig west gate reads locked on approach");
   require(has(line,"optional"),"pig locked-gate prompt states the challenge is optional");
   require(has(line,"no seal"),"pig locked-gate prompt states no seal hangs on it");
   if(!disc) require(!has(line,bossShortName(pigs[p])),"undiscovered pig guard stays unnamed at the gate");
  }
 }
 {
  Session t=atGate(AreaId::WorcesterCommon,BossId::TruffleTyrant,true);
  require(!has(t.gatePromptLines(1),"[LOCKED GATE]"),"RT-13 grid: no locked west gate in the Common (the Truffle Tyrant guards nothing)");
 }
 // In-disc locked-gate prompt (gateLine via refreshed guard state).
 for(int p=0;p<2;p++){
  Session s=atGate(homes[p],pigs[p],true);
  s.world.walkers[0].x=-6.f; s.world.walkers[0].z=0.f;
  s.refreshGateGuards();
  const std::string line=s.gatePromptLines(1);
  // Kelley west leads to Canal: the Tier A street line names the
  // guard. Canal west leads back to the Market: the locked line
  // keeps the generic guard and names the Collect way home.
  if(p==0) require(has(line,"The Chashu Emperor guards the west street to Canal District"),"in-disc prompt names the pig guard");
  else require(has(line,"[LOCKED GATE] A boss guards the west gate"),"in-disc Market-bound prompt keeps the locked guard line");
  require(has(line,"optional")&&has(line,"no seal"),"in-disc pig prompt reads optional");
 }
 // Regional guard keeps mandatory wording, no optional clause.
 {
  Session s;
  s.world.area=AreaId::Canal; s.world.visited=(1u<<12)-1;
  s.world.walkers[0].x=3.5f; s.world.walkers[0].z=0.f; // east-gate approach, Kettle Warden
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered=true;
  const std::string line=s.gatePromptLines(1);
  require(has(line,"Defeat the Kettle Warden to open the east gate."),"regional locked gate keeps mandatory wording");
  require(!has(line,"optional"),"regional locked gate never says optional");
 }
 // 2. Guide direction: the Canal pocket's only planner routes name
 //    the Titan; the direction must not read as a required step.
 {
  Session s=atGate(AreaId::Canal,BossId::TonkotsuTitan,true);
  const std::string dir=s.firstGateDirection(AreaId::Market);
  require(has(dir,"Tonkotsu Titan"),"direction names the discovered Titan guard");
  require(has(dir,"optional"),"direction states the pig challenge is optional");
  require(has(dir,"no seal"),"direction states no seal hangs on the pig");
  Session u=atGate(AreaId::Canal,BossId::TonkotsuTitan,false);
  const std::string udir=u.firstGateDirection(AreaId::Market);
  require(has(udir,"optional")&&has(udir,"no seal"),"undiscovered pig direction still reads optional");
  require(!has(udir,"Tonkotsu"),"undiscovered pig direction stays unnamed");
 }
 // Arrival guard: Market east into the Titan's Canal.
 {
  Session s; s.world.area=AreaId::Market; s.world.visited=(1u<<12)-1;
  const std::string dir=s.firstGateDirection(AreaId::Canal);
  require(has(dir,"A boss waits just inside"),"arrival warning still warns");
  require(has(dir,"optional")&&has(dir,"no seal"),"pig arrival warning reads optional");
  Session r; r.world.area=AreaId::Market; r.world.visited=(1u<<12)-1;
  const std::string rdir=r.firstGateDirection(AreaId::PortlandStreet);
  require(has(rdir,"A boss waits just inside")&&!has(rdir,"optional"),"regional arrival warning never says optional");
 }
 // Open-gate prompt arrival warning: Market east gate approach.
 {
  Session s; s.world.area=AreaId::Market; s.world.visited=(1u<<12)-1;
  s.world.walkers[0].x=3.5f; s.world.walkers[0].z=0.f;
  const std::string line=s.gatePromptLines(1);
  require(has(line,"A boss waits just inside"),"open-gate prompt warns of the boss inside");
  require(has(line,"optional")&&has(line,"no seal"),"open-gate pig arrival reads optional");
 }
 // 3. Map: guarded-gate annotation and arrival warning.
 {
  Session s=atGate(AreaId::KelleySquare,BossId::ChashuEmperor,true);
  s.world.visited=(1u<<static_cast<unsigned>(AreaId::KelleySquare))|(1u<<static_cast<unsigned>(AreaId::Canal));
  const std::string m=mapText(s.world,s.bossProgress,AreaId::Canal);
  require(has(m,"Guarded gate:"),"map annotates the pig-guarded hop");
  require(has(m,"optional")&&has(m,"no seal"),"map pig annotation reads optional");
  require(has(m,"A boss waits just inside the next district"),"map arrival warning still warns");
  // Regional annotation unchanged.
  Session r; r.world.area=AreaId::Canal; r.world.visited=(1u<<12)-1;
  r.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered=true;
  const std::string rm=mapText(r.world,r.bossProgress,AreaId::KelleySquare);
  require(has(rm,"Guarded gate: defeat the Kettle Warden first; it guards the east gate in Canal District."),
          "regional map annotation byte-identical");
 }
 // 4. Wipe retry: a pig wipe offer names the walk-away.
 for(BossId pig:pigs){
  Session s; s.regionalWipeRetry=pig;
  const std::string offer=s.regionalWipeRetryLine(1);
  require(has(offer,"Press Confirm to retry"),"pig wipe offer keeps the retry action");
  require(has(offer,"optional"),"pig wipe offer states the challenge is optional");
  s.regionalWipeRetryArmed=true;
  const std::string armed=s.regionalWipeRetryLine(1);
  require(has(armed,"optional"),"armed pig retry still reads optional");
 }
 {
  Session s; s.regionalWipeRetry=BossId::KettleWarden;
  require(!has(s.regionalWipeRetryLine(1),"optional"),"regional wipe offer never says optional");
 }
 // 5. Rematch dialogue: no pig line claims a seal. The Chashu
 //    imperial stamp is a stamp, not a seal-count claim.
 for(BossId pig:pigs){
  const std::string line=bossRematchLine(pig);
  require(!has(line,"the seal is warm"),"pig rematch line makes no seal claim");
 }
 require(has(bossRematchLine(BossId::ChashuEmperor),"imperial stamp"),"chashu rematch names the imperial stamp");
 std::cout<<"pigs_depth2 tests: "<<checks<<" checks passed\n";
 return 0;
}
