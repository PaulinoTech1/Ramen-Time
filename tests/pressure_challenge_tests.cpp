// Perfect Pressure cooking-engineering challenge (quest 7): the quality
// model, the modal interaction, and the Session integration that gates the
// Pressure Extraction technique + Forged Iron Bowl on challenge success
// (the Boiler Tare narrative reward stays with the dialogue choice).
#include <iostream>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/pressure_challenge.h"
#include "../gameplay/story_quests.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void tick(Session& s,const Inputs& in,unsigned presence=15) { s.arena.setPresence(presence); s.step(in,presence); }
static void press(Session& s,int p,unsigned presence=15) { auto in=idle(); in[static_cast<std::size_t>(p)].interact=true; tick(s,in,presence); tick(s,idle(),presence); }
static void dodge(Session& s,int p,unsigned presence=15) { auto in=idle(); in[static_cast<std::size_t>(p)].dodge=true; tick(s,in,presence); tick(s,idle(),presence); }
static void navZ(Session& s,int p,float z,unsigned presence=15) { auto in=idle(); in[static_cast<std::size_t>(p)].z=z; tick(s,in,presence); tick(s,idle(),presence); }
static bool ownsBowl(const Session& s,int p,const char* id) { const int i=bowlIndex(id); return i>=0 && (s.loadouts[static_cast<std::size_t>(p)].ownedBowls&(1u<<static_cast<unsigned>(i)))!=0; }
static bool ownsTechnique(const Session& s,int p,const char* id) { const int i=techniqueIndex(id); return i>=0 && (s.loadouts[static_cast<std::size_t>(p)].ownedTechniques&(1u<<static_cast<unsigned>(i)))!=0; }
// The cooker starts off-spec on a fresh attempt (cf2b1ae3). Checks of the
// modal mechanics and the reward gate pin the optimal values explicitly.
static void setOptimal(PressureChallenge& c) { c.pressure=kPressureOptimal; c.duration=kDurationOptimal; c.power=kPowerOptimal; c.volume=kVolumeOptimal; }
// Drive the q7 choice through the Session (the story_tests pattern):
// four counter visits, then confirm the pending branch.
static Session choosePerfectPressure() {
 Session s; s.opening=MarketOpening::afterOrder(); s.arena.setPresence(15);
 for(auto& p:s.arena.players) p.health=0;
 s.fortune.campaign=true; s.fortune.page=3; s.beginExploration(15);
 require(s.openCounter(),"counter opens (visit 1)");
 s.meal.counterOpen=false; require(s.openCounter(),"counter opens (visit 2)");
 s.meal.counterOpen=false; require(s.openCounter(),"counter opens (visit 3)");
 s.meal.counterOpen=false; require(s.openCounter(),"counter opens (visit 4)");
 require(storyPendingQuest(s.quests,4,StoryTrigger::Counter)==7,"visit 4: Perfect Pressure branch pending");
 panelRecord(s.quests,0); // the tasting panel batch (pressure_panel_tests) is already run, so the counter press tells the cook
 auto in=idle(); in[0].interact=false; tick(s,in,15);
 in=idle(); in[0].interact=true; tick(s,in,15); tick(s,idle(),15);
 require(s.quests.stages[7]==3,"q7 completes on the choice");
 require((s.progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Convection)))!=0,"Boiler Tare granted by the dialogue choice");
 return s;
}
int main() {
 // --- Quality model: optimal is 100, each penalty is exact ---
 {
  PressureChallenge c;
  setOptimal(c);
  require(c.quality()==100 && c.success(),"optimal parameters score 100 and succeed");
  c.pressure=1; require(c.quality()==85,"pressure 1 costs 15");
  c.pressure=2; c.duration=20; require(c.quality()==68 && !c.success(),"duration 20 costs 32 and fails");
  c.duration=19; require(c.quality()==72 && c.success(),"duration 19 costs 28 and passes (threshold is 70)");
  c.duration=12; c.power=5; require(c.quality()==76,"power 5 costs 24");
  c.power=3; c.volume=2; require(c.quality()==84,"volume 2 costs 16");
  c.volume=4; c.pressure=3; c.duration=16; require(c.quality()==54,"pressure 3 + duration 16: 15 + 16 + 15 interaction");
  c.pressure=2; c.duration=12; c.power=5; c.volume=2; require(c.quality()==45,"power 5 + volume 2: 24 + 16 + 15 interaction");
  c.power=1; c.volume=4; c.duration=5; require(c.quality()==33,"power 1 + duration 5: 24 + 28 + 15 interaction");
  c.pressure=3; c.duration=20; c.power=5; c.volume=2; require(c.quality()==0,"worst case clamps to 0");
  c.pressure=3; c.duration=16; c.power=3; c.volume=4;
  require(has(c.hint(),"Overcooked"),"hint names the overcooked interaction");
  c.pressure=2; c.duration=12; c.power=5; c.volume=2;
  require(has(c.hint(),"Burnt"),"hint names the burning interaction");
  c.pressure=2; c.duration=12; c.power=3; c.volume=4;
  require(has(c.hint(),"nod"),"hint is positive at optimal parameters");
 }
 // --- Modal interaction: cursor, adjust clamps, confirm, held confirm, dodge ---
 {
  PressureChallenge c; c.openChallenge();
  require(c.open && c.pressure==3 && c.duration==16 && c.power==4 && c.volume==2 && c.attempts==0 && !c.failed && c.cursor==0 && c.notice==0 && c.lastQuality==-1,"openChallenge resets to the off-spec starting parameters");
  setOptimal(c);
  // The first confirm is swallowed by requireRelease (anti-mash: the
  // story-choice press must not run the simulation).
  auto in=idle(); in[0].interact=true;
  require(!c.step(in,15) && c.open,"first confirm after opening is swallowed");
  in=idle(); require(!c.step(in,15),"release tick does nothing");
  // Cursor: z +1 moves down, z -1 moves up, wraps 0 -> 3.
  in=idle(); in[0].z=1.f; require(!c.step(in,15) && c.cursor==1,"z +1 moves the cursor to duration");
  in=idle(); require(!c.step(in,15),"release");
  in=idle(); in[0].z=-1.f; require(!c.step(in,15) && c.cursor==0,"z -1 moves the cursor back to pressure");
  in=idle(); require(!c.step(in,15),"release");
  in=idle(); in[0].z=-1.f; require(!c.step(in,15) && c.cursor==3,"cursor wraps 0 -> 3");
  in=idle(); require(!c.step(in,15),"release");
  // Adjust: x +1 / -1 moves the value under the cursor, clamped to range.
  in=idle(); in[0].x=1.f; require(!c.step(in,15) && c.volume==5,"x +1 raises the volume under the cursor");
  in=idle(); require(!c.step(in,15),"release");
  in=idle(); in[0].x=1.f; require(!c.step(in,15) && c.volume==6,"volume rises to its max");
  in=idle(); require(!c.step(in,15),"release");
  in=idle(); in[0].x=1.f; require(!c.step(in,15) && c.volume==6,"volume clamps at 6");
  in=idle(); require(!c.step(in,15),"release");
  // Confirm at volume 6 scores 84, which still passes the 70 threshold.
  in=idle(); in[0].interact=true;
  require(c.step(in,15) && !c.open && c.notice==1 && c.lastQuality==84,"confirm at volume 6 scores 84 and succeeds (threshold is 70)");
  // A failing run keeps the modal open: duration 20 scores 68.
  PressureChallenge f; f.openChallenge(); setOptimal(f); f.duration=20;
  in=idle(); require(!f.step(in,15),"release after opening (anti-mash)");
  in=idle(); in[0].interact=true;
  require(!f.step(in,15) && f.open && f.notice==2 && f.lastQuality==68,"confirm at duration 20 scores 68 and fails (notice 2)");
  // Holding confirm does not re-run the simulation (confirmHeld is still set).
  in=idle(); in[0].interact=true; require(!f.step(in,15) && f.lastQuality==68 && f.notice==2,"held confirm after a failure does not re-run");
  in=idle(); in[0].interact=true; require(!f.step(in,15) && f.lastQuality==68,"still held: no second run");
  in=idle(); require(!f.step(in,15),"release");
  // Fix the duration and confirm: success closes the modal.
  f.duration=12;
  in=idle(); in[0].interact=true;
  require(f.step(in,15) && !f.open && f.notice==1 && f.lastQuality==100,"confirm at optimal succeeds and closes the modal");
  // Dodge closes without success.
  PressureChallenge d; d.openChallenge();
  in=idle(); in[0].dodge=true;
  require(!d.step(in,15) && !d.open,"dodge closes the challenge without granting rewards");
  // Text: shows the parameters, the controls, and the optimal hint.
  PressureChallenge t; t.openChallenge();
  const std::string text=pressureChallengeText(t);
  require(has(text,"[The Perfect Pressure] Batch 1 of 3") && has(text,"Pressure (atm): 3") && has(text,"Optimal is near"),"challenge text shows the batch, parameters and the optimal hint");
  PressureChallenge closed; require(pressureChallengeText(closed).empty(),"closed challenge has no text");
 }
 // --- Session integration: the choice opens the challenge, rewards wait ---
 {
  Session s=choosePerfectPressure();
  require(s.challenge.open && s.pressureChallengePending,"the q7 choice opens the challenge and sets the pending flag");
  for(int p=0;p<4;p++) {
   require(!ownsTechnique(s,p,"pressure_extraction"),"Pressure Extraction NOT granted by the dialogue choice");
   require(!ownsBowl(s,p,"forged_iron"),"Forged Iron Bowl NOT granted by the dialogue choice");
  }
  // The challenge consumes the frame; the counter is untouched while it runs.
  tick(s,idle(),15);
  require(s.challenge.open && s.meal.counterOpen,"challenge stays open and the counter is untouched while it runs");
  // Confirm at the optimal parameters: success grants both rewards to all 4 players.
  setOptimal(s.challenge);
  press(s,0,15);
  require(!s.challenge.open && !s.pressureChallengePending,"challenge closes and the pending flag clears on success");
  for(int p=0;p<4;p++) {
   require(ownsTechnique(s,p,"pressure_extraction"),"Pressure Extraction granted to every player on success");
   require(ownsBowl(s,p,"forged_iron"),"Forged Iron Bowl granted to every player on success");
  }
 }
 // --- Session integration: dodge closes, the challenge reopens next visit ---
 {
  Session s=choosePerfectPressure();
  require(s.challenge.open,"challenge open after the choice");
  tick(s,idle(),15); // release the anti-mash held flags
  dodge(s,0,15);
  require(!s.challenge.open && s.pressureChallengePending && s.pressureChallengeClosedAtCounter,"dodge closes without granting rewards; pending stays set");
  for(int p=0;p<4;p++) {
   require(!ownsTechnique(s,p,"pressure_extraction") && !ownsBowl(s,p,"forged_iron"),"no rewards after dodging");
  }
  // Still at the counter: it does NOT reopen on the next frame.
  tick(s,idle(),15);
  require(!s.challenge.open,"challenge does not reopen while still at the counter");
  // Leave the counter and return: it reopens.
  s.meal.counterOpen=false; tick(s,idle(),15);
  require(!s.pressureChallengeClosedAtCounter,"leaving the counter re-arms the reopen");
  if(s.genoScene.active) {for(int t=0;t<390;t++)s.step(idle(),15);auto accept=idle();accept[0].interact=true;s.step(accept,15);s.step(idle(),15);}
  require(s.openCounter(),"counter reopens after any pending defeat scene");
  tick(s,idle(),15);
  require(s.challenge.open,"challenge reopens on the next counter visit");
  tick(s,idle(),15); // release the anti-mash held flags set by openChallenge
  // Fail once (duration 20 scores 68), then fix it and succeed.
  // Modal navigation flows through the Session: move the cursor first.
  navZ(s,0,1.f,15);
  require(s.challenge.cursor==1,"Session routes nav input to the challenge (cursor 1)");
  setOptimal(s.challenge);
  s.challenge.duration=20;
  press(s,0,15);
  require(s.challenge.open && s.challenge.notice==2 && s.challenge.lastQuality==68,"failed run keeps the modal open with notice 2");
  require(!ownsTechnique(s,0,"pressure_extraction"),"no reward after a failed run");
  s.challenge.duration=12;
  press(s,0,15);
  require(!s.challenge.open && ownsTechnique(s,0,"pressure_extraction") && ownsBowl(s,0,"forged_iron"),"retry after a failure grants the rewards");
 }
 // --- Phase 4 (MAKE WORCESTER PLAYABLE): the challenge's result is a broth you cook with ---
 {
  // The narrative branches are preserved: all three q7 options still
  // grant Boiler Tare, and the beats are unchanged. The model still
  // never tastes the result; the player now cooks with it instead.
  const auto* rec=questRecord(7);
  require(rec!=nullptr && rec->trigger==QuestTrigger::Counter,"q7 is still a counter quest");
  const auto* branch=questStage(*rec,rec->dialogueHooks.branchStage);
  const int shoyu=static_cast<int>(soyByName("Boiler Tare"));
  require(kQuestOptions[static_cast<std::size_t>(branch->optionsOffset)].reward.soy==shoyu && kQuestOptions[static_cast<std::size_t>(branch->optionsOffset+1)].reward.soy==shoyu && kQuestOptions[static_cast<std::size_t>(branch->optionsOffset+2)].reward.soy==shoyu,"all three q7 options still grant Boiler Tare");
  require(std::string(questStage(*rec,0)->text).find("OPTIMAL RAMEN")!=std::string::npos && std::string(questStage(*rec,2)->text).find("spreadsheet")!=std::string::npos,"the q7 beats are unchanged (the model still never tastes the result)");
  // The heat band is a property of the chosen broth.
  require(cookingHeatBandMin(27)==75 && cookingHeatBandMax(27)==97,"the pressure broth cooks in a wider band (75-97)");
  require(cookingHeatBandMin(22)==80 && cookingHeatBandMax(22)==95,"every other broth keeps 80-95");
  require(cookingHeatBandMin(-1)==80 && cookingHeatBandMax(-1)==95,"no broth chosen means the default band");
  // heatTick reads the band from the chosen broth (parity set so the
  // temperature stays exactly where the test puts it).
  Cooking p; p.chosenBroth=27; p.stage=CookingStage::Heat;
  p.temperature=78; p.heatParity=0; p.heatTick(true);
  require(p.doneness==1 && p.scorch==0,"at 78 the pressure broth is in band (below the normal band)");
  p.temperature=96; p.heatParity=0; p.heatTick(true);
  require(p.doneness==2 && p.scorch==0,"at 96 the pressure broth is in band (above the normal band)");
  p.temperature=98; p.heatParity=0; p.heatTick(true);
  require(p.scorch==1 && p.peakScorch==1,"at 98 the pressure broth still scorches (above 97)");
  Cooking ch; ch.chosenBroth=22; ch.stage=CookingStage::Heat;
  ch.temperature=78; ch.heatParity=0; ch.heatTick(true);
  require(ch.doneness==0 && ch.scorch==0,"at 78 Chintan is below the band");
  ch.temperature=96; ch.heatParity=0; ch.heatTick(true);
  require(ch.scorch==1,"at 96 Chintan scorches (above 95)");
  // The broth is earned, not free: it appears only when owned.
  std::array<PlayerLoadout,12> fresh{startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout()};
  Cooking unowned; unowned.openCooking(fresh,1);
  require(std::find(unowned.brothOptions.begin(),unowned.brothOptions.end(),27)==unowned.brothOptions.end(),"the pressure broth is not offered before the challenge");
  // Challenge success grants it to every player; the choice and a dodge do not.
  Session s=choosePerfectPressure();
  for(int i=0;i<4;i++) require((s.loadouts[static_cast<std::size_t>(i)].ownedIngredients&(1u<<27))==0,"the dialogue choice does not grant the pressure broth");
  tick(s,idle(),15); setOptimal(s.challenge); press(s,0,15);
  require(!s.challenge.open && !s.pressureChallengePending,"challenge succeeds at optimal parameters");
  for(int i=0;i<4;i++) require((s.loadouts[static_cast<std::size_t>(i)].ownedIngredients&(1u<<27))!=0,"challenge success grants the pressure broth to every player");
  Session dodged=choosePerfectPressure();
  tick(dodged,idle(),15); dodge(dodged,0,15);
  for(int i=0;i<4;i++) require((dodged.loadouts[static_cast<std::size_t>(i)].ownedIngredients&(1u<<27))==0,"dodging the challenge grants no pressure broth");
  // Cook with it: the wider band shows, the bowl finishes, the 6th first-bowl XP pays.
  std::array<PlayerLoadout,12> loads{startingLoadout(),startingLoadout(),startingLoadout(),startingLoadout()};
  grantIngredient(loads[0],"pressure_broth");
  Cooking c; c.openCooking(loads,1);
  require(std::find(c.brothOptions.begin(),c.brothOptions.end(),27)!=c.brothOptions.end(),"the pressure broth is offered once owned");
  require(c.brothOptions.size()==2 && c.brothOptions[0]==22 && c.brothOptions[1]==27,"the broth list is the house Chintan lesson plus the pressure broth");
  auto cidle=[&]() { std::array<Input,12> in{}; in[0].connected=true; return in; };
  auto cconfirm=[&]() { auto in=cidle(); in[0].interact=true; return in; };
  auto cdown=[&]() { auto in=cidle(); in[0].z=1.f; return in; };
  auto cpress=[&]() { c.step(cidle(),1); c.step(cconfirm(),1); c.step(cidle(),1); };
  c.step(cidle(),1); // release the open requireRelease
  c.step(cdown(),1); c.step(cidle(),1); // cursor to the pressure broth
  require(c.cursor==1 && c.selectedBroth()==27,"the cursor reaches the pressure broth");
  cpress(); // broth -> noodles
  require(c.stage==CookingStage::Noodles && c.chosenBroth==27,"the pressure broth is chosen");
  cpress(); // noodles -> heat (thin, Standard)
  require(c.stage==CookingStage::Heat,"the pressure bowl reaches heat");
  require(cookingText(c,1).find("Band 75-97")!=std::string::npos,"the heat bar shows the wider band for the pressure broth");
  int guard=0;
  while(c.stage==CookingStage::Heat && guard++<2000) { auto h=cidle(); if(c.temperature<90) h[0].interact=true; c.step(h,1); }
  require(c.stage==CookingStage::Tare,"the pressure bowl finishes heating");
  cpress(); // tare (shoyu, harmonious) -> assembly
  c.step(cdown(),1); c.step(cidle(),1); // none -> nori
  cpress(); // finish
  require(c.stage==CookingStage::Done && c.completedBroth==27,"the pressure bowl finishes");
  require(c.evaluation.overall>=60,"the pressure bowl grades Solid or better");
  // The 6th first-bowl XP: bit 5, mask 32, RTCOOK accepts it.
  require(cookingBrothBit("pressure_broth")==5,"the pressure broth is bit 5 of the first-cooked mask");
  Session g; g.cooking.completedBroth=27; g.cooking.completedWasHouseLesson=false; g.cooking.evaluation.overall=90;
  g.grantCookingRewards(1);
  require(g.levels[0].xp==25 && g.cooking.firstCookedMask==32,"the first pressure bowl pays 25 XP and sets bit 5");
  Cooking m; m.firstCookedMask=32; m.bowlsCooked=1; m.bestScore=90; m.firstBowlDone=true;
  require(validCooking(m),"a mask with bit 5 is valid (6 broths)");
  Cooking m2; require(loadCooking(saveCooking(m),m2) && m2.firstCookedMask==32,"the 6-bit mask roundtrips");
  Cooking bad; bad.firstCookedMask=64; require(!validCooking(bad),"a mask with bit 6 is invalid");
 }
 std::cout<<"pressure_challenge checks="<<checks<<" PASS\n"; return 0;
}
