package com.ramentime.game.controllers;
/** Stable action IDs: hiding an entry never changes what another ID does. */
final class PauseMenu {
 static final int BASELINE=(1<<0)|(1<<1)|(1<<5)|(1<<6)|(1<<7);
 static final int RESTART=8;
 // Restart fight has no bit in knownPauseFeatures: bits 8, 9, 10 are the
 // cat/canal/counter discovery flags, so the restart entry rides bit 11,
 // set by GameActivity only while a restartable fight is paused (Batch B).
 static final int RESTART_BIT=1<<11;
 // Back to Boss Select (Batch S1): the suite pause menu's
 // abandon-fight entry. Like Restart, it has no bit in
 // knownPauseFeatures: bit 9 is the canal discovery flag, so the
 // entry rides bit 12, set by GameActivity only while a suite
 // fight is paused. visible() special-cases it before the generic
 // (1<<action) check, so the canal flag never surfaces it.
 static final int BACK_TO_SELECT=9;
 static final int BACK_TO_SELECT_BIT=1<<12;
 static final int TOGGLE_TEXT=10;
 static final int TOGGLE_TEXT_BIT=1<<13;
 // The Boss Suite pause mask (Batch S1, fork default F1): Resume,
 // Controller Options, and Return to Main Menu always; Restart
 // fight and Back to Boss Select only while a fight is live.
 // Settings (and the QA Lab row behind it), Character, Bowl
 // Builder, Journal, and Map stay hidden in suite mode. The mask
 // is computed in Java from the cached fight flag, never native.
 static int suiteMask(boolean fightActive) {
  int mask=(1<<0)|(1<<6)|(1<<7);
  if(fightActive) mask|=RESTART_BIT|BACK_TO_SELECT_BIT;
  return mask;
 }
 // Restart visibility (Batch S0, A7): Restart fight is offered
 // while a fight is paused, opening or regional. The predicate is
 // the modal guards only: a regional fight satisfies the same
 // shape as the opening fight (no modal open, not exploring, not
 // in the opening), so regionalActive is deliberately not an
 // input. The dispatch (opening rebuild vs regional rebuild) is
 // GameActivity's, keyed on regionalActive at consumption time.
 static boolean restartable(boolean inOpening,boolean inCounter,boolean inSoy,boolean inBuilder,boolean inChallenge,boolean inCooking,boolean inWorld,boolean inFortune) {
  return !inOpening && !inCounter && !inSoy && !inBuilder && !inChallenge && !inCooking && !inWorld && !inFortune;
 }
 static final String[] ENTRIES={"Resume","Character","Bowl Builder","Quest Journal","World Map","Settings","Controller Options","Return to Main Menu","Restart fight","Back to Boss Select","Hide text"};
 // Menus depth 2: the touch MENU shortcuts in the action bar obey
 // the same visibility mask as the controller list. QA Lab has no
 // pause entry of its own; it rides the Settings entry (5), so the
 // suite mask that hides Settings also closes the touch QA Lab
 // shortcut instead of letting it bypass the suite hiding.
 static final int QA_LAB_TOUCH=11;
 static boolean touchAllowed(int mask,int action) {
  if(action==QA_LAB_TOUCH) return visible(mask,5);
  return visible(mask,action);
 }
 // Destructive pause entries (Restart fight, Return to Main Menu)
 // share the two-press arm: the first Confirm arms and the entry
 // names the second press, moving the selection disarms. Every
 // other entry reads plainly whether armed or not.
 static String entryLabel(int action,boolean armed,String confirmName) {
  if(action<0 || action>=ENTRIES.length) return "";
  if(armed && (action==RESTART || action==7)) return ENTRIES[action]+"? Press "+confirmName+" again";
  return ENTRIES[action];
 }
 // Settings rows that Confirm can change. Row 6 (Cast Gameplay) is
 // informational text only, and the voice rows (7-9) cannot act
 // when no voice engine is available; the panel footnotes say so
 // instead of letting Confirm press silently do nothing.
 static boolean settingsRowActs(int row,boolean voiceAvailable) {
  return settingsRowActs(row,voiceAvailable,true);
 }
 // Menus depth 3: voice style (row 8) acts only when voices can
 // actually cycle; with one usable voice Confirm changes nothing
 // and the row model must say so, matching its footnote.
 static boolean settingsRowActs(int row,boolean voiceAvailable,boolean voiceStyleActs) {
  if(row==6) return false;
  if(row==8) return voiceAvailable && voiceStyleActs;
  if(row==7 || row==9) return voiceAvailable;
  return row>=0 && row<SETTINGS_ROWS;
 }
 // Settings panel rows (menus refinement 2026-12-09): the row model
 // lives here so navigation is testable without the activity. Rows
 // 3-5 are the accessibility options that already existed in prefs
 // and the engine (hold to mash, auto-cross streets, high contrast)
 // but had no row, so a player could never reach them. GameActivity
 // renders and activates by these indices; inserting a row means
 // updating the constants, the renderer, and the activate chain.
 static final int SETTINGS_ROWS=14;
 static final int SETTINGS_UI_SCALE=0,SETTINGS_RENDER_QUALITY=1,SETTINGS_REDUCED_MOTION=2;
 static final int SETTINGS_HOLD_TO_MASH=3,SETTINGS_AUTO_CROSS=4,SETTINGS_HIGH_CONTRAST=5;
 static final int SETTINGS_CAST=6,SETTINGS_READING_VOICE=7,SETTINGS_VOICE_STYLE=8;
 static final int SETTINGS_CHARACTER_VOICES=9,SETTINGS_TELEMETRY=10;
 static final int SETTINGS_QA_LAB=11,SETTINGS_FIELD_MANUAL=12,SETTINGS_LONGER_PROMPTS=13;
 // Settings left/right adjust (menus depth 4): D-pad left/right
 // were consumed silently in the pause branch, and cycle rows
 // (UI Scale, Render Quality, Voice style) stepped forward only,
 // so backing up one value meant cycling the whole ring. Cycle
 // rows step both ways, toggle rows flip either way, action rows
 // (QA Lab, Field Manual) launch on Confirm only so a stray
 // left/right never leaves Settings, and the informational Cast
 // row never acts.
 static final int SETTINGS_NONE=0,SETTINGS_CYCLE=1,SETTINGS_TOGGLE=2,SETTINGS_ACTION=3;
 static int settingsAdjustKind(int row) {
  switch(row) {
   case SETTINGS_UI_SCALE: case SETTINGS_RENDER_QUALITY: case SETTINGS_VOICE_STYLE: return SETTINGS_CYCLE;
   case SETTINGS_REDUCED_MOTION: case SETTINGS_HOLD_TO_MASH: case SETTINGS_AUTO_CROSS:
   case SETTINGS_HIGH_CONTRAST: case SETTINGS_READING_VOICE: case SETTINGS_CHARACTER_VOICES:
   case SETTINGS_TELEMETRY: case SETTINGS_LONGER_PROMPTS: return SETTINGS_TOGGLE;
   case SETTINGS_QA_LAB: case SETTINGS_FIELD_MANUAL: return SETTINGS_ACTION;
   default: return SETTINGS_NONE;
  }
 }
 static int cycleValue(int value,int direction,int count) {
  if(count<=0) return 0;
  return Math.floorMod(value+(direction<0?-1:direction>0?1:0),count);
 }
 // Panel cursor wrap (menus depth 5): the Controller Options and
 // QA Lab cursors wrapped with raw %, so a corrupt negative cursor
 // stayed negative and activation indexed slots/checks out of
 // bounds. Wrap and clamp fail closed for any stored cursor.
 static int wrapCursor(int cursor,int direction,int rows) {
  if(rows<=0) return 0;
  return Math.floorMod(cursor+(direction<0?-1:direction>0?1:0),rows);
 }
 static int clampCursor(int cursor,int rows) {
  if(rows<=0) return 0;
  return Math.max(0,Math.min(rows-1,cursor));
 }
 // Settings ACTION rows launch on Confirm only (menus depth 5):
 // depth 4 stated the rule but adjustSettings(1) served both
 // Confirm and D-pad right, so a stray right launched the QA Lab
 // or Field Manual. The launch gate now names its source.
 static boolean settingsAdjustActs(int kind,int direction,boolean fromConfirm) {
  if(kind==SETTINGS_NONE) return false;
  if(kind==SETTINGS_ACTION) return fromConfirm;
  return true;
 }
 static int settingsMove(int row,int direction) {
  if(direction==0) return row<0||row>=SETTINGS_ROWS?0:row;
  int next=row<0||row>=SETTINGS_ROWS?0:row;
  return (next+(direction<0?SETTINGS_ROWS-1:1))%SETTINGS_ROWS;
 }
 static boolean visible(int mask,int action) {
  if(action==RESTART) return (mask&RESTART_BIT)!=0;
  if(action==BACK_TO_SELECT) return (mask&BACK_TO_SELECT_BIT)!=0;
  if(action==TOGGLE_TEXT) return (mask&TOGGLE_TEXT_BIT)!=0;
  return action>=0 && action<ENTRIES.length && (mask&(1<<action))!=0;
 }
 static int normalize(int action,int mask) { return visible(mask,action)?action:0; }
 static int move(int action,int direction,int mask) {
  if(direction==0) return normalize(action,mask);
  int next=normalize(action,mask);
  for(int i=0;i<ENTRIES.length;i++) {
   next=(next+(direction<0?ENTRIES.length-1:1))%ENTRIES.length;
   if(visible(mask,next)) return next;
  }
  return 0;
 }
 // Back (Circle/Dodge) target for a pause panel (F3): every nested panel
 // backs out to the menu list, the menu list backs out of pause entirely
 // (resume), and a running QA Lab check is cancelled instead of leaving
 // the panel. The QA Lab backs out to Settings, where it was opened from,
 // matching its own Back row. BACK_RESUME is the resume signal; the
 // caller cancels a running Lab check when back() returns the Lab panel.
 static final int BACK_RESUME=-1;
 static int back(int panel,boolean labRunning) {
  if(panel==5 && labRunning) return 5;
  if(panel==0) return BACK_RESUME;
  if(panel==5) return 3;
  return 0;
 }
 // Back fires on the profile's Dodge binding, or on the physical Circle
 // button when Circle is otherwise unbound on that pad. Back must never
 // strand on a remapped or repaired profile: a pad whose stored profile
 // lost its Dodge binding (repair-to-unbound) would otherwise have no
 // working Back key while every other pad works, which is exactly the
 // one-pad failure F3 reports. A Circle bound to a different action
 // keeps that action's meaning; the fallback only fires when Circle is
 // bound to nothing at all. Keycodes are opaque ints here, as in
 // MappingProfile; the Android layer supplies the KeyEvent values.
 static boolean isBackKey(int keyCode,int dodgeBinding,int circleKeyCode,boolean circleUnbound) {
  if(keyCode==dodgeBinding) return true;
  return circleUnbound && keyCode==circleKeyCode;
 }
}
