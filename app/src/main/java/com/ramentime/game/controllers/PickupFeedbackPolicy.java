package com.ramentime.game.controllers;
/** Pure policy for the pickup-related audio cues (Dynamic Combat
 * Evolution Stage B, Boss decision D4: repair pickup feedback on
 * existing contracts; there is no reload state machine). The caller
 * (GameActivity's frame loop) supplies the packet edges and the
 * pre-step snapshot inventory; this class owns the decisions so the
 * PC checks can pin them with no Android classes in the way.
 *
 * Pre-step semantics: the inventory passed in is the PREVIOUS frame's
 * snapshot value, read before the frame call. A pickup granted by
 * this very edge must not read as "already full", and a throw made
 * by this very edge must not hide an empty attempt; reading the
 * pre-step value is what makes both cues honest.
 *
 * Domain gating: under Limitless Ajitama pickups are suppressed and
 * throws are limitless, so a Square press is not a pickup attempt
 * and a fire edge with zero eggs still throws. Both cues are
 * suppressed there; an empty cue under the Domain would lie while
 * eggs fly. */
final class PickupFeedbackPolicy {
 private PickupFeedbackPolicy() {}
 /** True when a collect edge should play the already-full cue: the
  * player pressed the pickup button while at the egg cap. The cap
  * is the snapshot arena's rule (24 combat, 8 regional), supplied
  * by the caller from the eggCap JNI. */
 static boolean fullCue(boolean collectEdge,int inventory,int eggCap,boolean domainActive) {
  return collectEdge&&!domainActive&&inventory>=eggCap;
 }
 /** True when a throw edge should play the empty-ammunition cue:
  * the player pressed throw with no egg available. */
 static boolean emptyCue(boolean fireEdge,int inventory,boolean domainActive) {
  return fireEdge&&!domainActive&&inventory<=0;
 }
}
