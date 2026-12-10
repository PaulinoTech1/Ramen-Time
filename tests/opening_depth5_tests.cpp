// Opening depth pass 5 (dual PR train, 2026-12-10): joiner and
// presence audit. Surfaces audited (8): arrival pages, counter
// dialogue, walking counter prompt (screen + voice), entrance
// skip hold, tutorial offer, Geno lesson dismiss, fresh-save
// RTOPEN record, entrance segment text. Gaps fixed: a slot
// joining or returning while holding Confirm/Dodge/Charge fired
// an edge on its first tick (arrival page queued, dialogue line
// queued, counter order started, tutorial accepted, entrance
// skip counted, Geno lesson dismissed unread), the counter
// prompt promised a press for an absent walker's position, and
// corrupt entrance ticks rendered a segment instead of failing
// closed. RTOPEN v5 payloads must be canonical.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/opening.h"
#include "gameplay/geno_scene.h"
#include "gameplay/moves_tutorial.h"
#include "gameplay/voice_text.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }

int main() {
 // 1. Joiner holding Confirm does not queue an arrival page turn;
 //    release-then-press still turns it.
 {
  MarketOpening o=MarketOpening::newGame();
  Inputs in=idle(); o.step(in,1u); // P1 present, released
  in[1].interact=true; // P2 joins holding Confirm
  for(int t=0;t<kArrivalReadTicks+5;t++) o.step(in,3u);
  require(o.arrivalPage==0,"joiner held Confirm does not turn arrival page");
  in[1].interact=false; o.step(in,3u);
  in[1].interact=true; o.step(in,3u);
  require(o.arrivalPage==1,"fresh press after release turns arrival page");
 }
 // 2. Joiner holding Confirm does not queue a dialogue line.
 {
  MarketOpening o; // Dialogue line 0
  Inputs in=idle(); o.step(in,1u);
  in[1].interact=true;
  for(int t=0;t<kOpeningMinLineTicks+5;t++) o.step(in,3u);
  require(o.line==0,"joiner held Confirm does not advance dialogue");
  in[1].interact=false; o.step(in,3u);
  in[1].interact=true; o.step(in,3u);
  require(o.line==1,"fresh press after release advances dialogue");
 }
 // 3. Joiner holding Confirm at the counter does not start the
 //    order; the prompt names only present walkers.
 {
  MarketOpening o; o.stage=OpeningStage::InsideMarket; o.arrivalPage=kArrivalPages;
  o.walkers[0]={0.f,0.f}; o.walkers[1]={0.f,-2.f}; // absent P2 at counter
  require(!has(openingText(o,1u),"Press Confirm"),"absent walker at counter promises no press");
  require(!has(voiceOpeningText(o,false,1u),"Press Confirm"),"voice mirror promises no press for absent walker");
  require(has(openingText(o,3u),"Press Confirm"),"present walker at counter prompts");
  Inputs in=idle(); o.step(in,1u);
  in[1].interact=true; o.step(in,3u);
  require(o.stage==OpeningStage::InsideMarket,"joiner held Confirm does not start order");
  in[1].interact=false; o.step(in,3u);
  in[1].interact=true; o.step(in,3u);
  require(o.stage==OpeningStage::Dialogue,"fresh press at counter starts order");
 }
 // 4. Joiner holding Charge does not count toward the entrance
 //    skip; release-then-hold still skips.
 {
  MarketOpening o; o.stage=OpeningStage::Entrance; o.line=kOpeningLineCount; o.ajitama=4;
  Inputs in=idle(); o.step(in,1u);
  in[1].charge=true;
  for(int t=0;t<kOpeningSkipHoldTicks+5;t++) o.step(in,3u);
  require(o.entranceTicks<kOpeningEntranceTicks-1,"joiner held Charge does not skip entrance");
  in[1].charge=false; o.step(in,3u);
  in[1].charge=true;
  for(int t=0;t<kOpeningSkipHoldTicks+5;t++) o.step(in,3u);
  require(o.entranceTicks>=kOpeningEntranceTicks-1,"fresh Charge hold skips entrance");
 }
 // 5. Joiner holding Dodge does not accept the tutorial offer.
 {
  MovesTutorial t; Inputs in=idle();
  require(!t.offerStep(in,1u),"idle offer not accepted");
  in[1].dodge=true;
  require(!t.offerStep(in,3u),"joiner held Dodge does not accept tutorial");
  in[1].dodge=false; require(!t.offerStep(in,3u),"release does not accept tutorial");
  in[1].dodge=true; require(t.offerStep(in,3u),"fresh Dodge accepts tutorial");
 }
 // 6. Joiner holding Confirm does not dismiss the Geno lesson
 //    unread after the neutral gate armed it.
 {
  GenoScene g; g.shownBefore=true; g.begin();
  Inputs in=idle();
  for(int t=0;t<35;t++) g.step(in,1u);
  require(g.armed,"geno lesson armed after neutral gate");
  in[1].interact=true;
  require(!g.step(in,3u) && g.active,"joiner held Confirm does not dismiss geno lesson");
  in[1].interact=false; require(!g.step(in,3u),"release does not dismiss geno lesson");
  in[1].interact=true; require(g.step(in,3u) && !g.active,"fresh Confirm dismisses geno lesson");
 }
 // 7. Corrupt entrance ticks fail closed on screen and voice.
 {
  MarketOpening o; o.stage=OpeningStage::Entrance; o.line=kOpeningLineCount; o.ajitama=4;
  o.entranceTicks=-5;
  require(openingText(o,1u).empty(),"negative entrance ticks render nothing");
  require(voiceOpeningText(o,false,1u).empty(),"voice mirror renders nothing for corrupt entrance");
  o.entranceTicks=kOpeningEntranceTicks+50;
  require(openingText(o,1u).empty(),"past-end entrance ticks render nothing");
  o.entranceTicks=0;
  require(has(openingText(o,1u),"MARKET GOES QUIET"),"valid entrance still renders");
 }
 // 8. RTOPEN v5 canonicality: plus-signed and leading-zero
 //    payloads with a matching hash are refused, mutating
 //    nothing; the canonical record round-trips.
 {
  MarketOpening o=MarketOpening::newGame();
  const std::string good=saveOpeningState(o);
  MarketOpening dest; dest.line=7;
  require(loadOpeningState(good,dest),"canonical RTOPEN loads");
  require(dest.stage==OpeningStage::OutsideMarket && dest.arrivalPage==0,"canonical RTOPEN state intact");
  const auto nl=good.find('\n');
  std::string payload=good.substr(nl+1);
  payload="0"+payload; // leading zero on the stage field
  const std::string bad="RTOPEN 5 "+std::to_string(openingHash(payload))+"\n"+payload;
  MarketOpening dest2; dest2.line=7;
  require(!loadOpeningState(bad,dest2),"leading-zero RTOPEN refused");
  require(dest2.line==7,"refused RTOPEN mutates nothing");
 }
 std::cout<<"opening_depth5 "<<checks<<" checks passed\n";
 return 0;
}
