package com.ramentime.game.controllers;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
/** Accessibility depth pass 3 (2026-12-09): every accessibility setting
 * applied end to end, labels matching applied state.
 * - UI Scale reaches every GameHudView text surface, not only title/body.
 * - High contrast reaches the HUD panel, rows, selection, and buttons,
 *   not only the dialogue background.
 * - Voice rows state unavailable / single-voice honestly instead of a
 *   silent no-op press.
 * - Longer prompts is wired from its persisted preference through JNI
 *   into the session and the moves-tutorial QTE. */
public final class AccessibilityDepth3Checks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 private static Path repoRoot() {
  Path p=Paths.get(System.getProperty("user.dir")).toAbsolutePath();
  while(p!=null && !Files.exists(p.resolve("app/src/main/java/com/ramentime/game/controllers/GameHudView.java"))) p=p.getParent();
  if(p==null) throw new AssertionError("repo root not found");
  return p;
 }
 private static String read(Path root,String relative) throws Exception {
  return new String(Files.readAllBytes(root.resolve(relative)),StandardCharsets.UTF_8);
 }
 public static void main(String[] args) throws Exception {
  // UI Scale arithmetic: one derivation for every HUD text size.
  check(Math.abs(HudText.scaledSp(12f,1f)-12f)<0.001f,"Normal scale is identity");
  check(Math.abs(HudText.scaledSp(12f,20f/16f)-15f)<0.001f,"Large scale grows bar text");
  check(Math.abs(HudText.scaledSp(12f,14f/16f)-10.5f)<0.001f,"Small scale shrinks bar text");
  check(HudText.scaledSp(12f,0f)==12f && HudText.scaledSp(12f,Float.NaN)==12f,"a broken scale falls back to Normal, never invisible text");
  // High contrast fills: opaque, and every HUD text colour clears 7:1
  // on them over both scene extremes (stronger than the glass 4.5:1).
  check(((GlassTextStylePolicy.panelArgb(true)>>>24)&0xff)==255,"high-contrast panel is opaque");
  check(GlassTextStylePolicy.panelArgb(false)==GlassTextStylePolicy.PANEL_ARGB,"glass panel unchanged when high contrast is off");
  check(GlassTextStylePolicy.worstPanelContrast(GlassTextStylePolicy.CREAM_ARGB,true)>=7.0,"cream clears 7:1 on the high-contrast panel");
  check(GlassTextStylePolicy.worstPanelContrast(GlassTextStylePolicy.GOLD_ARGB,true)>=7.0,"gold clears 7:1 on the high-contrast panel");
  check(GlassTextStylePolicy.worstPanelContrast(GlassTextStylePolicy.MUTED_ARGB,true)>=7.0,"muted clears 7:1 on the high-contrast panel");
  check(GlassTextStylePolicy.worstRowContrast(GlassTextStylePolicy.CREAM_ARGB,true)>=7.0,"party text clears 7:1 on the high-contrast row");
  check(GlassTextStylePolicy.worstRowContrast(GlassTextStylePolicy.DOWN_ARGB,true)>=7.0,"downed text clears 7:1 on the high-contrast row");
  check(GlassTextStylePolicy.selectionContrast(GlassTextStylePolicy.SELECTION_TEXT_ARGB,0xffffff,true)>=7.0,"selection text clears 7:1 on the high-contrast selection");
  check(GlassTextStylePolicy.worstFillContrast(GlassTextStylePolicy.CREAM_ARGB,GlassTextStylePolicy.buttonArgb(true))>=7.0,"button text clears 7:1 on the high-contrast button");
  check(GlassTextStylePolicy.worstPanelContrast(GlassTextStylePolicy.CREAM_ARGB,true)>GlassTextStylePolicy.worstPanelContrast(GlassTextStylePolicy.CREAM_ARGB,false),"high contrast is strictly stronger than glass");
  // Voice row honesty.
  check(VoicePolicy.readingVoiceLabel(true,true,false).equals("ON"),"ready voice reads ON");
  check(VoicePolicy.readingVoiceLabel(false,true,false).equals("OFF"),"disabled voice reads OFF");
  check(VoicePolicy.readingVoiceLabel(true,false,true).equals("ON (unavailable)"),"failed engine is named, not a silent ON");
  check(VoicePolicy.readingVoiceLabel(true,false,false).equals("ON (starting)"),"initialising engine is named");
  check(VoicePolicy.voiceStyleLabel("Natural 1 (US)",3,false).equals("Natural 1 (US)"),"several voices name the active one");
  check(VoicePolicy.voiceStyleLabel("Default",1,false).equals("Default (only voice)"),"a single voice says cycling changes nothing");
  check(VoicePolicy.voiceStyleLabel("Default",0,true).equals("Unavailable"),"no engine reads Unavailable");
  check(!VoicePolicy.voiceStyleActs(1,true) && !VoicePolicy.voiceStyleActs(0,true) && !VoicePolicy.voiceStyleActs(3,false) && VoicePolicy.voiceStyleActs(3,true),"the style press acts only with a ready engine and a choice");
  // Applied wiring, house source-check style.
  Path root=repoRoot();
  String hud=read(root,"app/src/main/java/com/ramentime/game/controllers/GameHudView.java");
  check(hud.contains("HudText.scaledSp"),"the HUD scales its bar and label text through the one derivation");
  check(!hud.contains("else player.setTextSize(12);"),"party rows without stats scale with UI Scale");
  check(hud.contains("setHighContrast"),"the HUD accepts the high-contrast setting");
  check(hud.contains("GlassTextStylePolicy.panelArgb(highContrast)"),"the HUD panel fill follows high contrast");
  String activity=read(root,"app/src/main/java/com/ramentime/game/controllers/GameActivity.java");
  check(activity.contains("hud.setHighContrast(highContrastUi)"),"the activity applies high contrast to the HUD");
  check(activity.contains("Longer prompts: "),"the Longer prompts row is reachable in Settings");
  check(activity.contains("setAccessibilityOptions(controllers.reducedMotion,autoCrossStreets,holdToMash,controllers.longerPrompts)"),"longer prompts crosses JNI with the other accessibility options");
  String nativeCpp=read(root,"app/src/main/cpp/native.cpp");
  check(nativeCpp.contains("session.longerPrompts=longerPrompts"),"native stores longer prompts on the session");
  String session=read(root,"gameplay/session.h");
  check(session.contains("tutorial.qte.windowBonus=longerPrompts?30:0"),"the moves-tutorial QTE gets the longer window");
  check(session.contains("tutorial.qte.holdToMashEnabled=holdToMash"),"the moves-tutorial QTE gets hold-to-mash");
  System.out.println("AccessibilityDepth3 checks="+checks+" PASS");
 }
}
