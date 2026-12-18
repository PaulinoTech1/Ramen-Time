// The Last Bowl competition (story quest 23): register, cook, judged.
// Transparent criteria, per-judge priorities. The engineer score
// (Technique) is NOT objectively superior: a technique-maximizing bowl
// does not win on its own. The Old Chef's Shoyu granted exactly once.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/story_quests.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
static std::array<ramen::Input,12> inputWith(bool interact,float z=0.f) { std::array<ramen::Input,12> in{}; in[0].connected=true; in[0].interact=interact; in[0].z=z; return in; }
static std::array<ramen::Input,12> idle(unsigned presence=15) { std::array<ramen::Input,12> in{}; for(unsigned i=0;i<4;i++) in[i].connected=(presence&(1u<<i))!=0; return in; }
static std::array<ramen::Input,12> withConfirm(unsigned player=0,unsigned presence=15) { auto in=idle(presence); in[player].interact=true; return in; }
static ramen::Session ready() { ramen::Session s; s.opening=ramen::MarketOpening::afterOrder(); s.arena.setPresence(15); for(auto& p:s.arena.players) p.health=0; s.fortune.campaign=true; s.fortune.page=3; s.beginExploration(15); return s; }
// Resolve every earlier branch with its first option that needs no
// victory, stopping when the wanted quest is pending. Mirrors story_tests.
static void drainUntil(ramen::QuestLog& log,ramen::CampaignProgress& progress,int clock,ramen::StoryTrigger trigger,int want) {
 for(int i=0;i<24;i++) {
  const int quest=ramen::storyPendingQuest(log,clock,trigger);
  if(quest<0) { require(false,"drain ran out of pending branches"); return; }
  if(quest==want) return;
  bool done=false;
  for(int o=0;o<ramen::storyOptionCount(quest);o++) {
   const auto* opt=ramen::storyOption(quest,o);
   if(opt!=nullptr && opt->needsVictory) continue;
   if(ramen::storyChoose(log,progress,quest,o,clock,false)) { done=true; break; }
  }
  require(done,"drain resolves an earlier branch");
 }
 require(false,"drain did not reach the wanted branch");
}
static std::array<const char*,4> beats23() {
 const auto* rec=ramen::questRecord(23);
 return {{ramen::questStage(*rec,0)->text,ramen::questStage(*rec,1)->text,ramen::questStage(*rec,2)->text,ramen::questStage(*rec,3)->text}};
}
static std::array<const char*,5> options23() {
 const auto* rec=ramen::questRecord(23);
 const auto* branch=ramen::questStage(*rec,rec->dialogueHooks.branchStage);
 const auto off=static_cast<std::size_t>(branch->optionsOffset);
 return {{ramen::kQuestOptions[off].text,ramen::kQuestOptions[off+1].text,ramen::kQuestOptions[off+2].text,ramen::kQuestOptions[off+3].text,ramen::kQuestOptions[off+4].text}};
}
static ramen::BowlEvaluation bowl(int texture,int balance,int temperature,int composition,int technique) {
 ramen::BowlEvaluation e; e.texture=texture; e.balance=balance; e.temperature=temperature; e.composition=composition; e.technique=technique; e.overall=(texture+balance+temperature+composition+technique)/5; return e;
}
int main() {
 using namespace ramen;
 require(validCompetition(),"competition weights sum to 100 per judge and Technique is not decisive");
 require(validQuestRecords(),"story quest records still valid with the competition chain");
 // --- Judging: a balanced bowl beats an engineer bowl ---
 {
  const auto balanced=judgeCompetitionBowl(bowl(80,80,80,80,80));
  require(balanced.scores[0]==80 && balanced.scores[1]==80 && balanced.scores[2]==80 && balanced.overall==80 && balanced.remember,"a balanced bowl scores 80 with every judge and earns the highest praise");
  const auto engineer=judgeCompetitionBowl(bowl(50,50,50,50,100));
  require(engineer.scores[0]==55 && engineer.scores[1]==65 && engineer.scores[2]==55 && engineer.overall==58 && !engineer.remember,"an engineer bowl (Technique 100, the rest 50) scores 55/65/55 and does NOT earn the highest praise");
  const auto human=judgeCompetitionBowl(bowl(70,90,70,90,70));
  require(human.scores[0]==82 && human.scores[1]==76 && human.scores[2]==79 && human.overall==79 && human.remember,"a human bowl (Balance and Composition 90) earns the highest praise");
  const auto weak=judgeCompetitionBowl(bowl(40,40,40,40,40));
  require(weak.overall==40 && !weak.remember,"a weak bowl does not earn the highest praise");
  const auto perfect=judgeCompetitionBowl(bowl(100,100,100,100,100));
  require(perfect.overall==100 && perfect.remember,"a perfect bowl earns the highest praise");
  // The chef, who hosts and writes the cards, values the human answer
  // over technique; Okafor is the only judge who weights Technique at 30.
  require(kCompetitionJudges[0].wTechnique==10 && kCompetitionJudges[1].wTechnique==30 && kCompetitionJudges[2].wTechnique==10,"Technique weights are 10/30/10 across the panel");
 }
 // --- Chain state helpers ---
 {
  QuestLog log;
  require(competitionChainStep(log)==0 && !competitionEarnedPraise(log),"chain starts at Announced, no praise");
  competitionSetRegistered(log);
  require(competitionChainStep(log)==1 && !competitionEarnedPraise(log),"registering advances to step 1");
  competitionSetJudged(log,true);
  require(competitionChainStep(log)==2 && competitionEarnedPraise(log),"judging with praise sets step 2 + praise flag");
  competitionSetJudged(log,false);
  require(competitionChainStep(log)==2 && !competitionEarnedPraise(log),"judging without praise sets step 2, no praise flag");
 }
 // --- Modal unit: Register -> Cook -> Judged -> Branch, with deferral ---
 {
  QuestLog log; CompetitionModal m;
  require(!m.open(),"competition modal starts closed");
  m.begin(CompetitionStage::Register);
  require(m.open() && m.stage==CompetitionStage::Register && m.selection==0,"begin opens at Register, selection 0");
  require(has(m.text(beats23(),options23(),false),"last bowl of Worcester") && has(m.text(beats23(),options23(),false),"Register for the competition"),"Register menu shows beat 1 and the register choice");
  auto r=m.step(inputWith(false),1,30,log); require(r==CompetitionOutcome::Open,"release tick after begin");
  r=m.step(inputWith(true),1,30,log); require(r==CompetitionOutcome::Open && m.stage==CompetitionStage::Cook && competitionChainStep(log)==1,"registering advances the chain to step 1 and opens Cook");
  require(has(m.text(beats23(),options23(),false),"competitors arrive") && has(m.text(beats23(),options23(),false),"The elderly chef") && has(m.text(beats23(),options23(),false),"Cook your competition entry"),"Cook menu shows beat 2, the judges and their priorities, and the cook choice");
  r=m.step(inputWith(false),1,30,log);
  r=m.step(inputWith(true),1,30,log); require(r==CompetitionOutcome::CookRequested && m.openCooking && !m.open(),"cooking an entry requests the cooking modal");
  // The Session would open the cooking modal here; simulate the judging.
  m.pending=judgeCompetitionBowl(bowl(80,80,80,80,80)); m.hasPending=true;
  m.begin(CompetitionStage::Judged);
  require(has(m.text(beats23(),options23(),false),"The chef tastes every bowl") && has(m.text(beats23(),options23(),false),"remember") && has(m.text(beats23(),options23(),false),"See the results"),"Judged menu shows beat 3, the judges' scores, and the card word");
  r=m.step(inputWith(false),1,30,log);
  r=m.step(inputWith(true),1,30,log); require(r==CompetitionOutcome::Open && m.stage==CompetitionStage::Branch && competitionChainStep(log)==2 && competitionEarnedPraise(log),"seeing the results sets step 2 + praise flag and opens the Branch");
  require(has(m.text(beats23(),options23(),true),"opens the cards") && has(m.text(beats23(),options23(),true),"Your bowl earns the highest praise"),"Branch menu shows beat 4 and the five options");
  r=m.step(inputWith(false),1,30,log);
  // Move to the highest-praise option (4) and resolve it.
  for(int i=0;i<4;i++) { auto nav=inputWith(false,1.f); r=m.step(nav,1,30,log); r=m.step(inputWith(false),1,30,log); }
  require(m.selection==4,"nav reaches the highest-praise option");
  r=m.step(inputWith(true),1,30,log); require(r==CompetitionOutcome::Resolved && m.option==4,"confirming the highest praise resolves with option 4");
 }
 // --- Modal unit: a weak entry disables the highest praise; re-cook works ---
 {
  QuestLog log; CompetitionModal m;
  competitionSetRegistered(log); m.pending=judgeCompetitionBowl(bowl(50,50,50,50,50)); m.hasPending=true; m.begin(CompetitionStage::Judged);
  require(has(m.text(beats23(),options23(),false),"'close'"),"Judged menu shows the 'close' card for a weak entry");
  require(has(m.text(beats23(),options23(),false),"A 'remember' card (75 overall or better) opens one more ending. Cook another entry to try for it."),"a 'close' card names the score that opens the last ending while re-cooking is still offered");
  auto r=m.step(inputWith(false),1,30,log);
  // Cook another entry instead of seeing the results.
  { auto nav=inputWith(false,1.f); r=m.step(nav,1,30,log); require(m.selection==1,"Judged nav reaches Cook another entry"); }
  r=m.step(inputWith(false),1,30,log);
  r=m.step(inputWith(true),1,30,log); require(r==CompetitionOutcome::CookRequested && m.openCooking && !m.hasPending,"cooking another entry requests the cooking modal and clears the pending judging");
  // The new bowl is strong; see the results, then the highest praise is
  // available but the other outcomes stay available too.
  m.pending=judgeCompetitionBowl(bowl(80,80,80,80,80)); m.hasPending=true; m.begin(CompetitionStage::Judged);
  require(!has(m.text(beats23(),options23(),false),"A 'remember' card"),"a 'remember' card needs no hint");
  r=m.step(inputWith(false),1,30,log);
  r=m.step(inputWith(true),1,30,log); require(r==CompetitionOutcome::Open && m.stage==CompetitionStage::Branch && competitionEarnedPraise(log),"the strong re-cook earns the praise flag");
  // Now the weak-entry branch: enter without praise and confirm the gate.
  CompetitionModal w; QuestLog wlog; competitionSetRegistered(wlog); w.pending=judgeCompetitionBowl(bowl(50,50,50,50,50)); w.hasPending=true; w.begin(CompetitionStage::Judged);
  r=w.step(inputWith(false),1,30,wlog);
  r=w.step(inputWith(true),1,30,wlog); require(r==CompetitionOutcome::Open && w.stage==CompetitionStage::Branch && !competitionEarnedPraise(wlog),"a weak entry reaches the Branch without the praise flag");
  require(has(w.text(beats23(),options23(),false),"did not say 'remember'"),"Branch marks the highest praise unavailable for a weak entry");
  r=w.step(inputWith(false),1,30,wlog);
  require(r==CompetitionOutcome::Open && w.selection==0,"confirming the first option does not resolve (selection starts on it)");
  // Nav up from 0 wraps to 3, skipping the unavailable option 4.
  r=w.step(inputWith(false,-1.f),1,30,wlog); require(r==CompetitionOutcome::Open && w.selection==3,"nav up skips the unavailable highest praise to option 3");
  r=w.step(inputWith(false),1,30,wlog);
  r=w.step(inputWith(true),1,30,wlog); require(r==CompetitionOutcome::Resolved && w.option==3,"confirming the bittersweet retirement resolves with option 3");
 }
 // --- Modal unit: deferral ("Not now") reopens next visit ---
 {
  QuestLog log; CompetitionModal m;
  m.begin(CompetitionStage::Register);
  auto r=m.step(inputWith(false),1,30,log);
  { auto nav=inputWith(false,1.f); r=m.step(nav,1,30,log); require(m.selection==1,"deferral moves to Not now"); }
  r=m.step(inputWith(false),1,30,log);
  r=m.step(inputWith(true),1,30,log); require(r==CompetitionOutcome::Closed && m.deferredAt==30 && competitionChainStep(log)==0,"Not now closes the modal, marks the visit, and leaves the chain at step 0");
 }
 // --- Integration: full chain through storyStep, strong entry, highest praise ---
 {
  QuestLog log; CampaignProgress progress; StoryQuestRuntime runtime;
  storySync(log,30,StoryTrigger::Counter);
  drainUntil(log,progress,30,StoryTrigger::Counter,23);
  require(storyPendingQuest(log,30,StoryTrigger::Counter)==23,"A: the competition chain is pending at visit 30");
  require(has(storyText(log,30,StoryTrigger::Counter,false,0,&runtime.debate,&runtime.restaurant,&runtime.competition),"Register for the competition"),"A: the Register menu renders");
  require(storyStep(runtime,inputWith(false),1,log,progress,30,StoryTrigger::Counter,false),"A: competition modal opens");
  require(storyStep(runtime,inputWith(true),1,log,progress,30,StoryTrigger::Counter,false),"A: registered");
  require(competitionChainStep(log)==1,"A: the chain is at step 1 after registering");
  require(has(storyText(log,30,StoryTrigger::Counter,false,0,&runtime.debate,&runtime.restaurant,&runtime.competition),"The elderly chef"),"A: the Cook menu renders the judges");
  require(storyStep(runtime,inputWith(false),1,log,progress,30,StoryTrigger::Counter,false),"A: Cook release");
  require(!storyStep(runtime,inputWith(true),1,log,progress,30,StoryTrigger::Counter,false),"A: cooking requested, the story modal closes");
  require(runtime.competition.openCooking,"A: the modal asked the Session to open the cooking modal");
  // Simulate the Session judging the bowl.
  runtime.competition.pending=judgeCompetitionBowl(bowl(80,80,80,80,80)); runtime.competition.hasPending=true;
  require(storyStep(runtime,inputWith(false),1,log,progress,30,StoryTrigger::Counter,false),"A: Judged modal opens");
  require(has(storyText(log,30,StoryTrigger::Counter,false,0,&runtime.debate,&runtime.restaurant,&runtime.competition),"remember"),"A: the Judged menu renders the card word");
  require(storyStep(runtime,inputWith(true),1,log,progress,30,StoryTrigger::Counter,false),"A: saw the results");
  require(competitionChainStep(log)==2 && competitionEarnedPraise(log),"A: the chain is at step 2 with the praise flag");
  require(storyStep(runtime,inputWith(false),1,log,progress,30,StoryTrigger::Counter,false),"A: Branch release");
  for(int i=0;i<4;i++) { auto nav=inputWith(false,1.f); require(storyStep(runtime,nav,1,log,progress,30,StoryTrigger::Counter,false),"A: nav to the highest praise"); require(storyStep(runtime,inputWith(false),1,log,progress,30,StoryTrigger::Counter,false),"A: nav release"); }
  require(storyStep(runtime,inputWith(true),1,log,progress,30,StoryTrigger::Counter,false),"A: highest praise chosen");
  require(log.stages[23]==3 && log.endings[23]==1,"A: the highest praise completes Happy");
  require((progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Harmony)))!=0,"A: the highest praise grants The Old Chef's Shoyu");
  require(has(storyText(log,31,StoryTrigger::Counter,false,0,&runtime.debate,&runtime.restaurant,&runtime.competition),"remember"),"A: the result shows on the next visit");
  require(!has(storyText(log,32,StoryTrigger::Counter,false,0,&runtime.debate,&runtime.restaurant,&runtime.competition),"remember"),"A: the result is gone the visit after");
  require(!storyChoose(log,progress,23,4,31,false),"A: a completed competition cannot be chosen again");
 }
 // --- Integration: weak entry, the bittersweet retirement stays possible ---
 {
  QuestLog log; CampaignProgress progress; StoryQuestRuntime runtime;
  storySync(log,30,StoryTrigger::Counter);
  drainUntil(log,progress,30,StoryTrigger::Counter,23);
  require(storyStep(runtime,inputWith(false),1,log,progress,30,StoryTrigger::Counter,false),"B: competition modal opens");
  require(storyStep(runtime,inputWith(true),1,log,progress,30,StoryTrigger::Counter,false),"B: registered");
  require(storyStep(runtime,inputWith(false),1,log,progress,30,StoryTrigger::Counter,false),"B: Cook release");
  require(!storyStep(runtime,inputWith(true),1,log,progress,30,StoryTrigger::Counter,false),"B: cooking requested");
  runtime.competition.pending=judgeCompetitionBowl(bowl(50,50,50,50,50)); runtime.competition.hasPending=true;
  require(storyStep(runtime,inputWith(false),1,log,progress,30,StoryTrigger::Counter,false),"B: Judged modal opens");
  require(storyStep(runtime,inputWith(true),1,log,progress,30,StoryTrigger::Counter,false),"B: saw the results");
  require(competitionChainStep(log)==2 && !competitionEarnedPraise(log),"B: the chain is at step 2 without the praise flag");
  require(storyStep(runtime,inputWith(false),1,log,progress,30,StoryTrigger::Counter,false),"B: Branch release");
  // The highest praise is skipped by nav; move to the bittersweet retirement (option 3).
  for(int i=0;i<3;i++) { auto nav=inputWith(false,1.f); require(storyStep(runtime,nav,1,log,progress,30,StoryTrigger::Counter,false),"B: nav to the retirement"); require(storyStep(runtime,inputWith(false),1,log,progress,30,StoryTrigger::Counter,false),"B: nav release"); }
  require(storyStep(runtime,inputWith(true),1,log,progress,30,StoryTrigger::Counter,false),"B: bittersweet retirement chosen");
  require(log.stages[23]==3 && log.endings[23]==2,"B: the retirement completes Sad");
  require((progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Harmony)))!=0,"B: the retirement still grants The Old Chef's Shoyu");
 }
 // --- Integration: event-gated, not visit-gated ---
 {
  QuestLog log; CampaignProgress progress; StoryQuestRuntime runtime;
  storySync(log,40,StoryTrigger::Counter);
  drainUntil(log,progress,40,StoryTrigger::Counter,23);
  require(storyPendingQuest(log,40,StoryTrigger::Counter)==23,"C: the chain is still pending at visit 40");
  require(competitionChainStep(log)==0,"C: ten visits later, the chain has not advanced on its own");
  require(has(storyText(log,40,StoryTrigger::Counter,false,0,&runtime.debate,&runtime.restaurant,&runtime.competition),"Register for the competition"),"C: at visit 40 the modal is still at Register, not the branch");
  require(!has(storyText(log,40,StoryTrigger::Counter,false,0,&runtime.debate,&runtime.restaurant,&runtime.competition),"Your bowl earns the highest praise"),"C: the branch options are not shown before the chain is played");
 }
 // --- Session integration: the cooking modal judges the entry ---
 {
  Session s=ready();
  require(s.openCounter(),"S: openCounter returns to the Market");
  s.story.visits=30;
  storySync(s.quests,30,StoryTrigger::Counter);
  drainUntil(s.quests,s.progress,30,StoryTrigger::Counter,23);
  require(storyPendingQuest(s.quests,30,StoryTrigger::Counter)==23,"S: the competition chain is pending");
  // Register.
  s.step(inputWith(false),15); s.step(inputWith(true),15);
  require(competitionChainStep(s.quests)==1,"S: registered in the Session");
  // Cook: request the cooking modal.
  s.step(inputWith(false),15); s.step(inputWith(true),15);
  require(s.cooking.open && s.cooking.competitionEntry,"S: the cooking modal opens flagged as the competition entry");
  require(s.cooking.headCook==0,"S: player 0 is the head cook");
  auto pressConfirm=[&]() { s.step(idle(15),15); s.step(withConfirm(0,15),15); s.step(idle(15),15); };
  pressConfirm(); // Broth: Chintan (house lesson)
  require(s.cooking.stage==CookingStage::Noodles,"S: broth picked");
  pressConfirm(); // Noodles: Standard texture
  require(s.cooking.stage==CookingStage::Heat,"S: noodles picked");
  int guard=0;
  while(s.cooking.open && s.cooking.stage==CookingStage::Heat && guard++<2000) {
   auto in=idle(15);
   if(s.cooking.temperature<88) in[0].interact=true;
   s.step(in,15);
  }
  require(s.cooking.stage==CookingStage::Tare && s.cooking.doneness>=100,"S: heat completes into the tare stage");
  pressConfirm(); // Tare: Shoyu
  require(s.cooking.stage==CookingStage::Assembly,"S: tare picked");
  pressConfirm(); // Assembly: finish the bowl
  require(s.storyQuests.competition.hasPending,"S: the bowl's judging is recorded as the pending judging");
  require(s.storyQuests.competition.pending.overall>=75 && s.storyQuests.competition.pending.remember,"S: a careful bowl earns the highest praise");
  pressConfirm(); // Done: close the cooking modal
  require(!s.cooking.open,"S: the cooking modal closes");
  // See the results, then the highest praise.
  s.step(inputWith(false),15); s.step(inputWith(true),15);
  require(competitionChainStep(s.quests)==2 && competitionEarnedPraise(s.quests),"S: judged with the praise flag");
  s.step(inputWith(false),15);
  for(int i=0;i<4;i++) { auto nav=inputWith(false,1.f); s.step(nav,15); s.step(inputWith(false),15); }
  s.step(inputWith(true),15);
  require(s.quests.stages[23]==3 && s.quests.endings[23]==1 && (s.progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Harmony)))!=0,"S: the Session chain resolves to the highest praise and grants Harmony");
 }
 std::cout<<"competition checks="<<checks<<" PASS\n"; return 0;
}
