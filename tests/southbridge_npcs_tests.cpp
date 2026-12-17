// Southbridge Street locals tests (Historical Worcester M6).
#include "../gameplay/southbridge_npcs.h"
#include "../gameplay/session.h"
#include <cstdlib>
#include <iostream>
#include <string>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"southbridge-npcs assertion failed: "<<message<<"\n"; std::exit(1); } }
bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
float dist2(float x1,float z1,float x2,float z2) { const float dx=x1-x2,dz=z1-z2; return dx*dx+dz*dz; }
}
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
static void talkTo(Session& s,float x,float z) {
 s.world.walkers[0].x=x; s.world.walkers[0].z=z;
 // D18: Confirm on a paged line turns the page; these talks test the next line, so the last one has run out.
 if(s.ambientPaging()) { s.ambientText.clear(); s.ambientTextTicks=0; }
 auto talk=idle(); talk[0].interact=true; s.step(talk,15);
 for(int i=0;i<5;i++) s.step(idle(),15); // release the button, clear the hold
}
int main() {
 // --- The roster: four locals, sane hours, distinct spots ---
 require(kSouthbridgeNpcCount==4,"four Southbridge locals");
 require(southbridgeNpcDef(SouthbridgeNpcId::JuneCook).x==-2.5f && southbridgeNpcDef(SouthbridgeNpcId::JuneCook).z==-2.f,"June cooks by the diner, west-center");
 require(southbridgeNpcDef(SouthbridgeNpcId::RosaFormer).x==2.5f && southbridgeNpcDef(SouthbridgeNpcId::RosaFormer).z==-2.f,"Rosa stands east-center");
 require(southbridgeNpcDef(SouthbridgeNpcId::TomasLineCook).x==-4.f && southbridgeNpcDef(SouthbridgeNpcId::TomasLineCook).z==1.f,"Tomas takes his break on the diner's south side");
 require(southbridgeNpcDef(SouthbridgeNpcId::EddieRegular).x==4.f && southbridgeNpcDef(SouthbridgeNpcId::EddieRegular).z==1.f,"Eddie holds court on Betty's south side");
 for(int i=0;i<4;i++) {
  const auto& def=kSouthbridgeNpcDefs[static_cast<std::size_t>(i)];
  require(def.startHour>=0 && def.startHour<def.endHour && def.endHour<=24,"every local has a sane presence window");
  require(def.x>=-6.5f && def.x<=6.5f && def.z>=-3.5f && def.z<=3.5f,"every local stands inside the street");
  require(def.lines[0]!=nullptr && def.lines[1]!=nullptr && def.lines[2]!=nullptr && def.lines[3]!=nullptr,"every local has four lines");
 }
 // --- Every local stands clear of the landmark triggers (radius 2) ---
 for(int i=0;i<4;i++) {
  const auto& def=kSouthbridgeNpcDefs[static_cast<std::size_t>(i)];
  require(dist2(def.x,def.z,kMissRamenX,kMissRamenZ)>4.f,"no local is inside the Miss Ramen trigger");
  require(dist2(def.x,def.z,kTotalityWallX,kTotalityWallZ)>4.f,"no local is inside the Totality wall trigger");
  require(dist2(def.x,def.z,kHurricaneBettysX,kHurricaneBettysZ)>4.f,"no local is inside the Betty's trigger");
 }
 // --- Presence follows the schedule and the area ---
 {
  SouthbridgeNpcs s; WorldClock clock;
  clock.minuteOfDay=6*60; s.step(clock,AreaId::SouthbridgeStreet);
  require(!s.present(SouthbridgeNpcId::JuneCook),"June is not in before 07:00");
  clock.minuteOfDay=7*60; s.step(clock,AreaId::SouthbridgeStreet);
  require(s.present(SouthbridgeNpcId::JuneCook),"June is present at 07:00");
  require(!s.present(SouthbridgeNpcId::RosaFormer),"Rosa starts at 10:00");
  require(!s.present(SouthbridgeNpcId::TomasLineCook),"Tomas starts at 11:00");
  require(!s.present(SouthbridgeNpcId::EddieRegular),"Eddie starts at 12:00");
  clock.minuteOfDay=12*60; s.step(clock,AreaId::SouthbridgeStreet);
  require(s.present(SouthbridgeNpcId::JuneCook) && s.present(SouthbridgeNpcId::RosaFormer) && s.present(SouthbridgeNpcId::TomasLineCook) && s.present(SouthbridgeNpcId::EddieRegular),"all four locals are present at noon");
  clock.minuteOfDay=14*60; s.step(clock,AreaId::SouthbridgeStreet);
  require(!s.present(SouthbridgeNpcId::TomasLineCook),"Tomas's lunch break ends at 14:00");
  require(s.present(SouthbridgeNpcId::EddieRegular),"Eddie is still present at 14:00");
  clock.minuteOfDay=19*60; s.step(clock,AreaId::SouthbridgeStreet);
  require(!s.present(SouthbridgeNpcId::JuneCook) && !s.present(SouthbridgeNpcId::RosaFormer),"June and Rosa are gone by 19:00");
  require(s.present(SouthbridgeNpcId::EddieRegular),"Eddie stays until 20:00");
  clock.minuteOfDay=12*60; s.step(clock,AreaId::Market);
  require(!s.present(SouthbridgeNpcId::JuneCook) && !s.present(SouthbridgeNpcId::EddieRegular),"no local is present outside Southbridge Street");
 }
 // --- nearestNpc: radius 2, nearest wins, Count when nobody is near ---
 {
  SouthbridgeNpcs s; WorldClock clock; clock.minuteOfDay=12*60; s.step(clock,AreaId::SouthbridgeStreet);
  require(s.nearestNpc(-2.5f,-2.f)==SouthbridgeNpcId::JuneCook,"standing with June finds June");
  require(s.nearestNpc(2.5f,-2.f)==SouthbridgeNpcId::RosaFormer,"standing with Rosa finds Rosa");
  require(s.nearestNpc(-4.f,1.f)==SouthbridgeNpcId::TomasLineCook,"standing with Tomas finds Tomas");
  require(s.nearestNpc(4.f,1.f)==SouthbridgeNpcId::EddieRegular,"standing with Eddie finds Eddie");
  require(s.nearestNpc(0.f,0.f)==SouthbridgeNpcId::Count,"the middle of the street is near nobody");
  require(s.nearestNpc(-5.f,-2.f)==SouthbridgeNpcId::Count,"the diner door is near no local");
  require(s.nearestNpc(0.f,-2.f)==SouthbridgeNpcId::Count,"the Totality wall is near no local");
  require(s.nearestNpc(5.f,-2.f)==SouthbridgeNpcId::Count,"Betty's door is near no local");
  clock.minuteOfDay=8*60; s.step(clock,AreaId::SouthbridgeStreet);
  require(s.nearestNpc(2.5f,-2.f)==SouthbridgeNpcId::Count,"Rosa is not found before her hours");
 }
 // --- talk: lines rotate, familiarity grows and caps at 10 ---
 {
  SouthbridgeNpcs s; WorldClock clock; clock.minuteOfDay=12*60; s.step(clock,AreaId::SouthbridgeStreet);
  require(std::string(s.talk(SouthbridgeNpcId::JuneCook)).find("#812")!=std::string::npos,"June's first line names the house bowl");
  require(std::string(s.talk(SouthbridgeNpcId::JuneCook)).find("railroad")!=std::string::npos,"June's second line names the railroad");
  require(std::string(s.talk(SouthbridgeNpcId::RosaFormer)).find("two weeks")!=std::string::npos,"Rosa's first line is the withheld-wages account");
  require(std::string(s.talk(SouthbridgeNpcId::TomasLineCook)).find("Break's break")!=std::string::npos,"Tomas's first line is the lunch break");
  require(std::string(s.talk(SouthbridgeNpcId::TomasLineCook)).find("Thursday")!=std::string::npos,"Tomas's second line is the schedule mismatch");
  require(std::string(s.talk(SouthbridgeNpcId::EddieRegular)).find("One bowl")!=std::string::npos,"Eddie's first line is the one bowl");
  require(s.npcs[0].familiarity==2 && s.npcs[1].familiarity==1 && s.npcs[2].familiarity==2 && s.npcs[3].familiarity==1,"talking raises familiarity per local");
  for(int i=0;i<12;i++) s.talk(SouthbridgeNpcId::EddieRegular);
  require(s.npcs[3].familiarity==10,"familiarity caps at 10");
  require(s.npcs[3].lineIndex==1,"the line index cycles through all four lines");
 }
 // --- Validation rejects bad state ---
 {
  SouthbridgeNpcs bad; bad.npcs[0].familiarity=11; require(!validSouthbridgeNpcs(bad),"familiarity above 10 is rejected");
  bad=SouthbridgeNpcs{}; bad.npcs[2].lineIndex=4; require(!validSouthbridgeNpcs(bad),"a line index past the lines is rejected");
  bad=SouthbridgeNpcs{}; bad.npcs[1].familiarity=-1; require(!validSouthbridgeNpcs(bad),"negative familiarity is rejected");
 }
 // --- Save/load round-trips and rejects corruption ---
 {
  SouthbridgeNpcs s; WorldClock clock; clock.minuteOfDay=12*60; s.step(clock,AreaId::SouthbridgeStreet);
  s.talk(SouthbridgeNpcId::JuneCook); s.talk(SouthbridgeNpcId::RosaFormer); s.talk(SouthbridgeNpcId::RosaFormer);
  const auto saved=saveSouthbridgeNpcs(s);
  require(saved.rfind("RTSBNPC 1 ",0)==0,"the record carries the RTSBNPC 1 magic");
  SouthbridgeNpcs restored;
  require(loadSouthbridgeNpcs(saved,restored),"the record restores");
  require(restored.npcs[0].familiarity==1 && restored.npcs[0].lineIndex==1,"June's familiarity and line restore");
  require(restored.npcs[1].familiarity==2 && restored.npcs[1].lineIndex==2,"Rosa's familiarity and line restore");
  require(!restored.present(SouthbridgeNpcId::JuneCook),"presence is transient and loads absent");
  std::string tampered=saved; tampered[tampered.size()-1]='9';
  require(!loadSouthbridgeNpcs(tampered,restored),"a tampered payload is rejected");
  require(!loadSouthbridgeNpcs("RTSBNPC 2 0\n0",restored),"a wrong-version record is rejected");
  require(!loadSouthbridgeNpcs("RTNPC 1 0\n0",restored),"the main roster record's magic is rejected");
  require(!loadSouthbridgeNpcs("RTSBNPC 1 0",restored),"a record without a payload is rejected");
 }
 // --- Session: the locals talk, the landmarks still win at their spots ---
 {
  Session s; exploreIn(s,AreaId::SouthbridgeStreet);
  s.clock.minuteOfDay=12*60; s.step(idle(),15); // noon, clear the post-enter hold
  require(s.southbridgeNpcs.present(SouthbridgeNpcId::JuneCook) && s.southbridgeNpcs.present(SouthbridgeNpcId::RosaFormer) && s.southbridgeNpcs.present(SouthbridgeNpcId::TomasLineCook) && s.southbridgeNpcs.present(SouthbridgeNpcId::EddieRegular),"all four locals are present at noon in Session");
  talkTo(s,-2.5f,-2.f);
  require(s.southbridgeNpcs.npcs[0].familiarity==1,"talking to June raises her familiarity");
  require(contains(s.ambientText,"June (Miss Ramen cook)") && contains(s.ambientText,"#812"),"June's line is shown");
  talkTo(s,2.5f,-2.f);
  require(s.npcs.knows(NpcId::ExploitativeOwner,NpcEvent::HeardFormerEmployee),"talking to Rosa wires HeardFormerEmployee");
  require(contains(s.ambientText,"two weeks"),"Rosa's wage account is shown");
  talkTo(s,-4.f,1.f);
  require(s.npcs.knows(NpcId::ExploitativeOwner,NpcEvent::HeardScheduling),"talking to Tomas wires HeardScheduling");
  require(contains(s.ambientText,"Break's break"),"Tomas's lunch-break line is shown");
  talkTo(s,4.f,1.f);
  require(s.southbridgeNpcs.npcs[3].familiarity==1,"talking to Eddie raises his familiarity");
  require(contains(s.ambientText,"One bowl"),"Eddie's one-bowl line is shown");
  // Landmark precedence: Square at each landmark still examines it.
  talkTo(s,-5.f,-2.f);
  require(s.shopVisit.active && s.shopVisit.isMiss(),"Confirm at the diner steps inside, not June talk (PR4)");
  s.leaveShopVisit(15,"You step back outside Miss Ramen onto Southbridge Street.");
  for(int i=0;i<250;i++) s.step(idle(),15);
  talkTo(s,0.f,-2.f);
  require(s.totalityWall.interactionsThisVisit==1,"Square at the wall examines the wall, not Rosa");
  for(int i=0;i<250;i++) s.step(idle(),15);
  talkTo(s,4.3f,-1.6f); // at the sign feature on the west post
  require(s.bettysExterior.interactionsThisVisit==1,"Square at Betty's sign inspects Betty's, not Eddie");
  // RTSBNPC round-trips through the Session restore trio.
  const auto saved=saveSouthbridgeNpcs(s.southbridgeNpcs);
  s.beginSouthbridgeNpcsRestore();
  require(s.restoreSouthbridgeNpcs(saved),"the Session restore trio accepts the record");
  require(s.southbridgeNpcs.npcs[0].familiarity==1 && s.southbridgeNpcs.npcs[3].familiarity==1,"the restored roster keeps the talk history");
  // The street text names the locals.
  DistrictWorld w; w.exploring=true; w.area=AreaId::SouthbridgeStreet;
  const auto text=worldText(w,15);
  require(contains(text,"Locals:") && contains(text,"June") && contains(text,"Rosa") && contains(text,"Tomas") && contains(text,"Eddie") && contains(text,"Press Confirm to talk"),"Southbridge text names the locals and offers a talk");
 }
 // --- Session: the full evidence chain completes in live play ---
 {
  Session s; exploreIn(s,AreaId::Canal);
  s.clock.minuteOfDay=12*60; s.step(idle(),15); // noon, clear the post-enter hold
  require(!s.npcs.ownerExploitationEstablished(),"the chain starts unestablished");
  talkTo(s,-3.f,0.f); // Dev, the tired employee
  require(s.npcs.knows(NpcId::ExploitativeOwner,NpcEvent::SawExhaustion),"talking to Dev wires SawExhaustion");
  require(!s.npcs.ownerExploitationEstablished(),"one fact does not complete the chain");
  s.world.area=AreaId::SouthbridgeStreet; // walk east through the chain
  s.step(idle(),15);
  talkTo(s,2.5f,-2.f); // Rosa
  require(s.npcs.knows(NpcId::ExploitativeOwner,NpcEvent::HeardFormerEmployee),"Rosa wires the second fact");
  require(!s.npcs.ownerExploitationEstablished(),"two facts do not complete the chain");
  talkTo(s,-4.f,1.f); // Tomas
  require(s.npcs.knows(NpcId::ExploitativeOwner,NpcEvent::HeardScheduling),"Tomas wires the third fact");
  require(s.npcs.ownerExploitationEstablished(),"all three facts establish the exploitation chain");
  require(knowsFact(s.npcMemory,MemorySubject::Vance,NpcFact::ExposedDeception),"the Vance ExposedDeception memory fact is set once the chain completes");
 }
 // --- F4: during Recovery, June points at the tour state ---
 {
  Session s; exploreIn(s,AreaId::SouthbridgeStreet);
  s.clock.minuteOfDay=12*60; s.progress.defeats=1; s.step(idle(),15);
  talkTo(s,-2.5f,-2.f);
  require(s.ambientText.find("House bowl's #812")!=std::string::npos,"F4: June still talks as herself during Recovery");
  require(s.ambientText.find("Step inside when you want the #812")!=std::string::npos,"F4: June invites the party inside after her own line");
  s.missInterior.sequenceComplete=true; s.step(idle(),15);
  talkTo(s,-2.5f,-2.f);
  require(s.ambientText.find("Errand's done")!=std::string::npos,"F4: June names the finished errand");
 }
 std::cout<<"southbridge-npcs checks="<<checks<<" PASS; 4 locals, evidence chain, RTSBNPC 1 round-trip\n";
 return 0;
}
