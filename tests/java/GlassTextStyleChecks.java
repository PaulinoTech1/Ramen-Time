package com.ramentime.game.controllers;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
/** Glass text style checks (Boss playtest 2026-12-01): the panel fills are translucent, the
 * text stays readable against worst-case scenes, and the Android surfaces actually apply the
 * policy constants. Contrast bounds are the conservative black/white scene extremes; sampled
 * 0606 captures reach luminance 1.000 with p99 at 0.383-0.625, so white is the binding bound
 * for light text and black for the dark QTE text. */
public final class GlassTextStyleChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 private static int alpha(int argb) { return (argb>>>24)&0xff; }
 private static Path repoRoot() {
  Path p=Paths.get(System.getProperty("user.dir")).toAbsolutePath();
  while(p!=null && !Files.exists(p.resolve("app/src/main/java/com/ramentime/game/controllers/GameHudView.java"))) p=p.getParent();
  if(p==null) throw new AssertionError("repo root not found from "+System.getProperty("user.dir"));
  return p;
 }
 private static String read(Path root,String relative) throws Exception {
  return new String(Files.readAllBytes(root.resolve(relative)),StandardCharsets.UTF_8);
 }
 public static void main(String[] args) throws Exception {
  // Translucent, not opaque and not invisible: every glass fill sits between the two.
  check(alpha(GlassTextStylePolicy.PANEL_ARGB)<255 && alpha(GlassTextStylePolicy.PANEL_ARGB)>=180,"the panel fill is translucent glass, not opaque");
  check(alpha(GlassTextStylePolicy.BUTTON_ARGB)<255 && alpha(GlassTextStylePolicy.BUTTON_ARGB)>=180,"the button fill is translucent glass");
  check(alpha(GlassTextStylePolicy.QTE_ARGB)<255 && alpha(GlassTextStylePolicy.QTE_ARGB)>=200,"the QTE fill stays near-solid amber glass");
  check(alpha(GlassTextStylePolicy.ROW_ARGB)<255 && alpha(GlassTextStylePolicy.SELECTION_ARGB)<255,"row and selection fills are translucent");
  check(GlassTextStylePolicy.PANEL_CORNER_DP>=12 && GlassTextStylePolicy.PANEL_STROKE_DP>=1,"the panel keeps soft corners and an edge stroke");
  // Readability: every HUD text colour clears 4.5:1 on the panel over the worst scene.
  check(GlassTextStylePolicy.worstPanelContrast(GlassTextStylePolicy.CREAM_ARGB)>=4.5,"cream body text reads on the glass panel");
  check(GlassTextStylePolicy.worstPanelContrast(GlassTextStylePolicy.GOLD_ARGB)>=4.5,"gold title text reads on the glass panel");
  check(GlassTextStylePolicy.worstPanelContrast(GlassTextStylePolicy.MUTED_ARGB)>=4.5,"muted boss-status text reads on the glass panel");
  check(GlassTextStylePolicy.worstPanelContrast(GlassTextStylePolicy.DAMAGE_ARGB)>=4.5,"damage label text reads on the glass panel");
  check(GlassTextStylePolicy.worstRowContrast(GlassTextStylePolicy.CREAM_ARGB)>=4.5,"party row text reads on its glass row");
  check(GlassTextStylePolicy.worstRowContrast(GlassTextStylePolicy.DOWN_ARGB)>=4.5,"downed party text reads on its glass row");
  check(GlassTextStylePolicy.selectionContrast(GlassTextStylePolicy.SELECTION_TEXT_ARGB,0xffffff)>=4.5,"selection text reads on the glass selection fill over a white scene");
  check(GlassTextStylePolicy.worstFillContrast(GlassTextStylePolicy.CREAM_ARGB,GlassTextStylePolicy.BUTTON_ARGB)>=4.5,"button text reads on the glass button fill");
  check(GlassTextStylePolicy.worstFillContrast(GlassTextStylePolicy.CREAM_ARGB,GlassTextStylePolicy.BUTTON_FOCUS_ARGB)>=4.5,"focused button text reads on the focus fill");
  check(GlassTextStylePolicy.worstFillContrast(GlassTextStylePolicy.LOCKED_TEXT_ARGB,GlassTextStylePolicy.BUTTON_LOCKED_ARGB)>=4.5,"locked button text reads on the locked fill");
  check(GlassTextStylePolicy.worstFillContrast(GlassTextStylePolicy.QTE_TEXT_ARGB,GlassTextStylePolicy.QTE_ARGB)>=4.5,"QTE text reads on the amber glass cue");
  // Composite sanity: a translucent fill over white lands between the fill and white.
  int overWhite=GlassTextStylePolicy.compositeOver(GlassTextStylePolicy.PANEL_ARGB,0xffffff);
  check(GlassTextStylePolicy.luminance(overWhite)>GlassTextStylePolicy.luminance(0x191b22) && GlassTextStylePolicy.luminance(overWhite)<1.0,"the panel over a white scene is a translucent composite");
  check(GlassTextStylePolicy.compositeOver(0xff191b22,0xffffff)==0x191b22,"an opaque fill composites to itself");
  // Applied: the Android surfaces reference the policy, not local literals.
  Path root=repoRoot();
  String hud=read(root,"app/src/main/java/com/ramentime/game/controllers/GameHudView.java");
  check(hud.contains("GlassTextStylePolicy.PANEL_ARGB") && hud.contains("GlassTextStylePolicy.PANEL_STROKE_ARGB"),"the HUD panel applies the glass fill and stroke");
  check(hud.contains("GlassTextStylePolicy.ROW_ARGB") && hud.contains("GlassTextStylePolicy.selectionArgb(highContrast)"),"party rows and the selection apply the glass fills");
  check(hud.contains("GlassTextStylePolicy.BAR_TRACK_ARGB"),"the boss bar track applies the glass fill");
  check(hud.contains("GlassTextStylePolicy.GOLD_ARGB") && hud.contains("GlassTextStylePolicy.MUTED_ARGB") && hud.contains("GlassTextStylePolicy.DAMAGE_ARGB"),"the HUD text colours come from the glass policy");
  check(hud.contains("GlassTextStylePolicy.DOWN_ARGB") && hud.contains("GlassTextStylePolicy.SELECTION_TEXT_ARGB"),"downed and selection text colours come from the glass policy");
  String activity=read(root,"app/src/main/java/com/ramentime/game/controllers/GameActivity.java");
  check(activity.contains("GlassTextStylePolicy.panelArgb(highContrastUi)"),"the pause footer applies the panel fill for the high-contrast setting (glass when off)");
  check(activity.contains("GlassTextStylePolicy.buttonArgb(highContrastUi)") && activity.contains("GlassTextStylePolicy.buttonLockedArgb(highContrastUi)"),"the touch buttons apply the button fills for the high-contrast setting (glass when off)");
  check(activity.contains("GlassTextStylePolicy.qteArgb(highContrastUi)") && activity.contains("GlassTextStylePolicy.QTE_TEXT_ARGB"),"the QTE cue applies the amber fill for the high-contrast setting and its text");
  check(activity.contains("GlassTextStylePolicy.buttonFocusArgb(highContrastUi)"),"the hide-text focus applies the focus fill for the high-contrast setting (glass when off)");
  System.out.println("GlassTextStyle checks="+checks+" PASS");
 }
}
