#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <sstream>
#include <string>
#include "restaurant.h" // mealHash
namespace ramen {
// THE PEOPLE REMEMBER. Selective NPC memory: important NPCs remember
// meaningful interactions, ordinary NPCs stay ordinary. This module is
// SUPPLEMENTARY memory only. Authoritative story state stays where it
// lives: NpcRoster owns the eight roster NPCs' relationships and evidence
// flags, WinterRomance owns Mira and Eli, Technocopia owns quest stages,
// StuggleBrother owns the VIBE CHECK and Susano recognition, NpcChats owns
// talk counts, BossProgress owns victories. This store records only facts
// no other system owns (per-player introductions, supplementary event
// facts, what has been acknowledged in dialogue), and the dialogue query
// combines them with a snapshot of authoritative state at talk time.
// No transcripts, no per-frame scans, no runtime LLM, no network. Tier 0
// background NPCs (pedestrians, Broth Walkers, Tess/Bram/the empty panel)
// have no subject here and create no record.
enum class NpcMemoryTier : std::uint8_t { Background=0, Familiar=1, Significant=2, StoryCritical=3 };
// The authored cast only. A subject that is not listed here has no memory.
enum class MemorySubject : std::uint8_t {
 Cook, Mara, Okafor, Dev, Abernathy, Vance, Silas, AnaBen, Priya,
 Stuggle, Mira, Eli,
 EmbeddedEngineer, BrothOptimizer, Chemist, CfdEngineer, RamenChef, Coordinator,
 Count
};
inline constexpr int kMemorySubjectCount=18;
// Stable authored identifiers. Never rename one without a migration, and
// never assign the same id to two characters. These are internal; players
// never see them.
inline const char* memorySubjectId(MemorySubject s) {
 switch(s) {
  case MemorySubject::Cook: return "npc.market.steam_lantern_cook";
  case MemorySubject::Mara: return "npc.market.mara";
  case MemorySubject::Okafor: return "npc.market.chef_okafor";
  case MemorySubject::Dev: return "npc.canal.dev";
  case MemorySubject::Abernathy: return "npc.market.abernathy";
  case MemorySubject::Vance: return "npc.canal.vance";
  case MemorySubject::Silas: return "npc.market.silas";
  case MemorySubject::AnaBen: return "npc.kelley.ana_ben";
  case MemorySubject::Priya: return "npc.canal.priya";
  case MemorySubject::Stuggle: return "npc.kelley.stuggle_brother";
  case MemorySubject::Mira: return "npc.canal.mira";
  case MemorySubject::Eli: return "npc.canal.eli";
  case MemorySubject::EmbeddedEngineer: return "npc.technocopia.embedded_engineer";
  case MemorySubject::BrothOptimizer: return "npc.technocopia.broth_optimizer";
  case MemorySubject::Chemist: return "npc.technocopia.chemist";
  case MemorySubject::CfdEngineer: return "npc.technocopia.cfd_engineer";
  case MemorySubject::RamenChef: return "npc.technocopia.ramen_chef";
  case MemorySubject::Coordinator: return "npc.technocopia.research_coordinator";
  default: return "";
 }
}
inline NpcMemoryTier memorySubjectTier(MemorySubject s) {
 switch(s) {
  case MemorySubject::Mira: case MemorySubject::Eli: return NpcMemoryTier::StoryCritical;
  case MemorySubject::Okafor: case MemorySubject::Vance: case MemorySubject::Silas:
  case MemorySubject::AnaBen: case MemorySubject::EmbeddedEngineer:
  case MemorySubject::BrothOptimizer: case MemorySubject::Chemist:
   return NpcMemoryTier::Significant;
  default: return NpcMemoryTier::Familiar;
 }
}
// Meaningful events only. A fact is recorded when it can plausibly affect
// future behavior, by the authoritative completion event, exactly once.
// Walking past, opening a menu, or highlighting a dialogue option records
// nothing. KnowsAdoption and KnowsHousehold are DERIVED from WinterRomance
// and can never be stored; recording them is rejected.
// Phase 7 audit (selective wiring only; a fact is wired only where the
// gameplay genuinely produces it):
// - AttendedPerformance is wired: the Stuggle Brother's VIBE CHECK is his
//   performance and the player is present for it (Witnessed). The music
//   student's performance (story quest 18) is also attended, but she is not
//   a memory subject, so it has no fact to attach to.
// - SharedRamen is NOT wired. Its genuine producer is serving Mabel a bowl
//   (Phase 3), a meaningful shared meal, but Mabel is not a memory subject.
//   Wiring it needs her added as a subject, which is a save-format decision
//   (RTNPCMEM v1 to v2 with a migration), not a wiring decision. Ordering
//   at the counter is explicitly not a shared meal.
// - SupportedChef is NOT wired. No subject chef has a genuine support
//   moment: Okafor has no support interaction, the Technocopia Ramen Chef's
//   help is already HelpedResearch, and the struggling restaurant's owner
//   (Phase 6) is not a memory subject.
// - BrokePromise is NOT wired. No genuine in-game promise exists and no
//   failure rule is established; the roster event exists but is never fired.
//   It wires only after a promise is made and then failed under an
//   established rule.
enum class NpcFact : std::uint32_t {
 None=0,
 Introduced=1u<<0,      // a player introduced themselves (per-player mask too)
 MetBefore=1u<<1,       // the party has met this NPC before
 KnowsUsualOrder=1u<<2, // the NPC knows the party's usual order
 HelpedRepair=1u<<3,    // a player helped repair equipment
 HelpedResearch=1u<<4,  // a player helped complete research
 AttendedPerformance=1u<<5,
 RecognizedMural=1u<<6,
 SharedRamen=1u<<7,
 SupportedChef=1u<<8,
 ExposedDeception=1u<<9, // credible evidence established (Vance chain)
 BrokePromise=1u<<10,
 SawGoldenVictory=1u<<11, // witnessed or publicly learned of the opening victory
 SusanoRecognized=1u<<12,  // recognized the player after defeating Susano
 QuestCompleted=1u<<13,
 KnowsAdoption=1u<<14,   // DERIVED: Mira and Eli adopted Pip
 KnowsHousehold=1u<<15   // DERIVED: Mira and Eli share a home
};
inline constexpr std::uint32_t kAllNpcFacts=0xFFFFu;
inline constexpr std::uint32_t kDerivedNpcFacts=
 static_cast<std::uint32_t>(NpcFact::KnowsAdoption) |
 static_cast<std::uint32_t>(NpcFact::KnowsHousehold);
// Knowledge must have a source. A rumor is a belief, not a fact: it never
// drives authoritative dialogue, and learning the truth replaces it.
enum class NpcKnowledgeSource : std::uint8_t { Direct=0, Witnessed=1, Public=2, Rumor=3, Quest=4 };
inline constexpr std::uint32_t sourceBit(NpcKnowledgeSource s) { return 1u<<static_cast<unsigned>(s); }
inline std::uint32_t factSourceMask(NpcFact f) {
 using F=NpcFact; using S=NpcKnowledgeSource;
 switch(f) {
  case F::Introduced: case F::MetBefore: case F::KnowsUsualOrder: case F::HelpedRepair:
  case F::RecognizedMural: case F::SharedRamen: case F::SupportedChef: case F::BrokePromise:
   return sourceBit(S::Direct);
  case F::HelpedResearch: case F::ExposedDeception: case F::QuestCompleted:
   return sourceBit(S::Quest);
  case F::AttendedPerformance: return sourceBit(S::Witnessed);
  case F::SawGoldenVictory: return sourceBit(S::Witnessed)|sourceBit(S::Public);
  case F::SusanoRecognized: return sourceBit(S::Public);
  default: return 0; // None and derived facts have no recordable source
 }
}
inline bool factIsSingleKnownBit(NpcFact f) {
 const auto v=static_cast<std::uint32_t>(f);
 return v!=0 && (v&kAllNpcFacts)==v && (v&(v-1))==0;
}
// One supplementary record per subject. No relationship numbers live here:
// the roster owns those for its eight NPCs, and every other subject's
// standing is expressed by facts and quest stages, not scores. introduced
// and helped are per-player masks (bit per slot 0-3); facts are party-wide.
// acknowledged marks facts already referenced in dialogue, so a line fires
// once and normal conversation resumes; a new day re-arms it (see
// advanceMemoryDay). lastVariant rotates multi-line follow-ups.
struct NpcMemoryRecord {
 std::uint32_t facts{};
 std::uint32_t rumored{}; // subset of facts that are beliefs, not established fact
 std::uint16_t introducedMask{}; // 12-bit player mask (0..4095); older 4-bit values still load
 std::uint16_t helpedMask{}; // 12-bit player mask (0..4095)
 std::uint32_t acknowledged{};
 int ackDay{};
 int lastVariant{};
};
struct NpcMemoryStore { std::array<NpcMemoryRecord,kMemorySubjectCount> records{}; };
inline bool validNpcMemoryRecord(const NpcMemoryRecord& r) {
 if((r.facts&~kAllNpcFacts)!=0 || (r.rumored&~r.facts)!=0) return false;
 // Derived facts are never stored (depth 6): recordFact rejects
 // them, but a crafted load stored them as known fact.
 if((r.facts&kDerivedNpcFacts)!=0) return false;
 if(r.introducedMask>4095 || r.helpedMask>4095) return false;
 if((r.acknowledged&~r.facts)!=0) return false;
 if(r.ackDay<0 || r.ackDay>100000 || r.lastVariant<0 || r.lastVariant>2) return false;
 return true;
}
inline bool validNpcMemoryStore(const NpcMemoryStore& s) {
 for(const auto& r:s.records) if(!validNpcMemoryRecord(r)) return false;
 return true;
}
// Record a fact. Idempotent: recording a fact that is already known changes
// nothing. A rumor never overwrites an established fact; an established
// record clears the rumor bit (the truth replaces the belief). Returns false
// when the subject, fact, source, player, or day is invalid, or the fact is
// derived-only. player -1 means party-wide (no per-player mask bit).
inline bool recordFact(NpcMemoryStore& store,MemorySubject subject,NpcFact fact,NpcKnowledgeSource source,int player,int day) {
 if(subject>=MemorySubject::Count || !factIsSingleKnownBit(fact)) return false;
 const auto v=static_cast<std::uint32_t>(fact);
 if((v&kDerivedNpcFacts)!=0) return false;
 if(player<-1 || player>11 || day<0 || day>100000) return false;
 // A corrupt source shifted 1u by 99 (depth 6, UBSan on base).
 if(source<NpcKnowledgeSource::Direct || source>NpcKnowledgeSource::Quest) return false;
 if(source!=NpcKnowledgeSource::Rumor && (factSourceMask(fact)&sourceBit(source))==0) return false;
 auto& rec=store.records[static_cast<std::size_t>(subject)];
 const bool alreadyKnown=(rec.facts&v)!=0;
 // The per-player masks are character-specific, not party-wide: a second
 // player introducing themselves is new information even when the
 // party-wide fact is already known, so the masks update before the
 // duplicate early-return. A rumor never sets a mask: a belief is not an
 // introduction.
 if(player>=0 && source!=NpcKnowledgeSource::Rumor) {
  if(fact==NpcFact::Introduced) rec.introducedMask|=(std::uint16_t)(1u<<static_cast<unsigned>(player));
  if(fact==NpcFact::HelpedRepair || fact==NpcFact::HelpedResearch) rec.helpedMask|=(std::uint16_t)(1u<<static_cast<unsigned>(player));
 }
 if(alreadyKnown && (rec.rumored&v)==0 && source==NpcKnowledgeSource::Rumor) return true; // rumor cannot overwrite fact
 if(alreadyKnown && source!=NpcKnowledgeSource::Rumor && (rec.rumored&v)==0) return true; // duplicate: no change
 rec.facts|=v;
 if(source==NpcKnowledgeSource::Rumor) rec.rumored|=v; else rec.rumored&=~v;
 if(!alreadyKnown) rec.lastVariant=0; // a new event refreshes the follow-up rotation
 return true;
}
inline bool knowsFact(const NpcMemoryStore& store,MemorySubject subject,NpcFact fact) {
 if(subject>=MemorySubject::Count) return false;
 const auto& rec=store.records[static_cast<std::size_t>(subject)];
 const auto v=static_cast<std::uint32_t>(fact);
 return (rec.facts&v)!=0 && (rec.rumored&v)==0;
}
inline bool believesFact(const NpcMemoryStore& store,MemorySubject subject,NpcFact fact) {
 if(subject>=MemorySubject::Count) return false;
 const auto& rec=store.records[static_cast<std::size_t>(subject)];
 const auto v=static_cast<std::uint32_t>(fact);
 return (rec.facts&v)!=0 && (rec.rumored&v)!=0;
}
inline bool introducedTo(const NpcMemoryStore& store,MemorySubject subject,int player) {
 if(subject>=MemorySubject::Count || player<0 || player>11) return false;
 return (store.records[static_cast<std::size_t>(subject)].introducedMask&(1u<<static_cast<unsigned>(player)))!=0;
}
inline bool acknowledgedFact(const NpcMemoryStore& store,MemorySubject subject,NpcFact fact) {
 if(subject>=MemorySubject::Count) return false;
 return (store.records[static_cast<std::size_t>(subject)].acknowledged&static_cast<std::uint32_t>(fact))!=0;
}
inline bool acknowledgeFact(NpcMemoryStore& store,MemorySubject subject,NpcFact fact) {
 if(subject>=MemorySubject::Count || !factIsSingleKnownBit(fact)) return false;
 auto& rec=store.records[static_cast<std::size_t>(subject)];
 if((rec.facts&static_cast<std::uint32_t>(fact))==0) return false;
 rec.acknowledged|=static_cast<std::uint32_t>(fact); return true;
}
inline bool noteMemoryVariant(NpcMemoryStore& store,MemorySubject subject,int variant) {
 if(subject>=MemorySubject::Count || variant<0 || variant>2) return false;
 store.records[static_cast<std::size_t>(subject)].lastVariant=variant; return true;
}
// A new day re-arms acknowledged facts: a significant event may be briefly
// referenced again much later, but never dominates every conversation.
inline void advanceMemoryDay(NpcMemoryStore& store,int day) {
 if(day<0) return;
 day=std::min(day,100000); // corrupt day made the store unloadable (depth 6)
 for(auto& rec:store.records) if(day>rec.ackDay) { rec.acknowledged=0; rec.ackDay=day; }
}
// Tier 3 derivation: Mira and Eli's household and adoption are read from
// WinterRomance, never stored here. Shared home is node 3 acknowledged
// (stage 4); adoption is householdAdopted (stage 5). These match the
// validWinter invariant (householdAdopted exactly when stage>=5).
inline std::uint32_t tier3DerivedFacts(int winterStage,bool adopted) {
 std::uint32_t facts=0;
 if(winterStage>=4) facts|=static_cast<std::uint32_t>(NpcFact::KnowsHousehold);
 if(adopted) facts|=static_cast<std::uint32_t>(NpcFact::KnowsAdoption);
 return facts;
}
// Dialogue selection. Priority: RequiredStory > Unresolved > QuestOutcome >
// Recent > Relationship > Ambient (nullptr line means fall through to the
// existing ambient rotation). The query is pure: it never mutates the
// store. The caller acknowledges factUsed and notes variantToNote after
// showing the line. Authoritative state arrives in the snapshot; the store
// holds only supplementary facts, so an old save without this record still
// gets the right line from the snapshot, and the caller then records it.
enum class DialoguePriority : std::uint8_t { Ambient=0, Relationship=1, Recent=2, QuestOutcome=3, Unresolved=4, RequiredStory=5 };
struct NpcDialogueLine {
 DialoguePriority priority;
 const char* line;
 bool silent;
 NpcFact factUsed;
 int variantToNote;
};
struct NpcDialogueSnapshot {
 bool goldenVictory{};      // progress.openingVictory: the fight happened at the cook's counter
 bool ownerEvidence{};      // npcs.ownerExploitationEstablished(): all three Vance facts
 int ramenExeStage{};       // technocopia.ramenExeStage: 3+ means the controller is fixed
 bool coupleMidConversation{}; // winter.modalActive(): Mira and Eli are mid-conversation
};
inline constexpr const char* kVanceEvidenceLine="I heard you've been asking questions. About my staff? They're very loyal.";
// Feel Alive D2: Dev's aftermath line. Dev stays terse and guarded;
// nothing is resolved, and the line claims no resolution.
inline constexpr const char* kDevEvidenceLine="You heard him, then. ...Thanks for asking.";
inline constexpr const char* kEngineerFixedLine="It's fixed. Still working.";
inline constexpr const char* kEngineerRecipeLine="You know what the problem is now? We need a better recipe.";
inline constexpr const char* kCookVictoryLine="Four ajitama again? After the chicken, I thought you'd want something quieter.";
inline constexpr const char* kCookUsualLine="Four ajitama again?";
inline constexpr const char* kStuggleRepeatLine="YOU AGAIN. THE NOODLES HAVE FILED AN APPEAL!";
inline constexpr const char* kStugglePerformanceLine="You were there for the VIBE CHECK. The soup index noticed. It always notices.";
inline constexpr const char* kMuralLine="You saw the faces on Southbridge Street? Totality. Hard to miss once you've seen it.";
inline NpcDialogueLine memoryDialogue(const NpcMemoryStore& store,MemorySubject subject,const NpcDialogueSnapshot& snap) {
 const NpcDialogueLine none{DialoguePriority::Ambient,nullptr,false,NpcFact::None,0};
 if(subject>=MemorySubject::Count) return none;
 const auto& rec=store.records[static_cast<std::size_t>(subject)];
 switch(subject) {
  case MemorySubject::Mira: case MemorySubject::Eli:
   // Tier 3: the winter module owns their text. Silence is valid when they
   // are mid-conversation; the player witnesses, never steers.
   if(snap.coupleMidConversation) return {DialoguePriority::RequiredStory,nullptr,true,NpcFact::None,0};
   return none;
  case MemorySubject::Vance:
   if((knowsFact(store,subject,NpcFact::ExposedDeception) || snap.ownerEvidence) && !acknowledgedFact(store,subject,NpcFact::ExposedDeception))
    return {DialoguePriority::Unresolved,kVanceEvidenceLine,false,NpcFact::ExposedDeception,0};
   break;
  case MemorySubject::Dev:
   // Feel Alive D2: the aftermath line. It fires only after the player
   // has heard Vance's deflection (his ExposedDeception line
   // acknowledged) and the exposure has been recorded for Dev by the
   // talk itself (recordNpcTalkMemory), so the aftermath follows the
   // confrontation beat and the standard acknowledge protocol
   // suppresses repeats. A new day re-arms both acknowledgements, so
   // the ordering (Vance first, then Dev) is preserved across days.
   if(knowsFact(store,subject,NpcFact::ExposedDeception) && acknowledgedFact(store,MemorySubject::Vance,NpcFact::ExposedDeception) && !acknowledgedFact(store,subject,NpcFact::ExposedDeception))
    return {DialoguePriority::QuestOutcome,kDevEvidenceLine,false,NpcFact::ExposedDeception,0};
   break;
  case MemorySubject::EmbeddedEngineer:
   if((knowsFact(store,subject,NpcFact::QuestCompleted) || snap.ramenExeStage>=3) && !acknowledgedFact(store,subject,NpcFact::QuestCompleted)) {
    if(rec.lastVariant>=2) break; // the event is background now; ambient resumes
    if(rec.lastVariant==1) return {DialoguePriority::QuestOutcome,kEngineerRecipeLine,false,NpcFact::QuestCompleted,2};
    return {DialoguePriority::QuestOutcome,kEngineerFixedLine,false,NpcFact::QuestCompleted,1};
   }
   break;
  case MemorySubject::Cook:
   if((knowsFact(store,subject,NpcFact::SawGoldenVictory) || snap.goldenVictory) && !acknowledgedFact(store,subject,NpcFact::SawGoldenVictory))
    return {DialoguePriority::QuestOutcome,kCookVictoryLine,false,NpcFact::SawGoldenVictory,0};
   if(knowsFact(store,subject,NpcFact::KnowsUsualOrder) && knowsFact(store,subject,NpcFact::MetBefore) && !acknowledgedFact(store,subject,NpcFact::KnowsUsualOrder))
    return {DialoguePriority::Recent,kCookUsualLine,false,NpcFact::KnowsUsualOrder,0};
   break;
  case MemorySubject::Stuggle:
   // The mandatory VIBE CHECK lives in StuggleBrother and is untouched;
   // this is only the player-initiated repeat talk. Attending his act
   // (Phase 7) is the more specific memory, so it fires first; the
   // repeat line follows on a later repeat.
   if(knowsFact(store,subject,NpcFact::AttendedPerformance) && !acknowledgedFact(store,subject,NpcFact::AttendedPerformance))
    return {DialoguePriority::Recent,kStugglePerformanceLine,false,NpcFact::AttendedPerformance,0};
   if(knowsFact(store,subject,NpcFact::MetBefore) && !acknowledgedFact(store,subject,NpcFact::MetBefore))
    return {DialoguePriority::Recent,kStuggleRepeatLine,false,NpcFact::MetBefore,0};
   break;
  default: break;
 }
 // RecognizedMural (Historical Worcester M16): a roster NPC the player
 // told about the Totality wall recognizes it. Recent priority, below
 // every subject-specific line above: those return directly, so this
 // only fires when no subject line applies. Fires once per day (an
 // acknowledged fact re-arms on a new day). Mira and Eli never reach
 // here: their case returns above, so the winter silence stays intact.
 if(knowsFact(store,subject,NpcFact::RecognizedMural) && !acknowledgedFact(store,subject,NpcFact::RecognizedMural))
  return {DialoguePriority::Recent,kMuralLine,false,NpcFact::RecognizedMural,0};
 return none;
}
// RTNPCMEM 1: versioned, bounded, transactional. Seven numbers per subject
// in fixed order; no pointers, no strings, no unbounded growth. An absent
// record means an empty store (existing saves migrate with no memory).
inline std::string saveNpcMemory(const NpcMemoryStore& store) {
 std::ostringstream s; s.imbue(std::locale::classic());
 for(const auto& rec:store.records) s<<rec.facts<<' '<<rec.rumored<<' '<<static_cast<int>(rec.introducedMask)<<' '<<static_cast<int>(rec.helpedMask)<<' '<<rec.acknowledged<<' '<<rec.ackDay<<' '<<rec.lastVariant<<' ';
 const auto payload=s.str(); return "RTNPCMEM 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadNpcMemory(const std::string& text,NpcMemoryStore& destination) {
 if(text.size()>4096) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTNPCMEM" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 NpcMemoryStore store;
 for(auto& rec:store.records) {
  int introduced{-1},helped{-1};
  if(!(s>>rec.facts>>rec.rumored>>introduced>>helped>>rec.acknowledged>>rec.ackDay>>rec.lastVariant)) return false;
  if(introduced<0 || introduced>4095 || helped<0 || helped>4095) return false;
  rec.introducedMask=static_cast<std::uint16_t>(introduced); rec.helpedMask=static_cast<std::uint16_t>(helped);
 }
 s>>std::ws; if(!s.eof() || !validNpcMemoryStore(store)) return false;
 if(text!=saveNpcMemory(store)) return false; // canonical only (depth 6)
 destination=store; return true;
}
}
