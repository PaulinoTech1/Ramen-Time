// MAKE WORCESTER PLAYABLE Phase 3: first customer quest (Mabel, the
// morning regular). The order (Chintan + Shio), clarification, the talk
// modal, the serve evaluation, the RTCUST record, and the Session
// integration: Talk action, cook with the order hint, serve from the
// cooking Done screen, verdict, one-time first-service XP.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle(unsigned presence=15) { Inputs in{}; for(unsigned i=0;i<4;i++) in[i].connected=(presence&(1u<<i))!=0; return in; }
static Inputs withConfirm(unsigned player,unsigned presence=15) { auto in=idle(presence); in[player].interact=true; return in; }
static Inputs withDown(unsigned player,unsigned presence=15) { auto in=idle(presence); in[player].z=1.f; return in; }
// One confirm press: release, press, release.
static void press(Customer& c,unsigned presence=1) {
 c.step(idle(presence),presence);
 c.step(withConfirm(0,presence),presence);
 c.step(idle(presence),presence);
}
static void pressDown(Customer& c,unsigned presence=1) {
 c.step(idle(presence),presence); // release the open requireRelease first
 c.step(withDown(0,presence),presence);
 c.step(idle(presence),presence);
}
int main() {
 // --- evaluateServe: the match is broth + tare, the grade gates satisfaction ---
 {
  const auto perfect=evaluateServe(22,1,95,true);
  require(perfect.match && perfect.satisfied,"a matching Exceptional bowl satisfies her");
  require(std::string(perfect.line).find("exactly it")!=std::string::npos,"a matching Exceptional bowl delights her");
  const auto good=evaluateServe(22,1,70,true);
  require(good.match && good.satisfied,"a matching Good bowl satisfies her");
  require(std::string(good.line).find("rough around the edges")!=std::string::npos,"a matching Good bowl is right but rough");
  const auto rough=evaluateServe(22,1,40,true);
  require(rough.match && !rough.satisfied,"a matching bowl below Solid does not satisfy her");
  require(std::string(rough.line).find("needs work")!=std::string::npos,"a rough matching bowl asks for another try");
  require(std::string(rough.line).find("This bowl scored 40 overall; a Solid bowl, 60 or better, satisfies her.")!=std::string::npos,"a rough matching bowl names its score and the Solid target");
  require(std::string(good.line).find("Solid bowl,")==std::string::npos && std::string(perfect.line).find("Solid bowl,")==std::string::npos,"a satisfying bowl carries no target line");
  require(evaluateServe(22,1,60,true).satisfied,"overall exactly 60 satisfies her (the Solid boundary)");
  require(!evaluateServe(22,1,59,true).satisfied,"overall 59 does not satisfy her");
  const auto wrongTare=evaluateServe(22,0,95,true);
  require(!wrongTare.match && !wrongTare.satisfied,"the right broth with the wrong tare does not match");
  require(std::string(wrongTare.line).find("Chintan and shio")!=std::string::npos && std::string(wrongTare.line).find("Shoyu Tare")!=std::string::npos,"a clarified mismatch names what was asked and what was served");
  const auto wrongBroth=evaluateServe(23,1,95,true);
  require(!wrongBroth.match && !wrongBroth.satisfied,"the wrong broth with the right tare does not match");
  const auto vague=evaluateServe(23,0,95,false);
  require(!vague.match && !vague.satisfied,"a vague mismatch does not match");
  require(std::string(vague.line).find("rich and dark")!=std::string::npos,"a vague mismatch hints at the request without naming ingredients");
 }
 // --- Talk flow: choices, clarification, dodge, satisfied thanks, verdict ---
 {
  Customer c; c.openTalk();
  require(c.open && c.orderState==0,"the talk modal opens with no order yet");
  require(customerText(c).find("old way")!=std::string::npos,"the first talk states the vague request");
  pressDown(c,1);
  require(c.selection==1,"navigation moves the choice");
  press(c,1); // "I'll cook it" from the vague request
  require(!c.open && c.orderState==1,"accepting the vague request takes the order and closes");
  require(std::string(c.orderHint()).find("clear and salty")!=std::string::npos,"the vague order hint reads the vague request");
  // Clarification: ask what she means, read the explicit order, confirm to cook.
  Customer d; d.openTalk();
  press(d,1); // selection 0: "Ask what she means by the old way"
  require(d.open && d.orderState==2,"clarifying leaves the modal open on the explicit order");
  require(customerText(d).find("Chintan and shio")!=std::string::npos,"the clarified order names the broth and the tare");
  require(std::string(d.orderHint()).find("Chintan + Shio")!=std::string::npos,"the clarified order hint names both");
  press(d,1); // "I'll cook it"
  require(!d.open && d.orderState==2,"confirming the explicit order closes");
  // Dodge steps away without taking or changing the order.
  Customer e; e.openTalk();
  auto dodge=idle(1); dodge[0].dodge=true;
  e.step(dodge,1);
  require(!e.open && e.orderState==0,"dodging the talk takes no order");
  // An active order shows the reminder; a satisfied order shows thanks.
  Customer f; f.orderState=1; f.openTalk();
  require(customerText(f).find("You remember")!=std::string::npos,"an active vague order shows the reminder");
  press(f,1);
  require(!f.open,"confirming an active order closes");
  Customer g; g.orderState=3; g.openTalk();
  require(customerText(g).find("Thank you")!=std::string::npos,"a satisfied order shows thanks");
  press(g,1);
  require(!g.open,"confirming the thanks closes");
  // The verdict shows once, then clears.
  Customer h; h.verdict="MABEL: That's the old way."; h.showVerdict=true; h.openTalk();
  require(customerText(h).find("That's the old way")!=std::string::npos,"the verdict shows in the modal");
  press(h,1);
  require(!h.open && !h.showVerdict && h.verdict.empty(),"confirming the verdict clears it and closes");
 }
 // --- RTCUST: roundtrip, corruption, bad version, missing record ---
 {
  Customer c; c.orderState=2; c.served=3;
  const auto text=saveCustomer(c);
  Customer restored; require(loadCustomer(text,restored),"a saved RTCUST record loads");
  require(restored.orderState==2 && restored.served==3,"the roundtrip preserves the order state and served count");
  require(!restored.open,"a restored record never reopens the modal");
  Customer bad;
  require(!loadCustomer("RTCUST 1 0\n0 0 0 0",bad),"a bad hash is rejected");
  require(!loadCustomer("RTCUST 2 "+std::to_string(mealHash("0 0"))+"\n0 0",bad),"a bad version is rejected");
  require(!loadCustomer(text+" trailing",bad),"trailing data is rejected");
  Customer fresh; require(!loadCustomer("",fresh),"a missing record loads nothing (defaults stand)");
  Customer overflow; overflow.orderState=4; require(!validCustomer(overflow),"an out-of-range order state fails validation");
  Customer overflow2; overflow2.served=100001; require(!validCustomer(overflow2),"an out-of-range served count fails validation");
 }
 // --- Session serve: mismatch leaves the order open, satisfaction pays once ---
 {
  Session s;
  s.customer.orderState=1; // vague order taken
  s.lastCookedBroth=22; s.lastCookedTare=0; s.cooking.evaluation.overall=95; // right broth, wrong tare
  s.serveCustomerBowl(1);
  require(s.customer.orderState==1 && s.customer.served==1,"a mismatched serve leaves the order open and counts the serve");
  require(s.levels[0].xp==0,"a mismatched serve pays no service XP");
  require(s.customer.open && s.customer.showVerdict,"a serve opens the verdict modal");
  require(s.customer.verdict.find("not what I asked for")!=std::string::npos,"the mismatch verdict says so");
  // Close the verdict, then serve the right bowl.
  auto dodge=idle(1); dodge[0].dodge=true; s.step(dodge,1);
  require(!s.customer.open,"the verdict closes on dodge");
  s.lastCookedBroth=22; s.lastCookedTare=1; s.cooking.evaluation.overall=95;
  s.serveCustomerBowl(1);
  require(s.customer.orderState==3 && s.customer.served==2,"a matching Exceptional bowl satisfies her");
  require(s.levels[0].xp==25,"the first satisfied service pays 25 XP once");
  auto dodge2=idle(1); dodge2[0].dodge=true; s.step(dodge2,1);
  s.lastCookedBroth=22; s.lastCookedTare=1; s.cooking.evaluation.overall=95;
  s.serveCustomerBowl(1);
  require(s.levels[0].xp==25 && s.customer.served==3,"a repeat satisfied serve pays no second XP");
 }
 // --- Session integration: Talk, clarify, cook the order, serve it ---
 {
  Session s;
  s.opening.stage=OpeningStage::Fight; // reach fightReady without playing the opening
  s.progress.beginRun(RunKind::Opening);
  s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
  s.meal.beginFight();
  s.progress.result=RunResult::Victory; // encounter ended, counter allowed
  auto in=idle(1); in[0].collect=true; s.step(in,1);
  require(s.meal.counterOpen,"collect after the fight opens the counter");
  for(int i=0;i<25;i++) s.step(idle(1),1); // past the counter anti-mash clock
  // Navigate the counter cursor to Talk and open the modal.
  const int start=s.meal.diners[0].cursor;
  const int downs=(kActionTalk-start+kCounterActions)%kCounterActions;
  for(int i=0;i<downs;i++) { auto d=idle(1); d[0].z=1.f; s.step(d,1); s.step(idle(1),1); }
  require(s.meal.diners[0].cursor==kActionTalk,"the cursor reaches the Talk action");
  s.step(idle(1),1);
  auto conf=idle(1); conf[0].interact=true; s.step(conf,1); s.step(idle(1),1);
  require(s.customer.open,"the Talk action opens the customer modal");
  require(s.meal.counterOpen,"the counter stays open underneath the talk modal");
  auto pressS=[&]() { s.step(idle(1),1); s.step(withConfirm(0,1),1); s.step(idle(1),1); };
  pressS(); // "Ask what she means by the old way"
  require(s.customer.open && s.customer.orderState==2,"clarifying leaves the modal open on the explicit order");
  pressS(); // "I'll cook it"
  require(!s.customer.open && s.customer.orderState==2,"confirming the explicit order closes and takes it");
  // Navigate up once to Cook and open the cooking modal.
  auto up=idle(1); up[0].z=-1.f; s.step(up,1); s.step(idle(1),1);
  require(s.meal.diners[0].cursor==kActionCook,"the cursor moves up to the Cook action");
  s.step(idle(1),1);
  auto conf2=idle(1); conf2[0].interact=true; s.step(conf2,1); s.step(idle(1),1);
  require(s.cooking.open,"the Cook action opens the cooking modal");
  require(s.cooking.serveOffered,"an active order offers to serve the finished bowl");
  require(s.cooking.orderHint.find("Chintan + Shio")!=std::string::npos,"the cooking modal shows the clarified order");
  require(s.cooking.orderHint.find("Mabel")!=std::string::npos,"the order hint names the customer");
  // Drive the bowl: Chintan, Firm noodles, heat, Shio tare, nori topping.
  auto pressC=[&]() { s.step(idle(1),1); s.step(withConfirm(0,1),1); s.step(idle(1),1); };
  pressC(); // broth (house Chintan lesson)
  auto left=idle(1); left[0].x=-1.f; s.step(left,1); s.step(idle(1),1); // Firm
  pressC(); // noodles -> heat
  require(s.cooking.stage==CookingStage::Heat,"the Session modal reaches heat");
  int guard=0;
  while(s.cooking.stage==CookingStage::Heat && guard++<2000) {
   auto h=idle(1); if(s.cooking.temperature<88) h[0].interact=true; s.step(h,1);
  }
  require(s.cooking.stage==CookingStage::Tare,"heat completes in the Session modal");
  auto dn=idle(1); dn[0].z=1.f; s.step(dn,1); s.step(idle(1),1); // shoyu -> shio
  require(s.cooking.cursor==1,"the tare cursor moves to Shio");
  pressC(); // tare -> assembly
  auto dn2=idle(1); dn2[0].z=1.f; s.step(dn2,1); s.step(idle(1),1); // none -> nori
  const int xpBefore=s.levels[0].xp;
  pressC(); // finish
  require(s.cooking.stage==CookingStage::Done,"the Session modal finishes the bowl");
  require(s.levels[0].xp==xpBefore+kCookingFirstBowlXp,"the first Chintan bowl pays 25 XP on completion");
  require(s.cooking.evaluation.overall>=60,"the served bowl grades Solid or better");
  pressC(); // Done Confirm: serve it to Mabel
  require(!s.cooking.open,"serving closes the cooking modal");
  require(s.customer.open && s.customer.showVerdict,"serving opens the verdict modal");
  require(s.customer.orderState==3,"the matching bowl satisfies the order");
  require(s.customer.served==1,"the serve is counted");
  require(s.levels[0].xp==xpBefore+kCookingFirstBowlXp+kCustomerFirstServiceXp,"the first satisfied service pays 25 XP on top of the first-bowl XP");
  require(s.customer.verdict.find("exactly it")!=std::string::npos,"the verdict delights her");
  pressS(); // close the verdict
  require(!s.customer.open,"the verdict closes on confirm");
  // Save and restore: the satisfied order persists.
  const std::string custText=saveCustomer(s.customer);
  Session s2;
  s2.beginCustomerRestore(); require(s2.restoreCustomer(custText),"RTCUST restores into a fresh session");
  require(s2.customer.orderState==3 && s2.customer.served==1,"the restored order stays satisfied with one serve");
 }
 std::cout<<"customer_tests: "<<checks<<" checks passed\n";
 return 0;
}
