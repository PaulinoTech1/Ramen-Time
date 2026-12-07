// Phase 0 (PLAY-SOLO-1): Comprehensive player-facing text sweep across
// presence counts 1, 2, 3, 4, and 12.
// Flags every line containing group-addressing phrases at count 1 (solo)
// and outputs a structured Phase 1 worklist with file:line references.

#include "gameplay/session.h"
#include "gameplay/npc_tpu_brain_vocab.h"
#include "gameplay/pause_menu.h"
#include "gameplay/voice_text.h"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include <vector>

using namespace ramen;

namespace {

std::string toLower(const std::string& s) {
 std::string out;
 out.reserve(s.size());
 for (unsigned char c : s) out.push_back(static_cast<char>(std::tolower(c)));
 return out;
}

bool isWordChar(char c) {
 return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
}

bool containsPhraseWordBounded(const std::string& haystackLower, const std::string& needleLower) {
 std::size_t pos = 0;
 while ((pos = haystackLower.find(needleLower, pos)) != std::string::npos) {
  const bool leftOk = (pos == 0) || !isWordChar(haystackLower[pos - 1]) || !isWordChar(needleLower.front());
  const std::size_t end = pos + needleLower.size();
  const bool rightOk = (end >= haystackLower.size()) || !isWordChar(haystackLower[end]) || !isWordChar(needleLower.back());
  if (leftOk && rightOk) return true;
  ++pos;
 }
 return false;
}

// Handoff mandatory phrases + extended solo-leak detectors.
static const std::vector<std::string> kFlagPhrases = {
 "you all",
 "your party",
 "both of you",
 "you two",
 "together",
 "teammate",
 "teammates",
 "friends",
 "the party",
 "party's",
 "whole party",
 "local party",
 "everyone",
 "companion:",
 "cooks",
 "you guys",
 "all of you",
};

struct SweepHit {
 std::string surface;
 std::string fileRef;
 std::string phrase;
 std::string line;
 bool variesWithPartySize{};
};

std::vector<std::string> findFlags(const std::string& text) {
 const std::string low = toLower(text);
 std::vector<std::string> matched;
 for (const auto& ph : kFlagPhrases) {
  if (containsPhraseWordBounded(low, ph)) matched.push_back(ph);
 }
 return matched;
}

std::string compactSnippet(const std::string& s) {
 std::string out;
 out.reserve(s.size());
 for (char c : s) {
  if (c == '\n') out += " \\n ";
  else if (c == '\r') continue;
  else out.push_back(c);
 }
 if (out.size() > 180) out = out.substr(0, 177) + "...";
 return out;
}

struct Sweeper {
 int totalRenderedCount1{};
 std::vector<SweepHit> hits;
 std::set<std::string> dedup;

 void check(const std::string& surface, const std::string& fileRef,
            const std::string& textAt1, const std::string& textAt4 = "") {
  if (textAt1.empty()) return;
  ++totalRenderedCount1;
  const auto flags = findFlags(textAt1);
  if (flags.empty()) return;
  std::string joined;
  for (std::size_t i = 0; i < flags.size(); ++i) {
   if (i > 0) joined += ", ";
   joined += flags[i];
  }
  const std::string key = fileRef + "|" + joined + "|" + compactSnippet(textAt1);
  if (!dedup.insert(key).second) return;
  hits.push_back(SweepHit{
   surface,
   fileRef,
   joined,
   compactSnippet(textAt1),
   !textAt4.empty() && textAt1 != textAt4
  });
 }
};

unsigned maskForCount(int n) {
 return n <= 0 ? 0u : (n >= 12 ? 4095u : ((1u << static_cast<unsigned>(n)) - 1u));
}

} // namespace

int main() {
 Sweeper sw;
 const int kCounts[5] = {1, 2, 3, 4, 12};

 // 1. Opening arrival pages + counter script + options/responses
 {
  for (int p = 0; p < kArrivalPages; ++p) {
   sw.check("opening.arrival[" + std::to_string(p) + "]", "gameplay/opening.h:45-49", kArrivalStory[static_cast<std::size_t>(p)]);
  }
  for (int i = 0; i < kOpeningLineCount; ++i) {
   MarketOpening o;
   o.stage = OpeningStage::Dialogue;
   o.line = i;
   o.firstChoice = 0;
   o.secondChoice = 0;
   sw.check("opening.script[" + std::to_string(i) + "]",
            "gameplay/opening.h:" + std::to_string(26 + i),
            openingText(o));
  }
  for (int i = 0; i < 4; ++i) {
   sw.check("opening.firstResp[" + std::to_string(i) + "]", "gameplay/opening.h:37", kOpeningFirstResponses[static_cast<std::size_t>(i)]);
  }
  for (int i = 0; i < 3; ++i) {
   sw.check("opening.secondResp[" + std::to_string(i) + "]", "gameplay/opening.h:39", kOpeningSecondResponses[static_cast<std::size_t>(i)]);
  }
 }

 // 2. Session guide, objective lines, wipe retry, retreat, Susano wake, worldText, mapText
 {
  auto s1 = std::make_unique<Session>();
  auto s4 = std::make_unique<Session>();
  for (auto* sp : {s1.get(), s4.get()}) {
   sp->opening = MarketOpening::afterOrder();
   sp->progress.openingVictory = true;
   sp->progress.genoGreeted = true;
   sp->world.enter(sp == s1.get() ? maskForCount(1) : maskForCount(4));
  }

  // Test across all 12 areas at counts 1, 2, 3, 4, 12
  for (int a = 0; a < kWorldAreas; ++a) {
   const auto area = static_cast<AreaId>(a);
   std::string texts[5];
   for (int ci = 0; ci < 5; ++ci) {
    auto s = std::make_unique<Session>();
    s->opening = MarketOpening::afterOrder();
    s->progress.openingVictory = true;
    s->world.enter(maskForCount(kCounts[ci]));
    s->world.area = area;
    texts[ci] = s->explorationGuideText(maskForCount(kCounts[ci]));
   }
   sw.check("session.guide[" + areaShortName(area) + "]", "gameplay/world.h:1087-1165 / session.h:1897", texts[0], texts[3]);

   // Also check worldText directly (footer line 1157!)
   DistrictWorld w1, w4;
   w1.enter(maskForCount(1)); w1.area = area;
   w4.enter(maskForCount(4)); w4.area = area;
   sw.check("world.worldText[" + areaShortName(area) + "]", "gameplay/world.h:1157",
            worldText(w1, maskForCount(1)), worldText(w4, maskForCount(4)));
  }

  // Objective lines in Recovery, NextSeal, GoldenRematch, Convergence, DomainCharge, SusanoGate
  {
   auto s = std::make_unique<Session>();
   s->opening = MarketOpening::afterOrder();
   s->progress.defeats = 1;
   s->world.enter(1u);
   sw.check("session.goal[Recovery/Market]", "gameplay/session.h:781-865", s->explorationGoal());
   s->world.area = AreaId::SouthbridgeStreet;
   sw.check("session.goal[Recovery/Southbridge]", "gameplay/session.h:816-833", s->explorationGoal());
   s->missInterior.sequenceComplete = true;
   sw.check("session.goal[Recovery/Done]", "gameplay/session.h:803-815", s->explorationGoal());
  }

  // Regional wipe retry line
  {
   auto s = std::make_unique<Session>();
   s->opening = MarketOpening::afterOrder();
   s->progress.openingVictory = true;
   s->world.enter(1u);
   s->world.area = AreaId::Canal;
   s->bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered = true;
   s->regionalWipeRetry = BossId::KettleWarden;
   s->regionalWipeRetryArea = AreaId::Canal;
   sw.check("session.regionalWipeRetry", "gameplay/session.h:1402", s->explorationGuideText(1u));
  }

  // Retreat to Market ambient text
  {
   auto s = std::make_unique<Session>();
   s->opening = MarketOpening::afterOrder();
   s->progress.openingVictory = true;
   s->progress.result = RunResult::Victory;
   s->world.enter(1u);
   s->world.area = AreaId::Canal;
   s->retreatToMarket(1u);
   sw.check("session.retreatToMarket", "gameplay/session.h:3897", s->ambientText);
  }

  // Map text & pause menu & journal
  {
   auto s = std::make_unique<Session>();
   s->opening = MarketOpening::afterOrder();
   s->progress.openingVictory = true;
   s->world.enter(1u);
   sw.check("world_map.mapText", "gameplay/world_map.h:432", mapText(s->world, s->bossProgress, s->map.destination));
   sw.check("pause_menu.characterText", "gameplay/pause_menu.h:30", characterText(s->levels, s->loadouts, s->mastery, false));
   sw.check("pause_menu.questJournalText", "gameplay/pause_menu.h:566", questJournalText(s->quests));
  }
 }

 // 3. Roster NPCs (worcester_npcs.h), walk-up speakers, Southbridge NPCs, Ramen Shops
 {
  NpcRoster roster;
  for (int i = 0; i < kNpcCount; ++i) {
   const auto id = static_cast<NpcId>(i);
   for (int l = 0; l < 4; ++l) {
    sw.check("npcs.talk[" + std::string(npcDef(id).idStr) + "#" + std::to_string(l) + "]",
             "gameplay/worcester_npcs.h:" + std::to_string(41 + i * 2),
             roster.talk(id));
   }
  }
  for (int s = 0; s < kWalkupSpeakerCount; ++s) {
   for (int l = 0; l < 4; ++l) {
    WalkupState ws;
    for (int k = 0; k <= l; ++k) {
     const std::string line = ws.talk(s, false);
     if (k == l) sw.check("walkups.talk[" + std::to_string(s) + "#" + std::to_string(l) + "]",
                          "gameplay/area_dialogue*.h", line);
    }
    WalkupState wsLib;
    for (int k = 0; k <= l; ++k) {
     const std::string line = wsLib.talk(s, true);
     if (k == l) sw.check("walkups.talkLib[" + std::to_string(s) + "#" + std::to_string(l) + "]",
                          "gameplay/area_dialogue*.h", line);
    }
   }
  }
  SouthbridgeNpcs sb;
  for (int i = 0; i < kSouthbridgeNpcCount; ++i) {
   const auto id = static_cast<SouthbridgeNpcId>(i);
   for (int l = 0; l < 4; ++l) {
    sw.check("southbridgeNpcs.talk[" + std::to_string(i) + "#" + std::to_string(l) + "]",
             "gameplay/southbridge_npcs.h", sb.talk(id));
   }
  }
  for (int i = 0; i < kDistrictShopCount; ++i) {
   sw.check("ramen_shops[" + std::to_string(i) + "]", "gameplay/ramen_shops.h:" + std::to_string(27 + i * 4),
            kDistrictRamenShops[static_cast<std::size_t>(i)].chefLine);
  }
 }

 // 4. All 13 Landmark Scenes at counts 1 and 4 across every step!
 {
  auto sweepLandmark = [&](const std::string& name, const std::string& file, int steps, auto fn) {
   for (int step = 0; step < steps; ++step) {
    const std::string t1 = fn(step, maskForCount(1));
    const std::string t4 = fn(step, maskForCount(4));
    sw.check("landmark." + name + "[" + std::to_string(step) + "]", file, t1, t4);
   }
  };
  sweepLandmark("AntiquarianSociety", "gameplay/antiquarian_society.h:90-106", AntiquarianSociety::stepCount(),
   [](int st, unsigned p) { AntiquarianSociety x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
  sweepLandmark("BancroftTower", "gameplay/bancroft_tower.h:92-108", BancroftTower::stepCount(),
   [](int st, unsigned p) { BancroftTower x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
  sweepLandmark("BlackstoneCanal", "gameplay/blackstone_canal.h:90-106", BlackstoneCanal::stepCount(),
   [](int st, unsigned p) { BlackstoneCanal x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
  sweepLandmark("GreenHillPark", "gameplay/green_hill_park.h:88-104", GreenHillPark::stepCount(),
   [](int st, unsigned p) { GreenHillPark x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
  sweepLandmark("HurricaneBettysExterior", "gameplay/hurricane_bettys_exterior.h:68-83", HurricaneBettysExterior::stepCount(),
   [](int st, unsigned p) { HurricaneBettysExterior x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
  sweepLandmark("HurricaneBettysInterior", "gameplay/hurricane_bettys_interior.h:70-85", HurricaneBettysInterior::stepCount(),
   [](int st, unsigned p) { HurricaneBettysInterior x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
  sweepLandmark("MechanicsHall", "gameplay/mechanics_hall.h:87-103", MechanicsHall::stepCount(),
   [](int st, unsigned p) { MechanicsHall x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
  sweepLandmark("MissRamenExterior", "gameplay/miss_ramen_exterior.h:69-83", MissRamenExterior::stepCount(),
   [](int st, unsigned p) { MissRamenExterior x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
  sweepLandmark("MissRamenInterior", "gameplay/miss_ramen_interior.h:184-198", MissRamenInterior::stepCount(),
   [](int st, unsigned p) { MissRamenInterior x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
  sweepLandmark("TotalityWall", "gameplay/totality_wall.h:66-81", TotalityWall::stepCount(),
   [](int st, unsigned p) { TotalityWall x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
  sweepLandmark("TurtleBoy", "gameplay/turtle_boy.h:47-62", TurtleBoy::stepCount(),
   [](int st, unsigned p) { TurtleBoy x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
  sweepLandmark("UnionStation", "gameplay/union_station.h:79-95", UnionStation::stepCount(),
   [](int st, unsigned p) { UnionStation x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
  sweepLandmark("WorcesterCommon", "gameplay/worcester_common.h:76-92", WorcesterCommon::stepCount(),
   [](int st, unsigned p) { WorcesterCommon x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
 }

 // 5. Moves Tutorial (all 20 lessons + Done) & Practice Rooster (all 5 steps + intro/outro)
 {
  MovesTutorial mt;
  Arena a(false);
  mt.begin(1u, a);
  for (int l = 0; l <= kTutorialLessonCount; ++l) {
   mt.lesson = static_cast<TutorialLesson>(l);
   if (mt.lesson == TutorialLesson::Revive) mt.setupPartner(a, 1u, true);
   else if (mt.lesson == TutorialLesson::Cure) mt.setupPartner(a, 1u, false);
   else mt.clearPartner(a);
   sw.check("moves_tutorial[" + std::to_string(l) + "]", "gameplay/moves_tutorial.h:421-474", tutorialText(mt));
  }

  PracticeRoosterTutorial pr;
  pr.start();
  sw.check("tutorial_boss.intro", "gameplay/tutorial_boss.h:47", PracticeRoosterTutorial::introLine());
  sw.check("tutorial_boss.outro", "gameplay/tutorial_boss.h:50", PracticeRoosterTutorial::outroLine());
  for (int st = 0; st < 5; ++st) {
   pr.step = static_cast<TutorialStep>(st);
   sw.check("tutorial_boss.step[" + std::to_string(st) + "]", "gameplay/tutorial_boss.h:69-87",
            pr.promptText(1), pr.promptText(4));
  }
 }

 // 6. Boss dialogue (all 19 intros/outros), Boss Suite results, Cinematics, Convergence
 {
  for (int i = 0; i < kBossCount; ++i) {
   const auto id = static_cast<BossId>(i);
   sw.check("boss_dialogue.intro[" + bossShortName(id) + "]", "gameplay/boss_dialogue.h", bossIntroLine(id));
   sw.check("boss_dialogue.outro[" + bossShortName(id) + "]", "gameplay/boss_dialogue.h", bossOutroLine(id));
  }
  {
   BossSuite bs;
   bs.active = true;
   bs.screen = SuiteScreen::Results;
   bs.resultVictory = false;
   bs.resultTicks = 600;
   bs.resultBoss = BossId::KettleWarden;
   bs.resultPartySize = 1;
   const std::string r1 = bs.resultsText();
   bs.resultPartySize = 4;
   const std::string r4 = bs.resultsText();
   sw.check("boss_suite.results[loss]", "gameplay/boss_suite.h:396", r1, r4);
   bs.resultVictory = true;
   bs.resultPartySize = 1;
   sw.check("boss_suite.results[win]", "gameplay/boss_suite.h:395", bs.resultsText());
  }
  for (const auto& def : kCinematicDefs) {
   QteSequence q;
   q.begin(def.prompts, def.promptCount, true);
   q.state = QteState::AwaitingInput;
   sw.check("cinematic.display[" + std::string(def.id) + "]", "gameplay/cinematic.h:244-280", cinematicDisplay(q, def));
  }
  for (int b = 0; b < 7; ++b) {
   sw.check("convergence.bowl[" + std::to_string(b) + "]", "gameplay/convergence.h:43-53", Convergence::beatText(b));
  }
 }

 // 7. Cooking, Cats, Soy, Restaurant, Festival, Fortune, WinterRomance, QuestRecords
 {
  Cooking ck;
  auto sForLoadout = std::make_unique<Session>();
  ck.openCooking(sForLoadout->loadouts, 1u, 0);
  sw.check("cooking.stage0", "gameplay/cooking.h:354-370", cookingText(ck, 1u), cookingText(ck, 15u));

  MarketCat cat;
  cat.menuOpen = true;
  cat.adopter = 0;
  Narrative story;
  sw.check("cats.catText", "gameplay/cats.h:119-135", catText(cat, story, 1u), catText(cat, story, 15u));
  sw.check("cats.Adopted", "gameplay/cats.h:114", catResultText(CatResult::Adopted));
  sw.check("cats.AlreadyHome", "gameplay/cats.h:115", catResultText(CatResult::AlreadyHome));
  {
   auto sv = std::make_unique<Session>();
   sv->cat.menuOpen = true;
   sv->cat.adopter = 0;
   sw.check("voice_text.voiceCatText", "gameplay/voice_text.h:391", voiceCatText(*sv, 1u), voiceCatText(*sv, 15u));
  }

  for (std::size_t i = 0; i < kSoy.size(); ++i) {
   sw.check("soy.effect[" + std::string(kSoy[i].name) + "]", "gameplay/soy.h", kSoy[i].effect);
  }

  FestivalModal fest;
  fest.begin(FestivalStage::Hub);
  sw.check("festival.hub", "gameplay/festival.h:149", fest.text());

  for (int p = 0; p < 3; ++p) {
   FortuneEncounter fe = FortuneEncounter::mainStory();
   fe.page = p;
   sw.check("fortune.page[" + std::to_string(p) + "]", "gameplay/fortune.h:33", fortuneText(fe));
  }

  for (const auto& st : kQuestStages) {
   if (st.label) sw.check("quest_stage.label", "gameplay/quest_records.h", st.label);
   if (st.text) sw.check("quest_stage.text", "gameplay/quest_records.h", st.text);
   if (st.objectiveText) sw.check("quest_stage.objective", "gameplay/quest_records.h", st.objectiveText);
   if (st.completionText) sw.check("quest_stage.completion", "gameplay/quest_records.h", st.completionText);
  }
  for (const auto& opt : kQuestOptions) {
   if (opt.result) sw.check("quest_option.result", "gameplay/quest_records.h", opt.result);
  }
  for (const auto& rec : kQuestRecords) {
   if (rec.description) sw.check("quest_record.desc[" + std::string(rec.id) + "]", "gameplay/quest_records.h", rec.description);
   if (rec.objectiveTemplate) sw.check("quest_record.obj[" + std::string(rec.id) + "]", "gameplay/quest_records.h", rec.objectiveTemplate);
  }
 }

 // 8. NPC TPU Brain 512-entry canonical dialogue bank
 {
  for (int i = 0; i < kNpcBrainDialogueCount; ++i) {
   sw.check("npc_tpu_brain_vocab[" + std::to_string(i) + "]",
            "gameplay/npc_tpu_brain_vocab.h:" + std::to_string(19 + i),
            kNpcBrainDialogueEntries[static_cast<std::size_t>(i)].text);
  }
 }

 std::cout << "=== PLAY-SOLO-1 PHASE 0: PARTY-ADDRESS TEXT SWEEP ===\n";
 std::cout << "Total count-1 strings inspected: " << sw.totalRenderedCount1 << "\n";
 std::cout << "Total flagged hits at count 1:   " << sw.hits.size() << "\n\n";
 for (std::size_t i = 0; i < sw.hits.size(); ++i) {
  const auto& h = sw.hits[i];
  std::cout << "[" << (i + 1) << "] " << h.surface << " (" << h.fileRef << ")\n"
            << "    Matched: [" << h.phrase << "] | varies1vs4=" << (h.variesWithPartySize ? "YES" : "NO") << "\n"
            << "    Text:    " << h.line << "\n";
 }
 return 0;
}
