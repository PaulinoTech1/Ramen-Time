#pragma once
#include <array>
#include <cmath>
#include <string>
#include "arena.h"
#include "qte.h"
#include "cinematic.h"
namespace ramen {
// Feel Alive Batch E: the focused playable moves tutorial. Transient,
// never saved: it runs once per fresh campaign, offered on the arrival
// pages until the opening fight starts (H-FH-1 re-offer; see
// Session::tutorialOfferDue), using session.arena as a non-combat
// practice arena. The QTE lesson states only code-verified consequences
// (R6.6.3): practice misses cost nothing, the opening prompt costs
// 20, and a missed phase prompt can defeat a hurt player. Any present
// player's success advances a lesson (the opening-dialogue
// convention). Lessons use the REAL arena and the REAL QTE: the
// predicates watch arena events, counters, and positions, never
// scripted flags. The arena is discarded when the opening hands off
// to the real fight, so nothing here can leak into the campaign:
// mastery never drains (the tutorial steps the arena directly, never
// through the fight path), hunger never ticks, and no record changes.
// Voice: C4 is still unanswered, so the tutorial is text only; it
// assumes no voice approach. Touch: Guard, Charge, and Aim have no
// touch input path (controller-only bindings), so those lessons say
// so plainly and stay skippable; a touch player is never soft-locked.
// Pickup follows Move (play-test 2026-11-16): the player refills at the
// pile before any throwing lesson, so eggs are never a mystery.
enum class TutorialLesson { Move, Pickup, Aim, LockOn, Throw, HitTarget, Dodge, Charge, ChargeTogether, Guard, Revive, Cure, Poison, BossReading, Hunger, Builder, Cooking, SoyCard, VisitClock, Qte, Done };
inline constexpr int kTutorialLessonCount=20; // Done is the completion card, not a lesson
struct MovesTutorial {
 bool active{};
 bool decided{}; // the offer was answered by accepting; prevents a re-offer after completion
 TutorialLesson lesson{TutorialLesson::Move};
 // The offer watch: a dodge held from before the offer must not
 // accept it, so the held state starts all-true (release required).
 std::array<bool,12> offerDodgeHeld{{true,true,true,true,true,true,true,true,true,true,true,true}};
 std::array<bool,12> dodgeHeld{},confirmHeld{};
 std::array<float,12> spawnX{},spawnZ{};
 std::array<bool,12> antidoteHeld{}; // Poison lesson: Guard+Interact edge tracker (Session::useAntidote shape); practice-only, never touches meal.diners
 int lessonTicks{};
 int guardTicks{}; // consecutive ticks any present player held Guard
 bool chargeReadySeen{}; // the charge lesson reached full charge; the release throw completes it
 bool chargeStuckSeen{}; // a held Charge is being ignored: the arena chargeBlocked latch is set (a dodge while the button was held) and the hold never clears it until released. The lesson text names the release-and-hold-again recovery (DEV-131/DEV-138 batch, hardware Test 04: one R2 hold did not advance Charge).
 bool antidoteStuckSeen{}; // a held Guard+Confirm is being ignored: the pair was already held when the Poison lesson began, so requireRelease's edge tracker suppresses it until released. The lesson text names the release-and-press-again recovery (same batch: the antidote action was skipped after Revive/Cure, which are completed by holding Confirm).
 int partnerSlot{-1}; // the training-partner slot (lowest non-present slot), or -1 when the party is full
 std::array<int,12> reviveBaseline{},cureBaseline{};
 int collectPressTick{-1},collectPressPlayer{-1},collectPressInventory{};
 QteSequence qte{};
 bool qteStarted{},qteRan{},qteSucceeded{};
 void requireRelease() { dodgeHeld.fill(true); confirmHeld.fill(true); antidoteHeld.fill(true); }
 // The offer watch. Returns true on a fresh Dodge edge. Never
 // consumes Confirm: the press falls through to the opening.
 bool offerStep(const std::array<Input,12>& in,unsigned presence) {
  bool accept=false;
  for(unsigned i=0;i<12;i++) {
   const bool connected=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
   const bool down=connected && in[i].dodge;
   accept=accept||(down && !offerDodgeHeld[i]); offerDodgeHeld[i]=down;
  }
  return accept;
 }
 void begin(unsigned presence,Arena& arena) {
  active=true; decided=true; lesson=TutorialLesson::Move; lessonTicks=0;
  arena=Arena(false); // the practice arena: target at (0,-2), pads, no boss
  arena.setPresence(presence&4095u);
  arena.allowRevive=true; // the regional-encounter mechanism; the revive/cure block runs here
  arena.targetHealth=100;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) { arena.players[i].inventory=4; spawnX[i]=arena.players[i].x; spawnZ[i]=arena.players[i].z; }
  partnerSlot=-1; guardTicks=0; chargeReadySeen=false; chargeStuckSeen=false; antidoteStuckSeen=false; collectPressTick=-1; collectPressPlayer=-1;
  qte.reset(); qteStarted=false; qteRan=false; qteSucceeded=false;
  requireRelease();
 }
 void finish(Arena& arena) {
  clearPartner(arena); qte.reset();
  active=false; decided=true; lesson=TutorialLesson::Done;
 }
 bool present(unsigned i,unsigned presence) const { return i<12 && (presence&(1u<<i))!=0; }
 // The training partner: the lowest slot no player occupies, placed
 // beside the first present player. Restored on every lesson
 // transition and on finish, so it never lingers into later lessons.
 void setupPartner(Arena& arena,unsigned presence,bool downed) {
  clearPartner(arena);
  partnerSlot=-1;
  for(unsigned i=0;i<12;i++) if(!present(i,presence)) { partnerSlot=static_cast<int>(i); break; }
  if(partnerSlot<0) return; // a full party: the lesson renders as a card instead
  unsigned helper=0; while(helper<12 && !present(helper,presence)) ++helper;
  auto& p=arena.players[static_cast<std::size_t>(partnerSlot)];
  const auto& h=arena.players[helper];
  p.present=true; p.x=std::clamp(h.x+.5f,-7.f,7.f); p.z=std::clamp(h.z,-4.5f,5.f);
  p.health=downed?0:100; p.poisonDoses=downed?0:1; p.poisonTicks=0;
  p.reviveTicks=0; p.reviveTarget=-1; p.inventory=0;
  reviveBaseline=arena.reviveCompletions; cureBaseline=arena.cureCompletions;
 }
 void clearPartner(Arena& arena) {
  if(partnerSlot<0) return;
  auto& p=arena.players[static_cast<std::size_t>(partnerSlot)];
  p.present=false; p.health=100; p.poisonDoses=0; p.poisonTicks=0;
  p.x=Arena::pad(partnerSlot); p.z=Arena::padZ(partnerSlot);
  p.reviveTicks=0; p.reviveTarget=-1; p.inventory=0;
  partnerSlot=-1;
 }
 // A card lesson: text plus a Confirm advance (the soy card, the
 // completion card, and the revive/cure fallbacks for a full party).
 // Teach batch (H-FH-2): the words-only lessons (charge-stack, boss
 // reading, hunger, Builder, cooking, visit clock) are cards because
 // the practice arena cannot run their real predicate (no boss, no
 // counter, no meal state, no second charger).
 bool cardLesson() const {
  if(lesson==TutorialLesson::SoyCard || lesson==TutorialLesson::Done) return true;
  if(lesson==TutorialLesson::ChargeTogether || lesson==TutorialLesson::BossReading || lesson==TutorialLesson::Hunger || lesson==TutorialLesson::Builder || lesson==TutorialLesson::Cooking || lesson==TutorialLesson::VisitClock) return true;
  if((lesson==TutorialLesson::Revive || lesson==TutorialLesson::Cure) && partnerSlot<0) return true;
  return false;
 }
 void enterLesson(Arena& arena,unsigned presence) {
  lessonTicks=0; guardTicks=0; chargeReadySeen=false; chargeStuckSeen=false; antidoteStuckSeen=false; collectPressTick=-1; collectPressPlayer=-1;
  requireRelease();
  arena.targetHealth=100; // the target is endlessly re-hittable; every lesson starts fresh
  for(unsigned i=0;i<12;i++) if(present(i,presence)) {
   auto& p=arena.players[i];
   if(lesson==TutorialLesson::Pickup) { p.inventory=0; p.pickupCooldown=1.f; } // empty hands send the player to the pile; time to press Collect first
   else if(p.inventory<4) p.inventory=4; // every lesson starts with ammo
  }
  if(lesson==TutorialLesson::Revive) setupPartner(arena,presence,true);
  if(lesson==TutorialLesson::Cure) setupPartner(arena,presence,false);
  // Teach batch (H-FH-2): the Lock-on lesson publishes the practice
  // target as the fight target on entry only (the practice arena is
  // non-combat, so R3 does nothing there otherwise); advance() clears
  // it on leaving the lesson. The Poison lesson poisons every present
  // player in the practice arena only; the step predicate clears
  // practice doses itself and never calls Session::useAntidote() or
  // touches meal.diners.
  if(lesson==TutorialLesson::LockOn) { arena.fightTargetValid=true; arena.fightTargetX=0; arena.fightTargetZ=-2; }
  if(lesson==TutorialLesson::Poison) for(unsigned i=0;i<12;i++) if(present(i,presence)) { arena.players[i].poisonDoses=1; arena.players[i].poisonTicks=0; }
  if(lesson==TutorialLesson::Qte) { qte.reset(); qteStarted=false; }
 }
 void advance(Arena& arena,unsigned presence) {
  const bool leavingPartner=lesson==TutorialLesson::Revive || lesson==TutorialLesson::Cure;
  if(leavingPartner) clearPartner(arena);
  if(lesson==TutorialLesson::LockOn) arena.endFightTarget(); // the practice target publishes only for the Lock-on lesson; later lessons have no phantom target
  if(lesson==TutorialLesson::HitTarget) arena.targetHealth=100; // the target is endlessly re-hittable
  if(lesson==TutorialLesson::Done) { finish(arena); return; }
  lesson=static_cast<TutorialLesson>(static_cast<int>(lesson)+1);
  enterLesson(arena,presence);
 }
 void step(const std::array<Input,12>& in,unsigned presence,Arena& arena) {
  if(!active) return;
  presence&=4095u;
  // prepareArenaFrame resets presence every frame; re-assert the partner.
  if(partnerSlot>=0) arena.players[static_cast<std::size_t>(partnerSlot)].present=true;
  bool dodgeEdge=false,confirmEdge=false;
  for(unsigned i=0;i<12;i++) {
   const bool connected=present(i,presence) && in[i].connected && !in[i].cancel;
   const bool dodgeDown=connected && in[i].dodge;
   dodgeEdge=dodgeEdge||(dodgeDown && !dodgeHeld[i]); dodgeHeld[i]=dodgeDown;
   const bool confirmDown=connected && (in[i].interact || in[i].fire);
   confirmEdge=confirmEdge||(confirmDown && !confirmHeld[i]); confirmHeld[i]=confirmDown;
  }
  // Skip: a fresh Dodge edge skips the lesson, except the Dodge lesson
  // (Dodge completes it) and the QTE lesson (its timeout completes it).
  if(dodgeEdge && lesson!=TutorialLesson::Dodge && lesson!=TutorialLesson::Qte) { advance(arena,presence); return; }
  if(lessonTicks<100000) ++lessonTicks;
  if(cardLesson()) {
   arena.clearEvents(); arena.step(in); // the practice space stays alive behind the card
   if(confirmEdge) advance(arena,presence);
   return;
  }
  if(lesson==TutorialLesson::Qte) {
   if(!qteStarted) {
    const QtePrompt prompts[2]={{QteAction::Dodge,-1,156},{QteAction::Confirm,-1,156}};
    qteStarted=qte.begin(prompts,2,true); // group prompts, the tutorial window, no prelude
    qte.stopOnMiss=false;
    if(!qteStarted) { advance(arena,presence); return; } // a broken def must never strand the tutorial
   }
   arena.clearEvents(); arena.step(in);
   qte.step(in,presence);
   if(qte.finished) { qteRan=true; qteSucceeded=qte.succeeded(); advance(arena,presence); }
   return;
  }
  // Practice never strands an empty hand: outside the Pickup lesson an
  // empty player is topped back up, so "keep throwing until one lands"
  // always has eggs to throw.
  if(lesson!=TutorialLesson::Pickup) for(unsigned i=0;i<12;i++) if(present(i,presence) && arena.players[i].inventory==0) arena.players[i].inventory=4;
  arena.clearEvents(); arena.step(in);
  bool complete=false;
  switch(lesson) {
   case TutorialLesson::Move:
    for(unsigned i=0;i<12;i++) if(present(i,presence)) { const float dx=arena.players[i].x-spawnX[i],dz=arena.players[i].z-spawnZ[i]; if(dx*dx+dz*dz>.25f) complete=true; }
    break;
   case TutorialLesson::Aim:
    for(unsigned i=0;i<12;i++) if(present(i,presence)) { const float ax=Arena::safe(in[i].aimX),az=Arena::safe(in[i].aimZ); if(ax*ax+az*az>.0225f) complete=true; }
    break;
   case TutorialLesson::LockOn:
    for(unsigned i=0;i<12;i++) if(present(i,presence) && arena.players[i].lockedOn) complete=true;
    break;
   case TutorialLesson::Throw:
    for(unsigned i=0;i<12;i++) if(present(i,presence) && (arena.players[i].events&2u)!=0) complete=true;
    break;
   case TutorialLesson::HitTarget:
    complete=arena.targetHealth<100;
    break;
   case TutorialLesson::Dodge:
    for(unsigned i=0;i<12;i++) if(present(i,presence) && (arena.players[i].events&8u)!=0) complete=true;
    break;
   case TutorialLesson::Charge: {
    // A full charge, then the release throw: only a full-charge egg
    // completes the lesson, so a dodge-cancel plus a normal throw
    // never counts. chargeReadySeen drives the "Charged!" text.
    for(unsigned i=0;i<12;i++) if(present(i,presence) && (arena.players[i].events&16u)!=0) chargeReadySeen=true;
    // A held Charge the arena is ignoring: chargeBlocked is set (a
    // dodge while the button was held) and only a charge-false tick
    // clears it, so the hold never charges until released. The latch
    // itself is pinned arena behaviour (charge_stack_tests: a join
    // straight out of a disconnect never starts); the lesson names
    // the recovery instead of leaving the player on a dead button.
    chargeStuckSeen=false;
    for(unsigned i=0;i<12;i++) if(present(i,presence) && in[i].connected && !in[i].cancel && in[i].charge && arena.players[i].chargeBlocked && !arena.players[i].charging) chargeStuckSeen=true;
    for(const auto& e:arena.eggs) if(e.active && e.fullCharge && e.owner>=0 && e.owner<12 && present(static_cast<unsigned>(e.owner),presence)) complete=true;
    break;
   }
   case TutorialLesson::Guard: {
    bool guarding=false;
    for(unsigned i=0;i<12;i++) if(present(i,presence) && arena.players[i].guarding) guarding=true;
    guardTicks=guarding?guardTicks+1:0;
    complete=guardTicks>=30;
    break;
   }
   case TutorialLesson::Pickup: {
    // Honest rehearsal of the combat input: press Collect at your own
    // pile, then a reload lands. The non-combat arena refills on
    // proximity alone, so the press plus the increase is the lesson.
    for(unsigned i=0;i<12;i++) if(present(i,presence)) {
     const auto& p=arena.players[i];
     const float dx=p.x-Arena::pad(static_cast<int>(i)),dz=p.z-Arena::padZ(static_cast<int>(i));
     if(collectPressTick<0 && in[i].collect && dx*dx+dz*dz<1.f) { collectPressTick=lessonTicks; collectPressPlayer=static_cast<int>(i); collectPressInventory=p.inventory; }
    }
    if(collectPressTick>=0) {
     auto& p=arena.players[static_cast<std::size_t>(collectPressPlayer)];
     if(p.inventory>collectPressInventory) complete=true;
     else if(lessonTicks-collectPressTick>60) { p.inventory=0; collectPressTick=-1; collectPressPlayer=-1; } // stale press: room to reload again, press again
    }
    break;
   }
   case TutorialLesson::Revive: {
    int total=0,base=0;
    for(unsigned i=0;i<12;i++) if(present(i,presence)) { total+=arena.reviveCompletions[i]; base+=reviveBaseline[i]; }
    complete=total>base;
    break;
   }
   case TutorialLesson::Cure: {
    int total=0,base=0;
    for(unsigned i=0;i<12;i++) if(present(i,presence)) { total+=arena.cureCompletions[i]; base+=cureBaseline[i]; }
    complete=total>base;
    break;
   }
   case TutorialLesson::Poison: {
    // Practice-only cure: a Guard+Interact edge clears that player's
    // practice doses/ticks here. It never calls Session::useAntidote()
    // and never touches meal.diners: the rehearsal consumes no
    // antidote and spends no tickets; the text states the real cost.
    // A held Guard+Confirm the edge tracker is suppressing: the pair
    // was already held when the lesson began (carried out of Cure,
    // which is completed by holding Confirm), so requireRelease filled
    // antidoteHeld and the hold never fires until released. The
    // fresh-press rule itself is pinned (a pre-held combo must not
    // complete the lesson); the lesson names the recovery instead.
    antidoteStuckSeen=false;
    for(unsigned i=0;i<12;i++) if(present(i,presence)) {
     const bool held=in[i].connected && !in[i].cancel && in[i].guard && in[i].interact;
     if(held && !antidoteHeld[i] && arena.players[i].poisonDoses>0) { arena.players[i].poisonDoses=0; arena.players[i].poisonTicks=0; complete=true; }
     if(held && antidoteHeld[i] && arena.players[i].poisonDoses>0) antidoteStuckSeen=true;
     antidoteHeld[i]=held;
    }
    break;
   }
   default: break;
  }
  if(complete) advance(arena,presence);
 }
 // The QTE cue is visible (the JNI cinematicText branch reads this).
 bool qteVisible() const { return active && lesson==TutorialLesson::Qte && qteStarted && qte.active() && qte.promptVisible(); }
 // The local cinematic def for the practice prompts. NOT in
 // kCinematicDefs: it has no boss, trigger, or camera timeline, and
 // validCinematicRegistry must never see it.
 static const CinematicDef& practiceDef() {
  static const CinematicDef def{"moves_tutorial","","","",{},0,"","","",false};
  return def;
 }
};
// The tutorial text for the opening-text surface. First line is the
// title; {Action} tokens render through HudText.readable with the
// player's real bindings. No " | " separators (readable rewrites them).
inline std::string tutorialText(const MovesTutorial& t) {
 std::string out="MOVES PRACTICE\n";
 if(t.lesson==TutorialLesson::Done) {
  if(t.qteRan) out+=t.qteSucceeded?"Practice prompts: clean. Every prompt was answered.\n":"Practice prompts: a prompt was missed. In a real fight, a missed prompt means a hit.\n";
  out+="You know the moves.\nThe campaign: defeat the fourteen seal holders across Worcester, then return for the final Golden Chicken rematch.\n{Map} shows the map. {Explore} leaves the Market. {Dodge} mounts or dismounts the scooter (2x walking speed, outdoors only). {Pause} pauses.\nPress {Confirm} to start lunch.";
  return out;
 }
 const int n=static_cast<int>(t.lesson)+1;
 out+="Lesson "+std::to_string(n)+" of "+std::to_string(kTutorialLessonCount)+": ";
 switch(t.lesson) {
  case TutorialLesson::Move: out+="Walk\nWalk with the left stick. (touch: swipe the left side, or use the direction buttons)"; break;
  case TutorialLesson::Aim: out+="Aim\nAim with the right stick. Your facing follows your aim, and eggs fly where you face. (touch: aiming has no touch button yet, skip this lesson with {Dodge})"; break;
  case TutorialLesson::LockOn: out+="Lock-on\nPress R3 to lock on to the target. Your aim follows it while the lock holds.\nA lock lasts about 3 seconds. Taking a hit, dodging, or aiming by hand for a while breaks it, and then you wait about 2 seconds before you can lock on again. Hold L2 to aim by hand without breaking the lock. (touch: lock-on has no touch button yet, skip this lesson with {Dodge})"; break;
  case TutorialLesson::Throw: out+="Throw\nPress {Throw} to throw an egg. (touch: tap the right side)"; break;
  case TutorialLesson::HitTarget: out+="Hit the target\nThrow an egg at the practice target ahead of you. The target resets, so keep throwing until one lands."; break;
  case TutorialLesson::Dodge: out+="Dodge\nPress {Dodge} to dodge. A dodge carries you a short distance and avoids hits. (touch: DODGE / BACK)"; break;
  case TutorialLesson::Charge:
   out+="Charge\n";
   out+=t.chargeReadySeen?"Charged! Release {Charge} to throw a charged egg.":"Hold {Charge} until the charge is ready, then release to throw a charged egg. A charged egg hits harder. (touch: charging has no touch button yet, skip this lesson with {Dodge})";
   if(t.chargeStuckSeen && !t.chargeReadySeen) out+="\nThat hold is not charging: release {Charge} and hold it again.";
   break;
  case TutorialLesson::ChargeTogether: out+="Charge together\nAlone, a charged egg hits for its own damage. With friends, charge together for more: stand touching, start charging within half a second of each other, and stand still while you charge. Up to three can stack, and each stacked egg hits 1.5 times as hard. Moving or dodging breaks the stack. (This one is words only: a stack needs a real fight and a second charger. Press {Confirm} to continue.)"; break;
  case TutorialLesson::Guard: out+="Guard\nHold {Guard} to brace. Guarding halves boss damage and blocks thrown eggs. (touch: guarding has no touch button yet, skip this lesson with {Dodge})"; break;
  case TutorialLesson::Pickup: out+="Pick up eggs\nYou have no eggs yet. Walk back to your egg pile and press {Collect} to pick some up. In a fight, eggs run out, and the piles refill them. (touch: PICK UP EGGS)"; break;
  case TutorialLesson::Revive:
   out+="Revive\n";
   out+=t.partnerSlot>=0?"A training partner is down beside you. Stand next to them and hold {Confirm} to revive them. You must stand still. (touch: hold INTERACT)":"Revive: stand beside a downed teammate and hold {Confirm} to revive them. You must stand still. (With a full party there is no spare training partner, so this one is words only. Press {Confirm} to continue.)";
   break;
  case TutorialLesson::Cure:
   out+="Cure poison\n";
   out+=t.partnerSlot>=0?"A training partner is poisoned. Stand next to them and hold {Confirm} to cure them. You must stand still. (touch: hold INTERACT)":"Cure: stand beside a poisoned teammate and hold {Confirm} to cure them. You must stand still. (With a full party there is no spare training partner, so this one is words only. Press {Confirm} to continue.)";
   break;
  case TutorialLesson::Poison: {
   out+="Poison and antidote\nYou are poisoned. Poison drains 1 health per dose every half second, and at 2 doses it spreads to a teammate standing close to you.\nHold {Guard} and {Confirm} together to cure yourself. In a real fight that spends one antidote, so buy antidotes first: 2 noodle tickets each, up to 6. A teammate can also cure you the way you cured the training partner: stand close and hold {Confirm}.";
   if(t.antidoteStuckSeen) out+="\nThat hold did not count: release {Guard} and {Confirm}, then hold them together again.";
   break;
  }
  case TutorialLesson::BossReading: out+="Read the boss\nEvery boss attack starts with a short wind-up. The floor shows where the hit lands: a marked shape is damage, so step out of it before it fires.\nAlone, the first Golden Chicken carries 600 health in each of its three phases, 1800 in all. A full-charge egg deals 30, so that is 60 full-charge hits alone. More players, a tougher bird. When the fight changes phase it says so, and every lock breaks.\nSome bosses mark the floor. Throw an egg across a marked panel to vent it before it bursts. Some pull loose eggs toward one point, then fire along a line: do not stand in the line. Some strike a vessel three times: it breaks on the third, so move clear before then.\nPress {Confirm} to continue."; break;
  case TutorialLesson::Hunger: out+="Eat before a fight\nFood sets how you start a fight. Starving (under 20 fullness): 90 health, 9 eggs. Peckish (20 to 59): 100 health, 12 eggs. Satisfied (60 to 89): 100 health, 14 eggs. Full (90 and up): 100 health, 16 eggs. You start Peckish, and you cannot eat once you are Full. Food slowly drains while you fight, so eat before a rematch, not during one.\nPress {Confirm} to continue."; break;
  case TutorialLesson::Builder: out+="Strengthen your bowl\n\"Strengthen your bowl and equipment\" means: open the Bowl Builder and spend what you have earned. It has four parts: Bowl, Ingredients, Techniques, and Attributes. Attributes are Vitality (more health), Strength (harder eggs), Agility (faster walking, quicker dodge), Technique (faster charge), Endurance (shorter stuns), Precision (faster eggs), and Culinary Mastery (stronger synergies). Only things you own can be equipped. You earn more from quests, from levels, and from tasting at the counter.\nPress {Confirm} to continue."; break;
  case TutorialLesson::Cooking: out+="Cook a bowl\nCooking is how you learn recipes, earn experience, and unlock ingredients. Pick a broth, noodles, and tare, then hold {Confirm} to heat the pot and release to cool: keep it in the band and do not let it scorch. The first bowl you finish with each broth earns 25 experience. Cooking costs no tickets and no ingredients. The cook shows you how.\nPress {Confirm} to continue."; break;
  case TutorialLesson::SoyCard: out+="Soy sauces\nSoy sauces change how you fight. They are not part of this first fight. After it, you will find the soy case: buy sauces with noodle tickets, or earn rarer ones from quests. Each sauce does one thing: read it before you equip it. Light makes you walk faster, Aged makes your eggs hit harder, and Antivenom keeps poison to one dose.\nPress {Confirm} to continue."; break;
  case TutorialLesson::VisitClock: out+="The story runs on visits\nQuests and regulars run on visits, not on the clock. Every time you come back to the counter, the counter stories move a step: regulars change, quests advance. Other stories move when you return to their places. Coming back is how the story advances. Waiting does not move it.\nPress {Confirm} to continue."; break;
  case TutorialLesson::Qte: out+="Quick prompts\nWatch for the big prompt. Press the button it names before time runs out.\nThis one is practice: missing here costs nothing. In a real fight, a missed prompt costs health: the opening prompt costs 20, and a missed phase prompt can defeat a hurt player."; break;
  default: break;
 }
 if(t.lesson!=TutorialLesson::Dodge && t.lesson!=TutorialLesson::Qte) out+="\n{Dodge}: skip this lesson";
 return out;
}
// The offer line, appended to the arrival page text while the offer is due.
inline std::string tutorialOfferLine() {
 return "\n\nNew here? Press {Dodge} for moves practice, or press {Confirm} to start lunch.";
}
}
