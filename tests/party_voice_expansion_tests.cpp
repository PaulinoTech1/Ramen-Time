// Phase 1 party-true address across C++, NPC brain, Java UI, and TTS,
// Phase 2 evening NPCs, and voice selection policy (which voice speaks
// which line). The C++ side pins the address derivation and the speaker
// prefixes the Java speaker reads; the Java side (VoicePolicyChecks)
// pins the slot/pitch/rate selection itself.
#include <cstdlib>
#include <iostream>
#include <set>
#include <string>
#include "gameplay/boss_dialogue.h"
#include "gameplay/conversations.h"
#include "gameplay/npc_tpu_brain.h"
#include "gameplay/party_address.h"
#include "gameplay/voice_text.h"
#include "gameplay/worcester_npcs.h"
#include "gameplay/world_clock.h"
namespace {
long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::cerr << "party voice expansion assertion failed: " << what << "\n";
    std::exit(1);
  }
}
using namespace ramen;
WorldClock clockAt(int hour) {
  WorldClock c;
  c.day = 1;
  c.minuteOfDay = hour * 60;
  c.tickInMinute = 0;
  return c;
}
std::string speakerPrefix(const std::string& line) {
  const auto colon = line.find(':');
  if (colon == std::string::npos) return "";
  return line.substr(0, colon);
}
}  // namespace
int main() {
  // --- PartyView: humans, companions, and the never-double-count rule ---
  {
    const PartyView empty = makePartyView(0u, 0u);
    require(empty.total() == 0 && empty.solo() && empty.soloHuman(),
            "an empty party is solo");
    require(namesOf(empty) == "you", "an empty party is addressed as you");
    const PartyView solo = makePartyView(1u, 0u);
    require(solo.humans == 1 && solo.companions == 0 && solo.total() == 1 && solo.solo(),
            "one human is solo");
    require(solo.soloHuman() && !solo.hasCompanions(), "one human has no companions");
    require(namesOf(solo) == "June", "slot 0 is June");
    require(cookWord(solo) == "cook", "a solo player is one cook");
    require(partyPhrase(solo) == "you", "a solo party is addressed as you");
    // A human in a slot the crew also claims owns that slot: the human
    // mask wins and the slot is counted once, as a human.
    const PartyView overlap = makePartyView(1u, 7u);
    require(overlap.humans == 1 && overlap.companions == 2,
            "a companion mask overlapping a human slot never double-counts");
    const PartyView crew = makePartyView(1u, 6u & ~1u);
    require(crew.humans == 1 && crew.companions == 2 && crew.total() == 3,
            "one human plus two crew is a party of three");
    require(crew.hasCompanions() && !crew.solo() && !crew.soloHuman(),
            "a crewed solo run is not soloHuman");
    require(namesOf(crew) == "June, Theo and Wren", "crew names list in slot order");
    require(namesOf(crew, false) == "June", "namesOf can exclude companions");
    require(cookWord(crew) == "cooks", "a party is cooks");
    require(partyPhrase(crew) == "the three of you", "three are the three of you");
    const PartyView duo = makePartyView(3u, 0u);
    require(namesOf(duo) == "June and Theo", "two humans list with and");
    require(partyPhrase(duo) == "you two", "two are you two");
    require(you(duo) == "you two" && youCap(duo) == "You two", "you/You agree for two");
    const PartyView full = makePartyView(4095u, 0u);
    require(full.total() == 12 && partyPhrase(full) == "all twelve of you",
            "twelve are all twelve of you");
    require(countWord(12) == "twelve" && countWord(0) == "zero",
            "count words cover zero and twelve");
    // Garbage bits above slot 11 are ignored, never trusted.
    const PartyView garbage = makePartyView(1u | (1u << 20), 0u);
    require(garbage.total() == 1, "presence bits above slot 11 are masked out");
  }
  // --- renderPartyTemplate: every token, solo and party ---
  {
    const PartyView solo = makePartyView(1u, 0u);
    const PartyView party = makePartyView(7u, 0u);
    require(renderPartyTemplate("{YOU} look hungry.", solo) == "you look hungry.",
            "solo {YOU} renders as you");
    require(renderPartyTemplate("{YOU} look hungry.", party) == "you all look hungry.",
            "party {YOU} renders as you all");
    require(renderPartyTemplate("{YOU_CAP} saw it.", party) == "You all saw it.",
            "party {YOU_CAP} renders as You all");
    require(renderPartyTemplate("{PARTY} did it.", party) == "the three of you did it.",
            "party {PARTY} renders as the three of you");
    require(renderPartyTemplate("{PARTY_CAP} did it.", party) == "The three of you did it.",
            "party {PARTY_CAP} is capitalised");
    require(renderPartyTemplate("{NAMES} ate.", party) == "June, Theo and Wren ate.",
            "party {NAMES} renders the name list");
    require(renderPartyTemplate("{COUNT} bowls.", party) == "three bowls.",
            "party {COUNT} renders the count word");
    require(renderPartyTemplate("{COOK}!", solo) == "cook!",
            "solo {COOK} renders as cook");
    require(renderPartyTemplate("{COOK}!", party) == "cooks!",
            "party {COOK} renders as cooks");
    require(renderPartyTemplate("plain line, no tokens", party) == "plain line, no tokens",
            "a line without tokens passes through");
    require(renderPartyTemplate("{YOUR} broth.", solo) == "your broth.",
            "solo {YOUR} renders as your");
    require(renderPartyTemplate("{BOGUS} stays.", solo) == "{BOGUS} stays.",
            "an unknown token is left untouched, never swallowed");
    // No rendered line ever leaves a party token behind for TTS.
    for (const char* tmpl : {"{YOU} {YOU_CAP} {YOUR} {PARTY} {PARTY_CAP} {NAMES} {COUNT} {COOK}"}) {
      const auto rendered = renderPartyTemplate(tmpl, party);
      require(rendered.find('{') == std::string::npos,
              "a fully templated line renders with no braces left");
    }
  }
  // --- NPC brain filter: group-addressing lines never reach a solo player ---
  {
    require(textPresumesGroupParty("You all did great"), "you all presumes a group");
    require(textPresumesGroupParty("Both of you, over here"), "both of you presumes a group");
    require(textPresumesGroupParty("Your party is ready"), "your party presumes a group");
    require(textPresumesGroupParty("Thanks, teammate"), "teammate presumes a group");
    require(!textPresumesGroupParty("You did great, cook"), "a solo-safe line passes");
    require(!textPresumesGroupParty("June, your broth is ready"), "a named line passes");
    require(!textPresumesGroupParty(""), "an empty line presumes nothing");
    require(npcBrainLinePartyAgrees("You all did great", 3), "a group line agrees with a party of three");
    require(!npcBrainLinePartyAgrees("You all did great", 1),
            "the brain filter rejects a group line for a solo player");
    require(npcBrainLinePartyAgrees("You did great, cook", 1),
            "the brain filter accepts a solo-safe line for a solo player");
    require(npcBrainLinePartyAgrees("You all did great", 2),
            "the brain filter accepts a group line for a pair");
    // The brain's speaker slots: roster 0-8, chat 9-14, walkup 15-52.
    require(npcBrainSlotForChat(0) == 9 && npcBrainSlotForChat(5) == 14,
            "chat speakers map to brain slots 9-14");
    require(npcBrainSlotForChat(6) == -1 && npcBrainSlotForChat(-1) == -1,
            "an out-of-range chat speaker has no brain slot");
    require(npcBrainSlotForRoster(NpcId::Geno) == 8, "Geno is brain slot 8");
  }
  // --- Voice selection, C++ side: the speaker prefix picks the voice ---
  {
    // Every chat speaker keeps one stable prefix across all variants, so
    // the Java speaker assigns one consistent voice per character.
    const char* want[5] = {"COOK", "MIRA", "ELI", "TESS", "BRAM"};
    for (int s = 0; s < 5; ++s) {
      std::set<std::string> prefixes;
      for (int v = 0; v < 3; ++v) {
        const std::string line =
            kChatLines[static_cast<std::size_t>(s)][static_cast<std::size_t>(v)];
        require(!line.empty(), "every chat variant has a line");
        prefixes.insert(speakerPrefix(line));
        require(line.size() > speakerPrefix(line).size() + 2,
                "a chat line carries a body after its speaker prefix");
      }
      require(prefixes.size() == 1 && *prefixes.begin() == want[s],
              "one speaker, one prefix, one voice across all variants");
    }
    // Speaker 5 is narration: no colon, no prefix, so it speaks as the narrator.
    for (int v = 0; v < 3; ++v) {
      const std::string line = kChatLines[5][static_cast<std::size_t>(v)];
      require(!line.empty() && speakerPrefix(line).empty(),
              "a narration line carries no character prefix");
    }
    require(kChatSpeakers == 6, "six chat speakers are authored");
    // Boss lines carry the same contract: the prefix before ':' is the
    // character the Java speaker assigns a voice to.
    for (int b = 0; b < kBossCount; ++b) {
      const auto id = static_cast<BossId>(b);
      require(speakerPrefix(bossIntroLine(id)) == speakerPrefix(bossOutroLine(id)),
              "a boss intro and outro share one speaker prefix (one voice)");
    }
  }
  // --- Phase 2 evening NPCs: the full 20:00 roster, area by area ---
  {
    NpcRoster r;
    r.step(clockAt(20), AreaId::Market);
    require(r.present(NpcId::KindEmployee), "Mara keeps evening hours at the Market");
    require(r.present(NpcId::UnfriendlyChef), "Okafor keeps evening hours at the Market");
    require(r.present(NpcId::Geno), "Geno is always at the Market, evening included");
    require(!r.present(NpcId::StubbornRegular), "Abernathy is gone by evening (7-12)");
    require(!r.present(NpcId::RecipeBroker), "Silas is gone by evening (10-16)");
    r.step(clockAt(20), AreaId::Canal);
    require(r.present(NpcId::TiredEmployee), "Dev works late in the Canal (9-23)");
    require(r.present(NpcId::ConditionalFriend), "Priya is out in the Canal at 20:00 (11-22)");
    require(!r.present(NpcId::ExploitativeOwner), "Vance is gone by evening (9-18)");
    r.step(clockAt(20), AreaId::KelleySquare);
    require(!r.present(NpcId::EstablishedCouple), "Ana and Ben are home by evening (12-18)");
    // Boundaries: end hours are exclusive, start hours inclusive.
    r.step(clockAt(21), AreaId::Market);
    require(!r.present(NpcId::UnfriendlyChef) && r.present(NpcId::KindEmployee),
            "Okafor leaves at 21:00 sharp; Mara stays to 22:00");
    r.step(clockAt(22), AreaId::Market);
    require(!r.present(NpcId::KindEmployee), "Mara leaves at 22:00 sharp");
    r.step(clockAt(22), AreaId::Canal);
    require(!r.present(NpcId::ConditionalFriend) && r.present(NpcId::TiredEmployee),
            "Priya leaves at 22:00; Dev stays to 23:00");
    r.step(clockAt(23), AreaId::Canal);
    require(!r.present(NpcId::TiredEmployee), "Dev leaves at 23:00 sharp");
    r.step(clockAt(3), AreaId::Market);
    require(r.present(NpcId::Geno), "Geno is present at 03:00 (0-24)");
    require(!r.present(NpcId::KindEmployee), "Mara is not on shift at 03:00");
    // Evening talk still works: the nearest evening NPC answers by name.
    r.step(clockAt(20), AreaId::Market);
    require(r.nearestNpc(0.f, -2.f) == NpcId::KindEmployee,
            "the evening Market talk target by the counter is Mara");
    require(r.nearestNpc(3.f, -2.f) == NpcId::UnfriendlyChef,
            "the evening Market talk target by the stove is Okafor");
  }
  std::cout << "party_voice_expansion tests: " << checks << " checks passed\n";
  return 0;
}
