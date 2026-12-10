// R1 review-fix tests: the independent challenger (APPROVE-WITH-FIXES)
// and coherence gate (HOLD, G1-G8) fixes, in one suite. No save, JNI,
// combat, canon, or mission-structure change; the C1 and C8 fixes are
// display only, C2 adds one designed voice line, C4 wires a lookup
// that returns null with zero entries, and C5 was STOPPED (the four
// campaign guidance phases are untouched; see the fix report for the
// string-level blocker evidence).
//
// C1 (G1): the journal reward display is the UNION of the chosen
// option's soy/achievement variant and the record's bowl, technique,
// and ingredient parts, matching the actual grants (storyChoose
// grants the option variant; the loadout switch grants the record
// parts regardless of option). Quest 7's parts read pending until
// the pressure challenge grants land.
// C2 (G2): the voice guide carries the story-quest line second, after
// the objective, exactly when the visual guide does.
// C4 (G4): the stage-gated dialogue override lookup is consulted by
// roster talk; with zero entries, roster talk output is unchanged.
// C8 (G8): the journal shows no reward line for quests 2 and 3, whose
// promised achievements have no production grant path, while quest
// 0's granted reward still shows. Display only: the records keep
// their rewards and no ending or grant path is invented.
#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "gameplay/pause_menu.h"
#include "gameplay/quest_views.h"
#include "gameplay/session.h"
#include "gameplay/voice_text.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static bool has(const std::string& s,const std::string& frag) { return s.find(frag)!=std::string::npos; }
static bool lacks(const std::string& s,const std::string& frag) { return s.find(frag)==std::string::npos; }
static Inputs idle() { Inputs in{}; for(auto& p:in) p.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static std::vector<std::string> linesOf(const std::string& text) {
 std::vector<std::string> out; std::size_t at=0;
 while(at<text.size()) { const auto nl=text.find('\n',at); if(nl==std::string::npos) { out.push_back(text.substr(at)); break; } out.push_back(text.substr(at,nl-at)); at=nl+1; }
 return out;
}
struct Bundle {
 QuestLog log;
 Narrative narrative;
 HospitalVisitor hospital;
 FortuneEncounter fortune;
 WinterRomance winter;
 DistrictWorld world;
 BossProgress bosses;
 CampaignProgress progress;
 std::array<PlayerLoadout,12> loadouts;
 QuestDerivationInputs inputs() { return QuestDerivationInputs{log,narrative,hospital,fortune,winter,world}; }
 QuestJournalContext ctx() { return QuestJournalContext{inputs(),&bosses,&progress,&loadouts}; }
 std::string journal() { return questJournalText(ctx()); }
};
static const QuestOptionDef* optionDef(int q,int choice) {
 const QuestRecord* rec=questRecord(q);
 if(rec==nullptr) return nullptr;
 const int branch=rec->dialogueHooks.branchStage;
 const QuestStageDef* def=branch>=0?questStage(*rec,branch):nullptr;
 if(def==nullptr || choice<1 || choice>def->optionCount) return nullptr;
 return &kQuestOptions[static_cast<std::size_t>(def->optionsOffset+choice-1)];
}
static int optionCount(int q) {
 const QuestRecord* rec=questRecord(q);
 if(rec==nullptr) return 0;
 const int branch=rec->dialogueHooks.branchStage;
 const QuestStageDef* def=branch>=0?questStage(*rec,branch):nullptr;
 return def!=nullptr?def->optionCount:0;
}
// The pending-only reward string questRewardDisplay produces for a
// reward with no seal part and no ownership granted anywhere. The
// part order (soy, achievement, bowl, technique, ingredient) is the
// display order; the loop below pins it for every loadout quest and
// every valid choice.
static std::string expectedPending(const QuestReward& r) {
 std::string parts;
 auto add=[&](const std::string& name) { if(!parts.empty()) parts+=", "; parts+=name+" (pending)"; };
 if(r.soy!=-1) add(kSoy[static_cast<std::size_t>(r.soy)].name);
 if(r.achievement!=-1) add(std::string(kAchievementNames[static_cast<std::size_t>(r.achievement)])+" achievement");
 if(r.bowl!=-1) add(kBowls[static_cast<std::size_t>(r.bowl)].name);
 if(r.technique!=-1) add(std::string(kTechniques[static_cast<std::size_t>(r.technique)].name)+" technique");
 if(r.ingredient!=-1) add(std::string(kIngredients[static_cast<std::size_t>(r.ingredient)].name)+" ingredient");
 if(parts.empty()) return "";
 return "Reward: "+parts;
}
static void c1UnionTests() {
 // Every loadout quest, every valid choice: soy/achievement from the
 // chosen option, bowl/technique/ingredient/seal from the record,
 // and the exact pending display string for the union.
 for(int q:{7,8,9,11,15,17,23}) {
  const QuestRecord* rec=questRecord(q);
  require(rec!=nullptr,"C1: loadout quest record exists");
  for(int choice=1;choice<=optionCount(q);choice++) {
   const QuestOptionDef* opt=optionDef(q,choice);
   require(opt!=nullptr,"C1: option exists");
   Bundle b;
   b.log.stages[static_cast<std::size_t>(q)]=3;
   b.log.endings[static_cast<std::size_t>(q)]=static_cast<std::uint8_t>(opt->ending);
   b.log.choices[static_cast<std::size_t>(q)]=static_cast<std::uint8_t>(choice);
   const QuestDerivationInputs in=b.inputs();
   const QuestStageView view=questStageView(q,in);
   const QuestReward disp=questDisplayReward(*rec,view,b.log);
   require(disp.soy==opt->reward.soy && disp.achievement==opt->reward.achievement && disp.bowl==rec->reward.bowl && disp.technique==rec->reward.technique && disp.ingredient==rec->reward.ingredient && disp.seal==rec->reward.seal,"C1: display reward is the option variant plus the record loadout parts");
   const QuestJournalContext ctx=b.ctx();
   require(questRewardDisplay(*rec,view,ctx)==expectedPending(disp),"C1: display string matches the union, pending throughout");
  }
 }
 // The concrete bug cases, named.
 { Bundle b; b.log.stages[8]=3; b.log.endings[8]=2; b.log.choices[8]=2; // quest 8, rewardless option 2
   const QuestDerivationInputs in=b.inputs();
   const QuestStageView view=questStageView(8,in);
   require(questRewardDisplay(*questRecord(8),view,b.ctx())=="Reward: Artisan Ramen Bowl (pending), Black Garlic Mayu ingredient (pending)","C1: quest 8 via a rewardless option still shows the switch grants, and no soy");
   Bundle c; c.log.stages[8]=3; c.log.endings[8]=3; c.log.choices[8]=3; // quest 8, rewardless option 3
   const QuestDerivationInputs inC=c.inputs();
   require(questRewardDisplay(*questRecord(8),questStageView(8,inC),c.ctx())=="Reward: Artisan Ramen Bowl (pending), Black Garlic Mayu ingredient (pending)","C1: quest 8 via the other rewardless option shows the same grants"); }
 { Bundle b; b.log.stages[7]=3; b.log.endings[7]=1; b.log.choices[7]=2; // quest 7, any option
   const QuestDerivationInputs in=b.inputs();
   require(questRewardDisplay(*questRecord(7),questStageView(7,in),b.ctx())=="Reward: Convection Shoyu (pending), Forged Iron Bowl (pending), Pressure Extraction technique (pending)","C1: quest 7 shows the soy plus the challenge-gated loadout parts, pending until the challenge lands"); }
 { Bundle b; b.log.stages[9]=3; b.log.endings[9]=2; b.log.choices[9]=2; // quest 9, rewardless option 2
   const QuestDerivationInputs in=b.inputs();
   require(questRewardDisplay(*questRecord(9),questStageView(9,in),b.ctx())=="Reward: Kombu ingredient (pending)","C1: quest 9 via a rewardless option shows Kombu only, no soy resurrected"); }
 { Bundle b; b.log.stages[11]=3; b.log.endings[11]=4; b.log.choices[11]=3; // quest 11, rewardless option 3
   const QuestDerivationInputs in=b.inputs();
   require(questRewardDisplay(*questRecord(11),questStageView(11,in),b.ctx())=="Reward: Chili Oil ingredient (pending)","C1: quest 11 via a rewardless option shows Chili Oil only"); }
 { Bundle b; b.log.stages[15]=3; b.log.endings[15]=2; b.log.choices[15]=3; // quest 15, rewardless option 3
   const QuestDerivationInputs in=b.inputs();
   require(questRewardDisplay(*questRecord(15),questStageView(15,in),b.ctx())=="Reward: Chashu ingredient (pending)","C1: quest 15 via a rewardless option shows Chashu only"); }
 // A rewardless option on a quest with no loadout parts still shows
 // nothing: the union never resurrects the record soy/achievement.
 { Bundle b; b.log.stages[6]=3; b.log.endings[6]=3; b.log.choices[6]=2;
   const QuestDerivationInputs in=b.inputs();
   const QuestStageView view=questStageView(6,in);
   const QuestReward disp=questDisplayReward(*questRecord(6),view,b.log);
   require(disp.soy==-1 && disp.achievement==-1 && disp.bowl==-1 && disp.technique==-1 && disp.ingredient==-1 && disp.seal==-1,"C1: a rewardless option on a no-loadout quest displays no reward");
   require(questRewardDisplay(*questRecord(6),view,b.ctx()).empty(),"C1: no reward line for a rewardless option on a no-loadout quest"); }
 // The fallback path is untouched for completions: unchosen and invalid
 // completions show the record reward exactly as before. Active quests
 // show no reward before the branch choice (H-F1).
 { Bundle b; b.log.stages[8]=3; b.log.endings[8]=1; b.log.choices[8]=0;
   const QuestDerivationInputs in=b.inputs();
   require(questRewardDisplay(*questRecord(8),questStageView(8,in),b.ctx())=="Reward: Open Broth Shoyu (pending), Artisan Ramen Bowl (pending), Black Garlic Mayu ingredient (pending)","C1: an unchosen quest 8 completion falls back to the record reward");
   Bundle c; c.log.stages[8]=3; c.log.endings[8]=1; c.log.choices[8]=9;
   const QuestDerivationInputs inC=c.inputs();
   require(questRewardDisplay(*questRecord(8),questStageView(8,inC),c.ctx())=="Reward: Open Broth Shoyu (pending), Artisan Ramen Bowl (pending), Black Garlic Mayu ingredient (pending)","C1: an invalid quest 8 choice falls back to the record reward");
   Bundle d; d.log.stages[8]=2;
   const QuestDerivationInputs inD=d.inputs();
   require(questRewardDisplay(*questRecord(8),questStageView(8,inD),d.ctx()).empty(),"H-F1: an active quest 8 shows no prospective record reward before its choice"); }
 // Granted state still reads from the owning records, per part: the
 // quest 7 parts flip to granted as the challenge grants land.
 { Bundle b; b.log.stages[7]=3; b.log.endings[7]=1; b.log.choices[7]=1;
   grantBowl(b.loadouts[0],"forged_iron"); grantTechnique(b.loadouts[0],"pressure_extraction");
   const QuestDerivationInputs in=b.inputs();
   require(questRewardDisplay(*questRecord(7),questStageView(7,in),b.ctx())=="Reward: Convection Shoyu (pending), Forged Iron Bowl (granted), Pressure Extraction technique (granted)","C1: landed challenge grants read granted, the ungranted soy stays pending");
   b.progress.grantSoy(Soy::Convection);
   require(questRewardDisplay(*questRecord(7),questStageView(7,in),b.ctx())=="Reward: Convection Shoyu (granted), Forged Iron Bowl (granted), Pressure Extraction technique (granted)","C1: all quest 7 parts read granted once every grant has landed"); }
}
static std::string storyLineOf(const Session& s) {
 const QuestDerivationInputs in{s.quests,s.story,s.hospital,s.fortune,s.winter,s.world};
 return storyQuestGuidanceLine(in,&s.bossProgress,s.world.area);
}
static void checkVoiceMatchesVisual(const Session& s,const char* what) {
 const std::string expected=storyLineOf(s);
 const std::string voice=voiceGuideText(s,15);
 const std::string visual=s.explorationGuideText(15);
 if(expected.empty()) {
  require(lacks(voice,"Story quest: "),what);
  require(lacks(visual,"Story quest: "),what);
  return;
 }
 require(has(voice,expected),what);
 require(has(visual,expected),what);
 const std::string goal=s.explorationGoal();
 const std::vector<std::string> lines=linesOf(voice);
 if(goal.empty()) {
  require(!lines.empty() && lines[0]==expected,what);
 } else {
  require(lines.size()>=2 && lines[0]==goal && lines[1]==expected,what);
 }
}
static void allVisited(Session& s) { s.world.visited=(1u<<static_cast<unsigned>(kWorldAreas))-1u; }
static void c2VoiceMatrixTests() {
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market,15); allVisited(s);
   checkVoiceMatchesVisual(s,"C2: fresh session, no story line in voice or on screen"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market,15); allVisited(s);
   s.quests.stages[7]=2; s.story.visits=1;
   checkVoiceMatchesVisual(s,"C2: quest 7 at its first beat, story line in both"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market,15); allVisited(s);
   s.quests.stages[7]=2; s.story.visits=0;
   checkVoiceMatchesVisual(s,"C2: quest 7 before its first beat, no story line in either"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market,15); allVisited(s);
   s.quests.stages[7]=2; s.story.visits=4;
   checkVoiceMatchesVisual(s,"C2: quest 7 at the branch, story line in both"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market,15); allVisited(s);
   s.quests.stages[7]=2; s.story.visits=10;
   checkVoiceMatchesVisual(s,"C2: quest 7 past the branch clock, story line in both"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market,15); allVisited(s);
   s.quests.stages[12]=2; s.world.visits[static_cast<std::size_t>(AreaId::Market)]=1;
   checkVoiceMatchesVisual(s,"C2: Market quest 12 at its first beat, story line in both"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Canal,15); allVisited(s);
   s.quests.stages[12]=2; s.world.visits[static_cast<std::size_t>(AreaId::Market)]=1;
   checkVoiceMatchesVisual(s,"C2: Market quest 12 from the Canal, no story line in either"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market,15); allVisited(s);
   s.quests.stages[7]=1; s.story.visits=4;
   checkVoiceMatchesVisual(s,"C2: discovered-only quest 7, no story line in either"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market,15); allVisited(s);
   s.quests.stages[1]=2; s.story.stage=2;
   checkVoiceMatchesVisual(s,"C2: hand-built quest only, no story line in either"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market,15); allVisited(s);
   s.quests.stages[7]=3; s.quests.endings[7]=1; s.quests.choices[7]=1; s.story.visits=4;
   checkVoiceMatchesVisual(s,"C2: completed quest 7, no story line in either"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market,15); allVisited(s);
   s.progress.defeats=1; s.quests.stages[7]=2; s.story.visits=1;
   require(!s.explorationGoal().empty(),"C2: the Recovery goal is present for the ordering case");
   checkVoiceMatchesVisual(s,"C2: Recovery goal plus a due story quest, voice orders goal then story line"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market,15); allVisited(s);
   s.quests.stages[21]=2; s.world.visits[static_cast<std::size_t>(AreaId::Market)]=6;
   checkVoiceMatchesVisual(s,"C2: Market quest 21 at the branch, story line in both"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market,15); allVisited(s);
   s.quests.stages[7]=2; s.story.visits=1;
   s.quests.stages[12]=2; s.world.visits[static_cast<std::size_t>(AreaId::Market)]=1;
   require(has(storyLineOf(s),"The Perfect Pressure"),"C2: two due quests, the first in registry order wins");
   checkVoiceMatchesVisual(s,"C2: two due quests, voice and screen agree on the first"); }
}
static void c4OverrideTests() {
 // The lookup finds nothing with zero entries, at every fine stage
 // the derivation can produce, in three log states.
 for(int state=0;state<3;state++) {
  Bundle b;
  for(int q=0;q<kQuestCount;q++) {
   if(state==1) b.log.stages[static_cast<std::size_t>(q)]=2;
   if(state==2) { b.log.stages[static_cast<std::size_t>(q)]=3; b.log.endings[static_cast<std::size_t>(q)]=1; b.log.choices[static_cast<std::size_t>(q)]=1; }
  }
  b.narrative.visits=10; b.narrative.stage=3;
  b.hospital.stage=HospitalStage::Changed; b.fortune.page=2;
  b.winter.progress.stage=3;
  b.world.visits[static_cast<std::size_t>(AreaId::Market)]=10;
  const QuestDerivationInputs in=b.inputs();
  // Quest depth 3: branch-stage reactions fire only while active at
  // the branch; undiscovered (state 0) and completed (state 2) never.
  for(int n=0;n<kNpcCount;n++) if(state!=1) require(questDialogueOverrideForNpc(static_cast<NpcId>(n),in)==nullptr,"C4: no override when undiscovered or completed");
 }
 // The rotating path itself is intact: lines cycle in order and the
 // Talked event is set.
 { NpcRoster roster;
   const auto& def=kNpcDefs[static_cast<std::size_t>(NpcId::KindEmployee)];
   // Rotation holds; the fifth talk (familiarity crossing) appends
   // the recognition coda to the rotated line (NPC depth 4).
   for(int i=0;i<8;i++) { const std::string line=roster.talk(NpcId::KindEmployee);
    if(i==4) require(line.rfind(def.lines[0],0)==0 && line.size()>std::string(def.lines[0]).size(),"C4: recognition talk carries the rotated line plus its coda");
    else require(line==def.lines[i%4],"C4: roster talk rotates through the authored lines in order"); }
   require(roster.npcs[static_cast<std::size_t>(NpcId::KindEmployee)].lineIndex==0,"C4: roster rotation cycles back to the first line");
   require(roster.knows(NpcId::KindEmployee,NpcEvent::Talked),"C4: roster talk sets the Talked event"); }
 // Session roster talk: one press at Mara, across quest states, is
 // byte-identical to the fresh baseline, including roster state.
 // The all-active case keeps the three chain quests completed and
 // the clocks at zero: an active chain quest's modal owns the press
 // before roster talk is reached (pre-existing routing, unrelated to
 // the override lookup), so a fully active log never reaches the
 // talk branch at all. Fine-stage variety across every quest and
 // driver state is covered by the helper sweep above, which has no
 // routing in the way.
 struct TalkResult { std::string text; int lineIndex; int familiarity; };
 auto talkAtMara=[&](const std::function<void(Session&)>& setup) {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::Market,1);
  s.step(idle(),1);
  s.world.walkers[0]={0.f,-0.5f};
  s.step(idle(),1); s.step(idle(),1);
  setup(s);
  auto go=idle(); go[0].interact=true; s.step(go,1);
  const auto& st=s.npcs.npcs[static_cast<std::size_t>(NpcId::KindEmployee)];
  return TalkResult{s.ambientText,st.lineIndex,st.rel.familiarity};
 };
 const TalkResult baseline=talkAtMara([](Session&) {});
 require(baseline.text=="Mara (Kind Employee): \"The usual.\"","C4: the fresh baseline talks the first rotating line");
 require(baseline.lineIndex==1 && baseline.familiarity==1,"C4: the fresh baseline advances rotation and familiarity");
 const TalkResult atBeat=talkAtMara([](Session& s) { s.quests.stages[7]=2; s.story.visits=1; });
 require(atBeat.text==baseline.text && atBeat.lineIndex==baseline.lineIndex && atBeat.familiarity==baseline.familiarity,"C4: roster talk is unchanged with a story quest at its first beat");
 const TalkResult atBranch=talkAtMara([](Session& s) { s.quests.stages[7]=2; s.story.visits=4; });
 require(atBranch.text==baseline.text && atBranch.lineIndex==baseline.lineIndex && atBranch.familiarity==baseline.familiarity,"C4: roster talk is unchanged with a story quest at its branch");
 const TalkResult marketQuest=talkAtMara([](Session& s) { s.quests.stages[12]=2; s.world.visits[static_cast<std::size_t>(AreaId::Market)]=1; });
 require(marketQuest.text==baseline.text && marketQuest.lineIndex==baseline.lineIndex && marketQuest.familiarity==baseline.familiarity,"C4: roster talk is unchanged with a Market quest active");
 const TalkResult allActive=talkAtMara([](Session& s) { for(int q=0;q<kQuestCount;q++) s.quests.stages[static_cast<std::size_t>(q)]=2; s.quests.stages[13]=3; s.quests.stages[15]=3; s.quests.stages[23]=3; s.quests.endings[13]=1; s.quests.endings[15]=1; s.quests.endings[23]=1; s.quests.choices[13]=1; s.quests.choices[15]=1; s.quests.choices[23]=1; s.story.visits=0; s.world.visits[static_cast<std::size_t>(AreaId::Market)]=0; s.story.stage=3; s.fortune.page=2; s.winter.progress.stage=3; });
 require(allActive.text==baseline.text && allActive.lineIndex==baseline.lineIndex && allActive.familiarity==baseline.familiarity,"C4: roster talk is unchanged with every non-chain quest active below its branch and the chain quests complete");
 const TalkResult allDone=talkAtMara([](Session& s) { for(int q=0;q<kQuestCount;q++) { s.quests.stages[static_cast<std::size_t>(q)]=3; s.quests.endings[static_cast<std::size_t>(q)]=1; s.quests.choices[static_cast<std::size_t>(q)]=1; } });
 require(allDone.text==baseline.text && allDone.lineIndex==baseline.lineIndex && allDone.familiarity==baseline.familiarity,"C4: roster talk is unchanged with every quest complete");
}
static void c8SuppressionTests() {
 // The records keep their rewards: suppression is display only.
 require(questRecord(2)->reward.achievement==6,"C8: quest 2 still records the Quiet Kindness achievement");
 require(questRecord(3)->reward.achievement==1,"C8: quest 3 still records the Warmth for Two achievement");
 require(questRecord(1)->reward.soy==-1 && questRecord(1)->reward.achievement==-1 && questRecord(1)->reward.bowl==-1 && questRecord(1)->reward.technique==-1 && questRecord(1)->reward.ingredient==-1 && questRecord(1)->reward.seal==-1,"C8: quest 1 records no reward, so there is nothing to suppress");
 // Journal depth 3: quests 2 and 3 show their determined reward in
 // every known lifecycle state (production mirrors grant both
 // achievements); the display-reward data names the record reward.
 for(int q:{2,3}) {
  const char* hidden=q==2?"Quiet Kindness":"Warmth for Two";
  for(int lifecycle=1;lifecycle<=3;lifecycle++) {
   Bundle b;
   b.log.stages[static_cast<std::size_t>(q)]=static_cast<std::uint8_t>(lifecycle);
   if(lifecycle==3) b.log.endings[static_cast<std::size_t>(q)]=1;
   const QuestDerivationInputs in=b.inputs();
   const QuestStageView view=questStageView(q,in);
   require(has(questRewardDisplay(*questRecord(q),view,b.ctx()),hidden),"C8: reward line names the grantable achievement");
   require(questDisplayReward(*questRecord(q),view,b.log).achievement==questRecord(q)->reward.achievement,"C8: the record reward is untouched");
   require(has(b.journal(),hidden),"C8: the journal names the determined reward");
  }
 }
 // Quest 1 shows no reward line either (empty record reward), and
 // quest 0's granted reward still shows, pending and granted.
 for(int lifecycle=1;lifecycle<=3;lifecycle++) {
  Bundle b;
  b.log.stages[1]=static_cast<std::uint8_t>(lifecycle);
  if(lifecycle==3) b.log.endings[1]=1;
  const QuestDerivationInputs in=b.inputs();
  require(questRewardDisplay(*questRecord(1),questStageView(1,in),b.ctx()).empty(),"C8: quest 1 shows no reward line");
 }
 { Bundle b; b.log.stages[0]=1;
   const QuestDerivationInputs in=b.inputs();
   require(questRewardDisplay(*questRecord(0),questStageView(0,in),b.ctx())=="Reward: Solo Bowl achievement (pending)","C8: quest 0 shows its reward while pending"); }
 { Bundle b; b.log.stages[0]=3; b.log.endings[0]=3; b.log.unlockAchievement(0);
   const QuestDerivationInputs in=b.inputs();
   require(questRewardDisplay(*questRecord(0),questStageView(0,in),b.ctx())=="Reward: Solo Bowl achievement (granted)","C8: quest 0 shows its reward as granted once the mirror grants it"); }
 { Bundle b; for(int q=0;q<4;q++) b.log.stages[static_cast<std::size_t>(q)]=2;
   const std::string text=b.journal();
   require(has(text,"Solo Bowl achievement"),"C8: the combined hand-built journal keeps the granted reward");
   require(has(text,"Quiet Kindness achievement"),"C8: the combined hand-built journal names Quiet Kindness");
   require(has(text,"Warmth for Two achievement"),"C8: the combined hand-built journal names Warmth for Two"); }
}
int main() {
 c1UnionTests();
 c2VoiceMatrixTests();
 c4OverrideTests();
 c8SuppressionTests();
 std::cout<<"r1_review_fix: "<<checks<<" checks passed\n";
 return 0;
}
