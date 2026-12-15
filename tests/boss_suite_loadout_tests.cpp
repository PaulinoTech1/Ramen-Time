// Boss Suite item loadout (RT-8, Grok Bot, 2026-12-13): after a boss
// is chosen, each player picks the bowl, ingredients, sauce and
// antidotes they carry into the fight, then the host starts it. Pins
// selection, the bowl slot/capacity limit, the default (Quick start)
// kit, the kit carried into the fight, a disconnected or late slot
// never blocking, Back behaviour, retry keeping the kits, and the text
// markers that never rely on colour.
#include <array>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"boss suite loadout assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
void stick(Session& s,unsigned p,int slot,float x,float z) { Inputs in=idle(); in[static_cast<std::size_t>(slot)].x=x; in[static_cast<std::size_t>(slot)].z=z; s.step(in,p); s.step(idle(),p); }
void press(Session& s,unsigned p,int slot,bool confirm=true) { Inputs in=idle(); if(confirm) in[static_cast<std::size_t>(slot)].interact=true; else in[static_cast<std::size_t>(slot)].dodge=true; s.step(in,p); s.step(idle(),p); }
void toRow(Session& s,unsigned p,int slot,SuiteKitRow row) { for(int i=0;i<12 && s.suite.kits[static_cast<std::size_t>(slot)].row!=static_cast<int>(row);i++) stick(s,p,slot,0.f,1.f); require(s.suite.kits[static_cast<std::size_t>(slot)].row==static_cast<int>(row),"the row cursor reaches the wanted row"); }
bool has(const std::string& t,const char* s) { return t.find(s)!=std::string::npos; }
void openLoadout(Session& s,unsigned p) { s.enterBossSuite(); s.step(idle(),p); press(s,p,0); require(s.suite.screen==SuiteScreen::Loadout,"Confirm on boss select opens the item loadout, not the fight"); require(!s.regionalActive(),"no fight starts on the first Confirm"); }

void testOpenAndDefault() {
 HEAP_SESSION(s);
 openLoadout(s,1u);
 require(s.suite.pendingBoss==suiteRowBoss(0) && s.suite.pendingKind==suiteRowKind(0),"the chosen row waits on the loadout");
 const auto& k=s.suite.kits[0];
 const PlayerLoadout preset=suiteTierLoadout(SuiteTier::Fresh);
 require(k.items.bowl==preset.bowl && k.items.ingredients==preset.ingredients,"the default kit is the tier preset bowl and ingredients");
 require(k.soy==suiteTierSoy(SuiteTier::Fresh) && k.antidotes==0,"the default sauce is the tier sauce, no antidotes");
 require(k.row==static_cast<int>(SuiteKitRow::Ready),"focus starts on Start fight so Confirm twice is a quick start");
 const std::string t=s.bossSuiteText();
 require(has(t,"CHOOSE ITEMS") && has(t,"> Start fight") && has(t,"[STARTS FIGHT]"),"the loadout text names the screen, the focus marker and the host");
 require(has(t,"Bowl: < ") && has(t,"Sauce: < ") && has(t,"Antidotes: < ") && has(t,"Ingredient: < ") && has(t,"Quick start"),"a small party sees every row");
 press(s,1u,0);
 require(s.suite.screen==SuiteScreen::Fight && s.regionalActive(),"the second Confirm starts the fight");
}
void testSelectionAndSlotLimit() {
 SuiteKit k=suiteDefaultKit(SuiteTier::Fresh); // Ordinary Ceramic: 2 slots, 3 capacity, Shoyu Tare + Nori
 require(suiteKitIngredientCount(k)==2,"the Fresh bowl starts full by slots");
 const int chashu=ingredientIndex("chashu");
 require(!suiteKitFits(k,chashu) && !suiteKitToggleIngredient(k,chashu),"a third ingredient does not fit two slots");
 require(suiteKitIngredientCount(k)==2,"a refused add changes nothing");
 require(suiteKitToggleIngredient(k,ingredientIndex("nori")) && suiteKitIngredientCount(k)==1,"Confirm on an ingredient in the bowl removes it");
 const bool fits=suiteKitFits(k,chashu);
 require(suiteKitToggleIngredient(k,chashu)==fits,"adding follows the capacity check");
 require(suiteKitIngredientCost(k)<=suiteKitBowl(k).capacity && suiteKitIngredientCount(k)<=suiteKitBowl(k).slots,"the kit never passes slots or capacity");
 SuiteKit big=suiteDefaultKit(SuiteTier::Maxed);
 require(suiteKitIngredientCount(big)==8,"the Legendary preset holds eight");
 big.items.bowl=0; trimIngredientsToBowl(big.items);
 require(suiteKitIngredientCount(big)<=2 && suiteKitIngredientCost(big)<=3,"a smaller bowl trims the kit back inside its limits");
 SuiteKit c=suiteDefaultKit(SuiteTier::Fresh);
 suiteKitCycleBowl(c,-1); require(c.items.bowl==static_cast<int>(kBowls.size())-1,"bowl cycling wraps");
 suiteKitCycleSoy(c,-1); require(c.soy==Soy::Harmony,"sauce cycling wraps to the last sauce");
 for(int i=0;i<10;i++) suiteKitStepAntidotes(c,1);
 require(c.antidotes==kSuiteKitMaxAntidotes,"antidotes cap at the tray limit of 6");
 for(int i=0;i<10;i++) suiteKitStepAntidotes(c,-1);
 require(c.antidotes==0,"antidotes never go below zero");
 // Driven through input on the screen.
 HEAP_SESSION(s);
 openLoadout(s,1u);
 toRow(s,1u,0,SuiteKitRow::Sauce);
 stick(s,1u,0,1.f,0.f);
 require(s.suite.kits[0].soy==Soy::Light,"stick right on Sauce picks the next sauce");
 require(has(s.bossSuiteText(),"> Sauce: < Light Shoyu >"),"the focused row reads the new sauce with the marker");
 toRow(s,1u,0,SuiteKitRow::Ingredient);
 const std::string t=s.bossSuiteText();
 require(has(t,"[IN BOWL]") || has(t,"[NO ROOM]") || has(t,"{Confirm}: add"),"the ingredient row states its state in words");
}
void testCarriedIntoFight() {
 HEAP_SESSION(s);
 const unsigned p=3u;
 openLoadout(s,p);
 auto& k=s.suite.kits[0];
 k.items.bowl=bowlIndex("artisan"); trimIngredientsToBowl(k.items);
 require(suiteKitToggleIngredient(k,ingredientIndex("chashu")),"the bigger bowl takes another ingredient");
 k.soy=Soy::Harmony; k.antidotes=3;
 const auto pickedIngredients=k.items.ingredients;
 press(s,p,0);
 require(s.suite.screen==SuiteScreen::Fight && s.regionalActive(),"the host starts the fight");
 require(s.loadouts[0].bowl==bowlIndex("artisan") && s.loadouts[0].ingredients==pickedIngredients,"P1 fights with the chosen bowl and ingredients");
 require(s.progress.equipped[0]==Soy::Harmony && s.progress.combatSoy(0)==Soy::Harmony,"P1 fights with the chosen sauce");
 require(s.meal.diners[0].antidotes==3,"P1 carries the chosen antidotes");
 require(validLoadout(s.levels[0],s.loadouts[0]),"the carried loadout is a valid loadout");
 const PlayerLoadout preset=suiteTierLoadout(SuiteTier::Fresh);
 require(s.loadouts[1].bowl==preset.bowl && s.loadouts[1].ingredients==preset.ingredients && s.meal.diners[1].antidotes==0,"P2, untouched, fights with the default kit");
 // Retry from results keeps the kits.
 for(int i=0;i<10 && s.regionalActive();i++) { s.regional->setBossHealth(0); s.step(idle(),p); }
 require(s.suite.screen==SuiteScreen::Results,"the fight resolves");
 for(int i=0;i<30 && s.suite.screen==SuiteScreen::Results;i++) { s.step(idle(),p); if(i==25) { Inputs in=idle(); in[0].interact=true; s.step(in,p); } }
 require(s.suite.screen==SuiteScreen::Fight,"retry starts the fight again");
 require(s.loadouts[0].bowl==bowlIndex("artisan") && s.progress.equipped[0]==Soy::Harmony && s.meal.diners[0].antidotes==3,"retry keeps the chosen kit");
}
void testDisconnectedAndLateDoNotBlock() {
 HEAP_SESSION(s);
 const unsigned p=7u;
 openLoadout(s,p);
 s.suite.kits[1].soy=Soy::Tamari; // P2 chose a sauce, then lost their controller
 Inputs away=idle(); away[1].connected=false;
 s.step(away,p);
 require(has(s.bossSuiteText(),"[AWAY - keeps these items]"),"a disconnected player is marked AWAY in words");
 // P4 joins late, while the loadout is open.
 const unsigned late=p|8u;
 Inputs joinPress=away; joinPress[3].interact=true; // a held Confirm on the join tick must not act
 s.step(joinPress,late);
 require(s.suite.kits[3].seen && !s.suite.kits[3].ready,"a late joiner seeds its latches without acting");
 Inputs go=away; go[0].interact=true;
 s.step(go,late);
 require(s.suite.screen==SuiteScreen::Fight && s.regionalActive(),"the host starts even with a player AWAY and one not ready");
 require(s.progress.equipped[1]==Soy::Tamari,"the AWAY player fights with the kit they held");
 require(s.loadouts[3].bowl==suiteTierLoadout(SuiteTier::Fresh).bowl,"the late joiner fights with the default kit");
}
void testReadyBackAndQuickStart() {
 HEAP_SESSION(s);
 const unsigned p=3u;
 openLoadout(s,p);
 press(s,p,1);
 require(s.suite.kits[1].ready && s.suite.screen==SuiteScreen::Loadout,"a non-host Confirm on Ready marks ready and starts nothing");
 require(has(s.bossSuiteText(),"[READY]"),"ready reads as a word");
 stick(s,p,1,0.f,1.f); stick(s,p,1,1.f,0.f);
 require(s.suite.kits[1].items.bowl==suiteTierLoadout(SuiteTier::Fresh).bowl,"a ready player's kit is locked until they un-ready");
 press(s,p,1,false);
 require(!s.suite.kits[1].ready,"a non-host Back clears Ready");
 s.suite.kits[1].soy=Soy::Storm;
 toRow(s,p,1,SuiteKitRow::QuickStart);
 press(s,p,1);
 require(s.suite.kits[1].soy==suiteTierSoy(SuiteTier::Fresh) && s.suite.kits[1].ready,"Quick start restores the default kit and marks ready");
 press(s,p,0,false);
 require(s.suite.screen==SuiteScreen::Select && !s.regionalActive(),"the host's Back returns to boss select");
 // Kits survive for the session while the tier is unchanged.
 s.suite.kits[0].antidotes=2;
 press(s,p,0);
 require(s.suite.screen==SuiteScreen::Loadout && s.suite.kits[0].antidotes==2,"reopening keeps this session's picks");
 press(s,p,0,false);
 stick(s,p,0,1.f,0.f); // tier to Seasoned
 require(s.suite.tier==SuiteTier::Seasoned && !s.suite.kitsApplied,"a tier change drops the applied kits");
 press(s,p,0);
 require(s.suite.kits[0].items.bowl==suiteTierLoadout(SuiteTier::Seasoned).bowl && s.suite.kits[0].antidotes==0,"a new tier rebuilds kits from its preset");
}
void testLargePartyCompact() {
 HEAP_SESSION(s);
 const unsigned p=0xFFFu;
 openLoadout(s,p);
 const std::string t=s.bossSuiteText();
 int lines=0; for(char c:t) if(c=='\n') ++lines;
 require(lines<=2+1+24+1,"twelve players fit in two lines each");
 require(has(t,"P12 [CHOOSING]"),"every seat is listed by number and state");
 press(s,p,0);
 require(s.suite.screen==SuiteScreen::Fight,"twelve players never block the host's start");
}
}
int main() {
 testOpenAndDefault();
 testSelectionAndSlotLimit();
 testCarriedIntoFight();
 testDisconnectedAndLateDoNotBlock();
 testReadyBackAndQuickStart();
 testLargePartyCompact();
 std::cout<<"boss suite loadout tests passed ("<<checks<<" checks)\n";
 return 0;
}
