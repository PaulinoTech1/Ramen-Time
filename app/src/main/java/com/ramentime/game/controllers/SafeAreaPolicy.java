package com.ramentime.game.controllers;
/** Pure policy for keeping the game clear of the phone's camera cutout (Boss decision 2026-11-15: keep the 2243-wide surface, and the camera must never get in the way).
 *
 * <p>On the Pixel 10 Pro XL in landscape, the camera punch hole sits on one short edge, and the display reports a 161px cutout inset there. The game's root layout pads itself so the GL surface and the HUD both sit beside the camera, never under it: 2404 - 161 = 2243 wide (device read 2026-11-15: SurfaceView buffer 1080x2243 at displayFrame [0 161 1080 2404]).</p>
 *
 * <p>Before this policy, the padding came from the deprecated getSystemWindowInsets(), which happened to include the cutout while the system bars were hidden. This class makes the rule explicit: on each side, the padding is the larger of the system-bar inset and the cutout inset. It is the larger, not the sum, because a bar shown over the cutout side covers the same strip. Pinned by SafeAreaPolicyChecks; GameActivity feeds it WindowInsets.Type.systemBars() and WindowInsets.Type.displayCutout().</p>
 *
 * <p>The lobby (ControllerActivity) reuses the same rule on top of its own 20px base margin (withBase): without it the lobby drew under the status bar and the "Ramen Time" title at y=20px sat under the system icons (device finding 2026-11-24; 14-lobby.xml title bounds [20,20][1060,149]).</p> */
final class SafeAreaPolicy {
 private SafeAreaPolicy() {}
 /** Padding {left, top, right, bottom} from bar insets and cutout insets, each {left, top, right, bottom}. Missing or negative values count as zero. */
 static int[] padding(int[] bars,int[] cutout) {
  int[] out=new int[4];
  for(int i=0;i<4;i++) out[i]=Math.max(Math.max(0,side(bars,i)),Math.max(0,side(cutout,i)));
  return out;
 }
 /** Width left for the game after the padding, never negative. */
 static int contentWidth(int windowWidth,int[] padding) { return Math.max(0,windowWidth-padding[0]-padding[2]); }
 /** A view's own base margin plus the safe-area padding, per side: the
  * base is the layout's designed margin (the lobby's 20px) and the safe
  * area adds on top, so a device with no insets keeps exactly the base
  * and a device with a status bar clears it. Missing or negative values
  * count as zero on either side. */
 static int[] withBase(int[] padding,int base) {
  int[] out=new int[4];
  for(int i=0;i<4;i++) out[i]=Math.max(0,base)+Math.max(0,side(padding,i));
  return out;
 }
 /** Extra inset an edge-hugging bar end needs to clear a rounded screen corner, given the padding that side already has. */
 static int cornerInset(int cornerRadius,int sidePadding) { return Math.max(0,cornerRadius-Math.max(0,sidePadding)); }
 private static int side(int[] insets,int i) { return insets!=null && insets.length>i ? insets[i] : 0; }
}
