// Phase/stage display (Batch P2, A10): the counts behind the HUD's
// single-home phase-count table, pinned against the encounter
// definitions, plus the transition-beats display text. The registry
// carries no phase/stage-count field, so the campaign HUD reads one
// table (FightHudPolicy.phaseLine); this suite pins every boss's
// count by driving the real encounter from full HP to 1 HP and
// recording the highest slot-124 value the snapshot derivation
// would serve (Susano stage when positive, else the boss phase,
// else the opening arena phase). The opening fight's count is
// pinned against makeOpeningFight's finalPhase. The beats display
// text is pinned here and in FightHudPolicyChecks; the skip token
// literal is shared, so a change breaks loudly on one side or the
// other. The snapshot derivation itself lives in native.cpp, which
// is not host-compiled; this suite pins the values it reads.
#include <iostream>
#include <memory>
#include <string>
#include "../gameplay/session.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static long checks=0;
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
// Defeat every regional chicken (all fourteen seals). A defeated record
// needs encountered + bestPhase>=1 to stay valid.
static void grantSeals(Session& s) {
 for(const auto& def:kBossDefs) {
  if(std::string(def.tier)!="regional") continue;
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(def.id)];
  r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
 }
}
static void openSusanoGate(Session& s) {
 grantSeals(s);
 s.domain.domainUnlocked=true; s.domain.domainActivatedOnFinalGolden=true; s.domain.domainLastSpentDay=1;
 require(susanoGateOpen(s.bossProgress,s.domain),"the Susano gate opens with seals, unlock, activation, and a spent charge");
}
// Resolve the regional entrance cinematic the way a player would, when
// the boss has one. Susano has no intro def: the fight steps directly.
static void skipIntro(Session& s,unsigned presence) {
 int t=0;
 for(;t<60 && s.cinematicDef==nullptr;++t) s.step(idle(),presence);
 if(s.cinematicDef==nullptr) return;
 t=0; for(;t<500 && s.cinematic.state!=QteState::AwaitingInput;++t) s.step(idle(),presence);
 require(s.cinematic.state==QteState::AwaitingInput,"the intro prompt opens");
 auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,presence);
 t=0; for(;t<1000 && s.cinematicDef!=nullptr;++t) s.step(idle(),presence);
 require(s.cinematicDef==nullptr,"the intro finishes");
}
// The slot-124 value, mirroring the snapshot derivation in native.cpp:
// the Susano stage when positive, else the boss phase.
static int slot124(const Session& s) {
 const int stage=s.regional->susanoStage();
 return stage>0?stage:s.regional->bossPhase();
}
// Drive a live regional fight from full HP to 1 HP and record the
// highest slot-124 value observed. Players are restored every tick
// so the boss keeps stepping (no wipe ends the drive early); the
// boss takes no damage from idle players, so 1 HP never defeats it.
static int sweepMaxSlot124(Session& s,unsigned presence) {
 skipIntro(s,presence);
 s.regional->setBossHealth(1);
 int maxSeen=slot124(s);
 for(int t=0;t<900;++t) {
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) s.regional->arena().players[i].health=100;
  s.step(idle(),presence);
  require(s.regionalActive(),"the sweep fight stays active");
  maxSeen=std::max(maxSeen,slot124(s));
 }
 return maxSeen;
}
int main() {
 // --- Every boss's slot-124 maximum, against the encounter definitions ---
 // Expected counts: Golden 3 phases, Susano 5 stages, every other
 // boss one pool (slot 124 stays 0, no HUD line). The table below is
 // written from the encounter headers (syncPhaseToHealth thresholds
 // and the no-op syncs); the sweep proves the running encounters
 // agree, and FightHudPolicyChecks pins the Java table to agree too.
 {
  const BossId singles[]={BossId::KettleWarden,BossId::CensusHen,BossId::Glassbeak,BossId::RailConductor,
   BossId::BrineMatriarch,BossId::ChalkComb,BossId::LatticeBantam,BossId::BlizzardBroody,
   BossId::OrchardHen,BossId::ChimneyRooster,BossId::Bellringer,BossId::ArchivistChick,
   BossId::BrothBroker,BossId::LanternFowl,BossId::ChashuEmperor,BossId::TonkotsuTitan,
   BossId::TruffleTyrant};
  for(const BossId id:singles) {
   HEAP_SESSION(s);
   s.opening=MarketOpening::afterOrder();
   require(s.startRegionalFight(id,1),"the regional fight starts");
   require(slot124(s)==0,"a single-pool boss starts at slot 124 zero");
   require(sweepMaxSlot124(s,1)==0,"a single-pool boss never reports a phase or stage");
  }
  HEAP_SESSION(golden);
  golden.opening=MarketOpening::afterOrder();
  grantSeals(golden);
  require(golden.startGoldenRematch(1),"the Golden rematch starts");
  require(golden.regional->bossPhase()==1,"the Golden rematch starts in phase 1");
  require(golden.regional->susanoStage()==0,"the Golden fight is not a Susano stage");
  require(sweepMaxSlot124(golden,1)==3,"the Golden rematch reaches phase 3 and no higher");
  HEAP_SESSION(susano);
  susano.opening=MarketOpening::afterOrder();
  openSusanoGate(susano);
  require(susano.startSusanoFight(1),"the Susano fight starts");
  require(susano.regional->susanoStage()==1,"Susano starts at stage 1");
  require(susano.regional->bossPhase()==0,"Susano has no phase field; the stage is the phase");
  require(sweepMaxSlot124(susano,1)==5,"Susano reaches stage 5 and no higher");
 }
 // --- The opening fight: three phases, starting at phase 1 ---
 {
  const Arena opening=makeOpeningFight();
  require(opening.finalPhase==3,"the opening fight runs three phases");
  require(opening.boss.phase==1,"the opening fight starts in phase 1");
 }
 // --- The transition-beats display text ---
 {
  TransitionCutscene t;
  require(transitionBeatDisplay(t).empty(),"an inactive runner serves no beats text");
  const Inputs in=idle();
  t.begin(1,1.f,1.f,in);
  require(t.inBeats(),"the P1 to P2 beats run after begin");
  require(transitionBeatDisplay(t)=="PHOENIX FLOWER\nSKIPPABLE","the P1 to P2 beats serve the title plus the skip token");
  require(t.transitionTo()==2,"the P1 to P2 beats target phase 2");
  t.reset();
  t.begin(2,1.f,1.f,in);
  require(transitionBeatDisplay(t)=="POLTRIUMPH\nSKIPPABLE","the P2 to P3 beats serve the title plus the skip token");
  require(t.transitionTo()==3,"the P2 to P3 beats target phase 3");
  // The video phase freezes the runner at Fall: the text is served
  // then too (the video overlay covers the HUD while it plays, and
  // the line reads again the moment the beats resume).
  require(t.beat==TransitionBeat::Fall,"a fresh runner sits at Fall, the video-frozen beat");
  require(!transitionBeatDisplay(t).empty(),"the frozen Fall beat serves the beats text");
  // The token is content-free: it matches no QTE action, so the
  // central cue stays hidden during the beats.
  const std::string beats=transitionBeatDisplay(t);
  const std::string token=beats.substr(beats.find('\n')+1);
  require(token=="SKIPPABLE","the beats token is SKIPPABLE");
  for(const QteAction a:{QteAction::Dodge,QteAction::Confirm,QteAction::DirectionLeft,QteAction::DirectionRight,QteAction::HoldRelease,QteAction::Mash})
   require(token!=QteSequence::promptText(a),"the beats token matches no QTE action");
  // Driven: the text serves through every beat and stops at the QTE.
  t.reset();
  t.begin(1,1.f,1.f,in);
  bool handedOff=false;
  for(int tick=0;tick<1000 && !handedOff;++tick) {
   require(!transitionBeatDisplay(t).empty(),"the beats text serves on every beat tick");
   handedOff=t.step(in,1);
  }
  require(handedOff,"the beats hand off to the ending QTE");
  require(t.beat==TransitionBeat::Qte,"the runner sits at the QTE beat after handoff");
  require(transitionBeatDisplay(t).empty(),"the QTE beat serves no beats text: the live prompt owns the cue");
  // An out-of-range transition target serves nothing (fail closed).
  t.reset();
  t.beat=TransitionBeat::Fall; t.fromPhase=0;
  require(t.inBeats(),"the malformed runner claims to run beats");
  require(transitionBeatDisplay(t).empty(),"an out-of-range transition target serves no beats text");
  // A skipped runner serves nothing: the skip edge ends the beats.
  t.reset();
  t.begin(1,1.f,1.f,in);
  auto skip=idle(); skip[0].aimHold=true;
  require(t.step(skip,1),"a fresh L2 edge ends the beats");
  require(t.skipped,"the skip is recorded");
  require(transitionBeatDisplay(t).empty(),"a skipped runner serves no beats text");
 }
 std::cout<<"phase stage display: "<<checks<<" checks passed\n";
 return 0;
}
