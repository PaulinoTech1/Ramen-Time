package com.ramentime.game.controllers;

import java.util.*;

/** Stage F checks: HapticRouter resolution, participant test,
 * intensity scale, and 12-slot routing. Run by
 * tests/run-haptic-router.cmd on the PC (JVM, no Android). */
public final class HapticRouterChecks {
 static int checks;
 static void check(boolean pass) { checks++; if(!pass) throw new AssertionError("check "+checks); }
 static void checkNear(float got,float want) { checks++; if(Math.abs(got-want)>1e-6f) throw new AssertionError("check "+checks+" got "+got+" want "+want); }

 /** Priority table, written from the documented order (design doc
  * section F3), highest rank first. Bit 65536 is absent: it never
  * resolves. Bits sharing an event share a rank. */
 static final int[] BITS={32768,8192,4096,512,64,1<<24,32,4,2,128,256,8,16,2048,16384,1024,1};
 static final Feedback.Event[] EVENTS={Feedback.Event.GroundSlam,Feedback.Event.PlayerThrown,Feedback.Event.PoisonPeck,Feedback.Event.PhoenixScream,Feedback.Event.Cluck,Feedback.Event.GuardBlock,Feedback.Event.PlayerDamage,Feedback.Event.EggImpact,Feedback.Event.EggThrow,Feedback.Event.Revived,Feedback.Event.Revived,Feedback.Event.Dodge,Feedback.Event.ChargeReady,Feedback.Event.PhaseChange,Feedback.Event.Cured,Feedback.Event.TeleportHit,Feedback.Event.EggPickup};
 static int rankOf(int bit) { for(int i=0;i<BITS.length;i++) if(BITS[i]==bit) return BITS.length-i; return 0; }
 static Feedback.Event eventOf(int bit) { for(int i=0;i<BITS.length;i++) if(BITS[i]==bit) return EVENTS[i]; return Feedback.Event.EggPickup; }

 static final class Recording implements Feedback {
  final ArrayList<String> calls=new ArrayList<>();
  public void play(int player,Event event) { calls.add(player+":"+event); }
  public void stop(int player) {}
  public void stopAll() {}
  public boolean supportsRumble(int player) { return true; }
 }
 /** The GameActivity loop shape, minus the UI thread and the
  * focused/paused gate: resolve per slot, skip nulls, play. */
 static void route(int[] words,Feedback fb) {
  for(int p=0;p<Assignments.LIMIT;p++) { Feedback.Event e=HapticRouter.resolve(words[p]); if(e!=null) fb.play(p,e); }
 }

 public static void main(String[] args) {
  // Single-bit table: every documented bit, plus zero.
  check(HapticRouter.resolve(0)==null);
  for(int i=0;i<BITS.length;i++) check(HapticRouter.resolve(BITS[i])==EVENTS[i]);
  check(HapticRouter.resolve(HapticRouter.CLUCK_SOUND_BIT)==null);
  // Every adjacent-priority pair resolves to the higher event.
  for(int i=0;i+1<BITS.length;i++) check(HapticRouter.resolve(BITS[i]|BITS[i+1])==EVENTS[i]);
  // Masked impact (Batch B/A6): bit 4 alone resolves, never masked;
  // bit 4 plus a higher-priority bit is masked; the sound-only cluck
  // bit never masks.
  check(!HapticRouter.maskedImpact(4));
  check(!HapticRouter.maskedImpact(0));
  check(!HapticRouter.maskedImpact(4|2));
  check(!HapticRouter.maskedImpact(4|HapticRouter.CLUCK_SOUND_BIT));
  check(HapticRouter.maskedImpact(4|32));
  check(HapticRouter.maskedImpact(4|32768));
  check(HapticRouter.maskedImpact(4|64));
  check(!HapticRouter.maskedImpact(32));
  // Every pair resolves to the higher-ranked event.
  for(int i=0;i<BITS.length;i++) for(int j=0;j<BITS.length;j++) {
   Feedback.Event want=rankOf(BITS[i])>=rankOf(BITS[j])?EVENTS[i]:EVENTS[j];
   check(HapticRouter.resolve(BITS[i]|BITS[j])==want);
  }
  // All bits set: the top of the chain wins.
  check(HapticRouter.resolve(131071)==Feedback.Event.GroundSlam);
  // Cluck-attack bit 64 beats the damage bit 32; both together keep 64.
  check(HapticRouter.resolve(64|32)==Feedback.Event.Cluck);
  // The cluck-exclusion sweep, exhaustive over bits 0..16: adding
  // bit 65536 never changes the resolution.
  for(int x=0;x<131072;x++) check(HapticRouter.resolve(x|65536)==HapticRouter.resolve(x));
  // Every nonzero masked word resolves to something (no silent drop).
  for(int x=1;x<65536;x++) check(HapticRouter.resolve(x)!=null);
  // Unknown bits fail closed (haptics depth 4): an unknown-only
  // word is silence, not a pickup shape.
  // (Bits 17-23 are Living Arena props; bit 24 is the guard block;
  // bit 25 is the first unknown bit.)
  check(HapticRouter.resolve(1<<25)==null);
  check(HapticRouter.resolve(65536|(1<<25))==null);
  // Guard block: wins over the plain damage bit it always rides with,
  // loses to cluck/poison/thrown/ground slam.
  check(HapticRouter.resolve(HapticRouter.GUARD_BLOCK_BIT)==Feedback.Event.GuardBlock);
  check(HapticRouter.resolve(HapticRouter.GUARD_BLOCK_BIT|32)==Feedback.Event.GuardBlock);
  check(HapticRouter.resolve(HapticRouter.GUARD_BLOCK_BIT|64)==Feedback.Event.Cluck);
  check(HapticRouter.resolve(HapticRouter.GUARD_BLOCK_BIT|4096)==Feedback.Event.PoisonPeck);
  check(HapticRouter.resolve(HapticRouter.GUARD_BLOCK_BIT|8192)==Feedback.Event.PlayerThrown);
  check(HapticRouter.resolve(HapticRouter.GUARD_BLOCK_BIT|32768)==Feedback.Event.GroundSlam);
  check(HapticRouter.resolve(HapticRouter.GUARD_BLOCK_BIT|65536)==Feedback.Event.GuardBlock);
  // Living Arena prop moves: each prop impact has its own event, just below GroundSlam;
  // the grab sits just below PlayerDamage.
  check(HapticRouter.resolve(HapticRouter.PROP_SLAM_BIT)==Feedback.Event.PropSlam);
  check(HapticRouter.resolve(HapticRouter.PROP_PIN_BIT)==Feedback.Event.PropPin);
  check(HapticRouter.resolve(HapticRouter.PROP_ROLL_BIT)==Feedback.Event.PropRoll);
  check(HapticRouter.resolve(HapticRouter.PROP_BLAZE_BIT)==Feedback.Event.PropBlaze);
  check(HapticRouter.resolve(HapticRouter.PROP_LAUNCH_BIT)==Feedback.Event.PropLaunch);
  check(HapticRouter.resolve(HapticRouter.PROP_LANDING_BIT)==Feedback.Event.PropLanding);
  check(HapticRouter.resolve(HapticRouter.PROP_MOVE_BIT)==Feedback.Event.PropMove);
  check(HapticRouter.resolve(32768|HapticRouter.PROP_SLAM_BIT)==Feedback.Event.GroundSlam);
  check(HapticRouter.resolve(32|HapticRouter.PROP_SLAM_BIT)==Feedback.Event.PropSlam);
  check(HapticRouter.resolve(32|HapticRouter.PROP_MOVE_BIT)==Feedback.Event.PlayerDamage);
  check(HapticRouter.resolve(4|HapticRouter.PROP_MOVE_BIT)==Feedback.Event.PropMove);
  check(HapticRouter.resolve(HapticRouter.PROP_SLAM_BIT|HapticRouter.PROP_LANDING_BIT)==Feedback.Event.PropSlam);
  // Haptics depth 5: a negative word is corrupt (bit 31 is
  // never allocated), so it fails closed instead of reading
  // as every bit set. Supersedes the old GroundSlam pin.
  check(HapticRouter.resolve(-1)==null);
  // Stage B: the pickup bit has an explicit lowest-priority entry.
  // It resolves EggPickup with an unknown bit beside it (the pair
  // sweep above already covers every documented bit beside it),
  // and the sound-only cluck mask changes nothing.
  check(HapticRouter.resolve(1|(1<<25))==Feedback.Event.EggPickup);
  check(HapticRouter.resolve(1|65536|(1<<25))==Feedback.Event.EggPickup);
  check(HapticRouter.resolve(1|1024|2048|16384)==Feedback.Event.PhaseChange);
  // Participant bit test over the whole mask space at 12 players.
  for(int mask=0;mask<4096;mask++) for(int p=0;p<12;p++)
   check(HapticRouter.isParticipant(mask,p)==((mask&(1<<p))!=0));
  check(!HapticRouter.isParticipant(4095,-1));
  check(!HapticRouter.isParticipant(4095,12));
  check(!HapticRouter.isParticipant(4096,0));
  check(HapticRouter.isParticipant(2048,11));
  check(!HapticRouter.isParticipant(2048,10));
  check(HapticRouter.isParticipant(0xFFFF,11));
  check(!HapticRouter.isParticipant(0xFFFF,12));
  // Intensity scale: per-player values, clamping, reduced factor.
  checkNear(HapticRouter.scale(.5f,.5f,false),.25f);
  checkNear(HapticRouter.scale(1f,1f,false),1f);
  checkNear(HapticRouter.scale(0f,.5f,false),0f);
  checkNear(HapticRouter.scale(.5f,0f,false),0f);
  checkNear(HapticRouter.scale(1f,1f,true),.4f);
  checkNear(HapticRouter.scale(.5f,.5f,true),.1f);
  checkNear(HapticRouter.scale(2f,2f,false),1f);
  checkNear(HapticRouter.scale(-1f,.5f,false),0f);
  checkNear(HapticRouter.scale(.5f,-1f,false),0f);
  checkNear(HapticRouter.scale(.8f,.25f,false),.2f);
  checkNear(HapticRouter.scale(.8f,1f,false),.8f);
  check(HapticRouter.scale(.8f,.25f,false)!=HapticRouter.scale(.8f,1f,false));
  // Routing harness: distinct events per slot, exact delivery.
  {
   int[] words={1,2,4,8,16,32,64,512,4096,8192,32768,65536};
   Recording rec=new Recording(); route(words,rec);
   String[] want={"0:EggPickup","1:EggThrow","2:EggImpact","3:Dodge","4:ChargeReady","5:PlayerDamage","6:Cluck","7:PhoenixScream","8:PoisonPeck","9:PlayerThrown","10:GroundSlam"};
   check(rec.calls.size()==want.length);
   for(int i=0;i<want.length;i++) check(rec.calls.get(i).equals(want[i]));
  }
  // Silent slots stay silent: zero and cluck-only words play nothing.
  {
   int[] words=new int[12]; Arrays.fill(words,65536); words[11]=0;
   Recording rec=new Recording(); route(words,rec); check(rec.calls.isEmpty());
  }
  // All 12 slots damaged: 12 records, one per slot, no cross-talk.
  {
   int[] words=new int[12]; Arrays.fill(words,32);
   Recording rec=new Recording(); route(words,rec); check(rec.calls.size()==12);
   for(int p=0;p<12;p++) check(rec.calls.get(p).equals(p+":PlayerDamage"));
  }
  // Deterministic churn: 200 rounds of pseudo-random event words
  // over bits 0..16; delivery must match resolution exactly, per
  // slot, with no dropped or extra plays.
  {
   long state=0x12345678L;
   for(int round=0;round<200;round++) {
    int[] words=new int[12]; ArrayList<String> want=new ArrayList<>();
    for(int p=0;p<12;p++) {
     state=state*6364136223846793005L+1442695040888963407L;
     words[p]=(int)((state>>>33)&0x1FFFF);
     Feedback.Event e=HapticRouter.resolve(words[p]);
     if(e!=null) want.add(p+":"+e);
    }
    Recording rec=new Recording(); route(words,rec);
    check(rec.calls.equals(want));
   }
  }
  // Same-event repeat suppression: inside 90 ms a repeat is one
  // event; a different event, the window edge, a wrapped clock, and
  // the edge-fired victory/defeat events always play.
  check(HapticRouter.shouldPlay(null,0,Feedback.Event.EggImpact,0));
  check(!HapticRouter.shouldPlay(Feedback.Event.EggImpact,1000,Feedback.Event.EggImpact,1000));
  check(!HapticRouter.shouldPlay(Feedback.Event.EggImpact,1000,Feedback.Event.EggImpact,1089));
  check(HapticRouter.shouldPlay(Feedback.Event.EggImpact,1000,Feedback.Event.EggImpact,1090));
  check(HapticRouter.shouldPlay(Feedback.Event.EggImpact,1000,Feedback.Event.PlayerDamage,1001));
  check(HapticRouter.shouldPlay(Feedback.Event.GuardBlock,1000,Feedback.Event.GuardBlock,500));
  check(HapticRouter.shouldPlay(Feedback.Event.BossDefeated,1000,Feedback.Event.BossDefeated,1001));
  check(HapticRouter.shouldPlay(Feedback.Event.PartyDefeated,1000,Feedback.Event.PartyDefeated,1001));
  check(HapticRouter.REPEAT_SUPPRESS_MS>=2*33 && HapticRouter.REPEAT_SUPPRESS_MS<150);
  // Hunger growl: its own consume-on-read mask, never an events-float bit.
  check(HapticRouter.growlAfterFight(1<<3,3)); check(!HapticRouter.growlAfterFight(1<<3,2));
  check(HapticRouter.growlNow(1<<(12+5),5)); check(!HapticRouter.growlNow(1<<5,5));
  check(HapticRouter.resolve(0)==null);
  check(HapticRouter.GROWL_AFTER_FIGHT_DELAY_MS==1500);
  System.out.println("HapticRouter checks="+checks+" PASS");
 }
}
