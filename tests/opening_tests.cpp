#include "gameplay/opening.h"
#include "gameplay/checkpoint.h"
#include <cstdlib>
#include <iostream>
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"opening assertion failed: "<<what<<"\n"; std::exit(1); } }
using Inputs=std::array<ramen::Input,12>;
Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
// Wait out the minimum line time, then press and release Cross for player p.
void confirm(ramen::MarketOpening& o,int p) {
 auto in=idle(); for(int t=0;t<ramen::kOpeningMinLineTicks;t++) o.step(in,15);
 in[static_cast<std::size_t>(p)].interact=true; o.step(in,15); in[static_cast<std::size_t>(p)].interact=false; o.step(in,15);
}
void nav(ramen::MarketOpening& o,int p,float z) { auto in=idle(); in[static_cast<std::size_t>(p)].z=z; o.step(in,15); in[static_cast<std::size_t>(p)].z=0; o.step(in,15); }
bool same(const ramen::MarketOpening& a,const ramen::MarketOpening& b) { return ramen::saveOpeningState(a)==ramen::saveOpeningState(b); }
}
int main() {
 using ramen::MarketOpening; using ramen::OpeningStage;
 { // The same entrance props the renderer draws must stop sustained movement.
  MarketOpening o; o.stage=OpeningStage::InsideMarket;
  o.walkers[0]={-4.f,3.6f};
  auto in=idle(); in[0].x=-1.f;
  for(int t=0;t<100;t++) o.stepWalking(in,1);
  require(o.walkers[0].x>-5.4f && o.walkers[0].x<-5.2f,"Market bollard blocks side approach");
  o.walkers[0]={-6.5f,2.5f};
  in[0].x=0.f; in[0].z=1.f;
  for(int t=0;t<100;t++) o.stepWalking(in,1);
  require(o.walkers[0].z<2.85f,"Market planter blocks north approach");
  o.walkers[0]={-6.5f,3.6f};
  in[0].z=-1.f;
  for(int t=0;t<30;t++) o.stepWalking(in,1);
  require(o.walkers[0].z<2.8f,"walker saved inside planter can step out");
 }
 { MarketOpening o; require(o.stage==OpeningStage::Dialogue && o.line==0 && o.ajitama==0 && !o.fightReady(),"fresh opening");
   require(ramen::openingText(o).find("WORCESTER PUBLIC MARKET")==0,"opening starts at Worcester Public Market"); }
 { // Nobody present, disconnected, or cancelling cannot advance the dialogue.
  MarketOpening o; Inputs in{}; for(auto& i:in) { i.interact=true; i.fire=true; i.connected=true; }
  for(int t=0;t<2000;t++) { in[0].interact=(t%2)==0; o.step(in,0); } require(o.line==0,"absent players cannot advance");
  for(auto& i:in) i.connected=false; for(int t=0;t<2000;t++) { in[1].fire=(t%2)==0; o.step(in,15); } require(o.line==0,"disconnected players cannot advance");
  for(auto& i:in) { i.connected=true; i.cancel=true; } for(int t=0;t<2000;t++) { in[2].interact=(t%2)==0; o.step(in,15); } require(o.line==0,"cancel does not confirm");
 }
 { // Holding Cross confirms one line only; an early press inside the minimum
  // line time is remembered (opening depth 4, the arrival A23 rule) and
  // turns the line when the gate opens, never chaining while held.
  MarketOpening o; auto in=idle(); in[0].interact=true; for(int t=0;t<5000;t++) o.step(in,15); require(o.line==1,"held from first tick advances exactly one line at the gate");
  in[0].interact=false; o.step(in,15); in[0].interact=true; for(int t=0;t<5000;t++) o.step(in,15); require(o.line==2,"held Cross advances exactly one more line");
  MarketOpening quick; auto q=idle(); for(int t=0;t<25;t++) quick.step(q,15); q[1].fire=true; quick.step(q,15); require(quick.line==1,"R1 confirms too");
  q[1].fire=false; quick.step(q,15); q[1].fire=true; quick.step(q,15); require(quick.line==1,"press inside minimum line time does not advance early");
  for(int t=0;t<ramen::kOpeningMinLineTicks;t++) quick.step(q,15); require(quick.line==2,"queued press advances when the gate opens");
 }
 int combinations=0;
 for(int a=0;a<4;a++) for(int b=0;b<3;b++) for(int direction=0;direction<2;direction++) {
  MarketOpening o; const int p=(a+b+direction)%4; int confirms=0, previous=0;
  while(o.stage==OpeningStage::Dialogue) {
   require(o.line<ramen::kOpeningLineCount && confirms<ramen::kOpeningLineCount,"order cannot end before every line");
   if(o.line==ramen::kOpeningFirstChoiceLine) for(int n=0;n<(direction?(4-a)%4:a);n++) nav(o,(p+n)%4,direction?-1.f:1.f);
   if(o.line==ramen::kOpeningSecondChoiceLine) for(int n=0;n<(direction?(3-b)%3:b);n++) nav(o,(p+n)%4,direction?-1.f:1.f);
   if(o.line==ramen::kOpeningFirstChoiceLine) require(o.selection==a,"first choice navigation");
   if(o.line==ramen::kOpeningSecondChoiceLine) require(o.selection==b,"second choice navigation incl. wrap");
   confirm(o,p); confirms++;
   require(o.ajitama>=previous && o.ajitama<=4,"ajitama count only grows"); previous=o.ajitama;
   if(o.stage==OpeningStage::Dialogue) { require(o.ajitama==ramen::kOpeningScript[static_cast<std::size_t>(o.line)].ajitama,"order follows script"); require(ramen::openingText(o).find("ajitama")!=std::string::npos,"every line shows the order"); }
   if(o.line==ramen::kOpeningFirstChoiceLine+1 || o.line==ramen::kOpeningSecondChoiceLine+1) require(ramen::openingText(o).find("ajitama")<ramen::openingText(o).find("Order so far"),"every answer turns into ajitama");
  }
  require(confirms==ramen::kOpeningLineCount,"all nine lines required");
  require(o.stage==OpeningStage::Entrance && o.ajitama==4 && o.firstChoice==a && o.secondChoice==b,"every choice path forces four ajitama");
  combinations++;
 }
 require(combinations==24,"all option paths covered");
 { // Chicken entrance follows only the locked order and is
  // fixed-length unless skipped: idle input runs the full 240 ticks;
  // a Confirm mash does not skip; a one-second Charge hold does.
  MarketOpening o; for(int i=0;i<ramen::kOpeningLineCount;i++) confirm(o,i%4);
  require(o.stage==OpeningStage::Entrance && o.entranceTicks==1,"entrance triggers after order (one release tick elapsed)"); const int already=o.entranceTicks;
  Inputs calm{}; for(auto& i:calm) i.connected=true;
  int starts=0;
  for(int t=1;t<=ramen::kOpeningEntranceTicks+500;t++) { if(o.step(calm,15)) { starts++; require(t==ramen::kOpeningEntranceTicks-already,"idle fight starts exactly at entrance end"); }
   if(t==100) require(ramen::openingText(o).find("GOLDEN CHICKEN")!=std::string::npos,"chicken arrives in text"); }
  require(starts==1 && o.fightReady() && ramen::openingText(o).empty(),"idle fight begins exactly once");
  MarketOpening m; for(int i=0;i<ramen::kOpeningLineCount;i++) confirm(m,i%4);
  Inputs mash{}; for(auto& i:mash) { i.connected=true; i.interact=true; i.fire=true; i.collect=true; i.dodge=true; }
  int mashed=0;
  for(int t=1;t<=ramen::kOpeningEntranceTicks+500;t++) if(m.step(mash,15)) { mashed++; require(t==ramen::kOpeningEntranceTicks-already,"a Confirm mash does not skip the entrance"); }
  require(mashed==1 && m.fightReady(),"the mashed Confirm fight still starts at the full entrance length");
  MarketOpening held; for(int i=0;i<ramen::kOpeningLineCount;i++) confirm(held,i%4);
  Inputs charge{}; for(auto& i:charge) { i.connected=true; i.charge=true; }
  int heldStarts=0;
  for(int t=1;t<=ramen::kOpeningSkipHoldTicks+500;t++) if(held.step(charge,15)) { heldStarts++; require(t==ramen::kOpeningSkipHoldTicks,"a Charge hold skips after one second"); }
  require(heldStarts==1 && held.fightReady(),"the Charge-hold fight begins exactly once");
 }
 { // Random four-player mashing never reaches the chicken without four ajitama; state always valid and checkpointable.
  std::uint32_t seed=12345; auto next=[&seed]() { seed=seed*1664525u+1013904223u; return seed>>8; };
  MarketOpening o; int previous=0, fights=0;
  for(int t=0;t<200000;t++) {
   Inputs in{}; for(auto& i:in) { const auto r=next(); i.connected=(r&1)!=0; i.interact=(r&6)==6; i.fire=(r&24)==24; i.cancel=(r&96)==96; i.z=static_cast<float>(static_cast<int>(r>>8)%3-1); }
   if(o.step(in,next()&15u)) fights++;
   require(ramen::validOpening(o),"fuzzed state valid");
   require(o.ajitama>=previous,"fuzzed order monotonic"); previous=o.ajitama;
   if(o.stage!=OpeningStage::Dialogue) require(o.ajitama==4 && o.line==ramen::kOpeningLineCount && o.firstChoice>=0 && o.secondChoice>=0,"no entrance without the forced order");
   if(t%97==0) { MarketOpening copy; require(ramen::loadOpeningState(ramen::saveOpeningState(o),copy) && same(copy,o),"roundtrip under fuzz"); }
   if(o.fightReady()) { o=MarketOpening{}; previous=0; }
  }
  require(fights>0,"fuzz reached the fight");
 }
 { // Opening checkpoint: every line roundtrips; restored state needs a release; corruption/inconsistency rejected.
  MarketOpening o;
  for(int i=0;i<ramen::kOpeningLineCount;i++) {
   MarketOpening copy; require(ramen::loadOpeningState(ramen::saveOpeningState(o),copy) && same(copy,o),"line roundtrip");
   confirm(o,i%4);
  }
  MarketOpening restored; require(ramen::loadOpeningState(ramen::saveOpeningState(MarketOpening{}),restored),"fresh roundtrip");
  for(int t=0;t<40;t++) { auto in=idle(); in[0].interact=true; restored.step(in,15); } require(restored.line==0,"held button across restore does not confirm");
  const auto text=ramen::saveOpeningState(o); std::string corrupt=text; corrupt.back()=corrupt.back()=='1'?'2':'1';
  MarketOpening untouched; require(!ramen::loadOpeningState(corrupt,untouched) && same(untouched,MarketOpening{}),"checksum rejection is transactional");
  require(!ramen::loadOpeningState("RTOPEN 2 0\n0 0 0 -1 -1 0 0 0",untouched),"unknown version");
  require(!ramen::loadOpeningState(std::string(5000,'x'),untouched),"size bound");
  const std::string skipped="1 8 0 0 0 3 0 0"; // entrance without the full order
  require(!ramen::loadOpeningState("RTOPEN 1 "+std::to_string(ramen::openingHash(skipped))+"\n"+skipped,untouched),"cannot restore past an unfinished order");
  const std::string fewer="2 9 0 0 0 3 0 240";
  require(!ramen::loadOpeningState("RTOPEN 1 "+std::to_string(ramen::openingHash(fewer))+"\n"+fewer,untouched),"cannot restore fight with fewer than four ajitama");
  auto legacy=MarketOpening::afterOrder(); require(legacy.fightReady() && legacy.ajitama==4 && ramen::validOpening(legacy),"legacy fight checkpoint resumes after order");
 }
 { // Hand-off: the existing three-phase fight starts, takes damage in every phase and can be won.
  auto arena=ramen::makeOpeningFight(); arena.setPresence(15);
  require(arena.combat && arena.finalPhase==3 && arena.targetHealth==600 && arena.boss.phase==1,"existing three-phase fight");
  for(const auto& p:arena.players) require(p.inventory==12,"starting eggs");
  require(ramen::saveArenaState(arena).rfind("RTARENA 7 ",0)==0,"arena checkpoint schema is v7 (v6 12-player expansion and progression fields, plus the Living Arena props)");
  int lastPhase=1; bool damaged[4]{}; std::uint64_t phaseTick[4]{}; Inputs in=idle();
  for(int t=0;t<600000 && !arena.poltriumphDefeated;t++) {
   for(int i=0;i<4;i++) {
    auto& p=arena.players[static_cast<std::size_t>(i)];
    // Test harness only (not game rules): keep the team alive at its egg piles so the boss's own health path is exercised.
    p.health=100; p.poisonDoses=0; p.stunTicks=0; p.x=ramen::Arena::pad(i); p.z=3.5f;
    float dx=arena.boss.x-p.x,dz=arena.boss.z-p.z,len=std::sqrt(dx*dx+dz*dz); if(len<.01f) len=1;
    auto& input=in[static_cast<std::size_t>(i)]; input.aimX=dx/len; input.aimZ=dz/len; input.fire=true; input.collect=true;
   }
   const int before=arena.targetHealth; const int phase=arena.boss.phase;
   arena.step(in);
   if(arena.boss.phase==phase && arena.targetHealth<before) damaged[phase]=true;
   if(arena.boss.phase!=lastPhase) { require(arena.boss.phase==lastPhase+1,"phases in order"); lastPhase=arena.boss.phase; phaseTick[lastPhase]=arena.ticks; }
  }
  require(damaged[1] && damaged[2] && damaged[3],"no phase is invulnerable");
  require(arena.poltriumphDefeated && arena.boss.ordinary && arena.targetHealth==0 && arena.boss.state==ramen::BossState::Defeated,"opening fight is winnable through all three phases");
  std::cout<<"Opening fight: Phoenix at tick "<<phaseTick[2]<<", Poltriumph at tick "<<phaseTick[3]<<", white chicken at tick "<<arena.defeatTick<<"\n";
 }
 std::cout<<"Market opening: "<<checks<<" checks; Worcester Public Market start, absent/disconnected/cancel rejection, held/early press guard, 24 choice paths all force four ajitama, entrance hands off once (fixed-length idle, skippable on a fresh press), 200000-tick four-player fuzz, RTOPEN checkpoint roundtrip/corruption/inconsistency rejection, three-phase fight damageable and winnable PASS\n";
}
