package com.ramentime.game.controllers;

import java.util.regex.Matcher;
import java.util.regex.Pattern;

/** Per-player QTE/cinematic prompt labels (Phase F). A targeted prompt
 * names its player in the header ("PHOENIX FLOWER - P3"); the label
 * resolves through THAT slot's device mapping profile, never the
 * global profile. Untargeted (group) prompts have no player in the
 * header and keep the global resolution: the shared overlay shows one
 * label, and the global profile is every device's fallback. The
 * per-device labels for group prompts need per-player prompt UI, a
 * follow-up, not a silent wrong label. Android-free. */
final class PromptLabels {
 private static final Pattern TARGET=Pattern.compile("(?<![A-Z])P(1[0-2]|[1-9])(?![0-9])");
 private PromptLabels() {}
 /** The targeted slot (0-11) parsed from a prompt header, or -1 when
  * the header names no player. The LAST P-number wins; PHASE, PLAYER,
  * P0, and P13+ never match. */
 static int targetSlot(String header) {
  if(header==null || header.isEmpty()) return -1;
  Matcher m=TARGET.matcher(header);
  int found=-1;
  while(m.find()) { try { found=Integer.parseInt(m.group(1))-1; } catch(NumberFormatException ignored) { return -1; } }
  return found;
 }
 /** The MappingProfile action for a QTE action label, or null for
  * stick actions (DODGE LEFT/RIGHT), which have no button binding. */
 static String actionFor(String qteAction) {
  if(qteAction==null) return null;
  switch(qteAction) {
   case "DODGE!": return "Dodge";
   case "PRESS CONFIRM!": return "Confirm";
   case "MASH DODGE!": return "Dodge";
   case "HOLD, THEN RELEASE!": return "Charge";
   default: return null;
  }
 }
 enum TouchGesture {
  DODGE("Tap to dodge",6,1), CONFIRM("Tap to confirm",9,1),
  LEFT("Tap to move left",0,-1), RIGHT("Tap to move right",0,1),
  CHARGE("Hold, then release",7,1), MASH("Tap repeatedly to dodge",6,1);

  final String instruction;
  final int input;
  final float value;
  TouchGesture(String instruction,int input,float value) {
   this.instruction=instruction;
   this.input=input;
   this.value=value;
  }
 }
 static TouchGesture touchGesture(String action) {
  if(action==null) return null;
  switch(action) {
   case "DODGE!": return TouchGesture.DODGE;
   case "PRESS CONFIRM!": return TouchGesture.CONFIRM;
   case "DODGE LEFT!": return TouchGesture.LEFT;
   case "DODGE RIGHT!": return TouchGesture.RIGHT;
   case "HOLD, THEN RELEASE!": return TouchGesture.CHARGE;
   case "MASH DODGE!": return TouchGesture.MASH;
   default: return null;
  }
 }
 /** Button-cap shapes for QTE glyphs. The shape vocabulary mirrors the tutorial button model
  * (gameplay/moves_tutorial.h buildTutorialButtonModel: ring, cross, square outline, shoulder
  * plate with ticks, stick ring) so the cue and the tutorial teach the same shapes; the cue
  * renders them as an Android drawable because the tutorial model is a native 3D surface and
  * carries default bindings only, while the cue must follow the player's current mapping. */
 enum GlyphShape { FACE_CIRCLE, SHOULDER, TRIGGER, PILL, STICK, DPAD, GENERIC_CAP }
 /** One QTE glyph: the button cap shape, the symbol drawn on it, the button's text label, and
  * the secondary instruction word. Shape, symbol, and text travel together; colour never
  * carries the meaning alone. */
 static final class Glyph {
  final GlyphShape shape; final String symbol; final String label; final String instruction;
  final boolean holdRelease; final int repeat;
  Glyph(GlyphShape shape,String symbol,String label,String instruction,boolean holdRelease,int repeat) {
   this.shape=shape; this.symbol=symbol; this.label=label; this.instruction=instruction;
   this.holdRelease=holdRelease; this.repeat=repeat;
  }
  /** The glyph as text: symbol plus label (the drawable cap carries the same symbol). Caps
   * whose symbol is the label itself (shoulders, triggers, pills) read once. */
  String text() { return symbol.equals(label)?label:symbol+" "+label; }
 }
 // Android gamepad keycode values (KeyEvent), named here so glyph selection stays Android-free:
 // the caller passes the resolved binding keycode and its buttonLabel text.
 private static final int KEY_BUTTON_A=96,KEY_BUTTON_B=97,KEY_BUTTON_X=99,KEY_BUTTON_Y=100;
 private static final int KEY_BUTTON_L1=102,KEY_BUTTON_R1=103,KEY_BUTTON_L2=104,KEY_BUTTON_R2=105;
 private static final int KEY_BUTTON_THUMBL=106,KEY_BUTTON_THUMBR=107,KEY_BUTTON_START=108,KEY_BUTTON_SELECT=109,KEY_BUTTON_MODE=110;
 private static final int KEY_DPAD_UP=19,KEY_DPAD_DOWN=20,KEY_DPAD_LEFT=21,KEY_DPAD_RIGHT=22;
 /** The glyph for a QTE action under the player's current mapping. keyCode and label are the
  * resolved binding for actionFor(qteAction) on the prompt's device (target slot or global);
  * stick directions ignore them (the stick is not a remappable action). Null for an unknown
  * action, so the caller keeps its word-only fallback. */
 static Glyph glyphFor(String qteAction,int keyCode,String label) { return glyphFor(qteAction,keyCode,label,true); }
 /** shapeSymbols false for letter-labelled pads (Xbox/Nintendo/generic):
  * the face cap carries its printed letter, not a PlayStation shape the
  * pad does not have. Sony keeps the shape symbols. */
 static Glyph glyphFor(String qteAction,int keyCode,String label,boolean shapeSymbols) {
  if(qteAction==null) return null;
  switch(qteAction) {
   case "DODGE LEFT!": return new Glyph(GlyphShape.STICK,"◀","Left stick","Move left",false,1);
   case "DODGE RIGHT!": return new Glyph(GlyphShape.STICK,"▶","Left stick","Move right",false,1);
   case "DODGE!": return buttonGlyph(keyCode,label,"Press",false,1,shapeSymbols);
   case "PRESS CONFIRM!": return buttonGlyph(keyCode,label,"Press",false,1,shapeSymbols);
   case "MASH DODGE!": return buttonGlyph(keyCode,label,"Mash",false,3,shapeSymbols);
   case "HOLD, THEN RELEASE!": return buttonGlyph(keyCode,label,"Hold, then release",true,1,shapeSymbols);
   default: return null;
  }
 }
 /** The cap for an inline HUD button symbol (ButtonGlyphs): the same shape and symbol a QTE
  * prompt draws for that keycode, without an instruction word. */
 static Glyph capGlyph(int keyCode,String label,boolean shapeSymbols) { return buttonGlyph(keyCode,label,"",false,1,shapeSymbols); }
 private static Glyph buttonGlyph(int keyCode,String label,String instruction,boolean holdRelease,int repeat,boolean shapeSymbols) {
  String safeLabel=label==null||label.isBlank()?"Button":label;
  switch(keyCode) {
   case KEY_BUTTON_A: return new Glyph(GlyphShape.FACE_CIRCLE,shapeSymbols?"×":safeLabel,safeLabel,instruction,holdRelease,repeat);
   case KEY_BUTTON_B: return new Glyph(GlyphShape.FACE_CIRCLE,shapeSymbols?"○":safeLabel,safeLabel,instruction,holdRelease,repeat);
   case KEY_BUTTON_X: return new Glyph(GlyphShape.FACE_CIRCLE,shapeSymbols?"□":safeLabel,safeLabel,instruction,holdRelease,repeat);
   case KEY_BUTTON_Y: return new Glyph(GlyphShape.FACE_CIRCLE,shapeSymbols?"△":safeLabel,safeLabel,instruction,holdRelease,repeat);
   case KEY_BUTTON_L1: case KEY_BUTTON_R1: return new Glyph(GlyphShape.SHOULDER,safeLabel,safeLabel,instruction,holdRelease,repeat);
   case KEY_BUTTON_L2: case KEY_BUTTON_R2: return new Glyph(GlyphShape.TRIGGER,safeLabel,safeLabel,instruction,holdRelease,repeat);
   case KEY_BUTTON_THUMBL: case KEY_BUTTON_THUMBR: return new Glyph(GlyphShape.STICK,"◎",safeLabel,instruction,holdRelease,repeat);
   case KEY_BUTTON_START: case KEY_BUTTON_SELECT: case KEY_BUTTON_MODE: return new Glyph(GlyphShape.PILL,safeLabel,safeLabel,instruction,holdRelease,repeat);
   case KEY_DPAD_UP: return new Glyph(GlyphShape.DPAD,"▲",safeLabel,instruction,holdRelease,repeat);
   case KEY_DPAD_DOWN: return new Glyph(GlyphShape.DPAD,"▼",safeLabel,instruction,holdRelease,repeat);
   case KEY_DPAD_LEFT: return new Glyph(GlyphShape.DPAD,"◀",safeLabel,instruction,holdRelease,repeat);
   case KEY_DPAD_RIGHT: return new Glyph(GlyphShape.DPAD,"▶",safeLabel,instruction,holdRelease,repeat);
   default: return new Glyph(GlyphShape.GENERIC_CAP,safeLabel,safeLabel,instruction,holdRelease,repeat);
  }
 }
 /** Wrap a per-player QTE status line into groups of 4 players per
  * line so the 12-player status stays readable inside the fixed
  * 350x180dp cue (Feel Alive Batch E). The status is space-separated
  * "P<n> <state>" pairs (DONE/WAIT/OFF or mash counts); anything that
  * is not that shape is returned unchanged, never mangled. */
 static String wrapStatus(String status) {
  if(status==null || status.isEmpty()) return "";
  String[] tokens=status.split(" ");
  if(tokens.length%2!=0 || tokens.length>24) return status; // at most 12 players
  boolean[] seen=new boolean[13];
  for(int i=0;i<tokens.length;i+=2) {
   String label=tokens[i];
   if(label.length()<2 || label.length()>3 || label.charAt(0)!='P') return status;
   try { int n=Integer.parseInt(label.substring(1)); if(n<1 || n>12 || seen[n]) return status; seen[n]=true; }
   catch(NumberFormatException ignored) { return status; }
  }
  StringBuilder out=new StringBuilder();
  for(int i=0;i<tokens.length;i++) {
   if(i>0) out.append(i%8==0?'\n':' ');
   out.append(tokens[i]);
  }
  return out.toString();
 }
 /** The QTE cue text size for a wrapped status line: 30sp for one
  * status line (up to 4 players), 24sp for two (5-8), 20sp for three
  * (9-12). The cue keeps its 350x180dp size; the text shrinks so all
  * lines fit. */
 static float cueTextSizeSp(String wrappedStatus) {
  if(wrappedStatus==null || wrappedStatus.isEmpty()) return 30f;
  int lines=1;
  for(int i=0;i<wrappedStatus.length();i++) if(wrappedStatus.charAt(i)=='\n') lines++;
  return lines<=1?30f:lines==2?24f:20f;
 }
 /** Accessibility sweep 2 (2026-12-09): the cue follows the player's UI Scale setting
  * (0 Small, 1 Normal, 2 Large), by the same ratios the HUD text uses (14/16/20sp).
  * The QTE cue is the most time-critical text in the game; a player who set Large
  * because text is hard to read got a larger HUD and the same cue. Out-of-range
  * values read as Normal. The caller scales the cue box by the same factor, so
  * larger text keeps its room. */
 static float uiScaleFactor(int uiScale) {
  return uiScale==0?14f/16f:uiScale==2?20f/16f:1f;
 }
 /** The QTE glyph cap size in dp under a UI Scale setting (accessibility
  * depth 4): the cap is the primary button representation, so it grows
  * with the cue text instead of staying 56dp at Large. */
 static float glyphSizeDp(int uiScale) { return 56f*uiScaleFactor(uiScale); }
 /** The cue text size under a UI Scale setting. */
 static float cueTextSizeSp(String wrappedStatus,int uiScale) {
  return cueTextSizeSp(wrappedStatus)*uiScaleFactor(uiScale);
 }
}
