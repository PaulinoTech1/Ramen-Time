// R1 M3 Change 1 journal re-point tests: questJournalText reads the
// record table plus questStageView, with the where line from the one
// resolver. Format preservation is checked against the re-baselined
// M0 shapes (titles, markers, footer, hiding); the old hint prose
// must appear nowhere; gating flows through the journal from the
// context; quests 1..3 appear through the mirrors end to end; the
// next-quest gating rule, the reward display helpers, and the C2
// no-leak sweep are covered here. Change 2 added stage text, the
// completed divider, and reward lines to the same output; the
// byte-exact shapes live in the M0 pins and r1_journal_stage, and
// this suite asserts the Change 1 properties against Change 2
// output (component checks, not full-output literals).
#include <iostream>
#include <string>
#include "gameplay/pause_menu.h"
#include "gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& s,const std::string& frag) { return s.find(frag)!=std::string::npos; }
static bool lacks(const std::string& s,const std::string& frag) { return s.find(frag)==std::string::npos; }
struct Bundle {
 QuestLog log; Narrative narrative; HospitalVisitor hospital; FortuneEncounter fortune; WinterRomance winter; DistrictWorld world;
 BossProgress bosses; CampaignProgress progress; std::array<PlayerLoadout,12> loadouts{};
};
static QuestJournalContext contextOf(const Bundle& b) {
 const QuestDerivationInputs in{b.log,b.narrative,b.hospital,b.fortune,b.winter,b.world};
 return QuestJournalContext{in,&b.bosses,&b.progress,&b.loadouts};
}
static void setStage(QuestLog& log,int q,int stage,int choice=0,int ending=0) {
 const auto i=static_cast<std::size_t>(q);
 log.stages[i]=static_cast<std::uint8_t>(stage); log.choices[i]=static_cast<std::uint8_t>(choice); log.endings[i]=static_cast<std::uint8_t>(ending);
}
static bool namesAnyBoss(const std::string& s) {
 for(const auto& def:kBossDefs) {
  if(def.displayName!=nullptr && has(s,def.displayName)) return true;
  const char* shortName=bossShortNameCStr(def.id);
  if(shortName!=nullptr && *shortName!=0 && has(s,shortName)) return true;
 }
 return false;
}
// Old QuestDef.hint strings, captured as literals before the
// R1 M5 step 5 deletion (verified against the registry field).
static const char* kOldHints[24]={
 "Kuru Kuru counter - the young man who orders two bowls to go, over repeated visits.",
 "Kuru Kuru counter - the customer checking the specials board for the right ramen.",
 "Worcester Public Market entrance - the woman reading ramen divination.",
 "Worcester Public Market - Mira and Eli, across visits through the seasons.",
 "Kuru Kuru counter - the mathematician predicting rain, from the fourth visit.",
 "Kuru Kuru counter - the student with forty noodle categories, from the seventh visit.",
 "Kuru Kuru counter - the university teams arguing the four-ajitama rule, from the fourth visit.",
 "Kuru Kuru counter - the engineers with the pressure cooker and the optimal-ramen spreadsheet.",
 "Kuru Kuru counter - the restaurant owner whose broth recipe leaked, from the tenth visit.",
 "Kuru Kuru counter - the medical-school researcher studying ramen ingredients, from the tenth visit.",
 "Kuru Kuru counter - the practitioner who listens instead of ordering, from the thirteenth visit.",
 "Kuru Kuru counter - the activists with the flowchart to liberate a restaurant, from the thirteenth visit.",
 "Worcester Public Market - the cat in the alleyway.",
 "Worcester Public Market, late at night - the shop that opens at 2:13 AM.",
 "Kuru Kuru counter - the older customer who orders the same bowl every week, from the sixteenth visit.",
 "Kuru Kuru counter - the struggling restaurant owner doing the math on a napkin.",
 "Kuru Kuru counter - the customer with the impossible order.",
 "Kuru Kuru counter - the delivery riders out in the storm, from the twentieth visit.",
 "Kuru Kuru counter - the music student composing for a broth orchestra, from the twenty-third visit.",
 "Kuru Kuru counter - the four friends, one chair now empty, from the twenty-third visit.",
 "Kuru Kuru counter - the chef whose recipe is gone.",
 "Worcester Public Market - the protesters staging the chicken sit-in.",
 "Kuru Kuru counter - the employee holding a bowl for a customer who never arrived, from the twenty-seventh visit.",
 "Kuru Kuru counter - the elderly chef and the last bowl of Worcester.",
};
int main() {
 require(validQuestRecords(),"record table valid");
 // --- Format preservation: the re-pointed journal keeps the title,
 // marker, hint-line, and footer shapes. ---
 require(questJournalText(QuestLog{})=="QUEST JOURNAL\nNo quests discovered yet.\n","format: empty log unchanged");
 { QuestLog l; setStage(l,0,1);
   const auto text=questJournalText(l);
   require(has(text," [?] Solo Bowl (discovered)\n"),"format: one discovered quest keeps its title line");
   require(has(text,"    -> Kuru Kuru counter, in the Market\n"),"format: one discovered quest keeps the resolver where line");
   require(has(text,"Complete: 0/1 known, of 24 quests.\n"),"format: one discovered quest keeps its footer"); }
 // --- No old hint prose anywhere: the journal no longer reads
 // the old hint field (deleted in R1 M5 step 5). Every old hint
 // string, captured below as literals from the deleted field, must
 // be absent from the all-complete output. ---
 { QuestLog l; for(int q=0;q<kQuestCount;q++) setStage(l,q,3,1,1);
   const auto text=questJournalText(l);
   for(const char* hint:kOldHints) require(lacks(text,hint),"hint: no old hint prose in the re-pointed journal");
   require(has(text,"Complete: 24/24 known, of 24 quests."),"hint: footer unchanged in the all-complete journal"); }
 // --- Titles come from the records: every record title appears when
 // its quest is known, and the registry title equals the record
 // title (the M1 cross-check proves the equality; this proves the
 // journal prints the record side). ---
 for(int q=0;q<kQuestCount;q++) {
  QuestLog l; setStage(l,q,2);
  const auto text=questJournalText(l);
  require(has(text,questRecord(q)->title),"records: journal prints the record title");
  require(lacks(text,"(complete)") && has(text,"(active)"),"records: active marker for an active quest");
 }
 // --- The QuestLog-only overload delegates to the context journal
 // with default drivers, all areas visited, and no boss discovered.
 { QuestLog l; setStage(l,0,2); setStage(l,3,1); setStage(l,7,3,1,1);
   Bundle b; b.log=l; b.world.visited=(1u<<kWorldAreas)-1u;
   require(questJournalText(contextOf(b))==questJournalText(l),"overload: context journal with default state equals the log-only journal"); }
 // --- Gating flows through the journal: with only the Market
 // visited, the Canal venue quest shows "???"; with all areas
 // visited it shows the venue. ---
 { Bundle b; setStage(b.log,3,2); setStage(b.log,0,2); b.world.visited=1u; // Market only
   const auto text=questJournalText(contextOf(b));
   require(has(text,"Two Bowls in Winter (active)"),"gating: unvisited Canal venue quest listed in the journal");
   require(has(text,"    -> ???\n"),"gating: unvisited Canal venue suppressed to ??? in the journal");
   require(lacks(text,"Copper Spoon"),"gating: unvisited Canal venue name hidden in the journal");
   require(has(text,"Kuru Kuru counter, in the Market"),"gating: visited Market venue shown in the same journal"); }
 { Bundle b; setStage(b.log,3,2); b.world.visited=(1u<<kWorldAreas)-1u;
   require(has(questJournalText(contextOf(b)),"Copper Spoon Ramen table, in the Canal District"),"gating: visited Canal venue shown"); }
 // --- Quests 1..3 visibility through the mirrors, end to end: the
 // D1 fix observed through the context journal with live Session
 // state, not just the log-only overload. ---
 { Session s; s.story.emit(StoryEvent::CounterVisit); s.fortune=FortuneEncounter::mainStory(); s.fortune.page=1; s.winter.progress.visits=1;
   const QuestDerivationInputs before{s.quests,s.story,s.hospital,s.fortune,s.winter,s.world};
   const QuestJournalContext ctxBefore{before,&s.bossProgress,&s.progress,&s.loadouts};
   require(lacks(questJournalText(ctxBefore),"The Right Ramen"),"mirrors: quest 1 hidden before the mirror runs, context journal");
   s.syncHandBuiltQuestMirrors();
   const QuestDerivationInputs after{s.quests,s.story,s.hospital,s.fortune,s.winter,s.world};
   const QuestJournalContext ctxAfter{after,&s.bossProgress,&s.progress,&s.loadouts};
   const auto text=questJournalText(ctxAfter);
   require(has(text,"The Right Ramen (discovered)"),"mirrors: mirrored quest 1 listed in the context journal");
   require(has(text,"The Soft Soul (discovered)"),"mirrors: mirrored quest 2 listed in the context journal");
   require(has(text,"Two Bowls in Winter (discovered)"),"mirrors: mirrored quest 3 listed in the context journal"); }
 // --- Target selection: a stage target overrides the default; a None
 // stage target falls back to the default. ---
 { const QuestRecord* rec=questRecord(4);
   QuestStageView view{4,2,0,rec,questStage(*rec,0),false,false};
   require(questViewTarget(*rec,view).key==rec->defaultTarget.key && questViewTarget(*rec,view).kind==TargetKind::Npc,"target: None stage target falls back to the default");
   const QuestStageDef overrideStage{"X","", "",QuestTarget{TargetKind::Place,0,static_cast<int>(AreaId::Canal),0,nullptr},"",StageAdvance::Visit,0,0,0};
   QuestStageView view2{4,2,0,rec,&overrideStage,false,false};
   const auto t=questViewTarget(*rec,view2);
   require(t.kind==TargetKind::Place && t.ref==static_cast<int>(AreaId::Canal),"target: stage target overrides the default"); }
 // --- Trigger areas follow the record trigger. ---
 require(questTriggerArea(*questRecord(0))==AreaId::Market,"trigger area: Counter trigger resolves at the Market");
 require(questTriggerArea(*questRecord(12))==AreaId::Market,"trigger area: Market trigger resolves at the Market");
 require(questTriggerArea(*questRecord(3))==AreaId::Count,"trigger area: World trigger carries no trigger area");
 { QuestRecord synthetic=*questRecord(4); synthetic.trigger=QuestTrigger::Defeat;
   require(questTriggerArea(synthetic)==AreaId::Count,"trigger area: Defeat trigger carries no trigger area"); }
 // --- Next-quest gating, via synthetic records (all shipped
 // nextQuest values are -1, so the rule is tested on copies). ---
 { const QuestRecord* rec=questRecord(4);
   require(gatedNextQuestTitle(*rec,4,3).empty(),"next: shipped records gate to nothing");
   QuestRecord chained=*rec; chained.nextQuest=5;
   require(gatedNextQuestTitle(chained,4,3)=="The Last Noodle","next: completed quest shows the next title");
   require(gatedNextQuestTitle(chained,4,2).empty(),"next: active quest hides the next title");
   require(gatedNextQuestTitle(chained,4,1).empty(),"next: discovered quest hides the next title");
   require(gatedNextQuestTitle(chained,4,0).empty(),"next: undiscovered quest hides the next title");
   QuestRecord self=*rec; self.nextQuest=4;
   require(gatedNextQuestTitle(self,4,3).empty(),"next: self link gates to nothing");
   QuestRecord bad=*rec; bad.nextQuest=99;
   require(gatedNextQuestTitle(bad,4,3).empty(),"next: out-of-range link gates to nothing");
   QuestRecord neg=*rec; neg.nextQuest=-1;
   require(gatedNextQuestTitle(neg,4,3).empty(),"next: terminal quest gates to nothing"); }
 // --- Ending names follow the quests.h code comment. ---
 require(std::string(questEndingName(0)).empty() && std::string(questEndingName(1))=="Happy" && std::string(questEndingName(2))=="Sad" && std::string(questEndingName(3))=="Ambiguous" && std::string(questEndingName(4))=="Crazy" && std::string(questEndingName(5))=="Romantic" && std::string(questEndingName(6)).empty() && std::string(questEndingName(-1)).empty(),"endings: names for codes 0..6");
 // --- Display reward: the chosen option replaces the record reward
 // for completed story quests; anything else uses the record. ---
 { Bundle b; setStage(b.log,4,3,1,3); // option 1 grants the Base Rate achievement
   const QuestDerivationInputs in{b.log,b.narrative,b.hospital,b.fortune,b.winter,b.world};
   const auto view=questStageView(4,in);
   const auto reward=questDisplayReward(*questRecord(4),view,b.log);
   require(reward.achievement==2 && reward.soy==-1,"reward: chosen option reward replaces the record reward"); }
 { Bundle b; setStage(b.log,4,3,2,4); // option 2 grants nothing
   const QuestDerivationInputs in{b.log,b.narrative,b.hospital,b.fortune,b.winter,b.world};
   const auto view=questStageView(4,in);
   const auto reward=questDisplayReward(*questRecord(4),view,b.log);
   require(reward.soy==-1 && reward.achievement==-1 && reward.bowl==-1 && reward.technique==-1 && reward.ingredient==-1 && reward.seal==-1,"reward: a rewardless chosen option displays no reward"); }
 { Bundle b; setStage(b.log,4,2); // active: prospective record reward
   const QuestDerivationInputs in{b.log,b.narrative,b.hospital,b.fortune,b.winter,b.world};
   const auto view=questStageView(4,in);
   require(questDisplayReward(*questRecord(4),view,b.log).achievement==questRecord(4)->reward.achievement,"reward: active quest displays the record reward"); }
 { Bundle b; setStage(b.log,4,3,0,1); // completed with no valid choice: record reward
   const QuestDerivationInputs in{b.log,b.narrative,b.hospital,b.fortune,b.winter,b.world};
   const auto view=questStageView(4,in);
   require(questDisplayReward(*questRecord(4),view,b.log).achievement==2,"reward: invalid choice falls back to the record reward"); }
 { Bundle b; setStage(b.log,0,3,0,3); // hand-built: record reward, no options
   const QuestDerivationInputs in{b.log,b.narrative,b.hospital,b.fortune,b.winter,b.world};
   const auto view=questStageView(0,in);
   require(questDisplayReward(*questRecord(0),view,b.log).achievement==0,"reward: hand-built completed quest displays the record reward"); }
 // --- Granted state reads the owning records, per part. ---
 { Bundle b; b.log.unlockAchievement(0); b.progress.grantSoy(Soy::Dialectic); grantBowl(b.loadouts[3],"forged_iron"); grantTechnique(b.loadouts[11],"mise_en_place"); grantIngredient(b.loadouts[0],"nori"); b.bosses.bosses[0].defeated=true;
   const QuestReward all{static_cast<int>(Soy::Dialectic),0,bowlIndex("forged_iron"),techniqueIndex("mise_en_place"),ingredientIndex("nori"),0};
   const auto g=questRewardGrantState(all,contextOf(b));
   require(g.soy && g.achievement && g.bowl && g.technique && g.ingredient && g.seal,"granted: every part reads granted from its owning record"); }
 { Bundle b; // nothing granted anywhere
   const QuestReward all{static_cast<int>(Soy::Dialectic),0,bowlIndex("forged_iron"),techniqueIndex("mise_en_place"),ingredientIndex("nori"),0};
   const auto g=questRewardGrantState(all,contextOf(b));
   require(!g.soy && !g.achievement && !g.bowl && !g.technique && !g.ingredient && !g.seal,"granted: nothing reads granted from empty records"); }
 { Bundle b; // unknown ownership (null progress/loadouts/bosses) reads pending, except achievements, which the log itself owns
   b.log.unlockAchievement(0);
   const QuestDerivationInputs in{b.log,b.narrative,b.hospital,b.fortune,b.winter,b.world};
   const QuestJournalContext ctx{in,nullptr,nullptr,nullptr};
   const QuestReward all{static_cast<int>(Soy::Dialectic),0,bowlIndex("forged_iron"),techniqueIndex("mise_en_place"),ingredientIndex("nori"),0};
   const auto g=questRewardGrantState(all,ctx);
   require(!g.soy && g.achievement && !g.bowl && !g.technique && !g.ingredient && !g.seal,"granted: unknown ownership fails closed to pending"); }
 // --- Reward display strings, exact, including the seal C2 rule. ---
 { Bundle b; setStage(b.log,6,2);
   const auto text=questRewardDisplay(*questRecord(6),questStageView(6,QuestDerivationInputs{b.log,b.narrative,b.hospital,b.fortune,b.winter,b.world}),contextOf(b));
   require(text=="Reward: Dialectic Shoyu (pending)","reward display: prospective soy, pending"); }
 { Bundle b; setStage(b.log,6,3,1,1); b.progress.grantSoy(Soy::Dialectic);
   const auto text=questRewardDisplay(*questRecord(6),questStageView(6,QuestDerivationInputs{b.log,b.narrative,b.hospital,b.fortune,b.winter,b.world}),contextOf(b));
   require(text=="Reward: Dialectic Shoyu (granted)","reward display: chosen option soy, granted"); }
 { Bundle b; setStage(b.log,0,3,0,3); b.log.unlockAchievement(0);
   const auto text=questRewardDisplay(*questRecord(0),questStageView(0,QuestDerivationInputs{b.log,b.narrative,b.hospital,b.fortune,b.winter,b.world}),contextOf(b));
   require(text=="Reward: Solo Bowl achievement (granted)","reward display: hand-built achievement, granted"); }
 { Bundle b; setStage(b.log,10,3,1,1); // The Listening Bowl: no record reward, rewardless option
   const auto text=questRewardDisplay(*questRecord(10),questStageView(10,QuestDerivationInputs{b.log,b.narrative,b.hospital,b.fortune,b.winter,b.world}),contextOf(b));
   require(text.empty(),"reward display: rewardless quest displays nothing"); }
 { // A synthetic seal reward never names an undiscovered boss.
   Bundle b; b.bosses.bosses[0].defeated=false;
   QuestRecord synthetic=*questRecord(0); synthetic.reward=QuestReward{-1,-1,-1,-1,-1,0};
   const QuestDerivationInputs in{b.log,b.narrative,b.hospital,b.fortune,b.winter,b.world};
   const QuestStageView view{0,3,3,&synthetic,questStage(synthetic,3),false,true};
   require(questRewardDisplay(synthetic,view,contextOf(b))=="Reward: A seal (undiscovered boss) (pending)","reward display: seal hides an undiscovered boss name");
   b.bosses.bosses[0].discovered=true; b.bosses.bosses[0].defeated=true;
   require(questRewardDisplay(synthetic,view,contextOf(b))=="Reward: The Kettle Warden seal (granted)","reward display: seal names a discovered, defeated boss"); }
 // --- C2 no-leak sweep: no journal output for any shipped record
 // names a boss, at any lifecycle, under any boss/visit state,
 // because no shipped record targets a boss. ---
 for(int q=0;q<kQuestCount;q++) for(int stage=1;stage<=3;stage++) {
  Bundle b; setStage(b.log,q,stage,1,1);
  b.world.visited=(1u<<kWorldAreas)-1u;
  require(!namesAnyBoss(questJournalText(contextOf(b))),"C2 sweep: journal output names no boss, all visited, none discovered");
  for(auto& r:b.bosses.bosses) r.discovered=true;
  require(!namesAnyBoss(questJournalText(contextOf(b))),"C2 sweep: journal output names no boss, all discovered");
  b.world.visited=0u;
  require(!namesAnyBoss(questJournalText(contextOf(b))),"C2 sweep: journal output names no boss, nothing visited");
 }
 // --- Where-line composition: gate clauses and suppression. ---
 { ResolvedTarget r; r.resolved=true; r.name="A seal holder"; r.place="at the pressure house, in the Canal District"; r.gateSide=1;
   require(questJournalWhereLine(r)=="A seal holder, at the pressure house, in the Canal District (guards the east gate)","where line: gate clause composes");
   ResolvedTarget sup; sup.resolved=true; sup.name="???"; sup.place="???";
   require(questJournalWhereLine(sup)=="???","where line: fully suppressed shows one ???");
   ResolvedTarget un; un.resolved=false;
   require(questJournalWhereLine(un).empty(),"where line: unresolved produces no line"); }
 std::cout<<"r1_journal_repoint: "<<checks<<" checks passed\n";
 return 0;
}
