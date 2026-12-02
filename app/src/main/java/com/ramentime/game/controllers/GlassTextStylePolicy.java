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
 /** Main HUD panel and pause footer fill: 78% smoky dark. */
 static final int PANEL_ARGB=0xC7191B22;
 /** Panel edge stroke: 55% warm light, the glass rim. */
 static final int PANEL_STROKE_ARGB=0x8CD8D0C0;
 /** Party row fill inside the panel: 70% slate. */
 static final int ROW_ARGB=0xB32C303A;
 /** Menu selection fill inside the panel: 80% blue slate. */
 static final int SELECTION_ARGB=0xCC33485F;
 /** Touch button fill: 78% slate. */
 static final int BUTTON_ARGB=0xC730343E;
 /** Focused touch button fill (hide-text focus): 90% amber brown. */
 static final int BUTTON_FOCUS_ARGB=0xE66B5A1E;
 /** Locked touch button fill: 78% darker slate. */
 static final int BUTTON_LOCKED_ARGB=0xC723262E;
 /** QTE cue fill: 90% amber, still translucent, still an attention cue. */
 static final int QTE_ARGB=0xE6FFD25F;
 /** Boss bar track: 70% plum slate; the progress fill itself stays solid. */
 static final int BAR_TRACK_ARGB=0xB347404A;
 static final int CREAM_ARGB=0xFFFFF5DF;
 static final int GOLD_ARGB=0xFFFFD27D;
 static final int MUTED_ARGB=0xFFD8D0C0;
 static final int DAMAGE_ARGB=0xFFFFAA99;
 static final int DOWN_ARGB=0xFFFF9B88;
 static final int SELECTION_TEXT_ARGB=0xFF9EF5CE;
 static final int LOCKED_TEXT_ARGB=0xFFD4D4D4;
 static final int QTE_TEXT_ARGB=0xFF11151B;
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
 static double panelContrast(int textArgb,int sceneRgb) {
  return contrast(textArgb&0xffffff,compositeOver(PANEL_ARGB,sceneRgb));
 }
 /** Contrast of opaque text on a party row: row fill over panel fill over the scene. */
 static double rowContrast(int textArgb,int sceneRgb) {
  return contrast(textArgb&0xffffff,compositeOver(ROW_ARGB,compositeOver(PANEL_ARGB,sceneRgb)));
 }
 /** Contrast of opaque text on the selection fill inside the panel. */
 static double selectionContrast(int textArgb,int sceneRgb) {
  return contrast(textArgb&0xffffff,compositeOver(SELECTION_ARGB,compositeOver(PANEL_ARGB,sceneRgb)));
 }
 /** Contrast of opaque text on a translucent fill over a scene colour. */
 static double fillContrast(int textArgb,int fillArgb,int sceneRgb) {
  return contrast(textArgb&0xffffff,compositeOver(fillArgb,sceneRgb));
 }
 /** Worst contrast over the two scene extremes, black and white. */
 static double worstPanelContrast(int textArgb) {
  return Math.min(panelContrast(textArgb,0x000000),panelContrast(textArgb,0xffffff));
 }
 static double worstRowContrast(int textArgb) {
  return Math.min(rowContrast(textArgb,0x000000),rowContrast(textArgb,0xffffff));
 }
 static double worstFillContrast(int textArgb,int fillArgb) {
  return Math.min(fillContrast(textArgb,fillArgb,0x000000),fillContrast(textArgb,fillArgb,0xffffff));
 }
}
