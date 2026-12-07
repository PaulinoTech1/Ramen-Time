package com.ramentime.game.controllers;

import android.app.PendingIntent;
import android.content.Context;
import android.content.Intent;
import android.hardware.usb.*;
import java.util.concurrent.*;

/**
 * Gameplay R2 resistance for a DualSense on a USB-C cable (2026-12-07).
 *
 * Android exposes no trigger-effect path over Bluetooth (the HID link and
 * /dev/hidraw* are system-only), so effects go out as USB output report 2.
 * Bluetooth input keeps working while the cable is in; the USB HID interface
 * is claimed (forced only if the kernel holds it, the path proven on the
 * Pixel 10 Pro XL in TriggerActivity). All USB I/O runs on one worker
 * thread; setRightForce is a cheap volatile write safe to call every frame.
 * close() always sends an off report before releasing the interface.
 */
final class DualSenseTriggers {
 private static final String PERMISSION_ACTION=".DUALSENSE_TRIGGER_USB_PERMISSION";
 private final Context context;
 private final UsbManager usb;
 private final ScheduledExecutorService worker=Executors.newSingleThreadScheduledExecutor(r->{ Thread t=new Thread(r,"RamenTriggers"); t.setDaemon(true); return t; });
 private volatile int wantedForce;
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

 DualSenseTriggers(Context context) { this.context=context.getApplicationContext(); usb=this.context.getSystemService(UsbManager.class); }

 /** Desired R2 force, 0 (off) to 255. Applied by the worker within ~33 ms. */
 void setRightForce(int force) { wantedForce=Math.max(0,Math.min(255,force)); }

 void start() {
  if(usb==null || running) return;
  running=true; sentForce=-1;
  loop=worker.scheduleWithFixedDelay(this::tick,0,33,TimeUnit.MILLISECONDS);
 }

 /** Stops the loop and resets R2 to normal; safe to call repeatedly. */
 void stop() {
  if(!running) return;
  running=false; wantedForce=0;
  if(loop!=null) { loop.cancel(false); loop=null; }
  worker.execute(this::closeDevice);
 }

 void shutdown() { stop(); worker.shutdown(); }

 private void tick() {
  if(!running) return;
  try {
   if(connection==null && !open()) return;
   int force=wantedForce;
   if(force==sentForce) return;
   if(send(TriggerReport.rightResistance(0,force))==48) sentForce=force;
   else { android.util.Log.w("RamenTrigger","R2 report failed; dropping USB link until the next scan"); closeDevice(); }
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
  if(send(TriggerReport.rightResistance(0,0))!=48) {
   claimed=c.claimInterface(iface,false) || c.claimInterface(iface,true);
   if(claimed) for(int i=0;i<iface.getEndpointCount();i++) {
    UsbEndpoint ep=iface.getEndpoint(i);
    if(ep.getDirection()==UsbConstants.USB_DIR_OUT && ep.getType()==UsbConstants.USB_ENDPOINT_XFER_INT) { out=ep; break; }
   }
   if(out==null || send(TriggerReport.rightResistance(0,0))!=48) { android.util.Log.w("RamenTrigger","USB trigger link blocked"); closeDevice(); return false; }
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
  try { send(TriggerReport.rightResistance(0,0)); } catch(RuntimeException ignored) { /* unplugged: the pad clears itself */ }
  finally {
   try { if(claimed) connection.releaseInterface(hid); } catch(RuntimeException ignored) { }
   connection.close(); connection=null; device=null; hid=null; out=null; claimed=false; sentForce=-1;
  }
 }
}
