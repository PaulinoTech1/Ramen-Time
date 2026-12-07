#pragma once
#include <array>
#include <cctype>
#include <string>
#include <string_view>
#include "players.h"

namespace ramen {

// PLAY-SOLO-1 (Phase 1): Single source of truth for party-true address across
// dialogue, guides, boss intros/outros, results, and NPC brain filtering.
// Pure, deterministic, display-time only: templates are NEVER serialized into
// save records, and companion slots are transient.
struct PartyView {
 unsigned humans{};
 unsigned companions{};
 unsigned humanMask{};
 unsigned companionMask{};
 std::array<int, 12> order{{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}};
 int count{};

 unsigned total() const { return humans + companions; }
 bool solo() const { return total() <= 1; }
 bool soloHuman() const { return humans <= 1 && companions == 0; }
 bool hasCompanions() const { return companions > 0; }
};

inline PartyView makePartyView(unsigned presenceMask, unsigned companionMask = 0u) {
 PartyView v;
 presenceMask &= 4095u;
 companionMask &= 4095u;
 // Never double-count a slot: a human present in a slot owns it.
 const unsigned cleanComp = companionMask & ~presenceMask;
 v.humanMask = presenceMask;
 v.companionMask = cleanComp;
 for (unsigned i = 0; i < 12; ++i) {
  if ((v.humanMask & (1u << i)) != 0) {
   v.order[static_cast<std::size_t>(v.count++)] = static_cast<int>(i);
   ++v.humans;
  }
 }
 for (unsigned i = 0; i < 12; ++i) {
  if ((v.companionMask & (1u << i)) != 0) {
   v.order[static_cast<std::size_t>(v.count++)] = static_cast<int>(i);
   ++v.companions;
  }
 }
 return v;
}

inline const char* countWord(unsigned n) {
 switch (n) {
  case 0: return "zero";
  case 1: return "one";
  case 2: return "two";
  case 3: return "three";
  case 4: return "four";
  case 5: return "five";
  case 6: return "six";
  case 7: return "seven";
  case 8: return "eight";
  case 9: return "nine";
  case 10: return "ten";
  case 11: return "eleven";
  case 12: return "twelve";
  default: return "many";
 }
}

inline std::string you(const PartyView& v) {
 const unsigned n = v.total();
 if (n <= 1) return "you";
 if (n == 2) return "you two";
 return "you all";
}

inline std::string youCap(const PartyView& v) {
 const unsigned n = v.total();
 if (n <= 1) return "You";
 if (n == 2) return "You two";
 return "You all";
}

inline std::string your(const PartyView& v) {
 (void)v;
 return "your";
}

inline std::string youAllOrYou(const PartyView& v) { return you(v); }

inline std::string partyPhrase(const PartyView& v) {
 const unsigned n = v.total();
 if (n <= 1) return "you";
 if (n == 2) return "you two";
 if (n >= 12) return "all twelve of you";
 return std::string("the ") + countWord(n) + " of you";
}

inline std::string partyPhraseCap(const PartyView& v) {
 std::string s = partyPhrase(v);
 if (!s.empty()) s[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(s[0])));
 return s;
}

inline std::string cookWord(const PartyView& v) {
 return v.total() <= 1 ? "cook" : "cooks";
}

// Natural English list of present player names:
// 1 -> "June"
// 2 -> "June and Theo"
// 3 -> "June, Theo and Wren"
inline std::string namesOf(const PartyView& v, bool includeCompanions = true) {
 std::array<const char*, 12> names{};
 int n = 0;
 for (int i = 0; i < v.count; ++i) {
  const int slot = v.order[static_cast<std::size_t>(i)];
  if (slot < 0 || slot >= 12) continue;
  const bool isComp = (v.companionMask & (1u << static_cast<unsigned>(slot))) != 0;
  if (isComp && !includeCompanions) continue;
  names[static_cast<std::size_t>(n++)] = playerName(static_cast<unsigned>(slot));
 }
 if (n == 0) return "you";
 if (n == 1) return names[0];
 if (n == 2) return std::string(names[0]) + " and " + names[1];
 std::string out;
 for (int i = 0; i < n; ++i) {
  if (i > 0) out += (i == n - 1) ? " and " : ", ";
  out += names[static_cast<std::size_t>(i)];
 }
 return out;
}

// Companion speaker label migrated onto PartyView.
// Returns "PLAYER N" for a human partner, or the companion's name when an NPC
// crew partner is present, or "" when the initiator is truly alone.
inline std::string partyCompanionLabel(const PartyView& v, int initiator) {
 for (unsigned i = 0; i < 12; ++i) {
  if (static_cast<int>(i) != initiator && (v.humanMask & (1u << i)) != 0) {
   return "PLAYER " + std::to_string(i + 1);
  }
 }
 for (unsigned i = 0; i < 12; ++i) {
  if (static_cast<int>(i) != initiator && (v.companionMask & (1u << i)) != 0) {
   return std::string(playerName(i));
  }
 }
 return "";
}

// Display-time template expansion:
//   {YOU}       -> "you" / "you two" / "you all"
//   {YOU_CAP}   -> "You" / "You two" / "You all"
//   {YOUR}      -> "your"
//   {PARTY}     -> "you" / "you two" / "the three of you" / ... / "all twelve of you"
//   {PARTY_CAP} -> capitalized {PARTY}
//   {NAMES}     -> "June" / "June and Theo" / "June, Theo and Wren"
//   {COUNT}     -> "one" .. "twelve"
//   {COOK}      -> "cook" / "cooks"
inline std::string renderPartyTemplate(std::string_view tmpl, const PartyView& v) {
 std::string out;
 out.reserve(tmpl.size() + 24);
 std::size_t i = 0;
 while (i < tmpl.size()) {
  if (tmpl[i] == '{') {
   const std::size_t close = tmpl.find('}', i + 1);
   if (close != std::string_view::npos) {
    const std::string_view tok = tmpl.substr(i + 1, close - i - 1);
    if (tok == "YOU") { out += you(v); i = close + 1; continue; }
    if (tok == "YOU_CAP") { out += youCap(v); i = close + 1; continue; }
    if (tok == "YOUR") { out += your(v); i = close + 1; continue; }
    if (tok == "PARTY") { out += partyPhrase(v); i = close + 1; continue; }
    if (tok == "PARTY_CAP") { out += partyPhraseCap(v); i = close + 1; continue; }
    if (tok == "NAMES") { out += namesOf(v, true); i = close + 1; continue; }
    if (tok == "COUNT") { out += countWord(v.total()); i = close + 1; continue; }
    if (tok == "COOK") { out += cookWord(v); i = close + 1; continue; }
   }
  }
  out.push_back(tmpl[i++]);
 }
 return out;
}

// Checks whether a bank/dialogue line presumes a multi-person player party.
// Used by the NPC TPU brain post-ranking filter so a solo player never hears
// a group-addressing line even if a future vocab entry contains one.
inline bool textPresumesGroupParty(std::string_view text) {
 std::string low;
 low.reserve(text.size());
 for (unsigned char c : text) low.push_back(static_cast<char>(std::tolower(c)));
 auto hasWordPhrase = [&](std::string_view needle) {
  auto isW = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; };
  std::size_t pos = 0;
  while ((pos = low.find(needle, pos)) != std::string::npos) {
   const bool l = (pos == 0) || !isW(low[pos - 1]);
   const std::size_t e = pos + needle.size();
   const bool r = (e >= low.size()) || !isW(low[e]);
   if (l && r) return true;
   ++pos;
  }
  return false;
 };
 static constexpr std::array<std::string_view, 9> kGroupPhrases{{
  "you all", "your party", "both of you", "you two", "all of you",
  "the party", "whole party", "teammate", "teammates"
 }};
 for (auto p : kGroupPhrases) if (hasWordPhrase(p)) return true;
 return false;
}

inline bool npcBrainLinePartyAgrees(const char* text, int partySize) {
 if (text == nullptr || !*text) return false;
 if (partySize <= 1 && textPresumesGroupParty(text)) return false;
 return true;
}

} // namespace ramen
