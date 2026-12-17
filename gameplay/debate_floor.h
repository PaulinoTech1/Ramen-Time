#pragma once
// The Great Ramen Debate (story quest 6): the floor.
// The counter modal (debate.h) is where the argument is built: a
// position, then the evidence that supports it. A sound argument used
// to settle the debate on the spot, so the whole quest was two menu
// picks. Now it earns the floor. The moderator chalks a square in the
// Market courtyard and swings a lamp across it. Stand in the light and
// you speak; the two opposing teams throw paper objections at whoever
// holds the light. Deliver eight points before three objections land
// or the clock runs out, and the motion is carried: the choice is
// recorded the moment the room applauds (Session::stepDebateFloor).
// A lost floor costs nothing but the attempt: step back onto the
// podium and the moderator calls the room to order again.
//
// marks[6] layout (only the chain step persists; a floor run is
// transient): bit 7 is the format flag, bits 0-1 the step (1 = argued
// and waiting for the floor), bits 2-3 the argued position. A byte
// without the format flag, or with a position past the three, reads as
// step 0: the counter offers the argument again and rewrites it.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include "arena.h"
#include "quest_records.h"
#include "quests.h"
#include "world.h"
namespace ramen {
inline constexpr int kDebateQuest=6;
inline constexpr std::uint8_t kDebateFloorFormat=0x80;
inline constexpr std::uint8_t kDebateFloorStepMask=0x03;
inline constexpr std::uint8_t kDebateFloorWaiting=0x01;
// The chalk square: open courtyard stone, clear of the counter, the
// awning spouts (z = -1), the gates and every prop collider.
inline constexpr float kFloorCx=1.5f, kFloorCz=2.25f, kFloorHx=1.9f, kFloorHz=1.5f;
inline constexpr float kPodiumX=1.5f, kPodiumZ=0.45f, kPodiumRadius=0.5f;
inline constexpr int kPodiumDwellTicks=45;
// The lamp: a pool of light that glides across the square.
inline constexpr float kLightRadius=0.7f, kLightSpeed=1.1f/60.f, kLightInset=0.5f;
// The speech: eight points, each held in the light for 1.2 s.
inline constexpr int kFloorPoints=8, kTicksPerPoint=72;
inline constexpr int kFloorComposure=3;
inline constexpr int kFloorTimeTicks=2700; // 45 s
// Objections: a wind-up the player can read, then a paper ball thrown
// straight at where the speaker stands at release.
inline constexpr int kObjectionWindup=36, kObjectionFirstGap=150, kObjectionMinGap=70, kObjectionGapStep=8;
inline constexpr float kObjectionSpeed=4.2f/60.f, kObjectionHitRadius=0.45f;
inline constexpr float kObjectionLead=1.0f; // share of the lamp's travel during the flight that the throw leads by
inline constexpr float kThrowerLeftX=-1.1f, kThrowerRightX=4.1f, kThrowerZ=kFloorCz;
inline constexpr int kFloorMaxBalls=4;

// The step mask comes from the record's branch stage advanceParam (3),
// like the other chained branches; validDebateFloor pins it.
inline int debateFloorStepMask() {
 const QuestRecord* rec=questRecord(kDebateQuest);
 if(rec==nullptr) return 0;
 const QuestStageDef* stage=questStage(*rec,rec->dialogueHooks.branchStage);
 return stage!=nullptr?stage->advanceParam:0;
}
inline int debateFloorStep(const QuestLog& log) {
 const std::uint8_t m=log.marks[static_cast<std::size_t>(kDebateQuest)];
 if((m&kDebateFloorFormat)==0) return 0;
 if(((m>>2)&3)>=3) return 0;
 return m&debateFloorStepMask();
}
inline bool debateFloorLive(const QuestLog& log) {
 return log.stages[static_cast<std::size_t>(kDebateQuest)]==2 && log.choices[static_cast<std::size_t>(kDebateQuest)]==0;
}
inline bool debateOnFloor(const QuestLog& log) { return debateFloorLive(log) && debateFloorStep(log)==kDebateFloorWaiting; }
inline int debateFloorPosition(const QuestLog& log) {
 if(debateFloorStep(log)!=kDebateFloorWaiting) return -1;
 return (log.marks[static_cast<std::size_t>(kDebateQuest)]>>2)&3;
}
inline void debateTakeFloor(QuestLog& log,int position) {
 if(position<0 || position>=3) return;
 log.marks[static_cast<std::size_t>(kDebateQuest)]=static_cast<std::uint8_t>(kDebateFloorFormat|kDebateFloorWaiting|(position<<2));
}
inline void debateFloorReset(QuestLog& log) { log.marks[static_cast<std::size_t>(kDebateQuest)]=0; }
inline bool debateOnPodium(AreaId area,float x,float z) {
 if(area!=AreaId::Market) return false;
 const float dx=x-kPodiumX,dz=z-kPodiumZ;
 return dx*dx+dz*dz<=kPodiumRadius*kPodiumRadius;
}
inline bool debateInsideFloor(float x,float z) {
 return std::abs(x-kFloorCx)<=kFloorHx && std::abs(z-kFloorCz)<=kFloorHz;
}

// What each opposing team shouts as it throws, by argued position. The
// team that agrees with the argued position never throws.
// kFloorHeckles[position][k]: k = 0 for the left thrower, 1 for the right.
inline constexpr std::array<std::array<const char*,2>,3> kFloorHeckleTeams{{
 {{"The defending team","The third team"}},
 {{"The attacking team","The third team"}},
 {{"The attacking team","The defending team"}},
}};
inline constexpr std::array<std::array<std::array<const char*,3>,2>,3> kFloorHeckles{{
 {{ {{"\"Almost nobody needs four. Why fight for nobody?\"","\"A rule nobody notices is a rule that works!\"","\"Count the plates, not the principles!\""}},
    {{"\"You have not asked the chickens!\"","\"EXHIBIT A has not been cross-examined!\"","\"Harm to whom? The egg was not consulted!\""}} }},
 {{ {{"\"Name one person this rule protects!\"","\"Reasonable to whom? Show the harm!\"","\"Rare is not the same as forbidden!\""}},
    {{"\"Your headcount forgot the chickens!\"","\"The chickens were never counted!\"","\"EXHIBIT A disagrees with your spreadsheet!\""}} }},
 {{ {{"\"A diagram is not evidence!\"","\"The chicken has no standing!\"","\"Point at the harm, not the hen!\""}},
    {{"\"Nobody needs four eggs, chickens or not!\"","\"Your exhibit has a marker problem!\"","\"Count the diners, not the birds!\""}} }},
}};
// The speech, one line per delivered point, by argued position.
inline constexpr std::array<std::array<const char*,kFloorPoints>,3> kFloorSpeech{{
 {{"\"The attacking team asked for one example of harm.\"","\"Nobody answered.\"","\"Not the defense, not the chair, not the chickens.\"","\"A rule needs a reason before it needs a sign.\"",
   "\"Four eggs have never hurt anyone at this counter.\"","\"The enforcement is the problem, not the eggs.\"","\"So the rule has no basis.\"","\"I rest my bowl.\""}},
 {{"\"The defending team counted the people who need four eggs.\"","\"They found almost none.\"","\"A rule that costs nobody anything is cheap to keep.\"","\"Three eggs feed every diner in this room.\"",
   "\"Nobody here is going hungry for the fourth.\"","\"Reasonable is not exciting.\"","\"Reasonable is just reasonable.\"","\"The rule can stay.\""}},
 {{"\"Look at EXHIBIT A.\"","\"Every egg in this argument came from a chicken.\"","\"Nobody asked the chickens about the fourth egg.\"","\"The supply chain has feathers.\"",
   "\"The rule is about eggs, so it is about chickens.\"","\"The chickens are the problem.\"","\"Respectfully, the chickens.\"","\"The prosecution rests on the hen.\""}},
}};

enum class FloorEvent { None, Objection, Thrown, Hit, Point, Won, Lost, TimedOut };
struct FloorBall { bool live{}; float x{}, z{}, vx{}, vz{}; int thrower{}; };
struct DebateFloorRun {
 bool active{}; int ticks{}; int position{};
 float lightX{kFloorCx}, lightZ{kFloorCz}, targetX{kFloorCx}, targetZ{kFloorCz};
 int points{}, pointTicks{}, composure{kFloorComposure}, hits{};
 int nextThrowIn{kObjectionFirstGap}, gap{kObjectionFirstGap}, windup{-1}, windupThrower{}, throws{};
 int heckle{}, lastPoint{-1};
 std::array<FloorBall,kFloorMaxBalls> balls{};
 std::uint32_t rng{1};
 std::uint32_t next() { rng=rng*1664525u+1013904223u; return rng>>8; }
 float unit() { return static_cast<float>(next()%10001u)/10000.f; }
 void start(int attempt,int argued) {
  *this=DebateFloorRun{}; active=true; position=std::clamp(argued,0,2);
  rng=static_cast<std::uint32_t>(attempt)*2246822519u+0x9E3779B9u;
  pickTarget();
 }
 void abandon() { *this=DebateFloorRun{}; }
 bool won() const { return points>=kFloorPoints; }
 bool finished() const { return won() || composure<=0 || ticks>=kFloorTimeTicks; }
 int ticksLeft() const { return std::max(0,kFloorTimeTicks-ticks); }
 bool winding() const { return windup>=0; }
 const char* windupTeam() const { return kFloorHeckleTeams[static_cast<std::size_t>(position)][static_cast<std::size_t>(windupThrower)]; }
 const char* windupLine() const { return kFloorHeckles[static_cast<std::size_t>(position)][static_cast<std::size_t>(windupThrower)][static_cast<std::size_t>(heckle%3)]; }
 float throwerX(int side) const { return side==0?kThrowerLeftX:kThrowerRightX; }
 void pickTarget() {
  for(int tries=0;tries<8;tries++) {
   const float x=kFloorCx-kFloorHx+kLightInset+unit()*2.f*(kFloorHx-kLightInset);
   const float z=kFloorCz-kFloorHz+kLightInset+unit()*2.f*(kFloorHz-kLightInset);
   const float dx=x-lightX,dz=z-lightZ;
   targetX=x; targetZ=z;
   if(dx*dx+dz*dz>=1.2f*1.2f) return;
  }
 }
 bool inLight(const WorldWalker& w) const { const float dx=w.x-lightX,dz=w.z-lightZ; return dx*dx+dz*dz<=kLightRadius*kLightRadius; }
 // The objection's target: the human closest to the light, the one
 // speaking. -1 when no human is present.
 int speaker(const std::array<WorldWalker,12>& walkers,unsigned humans) const {
  int best=-1; float bestD=1e9f;
  for(int i=0;i<12;i++) {
   if((humans&(1u<<i))==0) continue;
   const auto& w=walkers[static_cast<std::size_t>(i)];
   const float dx=w.x-lightX,dz=w.z-lightZ,d=dx*dx+dz*dz;
   if(d<bestD) { bestD=d; best=i; }
  }
  return best;
 }
 // One exploration tick. walkers are this tick's positions; humans the
 // human slots (companions neither speak nor draw objections).
 FloorEvent step(const std::array<WorldWalker,12>& walkers,unsigned humans) {
  if(!active) return FloorEvent::None;
  if(finished()) return FloorEvent::None;
  ++ticks;
  FloorEvent ev=FloorEvent::None;
  // The lamp glides toward its target, then picks the next.
  {
   const float dx=targetX-lightX,dz=targetZ-lightZ,d=std::sqrt(dx*dx+dz*dz);
   if(d<=kLightSpeed) { lightX=targetX; lightZ=targetZ; pickTarget(); }
   else { lightX+=dx/d*kLightSpeed; lightZ+=dz/d*kLightSpeed; }
  }
  // The balls in flight, then the hits.
  for(auto& b:balls) {
   if(!b.live) continue;
   b.x+=b.vx; b.z+=b.vz;
   if(b.x<kThrowerLeftX-0.5f || b.x>kThrowerRightX+0.5f || std::abs(b.z-kFloorCz)>kFloorHz+1.0f) { b.live=false; continue; }
   for(int i=0;i<12;i++) {
    if((humans&(1u<<i))==0) continue;
    const auto& w=walkers[static_cast<std::size_t>(i)];
    const float hx=w.x-b.x,hz=w.z-b.z;
    if(hx*hx+hz*hz<=kObjectionHitRadius*kObjectionHitRadius) {
     b.live=false; --composure; ++hits; pointTicks=0; ev=FloorEvent::Hit; break;
    }
   }
  }
  if(composure<=0) { composure=0; return FloorEvent::Lost; }
  // The speech: any human in the light speaks; one point per held stretch.
  bool speaking=false;
  for(int i=0;i<12;i++) if((humans&(1u<<i))!=0 && inLight(walkers[static_cast<std::size_t>(i)])) speaking=true;
  if(speaking && ev!=FloorEvent::Hit) {
   if(++pointTicks>=kTicksPerPoint) {
    pointTicks=0; ++points; lastPoint=points-1;
    if(won()) { for(auto& b:balls) b.live=false; return FloorEvent::Won; }
    ev=FloorEvent::Point;
   }
  }
  // Objections: wind up, then throw at the speaker's spot.
  if(windup>=0) {
   if(--windup<0) {
    const int target=speaker(walkers,humans);
    if(target>=0) {
     const auto& w=walkers[static_cast<std::size_t>(target)];
     const float sx=throwerX(windupThrower),sz=kThrowerZ;
     // They throw where the light is going, not where you stand: a
     // speaker who only drifts with the lamp walks into the paper, one
     // who watches the raised arm steps out of its path.
     float ax=w.x,az=w.z;
     {
      const float fx=w.x-sx,fz=w.z-sz,flight=std::sqrt(fx*fx+fz*fz)/kObjectionSpeed;
      const float lx=targetX-lightX,lz=targetZ-lightZ,ld=std::sqrt(lx*lx+lz*lz);
      if(ld>0.01f) { const float lead=std::min(flight*kLightSpeed*kObjectionLead,ld); ax+=lx/ld*lead; az+=lz/ld*lead; }
     }
     const float dx=ax-sx,dz=az-sz,d=std::sqrt(dx*dx+dz*dz);
     if(d>0.01f) {
      for(auto& b:balls) if(!b.live) { b={true,sx,sz,dx/d*kObjectionSpeed,dz/d*kObjectionSpeed,windupThrower}; break; }
      ++throws; if(ev==FloorEvent::None) ev=FloorEvent::Thrown;
     }
    }
    gap=std::max(kObjectionMinGap,gap-kObjectionGapStep); nextThrowIn=gap;
   }
  } else if(--nextThrowIn<=0) {
   windup=kObjectionWindup; windupThrower=throws%2; heckle=static_cast<int>(next()%3u);
   if(ev==FloorEvent::None) ev=FloorEvent::Objection;
  }
  if(ticks>=kFloorTimeTicks) return FloorEvent::TimedOut;
  return ev;
 }
};

// Guide and banner text.
inline std::string debateFloorGoalText(const DebateFloorRun& run) {
 std::string out="The Great Ramen Debate: point "+std::to_string(std::min(run.points+1,kFloorPoints))+" of "+std::to_string(kFloorPoints)
  +", composure "+std::to_string(run.composure)+" of "+std::to_string(kFloorComposure)+", "+std::to_string((run.ticksLeft()+59)/60)+" s left.";
 if(run.winding()) out+=" "+std::string(run.windupTeam())+" is about to throw an objection!";
 else out+=" Stay in the moderator's light and dodge the paper.";
 return out;
}
inline std::string debateFloorObjectionText(const DebateFloorRun& run) {
 return std::string(run.windupTeam())+" stands up: "+run.windupLine();
}
inline std::string debateFloorPointText(const DebateFloorRun& run) {
 const int p=std::clamp(run.lastPoint,0,kFloorPoints-1);
 return std::string("You: ")+kFloorSpeech[static_cast<std::size_t>(run.position)][static_cast<std::size_t>(p)];
}
inline std::string debateFloorWaitingLine() {
 return "The Great Ramen Debate: the room is waiting. Step onto the podium at the front of the chalk square in the courtyard.";
}
inline constexpr const char* kDebateFloorLostText="The paper lands one time too many, and you lose your place. The moderator lowers the lamp. Step back onto the podium when you are ready to try again.";
inline constexpr const char* kDebateFloorTimeText="The moderator calls time before your last point. Step back onto the podium when you are ready to try again.";
inline constexpr const char* kDebateFloorHitText="Objection! It hits you, and you lose your place in the point.";

inline bool validDebateFloor() {
 for(int p=0;p<3;p++) {
  QuestLog log; debateTakeFloor(log,p);
  if(debateFloorStep(log)!=kDebateFloorWaiting || ((log.marks[static_cast<std::size_t>(kDebateQuest)]>>2)&3)!=p) return false;
  for(int k=0;k<2;k++) { if(kFloorHeckleTeams[static_cast<std::size_t>(p)][static_cast<std::size_t>(k)]==nullptr) return false;
   for(int h=0;h<3;h++) { const char* s=kFloorHeckles[static_cast<std::size_t>(p)][static_cast<std::size_t>(k)][static_cast<std::size_t>(h)]; if(s==nullptr || *s==0) return false; } }
  for(int k=0;k<kFloorPoints;k++) { const char* s=kFloorSpeech[static_cast<std::size_t>(p)][static_cast<std::size_t>(k)]; if(s==nullptr || *s==0) return false; }
 }
 // Legacy and corrupt bytes read as step 0.
 for(int m=0;m<256;m++) {
  QuestLog log; log.marks[static_cast<std::size_t>(kDebateQuest)]=static_cast<std::uint8_t>(m);
  const bool format=(m&0x80)!=0, posOk=((m>>2)&3)<3;
  if(!format || !posOk) { if(debateFloorStep(log)!=0) return false; }
 }
 if(debateFloorStepMask()!=kDebateFloorStepMask) return false;
 // The square and the podium stay inside the courtyard's open stone.
 if(!debateInsideFloor(kFloorCx,kFloorCz) || debateInsideFloor(kPodiumX,kPodiumZ)) return false;
 return kFloorPoints*kTicksPerPoint<kFloorTimeTicks;
}
}
