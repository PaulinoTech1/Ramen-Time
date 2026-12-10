// NPC schedules depth: every windowed named NPC (9 roster + 4 Southbridge
// locals) audited across all 24 hours. Presence derivation, away text with
// the return hour, evidence-chain overlap, and the guide prompt at an
// absent NPC's spot (never a silent vanish, never a talk prompt for
// someone who is not there).
#include "../gameplay/session.h"
#include <cstdlib>
#include <iostream>
#include <set>
#include <string>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"npc-schedules assertion failed: "<<message<<"\n"; std::exit(1); } }
bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
std::string hourText(int h) { return (h<10?"0":"")+std::to_string(h)+":00"; }
}
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,int hour,float x,float z) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(15);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(15);
 s.world.area=area;
 s.clock.day=1; s.clock.minuteOfDay=hour*60; s.clock.tickInMinute=0;
 s.world.walkers[0].x=x; s.world.walkers[0].z=z;
 s.step(idle(),15); // refresh presence from the clock
 s.world.walkers[0].x=x; s.world.walkers[0].z=z;
}
int main() {
 // --- All 13 windowed NPCs x 24 hours: sane windows, distinct names ---
 std::set<std::string> names;
 for(const auto& def:kNpcDefs) {
  require(def.startHour>=0 && def.startHour<def.endHour && def.endHour<=24,"roster window sane");
  require(names.insert(def.name).second,"roster names distinct");
 }
 for(const auto& def:kSouthbridgeNpcDefs) {
  require(def.startHour>=0 && def.startHour<def.endHour && def.endHour<=24,"Southbridge window sane");
  require(names.insert(def.name).second,"Southbridge names distinct from roster");
 }
 require(names.size()==13,"13 windowed named NPCs audited");
 // Geno keeps the counter around the clock; he is never away.
 require(npcDef(NpcId::Geno).startHour==0 && npcDef(NpcId::Geno).endHour==24,"Geno present 0-24");
 // --- Presence derivation and away text agree at every hour ---
 for(int h=0;h<24;h++) {
  WorldClock clock; clock.minuteOfDay=h*60;
  NpcRoster roster; roster.step(clock,AreaId::Market);
  SouthbridgeNpcs locals; locals.step(clock,AreaId::SouthbridgeStreet);
  for(int i=0;i<kNpcCount;i++) {
   const auto& def=kNpcDefs[static_cast<std::size_t>(i)];
   const bool inWindow=hourWindowPresent(def.startHour,def.endHour,h);
   require(inWindow==(h>=def.startHour && h<def.endHour),"roster window derivation");
   if(def.area==AreaId::Market) require(roster.present(static_cast<NpcId>(i))==inWindow,"roster presence matches window in area");
   const std::string away=scheduleAwayText(def.name,def.startHour,def.endHour,h);
   require(away.empty()==inWindow,"roster away text empty exactly when present");
   if(!inWindow) {
    require(contains(away,def.name),"away text names the NPC");
    require(contains(away,hourText(def.startHour).c_str()),"away text states the return hour");
    require(contains(away,h<def.startHour?"Back at":"Back tomorrow at"),"away text states today vs tomorrow");
   }
  }
  for(int i=0;i<kSouthbridgeNpcCount;i++) {
   const auto& def=kSouthbridgeNpcDefs[static_cast<std::size_t>(i)];
   const bool inWindow=hourWindowPresent(def.startHour,def.endHour,h);
   require(locals.present(static_cast<SouthbridgeNpcId>(i))==inWindow,"Southbridge presence matches window in area");
   const std::string away=scheduleAwayText(def.name,def.startHour,def.endHour,h);
   require(away.empty()==inWindow,"Southbridge away text empty exactly when present");
   if(!inWindow) {
    require(contains(away,def.name),"away text names the local");
    require(contains(away,hourText(def.startHour).c_str()),"away text states the return hour");
    require(contains(away,h<def.startHour?"Back at":"Back tomorrow at"),"away text states today vs tomorrow");
   }
  }
 }
 // --- Evidence chain: Dev, Rosa, Tomas share reachable hours ---
 {
  int overlap=0;
  for(int h=0;h<24;h++) {
   const auto& dev=npcDef(NpcId::TiredEmployee);
   const auto& rosa=southbridgeNpcDef(SouthbridgeNpcId::RosaFormer);
   const auto& tomas=southbridgeNpcDef(SouthbridgeNpcId::TomasLineCook);
   if(hourWindowPresent(dev.startHour,dev.endHour,h) && hourWindowPresent(rosa.startHour,rosa.endHour,h) && hourWindowPresent(tomas.startHour,tomas.endHour,h)) overlap++;
  }
  require(overlap==3,"evidence chain overlaps 11:00-14:00, completable in one day");
 }
 // --- Guide prompt at an absent NPC's spot: away line, no talk prompt ---
 {
  Session s; const auto& rosa=southbridgeNpcDef(SouthbridgeNpcId::RosaFormer);
  exploreIn(s,AreaId::SouthbridgeStreet,9,rosa.x,rosa.z);
  const std::string prompt=s.npcPromptLines(1);
  require(contains(prompt,"Rosa (former Vance's cook) is not here now. Back at 10:00."),"Rosa away line before her window");
  require(!contains(prompt,"Press Confirm to talk to Rosa"),"no talk prompt for absent Rosa");
 }
 {
  Session s; const auto& rosa=southbridgeNpcDef(SouthbridgeNpcId::RosaFormer);
  exploreIn(s,AreaId::SouthbridgeStreet,19,rosa.x,rosa.z);
  const std::string prompt=s.npcPromptLines(1);
  require(contains(prompt,"Back tomorrow at 10:00."),"Rosa away line after her window names tomorrow");
  require(!contains(prompt,"Press Confirm to talk to Rosa"),"no talk prompt for absent Rosa in the evening");
 }
 {
  Session s; const auto& rosa=southbridgeNpcDef(SouthbridgeNpcId::RosaFormer);
  exploreIn(s,AreaId::SouthbridgeStreet,12,rosa.x,rosa.z);
  const std::string prompt=s.npcPromptLines(1);
  require(contains(prompt,"Press Confirm to talk to Rosa"),"talk prompt when Rosa is present");
  require(!contains(prompt,"is not here now"),"no away line when Rosa is present");
 }
 {
  // Silas stands inside the Market east-gate zone, where the gate wins
  // the press and the prompt; Priya's Canal spot is clear of gates.
  Session s; const auto& priya=npcDef(NpcId::ConditionalFriend);
  exploreIn(s,AreaId::Canal,6,priya.x,priya.z);
  const std::string prompt=s.npcPromptLines(1);
  require(contains(prompt,"Priya (Conditional Friend) is not here now. Back at 11:00."),"Priya away line before her window");
  require(!contains(prompt,"Press Confirm to talk to Priya"),"no talk prompt for absent Priya");
 }
 {
  Session s; const auto& abernathy=npcDef(NpcId::StubbornRegular);
  exploreIn(s,AreaId::Market,13,abernathy.x,abernathy.z);
  const std::string prompt=s.npcPromptLines(1);
  require(contains(prompt,"Mr. Abernathy (Stubborn Regular) is not here now. Back tomorrow at 07:00."),"Abernathy away line after his morning window");
 }
 std::cout<<"npc_schedules: "<<checks<<" checks passed\n";
 return 0;
}
