package com.ramentime.game.controllers;
/** Glass text presentation policy (Boss playtest 2026-12-01: on-screen text should have a
 * Google Glass effect so it is less distracting). Presentation only: translucent smoky panels,
 * soft corners, a light edge stroke, and view elevation shadow. No blur pass: the panels keep
 * their existing single background drawable and bounds, so the game renderer gains no draw
 * calls and no new overdraw area; only the fill alpha, stroke, corner radius, and shadow change.
 *
 * <p>Readability is pinned by contrast, not assumed. The panel alpha is the lowest value that
 * keeps every HUD text colour at or above 4.5:1 against a worst-case white scene behind the
 * panel (sampled 0606 captures reach luminance 1.000; their p99 scene luminance is 0.383-0.625,
 * so white is the conservative bound). Text colours are opaque; panel, row, selection, and
 * button fills are translucent and composite over the scene. Android-free: ARGB ints are opaque
 * values here, the Android views apply them.</p> */
final class GlassTextStylePolicy {
 private GlassTextStylePolicy() {}
 /** Main HUD panel and pause footer fill: 78% charred cedar lacquer. */
 static final int PANEL_ARGB=0xC71D140E;
 /** Panel edge stroke: 60% toasted sesame gold, the lacquer rim. */
 static final int PANEL_STROKE_ARGB=0x99E8C882;
 /** Party row fill inside the panel: 70% dark roasted wood. */
 static final int ROW_ARGB=0xB32E2017;
 /** Menu selection fill inside the panel: 80% rich shoyu amber. */
 static final int SELECTION_ARGB=0xCC6B341C;
 /** Touch button fill: 78% warm lacquer wood. */
 static final int BUTTON_ARGB=0xC7332319;
 /** Focused touch button fill (hide-text focus): 90% broth gold-amber. */
 static final int BUTTON_FOCUS_ARGB=0xE6785216;
 /** Locked touch button fill: 78% darker charred wood. */
 static final int BUTTON_LOCKED_ARGB=0xC7241B15;
 /** QTE cue fill: 90% amber, still translucent, still an attention cue. */
 static final int QTE_ARGB=0xE6FFD25F;
 /** Boss bar track: 70% dark red-bean lacquer; the progress fill itself stays solid. */
 static final int BAR_TRACK_ARGB=0xB34A2D24;
 static final int CREAM_ARGB=0xFFFFF5DF;
 static final int GOLD_ARGB=0xFFFFD27D;
 static final int MUTED_ARGB=0xFFD8D0C0;
 static final int DAMAGE_ARGB=0xFFFFAA99;
 static final int DOWN_ARGB=0xFFFF9B88;
 static final int SELECTION_TEXT_ARGB=0xFF9EF5CE;
 static final int LOCKED_TEXT_ARGB=0xFFD4D4D4;
 static final int QTE_TEXT_ARGB=0xFF11151B;
 /** High-contrast fills (accessibility depth 3): opaque near-black
  * variants of the glass fills. The setting previously reached only
  * the dialogue background; the HUD panel, party rows, selection, and
  * buttons stayed translucent glass. Every HUD text colour clears
  * 7:1 on these over both scene extremes. */
 static final int PANEL_HIGH_CONTRAST_ARGB=0xFF0B0D12;
 static final int ROW_HIGH_CONTRAST_ARGB=0xFF161A22;
 static final int SELECTION_HIGH_CONTRAST_ARGB=0xFF1D2A3A;
 static final int BUTTON_HIGH_CONTRAST_ARGB=0xFF14181F;
 /** High-contrast QTE cue (accessibility depth 4): the amber cue opaque,
  * so the timed prompt keeps its attention colour without the scene
  * bleeding through it. Dark cue text clears 7:1 on it. */
 static final int QTE_HIGH_CONTRAST_ARGB=0xFFFFD25F;
 /** High-contrast focus/locked button fills (accessibility depth 4):
  * opaque variants; focus and locked also read by marker text and the
  * Locked summary, never by fill alone. */
 static final int BUTTON_FOCUS_HIGH_CONTRAST_ARGB=0xFF4A3D12;
 static final int BUTTON_LOCKED_HIGH_CONTRAST_ARGB=0xFF101216;
 static int panelArgb(boolean highContrast) { return highContrast?PANEL_HIGH_CONTRAST_ARGB:PANEL_ARGB; }
 static int rowArgb(boolean highContrast) { return highContrast?ROW_HIGH_CONTRAST_ARGB:ROW_ARGB; }
 static int selectionArgb(boolean highContrast) { return highContrast?SELECTION_HIGH_CONTRAST_ARGB:SELECTION_ARGB; }
 static int buttonArgb(boolean highContrast) { return highContrast?BUTTON_HIGH_CONTRAST_ARGB:BUTTON_ARGB; }
 static int qteArgb(boolean highContrast) { return highContrast?QTE_HIGH_CONTRAST_ARGB:QTE_ARGB; }
 static int buttonFocusArgb(boolean highContrast) { return highContrast?BUTTON_FOCUS_HIGH_CONTRAST_ARGB:BUTTON_FOCUS_ARGB; }
 static int buttonLockedArgb(boolean highContrast) { return highContrast?BUTTON_LOCKED_HIGH_CONTRAST_ARGB:BUTTON_LOCKED_ARGB; }
 /** Lobby button fills (accessibility depth 5): the lobby read neither
  * UI Scale nor high contrast, so its buttons stayed fixed glass.
  * Glass values are the lobby's authored fills, unchanged when off;
  * high-contrast variants are opaque and cream text clears 7:1.
  * Focus also reads by the marker text, never by fill alone. */
 static final int LOBBY_BUTTON_ARGB=0xff33485f;
 static final int LOBBY_CONTINUE_ARGB=0xff2e6b50;
 static final int LOBBY_FOCUS_ARGB=0xffb5892e;
 static final int LOBBY_BUTTON_HIGH_CONTRAST_ARGB=0xFF1D2A3A;
 static final int LOBBY_CONTINUE_HIGH_CONTRAST_ARGB=0xFF123524;
 static final int LOBBY_FOCUS_HIGH_CONTRAST_ARGB=0xFF4A3D12;
 static int lobbyButtonArgb(boolean highContrast,boolean primary) {
  return highContrast?(primary?LOBBY_CONTINUE_HIGH_CONTRAST_ARGB:LOBBY_BUTTON_HIGH_CONTRAST_ARGB)
                     :(primary?LOBBY_CONTINUE_ARGB:LOBBY_BUTTON_ARGB);
 }
 static int lobbyFocusArgb(boolean highContrast) { return highContrast?LOBBY_FOCUS_HIGH_CONTRAST_ARGB:LOBBY_FOCUS_ARGB; }
 static final int PANEL_CORNER_DP=16;
 static final int PANEL_STROKE_DP=1;
 static final int PANEL_ELEVATION_DP=4;
 static final int BUTTON_ELEVATION_DP=2;
 static final int QTE_ELEVATION_DP=6;
 /** Composite an ARGB fill over an opaque RGB scene colour, returning opaque RGB. */
 static int compositeOver(int argb,int sceneRgb) {
  double a=((argb>>>24)&0xff)/255.0;
  int r=(int)Math.round(a*((argb>>>16)&0xff)+(1-a)*((sceneRgb>>>16)&0xff));
  int g=(int)Math.round(a*((argb>>>8)&0xff)+(1-a)*((sceneRgb>>>8)&0xff));
  int b=(int)Math.round(a*(argb&0xff)+(1-a)*(sceneRgb&0xff));
  return (r<<16)|(g<<8)|b;
 }
 /** WCAG relative luminance of an opaque RGB colour. */
 static double luminance(int rgb) {
  return 0.2126*channel((rgb>>>16)&0xff)+0.7152*channel((rgb>>>8)&0xff)+0.0722*channel(rgb&0xff);
 }
 private static double channel(int value) {
  double c=value/255.0;
  return c<=0.04045?c/12.92:Math.pow((c+0.055)/1.055,2.4);
 }
 /** WCAG contrast ratio between opaque text and an opaque background. */
 static double contrast(int textRgb,int backgroundRgb) {
  double a=luminance(textRgb),b=luminance(backgroundRgb);
  return (Math.max(a,b)+0.05)/(Math.min(a,b)+0.05);
 }
 /** Contrast of opaque text on the glass panel over a scene colour. */
 static double panelContrast(int textArgb,int sceneRgb) { return panelContrast(textArgb,sceneRgb,false); }
 static double panelContrast(int textArgb,int sceneRgb,boolean highContrast) {
  return contrast(textArgb&0xffffff,compositeOver(panelArgb(highContrast),sceneRgb));
 }
 /** Contrast of opaque text on a party row: row fill over panel fill over the scene. */
 static double rowContrast(int textArgb,int sceneRgb) { return rowContrast(textArgb,sceneRgb,false); }
 static double rowContrast(int textArgb,int sceneRgb,boolean highContrast) {
  return contrast(textArgb&0xffffff,compositeOver(rowArgb(highContrast),compositeOver(panelArgb(highContrast),sceneRgb)));
 }
 /** Contrast of opaque text on the selection fill inside the panel. */
 static double selectionContrast(int textArgb,int sceneRgb) { return selectionContrast(textArgb,sceneRgb,false); }
 static double selectionContrast(int textArgb,int sceneRgb,boolean highContrast) {
  return contrast(textArgb&0xffffff,compositeOver(selectionArgb(highContrast),compositeOver(panelArgb(highContrast),sceneRgb)));
 }
 /** Contrast of opaque text on a translucent fill over a scene colour. */
 static double fillContrast(int textArgb,int fillArgb,int sceneRgb) {
  return contrast(textArgb&0xffffff,compositeOver(fillArgb,sceneRgb));
 }
 /** Worst contrast over the two scene extremes, black and white. */
 static double worstPanelContrast(int textArgb) { return worstPanelContrast(textArgb,false); }
 static double worstPanelContrast(int textArgb,boolean highContrast) {
  return Math.min(panelContrast(textArgb,0x000000,highContrast),panelContrast(textArgb,0xffffff,highContrast));
 }
 static double worstRowContrast(int textArgb) { return worstRowContrast(textArgb,false); }
 static double worstRowContrast(int textArgb,boolean highContrast) {
  return Math.min(rowContrast(textArgb,0x000000,highContrast),rowContrast(textArgb,0xffffff,highContrast));
 }
 static double worstFillContrast(int textArgb,int fillArgb) {
  return Math.min(fillContrast(textArgb,fillArgb,0x000000),fillContrast(textArgb,fillArgb,0xffffff));
 }
}
