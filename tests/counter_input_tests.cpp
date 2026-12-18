#include "gameplay/session.h"
#include "gameplay/pressure_challenge.h"
#include "gameplay/story_quests.h"
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace ramen;
static int checks;
static void checkAt(bool ok,int line) { ++checks; if(!ok) { std::fprintf(stderr,"counter-input check %d failed (line %d)\n",checks,line); std::exit(1); } }
#define check(ok) checkAt((ok),__LINE__)
// G2 (2026-11-11): drive a session into exploration, mirroring the boss
// tests' exploreIn pattern.
static void exploreIn(Session& s,AreaId area,unsigned presence=1) {
 s.fortune.page=3; s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
int main() {
 Session top; top.fortune.page=3; top.opening=MarketOpening::afterOrder();
 top.progress.result=RunResult::Victory; top.arena.targetHealth=0; top.meal.open();
 top.cat.menuOpen=true; top.cat.relationships[0].trust=30;
 const int tickets=top.meal.diners[0].tickets;
 check(top.counterPanel()==2 && top.backToCounter());
 check(top.counterPanel()==1 && top.meal.counterOpen && top.cat.relationships[0].trust==30 && top.meal.diners[0].tickets==tickets);
 std::array<Input,12> topIn{}; topIn[0].connected=true;
 for(int t=0;t<25;t++) top.step(topIn,1);
 topIn[0].fire=true; top.step(topIn,1);
 // 46c833ce: orders are eaten at once, so the tray stays empty.
 check(top.meal.diners[0].tray[0]==0 && top.meal.diners[0].tickets==tickets-1);
 for(int t=0;t<10;t++) top.step(topIn,1);
 check(top.meal.diners[0].tickets==tickets-1); // held confirm never repeats a purchase
 topIn[0].fire=false; top.step(topIn,1); topIn[0].z=1; top.step(topIn,1); topIn[0].z=0; top.step(topIn,1);
 check(top.meal.diners[0].cursor==1);
 topIn[0].interact=true; top.step(topIn,1); topIn[0].interact=false; top.step(topIn,1);
 check(top.meal.diners[0].tray[1]==0 && top.meal.diners[0].tickets==tickets-5);
 // Select the existing rematch action, preserving the recorded four-egg opening.
 for(int n=1;n<kActionFightAgain;n++) { topIn[0].z=1; top.step(topIn,1); topIn[0].z=0; top.step(topIn,1); }
 check(top.meal.diners[0].cursor==kActionFightAgain);
 topIn[0].fire=true; top.step(topIn,1);
 check(!top.meal.counterOpen && top.opening.fightReady() && top.opening.ajitama==4 && top.progress.kind==RunKind::Rematch && top.arena.targetHealth==600);
 top.arena.targetHealth=0; top.progress.result=RunResult::Victory;
 top.meal.open(); top.customer.orderState=2; top.customer.open=true;
 check(top.counterPanel()==4 && top.backToCounter() && top.customer.orderState==2);
 top.story.active=true; const int chapter=top.story.stage;
 check(top.counterPanel()==3 && top.backToCounter() && top.story.stage==chapter);
 top.cat.menuOpen=true; top.fortune=FortuneEncounter::mainStory();top.fortune.page=1; // An already-started later encounter still gates menus.
 check(!top.backToCounter() && top.cat.menuOpen); // mandatory gate remains enforced
 Session full; full.fortune.page=3; full.opening=MarketOpening::afterOrder();
 full.progress.result=RunResult::Victory; full.arena.targetHealth=0; full.meal.open();
 auto& diner=full.meal.diners[0]; diner.fullness=0; diner.tickets=9; diner.tray[0]=5; diner.tray[1]=1;
 check(full.counterMenuHint(0).find("tray is full")!=std::string::npos);
 // Kuru tray items (from an older save) have no eat action since 46c833ce,
 // so the eat shortcut does not focus them.
 check(!full.focusCounterAction(0,3) && diner.trayCount()==6 && diner.tickets==9);
 // Regression: a Kuru item in slot 3 used to send the cursor to
 // kFoodCount+3, which is Fight Again.
 diner.tray={0,0,0,1,0}; diner.cursor=0;
 check(!full.focusCounterAction(0,3) && diner.cursor==0);
 // A carried Miss bowl is the eat shortcut's target.
 diner.tray={0,0,0,0,0}; diner.missTray={1,0,0};
 check(full.focusCounterAction(0,3) && diner.cursor==kActionEatMissBase);
 topIn={}; topIn[0].connected=true; for(int t=0;t<25;t++) full.step(topIn,1);
 topIn[0].fire=true; full.step(topIn,1); topIn[0].fire=false; full.step(topIn,1);
 check(diner.fullness==35 && diner.missTrayCount()==0 && diner.tickets==9);
 check(full.focusCounterAction(0,4) && full.meal.counterOpen && diner.cursor==kActionFightAgain);
 check(!full.focusCounterAction(12,3) && !full.focusCounterAction(0,99));
 full.cat.menuOpen=true;
 check(!full.focusCounterAction(0,4)); // shortcuts cannot jump through another panel
 // No dialog traps the player: dodge leaves the counter, and backToCounter
 // closes every counter modal when called. A1 (G-006): HUD Back is
 // offered only at panels 2-4 (cat/customer/story), so in production
 // cooking/builder/festival/challenge close through their own dodge
 // handlers; the direct calls below are unit coverage of the
 // backToCounter branches, not the production path.
 Session dodge; dodge.fortune.page=3; dodge.opening=MarketOpening::afterOrder();
 dodge.progress.result=RunResult::Victory; dodge.arena.targetHealth=0; dodge.meal.open();
 topIn={}; topIn[0].connected=true; for(int t=0;t<65;t++) dodge.step(topIn,1); // past the 60-tick dodge minimum
 check(dodge.meal.counterOpen);
 topIn[0].dodge=true; dodge.step(topIn,1); topIn[0].dodge=false;
 check(!dodge.meal.counterOpen); // dodge closes the counter like Leave
 Session back; back.fortune.page=3; back.opening=MarketOpening::afterOrder();
 back.progress.result=RunResult::Victory; back.arena.targetHealth=0; back.meal.open();
 back.cooking.open=true; check(back.backToCounter() && !back.cooking.open && back.meal.counterOpen);
 back.builder.open=true; check(back.backToCounter() && !back.builder.open && back.meal.counterOpen);
 back.festival.begin(FestivalStage::Hub); check(back.festival.open() && back.backToCounter() && !back.festival.open() && back.meal.counterOpen);
 back.challenge.open=true; check(back.backToCounter() && !back.challenge.open && back.meal.counterOpen);
 // G2 (2026-11-11): touch interact routing. The touch INTERACT button now
 // drives in[i].interact (held, like controller Confirm). Fire alone must
 // never start an interaction; interact must. Gate travel accepts either;
 // counter return from exploration needs collect in the Market.
 {
  Session canal; exploreIn(canal,AreaId::Canal,1);
  canal.world.walkers[0].x=5.f; canal.world.walkers[0].z=-2.f; // the pressure house (5,-2), radius 2
  check(canal.world.nearPressureHouse(0));
  std::array<Input,12> in{}; in[0].connected=true;
  in[0].fire=true; canal.step(in,1); in[0].fire=false; canal.step(in,1);
  check(!canal.regionalActive()); // fire alone never challenges a boss
  check(canal.world.area==AreaId::Canal); // ... and does not travel (not at a gate)
  in[0].interact=true; canal.step(in,1);
  check(!canal.regionalActive() && canal.shopVisit.active && canal.shopVisit.boss==BossId::KettleWarden); // the first interact steps inside the shop
  in[0].interact=false; canal.step(in,1);
  for(int t=0;t<1500 && canal.shopVisit.active && !canal.shopVisit.nearCounter(0);t++){std::array<Input,12> w{};w[0].connected=true;w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-canal.shopVisit.x[0],-1.f,1.f);canal.step(w,1);}
  in[0].interact=true; canal.step(in,1); in[0].interact=false; canal.step(in,1);
  in[0].interact=true; canal.step(in,1);
  check(canal.regionalActive()); // ordering at the counter challenges the Kettle Warden
  check(canal.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered);
  in[0].interact=false; canal.step(in,1);
 }
 {
  // Market west gate (-6.5,0): Silas stands at (5,0) and the Broker floor
  // at (5,3), so the east gate would talk/fight instead of travelling.
  Session gate; exploreIn(gate,AreaId::Market,1);
  for(int t=0;t<25;t++) { std::array<Input,12> idle{}; idle[0].connected=true; gate.step(idle,1); } // drain the 20-tick enter gateCooldown
  gate.world.walkers[0].x=-6.f; gate.world.walkers[0].z=0.f; // inside the west gate trigger, radius 1
  check(gate.world.gateSide(0)==-1);
  std::array<Input,12> in{}; in[0].connected=true;
  in[0].interact=true; gate.step(in,1);
  check(gate.world.area==AreaId::PortlandStreet); // interact travels a gate, like fire
  in[0].interact=false; gate.step(in,1);
 }
 {
  Session market; exploreIn(market,AreaId::Market,1);
  std::array<Input,12> in{}; in[0].connected=true; in[0].collect=true;
  market.step(in,1);
  check(market.meal.counterOpen && !market.world.exploring); // collect in the Market returns to the counter
 }
 {
  Session canal; exploreIn(canal,AreaId::Canal,1);
  std::array<Input,12> in{}; in[0].connected=true; in[0].collect=true;
  canal.step(in,1);
  check(!canal.meal.counterOpen && canal.world.exploring); // collect elsewhere does not open the counter
 }
 // RT-008 adoption (G-008, Grok Bot, executed at e0b33870): the 11
 // adversarial checks, ported faithfully (same fixtures, same assertions;
 // setup conditions are checks here, so a setup failure fails the suite
 // instead of printing SETUP_FAIL). T1/T3/T4/T5 failed on e0b33870 and
 // pass with the H4/L1/M3/H2 fixes; T2a-T2f/T6 passed on e0b33870 and
 // are regression coverage. T4 asserts refusal (the M-005 fix plan),
 // which is stricter than Grok's disjunction.
 auto rt008Idle=[]() { std::array<Input,12> in{}; for(auto& i:in) i.connected=true; return in; };
 auto rt008Tick=[](Session& s,const std::array<Input,12>& in,unsigned presence) { s.arena.setPresence(presence); s.step(in,presence); };
 auto rt008OwnsPressureRewards=[](const PlayerLoadout& l) {
  const int t=techniqueIndex("pressure_extraction"), b=bowlIndex("forged_iron"), g=ingredientIndex("pressure_broth");
  return t>=0 && b>=0 && g>=0 && (l.ownedTechniques&(1u<<static_cast<unsigned>(t))) && (l.ownedBowls&(1u<<static_cast<unsigned>(b))) && (l.ownedIngredients&(1u<<static_cast<unsigned>(g)));
 };
 auto rt008Counter=[](Session& s) { s.fortune.page=3; s.opening=MarketOpening::afterOrder(); s.progress.result=RunResult::Victory; s.arena.targetHealth=0; s.meal.open(); };
 // T1 (H4): the q7 Perfect Pressure challenge survives save/restore.
 {
  Session s; s.opening=MarketOpening::afterOrder(); s.arena.setPresence(15);
  for(auto& p:s.arena.players) p.health=0;
  s.fortune.campaign=true; s.fortune.page=3; s.beginExploration(15);
  bool ok=s.openCounter(); for(int v=0;v<3 && ok;v++) { s.meal.counterOpen=false; ok=s.openCounter(); }
  check(ok && storyPendingQuest(s.quests,4,StoryTrigger::Counter)==7); // reach the q7 branch on visit 4
  panelRecord(s.quests,0); // the tasting panel batch (pressure_panel_tests) is already run, so the counter press tells the cook
  rt008Tick(s,rt008Idle(),15); auto in=rt008Idle(); in[0].interact=true; rt008Tick(s,in,15); rt008Tick(s,rt008Idle(),15);
  check(s.quests.stages[7]==3 && s.challenge.open && s.pressureChallengePending && !rt008OwnsPressureRewards(s.loadouts[0])); // q7 choice opens the challenge with rewards withheld
  const std::string q=saveQuests(s.quests), l=saveLoadouts(s.loadouts), n=saveNarrative(s.story);
  Session r; r.opening=MarketOpening::afterOrder(); r.arena.setPresence(15); for(auto& p:r.arena.players) p.health=0; r.fortune.campaign=true; r.fortune.page=3;
  const bool restored=loadQuests(q,r.quests) && loadLoadouts(l,r.levels,r.loadouts) && loadNarrative(n,r.story);
  check(restored && r.quests.choices[7]!=0); // restore RTQUEST + loadouts + story
  r.meal.counterOpen=false; const bool opened=r.openCounter(); rt008Tick(r,rt008Idle(),15); rt008Tick(r,rt008Idle(),15);
  check(opened && r.challenge.open && r.pressureChallengePending); // after restore, the next counter visit reopens the pending challenge
 }
 // T2a: dodge before the 60-tick minimum does not close the counter.
 {
  Session s; rt008Counter(s); std::array<Input,12> in{}; in[0].connected=true;
  for(int t=0;t<30;t++) s.step(in,1);
  in[0].dodge=true; s.step(in,1); in[0].dodge=false; s.step(in,1);
  check(s.meal.counterOpen);
 }
 // T2b: a dodge held across open() never closes the counter.
 {
  Session s; std::array<Input,12> in{}; in[0].connected=true; in[0].dodge=true; rt008Counter(s);
  for(int t=0;t<100;t++) s.step(in,1);
  check(s.meal.counterOpen);
 }
 // T2c: dodge in stacked cooking closes cooking only; the counter stays open.
 {
  Session s; rt008Counter(s); std::array<Input,12> in{}; in[0].connected=true;
  for(int t=0;t<65;t++) s.step(in,1);
  s.cooking.openCooking(s.loadouts,1u,0);
  check(s.cooking.open); // cooking opens on the counter
  in[0].dodge=true; s.step(in,1); in[0].dodge=false; s.step(in,1); s.step(in,1);
  check(!s.cooking.open && s.meal.counterOpen);
 }
 // T2d: backToCounter with no modal open returns false and changes nothing.
 {
  Session s; rt008Counter(s); const int t0=s.meal.diners[0].tickets;
  const bool r=s.backToCounter();
  check(!r && s.meal.counterOpen && s.meal.diners[0].tickets==t0 && s.counterPanel()==1);
 }
 // T2e: cat + cooking stacked: Back closes the cat first, then cooking.
 {
  Session s; rt008Counter(s); s.cat.menuOpen=true; s.cooking.open=true;
  const bool first=s.backToCounter(); const bool catClosedFirst=!s.cat.menuOpen && s.cooking.open;
  const bool second=s.backToCounter();
  check(first && catClosedFirst && second && !s.cooking.open && s.meal.counterOpen);
 }
 // T2f: a disconnected player's dodge is ignored.
 {
  Session s; rt008Counter(s); std::array<Input,12> in{}; in[0].connected=true;
  for(int t=0;t<65;t++) s.step(in,1);
  in[0].connected=false; in[0].dodge=true; s.step(in,1); in[0].dodge=false; s.step(in,1);
  check(s.meal.counterOpen);
 }
 // T3 (L1): a Cross press at the Southbridge west gate travels to Norwich
 // Street (RT-13 grid; it led to Kelley Square before) instead of opening the Miss Ramen ordering menu.
 {
  Session s; s.opening.stage=OpeningStage::Fight; s.progress.beginRun(RunKind::Opening);
  s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(15); s.meal.beginFight();
  s.progress.result=RunResult::Victory; s.world.enter(15); s.world.area=AreaId::SouthbridgeStreet;
  for(int i=0;i<40;i++) s.step(rt008Idle(),15); // clear gate cooldown and the post-enter hold
  s.missRamen.sequenceComplete=true; s.missInterior.sequenceComplete=true;
  s.world.walkers[0].x=-6.f; s.world.walkers[0].z=-.5f;
  check(s.world.nearGate(0) && s.missRamen.nearDiner(s.world.walkers,0)); // (-6,-0.5) is inside both the west gate and the diner trigger
  auto p=rt008Idle(); p[0].interact=true; s.step(p,15);
  check(!s.missInterior.ordering && s.world.area==AreaId::NorwichStreet);
 }
 // T4 (M3): exploration is refused while cooking is open; nothing changes
 // (cooking is not silently closed, which would discard the bowl).
 {
  Session s; rt008Counter(s); std::array<Input,12> in{}; in[0].connected=true;
  for(int t=0;t<25;t++) s.step(in,1);
  s.cooking.openCooking(s.loadouts,1u,0);
  check(s.cooking.open && s.meal.counterOpen); // cooking open on the counter
  const bool began=s.beginExploration(1u);
  check(!began && s.cooking.open && s.meal.counterOpen && !s.world.exploring);
  check(s.exploreRefusalReason()=="Close the cooking modal first.");
 }
 // The challenge and festival refusals, with their reason lines (L6).
 {
  Session s; rt008Counter(s); s.challenge.open=true;
  check(!s.beginExploration(1u) && s.challenge.open && s.meal.counterOpen && !s.world.exploring);
  check(s.exploreRefusalReason()=="Close the pressure challenge first.");
  Session f; rt008Counter(f); f.festival.begin(FestivalStage::Hub);
  check(f.festival.open() && !f.beginExploration(1u) && f.festival.open() && f.meal.counterOpen && !f.world.exploring);
  check(f.exploreRefusalReason()=="Close the festival first.");
 }
 // A15: counterRefusalReason mirrors openCounter's guards, in guard
 // order; the first failing guard names the reason, and an allowed
 // counter reports empty. Each pin also checks openCounter agrees.
 {
  Session s; rt008Counter(s); s.progress.shopOpen=true;
  check(s.counterRefusalReason()=="Close the soy shop first." && !s.openCounter());
  Session b; rt008Counter(b); b.builder.open=true;
  check(b.counterRefusalReason()=="Close the Bowl Builder first." && !b.openCounter());
  Session f; rt008Counter(f); f.fortune.campaign=true; f.fortune.page=1;
  check(f.fortuneBlocking() && f.counterRefusalReason()=="Finish the fortune encounter first." && !f.openCounter());
  Session c; rt008Counter(c); check(c.chats.open(0,0));
  check(c.counterRefusalReason()=="Close the chat first." && !c.openCounter());
  Session g; // fresh session: the opening is not done, so the counter is not allowed
  check(g.counterRefusalReason()=="Finish the fight first." && !g.openCounter());
  Session m; rt008Counter(m); m.world.exploring=true; m.world.area=AreaId::Canal;
  check(m.counterAllowed() && m.counterRefusalReason()=="Return to the Market first." && !m.openCounter());
  Session o; rt008Counter(o); o.progress.shopOpen=true; o.builder.open=true; // first guard wins
  check(o.counterRefusalReason()=="Close the soy shop first.");
  Session a; rt008Counter(a); a.meal.counterOpen=false;
  check(a.counterRefusalReason().empty() && a.openCounter() && a.meal.counterOpen);
 }
 // T5 (H2 touch residue): openCat() is refused while the festival is open.
 {
  Session s; rt008Counter(s); s.story.stage=1; // the stray has arrived (catPresent)
  s.festival.begin(FestivalStage::Hub);
  check(s.festival.open() && s.story.catPresent() && !s.story.active); // festival open, cat present
  const bool opened=s.openCat();
  check(!opened && !s.cat.menuOpen);
 }
 // The same openCat guard covers cooking and the challenge; with no modal
 // open the cat menu still opens.
 {
  Session s; rt008Counter(s); s.story.stage=1; s.cooking.open=true;
  check(!s.openCat() && !s.cat.menuOpen); // refused while cooking is open
  Session c; rt008Counter(c); c.story.stage=1; c.challenge.open=true;
  check(!c.openCat() && !c.cat.menuOpen); // refused while the challenge is open
  Session p; rt008Counter(p); p.story.stage=1;
  check(p.openCat() && p.cat.menuOpen); // no modal open: the cat menu still opens
 }
 // Market cat refusal (2026-12-18): catRefusalReason mirrors openCat's
 // guards in order and names the one that refused; empty whenever
 // openCat() opens or closes the menu.
 {
  Session n; rt008Counter(n); // the stray has not arrived (story stage 0)
  check(n.catRefusalReason()=="The market cat has not arrived yet." && !n.openCat());
  Session s; rt008Counter(s); s.story.stage=1; s.progress.shopOpen=true;
  check(s.catRefusalReason()=="Close the soy shop first." && !s.openCat());
  Session cu; rt008Counter(cu); cu.story.stage=1; cu.customer.open=true;
  check(cu.catRefusalReason()=="Close the customer chat first." && !cu.openCat());
  Session co; rt008Counter(co); co.story.stage=1; co.cooking.open=true;
  check(co.catRefusalReason()=="Close the cooking modal first." && !co.openCat());
  Session ch; rt008Counter(ch); ch.story.stage=1; ch.challenge.open=true;
  check(ch.catRefusalReason()=="Close the pressure challenge first." && !ch.openCat());
  Session fe; rt008Counter(fe); fe.story.stage=1; fe.festival.begin(FestivalStage::Hub);
  check(fe.catRefusalReason()=="Close the festival first." && !fe.openCat());
  Session cl; rt008Counter(cl); cl.story.stage=1; cl.meal.counterOpen=false;
  check(cl.catRefusalReason()=="Open the ramen counter first." && !cl.openCat());
  Session g; // fresh session: the opening fight is not done
  check(!g.catRefusalReason().empty() && !g.openCat());
  Session o; rt008Counter(o); o.progress.shopOpen=true; o.customer.open=true; // first guard wins
  check(o.catRefusalReason()=="Close the soy shop first.");
  Session p; rt008Counter(p); p.story.stage=1;
  check(p.catRefusalReason().empty() && p.openCat() && p.cat.menuOpen);
  check(p.catRefusalReason().empty() && p.openCat() && !p.cat.menuOpen); // a second press closes the menu, not a refusal
  for(const Session* x:{&n,&s,&cu,&co,&ch,&fe,&cl,&o}) check(x->catRefusalReason().size()<=45); // short enough for one HUD line
 }
 // T6 (A9): an RTMEAL v2 record with the counter open loads (missTray
 // empty, antidotes kept), a Miss order is eaten at once (46c833ce), and
 // the record re-saves as v5 and round-trips.
 {
  const std::string payload="1 1 40 8 0 6 0 0 0 0 40 8 0 0 0 0 0 0 40 8 0 0 0 0 0 0 40 8 0 0 0 0 0 0 2 0 0 0";
  const std::string v2="RTMEAL 2 "+std::to_string(mealHash(payload))+"\n"+payload;
  Session s; s.fortune.page=3; s.opening=MarketOpening::afterOrder(); s.progress.result=RunResult::Victory; s.arena.targetHealth=0;
  const bool loaded=loadMealState(v2,s.meal);
  const bool missEats=orderMiss(s.meal.diners[0],0)==MealResult::Ate; // 46c833ce: eaten at once, no tray cap
  Restaurant again; const std::string v3=saveMealState(s.meal); const bool re=loadMealState(v3,again) && saveMealState(again)==v3;
  std::array<Input,12> in{}; in[0].connected=true; for(int t=0;t<5;t++) s.step(in,1);
  check(loaded && s.meal.counterOpen && s.meal.diners[0].tray[0]==6 && s.meal.diners[0].missTrayCount()==0 && s.meal.diners[0].antidotes==2 && missEats && v3.rfind("RTMEAL 5 ",0)==0 && re);
 }
 // F1/F2 (hardware session 2026-11-26): a Miss Ramen bowl carried back
 // can be eaten at the Kuru counter, and the Selected line names every
 // counter action. Party state mirrors the session: PECKISH, 0 tickets,
 // uneaten #812 bowls on the Miss tray.
 {
  Session s; s.fortune.page=3; s.opening=MarketOpening::afterOrder(); s.progress.result=RunResult::Victory; s.arena.targetHealth=0; s.meal.open();
  auto& d=s.meal.diners[0]; d.fullness=39; d.tickets=0; d.missTray[0]=2;
  check(tierOf(d.fullness)==HungerTier::Peckish);
  check(s.focusCounterAction(0,3) && d.cursor==kActionEatMissBase); // Choose food selects the carried bowl's Eat action
  check(s.counterMenuHint(0).find("Selected: Eat #812 (2 in tray)")!=std::string::npos);
  std::array<Input,12> in{}; in[0].connected=true; for(int t=0;t<25;t++) s.step(in,1);
  in[0].fire=true; s.step(in,1); in[0].fire=false; s.step(in,1);
  check(d.missTray[0]==1 && d.fullness==74 && tierOf(d.fullness)==HungerTier::Satisfied && d.tickets==0);
  check(resultText(d).find("Ate #812")!=std::string::npos);
  // Regression (46c833ce layout): Fight Again and Leave sit at kFoodCount+3/+4
  // and used to read as "Eat <Kuru dish>".
  d.cursor=kActionFightAgain; check(s.counterMenuHint(0).find("Selected: Challenge the Golden Chicken")!=std::string::npos);
  d.cursor=kActionLeave; check(s.counterMenuHint(0).find("Selected: Leave counter")!=std::string::npos);
  d.cursor=kActionAntidote; check(s.counterMenuHint(0).find("Selected: Buy Antidote")!=std::string::npos);
  d.cursor=kActionFestival; check(s.counterMenuHint(0).find("Selected: Super Bowl Ramen Festival")!=std::string::npos);
  d.cursor=kActionTalk; check(s.counterMenuHint(0).find("Selected: Talk to Mabel")!=std::string::npos);
  d.cursor=kActionEatMissBase+1; check(s.counterMenuHint(0).find("Selected: Eat Showroom Special")!=std::string::npos);
  check(actionLabel(d,kActionEatMissBase).find("Eat #812, +26 fullness (have 1)")!=std::string::npos); // capped gain at fullness 74 (economy depth 4)
 }
 std::printf("%d counter-input checks passed\n",checks);
}
