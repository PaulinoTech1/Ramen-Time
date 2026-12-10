package com.ramentime.game.controllers;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
/** Accessibility depth pass 4: UI Scale and high contrast reach the
 * GameActivity touch surfaces, not only the HUD card. The action bar,
 * world/combat touch bars, pause footer, text-hide toggle, and QTE cue
 * stayed fixed 12sp translucent glass while the HUD scaled and went
 * opaque, so a Large/high-contrast player got the setting on the card
 * and not on the buttons they tap or the timed cue they must read. */
public final class AccessibilityDepth4Checks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 private static Path repoRoot() {
  Path p=Paths.get(System.getProperty("user.dir")).toAbsolutePath();
  while(p!=null && !Files.exists(p.resolve("app/src/main/java/com/ramentime/game/controllers/GameActivity.java"))) p=p.getParent();
  if(p==null) throw new AssertionError("repo root not found");
  return p;
 }
 private static String read(Path root,String relative) throws Exception {
  return new String(Files.readAllBytes(root.resolve(relative)),StandardCharsets.UTF_8);
 }
 public static void main(String[] args) throws Exception {
  // High-contrast variants: opaque, glass unchanged when off, text clears 7:1.
  check(((GlassTextStylePolicy.qteArgb(true)>>>24)&0xff)==255,"high-contrast QTE cue is opaque");
  check(GlassTextStylePolicy.qteArgb(false)==GlassTextStylePolicy.QTE_ARGB,"glass QTE cue unchanged when high contrast is off");
  check(GlassTextStylePolicy.worstFillContrast(GlassTextStylePolicy.QTE_TEXT_ARGB,GlassTextStylePolicy.qteArgb(true))>=7.0,"QTE text clears 7:1 on the high-contrast cue");
  check(GlassTextStylePolicy.worstFillContrast(GlassTextStylePolicy.QTE_TEXT_ARGB,GlassTextStylePolicy.qteArgb(true))>GlassTextStylePolicy.worstFillContrast(GlassTextStylePolicy.QTE_TEXT_ARGB,GlassTextStylePolicy.qteArgb(false)),"high-contrast cue is strictly stronger than glass");
  check(((GlassTextStylePolicy.buttonFocusArgb(true)>>>24)&0xff)==255,"high-contrast focus fill is opaque");
  check(GlassTextStylePolicy.buttonFocusArgb(false)==GlassTextStylePolicy.BUTTON_FOCUS_ARGB,"glass focus fill unchanged when off");
  check(GlassTextStylePolicy.worstFillContrast(GlassTextStylePolicy.CREAM_ARGB,GlassTextStylePolicy.buttonFocusArgb(true))>=7.0,"focused toggle text clears 7:1 high contrast");
  check(((GlassTextStylePolicy.buttonLockedArgb(true)>>>24)&0xff)==255,"high-contrast locked fill is opaque");
  check(GlassTextStylePolicy.buttonLockedArgb(false)==GlassTextStylePolicy.BUTTON_LOCKED_ARGB,"glass locked fill unchanged when off");
  check(GlassTextStylePolicy.worstFillContrast(GlassTextStylePolicy.LOCKED_TEXT_ARGB,GlassTextStylePolicy.buttonLockedArgb(true))>=7.0,"locked text clears 7:1 high contrast");
  // QTE glyph cap scales with UI Scale like the cue text.
  check(Math.abs(PromptLabels.glyphSizeDp(1)-56f)<0.001f,"Normal glyph cap is 56dp");
  check(Math.abs(PromptLabels.glyphSizeDp(2)-70f)<0.001f,"Large glyph cap grows with UI Scale");
  check(Math.abs(PromptLabels.glyphSizeDp(0)-49f)<0.001f,"Small glyph cap shrinks with UI Scale");
  check(Math.abs(PromptLabels.glyphSizeDp(99)-56f)<0.001f,"out-of-range scale reads Normal");
  // Applied wiring, house source-check style.
  Path root=repoRoot();
  String activity=read(root,"app/src/main/java/com/ramentime/game/controllers/GameActivity.java");
  check(activity.contains("scaleTouchBar(actionScroll"),"action bar follows UI Scale and high contrast");
  check(activity.contains("scaleTouchBar(touchWorldBar"),"world touch bar follows UI Scale and high contrast");
  check(activity.contains("scaleTouchBar(touchCombatBar"),"combat touch bar follows UI Scale and high contrast");
  check(activity.contains("pauseFooterPanel.setColor(GlassTextStylePolicy.panelArgb(highContrastUi))"),"pause footer fill follows high contrast");
  check(activity.contains("qtePrompt.setBackgroundTintList(android.content.res.ColorStateList.valueOf(GlassTextStylePolicy.qteArgb(highContrastUi)))"),"QTE cue fill follows high contrast");
  check(activity.contains("GlassTextStylePolicy.buttonFocusArgb(highContrastUi)"),"text-hide focus fill follows high contrast");
  check(activity.contains("GlassTextStylePolicy.buttonLockedArgb(highContrastUi)"),"locked action fill follows high contrast");
  check(activity.contains("PromptLabels.glyphSizeDp(uiScale)"),"QTE glyph cap size follows UI Scale");
  check(activity.contains("private void toggleHighContrastUi() { highContrastUi=!highContrastUi; saveDisplaySettings(); applyUiScale();"),"high contrast applies live on toggle");
  System.out.println("AccessibilityDepth4 checks="+checks+" PASS");
 }
}
