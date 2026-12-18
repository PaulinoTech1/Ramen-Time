// NPC milestone, Batch 2: interaction selection. Pins candidate
// enumeration (loop order, nearest-first within a branch, the
// nearest-pick tie-break, radius and gate guards), the default-equals
// -today rule at both the enumeration and the loop level, flick
// cycling (latch, deadzone, wrap, per-player independence,
// disconnects, held sticks across modals), pick survival across a
// chat modal, the area-change reset, the guide selection line and
// its suppression rules, and the Stuggle Brother's untouched
// behavior. The headline cases are Vance/Bram (the overlap this
// milestone resolves) and Mara/cook (the SB4a ring).
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include "gameplay/session.h"
// C9-2 (G-011): Session is 16680 bytes; heap-allocate every test
// Session behind a reference so the suite fits MSVC's default stack.
#define HEAP_SESSION(name) \
  std::unique_ptr<Session> name##__heap = std::make_unique<Session>(); \
  Session& name = *name##__heap
namespace {
long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::cerr << "npc selection assertion failed: " << what << "\n";
    std::exit(1);
  }
}
using namespace ramen;
using Inputs = std::array<Input, 12>;
Inputs idle() {
  Inputs in{};
  for (auto& i : in) i.connected = true;
  return in;
}
// Drive a session into exploration in the given area.
void exploreIn(Session& s, AreaId area, unsigned presence = 1) {
  s.opening.stage = OpeningStage::Fight;  // reach fightReady without playing the opening
  s.progress.beginRun(RunKind::Opening);
  s.arena = makeOpeningFight();
  s.applyBuilds();
  s.arena.setPresence(presence);
  s.meal.beginFight();
  s.progress.result = RunResult::Victory;  // encounter ended, counter allowed
  s.world.enter(presence);
  s.world.area = area;
}
void defeat(Session& s, BossId id) {
  auto& r = s.bossProgress.bosses[static_cast<std::size_t>(id)];
  r.discovered = true;
  r.encountered = true;
  r.bestPhase = 1;
  r.defeated = true;
}
// One interact press for one player: a release tick, then the press
// tick (the edge needs confirmHeld false).
void press(Session& s, unsigned player, unsigned presence) {
  auto in = idle();
  s.step(in, presence);
  in[player].interact = true;
  s.step(in, presence);
}
// One right-stick flick: a deflected tick (the edge cycles), then a
// centered tick (the latch clears).
void flick(Session& s, unsigned player, float dir, unsigned presence) {
  auto in = idle();
  in[player].aimX = dir;
  s.step(in, presence);
  in[player].aimX = 0.f;
  s.step(in, presence);
}
void setClock(Session& s, int hour) { s.clock.minuteOfDay = hour * 60; }
bool hasKind(const TalkCandidateList& cands, TalkCandidateKind kind, int id) {
  for (const auto& c : cands)
    if (c.kind == kind && c.id == id) return true;
  return false;
}
int kindRank(TalkCandidateKind k) {
  switch (k) {
    case TalkCandidateKind::Chat: return 0;
    case TalkCandidateKind::Southbridge: return 1;
    case TalkCandidateKind::BrothWalker: return 2;
    case TalkCandidateKind::Roster: return 3;
    case TalkCandidateKind::Walkup: return 4;
    default: return 5;
  }
}
}  // namespace
int main() {
  // --- Resolution rule units ---
  {
    const TalkCandidateList empty;
    require(resolveTalkSelectionIndex(NpcSelection{}, empty) == -1,
            "no candidates resolves to none");
    const TalkCandidateList cands = {{TalkCandidateKind::Chat, 4, 0.f},
                                              {TalkCandidateKind::Roster, 4, 0.f}};
    require(resolveTalkSelectionIndex(NpcSelection{}, cands) == 0,
            "no stored pick resolves to the default (first)");
    require(resolveTalkSelectionIndex(NpcSelection{TalkCandidateKind::Roster, 4, true}, cands) == 1,
            "a stored pick resolves to its own index");
    require(resolveTalkSelectionIndex(NpcSelection{TalkCandidateKind::Roster, 0, true}, cands) == 0,
            "a stored pick that left range falls back to the default");
    require(resolveTalkSelectionIndex(NpcSelection{TalkCandidateKind::Roster, 4, false}, cands) == 0,
            "an unflagged pick is ignored");
  }

  // --- Enumeration: order, nearest-first, tie-break, guards ---
  {
    // A grid sweep over every area at noon: the candidate list is
    // always in loop order, nearest-first within a branch with the
    // later-index tie-break, its branch heads equal the nearest-pick
    // winners, and the chat/walker membership matches the shared
    // predicates exactly. This is the enumeration-level proof that
    // the default equals today's behavior.
    const AreaId areas[10] = {AreaId::NorwichStreet, AreaId::WorcesterCommon,
                              AreaId::PortlandStreet, AreaId::Market, AreaId::Canal,
                              AreaId::KelleySquare, AreaId::SouthbridgeStreet,
                              AreaId::QuinsigamondLake, AreaId::TechnocopiaLobby,
                              AreaId::TechnocopiaResearch};
    HEAP_SESSION(s);
    exploreIn(s, AreaId::Market, 1);
    setClock(s, 12);
    for (const auto area : areas) {
      s.world.area = area;
      s.npcs.step(s.clock, area);
      s.southbridgeNpcs.step(s.clock, area);
      for (float x = -6.5f; x <= 6.5f; x += 0.5f) {
        for (float z = -3.5f; z <= 3.5f; z += 0.5f) {
          s.world.walkers[0].x = x;
          s.world.walkers[0].z = z;
          const auto cands = s.talkCandidates(0);
          int lastRank = -1;
          float lastD2 = -1.f;
          int lastId = 1 << 30;
          TalkCandidateKind lastKind = TalkCandidateKind::Count;
          for (const auto& c : cands) {
            const int rank = kindRank(c.kind);
            require(rank >= lastRank, "candidates run in loop order");
            if (c.kind == lastKind) {
              require(c.dist2 >= lastD2 - 1e-6f, "candidates run nearest-first within a branch");
              if (c.dist2 == lastD2)
                require(c.id < lastId, "ties break toward the later index first");
            }
            lastRank = rank;
            lastD2 = c.dist2;
            lastId = c.id;
            lastKind = c.kind;
          }
          // Branch heads equal the nearest-pick winners.
          const int chatId = s.chatBranchId(0);
          const bool hasChat = hasKind(cands, TalkCandidateKind::Chat, chatId);
          require((chatId >= 0) == hasChat, "chat membership matches chatBranchId");
          if (chatId >= 0) {
            require(!cands.empty() && cands[0].kind == TalkCandidateKind::Chat &&
                        cands[0].id == chatId,
                    "a chat candidate is always first");
          }
          const auto nearSb = s.southbridgeNpcs.nearestNpc(x, z);
          const bool sbGated = s.world.nearGate(0) || area != AreaId::SouthbridgeStreet;
          bool sbHeadOk = true;
          for (const auto& c : cands)
            if (c.kind == TalkCandidateKind::Southbridge) {
              sbHeadOk = !sbGated && static_cast<int>(nearSb) == c.id;
              break;
            }
          if (!sbGated && nearSb != SouthbridgeNpcId::Count) require(sbHeadOk, "Southbridge head equals nearestNpc");
          if (sbGated || nearSb == SouthbridgeNpcId::Count)
            require(!hasKind(cands, TalkCandidateKind::Southbridge, static_cast<int>(nearSb)) ||
                        nearSb == SouthbridgeNpcId::Count,
                    "no Southbridge candidate when gated or none near");
          const auto nearRo = s.npcs.nearestNpc(x, z);
          bool roHeadOk = true;
          for (const auto& c : cands)
            if (c.kind == TalkCandidateKind::Roster) {
              roHeadOk = !s.world.nearGate(0) && static_cast<int>(nearRo) == c.id;
              break;
            }
          if (!s.world.nearGate(0) && nearRo != NpcId::Count)
            require(roHeadOk, "roster head equals nearestNpc");
          const int nearWa = nearestWalkupSpeaker(area, x, z);
          bool waHeadOk = true;
          for (const auto& c : cands)
            if (c.kind == TalkCandidateKind::Walkup) {
              waHeadOk = !s.world.nearGate(0) && nearWa == c.id;
              break;
            }
          if (!s.world.nearGate(0) && nearWa >= 0)
            require(waHeadOk, "walk-up head equals nearestWalkupSpeaker");
          const bool walker = s.brothWalkers.nearWalker(s.world.walkers, 0);
          require(hasKind(cands, TalkCandidateKind::BrothWalker, 0) == walker,
                  "walker membership matches nearWalker");
          require(s.talkCandidates(12).empty(), "player 12 has no candidates");
        }
      }
    }
  }
  // Radius boundary: exactly 2.0 is in, just past is out (d2 <= 4).
  {
    HEAP_SESSION(s);
    exploreIn(s, AreaId::Market, 1);
    setClock(s, 12);
    s.npcs.step(s.clock, AreaId::Market);
    const auto& mara = npcDef(NpcId::KindEmployee);
    s.world.walkers[0].x = mara.x + 2.f;
    s.world.walkers[0].z = mara.z;
    require(hasKind(s.talkCandidates(0), TalkCandidateKind::Roster,
                    static_cast<int>(NpcId::KindEmployee)),
            "a roster NPC exactly 2.0 away is a candidate");
    s.world.walkers[0].x = mara.x + 2.01f;
    require(!hasKind(s.talkCandidates(0), TalkCandidateKind::Roster,
                     static_cast<int>(NpcId::KindEmployee)),
            "a roster NPC past 2.0 is not a candidate");
  }
  // The gate guard: at a gate, chat/Southbridge/roster/walk-up
  // candidates vanish (the press travels); the walker keeps none of
  // those guards in routing, so it keeps none here either.
  {
    HEAP_SESSION(s);
    exploreIn(s, AreaId::Market, 1);
    setClock(s, 12);
    s.npcs.step(s.clock, AreaId::Market);
    // Market east gate (6.5, 0): Silas (5,0) is 1.5 away, inside
    // talk range, but the gate guard excludes him.
    s.world.walkers[0].x = 6.5f;
    s.world.walkers[0].z = 0.f;
    require(s.world.nearGate(0), "the probe point is on the gate plate");
    require(!hasKind(s.talkCandidates(0), TalkCandidateKind::Roster,
                     static_cast<int>(NpcId::RecipeBroker)),
            "no roster candidate at a gate");
  }

  // --- Vance/Bram: the headline overlap ---
  {
    HEAP_SESSION(s);
    exploreIn(s, AreaId::Canal, 1);
    setClock(s, 12);
    s.world.walkers[0].x = 3.f;
    s.world.walkers[0].z = 2.f;
    auto in = idle();
    s.step(in, 1);  // schedules step; Vance present at noon
    require(s.npcs.present(NpcId::ExploitativeOwner), "Vance is present at noon");
    require(!s.interactClaimedAboveChats(0), "no higher branch claims the press at (3,2)");
    const auto cands = s.talkCandidates(0);
    require(cands.size() == 2, "Vance/Bram yields exactly two candidates");
    require(cands[0].kind == TalkCandidateKind::Chat && cands[0].id == 4,
            "the default candidate is Bram's chat");
    require(cands[1].kind == TalkCandidateKind::Roster &&
                cands[1].id == static_cast<int>(NpcId::ExploitativeOwner),
            "the second candidate is Vance");
    // Default press: the chat opens, as today.
    press(s, 0, 1);
    require(s.chats.active() && s.chats.speaker == 4, "the default press opens Bram's chat");
    require(s.npcs.npcs[static_cast<std::size_t>(NpcId::ExploitativeOwner)].rel.familiarity == 0,
            "the default press does not talk to Vance");
    s.chats.close();  // the modal's own close path is covered elsewhere
    // One flick right: Vance. The press talks to him, no chat opens.
    flick(s, 0, 1.f, 1);
    require(s.npcSelections[0].has && s.npcSelections[0].kind == TalkCandidateKind::Roster,
            "one flick picks Vance");
    press(s, 0, 1);
    require(!s.chats.active(), "the picked press opens no chat");
    require(s.npcs.npcs[static_cast<std::size_t>(NpcId::ExploitativeOwner)].rel.familiarity == 1,
            "the picked press talks to Vance");
    require(s.ambientText.find("Mr. Vance") != std::string::npos, "Vance's line shows");
    // A second flick wraps back to Bram.
    flick(s, 0, 1.f, 1);
    press(s, 0, 1);
    require(s.chats.active() && s.chats.speaker == 4, "wrapping returns to Bram's chat");
    s.chats.close();
    // A flick LEFT from the default wraps to the last candidate.
    s.npcSelections[0] = NpcSelection{};
    flick(s, 0, -1.f, 1);
    require(s.npcSelections[0].has && s.npcSelections[0].kind == TalkCandidateKind::Roster,
            "a left flick from the default wraps to Vance");
  }

  // --- Mara/cook: the SB4a ring ---
  {
    HEAP_SESSION(s);
    exploreIn(s, AreaId::Market, 1);
    setClock(s, 12);
    s.world.walkers[0].x = 0.f;
    s.world.walkers[0].z = -2.f;
    auto in = idle();
    s.step(in, 1);
    require(s.npcs.present(NpcId::KindEmployee), "Mara is present at noon");
    require(!s.interactClaimedAboveChats(0), "no higher branch claims the press at Mara's spot");
    const auto cands = s.talkCandidates(0);
    require(cands.size() == 2, "Mara/cook yields exactly two candidates");
    require(cands[0].kind == TalkCandidateKind::Chat && cands[0].id == 0,
            "the default candidate is the cook chat");
    require(cands[1].kind == TalkCandidateKind::Roster &&
                cands[1].id == static_cast<int>(NpcId::KindEmployee),
            "the second candidate is Mara");
    press(s, 0, 1);
    require(s.chats.active() && s.chats.speaker == 0, "the default press opens the cook chat");
    s.chats.close();
    flick(s, 0, 1.f, 1);
    press(s, 0, 1);
    require(!s.chats.active(), "the picked press opens no chat");
    require(s.npcs.npcs[static_cast<std::size_t>(NpcId::KindEmployee)].rel.familiarity == 1,
            "the picked press talks to Mara");
  }

  // --- June/Tomas: the Southbridge tie-break ---
  {
    HEAP_SESSION(s);
    exploreIn(s, AreaId::SouthbridgeStreet, 1);
    setClock(s, 12);
    s.world.walkers[0].x = -3.25f;
    s.world.walkers[0].z = -0.5f;
    auto in = idle();
    s.step(in, 1);
    require(s.southbridgeNpcs.present(SouthbridgeNpcId::JuneCook), "June is present at noon");
    require(s.southbridgeNpcs.present(SouthbridgeNpcId::TomasLineCook), "Tomas is present at noon");
    require(!s.interactClaimedAboveChats(0), "no higher branch claims the press at the tie point");
    const auto cands = s.talkCandidates(0);
    require(cands.size() == 2, "June/Tomas yields exactly two candidates");
    // Both sit at d2 2.81: the later index (Tomas, 2) wins the tie,
    // exactly as nearestNpc would pick him.
    require(cands[0].kind == TalkCandidateKind::Southbridge &&
                cands[0].id == static_cast<int>(SouthbridgeNpcId::TomasLineCook),
            "the tie-break puts Tomas first");
    require(cands[1].id == static_cast<int>(SouthbridgeNpcId::JuneCook),
            "June is second in the tie");
    require(s.southbridgeNpcs.nearestNpc(-3.25f, -0.5f) == SouthbridgeNpcId::TomasLineCook,
            "nearestNpc agrees with the candidate head");
    press(s, 0, 1);
    require(s.ambientText.find("Tomas") != std::string::npos, "the default press talks to Tomas");
    flick(s, 0, 1.f, 1);
    press(s, 0, 1);
    require(s.ambientText.find("June") != std::string::npos, "the picked press talks to June");
  }

  // --- Broth Walker candidacy, in loop position ---
  {
    HEAP_SESSION(s);
    exploreIn(s, AreaId::PortlandStreet, 1);
    setClock(s, 12);
    // The Portland walker anchor (5,2) is exactly the Rail
    // Conductor's platform, so the undefeated Conductor would claim
    // the press; beat him first so the press reaches the walker.
    defeat(s, BossId::RailConductor);
    s.brothWalkers.stage = BrothWalkerStage::Shuffling;
    s.brothWalkers.district = AreaId::PortlandStreet;
    s.brothWalkers.walker.x = 5.f;
    s.brothWalkers.walker.z = 2.f;
    // The rail platform marker is a solid prop on the anchor (c651c69),
    // so the player stands at its north rim (radius 0.45 + walker 0.32),
    // the side away from Walt's walk-up spot at (6.5,3.5). The south
    // rim, where a push-out from the anchor lands, is inside Walt's
    // talk radius.
    s.world.walkers[0].x = 5.f;
    s.world.walkers[0].z = 2.f - 0.77f;
    auto in = idle();
    s.step(in, 1);
    require(!s.interactClaimedAboveChats(0), "no higher branch claims the press at the anchor");
    require(s.brothWalkers.nearWalker(s.world.walkers, 0), "the walker is near");
    const auto cands = s.talkCandidates(0);
    require(hasKind(cands, TalkCandidateKind::BrothWalker, 0), "the walker is a candidate");
    // The walker sits after Southbridge/chat and before roster: with
    // no other candidate here it is the only one, and the press
    // interacts with it exactly as today.
    require(cands.size() == 1, "the walker is the only candidate at its anchor");
    press(s, 0, 1);
    require(s.brothWalkers.stage == BrothWalkerStage::PlayerInteraction,
            "the press interacts with the walker");
  }

  // --- Cycling mechanics: latch, deadzone, wrap, no-op cases ---
  {
    HEAP_SESSION(s);
    exploreIn(s, AreaId::Canal, 1);
    setClock(s, 12);
    s.world.walkers[0].x = 3.f;
    s.world.walkers[0].z = 2.f;
    auto in = idle();
    s.step(in, 1);
    // Holding the stick cycles exactly once.
    in[0].aimX = 1.f;
    for (int t = 0; t < 5; t++) s.step(in, 1);
    require(s.npcSelections[0].has && s.npcSelections[0].kind == TalkCandidateKind::Roster,
            "a held stick cycles exactly once");
    // The deadzone: 0.5 and -0.5 are not flicks.
    s.npcSelections[0] = NpcSelection{};
    in[0].aimX = 0.f;
    s.step(in, 1);  // latch clears
    in[0].aimX = 0.5f;
    s.step(in, 1);
    require(!s.npcSelections[0].has, "aimX 0.5 does not flick");
    in[0].aimX = 0.f;
    s.step(in, 1);
    in[0].aimX = -0.5f;
    s.step(in, 1);
    require(!s.npcSelections[0].has, "aimX -0.5 does not flick");
    in[0].aimX = 0.f;
    s.step(in, 1);
    in[0].aimX = 0.51f;
    s.step(in, 1);
    require(s.npcSelections[0].has, "aimX 0.51 flicks");
    // NaN is never a flick and never latches.
    s.npcSelections[0] = NpcSelection{};
    in[0].aimX = 0.f;
    s.step(in, 1);
    in[0].aimX = std::nanf("");
    s.step(in, 1);
    require(!s.npcSelections[0].has && !s.npcCycleLatch[0], "NaN aimX never flicks or latches");
    // Fewer than two candidates: a flick stores nothing.
    s.world.walkers[0].x = -3.f;
    s.world.walkers[0].z = 0.f;  // Dev's spot: Dev only (Bram is 6+ away)
    in[0].aimX = 0.f;
    s.step(in, 1);
    require(s.talkCandidates(0).size() == 1, "Dev's spot yields one candidate");
    flick(s, 0, 1.f, 1);
    require(!s.npcSelections[0].has, "a flick with one candidate stores nothing");
    // Zero candidates: a flick stores nothing.
    s.world.walkers[0].x = 0.f;
    s.world.walkers[0].z = 0.f;
    s.step(in, 1);
    flick(s, 0, 1.f, 1);
    require(!s.npcSelections[0].has, "a flick with no candidates stores nothing");
  }

  // --- Per-player independence and disconnects ---
  {
    HEAP_SESSION(s);
    exploreIn(s, AreaId::Canal, 3);
    setClock(s, 12);
    s.world.walkers[0].x = 3.f;
    s.world.walkers[0].z = 2.f;
    s.world.walkers[1].x = 3.f;
    s.world.walkers[1].z = 2.f;
    auto in = idle();
    s.step(in, 3);
    flick(s, 0, 1.f, 3);  // P1 picks Vance
    require(s.npcSelections[0].has && s.npcSelections[0].kind == TalkCandidateKind::Roster,
            "P1 picks Vance");
    require(!s.npcSelections[1].has, "P1's flick leaves P2 unpicked");
    flick(s, 1, -1.f, 3);  // P2 flicks left: wraps to Vance too
    require(s.npcSelections[1].has && s.npcSelections[1].kind == TalkCandidateKind::Roster,
            "P2 picks independently");
    require(s.npcSelections[0].kind == TalkCandidateKind::Roster, "P2's flick leaves P1's pick");
    // P2 disconnects: the pick is inert, P1 is unaffected, and no
    // input from the absent slot cycles anything.
    auto disc = idle();
    disc[1].connected = false;
    disc[1].aimX = 1.f;
    s.step(disc, 1);
    require(!s.npcCycleLatch[1], "a disconnected player's latch clears");
    require(s.npcSelections[0].has, "P1's pick survives P2's disconnect");
    // P2 reconnects: the stored pick resumes if still valid.
    auto recon = idle();
    s.step(recon, 3);
    require(s.npcSelections[1].has, "P2's pick resumes on reconnect");
    press(s, 1, 3);
    require(s.npcs.npcs[static_cast<std::size_t>(NpcId::ExploitativeOwner)].rel.familiarity == 1,
            "P2's resumed pick talks to Vance");
  }

  // --- A held stick across a modal never fires a spurious cycle ---
  {
    HEAP_SESSION(s);
    exploreIn(s, AreaId::Canal, 1);
    setClock(s, 12);
    s.world.walkers[0].x = 3.f;
    s.world.walkers[0].z = 2.f;
    auto in = idle();
    s.step(in, 1);
    press(s, 0, 1);  // default press opens Bram's chat
    require(s.chats.active(), "the chat modal is open");
    // Hold the stick right for the whole modal. The latch tracks
    // every tick, so the edge is spent inside the modal.
    in[0].aimX = 1.f;
    for (int t = 0; t < 10; t++) s.step(in, 1);
    require(s.chats.active(), "the chat is still open under the held stick");
    s.chats.close();
    s.step(in, 1);  // first free tick, stick still held
    require(!s.npcSelections[0].has, "no spurious cycle from a stick held across the modal");
    // Centering, then a fresh flick, cycles normally.
    in[0].aimX = 0.f;
    s.step(in, 1);
    flick(s, 0, 1.f, 1);
    require(s.npcSelections[0].has, "a fresh flick after centering cycles");
  }

  // --- Picks survive a chat modal opened by another player ---
  {
    HEAP_SESSION(s);
    exploreIn(s, AreaId::Canal, 3);
    setClock(s, 12);
    s.world.walkers[0].x = 3.f;
    s.world.walkers[0].z = 2.f;
    s.world.walkers[1].x = 3.f;
    s.world.walkers[1].z = 2.f;
    auto in = idle();
    s.step(in, 3);
    flick(s, 0, 1.f, 3);  // P1 picks Vance
    press(s, 1, 3);       // P2's default press opens Bram's chat
    require(s.chats.active(), "P2 opened the chat");
    for (int t = 0; t < 5; t++) s.step(in, 3);  // modal ticks
    s.chats.close();
    s.step(in, 3);
    require(s.npcSelections[0].has && s.npcSelections[0].kind == TalkCandidateKind::Roster,
            "P1's pick survives the chat modal");
    press(s, 0, 3);
    require(s.npcs.npcs[static_cast<std::size_t>(NpcId::ExploitativeOwner)].rel.familiarity == 1,
            "P1's surviving pick talks to Vance after the modal");
  }

  // --- Picks reset on area change, never leak across areas ---
  {
    HEAP_SESSION(s);
    exploreIn(s, AreaId::Canal, 1);
    setClock(s, 12);
    s.world.walkers[0].x = 3.f;
    s.world.walkers[0].z = 2.f;
    auto in = idle();
    s.step(in, 1);
    flick(s, 0, 1.f, 1);
    require(s.npcSelections[0].has, "a pick is stored in the Canal");
    require(s.npcSelectionArea == AreaId::Canal, "the pick belongs to the Canal");
    s.world.area = AreaId::Market;  // travel, by any path, changes the area
    s.step(in, 1);
    require(!s.npcSelections[0].has, "the pick resets on area change");
    require(s.npcSelectionArea == AreaId::Market, "the area tracker follows travel");
    // Staying in the area keeps a fresh pick.
    s.world.walkers[0].x = 0.f;
    s.world.walkers[0].z = -2.f;
    s.step(in, 1);
    flick(s, 0, 1.f, 1);
    require(s.npcSelections[0].has, "a pick stores in the new area");
    s.step(in, 1);
    require(s.npcSelections[0].has, "the pick persists while the area is unchanged");
  }

  // --- Guide selection line: shown, positioned, suppressed ---
  {
    HEAP_SESSION(s);
    exploreIn(s, AreaId::Canal, 1);
    setClock(s, 12);
    s.world.walkers[0].x = 3.f;
    s.world.walkers[0].z = 2.f;
    auto in = idle();
    s.step(in, 1);
    require(s.talkPromptSuppressedBySelection(0), "two candidates suppress the individual prompts");
    const std::string guide = s.explorationGuideText(1);
    require(guide.find("[1/2]") != std::string::npos, "the guide shows the 1-of-2 position");
    require(guide.find("Bram") != std::string::npos, "the guide names the default pick");
    require(guide.find("Flick the right stick") != std::string::npos,
            "the guide names the cycle input");
    require(guide.find("Press Confirm to chat with") == std::string::npos,
            "the individual chat prompt is suppressed for this player");
    require(guide.find("Press Confirm to talk to") == std::string::npos,
            "the individual NPC prompt is suppressed for this player");
    flick(s, 0, 1.f, 1);
    const std::string guide2 = s.explorationGuideText(1);
    require(guide2.find("[2/2]") != std::string::npos, "the guide shows the 2-of-2 position");
    require(guide2.find("Mr. Vance") != std::string::npos, "the guide names the picked NPC");
    // Single candidate: today's prompt, byte-identical shape, no
    // selection line.
    s.world.walkers[0].x = -3.f;
    s.world.walkers[0].z = 0.f;
    s.step(in, 1);
    require(!s.talkPromptSuppressedBySelection(0), "one candidate keeps today's prompts");
    const std::string guide3 = s.explorationGuideText(1);
    require(guide3.find("Press Confirm to talk to") != std::string::npos,
            "the single-candidate NPC prompt shows");
    require(guide3.find("Flick the right stick") == std::string::npos,
            "no selection line for one candidate");
    // No candidates: no selection line.
    s.world.walkers[0].x = 0.f;
    s.world.walkers[0].z = 0.f;
    s.step(in, 1);
    require(s.explorationGuideText(1).find("Flick the right stick") == std::string::npos,
            "no selection line with no candidates");
    // A chat modal open: the selection line hides (the press is
    // consumed by the chat, so choosing is moot).
    s.world.walkers[0].x = 3.f;
    s.world.walkers[0].z = 2.f;
    s.step(in, 1);
    s.chats.open(4, 0);
    require(!s.talkPromptSuppressedBySelection(0), "an open chat hides the selection line");
    require(s.selectionPromptLines(1).empty(), "no selection lines while a chat is open");
    s.chats.close();
    // A higher branch claiming the press hides the selection line:
    // sweep every area for a real claimed position with 2+
    // candidates (the Canal has none; the Market does, where the
    // Green Hill Park trigger overlaps Mara and Okafor's talk radii).
    bool foundClaimed = false;
    const AreaId sweepAreas[10] = {AreaId::NorwichStreet, AreaId::WorcesterCommon,
                                   AreaId::PortlandStreet, AreaId::Market, AreaId::Canal,
                                   AreaId::KelleySquare, AreaId::SouthbridgeStreet,
                                   AreaId::QuinsigamondLake, AreaId::TechnocopiaLobby,
                                   AreaId::TechnocopiaResearch};
    for (const auto area : sweepAreas) {
      s.world.area = area;
      s.npcs.step(s.clock, area);
      s.southbridgeNpcs.step(s.clock, area);
      for (float x = -6.5f; x <= 6.5f && !foundClaimed; x += 0.5f) {
        for (float z = -3.5f; z <= 3.5f; z += 0.5f) {
          s.world.walkers[0].x = x;
          s.world.walkers[0].z = z;
          if (s.interactClaimedAboveChats(0) && s.talkCandidates(0).size() >= 2) {
            foundClaimed = true;
            require(!s.talkPromptSuppressedBySelection(0),
                    "a claimed press hides the selection line");
          }
        }
      }
    }
    require(foundClaimed, "the sweep found a claimed multi-candidate position");
  }

  // --- Candidate display names mirror the routing branches ---
  {
    HEAP_SESSION(s);
    exploreIn(s, AreaId::Market, 1);
    require(s.talkCandidateName(TalkCandidate{TalkCandidateKind::Chat, 4, 0.f}) == "Bram - noodle porter",
            "chat names come from the chat table");
    require(s.talkCandidateName(TalkCandidate{TalkCandidateKind::Chat, 6, 0.f}).empty(),
            "an out-of-range chat id names nothing");
    require(s.talkCandidateName(TalkCandidate{TalkCandidateKind::Roster,
                                              static_cast<int>(NpcId::ExploitativeOwner), 0.f}) ==
                "Mr. Vance (Restaurant Owner)",
            "roster names mirror routing");
    require(s.talkCandidateName(TalkCandidate{TalkCandidateKind::BrothWalker, 0, 0.f}) ==
                "Broth Walker",
            "the walker names itself");
    require(s.talkCandidateName(TalkCandidate{TalkCandidateKind::Walkup, 999, 0.f}).empty(),
            "an out-of-range speaker names nothing");
    require(s.talkCandidateName(TalkCandidate{TalkCandidateKind::Count, -1, 0.f}).empty(),
            "a non-candidate names nothing");
  }

  // --- The Stuggle Brother is untouched ---
  {
    HEAP_SESSION(s);
    exploreIn(s, AreaId::KelleySquare, 1);
    setClock(s, 13);  // safely inside his 12:00-17:00 schedule (+/-30 min)
    // The brother's corner sits inside the Chashu pork-house trigger;
    // beat the Emperor first so the press reaches the Stuggle branch.
    defeat(s, BossId::ChashuEmperor);
    auto in = idle();
    s.step(in, 1);
    require(s.stuggle.present, "the Stuggle Brother is present at 13:00");
    // Stand on the brother so his VIBE CHECK encounter fires
    // deterministically (150 ticks), during which interact() no-ops.
    s.world.walkers[0].x = s.stuggle.x;
    s.world.walkers[0].z = s.stuggle.z;
    s.step(in, 1);
    require(s.stuggle.encounterActive, "the VIBE CHECK encounter fires on proximity");
    // Wait it out: the cooldown then blocks a re-trigger, so the
    // press below exercises the Stuggle branch itself, not the
    // encounter.
    for (int t = 0; t < 160; t++) s.step(in, 1);
    require(!s.stuggle.encounterActive, "the VIBE CHECK encounter has ended");
    require(s.stuggle.cooldownTicks > 0, "the encounter cooldown blocks a re-trigger");
    // A waypoint clear of the couple, the speakers and The Peanut's
    // door: at an open shop door the press orders the bowl instead.
    s.stuggle.x = 5.5f;
    s.stuggle.z = -2.5f;
    s.world.walkers[0].x = 5.5f;
    s.world.walkers[0].z = -2.5f;
    require(!s.atOpenShopDoor(0), "the brother's corner is clear of every shop door");
    require(s.talkCandidates(0).empty(), "the brother's corner has no talk candidates");
    require(!s.interactClaimedAboveChats(0), "no higher branch claims the press in the corner");
    press(s, 0, 1);
    require(s.stuggle.activity == StuggleActivity::TalkToPlayer,
            "the press reaches the Stuggle Brother's interact");
    require(s.ambientText.find("STUGGLE BROTHER") != std::string::npos,
            "the brother's line shows");
  }
  // A cycled walk-up pick beats the Stuggle branch (walk-ups route
  // before Stuggle, as today): stand on a Kelley Square speaker.
  {
    HEAP_SESSION(s);
    exploreIn(s, AreaId::KelleySquare, 1);
    setClock(s, 12);
    int speaker = -1;
    for (int i = 0; i < kWalkupSpeakerCount; i++) {
      if (kWalkupSpots[static_cast<std::size_t>(i)].area == AreaId::KelleySquare) {
        speaker = i;
        break;
      }
    }
    require(speaker >= 0, "Kelley Square has a walk-up speaker");
    const auto& spot = kWalkupSpots[static_cast<std::size_t>(speaker)];
    s.world.walkers[0].x = spot.x;
    s.world.walkers[0].z = spot.z;
    auto in = idle();
    s.step(in, 1);
    require(hasKind(s.talkCandidates(0), TalkCandidateKind::Walkup, speaker),
            "the speaker is a candidate");
    press(s, 0, 1);
    require(s.ambientText.find(walkupName(speaker)) != std::string::npos,
            "the default press talks to the speaker");
  }

  std::cout << "npc selection tests: " << checks << " checks passed\n";
  return 0;
}
