// NPC interaction selection (NPC milestone, Batch 2): when several
// NPCs are in talk range, the player picks which one to address with
// a right-stick flick, and Confirm talks to the pick. The default
// (no flick) is exactly today's behavior: the routing loop's priority
// winner. This header holds the candidate vocabulary and the pure
// resolution rule; Session owns enumeration (talkCandidates), the
// per-player stored identity, the flick edge, and the loop gates.
//
// Candidate order matches the routing loop's branch order (chat,
// Southbridge locals, Broth Walker, roster, walk-up speakers), and
// within a branch candidates run nearest-first with the same
// tie-break the nearest-pick helpers use (later index wins ties), so
// candidates[0] is always the branch the loop would have fired
// before selection existed. The Stuggle Brother is deliberately NOT
// a candidate: his branch is last, fires only when no talk branch
// fires for the press, and stays untouched, so it is behaviorally
// identical with or without selection.
#pragma once
#include <array>
#include <cstddef>
#include <initializer_list>

namespace ramen {
enum class TalkCandidateKind { Chat, Southbridge, BrothWalker, Roster, Walkup, Count };

// One addressable talk target for one player on one tick. `id` is the
// branch-local identity: the chat speaker id for Chat, the
// SouthbridgeNpcId value for Southbridge, 0 for the Broth Walker (at
// most one walker exists), the NpcId value for Roster, and the
// kWalkupSpots index for Walkup. `dist2` is the squared distance
// from the player, kept for the nearest-first ordering proof.
struct TalkCandidate {
  TalkCandidateKind kind{TalkCandidateKind::Count};
  int id{-1};
  float dist2{};
};

// The candidate list for one player: fixed capacity, stack resident,
// zero heap (perf depth 4: the vector form built up to 7 allocations
// per player per guide derivation). Capacity covers every branch at
// once by construction: 1 chat + 4 Southbridge locals + 1 Broth
// Walker + 9 roster + 38 walk-up speakers = 53; 64 leaves headroom
// and push drops past capacity rather than overflowing.
struct TalkCandidateList {
  static constexpr std::size_t kCapacity = 64;
  std::array<TalkCandidate, kCapacity> items{};
  std::size_t count{};
  TalkCandidateList() = default;
  TalkCandidateList(std::initializer_list<TalkCandidate> init) {
    for (const auto& c : init) push_back(c);
  }
  bool empty() const { return size() == 0; }
  // A corrupt count clamps to capacity (depth 6): size/end/resolve
  // walked past the fixed array.
  std::size_t size() const { return count < kCapacity ? count : kCapacity; }
  const TalkCandidate& operator[](std::size_t k) const {
    return items[k < kCapacity ? k : kCapacity - 1];
  }
  const TalkCandidate* begin() const { return items.data(); }
  const TalkCandidate* end() const { return items.data() + size(); }
  void push_back(const TalkCandidate& c) {
    if (count < kCapacity) items[count++] = c;
  }
};

// A player's stored pick: an identity (kind + id), never a list
// index, so it survives modal open/close and stays meaningful when
// the candidate list changes size. It resets on area change, so a
// pick never leaks across areas. Transient, never saved.
struct NpcSelection {
  TalkCandidateKind kind{TalkCandidateKind::Count};
  int id{-1};
  bool has{false};
};

// Resolve a stored pick against the current candidate list: the
// stored identity's index when it is still a candidate, else 0 (the
// default: the priority winner), or -1 when there are no candidates.
// Pure, shared by the routing loop and the guide prompt, so the press
// and the prompt agree by construction.
inline int resolveTalkSelectionIndex(const NpcSelection& sel,
                                     const TalkCandidateList& cands) {
  if (cands.empty()) return -1;
  if (sel.has) {
    for (std::size_t k = 0; k < cands.size(); k++) {
      if (cands[k].kind == sel.kind && cands[k].id == sel.id) return static_cast<int>(k);
    }
  }
  return 0;
}
}  // namespace ramen
