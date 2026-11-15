package com.ramentime.game.controllers.wireless;

import java.net.Inet4Address;
import java.net.InetAddress;
import java.net.NetworkInterface;
import java.net.SocketException;
import java.util.ArrayList;
import java.util.Enumeration;
import java.util.List;

/** Resolve the Wi-Fi IPv4 address to bind the party server to. The
 * server binds one interface address, never the wildcard, so the party
 * is reachable only on the network the phone shares.
 *
 * <p>The selection is a pure function over interface snapshots, so the
 * preference order is JVM-tested without touching the device network
 * stack. The enumeration wrapper is the only part that reads live
 * interfaces. */
public final class WifiAddress {
 private WifiAddress() {}

 /** One interface, as seen by the selector. */
 public static final class Iface {
  public String name = "";
  public boolean up = false;
  public boolean loopback = false;
  public final List<InetAddress> addresses = new ArrayList<>();
 }

 /** Select the bind address, in strict tiers regardless of
  * enumeration order: (1) the first usable Wi-Fi (wlan or wifi
  * prefix) IPv4 address, (2) the first usable wired (eth prefix)
  * IPv4 address, (3) the first usable address on any other
  * non-cellular interface. Cellular interfaces (rmnet, ccmni, ppp
  * prefixes) are never selected: the phone cannot reach a cellular
  * address over the LAN. Returns null when nothing qualifies. */
 public static InetAddress select(List<Iface> ifaces) {
  InetAddress ethFallback = null;
  InetAddress fallback = null;
  for (Iface iface : ifaces) {
   if (!iface.up || iface.loopback) continue;
   if (isCellular(iface.name)) continue;
   for (InetAddress addr : iface.addresses) {
    if (!(addr instanceof Inet4Address)) continue;
    if (addr.isLoopbackAddress()) continue;
    if (isWifi(iface.name)) return addr;
    if (isEth(iface.name)) {
     if (ethFallback == null) ethFallback = addr;
    } else if (fallback == null) {
     fallback = addr;
    }
   }
  }
  return ethFallback != null ? ethFallback : fallback;
 }

 private static boolean isWifi(String name) {
  String n = name.toLowerCase(java.util.Locale.ROOT);
  return n.startsWith("wlan") || n.startsWith("wifi");
 }

 private static boolean isEth(String name) {
  String n = name.toLowerCase(java.util.Locale.ROOT);
  return n.startsWith("eth");
 }

 private static boolean isCellular(String name) {
  String n = name.toLowerCase(java.util.Locale.ROOT);
  return n.startsWith("rmnet") || n.startsWith("ccmni") || n.startsWith("ppp")
   || n.startsWith("wwan") || n.startsWith("cell");
 }

 /** Enumerate the live interfaces and select the bind address. Returns
  * null when no usable address exists (caller reports
  * {@link WirelessDiagnostics#NO_NETWORK}). */
 public static InetAddress resolve() {
  List<Iface> snapshot = new ArrayList<>();
  try {
   Enumeration<NetworkInterface> ifaces = NetworkInterface.getNetworkInterfaces();
   if (ifaces == null) return null;
   while (ifaces.hasMoreElements()) {
    NetworkInterface ni = ifaces.nextElement();
    Iface snap = new Iface();
    snap.name = ni.getName();
    try {
     snap.up = ni.isUp();
    } catch (SocketException e) {
     snap.up = false;
    }
    try {
     snap.loopback = ni.isLoopback();
    } catch (SocketException e) {
     snap.loopback = false;
    }
    Enumeration<InetAddress> addrs = ni.getInetAddresses();
    while (addrs.hasMoreElements()) snap.addresses.add(addrs.nextElement());
    snapshot.add(snap);
   }
  } catch (SocketException e) {
   return null;
  }
  return select(snapshot);
 }
}
