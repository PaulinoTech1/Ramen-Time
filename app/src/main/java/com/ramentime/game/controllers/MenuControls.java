package com.ramentime.game.controllers;
/** Merge menu input without replacing the player's controller identity. */
final class MenuControls {
 static float vertical(float stick,float hat,boolean up,boolean down) {
  if(up!=down) return up?-1:1;
  if(Float.isFinite(hat) && Math.abs(hat)>.5f) return hat<0?-1:1;
  return Float.isFinite(stick)?stick:0;
 }
 static float horizontal(float stick,float hat,boolean left,boolean right) {
  if(left!=right) return left?-1:1;
  if(Float.isFinite(hat) && Math.abs(hat)>.5f) return hat<0?-1:1;
  return Float.isFinite(stick)?stick:0;
 }
 static int actor(int[] devices) { if(devices!=null) for(int i=0;i<devices.length;i++) if(devices[i]>=0) return i; return 0; }
 static boolean touchFallback(int device) { return device<0; }
 /** Touch pause bar (touch audit 2026-12-09): every pause panel except
  * the journal (which has its own bar) gets touch Up/Select/Down/Back
  * when P1 has no live controller, including a disconnected P1 in a
  * hybrid party. Before this, Settings/QA Lab/Character rows were
  * reachable by touch only as panel jumps, never selectable. */
 static boolean touchPauseBarShown(boolean paused,boolean touchSlot,int panel) {
  return paused && touchSlot && panel!=2;
 }
 /** Always-on touch chrome (the corner Pause, the card's Pause/Resume, the Hide text toggle):
  * shown only while touch drives P1 (Boss play-test 2026-12-13: once a controller is joined,
  * every touch button leaves the screen). The text toggle stays reachable by controller focus,
  * so it also shows while that focus sits on it. */
 static boolean touchChromeShown(boolean touchMode,boolean controllerFocused) {
  return touchMode || controllerFocused;
 }
 /** Antidote two-tap arm: the controller cure is a deliberate
  * Guard+Confirm combo, so one tap in the scrolling action bar must
  * not spend an antidote. A tap arms; a second tap within 3 s uses;
  * a stale arm re-arms instead of using. Returns true when this tap
  * only arms. */
 static boolean antidoteTapArms(long armedAtMs,long nowMs) {
  return armedAtMs<=0 || nowMs-armedAtMs>3000L || nowMs<armedAtMs;
 }
 // Refusal lines (2026-12-18): a refused RAMEN COUNTER tap names its
 // reason for this long, on every HUD (walking a district, a fight, the
 // counter). It was cleared on the next HUD refresh, about a sixth of a
 // second later, and the walking HUD never showed it at all.
 static final long REFUSAL_SHOW_MS=4000L;
 static boolean refusalFresh(long refusedAtMs,long nowMs) {
  return refusedAtMs>0 && nowMs>=refusedAtMs && nowMs-refusedAtMs<REFUSAL_SHOW_MS;
 }
 /** Hybrid touch fallback belongs to P1's slot, not to "no pad anywhere"
  * (touch depth pass 2): touch-only parties keep touch, a disconnected
  * reserved P1 beside assigned pads keeps touch, and touch that already
  * joined P1 keeps it; an empty P1 beside assigned pads does not summon
  * touch bars over a controller party, and a live P1 pad is always
  * controller-primary. One derivation for bars, hints, and prompt names
  * so they can never disagree about whether touch is live. */
 static boolean touchFallbackActive(int[] devices,String[] identities,boolean touchPlayer) {
  if(devices==null || devices.length==0 || devices[0]>=0) return false;
  if(touchPlayer) return true;
  if(identities!=null && identities.length>0 && identities[0]!=null) return true;
  for(int id:devices) if(id>=0) return false;
  return true;
 }
 /** A pad taking P1 over must not inherit a held touch INTERACT, but P1's
  * own controller Confirm is held in the same interacting[0] flag. Clear it
  * only while touch is the one holding it (touchInteractPointers>0).
  * Hardware test 2026-12-11: clearing it whenever it was set ran on every
  * HUD refresh and wiped P1's held Confirm a few times a second, so P1 on a
  * controller could never finish a 1.5 s revive or cure hold. */
 static boolean clearTouchInteract(boolean touchMode,int touchInteractPointers) {
  return !touchMode && touchInteractPointers>0;
 }
 /** Surface taps act only on a live game surface: never through pause,
  * the map, a video cutscene, or lost focus, where a tap meant to scroll
  * or dismiss would otherwise throw or confirm underneath. */
 static boolean surfaceTapAllowed(boolean focused,boolean paused,boolean mapOpen,boolean videoActive) {
  return focused && !paused && !mapOpen && !videoActive;
 }
 /** Two-tap arm for consequential bar buttons (rest, leave to lobby):
  * the first tap arms and relabels, a second tap inside three seconds
  * confirms, a stale arm never does. */
 static boolean confirmTap(long armedAtMs,long nowMs) {
  return armedAtMs>0 && nowMs>armedAtMs && nowMs-armedAtMs<=3000;
 }
 /** Held move-button axes (LEFT=1, UP=2, DOWN=4, RIGHT=8): one
  * derivation for the move buttons and for a surface release, so
  * releasing a surface drag never zeroes a direction whose button
  * is still held (touch depth pass 3). */
 static float touchAxisX(int mask) { return ((mask&8)!=0?1:0)-((mask&1)!=0?1:0); }
 static float touchAxisZ(int mask) { return ((mask&4)!=0?1:0)-((mask&2)!=0?1:0); }
 /** Multi-pointer held state (touch depth pass 4): two fingers on one
  * held button are two pointers, and lifting one must not clear a
  * direction, interact, guard, or charge the other still holds.
  * Counts clamp at zero; a cancel ends the whole gesture. */
 static int touchPointerCount(int count,boolean down,boolean up,boolean cancel) {
  if(cancel) return 0;
  int held=Math.min(16,Math.max(0,count)); // corrupt counts saturate, never wrap (touch depth 5)
  if(down && up) return held; // a corrupt both-edges event changes nothing
  if(down) return Math.min(16,held+1);
  if(up) return Math.max(0,held-1);
  return held;
 }
 /** Surface-drag axis from a pointer coordinate (touch depth 5):
  * a zero-size surface or a non-finite coordinate reads neutral,
  * never NaN into the published input. */
 static float touchSurfaceAxis(float value,float size,float center,float scale) {
  if(!Float.isFinite(value) || !Float.isFinite(size) || size<=0) return 0;
  float axis=(value/size-center)*scale;
  return Float.isFinite(axis)?Math.max(-1,Math.min(1,axis)):0;
 }
 /** Aim-drag axis from a raw delta (touch depth 5): corrupt
  * coordinates or a zero reach read neutral. */
 static float touchAimAxis(float delta,float reach) {
  if(!Float.isFinite(delta) || !Float.isFinite(reach) || reach<=0) return 0;
  float axis=delta/reach;
  return Float.isFinite(axis)?Math.max(-1,Math.min(1,axis)):0;
 }
 /** A pointer index is usable only inside the event's pointer
  * table (touch depth 5): corrupt indices fail closed instead
  * of throwing out of getX/getPointerId. */
 static boolean touchPointerIndexValid(int index,int pointerCount) {
  return index>=0 && index<pointerCount;
 }
 static int touchHeldMask(int[] counts) {
  int mask=0;
  if(counts!=null) for(int i=0;i<Math.min(4,counts.length);i++) if(counts[i]>0) mask|=1<<i;
  return mask;
 }
 /** Menu/counter touch commands act only for a live touch slot,
  * unpaused, with a menu open: the same gate the pause, journal,
  * and map touch branches already carried, so a stale tap can
  * never confirm for the first assigned pad (touch depth 3). */
 static boolean menuTouchAllowed(boolean touchSlot,boolean paused,boolean menuActive) {
  return touchSlot && !paused && menuActive;
 }
 /** Surface drag moves only on a live world surface: never behind
  * a menu, counter, or choice modal, where the drag belongs to
  * the panel and movement would run underneath it. */
 static boolean surfaceMoveAllowed(boolean focused,boolean paused,boolean mapOpen,boolean videoActive,boolean menuActive) {
  return surfaceTapAllowed(focused,paused,mapOpen,videoActive) && !menuActive;
 }
 // Title/lobby focus label: focus reads by a text marker, never by
 // background color alone. Idempotent both ways so focus churn and
 // label rewrites cannot stack or strand the marker.
 static String focusedLabel(String label,boolean focused) {
  if(label==null) return focused?"> ":"";
  String base=label.startsWith("> ")?label.substring(2):label;
  return focused?"> "+base:base;
 }
 /** Rapid nav+confirm guard (menus depth 4): a Confirm landing
  * inside the 100 ms nav throttle window after a selection move
  * would activate the newly shown row unread, and another
  * player's stick can scroll that row under a host Confirm.
  * The press is held; a fresh press after the window activates
  * what is shown, matching the native menu surfaces. */
 static boolean confirmAfterMove(long lastMoveAtMs,long nowMs) {
  return lastMoveAtMs<0 || nowMs<lastMoveAtMs || nowMs-lastMoveAtMs>=100;
 }
 /** Joiner rule for the pause menu (menus depth 5): the press
  * that joins (or reconnects, or is refused/deferred) a pad is
  * spent joining; it must not also move, confirm, back out, or
  * unpause on the same press, matching the native modal joiner
  * rule. A binding-capture press likewise only binds. Menu
  * authority starts with the next press from a joined slot. */
 static boolean pausePressActs(int slotBefore,boolean bindingCapture) {
  return slotBefore>=0 && !bindingCapture;
 }
 /** D18 (hardware 2026-12-11): a lobby AlertDialog is its own window,
  * so the activity's Confirm handling never sees its keys, and gamepad
  * A reached the slot list only through the framework's fallback key,
  * which the virtual pad did not get. The dialog now handles the pad's
  * own Confirm and Back keys itself. A press acts on release, and only
  * when its press also landed in the dialog: the Confirm press that
  * opened the dialog went to the lobby, and its release must not pick
  * the first slot. Auto-repeat never acts. */
 static final class DialogPad {
  static final int NONE=0,CONSUME=1,ACTIVATE=2,BACK=3;
  private int downDevice=-1,downKey=-1;
  int key(int deviceId,int keyCode,boolean down,int repeatCount,boolean confirm,boolean back) {
   if(!confirm && !back) return NONE;
   if(down) { if(repeatCount==0) { downDevice=deviceId; downKey=keyCode; } return CONSUME; }
   boolean paired=downDevice==deviceId && downKey==keyCode;
   if(paired) { downDevice=-1; downKey=-1; }
   if(!paired) return CONSUME;
   return confirm?ACTIVATE:BACK;
  }
 }
 static String counterTitle(int panel,boolean paused) {
  return (panel==2?"Market cat":panel==3 || panel==4?"Conversation":"Ramen counter")+(paused?" | PAUSED":"");
 }
 // Counter footer (2026-12-18). The default counter view, the festival
 // and the hospital scene (all panel 1) print their own control line
 // natively ("Stick up/down: choose. Confirm: act. Dodge: leave the
 // counter."), so panel 1 gets no second footer. The old one repeated
 // the controls in other words and always ended "Use Challenge the
 // Golden Chicken again to fight.", even after the opening victory,
 // which the cook's own greeting stopped saying (Feel Alive D3).
 // Panels 2-4 (cat, story, customer) and the pending story modal keep
 // theirs. dodge is the Dodge glyph name.
 static String counterFooter(int panel,String dodge) {
  if(panel==1) return "";
  if(panel>=2 && panel<=4) return "D-pad / left stick: choose | Confirm: select | "+dodge+" or Back to counter: close this panel.";
  return "D-pad / left stick: choose | Confirm: continue";
 }
}
