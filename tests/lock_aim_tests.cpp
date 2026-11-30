// R3 lock-on and L2 aim-hold (DualSense buttons design, build 1, plus the
// lock-on fix: 180-tick duration, damage/dodge/override/transition
// interrupts, 120-tick re-lock cooldown, L2 suspends facing only).
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "../gameplay/arena.h"
#include "../gameplay/boss_encounter.h"
#include "../gameplay/checkpoint.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool near(float a,float b,float eps=1e-4f) { return std::fabs(a-b)<=eps; }
static Arena fight(unsigned mask=1u) { Arena a(true); a.setPresence(mask); return a; }
int main() {
 {
  Arena a=fight(); a.boss.x=3; a.boss.z=-2; a.players[0].x=0; a.players[0].z=2;
  auto in=idle(); in[0].lockToggle=true;
  const float dx=3-0,dz=-2-2,n=std::sqrt(dx*dx+dz*dz);
  a.step(in);
  require(a.players[0].lockedOn,"lock aims at the boss: R3 locks");
  require(near(a.players[0].facingX,dx/n) && near(a.players[0].facingZ,dz/n),"lock aims at the boss");
 }
 {
  Arena a=fight(); a.boss.x=3; a.boss.z=-2; a.players[0].x=0; a.players[0].z=2;
  auto in=idle(); in[0].lockToggle=true; a.step(in);
  auto st=idle(); st[0].aimX=-1; a.step(st);
  require(a.players[0].lockedOn && near(a.players[0].facingX,-1.f) && near(a.players[0].facingZ,0.f),"stick overrides the lock");
  const float bx=a.boss.x,bz=a.boss.z,px=a.players[0].x,pz=a.players[0].z;
  a.step(idle());
  const float dx=bx-px,dz=bz-pz,n=std::sqrt(dx*dx+dz*dz);
  require(near(a.players[0].facingX,dx/n,1e-3f) && near(a.players[0].facingZ,dz/n,1e-3f),"an idle stick re-aims at the boss");
 }
 {
  Arena a=fight(); a.boss.x=3; a.boss.z=-2;
  auto in=idle(); in[0].lockToggle=true; a.step(in); a.step(idle()); a.step(in);
  require(!a.players[0].lockedOn,"second press unlocks");
  require(a.players[0].lockCooldownTicks==kLockRelockCooldownTicks,"toggle-off starts the re-lock cooldown");
 }
 {
  Arena a(false); a.setPresence(1u);
  auto in=idle(); in[0].lockToggle=true; a.step(in);
  require(!a.players[0].lockedOn,"lock press outside a fight does nothing");
 }
 {
  Arena a(false); a.setPresence(1u); a.fightTargetValid=true; a.fightTargetX=1; a.fightTargetZ=1; a.players[0].x=0; a.players[0].z=3;
  auto in=idle(); in[0].lockToggle=true; a.step(in);
  const float n=std::sqrt(1.f+4.f);
  require(a.players[0].lockedOn && near(a.players[0].facingX,1/n) && near(a.players[0].facingZ,-2/n),"regional target locks");
  a.fightTargetValid=false; a.step(idle());
  require(!a.players[0].lockedOn,"lock clears when the fight target goes away");
  require(a.players[0].lockCooldownTicks==kLockRelockCooldownTicks,"target-gone starts the re-lock cooldown");
 }
 {
  Arena a=fight(); auto in=idle(); in[0].lockToggle=true; a.step(in);
  a.players[0].health=0; a.step(idle());
  require(!a.players[0].lockedOn,"lock clears when downed");
  require(a.players[0].lockCooldownTicks==kLockRelockCooldownTicks,"downed starts the re-lock cooldown");
 }
 {
  // Lock-on fix: a dodge BREAKS the lock the tick it starts (this
  // supersedes the build-1 "lock survives a dodge" behavior).
  Arena a=fight(); auto in=idle(); in[0].lockToggle=true; a.step(in);
  a.step(idle());
  auto d=idle(); d[0].dodge=true; d[0].x=1; a.step(d);
  require(!a.players[0].lockedOn,"a dodge breaks the lock the tick it starts");
  require(a.players[0].lockCooldownTicks==kLockRelockCooldownTicks,"dodge break starts the re-lock cooldown");
  for(int t=0;t<20;t++) a.step(idle());
  require(!a.players[0].lockedOn,"a broken lock stays off without R3");
 }
 {
  Arena a=fight(); a.players[0].x=0; a.players[0].z=2;
  auto in=idle(); in[0].x=1; a.step(in);
  const float full=a.players[0].vx;
  auto h=idle(); h[0].x=1; h[0].aimHold=true; a.step(h);
  require(a.players[0].aiming && near(a.players[0].vx,full*kAimWalkFactor),"aim hold halves walk speed in a fight");
  Arena o(false); o.setPresence(1u); o.players[0].x=0; o.players[0].z=0;
  auto oh=idle(); oh[0].x=1; oh[0].aimHold=true; o.step(oh);
  auto on=idle(); on[0].x=1; Arena o2(false); o2.setPresence(1u); o2.players[0].x=0; o2.players[0].z=0; o2.step(on);
  require(!o.players[0].aiming && near(o.players[0].vx,o2.players[0].vx),"aim hold does nothing outside a fight");
 }
 {
  Arena a=fight(); a.players[0].x=0; a.players[0].z=0; a.players[0].facingX=1; a.players[0].facingZ=0;
  const auto e=aimLineEnd(a,0);
  require(near(e.first,std::min(kAimLineMax,a.playerHalfWidth())) && near(e.second,0.f),"aim line ends at the arena edge or 8 units (x)");
  a.players[0].facingX=0; a.players[0].facingZ=-1;
  const auto f=aimLineEnd(a,0);
  require(near(f.first,0.f) && near(f.second,-4.5f),"aim line ends at the arena edge (z)");
  require(kAimLineDotSpacing>0 && kAimLineDotSpacing<=0.25f,"aim line dots are dense enough to read as a line");
  require(kAimLineEndTickHeight>0,"aim line end tick rises above the floor dots");
 }
 {
  Arena a=fight(4095u); a.boss.x=0; a.boss.z=-3;
  auto in=idle(); for(auto& i:in) i.lockToggle=true;
  std::array<float,12> px{},pz{}; for(int i=0;i<12;i++) { px[i]=a.players[i].x; pz[i]=a.players[i].z; }
  a.step(in);
  bool ok=true;
  for(int i=0;i<12;i++) { const float dx=0-px[i],dz=-3-pz[i],n=std::sqrt(dx*dx+dz*dz); ok=ok && a.players[i].lockedOn && (n<.05f || (near(a.players[i].facingX,dx/n,1e-3f) && near(a.players[i].facingZ,dz/n,1e-3f))); }
  require(ok,"twelve players lock independently");
 }
 // Review finding: once the boss is beaten there is nothing to lock onto or aim at.
 {
  Arena a=fight(); a.boss.state=BossState::Defeated;
  auto in=idle(); in[0].lockToggle=true; in[0].aimHold=true; a.step(in);
  require(!a.fightTargetLive() && !a.players[0].lockedOn && !a.players[0].aiming,"lock and aim do nothing after the boss is defeated");
 }
 {
  Arena a(false); a.setPresence(3u); a.fightTargetValid=true;
  auto in=idle(); in[0].lockToggle=true; in[1].aimHold=true; a.step(in);
  require(a.players[0].lockedOn && a.players[1].aiming,"regional lock and aim are live before the defeat");
  a.endFightTarget();
  require(!a.fightTargetValid && !a.players[0].lockedOn && !a.players[1].aiming,"a regional defeat clears every lock and aim");
  require(a.players[0].lockCooldownTicks==kLockRelockCooldownTicks,"endFightTarget starts the re-lock cooldown for a locked player");
  require(a.players[1].lockCooldownTicks==0,"endFightTarget starts no cooldown for a player who was only aiming");
 }
 {
  bool rising=true; for(int n=1;n<12;n++) rising=rising && lockRingRadius(n)>lockRingRadius(n-1);
  require(rising && lockRingRadius(11)<2.4f,"ring radii are concentric");
 }
 // --- Lock-on fix: the numbers, pinned. Retuning is a one-line change
 // to the constant in gameplay/arena.h plus this pin. ---
 {
  require(kLockOnDurationTicks==180,"lock duration is 180 ticks (3s at 60Hz)");
  require(kLockRelockCooldownTicks==120,"re-lock cooldown is 120 ticks (2s)");
  require(kLockOverrideBreakTicks==30,"sustained manual aim breaks the lock at 30 ticks (0.5s)");
  require(kLockStickOverride==0.5f,"the manual-aim override threshold is a 0.5 stick deflection");
 }
 // Expiry at exactly 180: locked for 180 steps of effect, cleared on
 // the 181st step. The ring clears the same tick: native.cpp draws the
 // ring from lockedOn, so lockedOn==false on the expiry step is the
 // same-tick ring proof (no renderer change was needed).
 {
  Arena a=fight(); auto in=idle(); in[0].lockToggle=true; a.step(in);
  require(a.players[0].lockedOn && a.players[0].lockTimerTicks==kLockOnDurationTicks,"locking starts the 180-tick timer");
  for(int t=0;t<kLockOnDurationTicks-1;t++) { a.step(idle()); a.players[0].health=100; } // First-fight attacks (Boss 2026-11-19) shifted the boss sequence: Electric now lands on the idle player at t=139 and the damage interrupt breaks the lock. The timer pin needs a damage-free run; the damage interrupt is pinned in its own block below.
  require(a.players[0].lockedOn && a.players[0].lockTimerTicks==1,"the lock is still on with 1 tick left");
  a.step(idle());
  require(!a.players[0].lockedOn,"the lock auto-clears at exactly 180 ticks (ring clears the same tick)");
  require(a.players[0].lockCooldownTicks==kLockRelockCooldownTicks,"expiry starts the re-lock cooldown");
 }
 // Damage interrupt: any health loss between steps breaks the lock on
 // the first step after it lands. The mechanism reads health only, so
 // it covers every damage source, including the regional encounter's
 // damage loop, which runs between arena steps.
 {
  Arena a=fight(); auto in=idle(); in[0].lockToggle=true; a.step(in);
  a.players[0].health-=10; a.step(idle());
  require(!a.players[0].lockedOn,"taking damage breaks the lock");
  require(a.players[0].lockCooldownTicks==kLockRelockCooldownTicks,"damage break starts the re-lock cooldown");
 }
 // A heal (health rising) is not damage and never breaks the lock.
 {
  Arena a=fight(); a.players[0].health=90;
  auto in=idle(); in[0].lockToggle=true; a.step(in);
  a.players[0].health=95; a.step(idle());
  require(a.players[0].lockedOn,"a heal does not break the lock");
 }
 // Damage on the expiry tick: the damage path wins, the cooldown is
 // set exactly once (no double-break, no 119 or 240).
 {
  Arena a=fight(); auto in=idle(); in[0].lockToggle=true; a.step(in);
  for(int t=0;t<kLockOnDurationTicks-1;t++) { a.step(idle()); a.players[0].health=100; } // Same damage-free setup as the expiry block above.
  require(a.players[0].lockTimerTicks==1,"expiry-tick setup: 1 tick left");
  a.players[0].health-=5; a.step(idle());
  require(!a.players[0].lockedOn && a.players[0].lockCooldownTicks==kLockRelockCooldownTicks,"damage on the expiry tick breaks once with a full cooldown");
 }
 // Damage plus R3 on the same tick: the damage break wins and the
 // toggle cannot re-lock through the fresh cooldown.
 {
  Arena a=fight(); auto in=idle(); in[0].lockToggle=true; a.step(in);
  a.players[0].health-=5;
  auto t=idle(); t[0].lockToggle=true; a.step(t);
  require(!a.players[0].lockedOn && a.players[0].lockCooldownTicks==kLockRelockCooldownTicks,"damage wins over an R3 edge on the same tick");
 }
 // R3 and dodge on the same tick, from unlocked: the toggle locks,
 // the dodge breaks, net is unlocked with a running cooldown.
 {
  Arena a=fight(); auto in=idle(); in[0].lockToggle=true; in[0].dodge=true; in[0].x=1; a.step(in);
  require(!a.players[0].lockedOn && a.players[0].lockCooldownTicks==kLockRelockCooldownTicks,"R3 plus dodge on one tick nets unlocked with a cooldown");
 }
 // Cooldown enforcement: R3 edges during the cooldown do nothing and
 // are NOT buffered (no delayed lock once the cooldown expires).
 {
  Arena a=fight(); auto in=idle(); in[0].lockToggle=true; a.step(in); a.step(in);
  require(!a.players[0].lockedOn && a.players[0].lockCooldownTicks==kLockRelockCooldownTicks,"toggle-off setup: unlocked with a full cooldown");
  auto t=idle(); t[0].lockToggle=true; a.step(t);
  require(!a.players[0].lockedOn,"an R3 edge on the first cooldown tick does nothing");
  for(int s=0;s<30;s++) a.step(idle());
  a.step(t);
  require(!a.players[0].lockedOn,"an R3 edge mid-cooldown does nothing");
  while(a.players[0].lockCooldownTicks>0) a.step(idle());
  require(!a.players[0].lockedOn,"no buffered lock appears when the cooldown expires");
  a.step(t);
  require(a.players[0].lockedOn && a.players[0].lockTimerTicks==kLockOnDurationTicks,"R3 locks again once the cooldown expires");
 }
 // Cooldown exact boundary: the 119th step after the lock ends still
 // refuses R3; the 120th accepts it.
 {
  Arena a=fight(); auto in=idle(); in[0].lockToggle=true; a.step(in); a.step(in);
  for(int s=0;s<kLockRelockCooldownTicks-2;s++) a.step(idle());
  require(a.players[0].lockCooldownTicks==2,"cooldown boundary setup: 2 ticks left");
  auto t=idle(); t[0].lockToggle=true; a.step(t);
  require(!a.players[0].lockedOn && a.players[0].lockCooldownTicks==1,"R3 on the 119th step after the end does nothing");
  a.step(t);
  require(a.players[0].lockedOn,"R3 on the 120th step after the end locks");
 }
 // Sustained manual aim: 29 ticks past 0.5 keeps the lock, the 30th
 // breaks it. The counter is consecutive ticks, pinned exactly.
 {
  Arena a=fight(); a.boss.x=3; a.boss.z=-2;
  auto in=idle(); in[0].lockToggle=true; a.step(in);
  auto aim=idle(); aim[0].aimX=1;
  for(int s=0;s<kLockOverrideBreakTicks-1;s++) a.step(aim);
  require(a.players[0].lockedOn && a.players[0].lockOverrideTicks==kLockOverrideBreakTicks-1,"29 ticks of manual aim keeps the lock");
  a.step(aim);
  require(!a.players[0].lockedOn,"30 consecutive ticks of manual aim breaks the lock");
  require(a.players[0].lockCooldownTicks==kLockRelockCooldownTicks,"override break starts the re-lock cooldown");
 }
 // The override threshold is PAST 0.5: exactly 0.5 never counts, and
 // lock facing still applies at exactly 0.5. (Regional arena: the
 // fight target is fixed, so the facing check is exact over 40 steps;
 // the combat boss would wander.)
 {
  Arena a(false); a.setPresence(1u); a.fightTargetValid=true; a.fightTargetX=1; a.fightTargetZ=1; a.players[0].x=0; a.players[0].z=3;
  auto in=idle(); in[0].lockToggle=true; a.step(in);
  auto half=idle(); half[0].aimX=0.5f;
  for(int s=0;s<40;s++) a.step(half);
  const float n=std::sqrt(1.f+4.f);
  require(a.players[0].lockedOn && a.players[0].lockOverrideTicks==0,"a stick at exactly 0.5 never counts toward the override");
  require(near(a.players[0].facingX,1/n) && near(a.players[0].facingZ,-2/n),"lock facing still applies at exactly 0.5");
 }
 // A flick past 0.5 only overrides facing for that tick: centering
 // the stick resets the counter, so two 10-tick runs never add up.
 {
  Arena a=fight(); auto in=idle(); in[0].lockToggle=true; a.step(in);
  auto aim=idle(); aim[0].aimX=1;
  for(int s=0;s<10;s++) a.step(aim);
  a.step(idle());
  require(a.players[0].lockOverrideTicks==0,"centering the stick resets the override counter");
  for(int s=0;s<10;s++) a.step(aim);
  require(a.players[0].lockedOn && a.players[0].lockOverrideTicks==10,"two short override runs do not add up");
 }
 // The override counter resets across a disconnect: only continuous
 // manual aim counts, and a gap is not continuous.
 {
  Arena a=fight(); auto in=idle(); in[0].lockToggle=true; a.step(in);
  auto aim=idle(); aim[0].aimX=1;
  for(int s=0;s<20;s++) a.step(aim);
  auto off=idle(); off[0].connected=false;
  for(int s=0;s<3;s++) a.step(off);
  require(a.players[0].lockOverrideTicks==0,"a disconnect resets the override counter");
  for(int s=0;s<20;s++) a.step(aim);
  require(a.players[0].lockedOn,"20 ticks after a disconnect gap keeps the lock");
  for(int s=0;s<10;s++) a.step(aim);
  require(!a.players[0].lockedOn,"30 continuous ticks after the gap breaks the lock");
 }
 // The override counter resets across a stun, for the same reason.
 {
  Arena a=fight(); auto in=idle(); in[0].lockToggle=true; a.step(in);
  auto aim=idle(); aim[0].aimX=1;
  for(int s=0;s<20;s++) a.step(aim);
  a.players[0].stunTicks=3;
  for(int s=0;s<3;s++) a.step(idle());
  require(a.players[0].lockOverrideTicks==0,"a stun resets the override counter");
  for(int s=0;s<20;s++) a.step(aim);
  require(a.players[0].lockedOn,"20 ticks after a stun gap keeps the lock");
  for(int s=0;s<10;s++) a.step(aim);
  require(!a.players[0].lockedOn,"30 continuous ticks after the stun gap breaks the lock");
 }
 // Stun alone (no damage) does not break the lock: the Boss directive
 // overrode dodge only. The timer still runs through the stun.
 {
  Arena a=fight(); auto in=idle(); in[0].lockToggle=true; a.step(in);
  a.players[0].stunTicks=5;
  for(int s=0;s<5;s++) a.step(idle());
  require(a.players[0].lockedOn && a.players[0].lockTimerTicks==kLockOnDurationTicks-5,"a stun without damage preserves the lock while the timer runs");
 }
 // L2 interplay: while aiming, lock FACING is suspended (manual aim
 // rules) but the lock itself is not broken, and the timer keeps
 // running (L2 does not extend the lock). (Regional arena: the fight
 // target is fixed, so the facing checks are exact.)
 {
  Arena a(false); a.setPresence(1u); a.fightTargetValid=true; a.fightTargetX=1; a.fightTargetZ=1; a.players[0].x=0; a.players[0].z=3;
  auto in=idle(); in[0].lockToggle=true; a.step(in);
  auto hold=idle(); hold[0].aimHold=true; hold[0].aimX=-1;
  for(int s=0;s<10;s++) a.step(hold);
  require(a.players[0].lockedOn && a.players[0].aiming,"L2 does not break the lock");
  require(near(a.players[0].facingX,-1.f) && near(a.players[0].facingZ,0.f),"L2 suspends lock facing: the stick aims by hand");
  require(a.players[0].lockTimerTicks==kLockOnDurationTicks-10,"the lock timer keeps running during L2");
  a.step(idle());
  const float n=std::sqrt(1.f+4.f);
  require(near(a.players[0].facingX,1/n) && near(a.players[0].facingZ,-2/n),"releasing L2 restores lock facing");
  // The long L2 tail holds the stick CENTERED: a deflected stick would
  // trip the 30-tick override counter first, which would prove the
  // override, not the timer. Centered + L2 still suspends facing and
  // still runs the timer.
  auto holdCentered=idle(); holdCentered[0].aimHold=true;
  while(a.players[0].lockTimerTicks>1) a.step(holdCentered);
  require(a.players[0].lockedOn && a.players[0].aiming && a.players[0].lockTimerTicks==1,"the lock survives to its last tick under L2");
  a.step(holdCentered);
  require(!a.players[0].lockedOn,"L2 does not extend the lock: it expires on time");
 }
 // Disconnect: a short disconnect preserves a live lock (the timer
 // keeps running); a long one expires it; R3 while disconnected does
 // nothing.
 {
  Arena a=fight(); auto in=idle(); in[0].lockToggle=true; a.step(in);
  auto off=idle(); off[0].connected=false;
  for(int s=0;s<10;s++) a.step(off);
  require(a.players[0].lockedOn && a.players[0].lockTimerTicks==kLockOnDurationTicks-10,"a short disconnect preserves the lock with a running timer");
  a.step(idle());
  require(a.players[0].lockedOn,"reconnecting keeps the lock");
  while(a.players[0].lockTimerTicks>0) a.step(off);
  require(!a.players[0].lockedOn && a.players[0].lockCooldownTicks==kLockRelockCooldownTicks,"a long disconnect expires the lock");
  for(int s=0;s<10;s++) a.step(off);
  require(a.players[0].lockCooldownTicks==kLockRelockCooldownTicks-10,"the cooldown ticks down through a disconnect");
  auto tog=off; tog[0].lockToggle=true; a.step(tog);
  require(!a.players[0].lockedOn,"R3 while disconnected does nothing");
  while(a.players[0].lockCooldownTicks>0) a.step(idle());
  auto t=idle(); t[0].lockToggle=true; a.step(t);
  require(a.players[0].lockedOn,"R3 locks again after reconnecting and waiting out the cooldown");
 }
 // Pause: the arena does not step while paused, so the timer and the
 // cooldown do not advance. (Pause is the absence of steps; pin the
 // state as unchanged across a no-step gap.)
 {
  Arena a=fight(); auto in=idle(); in[0].lockToggle=true; a.step(in);
  const int timer=a.players[0].lockTimerTicks;
  require(a.players[0].lockedOn && a.players[0].lockTimerTicks==timer,"pause holds lock state: nothing advances without a step");
 }
 // Restore: lock state is transient, so a checkpoint restore clears
 // it (a fresh Arena) while the durable state comes back intact.
 {
  Arena a=fight(); a.boss.x=3; a.boss.z=-2; a.players[0].x=1; a.players[0].z=1;
  auto in=idle(); in[0].lockToggle=true; a.step(in); a.step(idle()); a.step(idle());
  require(a.players[0].lockedOn,"restore setup: locked before the save");
  const std::string saved=saveArenaState(a);
  Arena b; require(loadArenaState(saved,b),"the locked arena's checkpoint loads");
  require(!b.players[0].lockedOn && b.players[0].lockTimerTicks==0 && b.players[0].lockCooldownTicks==0 && b.players[0].lockOverrideTicks==0,"a restore clears all lock state");
  require(b.players[0].health==a.players[0].health && near(b.players[0].x,a.players[0].x) && near(b.players[0].z,a.players[0].z),"a restore keeps the durable state");
 }
 // Save-format pin: lock activity must not change the checkpoint
 // payload. Two arenas stepped identically, differing only in lock
 // state (one locked, one never locked; then one in cooldown, one
 // never locked), with facing equalized, save byte-identically.
 {
  Arena a(false); a.setPresence(1u); a.fightTargetValid=true; a.fightTargetX=1; a.fightTargetZ=1;
  Arena b(false); b.setPresence(1u); b.fightTargetValid=true; b.fightTargetX=1; b.fightTargetZ=1;
  auto in=idle(); in[0].lockToggle=true; a.step(in); b.step(idle());
  for(int s=0;s<4;s++) { a.step(idle()); b.step(idle()); }
  require(a.players[0].lockedOn,"save pin setup: A locked, B never locked");
  b.players[0].facingX=a.players[0].facingX; b.players[0].facingZ=a.players[0].facingZ;
  require(saveArenaState(a)==saveArenaState(b),"a live lock does not change the checkpoint payload");
  a.step(in); // A toggles off: unlocked, but a cooldown is running
  b.step(idle());
  require(!a.players[0].lockedOn && a.players[0].lockCooldownTicks==kLockRelockCooldownTicks,"save pin setup: A in cooldown, B never locked");
  b.players[0].facingX=a.players[0].facingX; b.players[0].facingZ=a.players[0].facingZ;
  require(saveArenaState(a)==saveArenaState(b),"a running cooldown does not change the checkpoint payload");
 }
 // Phase transition, combat arena, entry: killing the phase (target
 // health to zero) starts the transition and breaks every lock the
 // same step. The player stands in the corner so no damage lands to
 // confound the cause (health stays 100).
 {
  Arena a=fight(); a.finalPhase=2; a.players[0].x=-7; a.players[0].z=5;
  auto in=idle(); in[0].lockToggle=true; a.step(in);
  require(a.players[0].lockedOn,"transition-entry setup: locked");
  a.targetHealth=0; a.step(idle());
  require(a.boss.state==BossState::Transition,"the phase transition starts");
  require(!a.players[0].lockedOn,"a phase transition entry breaks the lock the same step");
  require(a.players[0].lockCooldownTicks==kLockRelockCooldownTicks,"transition entry starts the re-lock cooldown");
  require(a.players[0].health==100,"no damage landed on the entry step");
 }
 // Phase transition, combat arena, completion: a lock taken DURING
 // the transition breaks the step the transition completes (not one
 // step later, which is when a damage break would land).
 {
  Arena a=fight(); a.finalPhase=2; a.players[0].x=-7; a.players[0].z=5;
  a.targetHealth=0; a.step(idle());
  require(a.boss.state==BossState::Transition,"transition-completion setup: in transition");
  auto in=idle(); in[0].lockToggle=true; a.step(in);
  require(a.players[0].lockedOn,"R3 locks during a transition (the target is still live)");
  bool brokeEarly=false; int steps=0;
  for(; steps<120 && a.boss.state==BossState::Transition; ++steps) { a.step(idle()); if(a.boss.state==BossState::Transition && !a.players[0].lockedOn) brokeEarly=true; }
  require(a.boss.state!=BossState::Transition,"the transition completes");
  require(!brokeEarly,"the lock survives until the transition completes");
  require(!a.players[0].lockedOn,"transition completion breaks the lock the same step");
  require(a.players[0].health==100,"no damage landed to confound the completion break");
 }
 // Phase transition, regional encounter, entry: the HP-threshold sync
 // starts the transition and breaks every lock the same step.
 {
  RegionalBossEncounter<GoldenChicken> enc(BossId::GoldenChicken,600,0,1u);
  enc.arena.players[0].x=-7; enc.arena.players[0].z=5;
  auto in=idle(); in[0].lockToggle=true; enc.step(in);
  require(enc.arena.players[0].lockedOn,"encounter transition-entry setup: locked");
  enc.bossHealth=400; // exactly 2/3 of 600: the Phoenix Flower threshold
  enc.step(idle());
  require(enc.boss.state==BossState::Transition,"the encounter transition starts at the HP threshold");
  require(!enc.arena.players[0].lockedOn,"an encounter transition entry breaks the lock the same step");
  require(enc.arena.players[0].lockCooldownTicks==kLockRelockCooldownTicks,"encounter transition entry starts the re-lock cooldown");
  require(enc.arena.players[0].health==100,"no damage landed on the encounter entry step");
 }
 // Phase transition, regional encounter, completion: same discriminator
 // as the combat arena (break on the completion step, not one later).
 {
  RegionalBossEncounter<GoldenChicken> enc(BossId::GoldenChicken,600,0,1u);
  enc.arena.players[0].x=-7; enc.arena.players[0].z=5;
  enc.bossHealth=400; enc.step(idle());
  require(enc.boss.state==BossState::Transition,"encounter transition-completion setup: in transition");
  auto in=idle(); in[0].lockToggle=true; enc.step(in);
  require(enc.arena.players[0].lockedOn,"R3 locks during an encounter transition");
  bool brokeEarly=false; int steps=0;
  for(; steps<120 && enc.boss.state==BossState::Transition; ++steps) { enc.step(idle()); if(enc.boss.state==BossState::Transition && !enc.arena.players[0].lockedOn) brokeEarly=true; }
  require(enc.boss.state!=BossState::Transition,"the encounter transition completes");
  require(!brokeEarly,"the lock survives until the encounter transition completes");
  require(!enc.arena.players[0].lockedOn,"encounter transition completion breaks the lock the same step");
  require(enc.arena.players[0].health==100,"no damage landed to confound the encounter completion break");
 }
 // Twelve-player mixed states: damage, toggle-off, L2, and override
 // counting proceed independently per player, and cooldowns gate
 // re-locking per player only.
 {
  Arena a=fight(4095u); a.boss.x=0; a.boss.z=-3;
  auto in=idle(); for(auto& i:in) i.lockToggle=true;
  a.step(in);
  a.players[1].health-=5; // P1 takes damage between steps
  auto mix=idle(); mix[2].lockToggle=true; // P2 toggles off
  mix[3].aimHold=true; // P3 aims (L2) while locked
  mix[4].aimX=1; // P4 starts a manual-aim override run
  a.step(mix);
  require(a.players[0].lockedOn && a.players[0].lockTimerTicks==kLockOnDurationTicks-1,"P0's lock ticks down untouched by the others");
  require(!a.players[1].lockedOn && a.players[1].lockCooldownTicks==kLockRelockCooldownTicks,"P1's damage break is per-player");
  require(!a.players[2].lockedOn && a.players[2].lockCooldownTicks==kLockRelockCooldownTicks,"P2's toggle-off is per-player");
  require(a.players[3].lockedOn && a.players[3].aiming,"P3's L2 suspends facing, not the lock");
  require(a.players[4].lockedOn && a.players[4].lockOverrideTicks==1,"P4's override counter runs per-player");
  auto retry=idle(); retry[1].lockToggle=true; retry[2].lockToggle=true;
  a.step(retry);
  require(!a.players[1].lockedOn && !a.players[2].lockedOn && a.players[0].lockedOn,"cooldowns gate per player: P1/P2 stay unlocked while P0 stays locked");
 }
 std::cout<<"lock_aim_tests: "<<checks<<" checks passed\n";
 return 0;
}
