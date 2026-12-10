// NPC depth pass 5: corrupt NPC state fails closed instead of reading
// past tables. Pins: Wave 2 negative rotation (lines[-1] on base),
// roster recordEvent clamping corrupt relationship values before the
// event arithmetic (INT_MAX trust + 2 overflowed), pedestrian crowd
// corrupt area (kAreas[Count] read) and corrupt count (step/build/
// scheduler loops past the 20-slot array), scheduler corrupt slot
// indices, walk-up/Wave 2 corrupt talk counts normalizing, and the
// talk-selection cycle reading direction sign only. Denominator:
// 59 named NPCs (9 roster + 4 Southbridge + 38 walk-up + 8 Wave 2),
// roster/Southbridge presence windows over 24 hours, pedestrian
// density 4 outdoors / 0 interiors over 12 areas (recorded cap,
// unchanged).
#include <climits>
#include <cstdio>
#include <memory>
#include <set>
#include <string>
#include "gameplay/npc_scheduler.h"
#include "gameplay/pedestrians.h"
#include "gameplay/session.h"
using namespace ramen;
static int checks=0,fails=0;
#define CHECK(c) do{++checks; if(!(c)){++fails; std::printf("FAIL %d: %s\n",__LINE__,#c);}}while(0)
int main(){
 CHECK(kNpcCount==9); CHECK(kSouthbridgeNpcCount==4);
 CHECK(kWalkupSpeakerCount==38); CHECK(kWave2ResidentCount==8);
 // Presence windows: present exactly start..end-1, absent outside.
 for(int i=0;i<kNpcCount;i++){
  const auto& def=kNpcDefs[static_cast<std::size_t>(i)];
  for(int h=0;h<24;h++) CHECK(npcPresentAtHour(def,h)==(h>=def.startHour && h<def.endHour));
 }
 for(int i=0;i<kSouthbridgeNpcCount;i++){
  const auto& def=kSouthbridgeNpcDefs[static_cast<std::size_t>(i)];
  for(int h=0;h<24;h++) CHECK(southbridgeNpcPresentAtHour(def,h)==(h>=def.startHour && h<def.endHour));
 }
 // Geno present every hour; away lines name the return hour.
 for(int h=0;h<24;h++) CHECK(npcPresentAtHour(npcDef(NpcId::Geno),h));
 CHECK(npcAwayLine(kNpcDefs[5]).find("Back at 10:00")!=std::string::npos);
 // 59 display names, all non-empty.
 {
  std::set<std::string> names;
  for(int i=0;i<kNpcCount;i++) names.insert(kNpcDefs[static_cast<std::size_t>(i)].name);
  for(int i=0;i<kSouthbridgeNpcCount;i++) names.insert(kSouthbridgeNpcDefs[static_cast<std::size_t>(i)].name);
  for(int i=0;i<kWalkupSpeakerCount;i++){ CHECK(*walkupName(i)); names.insert(walkupName(i)); }
  for(int i=0;i<kWave2ResidentCount;i++) names.insert(kWave2Residents[static_cast<std::size_t>(i)].name);
  CHECK(names.size()>=59-2); // walk-up first names may repeat a roster first name
 }
 // Wave 2 corrupt rotation/count normalize, talk still speaks.
 {
  Wave2ResidentsState s; s.lineIndex[0]=-1; s.talkCount[0]=99;
  const std::string t=s.talk(0,false);
  CHECK(t==kWave2Residents[0].lines[0]);
  CHECK(s.lineIndex[0]==1); CHECK(s.talkCount[0]==4);
  Wave2ResidentsState s2; s2.lineIndex[1]=99; s2.talkCount[1]=-5;
  CHECK(s2.talk(1,false)==kWave2Residents[1].lines[0]);
  CHECK(s2.talkCount[1]==1);
 }
 // Walk-up corrupt talk count normalizes.
 {
  WalkupState w; w.talkCount[0]=99;
  CHECK(!w.talk(0).empty()); CHECK(w.talkCount[0]==walkupLineCount(0)+1);
  WalkupState w2; w2.talkCount[0]=-3;
  CHECK(!w2.talk(0).empty()); CHECK(w2.talkCount[0]==1);
 }
 // Roster recordEvent clamps corrupt relationship values first.
 {
  NpcRoster r;
  r.npcs[0].rel.trust=INT_MAX; r.npcs[0].rel.respect=INT_MAX;
  r.recordEvent(NpcId::KindEmployee,NpcEvent::Helped);
  CHECK(r.npcs[0].rel.trust==10); CHECK(r.npcs[0].rel.respect==10);
  r.npcs[0].rel.trust=INT_MIN; r.npcs[0].rel.resentment=INT_MAX;
  r.recordEvent(NpcId::KindEmployee,NpcEvent::BrokePromise);
  CHECK(r.npcs[0].rel.trust==0); CHECK(r.npcs[0].rel.resentment==10);
  r.npcs[0].rel.familiarity=INT_MAX;
  r.recordEvent(NpcId::KindEmployee,NpcEvent::SharedMeal);
  CHECK(r.npcs[0].rel.familiarity==10);
  CHECK(validNpcRoster(r));
 }
 // Pedestrian density recorded cap: 4 outdoors, 0 interiors.
 for(int a=0;a<12;a++){
  const auto area=static_cast<AreaId>(a);
  const int want=(area==AreaId::TechnocopiaLobby||area==AreaId::TechnocopiaResearch)?0:4;
  CHECK(pedestrianCountForArea(area)==want);
  auto crowd=makePedestrianCrowd(area,3);
  CHECK(crowd.count==want); CHECK(validPedestrianCrowd(crowd));
 }
 // Corrupt area: no crowd, nothing clear, no table read.
 {
  CHECK(pedestrianCountForArea(AreaId::Count)==0);
  CHECK(pedestrianCountForArea(static_cast<AreaId>(-1))==0);
  CHECK(!pedestrianClear(AreaId::Count,0.f,2.4f));
  auto crowd=makePedestrianCrowd(AreaId::Count,1);
  CHECK(crowd.count==0);
  stepPedestrianCrowd(crowd);
  CHECK(buildPedestrianCrowdModel(crowd,0).parts.empty());
 }
 // Corrupt count: step/build/scheduler clamp to capacity.
 {
  auto crowd=makePedestrianCrowd(AreaId::Market,1);
  crowd.count=99;
  CHECK(pedestrianCrowdStepCount(crowd)==kPedestrianCrowdCapacity);
  stepPedestrianCrowd(crowd);
  CHECK(!buildPedestrianCrowdModel(crowd,0).parts.empty());
  NpcScheduler scheduler; scheduler.reset(crowd);
  stepPedestrianCrowdScheduled(crowd,scheduler,0.f,0.f);
  CHECK(!buildPedestrianCrowdModelScheduled(crowd,scheduler,0.5f,0).parts.empty());
  crowd.count=-3;
  CHECK(pedestrianCrowdStepCount(crowd)==0);
  stepPedestrianCrowd(crowd);
  CHECK(buildPedestrianCrowdModel(crowd,0).parts.empty());
  // Corrupt scheduler slots fail closed.
  CHECK(scheduler.renderAlpha(-1,0.5f)==0.f);
  CHECK(scheduler.renderAlpha(99,0.5f)==0.f);
  const auto t=scheduler.renderTransform(99,0.5f);
  CHECK(t.x==0.f && t.z==0.f);
  CHECK(scheduler.categoryForSlot(crowd,-1,0.f,0.f)==NpcSimCategory::OffscreenAmbient);
 }
 // Talk selection cycle: direction sign only, magnitude ignored.
 {
  auto s=std::make_unique<Session>();
  // Place walker 0 by two roster NPCs in the Market at noon.
  s->world.area=AreaId::Market;
  s->clock.day=1; // hour set below through tick fields if needed
  s->world.walkers[0].x=1.5f; s->world.walkers[0].z=-2.f;
  s->npcs.npcs[0].present=true;  // Mara (0,-2)
  s->npcs.npcs[1].present=true;  // Okafor (3,-2)
  const auto cands=s->talkCandidates(0);
  if(cands.size()>=2){
   s->cycleTalkSelection(0,INT_MAX);
   const int fwd=resolveTalkSelectionIndex(s->npcSelections[0],s->talkCandidates(0));
   CHECK(fwd==1);
   s->cycleTalkSelection(0,INT_MIN);
   const int back=resolveTalkSelectionIndex(s->npcSelections[0],s->talkCandidates(0));
   CHECK(back==0);
  } else {
   CHECK(cands.size()>=2); // setup must produce two candidates
  }
 }
 std::printf("npc_depth5: %d checks, %d fails\n",checks,fails);
 return fails?1:0;
}
