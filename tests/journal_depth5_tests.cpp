// Journal depth pass 5: cursor/journal agreement and corrupt state.
// Gaps on main: the Java target parser capped area at 9 although
// Wave 2 added areas 10 and 11, so a Shrewsbury/Elm Park entry
// vanished from the cursor list and every later cursor row pointed
// at the wrong journal title; a corrupt lifecycle (stage byte past
// 3) rendered a blank-glyph entry leaking where/reward lines while
// its target line carried the corrupt lifecycle the parser drops,
// the same cursor mismatch; a corrupt campaign recovery area was
// emitted verbatim (and shifted the visited mask out of range);
// questRewardGrantState shifted 1u by unchecked reward ids; and
// wrapJournalText with width 0 never terminated.
#include "gameplay/pause_menu.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <string>

using namespace ramen;

static int gChecks = 0;
static void require(bool ok, const char* msg) {
 ++gChecks;
 if (!ok) {
  std::fprintf(stderr, "FAIL: %s\n", msg);
  std::exit(1);
 }
}
static bool has(const std::string& text, const std::string& needle) {
 return text.find(needle) != std::string::npos;
}
static int lines(const std::string& text) {
 int n = 0;
 for (char c : text) if (c == '\n') ++n;
 return n;
}

struct Fixture {
 QuestLog log;
 Narrative narrative;
 HospitalVisitor hospital;
 FortuneEncounter fortune;
 WinterRomance winter;
 DistrictWorld world;
 BossProgress bosses;
 QuestJournalContext ctx() {
  return QuestJournalContext{
      QuestDerivationInputs{log, narrative, hospital, fortune, winter, world},
      &bosses, nullptr, nullptr, true, -1, false, AreaId::Count, ""};
 }
};

int main() {
 // Corrupt lifecycle: hidden from journal text and target list
 // alike, so title lines and cursor lines stay in agreement and
 // nothing leaks. A valid entry beside it still shows.
 {
  Fixture f;
  f.log.stages[0] = 99;
  f.log.discover(1);
  auto ctx = f.ctx();
  const std::string text = questJournalText(ctx);
  const std::string targets = questJournalTargetsText(ctx);
  require(!has(text, "[ ]"), "corrupt lifecycle renders no blank-glyph entry");
  require(lines(targets) == 1, "corrupt lifecycle emits no target line");
  require(has(targets, "1,1,"), "valid entry still emits its target line");
  require(has(text, "Complete: 0/1 known"), "corrupt lifecycle stays out of the known count");
 }
 // Corrupt campaign recovery area: emitted as no area, visited 0,
 // never verbatim; a Wave 2 area (10/11) is emitted as itself.
 {
  Fixture f;
  auto ctx = f.ctx();
  ctx.recoveryActive = true;
  ctx.recoveryArea = static_cast<AreaId>(99);
  require(questJournalTargetsText(ctx) == "-1,2,-1,0\n",
          "corrupt recovery area emits no area");
  ctx.recoveryArea = AreaId::ElmPark;
  f.world.visited |= (1u << static_cast<unsigned>(AreaId::ElmPark));
  require(questJournalTargetsText(ctx) == "-1,2,11,1\n",
          "Elm Park recovery area emits ordinal 11 visited");
  ctx.recoveryArea = AreaId::ShrewsburyStreet;
  require(questJournalTargetsText(ctx) == "-1,2,10,0\n",
          "Shrewsbury recovery area emits ordinal 10");
 }
 // Corrupt reward ids: grant state reads ungranted, no unchecked
 // shift, for every part.
 {
  Fixture f;
  CampaignProgress progress;
  std::array<PlayerLoadout, 12> loadouts{};
  auto ctx = f.ctx();
  ctx.progress = &progress;
  ctx.loadouts = &loadouts;
  const QuestReward corrupt{99, -2, 40, -7, 1000, 99};
  const auto g = questRewardGrantState(corrupt, ctx);
  require(!g.soy && !g.achievement && !g.bowl && !g.technique &&
              !g.ingredient && !g.seal,
          "corrupt reward ids read ungranted");
  const QuestReward valid{1, 0, 0, 0, 0, -1};
  progress.owned[0] |= (1u << 1);
  loadouts[0].ownedBowls |= 1u;
  loadouts[0].ownedTechniques |= 1u;
  loadouts[0].ownedIngredients |= 1u;
  f.log.unlockAchievement(0);
  const auto v = questRewardGrantState(valid, ctx);
  require(v.soy && v.achievement && v.bowl && v.technique && v.ingredient,
          "valid reward ids still read granted");
 }
 // Wrap width 0 terminates and keeps every character.
 {
  const std::string wrapped = wrapJournalText("abc def", "  ", 0);
  require(has(wrapped, "a") && has(wrapped, "f"),
          "zero-width wrap terminates keeping text");
  require(wrapJournalText("hello world", "    ", 140) == "    hello world",
          "normal wrap unchanged");
 }
 // Audit pins: campaign entry heads journal and targets together;
 // counts honest with a completed and an active quest.
 {
  Fixture f;
  f.log.discover(0); f.log.activate(0); f.log.complete(0, 1);
  f.log.discover(1); f.log.activate(1);
  auto ctx = f.ctx();
  ctx.recoveryActive = true;
  ctx.campaignTitle = "The fourteen seals";
  ctx.recoveryNext = "Next seal objective.";
  ctx.recoveryArea = AreaId::Market;
  const std::string text = questJournalText(ctx);
  const std::string targets = questJournalTargetsText(ctx);
  require(has(text, " [*] The fourteen seals (active)"),
          "campaign entry heads the journal");
  require(has(text, "Complete: 1/2 known, of 24 quests."),
          "journal count excludes the campaign entry");
  require(lines(targets) == 3, "targets carry campaign plus both quests");
  require(targets.rfind("-1,2,0,", 0) == 0, "campaign target line first");
 }
 std::printf("journal_depth5: %d checks passed\n", gChecks);
 return 0;
}
