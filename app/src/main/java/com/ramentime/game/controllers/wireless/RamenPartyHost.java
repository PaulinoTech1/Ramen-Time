package com.ramentime.game.controllers.wireless;

import android.content.Context;
import android.content.pm.PackageManager;
import android.content.res.AssetManager;
import android.graphics.Bitmap;
import android.os.Build;
import android.util.Log;
import com.ramentime.game.controllers.wireless.layout.LayoutFormat;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.InetAddress;
import java.nio.charset.StandardCharsets;
import java.util.LinkedHashMap;
import java.util.Map;

/** Process-wide holder for the party server. The foreground service
 * and the ControllerActivity UI share this holder; there is no Binder
 * and no IPC, because both live in the same process. All methods are
 * class-synchronized: the service, the UI thread, and the sweeper
 * touch this state concurrently.
 *
 * <p>Lifecycle: the service calls {@link #start} from onStartCommand
 * and {@link #stop} from onDestroy. The UI polls {@link #snapshot}
 * while the panel is visible and calls the approve/reject/remove
 * delegates. End Party (service stop) is the full cleanup: sockets,
 * sessions, slots, and tokens all die with the server.
 *
 * <p>Permission: ACCESS_LOCAL_NETWORK exists on API 36+. Below 36 no
 * runtime grant is needed for LAN access, so the check is skipped.
 * Revocation kills the app process (Android semantics), which stops
 * the server with it; the next Start attempt surfaces the denied
 * state instead of silently failing. */
public final class RamenPartyHost {
 private static final String TAG = "RamenParty";
 private static final String ASSET_DIR = "controller";
 private static final int QR_SCALE = 12;
 private static final int QR_BORDER = 4;

 private static RamenPartyServer server;
 private static String problem;
 private static Bitmap qrBitmap;
 private static String qrToken;

 private RamenPartyHost() {}

 /** Whether this device needs the local-network runtime permission. */
 public static boolean permissionRequired() {
  return Build.VERSION.SDK_INT >= 36;
 }

 /** Whether the local-network permission is currently granted (or not
  * required on this API level). */
 public static boolean hasPermission(Context ctx) {
  if (!permissionRequired()) return true;
  return ctx.checkSelfPermission(android.Manifest.permission.ACCESS_LOCAL_NETWORK)
   == PackageManager.PERMISSION_GRANTED;
 }

 /** Record a permission denial for the panel to display (with the
  * settings deep-link). Only when no party is running. */
 public static synchronized void notePermissionDenied() {
  if (server == null || !server.isRunning()) {
   problem = WirelessDiagnostics.PERMISSION_REQUIRED;
  }
 }

 /** Start the party server. Returns true when the server is running.
  * On failure, {@link #snapshot} carries the diagnostics string. */
 public static synchronized boolean start(Context ctx) {
  if (server != null && server.isRunning()) return true;
  problem = null;
  Context app = ctx.getApplicationContext();
  if (!hasPermission(app)) {
   problem = WirelessDiagnostics.PERMISSION_REQUIRED;
   Log.w(TAG, "party start refused: local network permission missing");
   return false;
  }
  InetAddress address = WifiAddress.resolve();
  if (address == null) {
   problem = WirelessDiagnostics.NO_NETWORK;
   Log.w(TAG, "party start refused: no usable network interface");
   return false;
  }
  Map<String, byte[]> assets;
  WirelessProtocol.LayoutIndex layoutIndex;
  try {
   assets = loadAssets(app.getAssets());
   String layoutText = new String(assets.get(WirelessProxy.PATH_LAYOUT), StandardCharsets.UTF_8);
   LayoutFormat.Layout layout = LayoutFormat.parse(layoutText);
   layoutIndex = WirelessProtocol.LayoutIndex.of(layout);
  } catch (IOException | LayoutFormat.LayoutException e) {
   problem = WirelessDiagnostics.BIND_FAILED;
   Log.e(TAG, "party start failed: bundled assets unusable", e);
   return false;
  }
  Map<String, String> contentTypes = new LinkedHashMap<>();
  contentTypes.put(WirelessProxy.PATH_PAGE, "text/html; charset=utf-8");
  contentTypes.put(WirelessProxy.PATH_JS, "text/javascript; charset=utf-8");
  contentTypes.put(WirelessProxy.PATH_CSS, "text/css; charset=utf-8");
  contentTypes.put(WirelessProxy.PATH_LAYOUT, "application/json; charset=utf-8");
  WirelessSessionManager manager = new WirelessSessionManager();
  RamenPartyServer next = new RamenPartyServer(address, WirelessProxy.PUBLIC_PORT,
   manager, layoutIndex, assets, contentTypes);
  try {
   next.start();
  } catch (IOException e) {
   problem = WirelessDiagnostics.BIND_FAILED;
   Log.e(TAG, "party start failed: bind error", e);
   return false;
  }
  server = next;
  qrBitmap = null;
  qrToken = null;
  return true;
 }

 /** End the party: full cleanup. Safe to call when already stopped. */
 public static synchronized void stop() {
  if (server != null) {
   server.stop();
   server = null;
  }
  qrBitmap = null;
  qrToken = null;
  problem = null;
 }

 public static synchronized boolean isRunning() {
  return server != null && server.isRunning();
 }

 /** Diagnostics snapshot for the panel. Never null. */
 public static synchronized WirelessDiagnostics.Snapshot snapshot() {
  if (server != null) return server.snapshot();
  WirelessDiagnostics.Snapshot snap = new WirelessDiagnostics.Snapshot();
  snap.state = problem == null
   ? WirelessDiagnostics.ServerState.OFF
   : WirelessDiagnostics.ServerState.FAILED;
  snap.problem = problem;
  return snap;
 }

 /** Sessions awaiting a host decision. Empty when the party is off. */
 public static synchronized java.util.List<WirelessSessionManager.PendingView> pendingApprovals() {
  if (server == null) return new java.util.ArrayList<>();
  return server.manager().pendingApprovals();
 }

 public static synchronized WirelessSessionManager.ApproveResult approve(int sessionId) {
  if (server == null) return null;
  return server.approveSession(sessionId);
 }

 public static synchronized boolean reject(int sessionId) {
  if (server == null) return false;
  return server.rejectSession(sessionId);
 }

 public static synchronized boolean remove(int sessionId) {
  if (server == null) return false;
  return server.removeSession(sessionId);
 }

 /** The join URL carried by the QR code, or null when off. */
 public static synchronized String joinUrl() {
  if (server == null || !server.isRunning()) return null;
  return PartyQrCode.joinUrl(server.boundHost(), server.publicPort(), server.partyToken());
 }

 /** The QR bitmap for the current party, cached per token. Null when
  * the party is off. */
 public static synchronized Bitmap qrBitmap() {
  if (server == null || !server.isRunning()) return null;
  String token = server.partyToken();
  if (qrBitmap != null && token != null && token.equals(qrToken)) return qrBitmap;
  String url = joinUrl();
  if (url == null) return null;
  qrBitmap = PartyQrCode.toBitmap(PartyQrCode.encodeModules(url), QR_SCALE, QR_BORDER);
  qrToken = token;
  return qrBitmap;
 }

 private static Map<String, byte[]> loadAssets(AssetManager assets) throws IOException {
  Map<String, byte[]> out = new LinkedHashMap<>();
  out.put(WirelessProxy.PATH_PAGE, readAsset(assets, ASSET_DIR + "/index.html"));
  out.put(WirelessProxy.PATH_JS, readAsset(assets, ASSET_DIR + "/controller.js"));
  out.put(WirelessProxy.PATH_CSS, readAsset(assets, ASSET_DIR + "/controller.css"));
  out.put(WirelessProxy.PATH_LAYOUT, readAsset(assets, ASSET_DIR + "/layout.json"));
  return out;
 }

 private static byte[] readAsset(AssetManager assets, String name) throws IOException {
  InputStream in = assets.open(name);
  try {
   ByteArrayOutputStream out = new ByteArrayOutputStream();
   byte[] buf = new byte[8192];
   int read;
   while ((read = in.read(buf)) >= 0) out.write(buf, 0, read);
   return out.toByteArray();
  } finally {
   in.close();
  }
 }
}
