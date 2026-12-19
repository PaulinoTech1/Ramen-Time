package com.ramentime.game.controllers;

import android.annotation.SuppressLint;
import android.annotation.TargetApi;
import android.bluetooth.*;
import android.content.*;
import android.net.*;
import android.os.*;
import java.io.*;
import java.lang.reflect.*;

/**
 * Privileged DualSense trigger relay for Bluetooth (2026-12-07).
 *
 * Runs in a process with adb-shell identity (BLUETOOTH_PRIVILEGED), started
 * either by Shizuku (BtTriggerUserService) or over adb:
 *   CLASSPATH=$(pm path <pkg>) app_process / com.ramentime.game.controllers.BtTriggerRelay
 * It listens on 127.0.0.1:TriggerReport.RELAY_PORT (TCP; see TriggerReport for
 * why not a Unix socket), accepts only peers whose uid (from /proc/net/tcp)
 * owns a com.ramentime.* package, and turns each relay message (two
 * TriggerFeelPolicy feels, TriggerReport.relayMessage) into a DualSense
 * Bluetooth output report 0x31 sent through
 * the system HID host's hidden sendData. When a client disconnects, both
 * triggers are turned off. Method proven by tools/dualsense-bt/BtTrigger.
 */
public final class BtTriggerRelay {
 private static final String TAG="RamenBtRelay";
 private final Context context;
 private volatile BluetoothProfile hidHost;
 private int seq;

 private BtTriggerRelay(Context context) { this.context=context; }

 /** adb entry point: builds a system context, then serves forever. */
 public static void main(String[] args) throws Exception {
  if(Looper.getMainLooper()==null) Looper.prepareMainLooper();
  Context ctx=shellContext();
  start(ctx);
  log("relay up (adb)");
  Looper.loop();
 }

 /** Shizuku/adb shared start: proxy on the main looper, server on its own thread. */
 static void start(Context base) {
  initMainline();
  Context ctx=shellIdentity(base);
  BtTriggerRelay relay=new BtTriggerRelay(ctx);
  BluetoothAdapter adapter=null;
  BluetoothManager manager=ctx.getSystemService(BluetoothManager.class);
  if(manager!=null) adapter=manager.getAdapter();
  if(adapter==null) adapter=BluetoothAdapter.getDefaultAdapter();
  if(adapter==null) { log("no Bluetooth adapter"); return; }
  adapter.getProfileProxy(ctx,new BluetoothProfile.ServiceListener() {
   @Override public void onServiceConnected(int profile,BluetoothProfile proxy) { relay.hidHost=proxy; log("HID host ready"); }
   @Override public void onServiceDisconnected(int profile) { relay.hidHost=null; }
  },4 /* BluetoothProfile.HID_HOST (hidden constant) */);
  Thread server=new Thread(relay::serve,"RamenBtRelayServer"); server.setDaemon(false); server.start();
 }

 private void serve() {
  try(java.net.ServerSocket server=new java.net.ServerSocket(TriggerReport.RELAY_PORT,2,java.net.InetAddress.getByName("127.0.0.1"))) {
   while(true) {
    try(java.net.Socket client=server.accept()) {
     client.setTcpNoDelay(true);
     int uid=peerUid(client.getPort());
     if(!allowed(uid)) { log("rejected uid "+uid); continue; }
     log("client uid "+uid);
     InputStream in=client.getInputStream();
     byte[] msg=new byte[TriggerReport.RELAY_MESSAGE_LENGTH];
     while(readFully(in,msg)) send(TriggerReport.relayRight(msg),TriggerReport.relayLeft(msg));
    } catch(IOException e) { log("client: "+e); }
    finally { send(0,0); } // a vanished game never leaves the triggers stiff
   }
  } catch(IOException e) { log("server stopped: "+e); }
 }

 /** uid of the loopback client on clientPort, from the kernel's TCP tables. */
 private static int peerUid(int clientPort) {
  for(String table:new String[]{"/proc/net/tcp","/proc/net/tcp6"}) {
   try { int uid=TriggerReport.loopbackClientUid(new String(java.nio.file.Files.readAllBytes(java.nio.file.Paths.get(table))),clientPort,TriggerReport.RELAY_PORT); if(uid>=0) return uid; }
   catch(IOException|RuntimeException e) { log("cannot read "+table+": "+e); }
  }
  return -1;
 }

 private boolean allowed(int uid) {
  if(uid<0) return false;
  if(uid==android.os.Process.myUid()) return true;
  try {
   String[] pkgs=context.getPackageManager().getPackagesForUid(uid);
   if(pkgs!=null) for(String p:pkgs) if(p.startsWith("com.ramentime.")) return true;
  } catch(RuntimeException e) { log("uid check failed: "+e); }
  return false;
 }

 @SuppressLint("MissingPermission")
 private void send(int right,int left) {
  BluetoothProfile host=hidHost;
  if(host==null) return;
  try {
   BluetoothDevice pad=null;
   for(BluetoothDevice d:host.getConnectedDevices()) { String n=d.getName(); if(n!=null && n.contains("DualSense")) { pad=d; break; } }
   if(pad==null) return;
   byte[] report=TriggerReport.bluetooth(seq++,right,left);
   Method m=host.getClass().getMethod("sendData",BluetoothDevice.class,String.class);
   m.invoke(host,pad,hex(report));
  } catch(SecurityException e) { log("send denied: "+e);
  } catch(ReflectiveOperationException|RuntimeException e) { log("send failed: "+e); }
 }

 private static boolean readFully(InputStream in,byte[] b) throws IOException {
  int n=0; while(n<b.length) { int r=in.read(b,n,b.length-n); if(r<0) return false; n+=r; } return true;
 }
 static String hex(byte[] b) { StringBuilder s=new StringBuilder(b.length*2); for(byte x:b) s.append(Character.forDigit((x>>4)&15,16)).append(Character.forDigit(x&15,16)); return s.toString().toUpperCase(java.util.Locale.ROOT); }
 private static void log(String s) { android.util.Log.i(TAG,s); System.out.println(TAG+": "+s); }

 /** Lightweight ActivityThread system context for a bare app_process (scrcpy technique). */
 @SuppressLint("SoonBlockedPrivateApi")
 static Context shellContext() throws ReflectiveOperationException {
  Class<?> at=Class.forName("android.app.ActivityThread");
  Constructor<?> ctor=at.getDeclaredConstructor(); ctor.setAccessible(true);
  Object thread=ctor.newInstance();
  Field cur=at.getDeclaredField("sCurrentActivityThread"); cur.setAccessible(true); cur.set(null,thread);
  Field sys=at.getDeclaredField("mSystemThread"); sys.setAccessible(true); sys.setBoolean(thread,true);
  Method gsc=at.getDeclaredMethod("getSystemContext"); gsc.setAccessible(true);
  return (Context)gsc.invoke(thread);
 }
 /** Wires the Bluetooth mainline module; without it BluetoothAdapter is null outside an app. */
 @SuppressLint("BlockedPrivateApi")
 private static void initMainline() {
  try { Method im=Class.forName("android.app.ActivityThread").getDeclaredMethod("initializeMainlineModules"); im.setAccessible(true); im.invoke(null); }
  catch(Throwable t) { log("mainline init skipped: "+t); } // already initialized in a Shizuku process
 }
 /** Attribute Bluetooth calls to com.android.shell, the package holding BLUETOOTH_PRIVILEGED. */
 private static Context shellIdentity(Context base) {
  return new ContextWrapper(base) {
   @Override public String getOpPackageName() { return "com.android.shell"; }
   @Override public String getPackageName() { return "com.android.shell"; }
   @TargetApi(Build.VERSION_CODES.S)
   @Override public AttributionSource getAttributionSource() {
    if(Build.VERSION.SDK_INT<Build.VERSION_CODES.S) return super.getAttributionSource();
    return new AttributionSource.Builder(android.os.Process.myUid()).setPackageName("com.android.shell").build();
   }
  };
 }
}
