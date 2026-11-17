// Pause menu (Cinematic Combat and Visual Overhaul, M11, Section 29).
// Functional entries only: every entry works, or it is omitted. The
// World Map entry is OMITTED here (the map is M12-M14, not built yet;
// M12 adds it). Return to Main Menu finishes the activity (back to the
// app's main menu / launcher). The menu itself is a Java HUD overlay
// (the simulation is frozen while paused); this header carries the entry
// list and the two text panels (Character, Quest Journal) that read the
// Session's data.
#pragma once
#include <array>
#include <string>
#include "bowls.h"
#include "levels.h"
#include "loadouts.h"
#include "mastery.h"
#include "progression.h"
#include "quest_targets.h"
#include "quest_views.h"
#include "quests.h"
#include "techniques.h"
namespace ramen {
inline constexpr std::array<const char*,8> kPauseMenuEntries{{
 "Resume","Character","Bowl Builder","Quest Journal","World Map","Settings","Controller Options","Return to Main Menu"}};
inline constexpr int kPauseMenuEntryCount=8;
// A read-only character sheet for all twelve players: level, XP, unspent
// points, the seven attributes, the equipped bowl, the equipped
// techniques with their mastery tiers. The soy is a per-run choice (set
// at the counter), not a loadout, so it is not shown here.
inline std::string characterText(const std::array<CharacterLevel,12>& levels,const std::array<PlayerLoadout,12>& loadouts,const std::array<TechniqueMastery,12>& mastery,bool buildsKnown=true) {
 static constexpr const char* names[12]={"June","Theo","Wren","Sol","Noor","Pax","Ember","Nori","Ciel","Lou","Inez","Reed"};
 static constexpr const char* attrs[7]={"Vitality","Strength","Agility","Technique","Endurance","Precision","Culinary"};
 std::string out="CHARACTER\n";
 for(int p=0;p<12;p++) {
  const auto& lv=levels[static_cast<std::size_t>(p)];
  const auto& lo=loadouts[static_cast<std::size_t>(p)];
  out+=std::string("P") + std::to_string(p+1) + " " + names[p] + " | Lv " + std::to_string(lv.level) + " | XP " + std::to_string(lv.xp);
  if(!buildsKnown) { out+="\n"; continue; }
  out+=" | Points " + std::to_string(attributePoints(lv)) + "\n";
  out+="  Attributes:";
  for(int a=0;a<kAttributeCount;a++) out+=std::string(" ") + attrs[a] + " " + std::to_string(lv.attributes[static_cast<std::size_t>(a)]);
  out+="\n";
  const auto* bowl=lo.bowl>=0 && lo.bowl<static_cast<int>(kBowls.size())?&kBowls[static_cast<std::size_t>(lo.bowl)]:nullptr;
  int ownedIng=0; for(int bit=0;bit<32;bit++) if((lo.ownedIngredients&(1u<<bit))!=0) ownedIng++;
  out+=std::string("  Bowl: ") + (bowl?bowl->name:"(none)") + " | Ingredients: " + std::to_string(ownedIng) + " owned\n";
  out+="  Techniques:";
  bool any=false;
  for(int t=0;t<5;t++) {
   const int tech=lo.techniques[static_cast<std::size_t>(t)];
   if(tech<0 || tech>=static_cast<int>(kTechniques.size())) continue;
   any=true;
   out+=std::string(" ") + kTechniques[static_cast<std::size_t>(tech)].name + " (" + masteryName(masteryTier(mastery[static_cast<std::size_t>(p)].xp[static_cast<std::size_t>(tech)])) + ")";
  }
  if(!any) out+=" (none equipped)";
  out+="\n";
 }
 return out;
}
// The quest journal (R1 step M3): reads the quest record table plus
// the single stage view accessor, never the old registry hint prose.
// Title, description, categories, and length come from the record;
// lifecycle and ending come from QuestLog; fine stage and current
// stage come from questStageView; the where line comes from the
// target resolver; reward display reads granted state from the owning
// records (achievements from QuestLog, soy from CampaignProgress,
// bowls/techniques/ingredients from the loadouts, seals from
// BossProgress); the next quest title shows only once the quest
// completes. The old QuestDef.hint field is gone (deleted in R1 M5
// step 5); the journal reads the resolver where line, never the
// old hint prose.
//
inline const char* questEndingName(int ending) {
 // Ending codes (quests.h): 0 none, 1 Happy, 2 Sad, 3 Ambiguous,
 // 4 Crazy, 5 Romantic. No ending-name function existed before M3;
 // this one follows the comment, and out-of-range codes show none.
 switch(ending) {
  case 1: return "Happy";
  case 2: return "Sad";
  case 3: return "Ambiguous";
  case 4: return "Crazy";
  case 5: return "Romantic";
  default: return "";
 }
}
// Everything the journal reads, bundled for one call. The derivation
// inputs carry the log plus the drivers; the remaining pointers are
// the resolver gating state and the reward ownership records. Null
// progress/loadouts/bosses mean "unknown": reward parts read as
// ungranted and boss names stay generic (fail closed).
struct QuestJournalContext {
 QuestDerivationInputs derivation;
 const BossProgress* bosses=nullptr;
 const CampaignProgress* progress=nullptr;
 const std::array<PlayerLoadout,12>* loadouts=nullptr;
};
// The target a journal entry points at and the trigger area a legacy
// Npc key resolves in are questViewTarget and questTriggerArea in
// quest_views.h (their single home); this header calls them directly.
// The journal where line from one resolved target: the display name
// plus the resolver's composed place clause, plus the gate guard
// clause when the target guards a gate. Unresolved targets (None,
// unknown venue, out-of-range ref) produce no line. A fully
// suppressed place shows as "???" with no doubled clause.
inline std::string questJournalWhereLine(const ResolvedTarget& r) {
 if(!r.resolved) return "";
 std::string line=r.name;
 if(!r.place.empty() && !(r.name=="???" && r.place=="???")) line+=", "+r.place;
 if(r.gateSide!=0) line+=" (guards the "+std::string(gateSideWord(r.gateSide))+" gate)";
 return line;
}
// The reward an entry displays: the UNION of the chosen option's
// variant and the record's loadout parts, matching the actual grants.
// storyChoose grants only the chosen option's soy or achievement,
// while grantStoryLoadoutRewards grants the record's bowl, technique,
// and ingredient parts for quests 7, 8, 9, 11, 15, 17, 23 regardless
// of the option picked, so replacing the record reward with the
// option reward hid grants: quest 8 via a rewardless option showed
// no reward although the switch granted Artisan Bowl plus Black
// Garlic Mayu, and quest 7 showed only Convection Shoyu, hiding
// Forged Iron Bowl plus Pressure Extraction. For a completed story
// quest with a valid choice, soy and achievement come from the
// chosen option and bowl, technique, ingredient, and seal come from
// the record (options never carry a seal part); in every other case
// the record reward. Quest 7's loadout parts read pending until the
// pressure challenge grants land, as before. Display only: no grant
// logic changes here.
inline QuestReward questDisplayReward(const QuestRecord& rec,const QuestStageView& view,const QuestLog& log) {
 if(rec.kind==QuestKind::Story && view.lifecycle==3 && view.quest>=0 && view.quest<kQuestCount) {
  const int branch=rec.dialogueHooks.branchStage;
  const QuestStageDef* branchDef=branch>=0?questStage(rec,branch):nullptr;
  if(branchDef!=nullptr && branchDef->optionCount>0) {
   const int choice=static_cast<int>(log.choices[static_cast<std::size_t>(view.quest)]);
   if(choice>=1 && choice<=branchDef->optionCount) {
    const QuestReward opt=kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset+choice-1)].reward;
    return QuestReward{opt.soy,opt.achievement,rec.reward.bowl,rec.reward.technique,rec.reward.ingredient,rec.reward.seal};
   }
  }
 }
 return rec.reward;
}
// Granted state per reward part, read from the owning records only.
// Never re-stored: the journal reads ownership at display time.
struct QuestRewardGrantState { bool soy=false; bool achievement=false; bool bowl=false; bool technique=false; bool ingredient=false; bool seal=false; };
inline QuestRewardGrantState questRewardGrantState(const QuestReward& r,const QuestJournalContext& ctx) {
 QuestRewardGrantState g;
 if(r.soy!=-1 && ctx.progress!=nullptr) {
  const unsigned bit=1u<<static_cast<unsigned>(r.soy);
  for(const auto& owned:ctx.progress->owned) if((owned&bit)!=0) { g.soy=true; break; }
 }
 if(r.achievement!=-1) g.achievement=ctx.derivation.log.hasAchievement(r.achievement);
 if(ctx.loadouts!=nullptr) {
  if(r.bowl!=-1) for(const auto& l:*ctx.loadouts) if((l.ownedBowls&(1u<<static_cast<unsigned>(r.bowl)))!=0) { g.bowl=true; break; }
  if(r.technique!=-1) for(const auto& l:*ctx.loadouts) if((l.ownedTechniques&(1u<<static_cast<unsigned>(r.technique)))!=0) { g.technique=true; break; }
  if(r.ingredient!=-1) for(const auto& l:*ctx.loadouts) if((l.ownedIngredients&(1u<<static_cast<unsigned>(r.ingredient)))!=0) { g.ingredient=true; break; }
 }
 if(r.seal!=-1 && ctx.bosses!=nullptr && r.seal>=0 && r.seal<kBossCount) g.seal=ctx.bosses->bosses[static_cast<std::size_t>(r.seal)].defeated;
 return g;
}
// Display-only suppression for rewards with no production grant
// path (coherence G8): quests 2 and 3 promise achievements (Quiet
// Kindness, Warmth for Two) that no production path grants. The only
// achievement grants are the quest 0 mirror (Solo Bowl), the Susano
// victory (The Fifth Bowl), and storyChoose option rewards (Base
// Rate, The Last Noodle, Chairman of the Alley, Technically Ramen,
// The Fourth Chair). The journal therefore shows no reward line for
// these two quests, in any lifecycle state. This is display only:
// the records keep their rewards, no ending is invented, quests 1-3
// are not completed, and no grant path is added; the ending-code
// decision for the hand-built quests stays Boss-gated. Quest 1 needs
// no suppression (its record reward is empty); quest 0 keeps showing
// its granted Solo Bowl achievement.
inline bool questRewardDisplaySuppressed(const QuestRecord& rec) {
 return rec.id!=nullptr && (std::string(rec.id)=="soft_soul" || std::string(rec.id)=="two_bowls_winter");
}
// The reward display line content ("Reward: ..."), or "" when the
// effective reward has no part or the reward is suppressed (see
// questRewardDisplaySuppressed). Each part names its catalog entry
// and its granted state. A seal part never names an undiscovered
// boss: the generic form shows until the boss is discovered.
inline std::string questRewardDisplay(const QuestRecord& rec,const QuestStageView& view,const QuestJournalContext& ctx) {
 if(questRewardDisplaySuppressed(rec)) return "";
 const QuestReward reward=questDisplayReward(rec,view,ctx.derivation.log);
 const QuestRewardGrantState granted=questRewardGrantState(reward,ctx);
 std::string parts;
 auto add=[&](const std::string& name,bool isGranted) {
  if(!parts.empty()) parts+=", ";
  parts+=name+(isGranted?" (granted)":" (pending)");
 };
 if(reward.soy!=-1 && reward.soy>=0 && reward.soy<static_cast<int>(kSoy.size())) add(kSoy[static_cast<std::size_t>(reward.soy)].name,granted.soy);
 if(reward.achievement!=-1 && reward.achievement>=0 && reward.achievement<kAchievementCount) add(std::string(kAchievementNames[static_cast<std::size_t>(reward.achievement)])+" achievement",granted.achievement);
 if(reward.bowl!=-1 && reward.bowl>=0 && reward.bowl<static_cast<int>(kBowls.size())) add(kBowls[static_cast<std::size_t>(reward.bowl)].name,granted.bowl); // bowl names already end in "Bowl"
 if(reward.technique!=-1 && reward.technique>=0 && reward.technique<static_cast<int>(kTechniques.size())) add(std::string(kTechniques[static_cast<std::size_t>(reward.technique)].name)+" technique",granted.technique);
 if(reward.ingredient!=-1 && reward.ingredient>=0 && reward.ingredient<static_cast<int>(kIngredients.size())) add(std::string(kIngredients[static_cast<std::size_t>(reward.ingredient)].name)+" ingredient",granted.ingredient);
 if(reward.seal!=-1 && reward.seal>=0 && reward.seal<kBossCount) {
  const auto* def=bossDef(static_cast<BossId>(reward.seal));
  const bool discovered=ctx.bosses!=nullptr && targetBossDiscovered(QuestTargetContext{nullptr,ctx.bosses},static_cast<BossId>(reward.seal));
  add(discovered && def!=nullptr?std::string(def->displayName)+" seal":"A seal (undiscovered boss)",granted.seal);
 }
 if(parts.empty()) return "";
 return "Reward: "+parts;
}
// The next quest title, gated on completion: the chain does not spoil
// itself. With all nextQuest values -1 this is a no-op path in
// production; the gating rule is implemented and tested with
// synthetic records. Returns "" when the quest is not complete, has
// no next quest, names an out-of-range quest, or names itself.
inline std::string gatedNextQuestTitle(const QuestRecord& rec,int quest,int lifecycle) {
 if(lifecycle!=3 || rec.nextQuest<0 || rec.nextQuest>=kQuestCount || rec.nextQuest==quest) return "";
 const QuestRecord* next=questRecord(rec.nextQuest);
 return next!=nullptr?next->title:"";
}

// Change 2 adds the display content: current stage text per entry
// (P2, rewriting as quests advance), the completed divider with
// ending and result text (R4), and the reward and next-quest lines
// from the Change 1 helpers. Completed entries show no stage line
// and no where line: the result replaces both. Long stage and
// result texts wrap at 140 text columns so no journal line exceeds
// the 150-char HUD bound (see tests/text_focus_tests.cpp, whose
// total-size bounds grew with this addition and are re-measured
// there). The M0 journal pin literals were re-baselined a second
// time for these authorized additions only.
inline std::string wrapJournalText(const std::string& text,const std::string& indent,std::size_t width) {
 // Greedy word wrap: each output line is indent plus words, at most
 // indent.size()+width bytes. Words longer than the width hard-split.
 // Returns the lines joined with "\n" and no trailing newline; the
 // caller terminates the block. Empty text wraps to nothing.
 if(text.empty()) return "";
 std::string out,line=indent;
 const std::size_t cap=indent.size()+width;
 std::size_t i=0;
 while(i<text.size()) {
  while(i<text.size() && text[i]==' ') i++;
  if(i>=text.size()) break;
  std::size_t j=text.find(' ',i);
  if(j==std::string::npos) j=text.size();
  std::string word=text.substr(i,j-i);
  i=j;
  while(!word.empty()) {
   const bool firstWord=line==indent;
   // need is computed by addition only: the earlier subtraction form
   // underflowed once a line reached the cap, and every later word
   // then "fit" (regression: 157- and 170-char journal lines).
   const std::size_t need=line.size()+(firstWord?0:1)+word.size();
   if(need<=cap) {
    if(!firstWord) line+=' ';
    line+=word; word.clear();
   } else if(firstWord) {
    const std::size_t room=cap-line.size(); // == width, always > 0 here
    line+=word.substr(0,room); word=word.substr(room);
    if(!out.empty()) out+='\n';
    out+=line; line=indent;
   } else {
    if(!out.empty()) out+='\n';
    out+=line; line=indent;
   }
  }
 }
 if(line!=indent) { if(!out.empty()) out+='\n'; out+=line; }
 return out;
}
// The stage line content for a discovered or active entry: the stage
// label plus the current stage text. Discovered quests show the
// record description with the first stage label (design rule A1).
// A branch stage carries no text (its content lives in the branch
// options, shown by the modal), so the journal names the pending
// choice with the modal's own phrase. Any other empty-text stage
// shows its label alone: the journal never invents stage prose.
// Completed entries do not use this helper; they show result text.
inline std::string questStageDisplayText(const QuestRecord& rec,const QuestStageView& view) {
 if(view.stage==nullptr) return "";
 if(view.lifecycle==1) return std::string(view.stage->label)+": "+rec.description;
 if(view.lifecycle!=2) return "";
 if(view.stage->text[0]!=0) return std::string(view.stage->label)+": "+view.stage->text;
 if(view.fine==rec.dialogueHooks.branchStage) return std::string(view.stage->label)+": Choose what happens next.";
 return std::string(view.stage->label);
}
// The result text for a completed entry: the chosen option's result
// for story quests (only when the view says a result is available),
// the terminal stage text (or completion text, when present) for
// hand-built quests. Anything else shows no result line.
inline std::string questResultText(const QuestRecord& rec,const QuestStageView& view,const QuestLog& log) {
 if(view.lifecycle!=3) return "";
 if(rec.kind==QuestKind::Story) {
  if(!view.resultAvailable || view.quest<0 || view.quest>=kQuestCount) return "";
  const int branch=rec.dialogueHooks.branchStage;
  const QuestStageDef* branchDef=branch>=0?questStage(rec,branch):nullptr;
  if(branchDef==nullptr) return "";
  const int choice=static_cast<int>(log.choices[static_cast<std::size_t>(view.quest)]);
  if(choice<1 || choice>branchDef->optionCount) return "";
  return kQuestOptions[static_cast<std::size_t>(branchDef->optionsOffset+choice-1)].result;
 }
 if(view.stage==nullptr) return "";
 if(view.stage->completionText[0]!=0) return view.stage->completionText;
 return view.stage->text;
}
// One journal entry, title line plus body lines, each terminated.
// Taking the record and view as parameters (rather than reading the
// tables by index) lets tests render synthetic records, which is how
// the next-quest display is covered end to end while every shipped
// nextQuest value is -1.
inline std::string questJournalEntryText(const QuestRecord& rec,const QuestStageView& view,const QuestJournalContext& ctx) {
 std::string out;
 out+=std::string(" [") + (view.lifecycle==3?"X":view.lifecycle==2?"*":view.lifecycle==1?"?":" ") + "] " + rec.title;
 if(view.lifecycle==3) out+=" (complete)";
 else if(view.lifecycle==2) out+=" (active)";
 else if(view.lifecycle==1) out+=" (discovered)";
 out+="\n";
 if(view.lifecycle==3) {
  const int ending=view.quest>=0 && view.quest<kQuestCount?static_cast<int>(ctx.derivation.log.endings[static_cast<std::size_t>(view.quest)]):0;
  const char* endingName=questEndingName(ending);
  if(endingName[0]!=0) out+=std::string("    Ending: ")+endingName+"\n";
  const std::string result=questResultText(rec,view,ctx.derivation.log);
  if(!result.empty()) out+=wrapJournalText(result,"    ",140)+"\n";
  const std::string reward=questRewardDisplay(rec,view,ctx);
  if(!reward.empty()) out+="    "+reward+"\n";
  const std::string next=gatedNextQuestTitle(rec,view.quest,view.lifecycle);
  if(!next.empty()) out+="    Next: "+next+"\n";
  return out;
 }
 const std::string stageText=questStageDisplayText(rec,view);
 if(!stageText.empty()) out+=wrapJournalText(stageText,"    ",140)+"\n";
 const QuestTarget target=questViewTarget(rec,view);
 const QuestTargetContext targetCtx{&ctx.derivation.world,ctx.bosses,questTriggerArea(rec)};
 const std::string where=questJournalWhereLine(resolveQuestTarget(target,targetCtx));
 if(!where.empty()) out+="    -> "+where+"\n";
 const std::string reward=questRewardDisplay(rec,view,ctx);
 if(!reward.empty()) out+="    "+reward+"\n";
 return out;
}

inline std::string questJournalText(const QuestJournalContext& ctx) {
 std::string out="QUEST JOURNAL\n";
 std::string active,completed;
 int done=0,known=0;
 for(int q=0;q<kQuestCount;q++) {
  const QuestStageView view=questStageView(q,ctx.derivation);
  if(view.record==nullptr || view.lifecycle==0) continue;
  ++known;
  // Undiscovered quests stay hidden entirely. Active and discovered
  // entries list first, in registry order; completed entries stay
  // listed below the divider, in registry order.
  if(view.lifecycle==3) { done++; completed+=questJournalEntryText(*view.record,view,ctx); }
  else active+=questJournalEntryText(*view.record,view,ctx);
 }
 out+=active;
 if(done>0) out+="--- Completed ---\n"+completed;
 if(known==0) out+="No quests discovered yet.\n";
 else out+=std::string("Complete: ") + std::to_string(done) + "/" + std::to_string(known) + " known, of " + std::to_string(kQuestCount) + " quests.\n";
 return out;
}
// The QuestLog-only overload: default drivers, every area treated as
// visited (place names show), no boss discovered (boss names stay
// generic), no reward ownership known (reward parts read pending).
// Host tests and legacy callers use this shape; production calls the
// context overload from native.cpp with live Session state, so the
// gating here never weakens a shipped display. A save/reload of the
// log reproduces the identical text, as before: the overload builds
// the same default context every call.
inline std::string questJournalText(const QuestLog& log) {
 Narrative narrative;
 HospitalVisitor hospital;
 FortuneEncounter fortune;
 WinterRomance winter;
 DistrictWorld world;
 world.visited=(1u<<static_cast<unsigned>(kWorldAreas))-1u;
 BossProgress bosses;
 const QuestDerivationInputs in{log,narrative,hospital,fortune,winter,world};
 const QuestJournalContext ctx{in,&bosses,nullptr,nullptr};
 return questJournalText(ctx);
}
} // namespace ramen
