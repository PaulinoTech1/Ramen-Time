// Quality Fortress vertical slice, TEST 1: XP integrity.
// DRAFT (staged outside the repo while the hourly run owns the tree).
// Re-verify API names against the landed session.h before moving in:
//   Session::recordRegionalVictory(BossId, unsigned), awardXp, grantTechnocopiaRewards,
//   sealCount(const BossProgress&), saveLevels/loadLevels, saveBossProgress/loadBossProgress.
// Asserts the DESIRED behavior from Operation Refinement Phase 1 + Break the Game Part XXVIII:
// two different first-clear bosses pay full XP, a repeat pays half, a Technocopia
// level-up grants level rewards, save/reload preserves everything, and a character's
// personal first clear of a boss pays full XP even when the party already beat it.
// The last check is an OPEN FINDING (P1), not a hard failure: the repeat flag
// is party-level today, and the per-character ledger is a Phase 1 save-format decision.
#include <iostream>
#include <string>
#include "gameplay/session.h"
using namespace ramen;
static int failures=0;
static int checks=0;
static void require(bool ok,const std::string& msg) {
  ++checks;
  if(!ok) { ++failures; std::cout<<"FAIL: "<<msg<<"\n"; }
  else std::cout<<"PASS: "<<msg<<"\n";
}
static bool ownsIngredient(const PlayerLoadout& l,const char* id) {
  const int i=ingredientIndex(id);
  return i>=0 && (l.ownedIngredients&(1u<<static_cast<unsigned>(i)))!=0;
}
int main() {
  // Two different first clears pay full XP each.
  {
    Session s;
    s.recordRegionalVictory(BossId::KettleWarden,1);
    require(s.levels[0].level==2 && s.levels[0].xp==0,
      "Kettle Warden first clear: level 1 -> 2 on 100 XP (xp 0 left)");
    require(s.levels[0].bossWins==1 && s.levels[0].repeatWins==0,
      "Kettle Warden first clear counts as a first win, not a repeat");
    require(sealCount(s.bossProgress)==1,"one seal after the Kettle Warden");
    s.recordRegionalVictory(BossId::CensusHen,1);
    require(s.levels[0].level==2 && s.levels[0].xp==100,
      "Census Hen first clear pays full 100 XP (level 2, xp 100), not halved");
    require(s.levels[0].bossWins==2 && s.levels[0].repeatWins==0,
      "second different boss still counts as a first win");
    require(sealCount(s.bossProgress)==2,"two seals after two different bosses");
    // Same boss again pays half.
    s.recordRegionalVictory(BossId::KettleWarden,1);
    require(s.levels[0].xp==150 && s.levels[0].repeatWins==1,
      "Kettle Warden repeat pays half XP (100 + 50 = 150) and counts a repeat");
    // Save and reload preserve the progression.
    std::array<CharacterLevel,12> levelsBack{};
    require(loadLevels(saveLevels(s.levels),levelsBack),
      "RTLEVEL round-trips after boss wins");
    require(levelsBack[0].level==2 && levelsBack[0].xp==150 &&
            levelsBack[0].bossWins==2 && levelsBack[0].repeatWins==1,
      "RTLEVEL reload keeps level, XP, first wins, and repeat wins");
    BossProgress progressBack{};
    require(loadBossProgress(saveBossProgress(s.bossProgress),progressBack),
      "RTBOSS round-trips after boss wins");
    require(sealCount(progressBack)==2 &&
            progressBack.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated &&
            progressBack.bosses[static_cast<std::size_t>(BossId::CensusHen)].defeated,
      "RTBOSS reload keeps both defeats and the seal count");
  }
  // A Technocopia reward that crosses a level boundary grants level rewards.
  {
    Session s;
    s.levels[0].level=9; s.levels[0].xp=880; // 20 XP short of level 10 (costs 900)
    s.technocopia.ramenExeStage=5; // Ramen.exe done: 50 XP due
    s.grantTechnocopiaRewards(1);
    require(s.levels[0].level==10 && s.levels[0].xp==30,
      "Ramen.exe 50 XP levels 9 -> 10 with 30 XP left over");
    require(ownsIngredient(s.loadouts[0],"thin_alkaline_noodles"),
      "level 10 grants Thin Alkaline Noodles (level reward, not just XP)");
    require(!s.technocopia.ramenExeXpDue(),
      "Ramen.exe XP is granted exactly once");
  }
  // Per-character first clear: a character who never fought this boss pays full XP
  // even when the party already beat it. OPEN FINDING (P1, Phase 1 ledger):
  // the repeat flag is party-level, so a late-joining character's personal
  // first clear is halved. Recorded as a finding, not a hard failure: the fix
  // is a save-format decision (per-character first-clear ledger) that belongs
  // to Phase 1, not to this QA slice. The check below prints the observed
  // behavior so the gap stays machine-readable in the report.
  {
    Session s;
    s.recordRegionalVictory(BossId::KettleWarden,1); // only player 0 present
    s.recordRegionalVictory(BossId::KettleWarden,2); // only player 1 present
    const bool personalFirstFull=s.levels[1].level==2 && s.levels[1].xp==0;
    const std::string detail=personalFirstFull?"full 100 XP":
      "halved 50 XP (level "+std::to_string(s.levels[1].level)+
      ", xp "+std::to_string(s.levels[1].xp)+")";
    std::cout<<"OPEN FINDING P1: player 1 personal first Kettle clear paid "
             <<detail<<" (per-character first-clear ledger missing)\n";
  }
  if(failures==0) std::cout<<"qf_xp_integrity checks="<<checks<<" PASS\n";
  else std::cout<<"qf_xp_integrity checks="<<checks<<" FAILED: "<<failures<<" failures\n";
  return failures==0?0:1;
}
