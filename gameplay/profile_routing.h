#pragma once
#include <array>
#include <cstdint>
#include "character_profiles.h"
#include "save_separation.h"
namespace ramen {
// Profile routing (expansion Phase E): slot bindings close the load side
// of the Phase C duplication window. A binding names the profile whose
// progression a slot plays with. When any binding exists the session is
// profile-governed: slots derive from profiles, and the legacy
// RTLEVEL/RTLOADOUT/RTMASTERY restore sequence is inert (the begin/reset
// calls and the record restores accept-and-ignore). Phase H removes the
// legacy records from the bundle; until then the save side keeps writing
// them from the slot arrays, so they stay a current mirror and the
// ungoverned fallback stays sound.
//
// BINDING RULES. A binding is gated on the M-4 watermark (the id must be
// committed in the store), the slot must be 0..11, and an id may be bound
// to at most one slot (duplicate profile activation is prevented: the
// same human cannot play two slots). Bindings are per-slot and stable:
// unbinding one slot never rebinds another (unlike ActiveProfiles,
// whose deactivation compacts). A profile restore rewinds the store and
// can invalidate bindings; callers re-validate after every restore and
// drop the bindings that no longer resolve (fail closed). A session
// with no valid bindings is NOT governed and loads from the legacy
// records exactly as before (byte-identical legacy behavior is pinned
// by test).
//
// DERIVE (load side). deriveSlotProgression copies each bound slot's
// level/loadout/mastery from its profile and resets unbound slots to
// fresh defaults (level 1, starting loadout, zero mastery: the same
// state a fresh profile holds). It validates first: every bound id
// must be committed in the store, or nothing changes. Derivation runs
// at bind time (Session::bindSlotProfile) and must complete before the
// first step; the restore block + lobby flow guarantee that ordering.
//
// FLUSH (save side). flushSlotProgression copies each bound slot's
// level/loadout/mastery back into its profile (never name, appearance,
// statistics, or progress: those are profile-owned and the slot arrays
// do not hold them). Flush is what makes the load-side closure sound:
// without it, progression earned during play would be lost on the next
// profile-derived load. Each copy is validated (the resulting profile
// must stay valid) and skipped when invalid; a bound id missing from
// the roster is skipped, never fabricated. Flush runs from the
// saveProfiles JNI path and is a no-op when ungoverned.
inline constexpr int kMaxSlotBindings{12};
struct SlotBindings {
 std::array<ProfileId,kMaxSlotBindings> slot{};
};
// Would bindSlot accept this binding? Callers validate BEFORE any
// side effect (flush) so a refused bind changes nothing at all.
inline bool canBindSlot(const ProfileStore& store,const SlotBindings& bindings,int slot,ProfileId id) {
 if(slot<0 || slot>=kMaxSlotBindings) return false;
 if(!storeIsCommitted(store,id)) return false;
 for(int i=0;i<kMaxSlotBindings;i++) if(bindings.slot[static_cast<std::size_t>(i)]==id) return false;
 return true;
}
inline bool bindSlot(const ProfileStore& store,SlotBindings& bindings,int slot,ProfileId id) {
 if(!canBindSlot(store,bindings,slot,id)) return false;
 bindings.slot[static_cast<std::size_t>(slot)]=id;
 return true;
}
inline void unbindSlot(SlotBindings& bindings,int slot) {
 if(slot<0 || slot>=kMaxSlotBindings) return;
 bindings.slot[static_cast<std::size_t>(slot)]=kInvalidProfileId;
}
inline bool validSlotBindings(const ProfileStore& store,const SlotBindings& bindings) {
 for(int i=0;i<kMaxSlotBindings;i++) {
  const ProfileId id=bindings.slot[static_cast<std::size_t>(i)];
  if(id==kInvalidProfileId) continue;
  if(!storeIsCommitted(store,id)) return false;
  for(int j=i+1;j<kMaxSlotBindings;j++) if(bindings.slot[static_cast<std::size_t>(j)]==id) return false;
 }
 return true;
}
// Drop every binding whose id is no longer committed (a restore rewound
// the store past it). Profile depth 4: duplicate bindings drop too,
// keeping the first slot, so a corrupt duplicate cannot wedge
// derivation (validSlotBindings false) forever. Returns the number
// dropped.
inline int dropInvalidBindings(const ProfileStore& store,SlotBindings& bindings) {
 int dropped=0;
 for(int i=0;i<kMaxSlotBindings;i++) {
  const ProfileId id=bindings.slot[static_cast<std::size_t>(i)];
  if(id==kInvalidProfileId) continue;
  bool duplicate=false;
  for(int j=0;j<i;j++) if(bindings.slot[static_cast<std::size_t>(j)]==id) duplicate=true;
  if(duplicate || !storeIsCommitted(store,id)) { bindings.slot[static_cast<std::size_t>(i)]=kInvalidProfileId; ++dropped; }
 }
 return dropped;
}
inline bool profileGoverned(const SlotBindings& bindings) {
 for(int i=0;i<kMaxSlotBindings;i++) if(bindings.slot[static_cast<std::size_t>(i)]!=kInvalidProfileId) return true;
 return false;
}
inline int boundSlotCount(const SlotBindings& bindings) {
 // Profile depth 4: distinct bound profiles, so a corrupt duplicate
 // binding never counts one human as two seats.
 int count=0;
 for(int i=0;i<kMaxSlotBindings;i++) {
  const ProfileId id=bindings.slot[static_cast<std::size_t>(i)];
  if(id==kInvalidProfileId) continue;
  bool seen=false;
  for(int j=0;j<i;j++) if(bindings.slot[static_cast<std::size_t>(j)]==id) seen=true;
  if(!seen) ++count;
 }
 return count;
}
inline bool deriveSlotProgression(const ProfileStore& store,const SlotBindings& bindings,std::array<CharacterLevel,12>& levels,std::array<PlayerLoadout,12>& loadouts,std::array<TechniqueMastery,12>& mastery) {
 if(!profileGoverned(bindings)) return false; // ungoverned: never reset slots from nothing
 if(!validSlotBindings(store,bindings)) return false;
 std::array<CharacterLevel,12> nextLevels{};
 std::array<PlayerLoadout,12> nextLoadouts{};
 std::array<TechniqueMastery,12> nextMastery{};
 for(int i=0;i<12;i++) nextLoadouts[static_cast<std::size_t>(i)]=startingLoadout();
 for(int i=0;i<kMaxSlotBindings;i++) {
  const ProfileId id=bindings.slot[static_cast<std::size_t>(i)];
  if(id==kInvalidProfileId) continue;
  const CharacterProfile* p=findProfile(store.roster,id);
  if(!p) return false;
  nextLevels[static_cast<std::size_t>(i)]=p->level;
  nextLoadouts[static_cast<std::size_t>(i)]=p->loadout;
  nextMastery[static_cast<std::size_t>(i)]=p->mastery;
 }
 levels=nextLevels; loadouts=nextLoadouts; mastery=nextMastery;
 return true;
}
inline int flushSlotProgression(ProfileStore& store,const SlotBindings& bindings,const std::array<CharacterLevel,12>& levels,const std::array<PlayerLoadout,12>& loadouts,const std::array<TechniqueMastery,12>& mastery) {
 int flushed=0;
 for(int i=0;i<kMaxSlotBindings;i++) {
  const ProfileId id=bindings.slot[static_cast<std::size_t>(i)];
  if(id==kInvalidProfileId) continue;
  // Profile depth 4: a corrupt duplicate binding flushes once, from
  // the first slot; the second slot must not overwrite it.
  bool duplicate=false;
  for(int j=0;j<i;j++) if(bindings.slot[static_cast<std::size_t>(j)]==id) duplicate=true;
  if(duplicate) continue;
  CharacterProfile* p=findProfile(store.roster,id);
  if(!p) continue;
  CharacterProfile candidate=*p;
  candidate.level=levels[static_cast<std::size_t>(i)];
  candidate.loadout=loadouts[static_cast<std::size_t>(i)];
  candidate.mastery=mastery[static_cast<std::size_t>(i)];
  if(!validProfile(candidate)) continue;
  p->level=candidate.level; p->loadout=candidate.loadout; p->mastery=candidate.mastery;
  ++flushed;
 }
 return flushed;
}
}
