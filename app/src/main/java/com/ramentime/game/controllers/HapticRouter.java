package com.ramentime.game.controllers;

/** Android-free resolution of per-player arena event bits to haptic
 * events (controller Stage F). The sim sets the 17 documented bits
 * on Player.events (arena.h:37); GameActivity snapshots them at
 * snapshot[p*10+4] for all 12 players and posts one resolved event
 * per player per frame. This class owns the pure decisions so the
 * PC checks can pin them: the sound-only cluck mask, the fixed
 * priority chain, the BossDefeated participant bit test, and the
 * per-player intensity scale. GameActivity and AndroidFeedback are
 * thin callers; behavior for players 0..3 is bit-identical to the
 * inline code this replaces. */
public final class HapticRouter {
 private HapticRouter() {}
 /** Bit 65536: the menacing boss cluck. Sound only, never a haptic. */
 public static final int CLUCK_SOUND_BIT=65536;
 /** Living Arena prop bits (gameplay/arena_props.h kEventProp*). */
 public static final int PROP_MOVE_BIT=1<<17, PROP_SLAM_BIT=1<<18, PROP_PIN_BIT=1<<19, PROP_ROLL_BIT=1<<20, PROP_BLAZE_BIT=1<<21, PROP_LAUNCH_BIT=1<<22, PROP_LANDING_BIT=1<<23;
 /** Hunger growl delivery: its own consume-on-read mask from the native
  * takeHungerGrowls(), never an events-float bit. Bits 0..11 are the
  * after-fight growl per player, bits 12..23 the reminder growl. */
 public static final long GROWL_AFTER_FIGHT_DELAY_MS=1500;
 public static boolean growlAfterFight(int packed,int player) {
  if(player<0 || player>=Assignments.LIMIT) return false;
  return (packed&(1<<player))!=0;
 }
 public static boolean growlNow(int packed,int player) {
  if(player<0 || player>=Assignments.LIMIT) return false;
  return (packed&(1<<(player+12)))!=0;
 }
 /** Bit 1<<24: guard halved a direct hit (gameplay/arena_props.h kEventGuardBlock). */
 public static final int GUARD_BLOCK_BIT=1<<24;
 /** Resolve raw arena event bits to the one haptic event for this
  * player this frame, or null when nothing haptic remains (zero
  * bits, or the sound-only cluck alone). Priority, highest first:
  * GroundSlam, PlayerThrown, PoisonPeck, PhoenixScream, Cluck,
  * PlayerDamage, EggImpact, EggThrow, Revived, Dodge, ChargeReady,
  * then EggPickup as the explicit entry for the pickup bit, with
  * the same event as the default for teleport-hit, phase-change,
  * cured, and any unknown bit. */
 public static Feedback.Event resolve(int rawEvents) {
  // Haptics depth 5: bits 0..24 are allocated and bit 31 never
  // is, so a negative word is a corrupt snapshot slot, not a
  // ground slam. Fail closed like unknown bits below.
  if(rawEvents<0) return null;
  int events=rawEvents & ~CLUCK_SOUND_BIT;
  if(events==0) return null;
  if((events&32768)!=0) return Feedback.Event.GroundSlam;
  // Living Arena prop moves (arena_props.h): each prop's impact has its own
  // feel. Bits 18..22 are the player's own prop landing; bit 23 is the
  // Golden Chicken's hurled prop landing near the player.
  if((events&PROP_SLAM_BIT)!=0) return Feedback.Event.PropSlam;
  if((events&PROP_PIN_BIT)!=0) return Feedback.Event.PropPin;
  if((events&PROP_ROLL_BIT)!=0) return Feedback.Event.PropRoll;
  if((events&PROP_BLAZE_BIT)!=0) return Feedback.Event.PropBlaze;
  if((events&PROP_LAUNCH_BIT)!=0) return Feedback.Event.PropLaunch;
  if((events&PROP_LANDING_BIT)!=0) return Feedback.Event.PropLanding;
  if((events&8192)!=0) return Feedback.Event.PlayerThrown;
  if((events&4096)!=0) return Feedback.Event.PoisonPeck;
  if((events&512)!=0) return Feedback.Event.PhoenixScream;
  if((events&64)!=0) return Feedback.Event.Cluck;
  // A guarded hit sets the damage bit too; the block must win over
  // plain damage or it could never be felt, but cluck/poison/thrown
  // above still outrank it.
  if((events&GUARD_BLOCK_BIT)!=0) return Feedback.Event.GuardBlock;
  if((events&32)!=0) return Feedback.Event.PlayerDamage;
  if((events&PROP_MOVE_BIT)!=0) return Feedback.Event.PropMove;
  if((events&4)!=0) return Feedback.Event.EggImpact;
  if((events&2)!=0) return Feedback.Event.EggThrow;
  if((events&(128|256))!=0) return Feedback.Event.Revived;
  if((events&8)!=0) return Feedback.Event.Dodge;
  if((events&16)!=0) return Feedback.Event.ChargeReady;
  // Stage B: the pickup bit has an explicit lowest-priority entry
  // instead of reaching EggPickup only through the default below,
  // so its position is pinned and a future bit cannot silently
  // change what a pickup feels like. The resolution is identical
  // to before: the default still covers teleport-hit,
  // phase-change, cured, and unknown bits with the same event.
  // Haptics depth 2: phase-change, cured, and teleport-hit keep
  // the lowest tier but resolve to their own events; they used to
  // fall through to the pickup shape, so a boss phase change felt
  // like picking up an egg.
  if((events&2048)!=0) return Feedback.Event.PhaseChange;
  if((events&16384)!=0) return Feedback.Event.Cured;
  if((events&1024)!=0) return Feedback.Event.TeleportHit;
  if((events&1)!=0) return Feedback.Event.EggPickup;
  // Haptics depth 4: bits 0..24 are fully allocated, so a word
  // with only unknown bits (25+) is not a pickup. Fail closed:
  // silence beats a lying shape. A documented bit beside an
  // unknown one still resolves above.
  return null;
 }
 /** True when an egg impact fired for this player this frame but a
  * higher-priority event won the single haptic slot (Batch B/A6):
  * the impact rumble is masked, and the caller replays it delayed
  * so the connect is still felt. The sound-only cluck bit never
  * masks an impact. */
 public static boolean maskedImpact(int rawEvents) {
  if(rawEvents<0 || (rawEvents&4)==0) return false;
  return resolve(rawEvents)!=Feedback.Event.EggImpact;
 }
 /** Delay before replaying a masked impact: the winning
  * waveform's full duration, so the replay lands after it ends.
  * The old fixed 150 ms replay fired inside the winner, where
  * the GroundSlam window swallowed it or it truncated the
  * winner's tail (haptics depth 4). Zero when nothing is masked. */
 public static long maskedImpactDelayMs(int rawEvents) {
  if(!maskedImpact(rawEvents)) return 0;
  return HapticPatterns.durationMs(resolve(rawEvents));
 }
 /** Same-event repeat suppression (haptics audit 2026-12-09): the
  * event loop posts per frame and AndroidFeedback cancels/restarts
  * on every play, so a bit repeating inside this window (stacked
  * masked-impact replays, multi-hit frames at 12 players) would
  * stutter instead of reading as one event. A different event always
  * plays at once; the edge-fired victory/defeat events are never
  * suppressed. GroundSlam keeps its own longer guard in
  * AndroidFeedback. */
 public static final long REPEAT_SUPPRESS_MS=90;
 /** Temporal priority tier (haptics depth 4): edge outcomes
  * fired exactly once (2) outrank harm (1), which outranks
  * routine action feedback (0). AndroidFeedback cancels the
  * playing waveform on every play, so without tiers a pickup
  * one frame after the victory fanfare cut the fanfare to
  * 16 ms, and the arena loop posted after the defeat edge
  * could cancel PartyDefeated the same frame. */
 static int tier(Feedback.Event event) {
  if(event==null) return 0;
  switch(event) {
   case BossDefeated: case PartyDefeated: case PhaseChange:
   case DomainExpansion: case Revived: return 2;
   default: return breaksSlam(event)?1:0;
  }
 }
 public static boolean shouldPlay(Feedback.Event last,long lastMs,Feedback.Event event,long nowMs) {
  if(last==null) return true;
  long dt=nowMs-lastMs;
  if(event==last) {
   if(event==Feedback.Event.BossDefeated || event==Feedback.Event.PartyDefeated) return true;
   return dt<0 || dt>=REPEAT_SUPPRESS_MS;
  }
  // A lower tier cannot truncate a higher tier still playing:
  // edge outcomes are protected for their whole pattern, harm
  // for the repeat window. Equal or higher tier interrupts at
  // once, so a hit still cuts a pickup short.
  if(tier(event)<tier(last)) {
   long window=tier(last)==2?HapticPatterns.durationMs(last):REPEAT_SUPPRESS_MS;
   if(dt>=0 && dt<window) return false;
  }
  return true;
 }
 /** True when an event is urgent enough to break the GroundSlam
  * suppression window in AndroidFeedback. Haptics depth 3: every
  * harm variant that outranks plain damage in resolve() must break
  * it too, because resolve() returns the variant, not
  * PlayerDamage, so a guarded/cluck/poison/scream hit inside the
  * window was swallowed whole. Edge outcomes fired exactly once
  * (party defeat, phase change, domain) likewise cannot wait out
  * the window or they are never felt. Routine events wait. */
 public static boolean breaksSlam(Feedback.Event event) {
  if(event==null) return false;
  switch(event) {
   case GroundSlam: case PlayerDamage: case PlayerThrown:
   case GuardBlock: case Cluck: case PhoenixScream: case PoisonPeck:
   case FireDamage: case ElectricExplosion: case PlayerGrabbed:
   case Revived: case BossDefeated: case PartyDefeated:
   case PhaseChange: case DomainExpansion: return true;
   default: return false;
  }
 }
 /** BossDefeated participant test: bit p of the presence mask.
  * Out-of-range players are never participants; bit 12 and above
  * is not a player. */
 public static boolean isParticipant(int mask,int player) {
  if(player<0 || player>=Assignments.LIMIT) return false;
  return (mask&(1<<player))!=0;
 }
 /** Per-player intensity scale: exactly the formula AndroidFeedback
  * used inline. Each player's own intensity value drives their own
  * scale; the reduced-motion factor applies uniformly. */
 public static float scale(float global,float intensity,boolean reduced) {
  // Non-finite or non-positive settings (corrupt prefs) fail
  // closed: silence, never a NaN waveform amplitude. Two
  // negatives must not multiply back to a positive scale
  // (haptics depth 5).
  if(!Float.isFinite(global) || !Float.isFinite(intensity) || global<=0 || intensity<=0) return 0f;
  return Math.max(0,Math.min(1,global*intensity*(reduced?.4f:1)));
 }
}
