// Susano M10: the Ramen Convergence. All fourteen seals plus the final
// Golden Chicken defeat open the Convergence at the circle on Worcester
// Common; seven bowls, two seals each, one Square press per bowl; the
// seventh bowl calls unlockDomain, the only Domain unlock call site in
// the game. Steps persist in RTCONVERGE 1, so a party that walks away
// mid-ritual resumes where it left off. No combat, no RNG, no quest
// unlocks the Domain.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
// Defeat every regional chicken (all fourteen seals). A defeated record
// needs encountered + bestPhase>=1 to stay valid.
static void grantSeals(Session& s,int count=14) {
 int n=0;
 for(const auto& def:kBossDefs) {
  if(std::string(def.tier)!="regional" || n>=count) continue;
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(def.id)];
  r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
  ++n;
 }
}
static void grantGolden(Session& s) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
 r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=3; r.victoryCount=1;
}
// Let one beat's 240-tick interaction expire, without pressing again.
static void expireBeat(Session& s,unsigned presence=1) {
 for(int t=0;t<241;t++) s.step(idle(),presence);
}
int main() {
 // --- Defaults and validation ---
 {
  Convergence c;
  require(c.x==kConvergenceX && c.z==kConvergenceZ,"the circle stands on Worcester Common at (5,-2), east side, north of the glass garden");
  require(Convergence::stepCount()==7,"seven bowls, two seals each");
  require(c.stepsDone==0 && !c.complete && !c.active,"a fresh Convergence has no bowls done and is not complete");
  require(validConvergence(c),"the default Convergence state is valid");
  require(c.text(15).empty(),"no dialogue text when no interaction is active");
 }
 // --- Every beat names its two registry seals, in registry order ---
 {
  int regional=0;
  for(const auto& def:kBossDefs) if(std::string(def.tier)=="regional") ++regional;
  require(regional==14,"the registry still holds fourteen regional chickens");
  for(int beat=0;beat<7;beat++) {
   // The two regional defs for this beat, in registry order.
   int seen=0; const BossDef* pair[2]={nullptr,nullptr};
   for(const auto& def:kBossDefs) {
    if(std::string(def.tier)!="regional") continue;
    if(seen==2*beat) pair[0]=&def;
    if(seen==2*beat+1) pair[1]=&def;
    ++seen;
   }
   require(pair[0]!=nullptr && pair[1]!=nullptr,"each bowl pairs two registry seals");
   const std::string text=Convergence::beatText(beat);
   require(contains(text,pair[0]->displayName),"the beat names its first seal holder");
   require(contains(text,pair[1]->displayName),"the beat names its second seal holder");
  }
  require(contains(Convergence::beatText(0),"Seven bowls for seven hills"),"the first bowl opens on the city of 7 Bowls");
  require(contains(Convergence::beatText(6),"LIMITLESS AJITAMA"),"the seventh bowl wakes Limitless Ajitama");
  require(contains(Convergence::beatText(6),"once a day"),"the seventh bowl states the once-a-day charge");
 }
 // --- The gate: the Convergence needs all seals plus the Golden defeat ---
 {
  BossProgress p; DomainState d;
  Convergence c;
  require(!c.interact(0,1,p,d),"no seals: the Convergence is closed");
  require(c.stepsDone==0 && !c.complete,"a refused press records no bowl");
 }
 {
  Session s; grantSeals(s,14);
  require(!s.convergence.interact(0,1,s.bossProgress,s.domain),"fourteen seals without the Golden defeat earns no Convergence");
  require(!convergenceAvailable(s.bossProgress,s.domain),"the gate agrees: the Golden defeat is missing");
 }
 {
  Session s; grantGolden(s);
  require(!s.convergence.interact(0,1,s.bossProgress,s.domain),"the Golden defeat without all seals earns no Convergence");
 }
 {
  Session s; grantSeals(s,13); grantGolden(s);
  require(!s.convergence.interact(0,1,s.bossProgress,s.domain),"thirteen seals plus the Golden defeat earns no Convergence");
 }
 // --- The ritual: seven bowls, the seventh unlocks the Domain ---
 {
  Session s; grantSeals(s,14); grantGolden(s);
  require(convergenceAvailable(s.bossProgress,s.domain),"all seals plus the Golden defeat opens the Convergence");
  require(!s.domain.domainUnlocked,"the Domain is still locked before the ritual");
  for(int beat=0;beat<7;beat++) {
   require(s.convergence.interact(0,15,s.bossProgress,s.domain),"bowl presses succeed while the gate is open");
   require(s.convergence.step==beat,"the press offers the next bowl in order");
   require(s.convergence.stepsDone==beat+1,"each press completes one bowl");
   require(!s.convergence.complete || beat==6,"only the seventh bowl completes the ritual");
   require(!s.domain.domainUnlocked || beat==6,"the Domain stays locked until the seventh bowl");
   const std::string text=s.convergence.text(15);
   require(contains(text,"PLAYER 1"),"the beat names the initiating player");
   if(beat==3) require(contains(text,"Halfway"),"the fourth bowl carries the multiplayer companion line");
   for(int t=0;t<241;t++) s.convergence.stepInteraction();
   require(!s.convergence.active,"the beat expires after its dialogue ticks");
  }
  require(s.convergence.complete,"the seventh bowl completes the Convergence");
  require(s.domain.domainUnlocked,"the seventh bowl unlocks the Domain");
  require(s.domain.domainChargeAvailable,"the unlock arrives with the first daily charge");
  require(!s.domain.domainActivatedOnFinalGolden,"the Convergence itself does not set the secret-gate flag");
  require(!s.convergence.interact(0,15,s.bossProgress,s.domain),"a completed Convergence takes no more bowls");
  require(s.convergence.stepsDone==7,"the step count stays at seven after completion");
  require(!convergenceAvailable(s.bossProgress,s.domain),"the Convergence is spent once the Domain is unlocked");
 }
 // --- A second press while a beat is showing is refused ---
 {
  Session s; grantSeals(s,14); grantGolden(s);
  require(s.convergence.interact(0,1,s.bossProgress,s.domain),"the first bowl starts");
  require(!s.convergence.interact(0,1,s.bossProgress,s.domain),"a press during the beat is refused");
  require(s.convergence.stepsDone==1,"the refused press records no extra bowl");
 }
 // --- Persistence: RTCONVERGE 1 roundtrips mid-ritual and completed ---
 {
  Session s; grantSeals(s,14); grantGolden(s);
  for(int beat=0;beat<3;beat++) { require(s.convergence.interact(0,1,s.bossProgress,s.domain),"three bowls"); for(int t=0;t<241;t++) s.convergence.stepInteraction(); }
  const std::string saved=saveConvergence(s.convergence);
  require(saved.rfind("RTCONVERGE 1 ",0)==0,"the record carries the RTCONVERGE 1 header");
  Convergence reloaded;
  require(loadConvergence(saved,reloaded),"the mid-ritual record loads");
  require(reloaded.stepsDone==3 && !reloaded.complete,"the reloaded ritual keeps its three bowls");
  require(!reloaded.active,"transient interaction state does not persist");
  require(validConvergence(reloaded),"the reloaded record is valid");
  // The resumed ritual finishes: bowls four through seven, then the unlock.
  s.convergence=reloaded;
  for(int beat=3;beat<7;beat++) { require(s.convergence.interact(0,1,s.bossProgress,s.domain),"the resumed ritual continues"); for(int t=0;t<241;t++) s.convergence.stepInteraction(); }
  require(s.convergence.complete && s.domain.domainUnlocked,"the resumed ritual unlocks the Domain");
  const std::string done=saveConvergence(s.convergence);
  Convergence reloadedDone;
  require(loadConvergence(done,reloadedDone),"the completed record loads");
  require(reloadedDone.stepsDone==7 && reloadedDone.complete,"the completed record keeps all seven bowls");
  // Session restore trio roundtrips the record.
  Session t; t.beginConvergenceRestore();
  require(t.restoreConvergence(done),"the Session restore trio accepts the record");
  require(t.convergence.complete && t.convergence.stepsDone==7,"the Session holds the completed ritual after restore");
  Session u; u.beginConvergenceRestore();
  require(!u.restoreConvergence("RTCONVERGE 1 0\n5.000000 -2.000000 7 0"),"a bad hash is rejected without touching state");
  require(u.convergence.stepsDone==0 && !u.convergence.complete,"the rejected record leaves the default state");
 }
 // --- Malformed records are rejected ---
 {
  Convergence c;
  require(!loadConvergence("",c),"an empty record is rejected");
  require(!loadConvergence("RTCONVERGE 2 0\n5.000000 -2.000000 0 0",c),"a wrong version is rejected");
  require(!loadConvergence("RTMISSRAMEN 1 0\n5.000000 -2.000000 0 0",c),"a wrong magic is rejected");
  // Structurally valid hashes, invalid states: complete without seven
  // bowls, eight bowls, a circle outside the walk bounds.
  const auto badComplete=std::string("RTCONVERGE 1 ")+std::to_string(mealHash("5.000000 -2.000000 3 1"))+"\n5.000000 -2.000000 3 1";
  require(!loadConvergence(badComplete,c),"complete with three bowls is rejected");
  const auto badSteps=std::string("RTCONVERGE 1 ")+std::to_string(mealHash("5.000000 -2.000000 8 0"))+"\n5.000000 -2.000000 8 0";
  require(!loadConvergence(badSteps,c),"eight bowls is rejected");
  const auto badSpot=std::string("RTCONVERGE 1 ")+std::to_string(mealHash("9.000000 -2.000000 0 0"))+"\n9.000000 -2.000000 0 0";
  require(!loadConvergence(badSpot,c),"a circle outside the walk bounds is rejected");
  const auto badTrail=std::string("RTCONVERGE 1 ")+std::to_string(mealHash("5.000000 -2.000000 0 0"))+"\n5.000000 -2.000000 0 0 extra";
  require(!loadConvergence(badTrail,c),"trailing data is rejected");
 }
 // --- The circle: Worcester Common only, radius 2 ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon,1);
  s.world.walkers[0]={5.f,-2.f};
  require(s.world.nearConvergenceCircle(0),"standing at the circle is near it");
  s.world.walkers[0]={5.f,0.f};
  require(s.world.nearConvergenceCircle(0),"two units south is still near it");
  s.world.walkers[0]={5.f,0.1f};
  require(!s.world.nearConvergenceCircle(0),"past two units is not near it");
  s.world.walkers[0]={0.f,0.f};
  require(!s.world.nearConvergenceCircle(0),"Turtle Boy's statue is not the circle");
  s.world.walkers[0]={5.f,2.f};
  require(!s.world.nearConvergenceCircle(0),"the glass garden is not the circle");
  require(!s.world.nearConvergenceCircle(4),"player index 4 is never near it");
  s.world.area=AreaId::Market;
  s.world.walkers[0]={5.f,-2.f};
  require(!s.world.nearConvergenceCircle(0),"the circle is Common-only");
  // The struct-level check agrees.
  Convergence c; std::array<WorldWalker,12> walkers{};
  walkers[0]={5.f,-2.f};
  require(c.nearCircle(walkers,0),"the struct check finds the circle");
  require(!c.nearCircle(walkers,12),"the struct check rejects player 12");
 }
 // --- World text names the circle only once the campaign earns it ---
 {
  DistrictWorld w; w.exploring=true; w.area=AreaId::WorcesterCommon;
  const std::string quiet=worldText(w,15);
  require(!contains(quiet.c_str(),"Convergence circle"),"an unearned Convergence is not named on the Common");
  const std::string open=worldText(w,15,false,false,false,false,false,false,false,false,false,false,true,false);
  require(contains(open.c_str(),"Press Confirm to begin the Ramen Convergence"),"an earned Convergence offers the ritual");
  const std::string done=worldText(w,15,false,false,false,false,false,false,false,false,false,false,false,true);
  require(contains(done.c_str(),"Limitless Ajitama is awake"),"a completed Convergence says the Domain is awake");
  require(!contains(done.c_str(),"Press Confirm to begin the Ramen Convergence"),"a completed Convergence offers no ritual");
  DistrictWorld market; market.exploring=true; market.area=AreaId::Market;
  require(!contains(worldText(market,15,false,false,false,false,false,false,false,false,false,false,true,false).c_str(),"Convergence circle"),"the Market never names the circle");
 }
 // --- Session: Square at the circle runs the ritual and unlocks the Domain ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon,1); grantSeals(s,14); grantGolden(s);
  auto in=idle(); s.step(in,1); // clear the post-enter hold
  s.world.walkers[0]={5.f,-2.f};
  for(int beat=0;beat<7;beat++) {
   float dx=0,dz=0; Convergence::seatOffset(beat,dx,dz); // Phase E3: offer at the seat
   s.world.walkers[0]={5.f+dx,-2.f+dz};
   auto press=idle(); press[0].interact=true; s.step(press,1);
   require(s.convergence.stepsDone==beat+1,"Session press completes one bowl");
   require(s.convergence.active,"the beat shows its dialogue");
   if(beat<6) expireBeat(s,1); // let the beat expire before the next press
  }
  require(s.convergence.complete && s.domain.domainUnlocked,"the Session ritual unlocks the Domain");
  require(contains(s.ambientText,"LIMITLESS AJITAMA"),"the final beat announces the unlock");
  // A completed circle takes no more presses.
  auto press=idle(); press[0].interact=true; s.step(press,1);
  require(s.convergence.stepsDone==7,"pressing a completed circle records no bowl");
 }
 // --- Session: an unearned circle takes no press ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon,1); grantSeals(s,14); // no Golden defeat
  auto in=idle(); s.step(in,1);
  s.world.walkers[0]={5.f,-2.f};
  auto press=idle(); press[0].interact=true; s.step(press,1);
  require(s.convergence.stepsDone==0,"an unearned circle records no bowl");
  require(!s.domain.domainUnlocked,"an unearned circle unlocks nothing");
 }
 // --- Session: the secret gate opens once the Domain defeats the final Golden ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon,1); grantSeals(s,14); grantGolden(s);
  auto in=idle(); s.step(in,1); // clear the post-enter hold
  s.world.walkers[0]={5.f,-2.f};
  for(int beat=0;beat<7;beat++) {
   float dx=0,dz=0; Convergence::seatOffset(beat,dx,dz);
   s.world.walkers[0]={5.f+dx,-2.f+dz};
   auto press=idle(); press[0].interact=true; s.step(press,1);
   if(beat<6) expireBeat(s,1);
  }
  require(s.convergence.complete && s.domain.domainUnlocked,"the Convergence happened");
  require(!susanoGateOpen(s.bossProgress,s.domain),"the gate still waits for the Domain on the final Golden");
  recordDomainOnFinalGolden(s.domain);
  s.domain.domainLastSpentDay=s.domain.worldDay;
  require(susanoGateOpen(s.bossProgress,s.domain),"seals plus Convergence plus the Domain on the final Golden opens the gate");
 }
 std::cout<<"convergence: "<<checks<<" checks passed\n";
 return 0;
}
