package com.ramentime.game.controllers;

import android.content.ComponentName;
import android.content.Context;
import android.content.ServiceConnection;
import android.content.pm.PackageManager;
import android.os.Handler;
import android.os.IBinder;
import android.os.Looper;
import java.io.IOException;
import java.io.OutputStream;
import rikka.shizuku.Shizuku;

/**
 * Game side of the Bluetooth trigger path. Called only from the
 * DualSenseTriggers worker thread. Connects to BtTriggerRelay on loopback TCP
 * (TriggerReport.RELAY_PORT); when no relay is listening and Shizuku is running, asks Shizuku (once
 * per session) for permission and binds BtTriggerUserService, which starts the
 * relay. Without Shizuku, a relay started over adb works the same way
 * (tools/dualsense-bt/start-relay.sh).
 */
final class BtTriggerLink {
 private static final int PERMISSION_CODE=4242;
 private final Context context;
 private final Handler main=new Handler(Looper.getMainLooper());
 private java.net.Socket socket;
 private OutputStream out;
 private volatile long nextTryMs;
 private boolean askedPermission;
 private volatile boolean bound;
 private final ServiceConnection connection=new ServiceConnection() {
  @Override public void onServiceConnected(ComponentName name,IBinder service) { android.util.Log.i("RamenTrigger","Shizuku trigger relay bound"); nextTryMs=0; }
  @Override public void onServiceDisconnected(ComponentName name) { bound=false; }
 };

 BtTriggerLink(Context context) { this.context=context.getApplicationContext(); }

 boolean connected() { return out!=null; }

 /** Connects if possible (rate-limited to every 2 s); true when the relay is reachable. */
 boolean ensure() {
  if(out!=null) return true;
  long now=System.currentTimeMillis();
  if(now<nextTryMs) return false;
  nextTryMs=now+2000;
  java.net.Socket s=new java.net.Socket();
  try {
   s.connect(new java.net.InetSocketAddress(java.net.InetAddress.getByName("127.0.0.1"),TriggerReport.RELAY_PORT),250);
   s.setTcpNoDelay(true);
   socket=s; out=s.getOutputStream();
   android.util.Log.i("RamenTrigger","Bluetooth trigger relay connected");
   return true;
  } catch(IOException e) {
   try { s.close(); } catch(IOException ignored) { }
   startViaShizuku();
   return false;
  }
 }

 /** Sends one relay message (TriggerReport.relayMessage); false (and disconnected) if the relay went away. */
 boolean send(int right,int left) {
  if(out==null) return false;
  try { out.write(TriggerReport.relayMessage(right,left)); out.flush(); return true; }
  catch(IOException e) { close(); return false; }
 }

 void close() {
  out=null;
  if(socket!=null) { try { socket.close(); } catch(IOException ignored) { } socket=null; }
 }

 private void startViaShizuku() {
  try {
   if(bound || !Shizuku.pingBinder() || Shizuku.isPreV11()) return;
   if(Shizuku.checkSelfPermission()!=PackageManager.PERMISSION_GRANTED) {
    if(!askedPermission && !Shizuku.shouldShowRequestPermissionRationale()) { askedPermission=true; main.post(()->Shizuku.requestPermission(PERMISSION_CODE)); }
    return;
   }
   bound=true;
   Shizuku.UserServiceArgs args=new Shizuku.UserServiceArgs(new ComponentName(context.getPackageName(),BtTriggerUserService.class.getName()))
    .daemon(false).processNameSuffix("triggers").debuggable(false).version(TriggerReport.RELAY_PROTOCOL);
   main.post(()->{ try { Shizuku.bindUserService(args,connection); } catch(RuntimeException e) { bound=false; android.util.Log.w("RamenTrigger","Shizuku bind failed: "+e); } });
  } catch(RuntimeException e) { /* Shizuku absent or not running: adb relay or USB remain */ }
 }

 void unbind() {
  if(!bound) return;
  bound=false;
  try {
   Shizuku.UserServiceArgs args=new Shizuku.UserServiceArgs(new ComponentName(context.getPackageName(),BtTriggerUserService.class.getName()))
    .daemon(false).processNameSuffix("triggers").debuggable(false).version(TriggerReport.RELAY_PROTOCOL);
   main.post(()->{ try { Shizuku.unbindUserService(args,connection,true); } catch(RuntimeException ignored) { } });
  } catch(RuntimeException ignored) { }
 }
}
