package com.ramentime.game.controllers;
/** Run directly on the host; verifies the Kuru Kuru logo pack step
 * without Android mocks. Pins the vertical flip (Bitmap top-row-first
 * to GL bottom-row-first), the ARGB to RGBA channel order, forced
 * opaque alpha, and the fail-closed null contract. The decode and the
 * native upload are device-verified only. */
public final class LogoTextureChecks {
 private static int checks;
 private static void check(boolean ok, String why) { ++checks; if (!ok) throw new AssertionError(why); }
 private static int u(byte b) { return b & 0xFF; }
 public static void main(String[] args) {
  check(LogoTexture.SIZE == 256, "logo uploads at 256x256");
  check(LogoTexture.ASSET_PATH.equals("logo/kuru-kuru-logo.jpg"), "logo asset path is logo/kuru-kuru-logo.jpg");
  // 2x2 quadrants, distinct colours: top-left red, top-right green,
  // bottom-left blue, bottom-right white. Bitmap order is top row first.
  int[] argb = {0xFFFF0000, 0xFF00FF00, 0xFF0000FF, 0xFFFFFFFF};
  byte[] rgba = LogoTexture.packRgba(argb, 2, 2);
  check(rgba != null && rgba.length == 16, "2x2 packs to 16 bytes");
  // GL row 0 (texture bottom) holds the image BOTTOM row: blue, white.
  check(u(rgba[0]) == 0 && u(rgba[1]) == 0 && u(rgba[2]) == 255 && u(rgba[3]) == 255, "GL row 0 col 0 is the image bottom-left blue, opaque");
  check(u(rgba[4]) == 255 && u(rgba[5]) == 255 && u(rgba[6]) == 255 && u(rgba[7]) == 255, "GL row 0 col 1 is the image bottom-right white, opaque");
  // GL row 1 (texture top) holds the image TOP row: red, green.
  check(u(rgba[8]) == 255 && u(rgba[9]) == 0 && u(rgba[10]) == 0 && u(rgba[11]) == 255, "GL row 1 col 0 is the image top-left red, opaque");
  check(u(rgba[12]) == 0 && u(rgba[13]) == 255 && u(rgba[14]) == 0 && u(rgba[15]) == 255, "GL row 1 col 1 is the image top-right green, opaque");
  // Asymmetric 4x2: R encodes the source row, G encodes the source
  // column, so any transposition or missed flip fails loudly.
  int[] grid = new int[8];
  for (int r = 0; r < 2; r++) for (int c = 0; c < 4; c++) grid[r * 4 + c] = 0xFF000000 | (r << 16) | (c << 8);
  byte[] packed = LogoTexture.packRgba(grid, 4, 2);
  check(packed != null && packed.length == 32, "4x2 packs to 32 bytes");
  for (int glRow = 0; glRow < 2; glRow++) for (int col = 0; col < 4; col++) {
   int at = (glRow * 4 + col) * 4;
   check(u(packed[at]) == 1 - glRow && u(packed[at + 1]) == col && u(packed[at + 2]) == 0 && u(packed[at + 3]) == 255,
    "4x2 cell glRow " + glRow + " col " + col + " carries source row " + (1 - glRow) + " col " + col);
  }
  // 1x1: a single pixel packs unchanged apart from forced alpha.
  byte[] one = LogoTexture.packRgba(new int[]{0x80123456}, 1, 1);
  check(one != null && one.length == 4 && u(one[0]) == 0x12 && u(one[1]) == 0x34 && u(one[2]) == 0x56 && u(one[3]) == 0xFF,
   "1x1 packs channels in order with alpha forced opaque (input alpha ignored)");
  // Fail-closed contract: malformed input returns null, never throws.
  check(LogoTexture.packRgba(null, 2, 2) == null, "null input packs to null");
  check(LogoTexture.packRgba(new int[3], 2, 2) == null, "short input packs to null");
  check(LogoTexture.packRgba(new int[5], 2, 2) == null, "long input packs to null");
  check(LogoTexture.packRgba(new int[0], 0, 0) == null, "zero-size packs to null");
  check(LogoTexture.packRgba(new int[4], -2, 2) == null, "negative width packs to null");
  check(LogoTexture.packRgba(new int[4], 2, 0) == null, "zero height packs to null");
  System.out.println("LogoTextureChecks: " + checks + " checks passed");
 }
}
