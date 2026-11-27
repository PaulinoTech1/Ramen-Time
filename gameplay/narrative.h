#pragma once
#include "restaurant.h"
namespace ramen {
// Incremental event-driven story: stable numeric nodes, explicit conditions and persistent facts.
// Definitions are deliberately small; no unrelated world/cat systems or economy rewards.
enum class StoryEvent { CounterVisit, Acknowledge };
inline constexpr unsigned kAskedSpecials=1u,kWatchedQuietly=2u,kChoiceFlags=3u;
inline constexpr int kCustomerScenes=6;
inline constexpr const char* kCatFood="cat-safe ramen";
inline constexpr const char* kCatSafetyNotice="Fiction only: this game's cat-safe ramen is not a real-world feeding recommendation. Ordinary ramen can contain too much sodium, onion, garlic, and other unsuitable ingredients. Do not feed ordinary ramen to cats.";
struct StoryNode { int id; const char* title; const char* text; bool catPresent; };
inline constexpr std::array<StoryNode,kCustomerScenes> kCustomerStory{{
 {0,"The right ramen","A customer checks the specials board twice, then compares the small cup with the next bowl. CUSTOMER: Which portion comes with the special? No extra toppings. I'm finding the right ramen. Not sure I even like ramen. Cats? Not for me.",false},
 {1,"An empty bowl?","The same customer counts the toppings on the specials board, then orders the smallest portion without extras. A stray cat noses toward his bowl. CUSTOMER: Sorry, it's all gone.\nHe immediately slurps loudly. The cat looks at the decidedly unempty bowl, then at him.",true},
 {2,"Room by the stool","Again he compares portions before choosing the special. The stray returns. He starts to shoo it away, then moves his foot so it can sit beside the stool. CUSTOMER: That's the warm tile. Just don't trip anyone.",true},
 {3,"A separate bowl","He reads the specials, smooths two creased noodle tickets, and puts the topping slip back. The cat waits beside his stool. CUSTOMER: The usual little one. And what is that separate cat bowl on the board?\nCOOK: A separate cat-safe bowl. Prepared for the cat, never from our human broth.",true},
 {4,"The last portion","He searches each pocket, sets his last creased ticket down and declines the extras again. CUSTOMER: The little cat bowl today. That's the right ramen.\nHis last ramen is a portion of cat-safe ramen, prepared separately by the cook, never human broth. He slides it between himself and the stray, leaving the whole portion within its reach. The cat eats; his own spoon stays dry. Nothing else in his pockets has changed.",true},
 {5,"A familiar place","On another visit he still checks every special and compares the portions. The stray settles by his stool without being called. CUSTOMER: Leave that space, would you? Someone sits there.\nHe folds the topping slip away and makes room. No windfall, no reward, just a familiar place beside him.",true},
}};
struct StoryTransition { int from,to; StoryEvent event; unsigned anyFlags; int minVisits; };
inline constexpr std::array<StoryTransition,kCustomerScenes> kCustomerTransitions{{
 {0,1,StoryEvent::Acknowledge,0,1}, {1,2,StoryEvent::Acknowledge,kChoiceFlags,2},
 {2,3,StoryEvent::Acknowledge,kChoiceFlags,3}, {3,4,StoryEvent::Acknowledge,kChoiceFlags,4},
 {4,5,StoryEvent::Acknowledge,kChoiceFlags,5}, {5,6,StoryEvent::Acknowledge,kChoiceFlags,6}
}};
// Validate definitions before use/tests: stable IDs, missing references, invalid events,
// malformed conditions, duplicate/missing transitions and cycles/skips are rejected.
inline bool validateStoryDefinitions(const std::array<StoryNode,kCustomerScenes>& nodes,
 const std::array<StoryTransition,kCustomerScenes>& transitions) {
 std::array<bool,kCustomerScenes> outgoing{};
 for(int i=0;i<kCustomerScenes;i++) { const auto& n=nodes[static_cast<std::size_t>(i)]; if(n.id!=i || !n.title || !*n.title || !n.text || !*n.text) return false; }
 for(const auto& t:transitions) {
  if(t.from<0 || t.from>=kCustomerScenes || t.to!=t.from+1 || t.to>kCustomerScenes || t.event!=StoryEvent::Acknowledge || (t.anyFlags&~kChoiceFlags)!=0 || t.minVisits!=t.from+1) return false;
  if(outgoing[static_cast<std::size_t>(t.from)]) return false;
  outgoing[static_cast<std::size_t>(t.from)]=true;
 }
 for(bool found:outgoing) if(!found) return false;
 return true;
}
struct Narrative {
 int stage{},visits{}; unsigned events{},flags{}; // events is the durable acknowledged-node ledger
 bool ready{},active{}; // ready: this visit's scene has not been acknowledged yet
 int selection{},lineTicks{}; std::array<bool,12> confirmHeld{},navHeld{},talkHeld{};
 bool pendingConfirm{}; // transient: a fresh confirm edge inside the min-tick window, honored when the window expires (O2)
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); talkHeld.fill(true); pendingConfirm=false; }
 // Seed only the Collect guard from the live input level at counter
 // entry: a press that begins after entry is fresh, while a level held
 // at entry stays guarded until release. A slot that cannot talk yet
 // (absent, disconnected, or Cancel-held) seeds guarded too, so a
 // join, a reconnect, or a Cancel release on the first counter tick
 // after entry, while holding Collect, opens nothing without a fresh
 // press. Later state changes follow the live edge latch in step(),
 // which rewrites the guard every tick. Confirm and nav keep the
 // requireRelease default; talk() re-arms all three when a scene opens.
 void seedTalkRelease(const std::array<Input,12>& in,unsigned presence) { for(unsigned i=0;i<12;i++) talkHeld[i] = !((presence & (1u<<i)) != 0 && in[i].connected && !in[i].cancel) || in[i].collect; }
 bool complete() const { return stage==kCustomerScenes; }
 bool catPresent() const { return stage>0; }
 bool emit(StoryEvent event) {
  if(!validateStoryDefinitions(kCustomerStory,kCustomerTransitions)) return false;
  if(event==StoryEvent::CounterVisit) { visits=std::min(100000,visits+1); ready=!complete(); active=false; selection=0; lineTicks=0; requireRelease(); return true; }
  if(event!=StoryEvent::Acknowledge || !active || !ready || complete()) return false;
  const auto& t=kCustomerTransitions[static_cast<std::size_t>(stage)];
  if(visits<t.minVisits || (t.anyFlags!=0 && (flags&t.anyFlags)==0)) return false;
  if(stage==0) flags=selection==0?kAskedSpecials:kWatchedQuietly;
  events|=1u<<static_cast<unsigned>(stage); stage=t.to; ready=false; active=false; return true;
 }
 void talk() { active=true; selection=0; lineTicks=0; requireRelease(); }
 void close() { active=false; requireRelease(); }
 // Square observes/talks at the counter. Cross/R1 acknowledges; first scene has two choices.
 // After one scene, reopening only rereads it; another counter visit unlocks the next scene.
 void step(const std::array<Input,12>& in,unsigned presence) {
  if(lineTicks<100000) ++lineTicks;
  bool talkEdge=false,confirm=false; int nav=0;
  for(unsigned i=0;i<12;i++) {
   const bool connected=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
   const bool talkDown=connected && in[i].collect;
   talkEdge=talkEdge || (talkDown && !talkHeld[i]); talkHeld[i]=talkDown;
   const bool down=connected && (in[i].interact || in[i].fire);
   confirm=confirm || (down && !confirmHeld[i]); confirmHeld[i]=down;
   const float z=connected?Arena::safe(in[i].z):0.f;
   const int direction=z<-.5f?-1:z>.5f?1:0;
   if(direction!=0 && !navHeld[i] && nav==0) nav=direction;
   navHeld[i]=std::abs(z)>.3f;
  }
  if(!active) { if(talkEdge) talk(); return; }
  if(stage==0 && ready && nav!=0) { selection=(selection+nav+2)%2; pendingConfirm=false; }
  // O2 (hardware session 2026-11-26): a fresh confirm tap inside the
  // min-tick window was consumed by the edge latch and lost, so a
  // single X press on a just-opened dialogue line did nothing. A fresh
  // edge (never a level held from entry: requireRelease seeds the
  // latch) is queued and honored when the window expires.
  if(confirm && lineTicks<kCounterMinTicks) pendingConfirm=true;
  if((confirm || pendingConfirm) && lineTicks>=kCounterMinTicks) { pendingConfirm=false; if(!emit(StoryEvent::Acknowledge)) close(); }
 }
};
inline bool validNarrative(const Narrative& n) {
 if(n.stage<0 || n.stage>kCustomerScenes || n.visits<0 || n.visits>100000 || n.visits<n.stage) return false;
 if(n.events!=((1u<<static_cast<unsigned>(n.stage))-1u)) return false;
 if(n.stage==0?n.flags!=0:(n.flags!=kAskedSpecials && n.flags!=kWatchedQuietly)) return false;
 if(n.ready && (n.complete() || n.visits<n.stage+1)) return false;
 if(n.stage==0 && ((n.visits==0 && (n.ready || n.active)) || (n.visits>0 && !n.ready))) return false;
 return true;
}
inline std::string narrativeText(const Narrative& n) {
 if(!n.active) return "Square (or RAMEN COUNTER again): observe the customer | Story "+std::to_string(n.stage)+"/6";
 const int page=n.ready?n.stage:std::max(0,n.stage-1);
 const auto& node=kCustomerStory[static_cast<std::size_t>(page)];
 std::string text=std::string("THE RIGHT RAMEN | ")+node.title+"\n"+node.text;
 if(page==2 && n.flags==kAskedSpecials) text+="\nHe remembers your question about specials: CUSTOMER: Still looking. The right one takes a while.";
 if(page==2 && n.flags==kWatchedQuietly) text+="\nYou leave him room to read the board. He gives a small nod.";
 if(page==3 || page==4) text+=std::string("\n")+kCatSafetyNotice;
 if(n.stage==0 && n.ready) text+=std::string("\n")+(n.selection==0?"> ":"  ")+"Ask which special he is considering\n"+(n.selection==1?"> ":"  ")+"Let him compare quietly";
 text+=n.ready?"\nCross/R1: continue (next scene on another counter visit)":"\nCross/R1: return to menu";
 if(n.complete()) text+="\nQUEST COMPLETE - The right ramen. No currency or food reward.";
 return text;
}
// Separate, bounded, transactional RTSTORY 1 record. Old installs without it begin at stage 0.
// Schema is deliberately independent of RTARENA 2, RTOPEN 1 and RTMEAL 1.
inline std::string saveNarrative(const Narrative& n) {
 const auto payload=std::to_string(n.stage)+" "+std::to_string(n.visits)+" "+std::to_string(n.events)+" "+std::to_string(n.flags)+" "+(n.ready?"1":"0")+" "+(n.active?"1":"0");
 return "RTSTORY 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadNarrative(const std::string& text,Narrative& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTSTORY" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 Narrative n; int ready{-1},active{-1};
 if(!(s>>n.stage>>n.visits>>n.events>>n.flags>>ready>>active) || ready<0 || ready>1 || active<0 || active>1) return false;
 s>>std::ws; if(!s.eof()) return false;
 n.ready=ready==1; n.active=active==1;
 if(!validNarrative(n)) return false;
 n.requireRelease(); destination=n; return true;
}
}