// PLAY-SOLO-1 Phase 1 ctest gate:
//  1. Unit-tests gameplay/party_address.h at counts 1, 2, 3, 4, 12 + companions.
//  2. Sweeps all player-facing string surfaces at count 1, verifying ZERO
//     group-addressing defects and ZERO leaked template tokens at 1/2/3/4/12.
//  3. Verifies NPC TPU brain 512-line vocab party-agreement classifier.

#include "gameplay/session.h"
#include "gameplay/party_address.h"
#include "gameplay/npc_tpu_brain_vocab.h"
#include "gameplay/pause_menu.h"
#include "gameplay/voice_text.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include <vector>

using namespace ramen;

namespace {

int checks = 0;
void require(bool ok, const std::string& msg) {
 ++checks;
 if (!ok) {
  std::cerr << "FAIL: " << msg << "\n";
  std::exit(1);
 }
}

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

bool hasLeakedPartyToken(const std::string& s) {
 static const char* kTokens[] = {"{YOU}", "{YOU_CAP}", "{YOUR}", "{PARTY}", "{PARTY_CAP}", "{NAMES}", "{COUNT}", "{COOK}"};
 for (const char* t : kTokens) {
  if (s.find(t) != std::string::npos) return true;
 }
 return false;
}

// Strict group-addressing phrases that must NEVER address a solo player.
static const std::vector<std::string> kStrictSoloForbidden = {
 "you all",
 "your party",
 "both of you",
 "you two",
 "teammate",
 "teammates",
 "the party",
 "party's",
 "whole party",
 "local party",
 "companion:",
 "you guys",
 "all of you",
};

// Phrases that can legitimately appear in 3rd-person world lore (e.g., Mira & Eli
// "together", "Four friends meet at the counter", "shortcut everyone takes",
// "June cooks at Miss Ramen"), checked separately so any NEW occurrence outside
// known 3rd-person lore is caught.
static const std::vector<std::string> kContextPhrases = {
 "together",
 "friends",
 "everyone",
 "cooks",
};

bool isKnownThirdPersonLore(const std::string& surface, const std::string& text) {
 if (surface.rfind("quest_", 0) == 0) return true;
 if (surface == "festival.hub") return true;
 if (surface == "npcs.talk[geno#2]") return true;
 if (text.find("shortcut everyone takes") != std::string::npos) return true;
 if (text.find("holds it all together") != std::string::npos) return true;
 if (text.find("Hold {Guard} and {Confirm} together") != std::string::npos) return true;
 if (surface == "npc_tpu_brain_vocab[34]") return true;
 if (text.find("They were humble, those old cooks.") != std::string::npos) return true;
 if (text.find("A man who cooks for himself and others") != std::string::npos) return true;
 if (text.find("June cooks at Miss Ramen") != std::string::npos &&
     text.find("whole party") == std::string::npos) return true;
 return false;
}

unsigned maskForCount(int n) {
 return n <= 0 ? 0u : (n >= 12 ? 4095u : ((1u << static_cast<unsigned>(n)) - 1u));
}

struct SweepStats {
 int inspected{};
 std::vector<std::string> violations;

 void verifySolo(const std::string& surface, const std::string& text) {
  if (text.empty()) return;
  ++inspected;
  if (hasLeakedPartyToken(text)) {
   violations.push_back(surface + ": leaked unrendered party token -> " + text.substr(0, 120));
  }
  const std::string low = toLower(text);
  for (const auto& ph : kStrictSoloForbidden) {
   if (containsPhraseWordBounded(low, ph)) {
    violations.push_back(surface + ": strict solo violation [" + ph + "] -> " + text.substr(0, 140));
   }
  }
  if (!isKnownThirdPersonLore(surface, text)) {
   for (const auto& ph : kContextPhrases) {
    if (containsPhraseWordBounded(low, ph)) {
     violations.push_back(surface + ": context solo violation [" + ph + "] -> " + text.substr(0, 140));
    }
   }
  }
 }

 void verifyNoTokenLeak(const std::string& surface, const std::string& text) {
  if (hasLeakedPartyToken(text)) {
   violations.push_back(surface + ": leaked unrendered party token -> " + text.substr(0, 120));
  }
 }
};

} // namespace

int main() {
 // --- Part 1: Unit tests for gameplay/party_address.h ---
 {
  const auto v1 = makePartyView(maskForCount(1));
  require(v1.humans == 1 && v1.companions == 0 && v1.total() == 1 && v1.solo(), "v1 counts");
  require(you(v1) == "you" && youCap(v1) == "You", "v1 you");
  require(partyPhrase(v1) == "you" && partyPhraseCap(v1) == "You", "v1 partyPhrase");
  require(namesOf(v1) == "June", "v1 namesOf");
  require(cookWord(v1) == "cook", "v1 cookWord");
  require(partyCompanionLabel(v1, 0).empty(), "v1 has no companion label");
  require(renderPartyTemplate("{YOU_CAP} look hungry, {COOK}.", v1) == "You look hungry, cook.", "v1 template");

  const auto v2 = makePartyView(maskForCount(2));
  require(v2.total() == 2 && !v2.solo(), "v2 counts");
  require(you(v2) == "you two" && partyPhrase(v2) == "you two", "v2 you two");
  require(namesOf(v2) == "June and Theo", "v2 namesOf");
  require(partyCompanionLabel(v2, 0) == "PLAYER 2", "v2 human companion label");

  const auto v3 = makePartyView(maskForCount(3));
  require(partyPhrase(v3) == "the three of you", "v3 partyPhrase");
  require(namesOf(v3) == "June, Theo and Wren", "v3 namesOf");
  require(youCap(v3) == "You all", "v3 youCap");

  const auto v4 = makePartyView(maskForCount(4));
  require(partyPhrase(v4) == "the four of you", "v4 partyPhrase");
  require(countWord(v4.total()) == std::string("four"), "v4 countWord");

  const auto v12 = makePartyView(maskForCount(12));
  require(v12.total() == 12 && partyPhrase(v12) == "all twelve of you", "v12 partyPhrase");
  require(countWord(v12.total()) == std::string("twelve"), "v12 countWord");

  // 1 human + 2 companions (Theo & Wren in slots 1 & 2)
  const auto vc = makePartyView(1u, (1u << 1) | (1u << 2));
  require(vc.humans == 1 && vc.companions == 2 && vc.total() == 3 && vc.hasCompanions(), "companion PartyView counts");
  require(namesOf(vc, true) == "June, Theo and Wren", "companion namesOf included");
  require(namesOf(vc, false) == "June", "companion namesOf humans only");
  require(partyCompanionLabel(vc, 0) == "Theo", "companion speaker label uses name");

  // NPC TPU brain party-agreement filter
  require(npcBrainLinePartyAgrees("The usual.", 1), "neutral line agrees solo");
  require(!npcBrainLinePartyAgrees("You all look hungry.", 1), "group line rejected solo");
  require(npcBrainLinePartyAgrees("You all look hungry.", 3), "group line allowed at 3");
  require(!npcBrainLinePartyAgrees("Your party is welcome here.", 1), "your party rejected solo");
  for (int i = 0; i < kNpcBrainDialogueCount; ++i) {
   require(npcBrainLinePartyAgrees(kNpcBrainDialogueEntries[static_cast<std::size_t>(i)].text, 1),
           "canonical vocab entry " + std::to_string(i) + " agrees solo");
  }
 }

 // --- Part 2: Full count-1/2/3/4/12 sweep across all player-facing surfaces ---
 SweepStats sw;
 const int kCounts[5] = {1, 2, 3, 4, 12};

 // 1. Opening + VoiceOpening across counts 1/2/3/4/12
 {
  for (int p = 0; p < kArrivalPages; ++p) sw.verifySolo("opening.arrival[" + std::to_string(p) + "]", kArrivalStory[static_cast<std::size_t>(p)]);
  for (int i = 0; i < kOpeningLineCount; ++i) {
   MarketOpening o;
   o.stage = OpeningStage::Dialogue;
   o.line = i;
   o.firstChoice = 0;
   o.secondChoice = 0;
   for (int n : kCounts) {
    const unsigned m = maskForCount(n);
    const std::string disp = openingText(o, m);
    const std::string spk = voiceOpeningText(o, false, m);
    sw.verifyNoTokenLeak("opening.disp[" + std::to_string(i) + "@" + std::to_string(n) + "]", disp);
    sw.verifyNoTokenLeak("opening.voice[" + std::to_string(i) + "@" + std::to_string(n) + "]", spk);
    if (n == 1) {
     sw.verifySolo("opening.script[" + std::to_string(i) + "]", disp);
     sw.verifySolo("opening.voice[" + std::to_string(i) + "]", spk);
    }
   }
  }
  // Verify exact opening party-true renderings
  {
   MarketOpening o; o.stage = OpeningStage::Dialogue; o.line = 4;
   require(openingText(o, maskForCount(1)).find("You look hungry. Make that two ajitama.") != std::string::npos, "opening line 4 solo");
   require(openingText(o, maskForCount(2)).find("You two look hungry. Make that two ajitama.") != std::string::npos, "opening line 4 duo");
   require(openingText(o, maskForCount(4)).find("You all look hungry. Make that two ajitama.") != std::string::npos, "opening line 4 quad");
  }
 }

 // 2. Session guide, worldText, objective lines, wipe retry, retreat, Susano wake, map/pause/journal
 {
  for (int a = 0; a < kWorldAreas; ++a) {
   const auto area = static_cast<AreaId>(a);
   auto s = std::make_unique<Session>();
   s->opening = MarketOpening::afterOrder();
   s->progress.openingVictory = true;
   s->world.enter(1u);
   s->world.area = area;
   sw.verifySolo("session.guide[" + areaShortName(area) + "]", s->explorationGuideText(1u));
   sw.verifySolo("world.worldText[" + areaShortName(area) + "]", worldText(s->world, 1u));
  }
  {
   auto s = std::make_unique<Session>();
   s->opening = MarketOpening::afterOrder();
   s->progress.openingVictory = true;
   s->progress.result = RunResult::Victory;
   s->world.enter(1u);
   s->world.area = AreaId::Canal;
   s->bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered = true;
   s->regionalWipeRetry = BossId::KettleWarden;
   s->regionalWipeRetryArea = AreaId::Canal;
   sw.verifySolo("session.regionalWipeRetry", s->explorationGuideText(1u));
   require(s->regionalWipeRetryLine(1u).find("You fell to") != std::string::npos, "solo wipe retry says You fell");
   require(s->regionalWipeRetryLine(15u).find("The party fell to") != std::string::npos, "multi wipe retry says The party fell");

   s->retreatToMarket(1u);
   sw.verifySolo("session.retreatToMarket", s->ambientText);
   require(s->ambientText == "You return to the Worcester Public Market.", "solo retreat text");
  }
  {
   auto s = std::make_unique<Session>();
   s->opening = MarketOpening::afterOrder();
   s->progress.openingVictory = true;
   s->world.enter(1u);
   sw.verifySolo("world_map.mapText", mapText(s->world, s->bossProgress, s->map.destination));
   sw.verifySolo("pause_menu.characterText", characterText(s->levels, s->loadouts, s->mastery, false));
   sw.verifySolo("pause_menu.questJournalText", questJournalText(s->quests));
  }
 }

 // 3. NPCs, walk-ups, Southbridge, Ramen shops
 {
  NpcRoster roster;
  for (int i = 0; i < kNpcCount; ++i) {
   const auto id = static_cast<NpcId>(i);
   for (int l = 0; l < 4; ++l) {
    sw.verifySolo("npcs.talk[" + std::string(npcDef(id).idStr) + "#" + std::to_string(l) + "]", roster.talk(id));
   }
  }
  for (int s = 0; s < kWalkupSpeakerCount; ++s) {
   WalkupState ws, wsLib;
   for (int l = 0; l < 4; ++l) {
    sw.verifySolo("walkups.talk[" + std::to_string(s) + "#" + std::to_string(l) + "]", ws.talk(s, false));
    sw.verifySolo("walkups.talkLib[" + std::to_string(s) + "#" + std::to_string(l) + "]", wsLib.talk(s, true));
   }
  }
  SouthbridgeNpcs sb;
  for (int i = 0; i < kSouthbridgeNpcCount; ++i) {
   for (int l = 0; l < 4; ++l) {
    sw.verifySolo("southbridgeNpcs.talk[" + std::to_string(i) + "#" + std::to_string(l) + "]", sb.talk(static_cast<SouthbridgeNpcId>(i)));
   }
  }
  for (int i = 0; i < kDistrictShopCount; ++i) {
   sw.verifySolo("ramen_shops[" + std::to_string(i) + "]", kDistrictRamenShops[static_cast<std::size_t>(i)].chefLine);
  }
 }

 // 4. All 13 Landmark Scenes at count 1 and count 4
 {
  auto sweepLandmark = [&](const std::string& name, int steps, auto fn) {
   for (int st = 0; st < steps; ++st) {
    sw.verifySolo("landmark." + name + "[" + std::to_string(st) + "]", fn(st, 1u));
    const std::string t4 = fn(st, 15u);
    require(t4.find("COMPANION:") == std::string::npos, name + " step " + std::to_string(st) + " uses real player label, never literal COMPANION:");
   }
  };
  sweepLandmark("AntiquarianSociety", AntiquarianSociety::stepCount(), [](int st, unsigned p) { AntiquarianSociety x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
  sweepLandmark("BancroftTower", BancroftTower::stepCount(), [](int st, unsigned p) { BancroftTower x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
  sweepLandmark("BlackstoneCanal", BlackstoneCanal::stepCount(), [](int st, unsigned p) { BlackstoneCanal x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
  sweepLandmark("GreenHillPark", GreenHillPark::stepCount(), [](int st, unsigned p) { GreenHillPark x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
  sweepLandmark("HurricaneBettysExterior", HurricaneBettysExterior::stepCount(), [](int st, unsigned p) { HurricaneBettysExterior x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
  sweepLandmark("HurricaneBettysInterior", HurricaneBettysInterior::stepCount(), [](int st, unsigned p) { HurricaneBettysInterior x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
  sweepLandmark("MechanicsHall", MechanicsHall::stepCount(), [](int st, unsigned p) { MechanicsHall x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
  sweepLandmark("MissRamenExterior", MissRamenExterior::stepCount(), [](int st, unsigned p) { MissRamenExterior x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
  sweepLandmark("MissRamenInterior", MissRamenInterior::stepCount(), [](int st, unsigned p) { MissRamenInterior x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
  sweepLandmark("TotalityWall", TotalityWall::stepCount(), [](int st, unsigned p) { TotalityWall x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
  sweepLandmark("TurtleBoy", TurtleBoy::stepCount(), [](int st, unsigned p) { TurtleBoy x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
  sweepLandmark("UnionStation", UnionStation::stepCount(), [](int st, unsigned p) { UnionStation x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
  sweepLandmark("WorcesterCommon", WorcesterCommon::stepCount(), [](int st, unsigned p) { WorcesterCommon x; x.active = true; x.activePlayer = 0; x.step = st; return x.text(p); });
 }

 // 5. Moves tutorial & Practice Rooster
 {
  MovesTutorial mt;
  Arena a(false);
  mt.begin(1u, a);
  for (int l = 0; l <= kTutorialLessonCount; ++l) {
   mt.lesson = static_cast<TutorialLesson>(l);
   if (mt.lesson == TutorialLesson::Revive) mt.setupPartner(a, 1u); // lesson==Revive sets partner downed
   else if (mt.lesson == TutorialLesson::Cure) mt.setupPartner(a, 1u); // lesson==Cure sets partner poisoned
   else mt.clearPartner(a);
   sw.verifySolo("moves_tutorial[" + std::to_string(l) + "]", tutorialText(mt, 1u, false));
  }
  PracticeRoosterTutorial pr;
  pr.start();
  sw.verifySolo("tutorial_boss.intro", PracticeRoosterTutorial::introLine());
  sw.verifySolo("tutorial_boss.outro", PracticeRoosterTutorial::outroLine());
  for (int st = 0; st < 5; ++st) {
   pr.step = static_cast<TutorialStep>(st);
   sw.verifySolo("tutorial_boss.step[" + std::to_string(st) + "]", pr.promptText(1));
  }
 }

 // 6. Boss dialogues (counts 1/2/4/12), Boss Suite, Cinematics, Convergence
 {
  for (int i = 0; i < kBossCount; ++i) {
   const auto id = static_cast<BossId>(i);
   for (int n : kCounts) {
    const auto view = makePartyView(maskForCount(n));
    const std::string in = bossIntroFor(id, view);
    const std::string out = bossOutroFor(id, view);
    sw.verifyNoTokenLeak("boss_dialogue.intro@" + std::to_string(n), in);
    sw.verifyNoTokenLeak("boss_dialogue.outro@" + std::to_string(n), out);
    if (n == 1) {
     sw.verifySolo("boss_dialogue.intro[" + bossShortName(id) + "]", in);
     sw.verifySolo("boss_dialogue.outro[" + bossShortName(id) + "]", out);
    }
   }
  }
  {
   BossSuite bs;
   bs.active = true;
   bs.screen = SuiteScreen::Results;
   bs.resultVictory = false;
   bs.resultTicks = 600;
   bs.resultBoss = BossId::KettleWarden;
   bs.resultPartySize = 1;
   sw.verifySolo("boss_suite.results[loss]", bs.resultsText());
   require(bs.resultsText().find("You fell at") != std::string::npos, "BossSuite solo loss says You fell");
   bs.resultPartySize = 4;
   require(bs.resultsText().find("The party fell at") != std::string::npos, "BossSuite multi loss says The party fell");
  }
  for (const auto& def : kCinematicDefs) {
   QteSequence q;
   q.begin(def.prompts, def.promptCount, true);
   q.state = QteState::AwaitingInput;
   sw.verifySolo("cinematic.display[" + std::string(def.id) + "]", cinematicDisplay(q, def, 1u));
  }
  for (int b = 0; b < 7; ++b) {
   sw.verifySolo("convergence.bowl[" + std::to_string(b) + "]", Convergence::beatText(b));
  }
 }

 // 7. Cooking, Cats, VoiceCat, Soy, Festival, Fortune, QuestRecords, TPU Vocab
 {
  auto s = std::make_unique<Session>();
  Cooking ck;
  ck.openCooking(s->loadouts, 1u, 0);
  sw.verifySolo("cooking.stage0", cookingText(ck, 1u));

  MarketCat cat;
  cat.menuOpen = true;
  cat.adopter = 0;
  Narrative story;
  sw.verifySolo("cats.catText", catText(cat, story, 1u));
  sw.verifySolo("cats.Adopted", catResultText(CatResult::Adopted));
  sw.verifySolo("cats.AlreadyHome", catResultText(CatResult::AlreadyHome));
  s->cat.menuOpen = true;
  s->cat.adopter = 0;
  sw.verifySolo("voice_text.voiceCatText", voiceCatText(*s, 1u));

  for (std::size_t i = 0; i < kSoy.size(); ++i) sw.verifySolo("soy.effect[" + std::string(kSoy[i].name) + "]", kSoy[i].effect);
  FestivalModal fest; fest.begin(FestivalStage::Hub); sw.verifySolo("festival.hub", fest.text());
  for (int p = 0; p < 3; ++p) { FortuneEncounter fe = FortuneEncounter::mainStory(); fe.page = p; sw.verifySolo("fortune.page[" + std::to_string(p) + "]", fortuneText(fe)); }
  for (const auto& st : kQuestStages) {
   if (st.label) sw.verifySolo("quest_stage.label", st.label);
   if (st.text) sw.verifySolo("quest_stage.text", st.text);
   if (st.objectiveText) sw.verifySolo("quest_stage.objective", st.objectiveText);
   if (st.completionText) sw.verifySolo("quest_stage.completion", st.completionText);
  }
  for (const auto& opt : kQuestOptions) if (opt.result) sw.verifySolo("quest_option.result", opt.result);
  for (const auto& rec : kQuestRecords) {
   if (rec.description) sw.verifySolo("quest_record.desc[" + std::string(rec.id) + "]", rec.description);
   if (rec.objectiveTemplate) sw.verifySolo("quest_record.obj[" + std::string(rec.id) + "]", rec.objectiveTemplate);
  }
  for (int i = 0; i < kNpcBrainDialogueCount; ++i) {
   sw.verifySolo("npc_tpu_brain_vocab[" + std::to_string(i) + "]", kNpcBrainDialogueEntries[static_cast<std::size_t>(i)].text);
  }
 }

 if (!sw.violations.empty()) {
  std::cerr << "FAIL: " << sw.violations.size() << " party-address violations at count 1:\n";
  for (const auto& v : sw.violations) std::cerr << "  - " << v << "\n";
  return 1;
 }
 std::cout << "party_text_sweep: " << checks << " unit checks + " << sw.inspected
           << " count-1 strings verified (0 group-address violations, 0 token leaks) PASS\n";
 return 0;
}
