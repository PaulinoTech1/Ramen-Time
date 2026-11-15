package com.ramentime.game.controllers.wireless;

/** Host diagnostics: the exact user-facing strings (Boss-specified,
 * 2026-11-15) and the state that selects them. Android-free; the host
 * UI and the web page share these constants so the wording cannot drift.
 *
 * <p>Permission-denied and network-unreachable are distinguished
 * explicitly: a missing ACCESS_LOCAL_NETWORK grant fails as a silent
 * TCP timeout on the phone, which is indistinguishable from a dead
 * network without the host-side permission state. */
public final class WirelessDiagnostics {
 private WirelessDiagnostics() {}

 /** Permission denied: the host has not granted local-network access. */
 public static final String PERMISSION_REQUIRED = "Local network permission required";
 /** The server could not bind its port. */
 public static final String BIND_FAILED = "Controller server failed to start";
 /** No client has ever reached a running server: the Wi-Fi network may
  * isolate clients from each other. Heuristic, not proof. */
 public static final String CLIENT_ISOLATION = "Devices may be isolated by Wi-Fi configuration";
 /** No usable network interface is up. */
 public static final String NO_NETWORK = "Connect to Wi-Fi";
 /** The host rejected a pairing request, or the token was wrong. */
 public static final String PAIRING_DENIED = "Controller pairing denied";
 /** A connection attempt timed out after the permission was verified:
  * the fault is in the network path, not the permission. */
 public static final String TIMEOUT = "Network connectivity problem, after permission is verified";

 /** Server lifecycle states surfaced to the host UI. */
 public enum ServerState {
  /** No party is running. */
  OFF,
  /** Starting (bind in progress). */
  STARTING,
  /** Listening; phones can join. */
  RUNNING,
  /** Start failed (bind error, no network, permission missing). */
  FAILED
 }

 /** One connection's diagnostic view. Slot numbers and timestamps only;
  * no tokens, no addresses, no persistent identifiers are ever logged. */
 public static final class ConnectionView {
  public int sessionId = -1;
  public int slot = -1;
  public String state = "";
  public String name = "";
  public long lastInputMs = 0;
  public long messages = 0;
  public long dropped = 0;
 }

 /** Whole-party diagnostic snapshot for the host UI. */
 public static final class Snapshot {
  public ServerState state = ServerState.OFF;
  public String problem = null; // one of the constants above, or null when healthy
  public String boundAddress = null;
  public int port = 0;
  public int activeSessions = 0;
  public int pendingApprovals = 0;
  public long startedMs = 0;
  public long handshakesCompleted = 0;
  public long connectionsRejected = 0;
  public long authFailures = 0;
  public final java.util.List<ConnectionView> connections = new java.util.ArrayList<>();
 }

 /** Client-isolation heuristic: the server has been running for at
  * least {@code quietMs} with zero completed handshakes. The game can
  * detect the symptom, never the network cause. */
 public static boolean isolationSuspected(Snapshot snap, long nowMs, long quietMs) {
  return snap.state == ServerState.RUNNING
   && snap.handshakesCompleted == 0
   && snap.startedMs > 0
   && nowMs - snap.startedMs >= quietMs;
 }
}
