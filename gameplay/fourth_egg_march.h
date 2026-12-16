#pragma once
// Fourth Egg Syndrome (story quest 11), made playable. The activists
// at the counter have tried posters and petitions; the chicken has not
// responded. The player leads their march across the city to the
// venue of a chicken the party has already beaten, and settles it
// there. The march walks (three quarters of walking speed) and only
// follows a leader it can see: past the leash, or in another district,
// it stops and its spirit drains. Crossing a gate takes the march
// along only when it is close behind the leader. When the spirit runs
// out the march goes home and nothing is recorded; the activists ask
// again at the counter.
//
// At the venue the party settles it one of two ways, and the ending
// follows from what happened there, never from a menu pick:
//  - Confirm at the venue starts a full-strength sparring rematch
//    against the chicken (Session::startOpenWorldRematch: the boss
//    exactly as it fights anywhere else). Winning is "Liberation"
//    (option 0). Losing leaves the march waiting at the venue: try
//    again, or give the speech.
//  - Holding the venue with the march for ten seconds is the speech:
//    "Philosophical victory" (option 1). Stepping off the venue resets
//    the count.
// After a march that went home, the brief also offers the activists'
// fallback, "Everyone orders three" (option 2, no reward), as the
// player's call.
//
// The venue is the farthest beaten chicken (the fourteen seal holders;
// not the Golden Chicken, Susano or the optional pigs) whose district
// the party can reach from the Market without crossing a gate a living
// boss guards, so the march crosses the part of the city the party has
// opened. With no such chicken yet, the march goes to the farthest such
// district's ramen shop, where only the speech is possible.
//
// Chain state lives in QuestLog.marks[11] (the per-quest scratch byte,
// persisted in RTQUEST): the branch stage advanceParam (3) masks the
// step (2 = the march ended at the venue), the result stage
// advanceParam (12) masks the earned option. The march itself is
// transient Session state, never saved: a game closed mid-march offers
// the march again. The choice and the Four-Egg Tare reward flow through
// storyChoose at the counter, which guards against a second grant.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include "arena.h"
#include "boss_registry.h"
#include "quest_records.h"
#include "quests.h"
#include "ramen_shops.h"
#include "world.h"
#include "world_map.h"
namespace ramen {
inline constexpr int kEggQuest=11;
inline constexpr float kMarchSpeed=0.045f;     // world units per tick (walking is 0.06)
inline constexpr float kMarchKeepBack=1.2f;    // the march stops this close behind the leader
inline constexpr float kMarchLeash=6.f;        // past this the march stops and its spirit drains
inline constexpr float kMarchCrossRadius=3.5f; // the march crosses a gate with the leader from this close
inline constexpr int kMarchSpiritMax=600;      // 10 s of drain
inline constexpr int kMarchSpiritRegen=2;
inline constexpr float kVenueRadius=3.f;       // leader and march both this close: at the venue
inline constexpr int kSpeechTicks=600;         // 10 s holding the venue
inline constexpr int kEggMaxDispersals=2;      // 2 dispersed marches resolves to fallback failure
inline bool eggChickenVenue(BossId id) { const int i=static_cast<int>(id); return i>=0 && i<static_cast<int>(BossId::GoldenChicken); }
// Chain encoding (QuestLog.marks[11]), read from the record's branch
// and result stage advanceParams. A missing record reads step 0.
inline int eggChainMask(bool result) {
 const QuestRecord* rec=questRecord(kEggQuest);
 if(rec==nullptr) return 0;
 const QuestStageDef* stage=questStage(*rec,result?rec->dialogueHooks.resultStage:rec->dialogueHooks.branchStage);
 return stage!=nullptr?stage->advanceParam:0;
}
inline int eggMaskShift(int mask) { int shift=0; while(mask!=0 && (mask&1)==0) { mask>>=1; ++shift; } return shift; }
inline int eggChainStep(const QuestLog& log) { return static_cast<int>(log.marks[kEggQuest]) & eggChainMask(false); }
inline bool eggMarched(const QuestLog& log) { return eggChainStep(log)==2; }
inline int eggEarnedOption(const QuestLog& log) { const int mask=eggChainMask(true); return (static_cast<int>(log.marks[kEggQuest]) & mask)>>eggMaskShift(mask); }
inline void eggSetMarched(QuestLog& log,int option) {
 const int mask=eggChainMask(true);
 log.marks[kEggQuest]=static_cast<std::uint8_t>((2 & eggChainMask(false)) | ((option<<eggMaskShift(mask)) & mask));
}
inline void eggResetChain(QuestLog& log) { log.marks[kEggQuest]=0; }
inline bool validEggQuest() {
 const int step=eggChainMask(false),result=eggChainMask(true);
 if(step!=3 || result!=12 || (step&result)!=0) return false;
 QuestLog log;
 for(int o=0;o<3;o++) { eggSetMarched(log,o); if(!eggMarched(log) || eggEarnedOption(log)!=o) return false; }
 const QuestRecord* rec=questRecord(kEggQuest);
 const QuestStageDef* branch=rec!=nullptr?questStage(*rec,rec->dialogueHooks.branchStage):nullptr;
 return branch!=nullptr && branch->optionCount==3;
}
// A district the march can walk to: visited, and the route from the
// Market crosses no gate a living boss guards on either side of any
// hop, so the march never walks the party into a fight it did not
// choose. The Market itself is never the venue.
inline bool eggAreaReachable(AreaId area,unsigned visited,const BossProgress& bosses) {
 if(!mapAreaValid(area) || area==AreaId::Market) return false;
 if((visited&(1u<<static_cast<unsigned>(area)))==0) return false;
 const auto route=objectiveRoute(AreaId::Market,area,bosses);
 if(route.path.size()<2 || route.usesGuardedHop) return false;
 for(std::size_t i=0;i+1<route.path.size();i++) if(hopArrivalGuard(route.path[i],route.path[i+1],bosses)!=BossId::Count) return false;
 return true;
}
struct EggVenue { AreaId area{AreaId::Count}; float x{},z{}; BossId chicken{BossId::Count}; };
inline EggVenue planEggVenue(unsigned visited,const BossProgress& bosses) {
 EggVenue best; int bestHops=-1;
 for(int b=0;b<static_cast<int>(BossId::GoldenChicken);b++) {
  const auto id=static_cast<BossId>(b);
  if(!eggChickenVenue(id) || !bosses.bosses[static_cast<std::size_t>(b)].defeated) continue;
  const AreaId area=bossMapArea(id);
  if(!eggAreaReachable(area,visited,bosses)) continue;
  float x,z; if(!bossSpotPosition(id,x,z)) continue;
  const int hops=static_cast<int>(objectiveRoute(AreaId::Market,area,bosses).path.size())-1;
  if(hops>bestHops) { bestHops=hops; best=EggVenue{area,x,z,id}; }
 }
 if(best.area!=AreaId::Count) return best;
 for(const auto& shop:kDistrictRamenShops) {
  if(!eggAreaReachable(shop.area,visited,bosses)) continue;
  const int hops=static_cast<int>(objectiveRoute(AreaId::Market,shop.area,bosses).path.size())-1;
  if(hops>bestHops) { bestHops=hops; best=EggVenue{shop.area,shop.x,shop.z,BossId::Count}; }
 }
 return best;
}
enum class EggEvent { None, LeftBehind, Rejoined, ArrivedAtVenue, SpeechDone, Dispersed };
// The march (transient, never saved). It follows the nearest present
// human, so in co-op anyone can lead it.
struct EggMarch {
 bool active{}; EggVenue venue{};
 AreaId area{AreaId::Market}; float x{},z{};
 int spirit{kMarchSpiritMax}; int speechTicks{};
 bool following{true}; bool atVenue{};
 AreaId lastArea{AreaId::Count}; std::array<float,12> lastX{},lastZ{}; unsigned lastHumans{};
 void start(const EggVenue& v,AreaId partyArea,float lx,float lz) {
  *this=EggMarch{}; active=true; venue=v; area=partyArea; x=lx; z=lz-1.5f;
 }
 int spiritPercent() const { return (std::max(0,spirit)*100+kMarchSpiritMax-1)/kMarchSpiritMax; }
 // One exploration tick. partyArea is the world's area (the party
 // always shares one), walkers and humans the human slots this tick.
 EggEvent step(AreaId partyArea,const std::array<WorldWalker,12>& walkers,unsigned humans) {
  if(!active) return EggEvent::None;
  EggEvent ev=EggEvent::None;
  // The party changed district since last tick: the march crosses
  // with it only from close behind someone's last spot.
  if(partyArea!=lastArea && area==lastArea) {
   for(unsigned i=0;i<12;i++) if((lastHumans&(1u<<i))!=0 && std::hypot(x-lastX[i],z-lastZ[i])<=kMarchCrossRadius) {
    // Arrive beside the nearest human on the far side.
    float best=1e9f; float ax=x,az=z;
    for(unsigned j=0;j<12;j++) if((humans&(1u<<j))!=0 && std::isfinite(walkers[j].x) && std::isfinite(walkers[j].z)) { const float d=std::hypot(walkers[j].x,walkers[j].z); if(d<best) { best=d; ax=walkers[j].x; az=walkers[j].z; } }
    area=partyArea; x=ax; z=az; break;
   }
  }
  lastArea=partyArea; lastHumans=humans;
  for(unsigned i=0;i<12;i++) { lastX[i]=walkers[i].x; lastZ[i]=walkers[i].z; }
  float d=1e9f,tx=x,tz=z;
  if(area==partyArea) for(unsigned i=0;i<12;i++) {
   if((humans&(1u<<i))==0 || !std::isfinite(walkers[i].x) || !std::isfinite(walkers[i].z)) continue;
   const float di=std::hypot(walkers[i].x-x,walkers[i].z-z);
   if(di<d) { d=di; tx=walkers[i].x; tz=walkers[i].z; }
  }
  if(d<=kMarchLeash) {
   if(d>kMarchKeepBack) { const float m=std::min(kMarchSpeed,d-kMarchKeepBack); x+=(tx-x)/d*m; z+=(tz-z)/d*m; }
   spirit=std::min(kMarchSpiritMax,spirit+kMarchSpiritRegen);
   if(!following) { following=true; ev=EggEvent::Rejoined; }
  } else {
   if(following) { following=false; ev=EggEvent::LeftBehind; }
   if(--spirit<=0) { active=false; atVenue=false; return EggEvent::Dispersed; }
  }
  bool humanAt=false;
  if(partyArea==venue.area) for(unsigned i=0;i<12;i++) if((humans&(1u<<i))!=0 && std::hypot(walkers[i].x-venue.x,walkers[i].z-venue.z)<=kVenueRadius) humanAt=true;
  const bool marchAt=area==venue.area && std::hypot(x-venue.x,z-venue.z)<=kVenueRadius+kMarchKeepBack;
  const bool wasAt=atVenue;
  atVenue=humanAt && marchAt;
  if(atVenue && !wasAt) { speechTicks=0; if(ev==EggEvent::None || ev==EggEvent::Rejoined) ev=EggEvent::ArrivedAtVenue; }
  if(atVenue) { if(++speechTicks>=kSpeechTicks) { active=false; atVenue=false; return EggEvent::SpeechDone; } }
  else speechTicks=0;
  return ev;
 }
 void abandon() { active=false; atVenue=false; }
};
inline const char* eggOutcomeLine(int option) {
 if(option==0) return "The chicken fell in front of the whole march. The activists have already printed the new menu.";
 if(option==1) return "The speech carried. The march went home hoarse and certain, and the rule has started to bend.";
 return "";
}
enum class EggStage { Closed, Brief, Debrief };
enum class EggOutcome { Open, MarchRequested, Resolved, Closed };
// The counter modal: the brief (march / the fallback after a march went
// home / not now) and the debrief (tell the activists / not now).
struct EggModal {
 EggStage stage{EggStage::Closed};
 int selection{}; int option{-1}; int deferredAt{-1};
 bool startMarch{false};
 bool lastMarchDispersed{false}; // the last march went home: the brief offers the fallback
 int dispersals{};
 std::string venueLine{"a chicken's restaurant"}; // refreshed by the Session while the brief waits
 std::array<bool,12> confirmHeld{}, navHeld{}, backHeld{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); backHeld.fill(true); }
 bool open() const { return stage!=EggStage::Closed; }
 void begin(EggStage s) { stage=s; selection=0; option=-1; startMarch=false; requireRelease(); }
 void close() { stage=EggStage::Closed; startMarch=false; requireRelease(); }
 int optionCount() const { return stage==EggStage::Brief?(lastMarchDispersed?3:2):2; }
 EggOutcome step(const std::array<Input,12>& in,unsigned presence,int clock,const QuestLog& log,int hostSlot=-1) {
  bool confirm=false,back=false; int nav=0;
  for(unsigned i=0;i<12;i++) {
   const bool connected=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
   if(!connected) { confirmHeld[i]=true; navHeld[i]=true; backHeld[i]=true; continue; } // joiner rule
   back=back || (in[i].dodge && !backHeld[i] && (hostSlot<0 || static_cast<int>(i)==hostSlot)); backHeld[i]=in[i].dodge;
   const bool down=in[i].interact || in[i].fire;
   confirm=confirm || (down && !confirmHeld[i] && (hostSlot<0 || static_cast<int>(i)==hostSlot)); confirmHeld[i]=down;
   const float z=Arena::safe(in[i].z);
   const int direction=z<-.5f?-1:z>.5f?1:0;
   if(direction!=0 && !navHeld[i] && nav==0) nav=direction;
   navHeld[i]=std::abs(z)>.3f;
  }
  if(stage!=EggStage::Brief && stage!=EggStage::Debrief) { close(); return EggOutcome::Closed; }
  const int count=optionCount();
  selection=((selection%count)+count)%count;
  // Circle backs out like Not now; the counter then closes by its own rule.
  if(back) { close(); deferredAt=clock; return EggOutcome::Closed; }
  if(nav!=0) { selection=(selection+nav+count)%count; return EggOutcome::Open; } // never decide a line scrolled to unread
  if(!confirm) return EggOutcome::Open;
  if(stage==EggStage::Brief) {
   if(selection==0) { close(); startMarch=true; return EggOutcome::MarchRequested; }
   if(selection==1 && lastMarchDispersed) { option=2; return EggOutcome::Resolved; }
   close(); deferredAt=clock; return EggOutcome::Closed;
  }
  if(selection==0 && eggMarched(log)) { option=eggEarnedOption(log); return EggOutcome::Resolved; }
  close(); deferredAt=clock; return EggOutcome::Closed;
 }
 std::string text(const std::array<const char*,2>& beats,const std::array<const char*,3>& options,const QuestLog& log) const {
  std::string out="[Fourth Egg Syndrome] ";
  if(stage==EggStage::Debrief) {
   out+="You are back from the march. ";
   out+=eggOutcomeLine(eggEarnedOption(log));
   out+="\n";
   out+=std::string(selection==0?"> ":"  ")+"Tell the activists: "+options[static_cast<std::size_t>(std::clamp(eggEarnedOption(log),0,2))]+"\n";
   out+=std::string(selection==1?"> ":"  ")+"Not now\n";
   out+="Left stick up/down: choose | Cross/R1: decide | Circle: back.";
   return out;
  }
  out+=std::string(beats[1])+"\n";
  if(lastMarchDispersed) out+="Final march ("+std::to_string(dispersals)+"/"+std::to_string(kEggMaxDispersals)+" dispersed): if they lose heart again, the march fails!\n";
  out+="Lead the march to "+venueLine+". They walk slower than you and only follow a leader they can see: stay close, and bring them through each gate with you. ";
  out+="At the venue, press Confirm to face the chicken at full strength, or hold the venue with them for ten seconds while they give the speech.\n";
  out+=std::string(selection==0?"> ":"  ")+"Lead the march\n";
  if(lastMarchDispersed) out+=std::string(selection==1?"> ":"  ")+options[2]+" (no reward)\n";
  out+=std::string(selection==count()-1?"> ":"  ")+"Not now\n";
  out+="Left stick up/down: choose | Cross/R1: decide | Circle: back.";
  return out;
 }
 int count() const { return stage==EggStage::Brief?(lastMarchDispersed?3:2):2; }
};
} // namespace ramen
