package com.ramentime.game.controllers;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
/** Accessibility depth pass 5: three surfaces the settings never
 * reached. (1) The lobby (ControllerActivity) read neither UI Scale
 * nor high contrast from the display prefs, so a Large/high-contrast
 * player set both in pause and got fixed 16/20sp glass on the first
 * screen they see. (2) applyUiScale restyled the QTE cue fill but
 * not its text size, box, or glyph, so changing UI Scale in pause
 * mid-QTE left the timed cue at the old size until the next cue.
 * (3) Longer prompts extended only the arrival repeat banner and
 * the QTE window; every reading-budget banner ignored it (C++ side
 * pinned in text_presentation_tests). */
public final class AccessibilityDepth5Checks {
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
  // Lobby high-contrast fills: opaque, cream text clears 7:1.
  check(((GlassTextStylePolicy.lobbyButtonArgb(true,false)>>>24)&0xff)==255,"high-contrast lobby button is opaque");
  check(GlassTextStylePolicy.lobbyButtonArgb(false,false)==0xff33485f,"glass lobby button unchanged when off");
  check(GlassTextStylePolicy.lobbyButtonArgb(false,true)==0xff2e6b50,"glass lobby Continue unchanged when off");
  check(GlassTextStylePolicy.worstFillContrast(GlassTextStylePolicy.CREAM_ARGB,GlassTextStylePolicy.lobbyButtonArgb(true,false))>=7.0,"lobby button text clears 7:1 high contrast");
  check(GlassTextStylePolicy.worstFillContrast(GlassTextStylePolicy.CREAM_ARGB,GlassTextStylePolicy.lobbyButtonArgb(true,true))>=7.0,"lobby Continue text clears 7:1 high contrast");
  check(GlassTextStylePolicy.worstFillContrast(GlassTextStylePolicy.CREAM_ARGB,GlassTextStylePolicy.lobbyFocusArgb(true))>=7.0,"lobby focus text clears 7:1 high contrast");
  check(GlassTextStylePolicy.lobbyFocusArgb(false)==0xffb5892e,"glass lobby focus unchanged when off");
  Path root=repoRoot();
  String lobby=read(root,"app/src/main/java/com/ramentime/game/controllers/ControllerActivity.java");
  check(lobby.contains("getSharedPreferences(\"display\",MODE_PRIVATE)"),"lobby reads the display prefs");
  check(lobby.contains("lobbySp(16)"),"lobby body text follows UI Scale");
  check(lobby.contains("lobbySp(20)"),"lobby buttons follow UI Scale");
  check(lobby.contains("GlassTextStylePolicy.lobbyButtonArgb(lobbyHighContrast"),"lobby button fills follow high contrast");
  check(lobby.contains("GlassTextStylePolicy.lobbyFocusArgb(lobbyHighContrast)"),"lobby focus fill follows high contrast");
  String activity=read(root,"app/src/main/java/com/ramentime/game/controllers/GameActivity.java");
  check(activity.contains("qtePrompt.setTextSize(PromptLabels.cueTextSizeSp(lastCueStatus,uiScale))"),"applyUiScale resizes the live QTE cue text");
  check(activity.contains("setQteGlyph(lastQteGlyph)"),"applyUiScale rebuilds the live QTE glyph at the new scale");
  String session=read(root,"gameplay/session.h");
  check(!session.contains("bannerDwellTicks(ambientText,240)"),"no reading-budget banner ignores longer prompts");
  check(session.contains("bannerDwellTicks(ambientText,240,longerPrompts)"),"reading-budget banners honor longer prompts");
  System.out.println("AccessibilityDepth5 checks="+checks+" PASS");
 }
}
