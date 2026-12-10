#pragma once
#include <array>
#include <string>
#include "completion_ledger.h"
#include "kaedama_cycle.h"
#include "party_address.h"
namespace ramen {
// LIVING-WORCESTER-2 Phase 6: Skippable 4-card Fifth Bowl Epilogue & Kuru Kuru
// Roll Call shown upon defeating Susano Chicken. Party-true at every party size
// (1 solo, 1+crew, 2, 4, 12) and zero save-format impact (transient modal).
struct FifthBowlEpilogue {
 static constexpr int kCardCount = 4;
 bool active{false};
 int card{0};
 std::array<bool, 12> confirmHeld{}, dodgeHeld{};
 // Slots seen present+connected on a previous tick. A slot that
 // joins or returns holding Confirm/Dodge (mashing to join) must
 // release first, so it never advances or skips a card unread
 // (endgame depth 4, the debate depth 3 joiner rule).
 std::array<bool, 12> seen{};

 void open() {
  active = true;
  card = 0;
  confirmHeld.fill(true);
  dodgeHeld.fill(true);
  seen.fill(false);
 }
 void close() {
  active = false;
  card = 0;
 }

 bool step(const std::array<Input, 12>& in, unsigned presence) {
  if (!active) return false;
  bool confirm = false, dodge = false;
  for (unsigned i = 0; i < 12; ++i) {
   const bool present = (presence & (1u << i)) != 0 && in[i].connected;
   const bool ok = present && !in[i].cancel;
   const bool cDown = ok && (in[i].interact || in[i].fire);
   const bool dDown = ok && in[i].dodge;
   if (present && !seen[i]) { confirmHeld[i] = true; dodgeHeld[i] = true; }
   if (cDown && !confirmHeld[i]) confirm = true;
   if (dDown && !dodgeHeld[i]) dodge = true;
   confirmHeld[i] = cDown;
   dodgeHeld[i] = dDown;
   seen[i] = present;
  }
  if (dodge) { close(); return true; }
  if (confirm) {
   // Corrupt card closes instead of overflowing or counting up
   // through negative cards that render nothing.
   if (card < 0 || card >= kCardCount - 1) { close(); return true; }
   ++card;
  }
  return false;
 }

 std::string cardText(int index, const PartyView& party, const WorcesterLedger& ledger, const KaedamaState& kaedama, int regularsServed) const {
  if (index < 0 || index >= kCardCount) return "";  // corrupt card fails closed, never the post-game card
  if (index == 0) {
   return "THE FIFTH BOWL: EPILOGUE (1/4)\n" +
          namesOf(party) + (party.solo() ? " stood alone and defeated " : " stood together and defeated ") +
          "the Susano Chicken: the chicken that was not supposed to lose.\n"
          "Press Confirm: next | Dodge: return to Worcester";
  }
  if (index == 1) {
   const auto count = [](int v, int total) {
    return std::to_string(std::clamp(v, 0, std::max(0, total)));
   };
   const auto total = [](int v) { return std::to_string(std::max(0, v)); };
   return "WOOSTAH ROLL CALL (2/4)\n"
          "Seals: " + count(ledger.seals, ledger.sealsTotal) + "/" + total(ledger.sealsTotal) + " | Pigs: " + count(ledger.pigs, ledger.pigsTotal) + "/" + total(ledger.pigsTotal) + " | Districts: " +
          count(ledger.districts, ledger.districtsTotal) + "/" + total(ledger.districtsTotal) + " | Worcester Ledger: " + std::to_string(ledger.completionPercent()) + "%\n"
          "WooBoxes: " + count(ledger.wooBoxesFound, ledger.wooBoxesTotal) + "/" + total(ledger.wooBoxesTotal) + " | Counter Regulars Fed: " + total(regularsServed) +
          " | Cycle: " + std::string(kaedamaHeatTitle(kaedama.tier)) + "\n"
          "Press Confirm: next | Dodge: return to Worcester";
  }
  if (index == 2) {
   return "FOR KURU KURU RAMEN & THE 508 (3/4)\n"
          "From 160 Green Street to Elm Park's red bridges, from Kelley Square's peanut to Shrewsbury Street's mismatched 1916 griffins: "
          "dedicated to the workers and owner of Kuru Kuru Ramen.\n"
          "Press Confirm: next | Dodge: return to Worcester";
  }
  return "POST-GAME UNLOCKED (4/4)\n"
         "- The Crownless Bowl: every bowl, ingredient, technique, and soy sauce unlocked.\n"
         "- Open-World Sparring: hold Guard (L1) + Confirm at any liberated boss venue to rematch; R3 arms a Chef's Special modifier for bonus rewards.\n"
         "- The Golden Chicken rematch waits at the Market counter: order The Four-Ajitama Bowl again.\n"
         "- Daily 508-555-RAMN Specials & Counter Regulars rotate every in-game day.\n"
         "- Ready for a Second Helping? Order Kaedama (NG+) at the Kuru Kuru counter!\n"
         "Press Confirm or Dodge to step back into Worcester.";
 }

 std::string currentText(const PartyView& party, const WorcesterLedger& ledger, const KaedamaState& kaedama, int regularsServed) const {
  if (!active) return "";
  return cardText(card, party, ledger, kaedama, regularsServed);
 }
};
} // namespace ramen
