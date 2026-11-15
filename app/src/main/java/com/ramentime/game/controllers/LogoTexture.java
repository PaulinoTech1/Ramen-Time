package com.ramentime.game.controllers;
/** Kuru Kuru logo pixels: the pure pack step between a decoded Bitmap and
 * the native uploadLogoTexture call. Android-free, so the host JVM checks
 * (LogoTextureChecks) cover it; the Bitmap decode itself lives in
 * GameActivity.uploadLogo and is device-verified only.
 *
 * Orientation is probe-verified, not assumed (kk-probe-log.txt): the
 * plaque's boxMesh +z face UVs are unmirrored (u tracks +x, v tracks
 * +y), Bitmap row 0 is the TOP of the image, and GL row 0 is the BOTTOM
 * of the texture, so packRgba flips rows vertically. With the flip the
 * plaque renders the logo pixel-exact; without it, upside-down. */
final class LogoTexture {
 static final int SIZE = 256;
 static final String ASSET_PATH = "logo/kuru-kuru-logo.jpg";
 private LogoTexture() {}
 /** Packs ARGB ints (Bitmap.getPixels order: row 0 is the image top)
  * into opaque RGBA bytes in GL order (row 0 is the texture bottom).
  * Alpha is forced opaque: the color pass has no blending and the
  * upload must be opaque. Returns null on any malformed input; the
  * caller skips the upload and the sign stays flat red. */
 static byte[] packRgba(int[] argb, int w, int h) {
  if (argb == null || w <= 0 || h <= 0 || argb.length != w * h) return null;
  byte[] rgba = new byte[4 * w * h];
  for (int glRow = 0; glRow < h; glRow++) {
   int srcRow = h - 1 - glRow; // vertical flip: GL bottom row = image bottom row
   for (int col = 0; col < w; col++) {
    int pixel = argb[srcRow * w + col];
    int at = (glRow * w + col) * 4;
    rgba[at] = (byte) ((pixel >> 16) & 0xFF);
    rgba[at + 1] = (byte) ((pixel >> 8) & 0xFF);
    rgba[at + 2] = (byte) (pixel & 0xFF);
    rgba[at + 3] = (byte) 0xFF;
   }
  }
  return rgba;
 }
}
