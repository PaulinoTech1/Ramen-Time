// The Susano choice (Susano M11): the decision at the open secret gate.
// There is no written design for this choice anywhere in the repo or the
// docs (only the boss_catalog "Not yet built" line): what follows is the
// design call made for this milestone, flagged as such in
// docs/boss_catalog.md. The choice is the gate-entry decision. Once the
// secret gate stands open (fourteen seals, the Ramen Convergence done,
// the Domain used on the final Golden Chicken, the charge spent), the
// convergence circle on Worcester Common becomes the entrance to the
// hidden arena. Square at the circle offers the choice: face the Susano
// Chicken through its five stages for the crownless bowl, or turn back.
// A second Square within 240 ticks accepts it and the fight starts; let
// the offer lapse and the party turns back with nothing recorded but the
// discovery (RTBOSS susanoDiscovered). Accepting records the unlock and
// starts an attempt (RTBOSS susanoChallengeUnlocked, susanoAttemptCount).
// A party wipe restarts the fight at stage 1; the best stage reached is
// recorded, and the choice can be accepted again. Victory is the endgame:
// the Susano Chicken does not offer a rematch (unlike the final Golden
// Chicken), so the choice is offered only while it is unbeaten.
// The choice state itself is transient (never persisted): on a restore
// from disk the offer is gone and the circle offers it again.
#pragma once
#include <string>
#include "players.h"
namespace ramen {
struct SusanoChoice {
 // Transient interaction state (not persisted; a save mid-offer cancels
 // it cleanly on load).
 bool active{};
 int activePlayer{-1};
 int dialogueTicks{};
 // The slot that accepted the last offer (-1 when no offer has been
 // accepted). Phase F host authority: the confirmer is recorded, not
 // assumed to be the offerer.
 int confirmedBy{-1};
 // Offer the choice. Returns false if an offer is already active.
 bool offer(int player) {
  if(active || player<0 || player>=12) return false;
  active=true; activePlayer=player; dialogueTicks=240;
  return true;
 }
 // Accept the offered choice. Returns false when no offer is active
 // or the confirmer is not a valid slot. The confirmer is recorded
 // for attribution; the caller gates WHO may confirm (Phase F: the
 // host slot, when the session is profile-governed).
 bool confirm(int player) {
  if(!active || player<0 || player>=12) return false;
  confirmedBy=player;
  active=false; activePlayer=-1; dialogueTicks=0;
  return true;
 }
 void stepChoice() {
  if(!active) return;
  dialogueTicks=std::clamp(dialogueTicks,0,100000); // soak depth 4
  if(dialogueTicks<=1) { dialogueTicks=0; active=false; activePlayer=-1; return; }
  --dialogueTicks;
 }
 // The offer text: the five stages, the reward, the warning.
 std::string offerText(unsigned presence) const {
  if(!active || activePlayer<0 || activePlayer>=12) return "";
  const std::string p="PLAYER "+std::to_string(activePlayer+1);
  const bool multiplayer=(presence&~ (1u<<static_cast<unsigned>(activePlayer)))!=0;
  const std::string second=companionLabel(presence,activePlayer);
  if(multiplayer) return p+": \"The gate stands open. Five stages. The Skeletal Oath, the Armored Court, the Examiner, the City, the Unbroken Fifth.\"\nThe secret gate stands open at the convergence circle. Beyond it waits the Susano Chicken: five stages, twenty attacks, the crownless bowl: every item in the game to carry. A wipe restarts the fight at stage 1. Press Confirm to enter the hidden arena, or walk away.\n"+second+": \"Five stages. We have come this far.\"";
  return p+": \"The gate stands open. Five stages. The Skeletal Oath, the Armored Court, the Examiner, the City, the Unbroken Fifth.\"\nThe secret gate stands open at the convergence circle. Beyond it waits the Susano Chicken: five stages, twenty attacks, the crownless bowl: every item in the game to carry. A wipe restarts the fight at stage 1. Press Confirm to enter the hidden arena, or walk away.";
 }
};
inline bool validSusanoChoice(const SusanoChoice& c) {
 if(c.activePlayer<-1 || c.activePlayer>11) return false;
 if(c.active && c.activePlayer<0) return false; // an active offer always has its player
 if(c.confirmedBy<-1 || c.confirmedBy>11) return false;
 if(c.dialogueTicks<0) return false;
 return true;
}
} // namespace ramen
