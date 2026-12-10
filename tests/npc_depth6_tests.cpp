// NPC depth pass 6: corrupt NPC state fails closed instead of
// fabricating presence, text, memory, or geometry. Pins: unchecked
// roster/Southbridge def and look accessors (OOB on base), presence
// derivations disagreeing with the roster step on corrupt windows,
// away lines fabricating return hours, NaN pedestrians wedging
// forever, NaN pedestrian/NPC models, corrupt talk-candidate count
// walking past its array, memory recordFact corrupt source shift
// (UBSan on base), derived facts stored by a crafted load, corrupt
// memory day making the store unloadable, non-canonical RTNPC /
// RTSBNPC / RTNPCMEM / RTHISTNPC payloads, corrupt condition
// hour/kind fabricating night codas, and scheduler corrupt
// slot/distance/facing/alpha. Denominator: 59 named NPCs (9 roster
// + 4 Southbridge + 38 walk-up + 8 Wave 2), 18 memory subjects,
// pedestrian density 4 outdoors / 0 interiors recorded unchanged.
#include <climits>
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
#include "gameplay/historical_npcs.h"
#include "gameplay/npc_conditions.h"
#include "gameplay/npc_memory.h"
#include "gameplay/npc_models.h"
#include "gameplay/npc_scheduler.h"
#include "gameplay/npc_selection.h"
#include "gameplay/session.h"
using namespace ramen;
static int checks=0,fails=0;
#define CHECK(c) do{++checks; if(!(c)){++fails; std::printf("FAIL %d: %s\n",__LINE__,#c);}}while(0)
static const float kNaN=std::numeric_limits<float>::quiet_NaN();
static std::string withHash(const char* magic,int ver,const std::string& payload){
 return std::string(magic)+" "+std::to_string(ver)+" "+std::to_string(mealHash(payload))+"\n"+payload;
}
static bool modelFinite(const Model& m){
 for(const auto& part:m.parts){
  if(!std::isfinite(part.r)||!std::isfinite(part.g)||!std::isfinite(part.b)) return false;
  for(const auto& v:part.mesh.vertices)
   if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)) return false;
 }
 return true;
}
int main(){
 CHECK(kNpcCount==9); CHECK(kSouthbridgeNpcCount==4);
 CHECK(kWalkupSpeakerCount==38); CHECK(kWave2ResidentCount==8);
 CHECK(kMemorySubjectCount==18);
 // Density recorded cap unchanged: 4 outdoors, 0 interiors.
 for(int a=0;a<12;a++){
  const auto area=static_cast<AreaId>(a);
  const bool interior=area==AreaId::TechnocopiaLobby||area==AreaId::TechnocopiaResearch;
  CHECK(pedestrianCountForArea(area)==(interior?0:4));
 }
 // Corrupt def/look accessors fail closed, valid ids unchanged.
 CHECK(npcDef(NpcId::Count).name[0]=='\0');
 CHECK(npcDef(static_cast<NpcId>(-1)).name[0]=='\0');
 CHECK(npcDef(NpcId::Geno).name==kNpcDefs[8].name);
 CHECK(southbridgeNpcDef(SouthbridgeNpcId::Count).name[0]=='\0');
 CHECK(southbridgeNpcDef(static_cast<SouthbridgeNpcId>(99)).name[0]=='\0');
 CHECK(npcLook(static_cast<NpcId>(-1)).height==1.f);
 CHECK(southbridgeNpcLook(SouthbridgeNpcId::Count).height==1.f);
 CHECK(npcLook(NpcId::Geno).height==1.06f);
 // Presence: one derivation with the step, corrupt fails closed.
 for(int i=0;i<kNpcCount;i++){
  const auto& def=kNpcDefs[static_cast<std::size_t>(i)];
  for(int h=0;h<24;h++) CHECK(npcPresentAtHour(def,h)==hourWindowPresent(def.startHour,def.endHour,h));
 }
 for(int i=0;i<kSouthbridgeNpcCount;i++){
  const auto& def=kSouthbridgeNpcDefs[static_cast<std::size_t>(i)];
  for(int h=0;h<24;h++) CHECK(southbridgeNpcPresentAtHour(def,h)==hourWindowPresent(def.startHour,def.endHour,h));
 }
 {
  NpcDef d=kNpcDefs[0]; d.startHour=-5; d.endHour=99;
  CHECK(!npcPresentAtHour(d,50)); CHECK(!npcPresentAtHour(d,10));
  d.startHour=99; d.endHour=100; CHECK(npcAwayLine(d).empty());
  d=kNpcDefs[0]; d.name=nullptr; CHECK(npcAwayLine(d).empty());
  CHECK(npcAwayLine(kNpcDefs[5]).find("Back at 10:00")!=std::string::npos);
  SouthbridgeNpcDef sd=kSouthbridgeNpcDefs[0]; sd.startHour=-3;
  CHECK(southbridgeNpcAwayLine(sd).empty());
  CHECK(!southbridgeNpcPresentAtHour(sd,-1));
  sd=kSouthbridgeNpcDefs[0]; sd.name=nullptr;
  CHECK(southbridgeNpcAwayLine(sd).empty());
  CHECK(southbridgeNpcAwayLine(kSouthbridgeNpcDefs[0]).find("Back at 07:00")!=std::string::npos);
 }
 // Corrupt event word refuses, roster stays valid and unchanged.
 {
  NpcRoster r;
  r.recordEvent(NpcId::KindEmployee,static_cast<NpcEvent>(0x400u));
  CHECK(r.npcs[0].knownEvents==0); CHECK(validNpcRoster(r));
  r.recordEvent(NpcId::KindEmployee,static_cast<NpcEvent>(0x3u)); // composite
  CHECK(r.npcs[0].knownEvents==0);
  r.recordEvent(NpcId::KindEmployee,NpcEvent::Helped);
  CHECK(r.knows(NpcId::KindEmployee,NpcEvent::Helped));
 }
 // NaN pedestrians repair; huge pause clamps and is invalid stored.
 {
  AmbientPedestrian p; p.x=kNaN; p.z=-2.4f; p.waypointX=1.f; p.waypointZ=-2.4f;
  p.step(); CHECK(std::isfinite(p.x)&&std::isfinite(p.z));
  AmbientPedestrian q; q.x=kNaN; q.z=kNaN; q.waypointX=kNaN; q.waypointZ=kNaN;
  stepPedestrian(AreaId::Market,q);
  CHECK(std::isfinite(q.x)&&std::isfinite(q.z));
  CHECK(pedestrianClear(AreaId::Market,q.x,q.z));
  AmbientPedestrian r; r.pauseTicks=INT_MAX;
  CHECK(!validPedestrian(r));
  stepPedestrian(AreaId::Market,r);
  CHECK(r.pauseTicks<=100000);
  // Valid crowd still steps deterministically and stays clear.
  PedestrianCrowd c=makePedestrianCrowd(AreaId::Market,3);
  for(int t=0;t<600;t++) stepPedestrianCrowd(c);
  CHECK(validPedestrianCrowd(c));
 }
 // Corrupt models sanitize to finite geometry.
 {
  PedestrianLook look=kPedestrianLooks[0]; look.height=kNaN; look.r=kNaN;
  AmbientPedestrian p; p.x=kNaN; p.z=kNaN;
  CHECK(modelFinite(buildPedestrianModel(p,look,0,kNaN)));
  CHECK(modelFinite(buildPedestrianModel(AmbientPedestrian{},kPedestrianLooks[0],10,0.f)));
  NpcLook nl=npcLook(NpcId::Geno); nl.height=kNaN; nl.r=kNaN; nl.facing=kNaN;
  CHECK(modelFinite(buildNpcModel(0.f,0.f,nl,0)));
  CHECK(modelFinite(buildNpcModel(0.f,0.f,npcLook(NpcId::Geno),10)));
 }
 // Corrupt candidate count clamps to capacity.
 {
  TalkCandidateList list;
  list.push_back(TalkCandidate{TalkCandidateKind::Roster,0,0.f});
  list.count=1000;
  CHECK(list.size()==TalkCandidateList::kCapacity);
  CHECK(list.end()-list.begin()==static_cast<long>(TalkCandidateList::kCapacity));
  NpcSelection sel; sel.has=true; sel.kind=TalkCandidateKind::Roster; sel.id=0;
  CHECK(resolveTalkSelectionIndex(sel,list)==0);
  CHECK(list[9999].kind==list[TalkCandidateList::kCapacity-1].kind);
 }
 // Memory: corrupt source/day refuse, derived facts never stored.
 {
  NpcMemoryStore store;
  CHECK(!recordFact(store,MemorySubject::Mara,NpcFact::Introduced,
                    static_cast<NpcKnowledgeSource>(99),0,1));
  CHECK(!recordFact(store,MemorySubject::Mara,NpcFact::Introduced,
                    NpcKnowledgeSource::Direct,0,INT_MAX));
  CHECK(recordFact(store,MemorySubject::Mara,NpcFact::Introduced,
                   NpcKnowledgeSource::Direct,0,1));
  advanceMemoryDay(store,INT_MAX);
  CHECK(validNpcMemoryStore(store));
  CHECK(store.records[0].ackDay==100000);
  NpcMemoryStore ds;
  ds.records[0].facts=static_cast<std::uint32_t>(NpcFact::KnowsAdoption);
  CHECK(!validNpcMemoryStore(ds));
  NpcMemoryStore loaded;
  CHECK(!loadNpcMemory(saveNpcMemory(ds),loaded));
 }
 // Canonical payloads only; round-trips still load.
 {
  NpcRoster roster; NpcRoster r2;
  CHECK(loadNpcRoster(saveNpcRoster(roster),r2));
  std::string payload=saveNpcRoster(roster);
  payload=payload.substr(payload.find('\n')+1);
  CHECK(!loadNpcRoster(withHash("RTNPC",2,"0"+payload),r2));
  CHECK(!loadNpcRoster(withHash("RTNPC",2,payload+" "),r2));
  SouthbridgeNpcs sb; SouthbridgeNpcs sb2;
  CHECK(loadSouthbridgeNpcs(saveSouthbridgeNpcs(sb),sb2));
  std::string sp=saveSouthbridgeNpcs(sb); sp=sp.substr(sp.find('\n')+1);
  CHECK(!loadSouthbridgeNpcs(withHash("RTSBNPC",1,"0"+sp),sb2));
  NpcMemoryStore ms; NpcMemoryStore m2;
  CHECK(loadNpcMemory(saveNpcMemory(ms),m2));
  std::string mp=saveNpcMemory(ms); mp=mp.substr(mp.find('\n')+1);
  CHECK(!loadNpcMemory(withHash("RTNPCMEM",1,"0"+mp),m2));
  HistoricalNpcs h; HistoricalNpcs h2;
  CHECK(loadHistoricalNpcs(saveHistoricalNpcs(h),h2));
  CHECK(!loadHistoricalNpcs(withHash("RTHISTNPC",1,"007"),h2));
  CHECK(!loadHistoricalNpcs(withHash("RTHISTNPC",1,"+7"),h2));
 }
 // Conditions: corrupt hour/kind fabricate nothing.
 CHECK(npcConditionNow(false,99)==NpcCondition::None);
 CHECK(npcConditionNow(false,-5)==NpcCondition::None);
 CHECK(npcConditionNow(false,23)==NpcCondition::Night);
 CHECK(npcConditionNow(false,12)==NpcCondition::None);
 CHECK(npcConditionNow(true,99)==NpcCondition::Rain);
 CHECK(npcConditionCoda(NpcCodaKind::Walkup,0,static_cast<NpcCondition>(99))[0]=='\0');
 CHECK(npcConditionCoda(static_cast<NpcCodaKind>(99),0,NpcCondition::Rain)[0]=='\0');
 CHECK(npcConditionCoda(NpcCodaKind::Walkup,0,NpcCondition::Night)[0]!='\0');
 // Scheduler corrupt inputs fail closed, valid math unchanged.
 CHECK(!npcSimDue(-1,NpcSimCategory::NearbyAmbient,1));
 CHECK(npcSimDue(0,NpcSimCategory::NearbyAmbient,2));
 CHECK(npcCategoryForDistance(-1.f)==NpcSimCategory::OffscreenAmbient);
 CHECK(npcCategoryForDistance(kNaN)==NpcSimCategory::OffscreenAmbient);
 CHECK(npcCategoryForDistance(1.f)==NpcSimCategory::NearbyAmbient);
 CHECK(npcLerpFacing(0.f,1.f,kNaN)==0.f);
 CHECK(std::isfinite(npcLerpFacing(kNaN,kNaN,kNaN)));
 {
  AmbientPedestrian p; p.x=0.f; p.z=0.f; p.waypointX=kNaN; p.waypointZ=kNaN;
  CHECK(npcFacingOf(p,0.5f)==0.5f);
  CHECK(npcFacingOf(p,kNaN)==0.f);
  NpcScheduler sched; sched.ticksSinceStep[0]=5; sched.lastPeriod[0]=30;
  CHECK(std::isfinite(sched.renderAlpha(0,kNaN)));
  const auto t=npcInterpolateTransform({kNaN,kNaN,kNaN},{1.f,2.f,0.f},kNaN);
  CHECK(std::isfinite(t.x)&&std::isfinite(t.z)&&std::isfinite(t.facing));
 }
 std::printf("npc_depth6 checks=%d fails=%d\n",checks,fails);
 return fails?1:0;
}
