#pragma once
#include "walk_cycle.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <locale>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string>
#include "arena.h"
#include "party_address.h"
namespace ramen {
// Phase 8 opening: Worcester Public Market ramen counter -> forced four-ajitama order ->
// Golden Chicken entrance -> the existing three-phase Arena fight. Rendering independent.
// Fictional game content: the counter, cook and menu are invented, not real business data.
enum class OpeningStage { Dialogue, Entrance, Fight, OutsideMarket, InsideMarket };
inline constexpr bool ajitamaEnforcement(int perBowl) { return perBowl>=4; }
struct OpeningLine { const char* speaker; const char* text; int ajitama; int choices; };
inline constexpr int kOpeningMinLineTicks=20;   // a held or mashed button cannot fly through the order
inline constexpr int kOpeningEntranceTicks=240; // 4 s cinematic at 60 Hz
inline constexpr int kOpeningSkipHoldTicks=60; // hold Charge/R2 for 1 s to skip; Confirm/X never skips
inline constexpr int kOpeningLineCount=9;
inline constexpr int kOpeningFirstChoiceLine=2,kOpeningSecondChoiceLine=5;
inline constexpr char kOpeningMeetGeno[]="Chef Geno is waiting at the ramen counter at the far end. The doorway behind you returns outside.";
inline constexpr std::array<OpeningLine,kOpeningLineCount> kOpeningScript{{
 {"WORCESTER PUBLIC MARKET","Saturday lunch. Every storefront in the market is a ramen shop, and nobody here finds that strange.",0,0},
 {"WORCESTER PUBLIC MARKET","{PARTY_CAP} line up at a ramen counter inside the market. Steam, shoyu and sesame hang in the air.",0,0},
 {"CHEF GENO","Welcome in! What are we having today?",0,4},
 {"CHEF GENO","",1,0}, // response to the first choice; every answer includes an ajitama
 {"CHEF GENO","{YOU_CAP} look hungry. Make that two ajitama.",2,0},
 {"CHEF GENO","Anything else for you?",2,3},
 {"CHEF GENO","",3,0}, // response to the second choice; every answer adds one
 {"CHEF GENO","And one more for luck. FOUR AJITAMA!",4,0},
 {"ORDER LOCKED","FOUR AJITAMA on ONE BOWL. There is no cancel button at a ramen counter.",4,0},
}};
inline constexpr std::array<const char*,4> kOpeningFirstOptions{{"Shoyu ramen","Miso ramen","Just water, thanks","Nothing, just looking"}};
inline constexpr std::array<const char*,4> kOpeningFirstResponses{{"Shoyu ramen. That comes with an ajitama.","Miso ramen. That comes with an ajitama.","Water, with an ajitama on the side. House rule.","Just looking? You look hungry. One ajitama."}};
inline constexpr std::array<const char*,3> kOpeningSecondOptions{{"No eggs, please","That's everything","Can I cancel?"}};
inline constexpr std::array<const char*,3> kOpeningSecondResponses{{"No eggs? I heard 'more eggs'. Three ajitama.","Everything? Everything means three ajitama.","Cancel? Ha. Three ajitama, coming right up."}};

// The fight the opening hands off to is the existing app Arena: all three phases, no special rules.
inline Arena makeOpeningFight() { Arena a{true}; a.finalPhase=3; return a; }

inline constexpr int kArrivalPages=3,kArrivalReadTicks=90;
inline constexpr std::array<const char*,kArrivalPages> kArrivalStory{{
 "You came for lunch.\nSaturday in Worcester. Steam blurs the Market windows. Somewhere inside, a stack of bowls settles with a clatter.",
 "The lunch rush.\nA courier slips through the queue with both hands full. Someone calls an order from the counter. The Market carries on around you.",
 "Follow the steam.\nKuru Kuru is still taking orders. Go inside and find the counter.\nBeyond lunch, fourteen seal holders wait across Worcester, and the final Golden Chicken rematch waits behind them."
}};
struct MarketOpening {
 int arrivalPage{kArrivalPages},arrivalTicks{};
 bool arrivalConfirmQueued{}; // A23: a press during the read gate is remembered and turns the page when the gate opens. Transient, like arrivalTicks: not in the RTOPEN record.
 bool arrivalActive() const { return stage==OpeningStage::OutsideMarket && arrivalPage<kArrivalPages; }
 void stepArrival(const std::array<Input,12>& in,unsigned presence) {
  bool any=false,confirm=false;
  for(unsigned i=0;i<12;i++) {
   const bool present=(presence&(1u<<i)) && in[i].connected;
   if(!present) { confirmHeld[i]=true; continue; } // a joiner holding Confirm must release first
   const bool active=present && !in[i].cancel;
   any=any||active;const bool pressed=active && (in[i].interact || in[i].fire);
   confirm=confirm || (pressed && !confirmHeld[i]);confirmHeld[i]=pressed;
  }
  if(!any)return;
  // A23: a press during the read gate is remembered, not silently
  // dropped: the page turns as soon as the gate opens. The pacing
  // intent (the page is read) is kept; the dead press is gone.
  if(confirm) arrivalConfirmQueued=true;
  arrivalTicks=std::min(kArrivalReadTicks,arrivalTicks+1);
  if(arrivalConfirmQueued && arrivalTicks>=kArrivalReadTicks) {++arrivalPage;arrivalTicks=0;arrivalConfirmQueued=false;requireRelease();}
 }

 OpeningStage stage{OpeningStage::Dialogue};
 bool dialogueInteracted{true}; // default/restored Dialogue is already at the counter: first Confirm advances, voice speaks. Walking stages stay silent via stage checks; counter edge re-sets it.
 int line{},selection{},firstChoice{-1},secondChoice{-1},ajitama{},lineTicks{},entranceTicks{};
 bool dialogueConfirmQueued{}; // a Confirm during the line read gate is remembered, like the arrival A23 queue. Transient, never saved.
 std::array<bool,12> confirmHeld{},navHeld{};
 std::array<int,12> skipHold{}; // Charge hold ticks; transient, never saved
 std::array<bool,12> chargeHeld{}; // joiner latch for the skip hold; transient, never saved
 struct Walker { float x{},z{3.5f}; };
 std::array<WalkCycle,12> walkCycles{};
 int walkTicks{};
 std::array<Walker,12> walkers{{{-1.8f,3.5f},{-.6f,3.5f},{.6f,3.5f},{1.8f,3.5f},{-1.8f,2.3f},{-.6f,2.3f},{.6f,2.3f},{1.8f,2.3f},{-1.8f,1.1f},{-.6f,1.1f},{.6f,1.1f},{1.8f,1.1f}}}; // grid rows z=3.5/2.3/1.1; slots 0-3 keep the authored positions exactly
 int doorCooldown{};
 static MarketOpening newGame() { MarketOpening o; o.stage=OpeningStage::OutsideMarket;o.arrivalPage=0; o.requireRelease(); return o; }
 bool walking() const { return stage==OpeningStage::OutsideMarket || stage==OpeningStage::InsideMarket; }
 bool nearCounter(unsigned i) const { return i<12 && stage==OpeningStage::InsideMarket && std::abs(walkers[i].x)<2.5f && walkers[i].z< -1.5f; }
 static bool blockedWalking(bool inside,float x,float z) {
   if(!inside) return z< -3.2f && std::abs(x)>1.2f;
   if(std::abs(x)<2.95f && z< -8.28f) return true;
   for(float tx:{-8.f,-4.f,4.f,8.f}) for(float tz:{-1.f,1.f}) if(std::abs(x-tx)<1.05f && std::abs(z-tz)<.8f) return true;
   return false;
 }
 void moveWalker(unsigned i,float dx,float dz) {
  auto& p=walkers[i]; const bool inside=stage==OpeningStage::InsideMarket;
  auto blocked=[&](float x,float z) {
   if(blockedWalking(inside,x,z)) return true;
   if(inside) for(const auto& prop:kMarketSceneFloorProps) {
    const float radius=prop.radius+.32f;
    const float px=x-prop.x,pz=z-prop.z;
    const float next=px*px+pz*pz;
    if(next>=radius*radius) continue;
    const float oldX=p.x-prop.x,oldZ=p.z-prop.z;
    // Older checkpoints can place a walker inside a previously walkable prop.
    if(next<=oldX*oldX+oldZ*oldZ) return true;
   }
   return false;
  };
  const float halfWidth=inside?kMarketPlayerHalfWidth:6.6f;
  float nx=std::clamp(p.x+dx,-halfWidth,halfWidth),nz=std::clamp(p.z+dz,-4.5f,4.5f);
  if(!blocked(nx,p.z)) p.x=nx;
  if(!blocked(p.x,nz)) p.z=nz;
 }
 void stepWalking(const std::array<Input,12>& in,unsigned presence) {
  walkTicks=(walkTicks+1)%3600;
  doorCooldown=std::max(0,doorCooldown-1);
  for(unsigned i=0;i<12;i++) {
   const auto& input=in[i]; const bool present=(presence&(1u<<i))!=0 && input.connected;
   if(!present) confirmHeld[i]=true; // a joiner holding Confirm must release first
   const bool active=present && !input.cancel;
   const bool pressed=active && (input.interact || input.fire),edge=pressed && !confirmHeld[i]; if(present) confirmHeld[i]=pressed;
   if(!active) { walkCycles[i].step(0.f,0.f,true,.05f); continue; }
   float x=Arena::safe(input.x),z=Arena::safe(input.z),length=std::sqrt(x*x+z*z); if(length>1) { x/=length; z/=length; }
   const auto before=walkers[i];
   moveWalker(i,x*.05f,z*.05f);
   walkCycles[i].step(walkers[i].x-before.x,walkers[i].z-before.z,true,.05f);
   if(doorCooldown==0 && std::abs(walkers[i].x)<1.2f && ((stage==OpeningStage::OutsideMarket && walkers[i].z< -3.3f) || (stage==OpeningStage::InsideMarket && walkers[i].z>4.3f))) {
    const bool entering=stage==OpeningStage::OutsideMarket; stage=entering?OpeningStage::InsideMarket:OpeningStage::OutsideMarket;
    for(unsigned j=0;j<12;j++) walkers[j]={-.9f+.6f*float(j%4),entering?3.5f-1.2f*float(j/4):-2.3f+1.2f*float(j/4)};
    walkCycles={}; doorCooldown=30; requireRelease(); return; // one whole-party transition per tick
   }
   if(edge && nearCounter(i)) { stage=OpeningStage::Dialogue; dialogueInteracted=true; lineTicks=0; requireRelease(); return; }
  }
 }
 bool skipEntrance() { if(stage!=OpeningStage::Entrance) return false; entranceTicks=kOpeningEntranceTicks-1; requireRelease(); return true; }
 bool fightReady() const { return stage==OpeningStage::Fight; }
 // Only for resuming a fight checkpoint written before the opening existed. The order is still recorded as four ajitama.
 static MarketOpening afterOrder() { MarketOpening o; o.stage=OpeningStage::Fight; o.line=kOpeningLineCount; o.firstChoice=0; o.secondChoice=0; o.ajitama=4; o.entranceTicks=kOpeningEntranceTicks; return o; }
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); skipHold.fill(0); chargeHeld.fill(true); dialogueConfirmQueued=false; }
 // Advances one 60 Hz tick. Returns true only on the tick the existing fight should begin.
 bool step(const std::array<Input,12>& in,unsigned presence) {
  if(arrivalActive()) {stepArrival(in,presence);return false;}
  if(stage==OpeningStage::Fight) return false;
  if(walking()) { stepWalking(in,presence); return false; }
  if(stage==OpeningStage::Entrance) {
   // Confirm/X (and Throw) only advances dialogue. Skip is a one-second
   // Charge/R2 hold, or the touch SKIP ARRIVAL long-press, so mashing
   // Cross during the counter conversation cannot drop the party into
   // the first fight before the controls are taught.
   bool skip=false;
   for(unsigned i=0;i<12;i++) {
    const bool active=(presence&(1u<<i))!=0 && in[i].connected;
    if(!active) { confirmHeld[i]=true; chargeHeld[i]=true; skipHold[i]=0; continue; } // a joiner holding Charge must release first
    const bool pressed=!in[i].cancel && (in[i].interact || in[i].fire);
    confirmHeld[i]=pressed;
    const bool charge=!in[i].cancel && in[i].charge;
    if(charge && !chargeHeld[i]) { if(skipHold[i]<100000) ++skipHold[i]; if(skipHold[i]>=kOpeningSkipHoldTicks) skip=true; }
    else if(!charge) { skipHold[i]=0; chargeHeld[i]=false; }
   }
   if(skip) skipEntrance();
   if(++entranceTicks>=kOpeningEntranceTicks) { entranceTicks=kOpeningEntranceTicks; stage=OpeningStage::Fight; return true; }
   return false;
  }
  if(line<0 || line>=kOpeningLineCount) return false; // invalid dialogue state fails closed, never reads the script out of bounds
  if(lineTicks<100000) ++lineTicks;
  bool confirm=false; int nav=0;
  for(unsigned i=0;i<12;i++) {
   const bool active=(presence&(1u<<i))!=0 && in[i].connected;
   if(!active) { confirmHeld[i]=true; navHeld[i]=true; continue; } // a joiner holding Confirm or stick must release first
   const bool pressed=!in[i].cancel && (in[i].interact || in[i].fire);
   if(pressed && !confirmHeld[i]) confirm=true;
   confirmHeld[i]=pressed;
   const float z=Arena::safe(in[i].z);
   const int direction=z< -.5f?-1:z>.5f?1:0;
   if(direction!=0 && !navHeld[i] && nav==0) nav=direction;
   navHeld[i]=std::abs(z)>.3f;
  }
  const auto& current=kOpeningScript[static_cast<std::size_t>(line)];
  if(current.choices>0 && nav!=0) selection=(std::clamp(selection,0,current.choices-1)+nav+current.choices)%current.choices;
  // A press during the read gate is remembered, not silently dropped
  // (the arrival A23 rule): the line turns as soon as the gate opens,
  // and the still-held button cannot chain into the next line. A
  // same-tick nav+confirm at a choice moves only, so one player's
  // stick cannot scroll an answer under another player's Confirm;
  // a fresh press answers the shown choice.
  if(confirm && !(current.choices>0 && nav!=0)) {
   if(!dialogueInteracted) { dialogueInteracted=true; return false; }
   dialogueConfirmQueued=true;
  }
  if(!dialogueConfirmQueued || lineTicks<kOpeningMinLineTicks) return false;
  dialogueConfirmQueued=false;
  if(line==kOpeningFirstChoiceLine) firstChoice=selection;
  if(line==kOpeningSecondChoiceLine) secondChoice=selection;
  ++line; lineTicks=0; selection=0;
  if(line>=kOpeningLineCount) { line=kOpeningLineCount; ajitama=4; stage=ajitamaEnforcement(ajitama)?OpeningStage::Entrance:OpeningStage::Dialogue; entranceTicks=0; return false; }
  ajitama=std::max(ajitama,kOpeningScript[static_cast<std::size_t>(line)].ajitama);
  return false;
 }
 // Cinematic progress 0..1 for rendering.
 float entranceProgress() const { return stage==OpeningStage::Dialogue?0.f:std::clamp(static_cast<float>(entranceTicks)/static_cast<float>(kOpeningEntranceTicks),0.f,1.f); }
};

inline std::string openingLineBody(int line,int firstChoice,int secondChoice,const PartyView& view) {
 if(line<0 || line>=kOpeningLineCount) return "";
 if(line==kOpeningFirstChoiceLine+1) return kOpeningFirstResponses[static_cast<std::size_t>(std::clamp(firstChoice,0,3))];
 if(line==kOpeningSecondChoiceLine+1) return kOpeningSecondResponses[static_cast<std::size_t>(std::clamp(secondChoice,0,2))];
 if(line==1) {
  if(view.solo()) return "You step up to a ramen counter inside the market. Steam, shoyu and sesame hang in the air.";
  if(view.total()==2) return "You two step up to a ramen counter inside the market. Steam, shoyu and sesame hang in the air.";
  return renderPartyTemplate(kOpeningScript[1].text,view);
 }
 return renderPartyTemplate(kOpeningScript[static_cast<std::size_t>(line)].text,view);
}
inline std::string openingText(const MarketOpening& o,unsigned presence=1u,unsigned companions=0u) {
 if(o.arrivalActive()) {
  if(o.arrivalPage<0 || o.arrivalPage>=kArrivalPages) return ""; // invalid page fails closed, like the voice mirror
  // A23: the page number and the read-gate state are visible, so the
  // wait reads as a wait instead of unresponsive input.
  std::string footer="\n\nPage "+std::to_string(o.arrivalPage+1)+" of "+std::to_string(kArrivalPages)+" - ";
  if(o.arrivalTicks>=kArrivalReadTicks) footer+="Press Confirm (X) to continue.";
  else if(o.arrivalConfirmQueued) footer+="press received, turning the page...";
  else footer+="reading...";
  return std::string(kArrivalStory[static_cast<std::size_t>(o.arrivalPage)])+footer;
 }
 if(o.stage==OpeningStage::Fight) return "";
 if(o.walking()) {
  if(o.stage==OpeningStage::OutsideMarket) return "160 GREEN STREET | Walk with the left stick through the lit center doorway.";
  bool near=false; for(unsigned i=0;i<12;i++) near=near||((presence&(1u<<i))!=0 && o.nearCounter(i));
  return near?"KURU KURU RAMEN\nPress Confirm (X) to order one bowl.":kOpeningMeetGeno;
 }
 if(o.stage==OpeningStage::Entrance) {
  if(o.entranceTicks<0 || o.entranceTicks>kOpeningEntranceTicks) return ""; // corrupt entrance clock fails closed
  if(o.entranceTicks<80) return "THE MARKET GOES QUIET: Four ajitama hit the counter. Every chopstick in the market stops mid-air.";
  if(o.entranceTicks<160) return "SOMETHING GOLDEN DROPS IN: THE GOLDEN CHICKEN has smelled the ajitama.";
  return "EGGS EVERYWHERE: Your four ajitama scatter, and hundreds more eggs spill across the market floor. Square picks them up, R1 throws, Circle dodges, hold R2 to charge, L1 guards. Fight!";
 }
 if(o.line<0 || o.line>=kOpeningLineCount) return ""; // invalid dialogue line fails closed, like the voice mirror
 const auto& l=kOpeningScript[static_cast<std::size_t>(o.line)];
 const PartyView view=makePartyView(presence,companions);
 std::string text=std::string(l.speaker)+": "+openingLineBody(o.line,o.firstChoice,o.secondChoice,view);
 const int selection=l.choices>0?std::clamp(o.selection,0,l.choices-1):0;
 for(int i=0;i<l.choices;i++) {
  text+=std::string("\n")+(i==selection?" > ":"   ");
  text+=o.line==kOpeningFirstChoiceLine?kOpeningFirstOptions[static_cast<std::size_t>(i)]:kOpeningSecondOptions[static_cast<std::size_t>(i)];
 }
 if(l.choices>0) text+="\nLeft stick up/down to choose. Press Confirm (X) to answer.";
 text+="\nOrder so far: "+std::to_string(o.ajitama)+" ajitama";
 return text;
}

// Separate small versioned record so the arena checkpoint schema (RTARENA 2) is unchanged.
inline std::uint32_t openingHash(const std::string& text) { std::uint32_t hash=2166136261u; for(unsigned char c:text) { hash^=c; hash*=16777619u; } return hash; }
inline bool validOpening(const MarketOpening& o) {
 if(o.arrivalPage<0 || o.arrivalPage>kArrivalPages || o.arrivalTicks<0 || o.arrivalTicks>kArrivalReadTicks)return false;
 // The arrival story only runs outside, before the doorway: any later
 // stage with pages unread would replay the story on exit.
 if(o.stage!=OpeningStage::OutsideMarket && o.arrivalPage!=kArrivalPages) return false;
 if(o.doorCooldown<0 || o.doorCooldown>30) return false;
 for(const auto& p:o.walkers) if(!std::isfinite(p.x) || !std::isfinite(p.z) || std::abs(p.x)>(o.stage==OpeningStage::OutsideMarket?6.6f:kMarketPlayerHalfWidth) || p.z< -4.5f || p.z>4.5f) return false;
 if(o.walking()) for(const auto& p:o.walkers) if(MarketOpening::blockedWalking(o.stage==OpeningStage::InsideMarket,p.x,p.z)) return false;
 if(o.walking()) return o.line==0 && o.selection==0 && o.firstChoice==-1 && o.secondChoice==-1 && o.ajitama==0 && o.lineTicks==0 && o.entranceTicks==0;
 if(o.lineTicks<0 || o.lineTicks>100000 || o.entranceTicks<0 || o.entranceTicks>kOpeningEntranceTicks) return false;
 if(o.stage==OpeningStage::Dialogue) {
  if(o.line<0 || o.line>=kOpeningLineCount || o.entranceTicks!=0) return false;
  const auto& l=kOpeningScript[static_cast<std::size_t>(o.line)];
  if(o.selection<0 || o.selection>=std::max(1,l.choices) || o.ajitama!=l.ajitama) return false;
  if(o.line<=kOpeningFirstChoiceLine?o.firstChoice!=-1:(o.firstChoice<0 || o.firstChoice>3)) return false;
  if(o.line<=kOpeningSecondChoiceLine?o.secondChoice!=-1:(o.secondChoice<0 || o.secondChoice>2)) return false;
  return true;
 }
 if(o.stage!=OpeningStage::Entrance && o.stage!=OpeningStage::Fight) return false;
 if(o.line!=kOpeningLineCount || o.ajitama!=4 || o.selection!=0 || o.firstChoice<0 || o.firstChoice>3 || o.secondChoice<0 || o.secondChoice>2) return false;
 return o.stage==OpeningStage::Fight?o.entranceTicks==kOpeningEntranceTicks:o.entranceTicks<kOpeningEntranceTicks;
}
inline std::string saveOpeningState(const MarketOpening& o) {
 std::ostringstream s; s.imbue(std::locale::classic()); s<<std::setprecision(std::numeric_limits<float>::max_digits10);
 s<<static_cast<int>(o.stage)<<' '<<o.line<<' '<<o.selection<<' '<<o.firstChoice<<' '<<o.secondChoice<<' '<<o.ajitama<<' '<<o.lineTicks<<' '<<o.entranceTicks;
 s<<' '<<o.doorCooldown; for(const auto& p:o.walkers) s<<' '<<p.x<<' '<<p.z;
 s<<' '<<o.arrivalPage;
 const auto payload=s.str();
 return "RTOPEN 5 "+std::to_string(openingHash(payload))+"\n"+payload;
}
inline bool loadOpeningState(const std::string& text,MarketOpening& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream header(text.substr(0,newline)); header.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(header>>magic>>version>>hash) || magic!="RTOPEN" || version<1 || version>5) return false;
 header>>std::ws; if(!header.eof()) return false;
 const auto payload=text.substr(newline+1); if(openingHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 MarketOpening candidate; int stage{-1};
 if(!(s>>stage>>candidate.line>>candidate.selection>>candidate.firstChoice>>candidate.secondChoice>>candidate.ajitama>>candidate.lineTicks>>candidate.entranceTicks)) return false;
 if(version>=2) { if(!(s>>candidate.doorCooldown)) return false; if(version>=5) { for(auto& p:candidate.walkers) if(!(s>>p.x>>p.z)) return false; } else { for(int i=0;i<4;i++) if(!(s>>candidate.walkers[static_cast<std::size_t>(i)].x>>candidate.walkers[static_cast<std::size_t>(i)].z)) return false; } }
 if(version>=4 && !(s>>candidate.arrivalPage)) return false;
 s>>std::ws; if(!s.eof() || stage<0 || stage>(version==1?2:4)) return false;
 candidate.stage=static_cast<OpeningStage>(stage);
 if(version<3) for(const auto& p:candidate.walkers) if(std::abs(p.x)>6.6f) return false;
 if(!validOpening(candidate)) return false;
 if(version==5 && saveOpeningState(candidate)!=text) return false; // canonical v5 payload, like the other records; legacy versions keep their shapes
 candidate.requireRelease(); // a button held across an Activity restart must not confirm a line
 destination=candidate; return true;
}
}
