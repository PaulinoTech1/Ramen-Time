package com.ramentime.game.controllers;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
/** Accessibility depth pass 6: the calibration screen was the one
 * player-facing surface the display settings never reached. It is
 * opened from the lobby, but read neither UI Scale nor high contrast
 * from the display prefs, so a Large/high-contrast player got fixed
 * 28/16/20sp glass fills there. Its button focus also read by fill
 * colour alone (amber vs slate, no marker), unlike the lobby buttons
 * whose focus carries the focusedLabel marker text. */
public final class AccessibilityDepth6Checks {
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
  // The fills the calibration buttons now share with the lobby:
  // authored glass unchanged when off, opaque and 7:1 when on.
  check(GlassTextStylePolicy.lobbyButtonArgb(false,false)==0xff33485f,"glass calibration button unchanged when off");
  check(GlassTextStylePolicy.lobbyFocusArgb(false)==0xffb5892e,"glass calibration focus unchanged when off");
  check(((GlassTextStylePolicy.lobbyButtonArgb(true,false)>>>24)&0xff)==255,"high-contrast calibration button is opaque");
  check(GlassTextStylePolicy.worstFillContrast(GlassTextStylePolicy.CREAM_ARGB,GlassTextStylePolicy.lobbyButtonArgb(true,false))>=7.0,"calibration button text clears 7:1 high contrast");
  check(GlassTextStylePolicy.worstFillContrast(GlassTextStylePolicy.CREAM_ARGB,GlassTextStylePolicy.lobbyFocusArgb(true))>=7.0,"calibration focus text clears 7:1 high contrast");
  // UI Scale ratios the calibration text now follows.
  check(PromptLabels.uiScaleFactor(2)==20f/16f,"Large scales calibration text up");
  check(PromptLabels.uiScaleFactor(0)==14f/16f,"Small scales calibration text down");
  check(PromptLabels.uiScaleFactor(99)==1f,"corrupt UI Scale reads Normal");
  Path root=repoRoot();
  String calibration=read(root,"app/src/main/java/com/ramentime/game/controllers/CalibrationActivity.java");
  check(calibration.contains("getSharedPreferences(\"display\",MODE_PRIVATE)"),"calibration reads the display prefs");
  check(calibration.contains("calibrationSp(28)"),"calibration title follows UI Scale");
  check(calibration.contains("calibrationSp(16)"),"calibration body text follows UI Scale");
  check(calibration.contains("calibrationSp(20)"),"calibration buttons follow UI Scale");
  check(calibration.contains("GlassTextStylePolicy.lobbyButtonArgb(calibrationHighContrast"),"calibration button fills follow high contrast");
  check(calibration.contains("GlassTextStylePolicy.lobbyFocusArgb(calibrationHighContrast)"),"calibration focus fill follows high contrast");
  check(calibration.contains("MenuControls.focusedLabel(b.getText().toString(),has)"),"calibration focus reads by marker text, never fill alone");
  check(!calibration.contains("setTextSize(28)") && !calibration.contains("setTextSize(16)") && !calibration.contains("setTextSize(20)"),"no fixed calibration text size remains");
  System.out.println("AccessibilityDepth6 checks="+checks+" PASS");
 }
}
