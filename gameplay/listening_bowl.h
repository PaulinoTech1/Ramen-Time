#pragma once
// The Listening Bowl (story quest 10), made playable: holding the room.
//
// A practitioner of active listening sits at the counter and does not
// order. A regular is about to tell her his week. At the counter she
// asks the party for one thing: keep the room quiet enough for him to
// say it. In the Market's north-west corner the two of them sit on a
// bench, and the party sits on the stool beside it.
//
// He tells his week in ten parts. A part is heard when someone in the
// party stays within earshot of the bench for at least half of it, and
// nothing loud reaches the bench while he says it. Loud things keep
// heading for the bench from the corners of the hall: a vendor calling
// prices, a man on speakerphone, a kid with a squeaky rubber chicken, a
// cart with one loud wheel. Walk up to one before it gets close and it
// goes quiet and turns away. If it gets close, he stops talking, and
// that part of his week is lost.
//
// The game in it: the noise has to be met outside earshot (it drowns
// him from further away than you can hear him), so every trip out costs
// listening time, and later in the week two loud things come at once
// from different corners. Standing still hears almost nothing; chasing
// everything without coming back hears almost nothing either.
//
// One of the loud things is different: in the middle of the week a
// customer in a grey coat walks over slowly to explain that listening
// is not a skill. Meeting him costs a trip like any other. Letting him
// reach the bench costs that part of the week, and opens the ending
// where he gets to say it. That is a choice made on the floor, not in a
// menu.
//
// The ending follows from the log, never from a menu pick:
//  - 7 or more parts heard: "Comfort" (option 0).
//  - 4 to 6 heard: "Unclear" (option 2).
//  - fewer: nothing to tell her yet; sit with them again. After three
//    sittings a thin log settles as "Unclear".
//  - if the man in the grey coat reached the bench, the debrief also
//    offers "Skepticism" (option 1), whatever the count.
//
// Chain state lives in QuestLog.marks[10] (persisted in RTQUEST): bit 7
// marks the format, the branch stage advanceParam (3) masks the step
// (1 = sitting with them, 2 = logged), bits 2..5 hold the parts heard
// and bit 6 records that the grey coat reached the bench. A byte
// without bit 7 reads as a fresh quest. The result stage carries 0. The
// run itself is transient.
//
// Theme strand (docs/narrative/ramen_society.md): the people for whom
// a bowl is an excuse to sit with someone. The regular, his week, the
// practitioner and the grey coat are made up; Elm Park and Shrewsbury
// Street are real Worcester places named in passing.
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
inline constexpr int kListeningQuest=10;
inline constexpr int kListenParts=10;
inline constexpr int kListenFormatBit=0x80;
inline constexpr int kListenHeardShift=2, kListenHeardMask=0x3C;
inline constexpr int kListenSkepticBit=0x40;
inline constexpr int kListenComfort=7; // parts heard for option 0
inline constexpr int kListenUnclear=4; // parts heard for option 2
// The bench in the Market's north-west corner: clear of the counter
// (|x| < 2.95 at z < -8.38), the Golden Chicken rematch disc (-5, -2),
// the Loom Works sign on the north wall (-4.8, -8.3), the rain spouts'
// row (z -1), Mara (0, -2), Abernathy (-4, 2) and the west gate (-6, 0).
inline constexpr float kListenBenchX=-4.2f, kListenBenchZ=-5.8f;
inline constexpr float kListenRegularX=-4.62f, kListenPractitionerX=-3.78f;
inline constexpr float kListenStoolX=-4.2f, kListenStoolZ=-4.7f, kListenStoolRadius=0.45f;
inline constexpr int kListenStoolDwell=45;
inline constexpr float kListenEarshot=1.6f;    // within this of the bench you can hear him
inline constexpr float kListenNoiseReach=2.6f; // anything loud this close drowns him
inline constexpr float kListenHushRadius=0.6f; // walk this close to a loud thing to quiet it
// Timing, in ticks (60 a second).
inline constexpr int kListenLeadTicks=120;  // he settles in before the first part
inline constexpr int kListenPartTicks=300;  // 5 s a part
inline constexpr int kListenHeardTicks=150; // in earshot for half of a part to hear it
inline constexpr int kListenLeaveTicks=90;  // a quieted noise walks off, then is gone
inline constexpr int kListenSkepticPart=5;  // the grey coat comes during the sixth part
inline constexpr int kListenPairsFrom=6;    // from the seventh part, two loud things at a time
inline constexpr int kListenMaxNoise=4;
inline constexpr int kListenScheduleCap=2*kListenParts;
inline constexpr int kListenRunTicks=kListenLeadTicks+kListenParts*kListenPartTicks;
// Where the loud things come in from: the hall's corners and aisles
// around the bench, each 4 to 5 units out, so a walk to meet one is
// always a walk out of earshot.
struct ListenSpawnDef { float x, z; };
inline constexpr std::array<ListenSpawnDef,5> kListenSpawns{{
 {-6.8f,-1.6f}, // the west gate
 {-6.8f,-8.9f}, // the north-west corner
 {-0.9f,-7.6f}, // the counter's west end
 {0.5f,-5.6f},  // the middle of the hall
 {-2.9f,-0.9f}, // the south aisle
}};
enum class ListenNoiseKind : std::uint8_t { Vendor, Speakerphone, Kid, Cart, Skeptic };
struct ListenNoiseDef { const char* name; float speed; const char* hush; const char* drown; };
inline constexpr std::array<ListenNoiseDef,5> kListenNoises{{
 {"a vendor calling dumpling prices", 0.017f,
  "You ask the vendor to call his prices a little further off. He winks and wanders back to his steamer.",
  "\"Dumplings! Six for five!\" He stops mid-sentence and waits it out. That part of his week is gone."},
 {"a man on speakerphone", 0.018f,
  "You point at the bench. The man on speakerphone mouths \"sorry\" and takes the call outside.",
  "A speakerphone conversation about a timeshare fills the corner. He stops talking."},
 {"a kid with a squeaky rubber chicken", 0.022f,
  "You and the kid reach an understanding about the rubber chicken. The kid wanders off, squeezing it very gently.",
  "SQUEAK. SQUEAK. He laughs, and loses the thread."},
 {"a cart with one loud wheel", 0.015f,
  "You steer the cart the long way round. Its wheel squeals somewhere else.",
  "The cart's wheel screams past the bench. He waits, and starts again somewhere else."},
 {"a customer in a grey coat", 0.013f,
  "You walk the man in the grey coat back toward the door. He explains, all the way there, that listening is not a skill. You listen.",
  "The man in the grey coat sits on the end of the bench and explains that listening is not a skill. She listens to him. The regular waits."},
}};
inline constexpr std::array<const char*,kListenParts> kListenPartLines{{
 "\"Monday the landlord put the rent on the shop up forty dollars. I laughed. What else do you do.\"",
 "\"Tuesday I fixed the walk-in myself. Four hours, and a video I did not trust.\"",
 "\"Wednesday my daughter called from Lowell. She asked how I was. I said fine.\"",
 "She asks him one question: \"Were you?\" He looks at his tea. \"No,\" he says, and seems surprised to hear it.",
 "\"Thursday a kid paid for a bowl in pennies. Exact change. I gave him a second egg.\"",
 "\"I used to make the broth with my brother. He moved to Florida in March. The broth is the same. It is not the same.\"",
 "\"Friday a burner went out in the lunch rush. I cooked on the one that works. Nobody noticed.\"",
 "\"I keep the radio on in the kitchen so it is not quiet.\" He has not said that out loud before.",
 "\"Saturday I walked to Elm Park and sat by the pond. I did not think about the rent once.\"",
 "\"I am going to call her back,\" he says. \"Properly.\" He finishes his tea.",
}};

inline int listenStepMask() {
 const QuestRecord* rec=questRecord(kListeningQuest);
 if(rec==nullptr) return 0;
 const QuestStageDef* stage=questStage(*rec,rec->dialogueHooks.branchStage);
 return stage!=nullptr?stage->advanceParam:0;
}
inline int listenMarks(const QuestLog& log) { return static_cast<int>(log.marks[static_cast<std::size_t>(kListeningQuest)]); }
inline int listenChainStep(const QuestLog& log) {
 const int m=listenMarks(log);
 if((m&kListenFormatBit)==0) return 0;
 const int step=m&listenStepMask();
 return step<=2?step:0;
}
inline bool listenSitting(const QuestLog& log) { return listenChainStep(log)==1; }
inline bool listenLogged(const QuestLog& log) { return listenChainStep(log)==2; }
inline int listenHeard(const QuestLog& log) { return listenLogged(log)?std::min(kListenParts,(listenMarks(log)&kListenHeardMask)>>kListenHeardShift):0; }
inline bool listenSkepticSpoke(const QuestLog& log) { return listenLogged(log) && (listenMarks(log)&kListenSkepticBit)!=0; }
inline void listenStart(QuestLog& log) {
 log.marks[static_cast<std::size_t>(kListeningQuest)]=static_cast<std::uint8_t>(kListenFormatBit|(1&listenStepMask()));
}
inline void listenRecord(QuestLog& log,int heard,bool skeptic) {
 const int h=std::clamp(heard,0,kListenParts);
 log.marks[static_cast<std::size_t>(kListeningQuest)]=static_cast<std::uint8_t>(kListenFormatBit|(2&listenStepMask())|(h<<kListenHeardShift)|(skeptic?kListenSkepticBit:0));
}
// The ending "Tell her what you heard" earns, in the record's option
// order (0 comfort, 2 unclear), or -1.
inline int listenEarnedOptionFor(bool logged,int heard) {
 if(!logged) return -1;
 if(heard>=kListenComfort) return 0;
 if(heard>=kListenUnclear) return 2;
 return -1;
}
inline int listenEarnedOption(const QuestLog& log) { return listenEarnedOptionFor(listenLogged(log),listenHeard(log)); }
inline bool listenQuestLive(const QuestLog& log) {
 return log.stages[static_cast<std::size_t>(kListeningQuest)]==2 && log.choices[static_cast<std::size_t>(kListeningQuest)]==0;
}
inline bool listenOnStool(AreaId area,float x,float z) {
 if(area!=AreaId::Market) return false;
 const float dx=x-kListenStoolX,dz=z-kListenStoolZ;
 return dx*dx+dz*dz<=kListenStoolRadius*kListenStoolRadius;
}
inline float listenBenchDistance(float x,float z) {
 const float dx=x-kListenBenchX,dz=z-kListenBenchZ;
 return std::sqrt(dx*dx+dz*dz);
}

// --- The sitting (transient). ---
enum class ListenEvent { None, Begin, PartStart, Coming, Hushed, Drowned, PartEnd, Finished };
struct ListenNoise {
 bool live{}; bool leaving{}; ListenNoiseKind kind{ListenNoiseKind::Vendor};
 float x{}, z{}; int ticks{};
 const ListenNoiseDef& def() const { return kListenNoises[static_cast<std::size_t>(kind)]; }
};
struct ListenCue { int tick{-1}; int spawn{}; ListenNoiseKind kind{ListenNoiseKind::Vendor}; };
struct ListeningRun {
 bool active{};
 int tick{};
 std::array<ListenCue,kListenScheduleCap> cues{};
 int cueCount{};
 std::array<ListenNoise,kListenMaxNoise> noises{};
 std::array<std::uint8_t,kListenParts> drowned{};
 std::array<std::int16_t,kListenParts> earTicks{};
 std::array<std::int8_t,kListenParts> results{}; // per part: 0 not yet, 1 heard, -1 lost
 int heard{}, hushed{}, lost{};
 bool skepticSpoke{}, inEarshot{};
 int lastNoise{-1}; // index into noises of the last noise an event names
 bool lastHeard{};
 std::uint32_t rng{1};
 std::uint32_t next() { rng=rng*1664525u+1013904223u; return rng>>8; }
 int part() const { return tick<kListenLeadTicks?-1:std::min(kListenParts-1,(tick-kListenLeadTicks)/kListenPartTicks); }
 int partTick() const { return tick<kListenLeadTicks?0:(tick-kListenLeadTicks)%kListenPartTicks; }
 int approaching() const {
  int n=0;
  for(const auto& z:noises) if(z.live && !z.leaving) ++n;
  return n;
 }
 void start(int attempt) {
  *this=ListeningRun{};
  active=true;
  // Deterministic per attempt: another sitting is a new week of noise.
  rng=static_cast<std::uint32_t>(std::max(0,attempt))*2246822519u+0x3C6EF372u;
  // The first part is quiet, so the room teaches itself. One loud
  // thing a part after that; two at once, from different corners, in
  // the last four. The grey coat comes during the sixth, with
  // something ordinary and loud behind him.
  for(int p=1;p<kListenParts;p++) {
   const int base=kListenLeadTicks+p*kListenPartTicks;
   const int first=base+30+static_cast<int>(next()%90u);
   const int a=static_cast<int>(next()%kListenSpawns.size());
   if(p==kListenSkepticPart) {
    // The grey coat walks in slowly at the start of the part, and
    // something ordinary and loud comes from another corner after him.
    addCue(base+20,a,ListenNoiseKind::Skeptic);
    addCue(first+40,(a+1+static_cast<int>(next()%(kListenSpawns.size()-1)))%static_cast<int>(kListenSpawns.size()),static_cast<ListenNoiseKind>(next()%4u));
    continue;
   }
   addCue(first,a,static_cast<ListenNoiseKind>(next()%4u));
   if(p>=kListenPairsFrom) {
    const int b=(a+1+static_cast<int>(next()%(kListenSpawns.size()-1)))%static_cast<int>(kListenSpawns.size());
    addCue(first+50+static_cast<int>(next()%40u),b,static_cast<ListenNoiseKind>(next()%4u));
   }
  }
 }
 void addCue(int t,int spawn,ListenNoiseKind kind) {
  if(cueCount>=kListenScheduleCap) return;
  cues[static_cast<std::size_t>(cueCount++)]=ListenCue{t,spawn,kind};
 }
 void abandon() { *this=ListeningRun{}; }
 // One exploration tick. walkers are this tick's positions; humans the
 // human slots (companions neither listen nor quiet anyone). Returns
 // the first event of the tick; the run never needs more than one a
 // tick to be followed, and the log keeps every count.
 ListenEvent step(const std::array<WorldWalker,12>& walkers,unsigned humans) {
  if(!active) return ListenEvent::None;
  ListenEvent ev=ListenEvent::None;
  auto note=[&ev,this](ListenEvent e,int noise=-1) { if(ev==ListenEvent::None || e==ListenEvent::Drowned || e==ListenEvent::Finished) { ev=e; if(noise>=0) lastNoise=noise; } };
  if(tick==0) note(ListenEvent::Begin);
  // Loud things come in on their cue.
  for(int c=0;c<cueCount;c++) {
   const auto& cue=cues[static_cast<std::size_t>(c)];
   if(cue.tick!=tick) continue;
   for(int k=0;k<kListenMaxNoise;k++) {
    auto& z=noises[static_cast<std::size_t>(k)];
    if(z.live) continue;
    const auto& sp=kListenSpawns[static_cast<std::size_t>(cue.spawn)];
    z=ListenNoise{true,false,cue.kind,sp.x,sp.z,0};
    note(ListenEvent::Coming,k);
    break;
   }
  }
  const int p=part();
  // Who is close enough to hear him this tick.
  inEarshot=false;
  for(unsigned i=0;i<12;i++) {
   if((humans&(1u<<i))==0) continue;
   if(listenBenchDistance(walkers[i].x,walkers[i].z)<=kListenEarshot) { inEarshot=true; break; }
  }
  if(p>=0 && inEarshot) earTicks[static_cast<std::size_t>(p)]=static_cast<std::int16_t>(earTicks[static_cast<std::size_t>(p)]+1);
  // The loud things walk in; meeting one quiets it, reaching the bench
  // drowns him.
  for(int k=0;k<kListenMaxNoise;k++) {
   auto& z=noises[static_cast<std::size_t>(k)];
   if(!z.live) continue;
   ++z.ticks;
   const float dx=kListenBenchX-z.x, dz=kListenBenchZ-z.z;
   const float d=std::sqrt(dx*dx+dz*dz);
   if(z.leaving) {
    if(d>1e-4f) { z.x-=dx/d*0.03f; z.z-=dz/d*0.03f; }
    if(z.ticks>=kListenLeaveTicks) z=ListenNoise{};
    continue;
   }
   bool met=false;
   for(unsigned i=0;i<12 && !met;i++) {
    if((humans&(1u<<i))==0) continue;
    const float hx=walkers[i].x-z.x, hz=walkers[i].z-z.z;
    met=hx*hx+hz*hz<=kListenHushRadius*kListenHushRadius;
   }
   if(met) { z.leaving=true; z.ticks=0; ++hushed; note(ListenEvent::Hushed,k); continue; }
   if(d<=kListenNoiseReach) {
    if(p>=0) drowned[static_cast<std::size_t>(p)]=1;
    if(z.kind==ListenNoiseKind::Skeptic) skepticSpoke=true;
    z.leaving=true; z.ticks=0; note(ListenEvent::Drowned,k);
    continue;
   }
   const float step=std::min(z.def().speed,d);
   z.x+=dx/d*step; z.z+=dz/d*step;
  }
  ++tick;
  if(tick>=kListenLeadTicks && (tick-kListenLeadTicks)%kListenPartTicks==0) {
   // A part ends: heard if someone stayed in earshot for half of it and
   // nothing loud reached the bench.
   const int done=(tick-kListenLeadTicks)/kListenPartTicks-1;
   if(done>=0 && done<kListenParts) {
    lastHeard=drowned[static_cast<std::size_t>(done)]==0 && earTicks[static_cast<std::size_t>(done)]>=kListenHeardTicks;
    results[static_cast<std::size_t>(done)]=static_cast<std::int8_t>(lastHeard?1:-1);
    if(lastHeard) ++heard; else ++lost;
    note(ListenEvent::PartEnd);
   }
   if(tick>=kListenRunTicks) { active=false; note(ListenEvent::Finished); return ev; }
  }
  if(tick>=kListenLeadTicks && (tick-kListenLeadTicks)%kListenPartTicks==0 && ev==ListenEvent::None) note(ListenEvent::PartStart);
  return ev;
 }
};

// --- Lines. ---
inline std::string listenGoalText(const ListeningRun& run) {
 if(!run.active) return "";
 const int p=run.part();
 std::string out="The Listening Bowl: ";
 if(p<0) out+="he is settling in. Stay near the bench; head off anything loud before it gets close.";
 else {
  out+="part "+std::to_string(p+1)+" of "+std::to_string(kListenParts)+", "+std::to_string(run.heard)+" heard. ";
  if(!run.inEarshot) out+="You are too far from the bench to hear him.";
  else if(run.drowned[static_cast<std::size_t>(p)]!=0) out+="He has stopped. He waits for the noise to pass.";
  else out+=kListenPartLines[static_cast<std::size_t>(p)];
 }
 const int n=run.approaching();
 if(n>0) out+=" "+std::to_string(n)+(n==1?" loud thing is":" loud things are")+" heading for the bench.";
 return out;
}
inline std::string listenComingText(const ListeningRun& run) {
 if(run.lastNoise<0) return "";
 const auto& z=run.noises[static_cast<std::size_t>(run.lastNoise)];
 if(z.kind==ListenNoiseKind::Skeptic) return "A customer in a grey coat is walking slowly toward the bench. \"Listening is not a skill,\" he is saying to nobody. \"It is just not talking.\"";
 std::string name=z.def().name;
 if(!name.empty()) name[0]=static_cast<char>(name[0]-'a'+'A');
 return name+" is heading for the bench.";
}
inline std::string listenFinishedText(const ListeningRun& run) {
 std::string out="He finishes his tea. You heard "+std::to_string(run.heard)+" of "+std::to_string(kListenParts)+" parts of his week. ";
 out+=listenEarnedOptionFor(true,run.heard)<0?"That is not much to tell her. Take it to the counter, or sit with them again.":"Tell her at the counter.";
 return out;
}
inline std::string listenWaitingLine() {
 return "The Listening Bowl: the practitioner and the regular are on the bench in the Market's north-west corner. Sit on the empty stool beside them to start.";
}
inline constexpr const char* kListenLeftText="He stops talking when you go. \"Another time,\" she says. Sit on the stool again when you are ready to hear the whole week.";

// --- The brief and debrief at the counter. ---
enum class ListenStage { Closed, Brief, Debrief };
enum class ListenOutcome { Open, Started, Resolved, Closed };
enum class ListenRow { Tell, Skeptic, Again };
struct ListeningModal {
 ListenStage stage{ListenStage::Closed};
 int selection{}; int option{-1}; int deferredAt{-1}; int attempts{};
 static constexpr int kMaxAttempts=3;
 bool canRetry() const { return attempts<kMaxAttempts; }
 std::array<bool,12> confirmHeld{}, navHeld{}, backHeld{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); backHeld.fill(true); }
 bool open() const { return stage!=ListenStage::Closed; }
 void begin(ListenStage s) { stage=s; selection=0; option=-1; requireRelease(); }
 void close() { stage=ListenStage::Closed; requireRelease(); }
 // The debrief's rows: what you heard, the grey coat when he reached
 // the bench, then another sitting.
 static int rowCount(const QuestLog& log,ListenStage s) { return s==ListenStage::Debrief && listenSkepticSpoke(log)?3:2; }
 static ListenRow row(const QuestLog& log,int index) {
  if(index==0) return ListenRow::Tell;
  if(index==1 && listenSkepticSpoke(log)) return ListenRow::Skeptic;
  return ListenRow::Again;
 }
 ListenOutcome step(const std::array<Input,12>& in,unsigned presence,int clock,QuestLog& log,int hostSlot=-1) {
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
  if(!open()) return ListenOutcome::Closed;
  const int rows=rowCount(log,stage);
  selection=((selection%rows)+rows)%rows;
  if(back) { close(); deferredAt=clock; return ListenOutcome::Closed; }
  if(nav!=0) { selection=(selection+nav+rows)%rows; return ListenOutcome::Open; }
  if(!confirm) return ListenOutcome::Open;
  if(stage==ListenStage::Brief) {
   if(selection==0) { listenStart(log); close(); deferredAt=clock; return ListenOutcome::Started; }
   close(); deferredAt=clock; return ListenOutcome::Closed;
  }
  const ListenRow r=row(log,selection);
  if(r==ListenRow::Tell) {
   const int earned=listenEarnedOption(log);
   if(earned<0 && (canRetry() || !listenLogged(log))) return ListenOutcome::Open; // nothing to tell yet while sittings remain
   option=earned>=0?earned:2; return ListenOutcome::Resolved;
  }
  if(r==ListenRow::Skeptic) { option=1; return ListenOutcome::Resolved; }
  if(!canRetry() && listenLogged(log)) { close(); deferredAt=clock; return ListenOutcome::Closed; }
  listenStart(log); close(); deferredAt=clock; return ListenOutcome::Started;
 }
 std::string text(const std::array<const char*,2>& beats,const QuestLog& log) const {
  std::string out="[The Listening Bowl] ";
  if(stage==ListenStage::Debrief) {
   const int earned=listenEarnedOption(log);
   if(!listenLogged(log)) out+="She is still on the bench with him. It is in the Market's north-west corner: sit on the empty stool beside them.\n";
   else {
    out+="You heard "+std::to_string(listenHeard(log))+" of "+std::to_string(kListenParts)+" parts of his week.";
    out+=earned==0?" He said the whole of it, and someone heard it."
     :earned==2?" You heard some of it. Not enough to say what it did."
     :" Most of it was lost to the room.";
    if(listenSkepticSpoke(log)) out+=" The man in the grey coat got to the bench and said his piece. He is still saying it.";
    out+="\n";
   }
   const int rows=rowCount(log,stage);
   for(int k=0;k<rows;k++) {
    out+=std::string(selection==k?"> ":"  ");
    const ListenRow r=row(log,k);
    if(r==ListenRow::Tell) out+="Tell her what you heard"+std::string(earned<0 && (canRetry() || !listenLogged(log))?" (hear more of his week first)":earned<0?" (unclear: the room was too loud)":"");
    else if(r==ListenRow::Skeptic) out+="Let the man in the grey coat have his say";
    else if(!canRetry() && listenLogged(log)) out+="Not now (all 3 sittings used)";
    else out+=listenLogged(log)?"Sit with them again ("+std::to_string(kMaxAttempts-attempts)+" left)":"Go and sit with them";
    out+="\n";
   }
   out+="Left stick up/down: choose | Cross/R1: decide | Circle: back.";
   return out;
  }
  out+=std::string(beats[1])+"\n";
  out+="She does not ask you to talk. 'He is about to tell me his week,' she says. 'The room is loud. Keep it quiet enough for him to say it.'\n";
  out+="In the Market's north-west corner, sit on the empty stool by their bench. While he talks, stay close enough to hear him, and walk out to meet anything loud before it reaches the bench. You cannot do both at once.\n";
  out+=std::string(selection==0?"> ":"  ")+"Sit with them\n";
  out+=std::string(selection==1?"> ":"  ")+"Not now\n";
  out+="Left stick up/down: choose | Cross/R1: decide | Circle: back.";
  return out;
 }
};

inline bool validListeningBowl() {
 if(listenStepMask()!=3) return false;
 if((listenStepMask()&(kListenFormatBit|kListenHeardMask|kListenSkepticBit))!=0) return false;
 if((kListenParts<<kListenHeardShift)>kListenHeardMask) return false;
 if((kListenHeardMask&kListenSkepticBit)!=0) return false;
 // The stool is in earshot; the noise drowns him from outside it; every
 // spawn is beyond the noise's reach and inside the walk bounds, clear
 // of the counter.
 if(listenBenchDistance(kListenStoolX,kListenStoolZ)>=kListenEarshot) return false;
 if(kListenNoiseReach-kListenHushRadius<=kListenEarshot) return false;
 for(const auto& sp:kListenSpawns) {
  if(listenBenchDistance(sp.x,sp.z)<=kListenNoiseReach+1.f) return false;
  if(std::abs(sp.x)>7.f || std::abs(sp.z)>9.28f) return false;
  if(std::abs(sp.x)<2.95f && sp.z< -8.38f) return false;
 }
 if(kListenHeardTicks*2>kListenPartTicks) return false;
 const QuestRecord* rec=questRecord(kListeningQuest);
 const QuestStageDef* branch=rec!=nullptr?questStage(*rec,rec->dialogueHooks.branchStage):nullptr;
 if(branch==nullptr || branch->optionCount!=3) return false;
 // Legacy and corrupt bytes read as a fresh quest.
 for(int m=0;m<256;m++) {
  QuestLog log; log.marks[static_cast<std::size_t>(kListeningQuest)]=static_cast<std::uint8_t>(m);
  if((m&kListenFormatBit)==0 && listenChainStep(log)!=0) return false;
 }
 return kListenSkepticPart>0 && kListenSkepticPart<kListenParts;
}
}
