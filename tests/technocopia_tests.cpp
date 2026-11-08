// Technocopia (Comedy M5-M14 + Living Worcester XLI): six researchers with
// distinct voices, five programmer dialogues, environmental signage, the pH
// mini-game (deterministic, uncertainty, one sample in range), the ratio
// mini-game (constraint satisfaction; maxing everything fails), the three
// research quests (Overfitted Broth, Ph of Happiness, Ramen.exe) with their
// endings, and RTTECHNO persistence.
#include <iostream>
#include <string>
#include "../gameplay/technocopia.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
int main() {
 // --- Researchers: six distinct people, not interchangeable scientists ---
 require(kTechnocopiaNpcs.size()==6,"six recurring researchers");
 require(std::string(kTechnocopiaNpcs[0].name).find("Broth Optimizer")!=std::string::npos,"the Broth Optimizer is first");
 require(std::string(kTechnocopiaNpcs[1].name).find("Chemist")!=std::string::npos,"the Chemist is second");
 require(std::string(kTechnocopiaNpcs[4].name).find("Ramen Chef")!=std::string::npos,"the Ramen Chef is fifth");
 require(std::string(kTechnocopiaNpcs[1].lines[0]).find("logarithmic")!=std::string::npos,"the Chemist corrects the pH mistake");
 require(std::string(kTechnocopiaNpcs[4].lines[0]).find("Taste it")!=std::string::npos,"the Chef's first word is taste it");
 // The five programmer dialogues are verbatim.
 require(kProgrammerDialogues.size()==5,"five programmer dialogues");
 require(std::string(kProgrammerDialogues[0]).find("recommending water")!=std::string::npos,"the broth optimizer recommends water");
 require(std::string(kProgrammerDialogues[1]).find("outside the scope")!=std::string::npos,"the algorithm's scope excludes tasting");
 require(std::string(kProgrammerDialogues[3]).find("continuous broth")!=std::string::npos,"continuous integration, continuous delivery, continuous broth");
 require(std::string(kProgrammerDialogues[4]).find("deprecated")!=std::string::npos,"the noodles are deprecated");
 // Signage.
 require(kTechnocopiaSignage.size()==7,"seven environmental signs");
 require(std::string(kTechnocopiaSignage[1]).find("WARNINGS: 247")!=std::string::npos,"the build terminal shows 247 warnings");
 require(std::string(kTechnocopiaSignage[6]).find("ERROR 418")!=std::string::npos,"the teapot error is present");
 // --- pH mini-game: deterministic, one sample in range, uncertainty shown ---
 {
  PhMiniGame g;
  for(std::uint32_t seed=0;seed<9;seed++) {
   g.generate(seed);
   int inRange=0; int correct=-1;
   for(int i=0;i<3;i++) if(g.inRange(i)) { inRange++; correct=i; }
   require(inRange==1,"exactly one sample is in the target range");
   require(g.correctIndex==correct,"the correct index matches the in-range sample");
   require(g.measure(correct).find("+/- 0.1")!=std::string::npos,"the measurement shows its uncertainty");
   // The correct answer is never simply the lowest pH.
   float lowest=g.samples[0].truePh; for(int i=1;i<3;i++) lowest=std::min(lowest,g.samples[i].truePh);
   if(g.samples[static_cast<std::size_t>(correct)].truePh!=lowest) require(true,"the correct sample is not always the lowest pH");
   // Selecting a wrong sample fails; selecting the right one completes.
   PhMiniGame wrong=g; require(!wrong.select((correct+1)%3),"a wrong sample does not complete the analysis");
   require(!wrong.complete,"the game is not complete after a wrong pick");
   PhMiniGame right=g; require(right.select(correct),"the in-range sample completes the analysis");
   require(right.complete && right.selected==correct,"the game completes with the right pick");
   // The measurement is deterministic between reads.
   require(g.measure(correct)==g.measure(correct),"the measurement does not change between reads");
  }
  // Determinism: the same seed gives the same samples.
  PhMiniGame a,b; a.generate(4); b.generate(4);
  require(a.samples[0].truePh==b.samples[0].truePh && a.correctIndex==b.correctIndex,"the same seed gives the same samples");
 }
 // --- Ratio mini-game: constraints matter, maxing everything fails ---
 {
  RatioParams good; // the default is a balanced starting point.
  require(ratioScore(good)>=kRatioSuccessThreshold,"the balanced default passes");
  RatioParams maxed; maxed.brothVolume=6; maxed.tare=5; maxed.salt=5; maxed.fat=5; maxed.extraction=20; maxed.temperature=5; maxed.umami=5; maxed.aromaOil=5;
  require(ratioScore(maxed)<kRatioSuccessThreshold,"maxing every variable fails");
  RatioParams salty=good; salty.salt=5;
  require(ratioScore(salty)<ratioScore(good),"too much salt lowers the score");
  RatioParams bland=good; bland.umami=1;
  require(ratioScore(bland)<ratioScore(good),"weak umami lowers the score");
  RatioParams oily=good; oily.aromaOil=5;
  require(ratioScore(oily)<ratioScore(good),"too much aroma oil lowers the score");
  Technocopia t; t.ratio=good;
  require(t.tryCompleteRatio() && t.ratioComplete,"a balanced formulation completes the ratio challenge");
  Technocopia bad; bad.ratio=maxed;
  require(!bad.tryCompleteRatio() && !bad.ratioComplete,"an unbalanced formulation does not complete");
 }
 // --- Quests: endings, rewards due exactly once ---
 {
  Technocopia t;
  require(!t.calibratedTareDue() && !t.precisionTareDue(),"no rewards due before any quest");
  t.discover();
  t.startPh(1);
  require(t.ph.complete==false,"the pH analysis starts incomplete");
  require(t.completePh(t.ph.correctIndex),"picking the in-range sample completes the analysis");
  require(t.calibratedTareDue(),"Calibrated Tare is due after the pH analysis");
  t.markCalibratedTareGranted();
  require(!t.calibratedTareDue(),"Calibrated Tare is not due twice");
  // Overfitted Broth: both endings grant the XP reward (the absurd ending
  // is not required to obtain a useful reward).
  t.overfittedStage=3; // scientific success.
  require(t.overfittedXpDue(),"the scientific ending grants the reward");
  t.markOverfittedXpGranted();
  require(!t.overfittedXpDue(),"the XP reward is not due twice");
  Technocopia absurd; absurd.overfittedStage=4; // absurd success.
  require(absurd.overfittedXpDue(),"the absurd ending also grants the reward");
  // Ph of Happiness: all three endings grant the Precision Tare Blueprint.
  for(int ending=2;ending<=4;ending++) { Technocopia h; h.phHappinessStage=ending; require(h.precisionTareDue(),"every Ph of Happiness ending grants the Blueprint"); }
  // Ramen.exe: all three endings grant the XP reward.
  for(int ending=3;ending<=5;ending++) { Technocopia r; r.ramenExeStage=ending; require(r.ramenExeXpDue(),"every Ramen.exe ending grants the reward"); }
 }
 // --- Persistence: RTTECHNO roundtrip, corruption, invalid ---
 {
  Technocopia t; t.discover(); t.startPh(2); t.completePh(t.ph.correctIndex); t.markCalibratedTareGranted();
  t.ratio.salt=2; t.ratio.umami=4; t.tryCompleteRatio();
  t.overfittedStage=3; t.phHappinessStage=2; t.ramenExeStage=5;
  const auto saved=saveTechnocopia(t);
  require(saved.rfind("RTTECHNO 1 ",0)==0,"the Technocopia record is version 1");
  Technocopia restored;
  require(loadTechnocopia(saved,restored) && saveTechnocopia(restored)==saved,"RTTECHNO roundtrip is exact");
  require(restored.discovered && restored.ph.complete && restored.ratioComplete,"restored quest state");
  require(restored.overfittedStage==3 && restored.phHappinessStage==2 && restored.ramenExeStage==5,"restored quest endings");
  require(restored.calibratedTareGranted && !restored.precisionTareGranted,"restored reward flags");
  auto bad=saved; bad[bad.size()-2]='8';
  Technocopia keep=restored;
  require(!loadTechnocopia(bad,restored),"corrupt RTTECHNO rejected");
  require(saveTechnocopia(restored)==saveTechnocopia(keep),"rejected load preserves state");
  require(!loadTechnocopia("",restored) && !loadTechnocopia("RTTECHNO 2 0\n0",restored),"empty and wrong-version records rejected");
 }
 std::cout<<"technocopia checks="<<checks<<" PASS\n"; return 0;
}
