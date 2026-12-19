package com.ramentime.game.controllers;

import android.app.PendingIntent;
import android.content.Context;
import android.content.Intent;
import android.hardware.usb.*;
import java.util.concurrent.*;

/**
 * Gameplay R2/L2 resistance for a DualSense (2026-12-07).
 *
 * Two transports, tried in order every tick on one worker thread:
 *  1. Bluetooth via BtTriggerLink: a shell-identity relay (Shizuku or adb)
 *     forwards to the system HID host, since apps cannot reach the pad's
 *     Bluetooth HID link themselves.
 *  2. USB-C output report 2: the USB HID interface is claimed (forced only if
 *     the kernel holds it); Bluetooth input keeps working while plugged in.
 * setFeels is a cheap volatile write safe to call every frame. stop() always
 * turns both triggers off before releasing either transport.
 */
final class DualSenseTriggers {
 private static final String PERMISSION_ACTION=".DUALSENSE_TRIGGER_USB_PERMISSION";
 private final Context context;
 private final UsbManager usb;
 private final ScheduledExecutorService worker=Executors.newSingleThreadScheduledExecutor(r->{ Thread t=new Thread(r,"RamenTriggers"); t.setDaemon(true); return t; });
 private volatile int wantedRight,wantedLeft;
 private final BtTriggerLink bluetooth;
 private int sentBt=-1;
 private volatile boolean running;
 private int sentForce=-1;
 private long nextScanMs;
 private String askedFor;
 private UsbDevice device;
 private UsbDeviceConnection connection;
 private UsbInterface hid;
 private UsbEndpoint out;
 private boolean claimed;
 private ScheduledFuture<?> loop;

 DualSenseTriggers(Context context) { this.context=context.getApplicationContext(); usb=this.context.getSystemService(UsbManager.class); bluetooth=new BtTriggerLink(this.context); }

 /** Desired TriggerFeelPolicy feels (0 off, 1..255 continuous force, or a
  * depth ramp), one per trigger. Applied by the worker within ~33 ms. */
 void setFeels(int right,int left) { wantedRight=feel(right); wantedLeft=feel(left); }
 private static int feel(int f) { return TriggerFeelPolicy.isRamp(f)?f&0x1FF:Math.max(0,Math.min(255,f)); }

 synchronized void start() {
  if(running || worker.isShutdown()) return;
  running=true; sentForce=-1; sentBt=-1;
  loop=worker.scheduleWithFixedDelay(this::tick,0,33,TimeUnit.MILLISECONDS);
 }

 /** Stops the loop and resets R2 to normal; safe to call repeatedly. */
 synchronized void stop() {
  if(!running) return;
  running=false; wantedRight=0; wantedLeft=0;
  if(loop!=null) { loop.cancel(false); loop=null; }
  if(!worker.isShutdown()) worker.execute(()->{ if(bluetooth.connected()) bluetooth.send(0,0); bluetooth.close(); sentBt=-1; closeDevice(); });
 }

 synchronized void shutdown() { if(worker.isShutdown()) return; stop(); worker.execute(bluetooth::unbind); worker.shutdown(); }

 private void tick() {
  if(!running) return;
  try {
   int right=wantedRight,left=wantedLeft,pair=(right<<9)|left; // feels fit in 9 bits
   if(bluetooth.ensure()) {
    if(pair!=sentBt && bluetooth.send(right,left)) sentBt=pair;
    if(!bluetooth.connected()) sentBt=-1;
    return; // Bluetooth relay owns the triggers while it is up
   }
   sentBt=-1;
   if(usb==null || (connection==null && !open())) return;
   if(pair==sentForce) return;
   if(send(TriggerReport.usb(right,left))==48) sentForce=pair;
   else { android.util.Log.w("RamenTrigger","trigger report failed; dropping USB link until the next scan"); closeDevice(); }
  } catch(RuntimeException e) { android.util.Log.w("RamenTrigger","trigger loop: "+e); closeDevice(); }
 }

 private boolean open() {
  long now=System.currentTimeMillis();
  if(now<nextScanMs) return false;
  nextScanMs=now+2000;
  UsbDevice found=null;
  for(UsbDevice d:usb.getDeviceList().values()) if(TriggerFeelPolicy.isDualSense(d.getVendorId(),d.getProductId())) { found=d; break; }
  if(found==null) { askedFor=null; return false; }
  if(!usb.hasPermission(found)) {
   if(!found.getDeviceName().equals(askedFor)) { // ask once per attach; the dialog's "Always allow" makes it permanent
    askedFor=found.getDeviceName();
    Intent intent=new Intent(context.getPackageName()+PERMISSION_ACTION).setPackage(context.getPackageName());
    usb.requestPermission(found,PendingIntent.getBroadcast(context,0,intent,PendingIntent.FLAG_IMMUTABLE|PendingIntent.FLAG_UPDATE_CURRENT));
    android.util.Log.i("RamenTrigger","requested USB access for "+found.getDeviceName());
   }
   return false;
  }
  UsbInterface iface=null;
  for(int i=0;i<found.getInterfaceCount();i++) if(found.getInterface(i).getInterfaceClass()==UsbConstants.USB_CLASS_HID) { iface=found.getInterface(i); break; }
  if(iface==null) return false;
  UsbDeviceConnection c=usb.openDevice(found);
  if(c==null) return false;
  device=found; connection=c; hid=iface; out=null; claimed=false;
  if(send(TriggerReport.usb(0,0))!=48) {
   claimed=c.claimInterface(iface,false) || c.claimInterface(iface,true);
   if(claimed) for(int i=0;i<iface.getEndpointCount();i++) {
    UsbEndpoint ep=iface.getEndpoint(i);
    if(ep.getDirection()==UsbConstants.USB_DIR_OUT && ep.getType()==UsbConstants.USB_ENDPOINT_XFER_INT) { out=ep; break; }
   }
   if(out==null || send(TriggerReport.usb(0,0))!=48) { android.util.Log.w("RamenTrigger","USB trigger link blocked"); closeDevice(); return false; }
  }
  sentForce=0;
  android.util.Log.i("RamenTrigger","R2 resistance live on "+found.getDeviceName()+(claimed?" (HID interface claimed)":""));
  return true;
 }

 private int send(byte[] report) {
  if(connection==null) return -1;
  if(out!=null) return connection.bulkTransfer(out,report,report.length,100);
  return connection.controlTransfer(0x21,0x09,0x0202,hid.getId(),report,report.length,100);
 }

 private void closeDevice() {
  if(connection==null) return;
  try { send(TriggerReport.usb(0,0)); } catch(RuntimeException ignored) { /* unplugged: the pad clears itself */ }
  finally {
   try { if(claimed) connection.releaseInterface(hid); } catch(RuntimeException ignored) { }
   connection.close(); connection=null; device=null; hid=null; out=null; claimed=false; sentForce=-1;
  }
 }
}
