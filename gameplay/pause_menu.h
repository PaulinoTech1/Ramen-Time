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
#include "quest_markers.h"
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
// Playability (2026-12-18): the sheet listed all twelve slots, so a solo
// player scrolled past eleven level-1 strangers (Theo through Reed) to
// read nothing. presence limits the blocks to the players in the game,
// the mask the Bowl Builder already uses. 0 (no one reported yet) and
// the default show every slot, so older callers are unchanged. Absent
// players keep their progress; it shows again when they rejoin.
inline std::string characterText(const std::array<CharacterLevel,12>& levels,const std::array<PlayerLoadout,12>& loadouts,const std::array<TechniqueMastery,12>& mastery,bool buildsKnown=true,unsigned presence=4095u) {
 presence&=4095u;
 if(presence==0) presence=4095u;
 static constexpr const char* names[12]={"June","Theo","Wren","Sol","Noor","Pax","Ember","Nori","Ciel","Lou","Inez","Reed"};
 static constexpr const char* attrs[7]={"Vitality","Strength","Agility","Technique","Endurance","Precision","Culinary Mastery"};
 // Perf depth 4: append in place behind one reserve (was 126
 // allocations per call from concat chains); byte-identical output.
 std::string out;
 out.reserve(4608);
 out+="CHARACTER\n";
 // Attribute legend, once, in the Builder's own effect words, so the
 // bare numbers below read as plain terms (journal/inventory clarity,
 // 2026-12-09). Hidden until the Builder is known, like the rest.
 if(buildsKnown) out+="Attributes per point: Vitality +4 HP, Strength +2% egg damage, Agility +2% walk, -2% dodge cooldown,\n  Technique +2% charge, Endurance -2% stun, Precision +2% egg speed, Culinary Mastery +2% synergy\n";
 for(int p=0;p<12;p++) {
  if((presence&(1u<<p))==0) continue;
  const auto& lv=levels[static_cast<std::size_t>(p)];
  const auto& lo=loadouts[static_cast<std::size_t>(p)];
  // Profile depth 3: the sheet states level, XP, attributes, and
  // points inside their valid ranges even under corrupt slot state.
  const int shownLevel=lv.level<1?1:(lv.level>kMaxLevel?kMaxLevel:lv.level);
  const int xpCap=shownLevel>=kMaxLevel?xpForLevel(kMaxLevel-1):xpForLevel(shownLevel);
  const int shownXp=lv.xp<0?0:(lv.xp>xpCap?xpCap:lv.xp);
  out+='P'; out+=std::to_string(p+1); out+=' '; out+=names[p]; out+=" | Lv "; out+=std::to_string(shownLevel); out+=" | XP "; out+=std::to_string(shownXp);
  if(shownLevel>=kMaxLevel) out+=" (max level)";
  else { out+='/'; out+=std::to_string(xpCap); out+=" to Lv "; out+=std::to_string(shownLevel+1); }
  out+=" ("; out+=levelTitle(shownLevel); out+=')';
  if(!buildsKnown) { out+='\n'; continue; }
  CharacterLevel shown=lv; shown.level=shownLevel;
  for(auto& a:shown.attributes) a=a<0?0:(a>kMaxAttribute?kMaxAttribute:a);
  const int points=attributePoints(shown);
  out+=" | Points "; out+=std::to_string(points); if(points>0) out+=" unspent (spend in the Bowl Builder)"; out+='\n';
  out+="  Attributes:";
  for(int a=0;a<kAttributeCount;a++) { out+=' '; out+=attrs[a]; out+=' '; out+=std::to_string(shown.attributes[static_cast<std::size_t>(a)]); }
  out+='\n';
  const auto* bowl=lo.bowl>=0 && lo.bowl<static_cast<int>(kBowls.size())?&kBowls[static_cast<std::size_t>(lo.bowl)]:nullptr;
  int ownedIng=0; for(int bit=0;bit<static_cast<int>(kIngredients.size());bit++) if((lo.ownedIngredients&(1u<<bit))!=0) ownedIng++; // catalog bits only: torn high bits never inflate the count
  out+="  Bowl: ";
  if(bowl) { out+=bowl->name; out+=" ("; out+=std::to_string(bowl->slots); out+=" slots, capacity "; out+=std::to_string(bowl->capacity); out+=") "; out+=bowl->specialization; }
  else out+="(none)";
  out+='\n';
  out+="  Equipped ingredients:";
  bool anyIng=false;
  for(int s=0;s<8;s++) {
   const int ing=lo.ingredients[static_cast<std::size_t>(s)];
   if(ing<0 || ing>=static_cast<int>(kIngredients.size())) continue;
   bool dup=false; for(int e=0;e<s;e++) if(lo.ingredients[static_cast<std::size_t>(e)]==ing) dup=true;
   if(dup) continue; // computeBuild dedupes: one effect, listed once (journal depth 4)
   out+=anyIng?", ":" "; out+=kIngredients[static_cast<std::size_t>(ing)].name;
   anyIng=true;
  }
  if(!anyIng) out+=" (none)";
  out+=" | "; out+=std::to_string(ownedIng); out+=" owned of "; out+=std::to_string(kIngredients.size()); out+='\n';
  out+="  Techniques:";
  bool any=false;
  for(int t=0;t<5;t++) {
   const int tech=lo.techniques[static_cast<std::size_t>(t)];
   if(tech<0 || tech>=static_cast<int>(kTechniques.size())) continue;
   bool dup=false; for(int e=0;e<t;e++) if(lo.techniques[static_cast<std::size_t>(e)]==tech) dup=true;
   if(dup) continue; // computeBuild dedupes: one effect, listed once (journal depth 4)
   any=true;
   out+=' '; out+=kTechniques[static_cast<std::size_t>(tech)].name; out+=" ("; out+=masteryName(masteryTier(mastery[static_cast<std::size_t>(p)].xp[static_cast<std::size_t>(tech)])); out+=')';
  }
  if(!any) out+=" (none equipped)";
  out+='\n';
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
// gateUnreachedBeats (Batch D fix F1, default ON) gates unreached
// beat text at the journal level; only the QuestLog-only overload
// below opts out, because it has no production caller (see its
// comment). Production and every context journal keep the default.
struct QuestJournalContext {
 QuestDerivationInputs derivation;
 const BossProgress* bosses=nullptr;
 const CampaignProgress* progress=nullptr;
 const std::array<PlayerLoadout,12>* loadouts=nullptr;
 bool gateUnreachedBeats=true;
 // Batch C (R2): the validated active-quest pick, or -1 for no pick.
 // The caller passes the validated pick (Session::validatedActiveQuest
 // in production); the QuestLog-only overload leaves -1, so it reports
 // no pick. The entry function shows the marker only for a
 // Discovered/Active entry naming this quest, so a stale or completed
 // value can never mark a completed entry.
 int activeQuest{-1};
 // Intuitiveness (F1): the Recovery campaign objective, derived by
 // Session::objectiveState/explorationGoal and passed in by the
 // caller (the single derivation stays in Session). While active,
 // the journal synthesizes a campaign entry and the targets query
 // emits its matching cursor line (quest -1: visible, never
 // pickable). Defaults keep every existing caller byte-identical.
 bool recoveryActive=false;
 AreaId recoveryArea=AreaId::Count;
 std::string recoveryNext;
 // Midgame depth 4/5: the synthesized campaign entry also heads the
 // journal through the seal campaign and every later campaign phase,
 // not only Recovery:
 // at seals 4-10 the journal showed counts and "No quests discovered
 // yet" while the guide named the next seal, and the cursor had no
 // campaign line to rest on. The caller sets the entry title; empty
 // keeps the Recovery errand title byte-identical.
 std::string campaignTitle{}; // default member init: aggregate callers stop at recoveryNext (-Wmissing-field-initializers)
 // Journal/inventory clarity (2026-12-09): production opts in to a
 // campaign progress line (seals and roster counts) under the title.
 // Counts only, never names, so undiscovered bosses cannot leak.
 // Default off keeps every existing journal pin byte-identical.
 bool showCampaignProgress=false;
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
// Garlic Mayu, and quest 7 showed only Boiler Tare, hiding
// Forged Iron Bowl plus Pressure Extraction. For a completed story
// quest with a valid choice, soy and achievement come from the
// chosen option and bowl, technique, ingredient, and seal come from
// the record (options never carry a seal part); in every other case
// the record reward. The choice is recorded at the branch stage, so
// an active quest with a valid choice already shows the chosen
// option's reward (H-F1: after the choice, the chosen option's reward
// shows); a completed quest without a valid choice falls back to the
// record reward, as before. Quest 7's loadout parts read pending until the
// pressure challenge grants land, as before. Display only: no grant
// logic changes here.
inline QuestReward questDisplayReward(const QuestRecord& rec,const QuestStageView& view,const QuestLog& log) {
 if(rec.kind==QuestKind::Story && view.quest>=0 && view.quest<kQuestCount) {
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
 // Journal depth 5: reward ids are range-checked before any shift;
 // a corrupt id (past the catalog, or negative past -1) shifted 1u
 // out of range. Corrupt parts read ungranted, matching the display
 // guards in questRewardDisplay.
 if(r.soy>=0 && r.soy<static_cast<int>(kSoy.size()) && ctx.progress!=nullptr) {
  const unsigned bit=1u<<static_cast<unsigned>(r.soy);
  for(const auto& owned:ctx.progress->owned) if((owned&bit)!=0) { g.soy=true; break; }
 }
 if(r.achievement!=-1) g.achievement=ctx.derivation.log.hasAchievement(r.achievement);
 if(ctx.loadouts!=nullptr) {
  if(r.bowl>=0 && r.bowl<static_cast<int>(kBowls.size())) for(const auto& l:*ctx.loadouts) if((l.ownedBowls&(1u<<static_cast<unsigned>(r.bowl)))!=0) { g.bowl=true; break; }
  if(r.technique>=0 && r.technique<static_cast<int>(kTechniques.size())) for(const auto& l:*ctx.loadouts) if((l.ownedTechniques&(1u<<static_cast<unsigned>(r.technique)))!=0) { g.technique=true; break; }
  if(r.ingredient>=0 && r.ingredient<static_cast<int>(kIngredients.size())) for(const auto& l:*ctx.loadouts) if((l.ownedIngredients&(1u<<static_cast<unsigned>(r.ingredient)))!=0) { g.ingredient=true; break; }
 }
 if(r.seal!=-1 && ctx.bosses!=nullptr && r.seal>=0 && r.seal<kBossCount) g.seal=ctx.bosses->bosses[static_cast<std::size_t>(r.seal)].defeated;
 return g;
}
// The reward display line content ("Reward: ..."), or "" when the
// effective reward has no part. Journal depth 3: quests 2 and 3
// show their achievement rewards like every other determined
// reward; the old display suppression rested on a no-grant-path
// premise that the production mirrors (mirrorSoftSoulQuest /
// mirrorWinterQuest in quest_views.h, called from Session) have
// since falsified by granting Quiet Kindness and Warmth for Two.
// Each part names its catalog entry
// and its granted state. A seal part never names an undiscovered
// boss: the generic form shows until the boss is discovered.
inline std::string questRewardDisplay(const QuestRecord& rec,const QuestStageView& view,const QuestJournalContext& ctx) {
 // H-F1 (R6.1.7), corrected 2026-11-22: the gate is on the OUTCOME
 // being undiscovered, not on the part being ungranted. An undiscovered
 // quest shows no reward line (a); a story quest with a branch shows no
 // reward parts before its choice (b); after the choice the chosen
 // option's reward shows, and a discovered non-branch quest shows its
 // determined record reward, in both cases granted or pending per part
 // (c, d). Quest 0's Solo Bowl achievement is a determined reward, so
 // a discovered Solo Bowl shows it as (pending) until the mirror
 // grants it; the earlier shape (pending hidden for every non-branch
 // quest) was over-broad and contradicted the C8 pin.
 bool hasBranch=false; bool choiceValid=false;
 if(rec.kind==QuestKind::Story && view.quest>=0 && view.quest<kQuestCount) {
  const int branch=rec.dialogueHooks.branchStage;
  const QuestStageDef* branchDef=branch>=0?questStage(rec,branch):nullptr;
  if(branchDef!=nullptr && branchDef->optionCount>0) {
   hasBranch=true;
   const int choice=static_cast<int>(ctx.derivation.log.choices[static_cast<std::size_t>(view.quest)]);
   choiceValid=choice>=1 && choice<=branchDef->optionCount;
  }
 }
 if(view.lifecycle==0) return "";
 if(hasBranch && view.lifecycle!=3 && !choiceValid) return "";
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
 if(width==0) width=1; // journal depth 5: room 0 hard-split forever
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
// Batch D fix F1: the journal never shows a beat the player has not
// reached (reframe plan section 6, R4.3, absolute). Derivation still
// names fine 0 below the first beat (the R1 pin), and guidance,
// markers, and voice read that view unchanged; the gate lives at the
// journal level only. The first Visit threshold is scanned from the
// record stage table exactly as storySync scans it for activation
// (gameplay/story_quests.h), so in untorn production the gate never
// fires: storySync activates a story quest only once the clock
// reaches its first beat. Chain quests gate on the same clock rule.
inline int questFirstVisitThreshold(const QuestRecord& rec) {
 for(int s=0;s<rec.stageCount;s++) {
  const QuestStageDef* stage=questStage(rec,s);
  if(stage!=nullptr && stage->advanceKind==StageAdvance::Visit) return stage->advanceParam;
 }
 return -1;
}
inline bool questJournalBeatGated(const QuestRecord& rec,const QuestStageView& view,const QuestJournalContext& ctx) {
 if(!ctx.gateUnreachedBeats || view.lifecycle!=2 || rec.kind!=QuestKind::Story) return false;
 const int first=questFirstVisitThreshold(rec);
 return first>=0 && questClockForRecord(rec,ctx.derivation)<first;
}
// Batch D fix F1b: a chain quest with a recorded choice that is still
// Active (torn choice) shows the intermediate stage, not the branch
// prompt, mirroring visit-gated torn behavior (where a recorded choice
// unsets storyAtBranch and the reached beat shows). The display stage
// is stage 1 (Beat 2), the last pre-branch stage derivation can reach:
// step 0 maps to stage 0, step 1 to stage 1, and the higher pre-branch
// stages are modal-only orphans (Batch D fix F3) that the journal must
// not re-present. Derivation is untouched; this substitution is
// journal level only.
inline const QuestStageDef* questJournalDisplayStage(const QuestRecord& rec,const QuestStageView& view,const QuestLog& log) {
 if(view.stage==nullptr) return nullptr;
 if(rec.kind!=QuestKind::Story || view.lifecycle!=2 || view.quest<0 || view.quest>=kQuestCount) return view.stage;
 if(view.quest!=13 && view.quest!=15 && view.quest!=23) return view.stage;
 if(view.fine!=rec.dialogueHooks.branchStage) return view.stage;
 if(log.choices[static_cast<std::size_t>(view.quest)]==0) return view.stage;
 const QuestStageDef* intermediate=questStage(rec,1);
 return intermediate!=nullptr?intermediate:view.stage;
}
// The stage line content for a discovered or active entry, honoring
// the F1 gate and the F1b substitution. Below the first beat the
// gated line is the stage label alone: the existing no-invention
// fallback, with no beat text and no branch prompt.
inline std::string questJournalStageText(const QuestRecord& rec,const QuestStageView& view,const QuestJournalContext& ctx) {
 if(view.stage==nullptr) return "";
 if(view.lifecycle==1) return questStageDisplayText(rec,view);
 if(view.lifecycle!=2) return "";
 const QuestStageDef* display=questJournalDisplayStage(rec,view,ctx.derivation.log);
 if(display==nullptr) return "";
 if(questJournalBeatGated(rec,view,ctx)) return display->label;
 if(display==view.stage) return questStageDisplayText(rec,view);
 QuestStageView shown=view;
 shown.stage=display;
 shown.fine=1;
 return questStageDisplayText(rec,shown);
}
// Batch D fix F2: the chain action line. Each (quest, chain step)
// maps to the VERBATIM first-option label of the modal menu for that
// step, read from the modal headers, rendered on its own line with no
// invented prefix ("Next:" stays reserved for next-quest titles).
// Step 0 is the entry menu, step 1 the cooking menu; step 2 and above
// is the branch, which shows the branch prompt instead. The Enter
// (quest 15) and Judged (quest 23) menus are transient runtime
// sub-states (pendingOverall/hasPending, never persisted), so the
// step-1 label is the step's entry menu, never the sub-state menu.
// The action line is not beat text, so the F1 clock gate does not
// suppress it: it names what to do next, which is its whole purpose.
inline int questChainStepForJournal(int quest,const QuestLog& log) {
 if(quest==13) return lateNightChainStep(log);
 if(quest==15) return restaurantChainStep(log);
 if(quest==23) return competitionChainStep(log);
 return -1;
}
inline const char* questChainActionLabel(int quest,int step) {
 if(quest==13 && step==0) return "Go at 2:13 AM"; // late_night.h:122, Rumor entry menu
 if(quest==13 && step==1) return "Cook a bowl for the chef"; // late_night.h:108, Shop menu
 if(quest==15 && step==0) return "Taste the food"; // restaurant_quest.h:150, Taste entry menu
 if(quest==15 && step==1) return "Cook a signature bowl for the competition"; // restaurant_quest.h:125, Help menu
 if(quest==23 && step==0) return "Register for the competition"; // competition.h:176, Register entry menu
 if(quest==23 && step==1) return "Cook your competition entry"; // competition.h:149, Cook menu
 return "";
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
 // Batch C (R2): the active quest marker, text only. Shown only for
 // a Discovered/Active entry naming the validated pick; with no pick
 // (-1) the title line is byte-identical to today.
 if((view.lifecycle==1 || view.lifecycle==2) && ctx.activeQuest==view.quest) out+=" [ACTIVE]";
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
 const std::string stageText=questJournalStageText(rec,view,ctx);
 if(!stageText.empty()) out+=wrapJournalText(stageText,"    ",140)+"\n";
 const char* action=view.lifecycle==2?questChainActionLabel(view.quest,questChainStepForJournal(view.quest,ctx.derivation.log)):"";
 if(action[0]!=0) out+=std::string("    ")+action+"\n";
 const QuestTarget target=questViewTarget(rec,view);
 const QuestTargetContext targetCtx{&ctx.derivation.world,ctx.bosses,questTriggerArea(rec)};
 const std::string where=questJournalWhereLine(resolveQuestTarget(target,targetCtx));
 if(!where.empty()) out+="    -> "+where+"\n";
 const std::string reward=questRewardDisplay(rec,view,ctx);
 if(!reward.empty()) out+="    "+reward+"\n";
 // Teach batch (H-FH-2, M7(c)): the next-step pointer under each Active
 // hand-built quest entry (0-3). The line is the shared
 // questNextStepLine, so it is byte-identical to the counter view's
 // line for the same quest; the "Next: " prefix is the established
 // marker (pause_menu.h:374 reservation). Completed quests show no
 // pointer (lifecycle != 2); story quests 4-23 are out of this
 // mechanism (the journal-to-map bridge covers them).
 if(view.lifecycle==2 && view.quest>=0 && view.quest<=3) {
  const std::string next=questNextStepLine(view.quest,ctx.derivation,ctx.bosses);
  if(!next.empty()) out+="    Next: "+next+"\n";
 }
 // Quest depth 3: a branch-pending story entry names its objective
 // as the next step (the marker's own objective text), so a branch
 // entry is not an identical "Choose what happens next" for every
 // quest. Beat entries already show their beat text. A gated target
 // shows no objective, matching marker honesty.
 // Below the first beat the entry shows its label alone (F1); the
 // objective Next line must not leak the beat the label withholds.
 if(view.lifecycle==2 && rec.kind==QuestKind::Story && view.branchPending && !questJournalBeatGated(rec,view,ctx)) {
  const ResolvedTarget resolved=resolveQuestTarget(target,targetCtx);
  if(resolved.resolved && !resolved.gated) {
   std::string objective=questObjectiveText(rec,view,resolved);
   // Quest depth 4: the objective already carries the waiting-choice
   // clause; appending it again duplicated the sentence.
   if(!objective.empty()) out+=wrapJournalText("Next: "+objective,"    ",140)+"\n";
  }
 }
 return out;
}

inline std::string questJournalText(const QuestJournalContext& ctx) {
 std::string out="QUEST JOURNAL\n";
 if(ctx.showCampaignProgress && ctx.bosses!=nullptr) {
  int defeated=0;
  for(int b=0;b<kBossCount;b++) if(ctx.bosses->bosses[static_cast<std::size_t>(b)].defeated) ++defeated;
  out+="Seals: "+std::to_string(sealCount(*ctx.bosses))+"/"+std::to_string(kSealCount)
      +" | Bosses defeated: "+std::to_string(defeated)+"/"+std::to_string(kBossCount)+"\n";
 }
 std::string active,completed;
 int done=0,known=0;
 // Intuitiveness (F1): the Recovery campaign entry heads the active
 // section. Its body is the guide head's own line (ctx.recoveryNext,
 // Session::explorationGoal), so journal and guide cannot disagree.
 // It is not one of the 24 quest records and stays out of the count.
 if(ctx.recoveryActive) {
  active+=" [*] "+(ctx.campaignTitle.empty()?std::string("The errand"):ctx.campaignTitle)+" (active)\n";
  if(!ctx.recoveryNext.empty()) active+=wrapJournalText(ctx.recoveryNext,"    ",140)+"\n";
 }
 for(int q=0;q<kQuestCount;q++) {
  const QuestStageView view=questStageView(q,ctx.derivation);
  // Journal depth 5: a corrupt lifecycle past 3 rendered a
  // blank-glyph entry leaking where/reward lines, while its target
  // line carried the corrupt lifecycle the Java parser drops, so
  // cursor rows shifted off the journal titles. Only 1..3 visible.
  if(view.record==nullptr || view.lifecycle<1 || view.lifecycle>3) continue;
  ++known;
  // Undiscovered quests stay hidden entirely. Active and discovered
  // entries list first, in registry order; completed entries stay
  // listed below the divider, in registry order.
  if(view.lifecycle==3) { done++; completed+=questJournalEntryText(*view.record,view,ctx); }
  else active+=questJournalEntryText(*view.record,view,ctx);
 }
 out+=active;
 if(done>0) out+="--- Completed ---\n"+completed;
 if(known==0 && !ctx.recoveryActive) out+="No quests discovered yet.\n";
 else if(known>0) out+=std::string("Complete: ") + std::to_string(done) + "/" + std::to_string(known) + " known, of " + std::to_string(kQuestCount) + " quests.\n";
 // Journal depth 2: earned achievements were invisible outside quest
 // reward lines; the Fifth Bowl achievement was never named as an
 // achievement anywhere. Name earned achievements only, with the
 // honest count: unearned names never appear, so the secret ending
 // stays secret until earned. No line before the first unlock, so
 // a fresh journal is byte-identical to before.
 {
  std::string names;
  int earned=0;
  for(int a=0;a<kAchievementCount;a++) {
   if(!ctx.derivation.log.hasAchievement(a)) continue;
   ++earned;
   if(!names.empty()) names+=", ";
   names+=kAchievementNames[static_cast<std::size_t>(a)];
  }
  if(earned>0) out+=wrapJournalText("Achievements: "+std::to_string(earned)+"/"+std::to_string(kAchievementCount)+" earned: "+names+".","",140)+"\n";
 }
 return out;
}
// Batch C (R2): the S2 journal target list, the data path behind the
// journal cursor. One line per VISIBLE journal entry, in EXACTLY
// journal order (active/discovered in registry order, then completed
// in registry order, the same two passes questJournalText builds),
// so the cursor index and the journal title lines can never disagree.
// Format per line: "index,lifecycle,area,visited", where lifecycle is
// 1/2/3 (undiscovered and corrupt-lifecycle entries never appear,
// journal depth 5), area is the resolved
// target area ordinal 0..11 or -1 when the resolved target has no
// area, and visited is 1 when that area is visited, else 0 (0 for
// area -1). Resolution uses the standard (non-directed) context,
// matching the journal where line. A gated target still reports its
// area ordinal: the number feeds destination computation only and is
// never displayed as a name. Empty journal: empty string. Trailing
// newline after the last line is part of the format; Java parsing
// tolerates it. The JNI wrapper (questJournalTargets) is a thin
// lock-and-call over this function, like questJournalText.
inline std::string questJournalTargetsText(const QuestJournalContext& ctx) {
 std::string out;
 // Intuitiveness (F1): the Recovery campaign entry's cursor line,
 // first in journal order. Quest -1 marks a campaign entry: the
 // cursor can rest on it, Confirm and the bridge treat it as
 // unpickable (JournalBridgePolicy requires quest>=0 to pick).
 if(ctx.recoveryActive) {
  const QuestTargetContext recoveryCtx{&ctx.derivation.world,ctx.bosses,AreaId::Count};
  // Journal depth 5: a corrupt recovery area was emitted verbatim
  // (the parser drops it, shifting cursor rows) and shifted the
  // visited mask out of range. Only a real area ordinal is emitted.
  const int recoveryOrdinal=static_cast<int>(ctx.recoveryArea);
  const int area=recoveryOrdinal>=0 && recoveryOrdinal<kWorldAreas?recoveryOrdinal:-1;
  const int visited=area>=0 && targetAreaVisited(recoveryCtx,ctx.recoveryArea)?1:0;
  out+="-1,2,"+std::to_string(area)+","+std::to_string(visited)+"\n";
 }
 auto emit=[&](bool completedPass) {
  for(int q=0;q<kQuestCount;q++) {
   const QuestStageView view=questStageView(q,ctx.derivation);
   if(view.record==nullptr || view.lifecycle<1 || view.lifecycle>3) continue;
   if((view.lifecycle==3)!=completedPass) continue;
   const QuestTargetContext targetCtx{&ctx.derivation.world,ctx.bosses,questTriggerArea(*view.record)};
   const ResolvedTarget resolved=resolveQuestTarget(questViewTarget(*view.record,view),targetCtx);
   const int resolvedOrdinal=static_cast<int>(resolved.area);
   const int area=resolved.resolved && resolvedOrdinal>=0 && resolvedOrdinal<kWorldAreas?resolvedOrdinal:-1;
   const int visited=area>=0 && targetAreaVisited(targetCtx,resolved.area)?1:0;
   out+=std::to_string(q)+","+std::to_string(view.lifecycle)+","+std::to_string(area)+","+std::to_string(visited)+"\n";
  }
 };
 emit(false);
 emit(true);
 return out;
}
// The QuestLog-only overload: default drivers, every area treated as
// visited (place names show), no boss discovered (boss names stay
// generic), no reward ownership known (reward parts read pending).
// Host tests and legacy callers use this shape; production calls the
// context overload from native.cpp with live Session state (the JNI
// questJournalText builds a QuestJournalContext; no production caller
// uses this overload, verified in native.cpp), so the gating here
// never weakens a shipped display. Batch D fix F1 opts this overload
// out of the unreached-beat gate (gateUnreachedBeats=false): it
// builds default drivers at clock 0, so gating here would hide beat
// text from every log-only fixture, including the M0 byte-exact pins
// in r1_journal_story_tests.cpp, which have no clock input to set.
// The F1b substitution and the F2 action line still apply through
// the shared entry function. A save/reload of the log reproduces the
// identical text, as before: the overload builds the same default
// context every call.
inline std::string questJournalText(const QuestLog& log) {
 Narrative narrative;
 HospitalVisitor hospital;
 FortuneEncounter fortune;
 WinterRomance winter;
 DistrictWorld world;
 world.visited=(1u<<static_cast<unsigned>(kWorldAreas))-1u;
 BossProgress bosses;
 const QuestDerivationInputs in{log,narrative,hospital,fortune,winter,world};
 QuestJournalContext ctx{in,&bosses,nullptr,nullptr,true,-1,false,AreaId::Count,""};
 ctx.gateUnreachedBeats=false;
 return questJournalText(ctx);
}
} // namespace ramen
