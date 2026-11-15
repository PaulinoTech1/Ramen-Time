package com.ramentime.game.controllers.wireless;

import android.graphics.Bitmap;
import io.nayuki.qrcodegen.QrCode;

/** QR codes for party join URLs (Nayuki qrcodegen 1.8.0, approved).
 * The encode step is pure and JVM-tested; only the Bitmap render
 * touches Android, following the LogoTexture pattern.
 *
 * <p>QR content is the join URL: {@code http://<host>:<port>/?token=<partyToken>}.
 * The token rides in the URL query because the page must present it in
 * its hello message; LAN HTTP is not confidential, and the token alone
 * never grants a slot (host approval is the control). */
public final class PartyQrCode {
 private PartyQrCode() {}

 /** Encode text into a module grid (true = dark). Uses MEDIUM error
  * correction (15% tolerance), a balance of density and scannability
  * for a phone camera pointed at another phone. */
 public static boolean[][] encodeModules(String text) {
  QrCode qr = QrCode.encodeText(text, QrCode.Ecc.MEDIUM);
  boolean[][] modules = new boolean[qr.size][qr.size];
  for (int y = 0; y < qr.size; y++) {
   for (int x = 0; x < qr.size; x++) {
    modules[y][x] = qr.getModule(x, y);
   }
  }
  return modules;
 }

 /** Build the join URL the QR code carries. */
 public static String joinUrl(String host, int port, String partyToken) {
  return "http://" + host + ":" + port + "/?token=" + partyToken;
 }

 /** Render a module grid to a Bitmap. Each module becomes a
  * {@code scale} x {@code scale} block, surrounded by a quiet-zone
  * border of {@code border} modules. Dark modules are opaque black,
  * light modules opaque white: maximum contrast for camera scanning,
  * no color dependence. */
 public static Bitmap toBitmap(boolean[][] modules, int scale, int border) {
  if (modules == null || modules.length == 0 || scale < 1 || border < 0) {
   throw new IllegalArgumentException("qr bitmap needs modules, scale >= 1, border >= 0");
  }
  int size = modules.length;
  int pixels = (size + border * 2) * scale;
  Bitmap bitmap = Bitmap.createBitmap(pixels, pixels, Bitmap.Config.ARGB_8888);
  int[] row = new int[pixels];
  for (int y = 0; y < pixels; y++) {
   int moduleY = y / scale - border;
   for (int x = 0; x < pixels; x++) {
    int moduleX = x / scale - border;
    boolean dark = moduleX >= 0 && moduleX < size && moduleY >= 0 && moduleY < size
     && modules[moduleY][moduleX];
    row[x] = dark ? 0xFF000000 : 0xFFFFFFFF;
   }
   bitmap.setPixels(row, 0, pixels, 0, y, pixels, 1);
  }
  return bitmap;
 }
}
